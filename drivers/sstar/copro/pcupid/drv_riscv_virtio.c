/*
 * drv_riscv_virtio.c - Sigmastar
 *
 * Copyright (c) [2019~2020] SigmaStar Technology.
 *
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License version 2 for more details.
 *
 */
/*
 * drv_riscv_virtio.c
 */

#include <linux/clk.h>
#include <linux/err.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/notifier.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_device.h>
#include <linux/of_irq.h>
#include <linux/platform_device.h>
#include <linux/rpmsg.h>
#include <linux/slab.h>
#include <linux/virtio.h>
#include <linux/virtio_config.h>
#include <linux/virtio_ids.h>
#include <linux/virtio_ring.h>
#include <linux/arm-smccc.h>
#include <linux/smp.h>
#include <linux/delay.h>
#include <linux/version.h>
#include <linux/kthread.h>

#include "ms_platform.h"
#include "registers.h"
#include "drv_dualos.h"
#include "rpmsg_dualos.h"
#include "cam_inter_os.h"
#include "irqs.h"
#include "drv_riscv.h"

#define RTOS_BUF_SIZE 0x001C0000

typedef struct
{
    unsigned int arg0_l;
    unsigned int arg0_h;
    unsigned int arg1_l;
    unsigned int arg1_h;
    unsigned int arg2_l;
    unsigned int arg2_h;
    unsigned int arg3_l;
    unsigned int arg3_h;
    unsigned int ret_l;
    unsigned int ret_h;
} interos_call_mbox_args_t;

struct sstar_virdev
{
    struct virtio_device  vdev;
    u64                   vring[2];
    struct virtqueue *    vq[2];
    int                   base_vq_id;
    int                   num_of_vqs;
    struct notifier_block nb;

    wait_queue_head_t   wq;
    struct task_struct *task;
    unsigned int        virq_num;
};

struct sstar_riscv_virtio_vproc
{
    char *       rproc_name;
    struct mutex lock;
    int          vdev_nums;
#define MAX_VDEV_NUMS 1
    struct sstar_virdev ivdev[MAX_VDEV_NUMS];
    bool                active;
};

struct sstar_riscv_virtio_mbox
{
    struct blocking_notifier_head notifier;
};

static struct sstar_riscv_virtio_mbox rpmsg_mbox;

static struct sstar_riscv_virtio_vproc sstar_riscv_virtio_vproc;

static u32 in_idx, out_idx;

/*
 * For now, allocate 256 buffers of 512 bytes for each side. each buffer
 * will then have 16B for the msg header and 496B for the payload.
 * This will require a total space of 256KB for the buffers themselves, and
 * 3 pages for every vring (the size of the vring depends on the number of
 * buffers it supports).
 */
#define RPMSG_NUM_BUFS   (512)
#define RPMSG_BUF_SIZE   (512)
#define RPMSG_BUFS_SPACE (RPMSG_NUM_BUFS * RPMSG_BUF_SIZE)

/*
 * The alignment between the consumer and producer parts of the vring.
 * Note: this is part of the "wire" protocol. If you change this, you need
 * to update your BIOS image as well
 */
#define RPMSG_VRING_ALIGN (4096)

/* With 256 buffers, our vring will occupy 3 pages */
#define RPMSG_RING_SIZE ((DIV_ROUND_UP(vring_size(RPMSG_NUM_BUFS / 2, RPMSG_VRING_ALIGN), PAGE_SIZE)) * PAGE_SIZE)

#define to_sstar_virdev(vd)    container_of(vd, struct sstar_virdev, vdev)
#define to_sstar_rpdev(vd, id) container_of(vd, struct sstar_riscv_virtio_vproc, ivdev[id])

struct sstar_riscv_virtio_vq_info
{
    __u16                            num;   /* number of entries in the virtio_ring */
    __u16                            vq_id; /* a globaly unique index of this virtqueue */
    void *                           addr;  /* address where we mapped the virtio ring */
    struct sstar_riscv_virtio_vproc *rpdev;
};

irqreturn_t sstar_riscv_virtio_isr(int irq, void *param)
{
    struct sstar_riscv_virtio_vproc *vproc = &sstar_riscv_virtio_vproc;

    /*
     * Clear the BIT0 of specific mailbox register to tell remote side that
     * this interrupt had triggered the local isr.
     */
    CLRREG16(GET_REG_ADDR(BASE_REG_MAILBOX_PA, 0x12), BIT0);

    ++in_idx;
    dsb(sy);
    wake_up_all(&vproc->ivdev[0].wq);
    return IRQ_HANDLED;
}

static u64 sstar_riscv_virtio_get_features(struct virtio_device *vdev)
{
    /* VIRTIO_RPMSG_F_NS has been made private */
    return 1 << 0;
}

static int sstar_riscv_virtio_finalize_features(struct virtio_device *vdev)
{
    /* Give virtio_ring a chance to accept features */
    vring_transport_features(vdev);
    return 0;
}

#define RISCV_VIRTIO_WAIT_TIMEOUT 1000000 // 1s

static struct mutex sstar_riscv_virtio_notify_mutex;
static int          sstar_riscv_virtio_notify_mutex_inited = 0;

static void sstar_riscv_reset_notify_state(void)
{
    CLRREG16(GET_REG_ADDR(BASE_REG_PM_INTR_CTRL_PA, 0x05), BIT7);
    SETREG16(GET_REG_ADDR(BASE_REG_PM_INTR_CTRL_PA, 0x0D), BIT7);
    SETREG16(GET_REG_ADDR(BASE_REG_PM_INTR_CTRL_PA, 0x05), BIT7);
}

/* kick the remote processor, and let it know which virtqueue to poke at */
static bool sstar_riscv_virtio_notify(struct virtqueue *vq)
{
    u32 timeout = 0;

    mutex_lock(&sstar_riscv_virtio_notify_mutex);
    // wait for remote side to clear previous interrupt state
    while ((INREG16(GET_REG_ADDR(BASE_REG_PM_INTR_CTRL_PA, 0x05)) & BIT7)
           || (INREG16(GET_REG_ADDR(BASE_REG_PM_INTR_CTRL_PA, 0x0D)) & BIT7))
    {
        udelay(1);
        timeout++;
        if (timeout > RISCV_VIRTIO_WAIT_TIMEOUT)
        {
            pr_warn("wait remote clear previous interrupt timeout\n");
            goto out;
        }
    }
    // clear HST1(CA35) to HST0(RISCV) register
    OUTREG32(GET_REG_ADDR(BASE_REG_PM_INTR_CPUINT_PA, 0x01), 0x0);
    // set the BIT0 of specific mailbox register for synchronization
    SETREG16(GET_REG_ADDR(BASE_REG_MAILBOX_PA, 0x11), BIT0);
    // set HST1 to HST0 register
    OUTREG32(GET_REG_ADDR(BASE_REG_PM_INTR_CPUINT_PA, 0x01), 0x1);
    // read a register to ensure that the previous write command was compeleted
    INREG16(BASE_REG_MAILBOX_PA);
    /*
     * Wait for the BIT0 of specific mailbox register to be cleared, which means that
     * this interrupt had triggered the isr of remote side.
     */
    timeout = 0;
    while (INREG16(GET_REG_ADDR(BASE_REG_MAILBOX_PA, 0x11)) & BIT0)
    {
        udelay(1);
        timeout++;
        if (timeout > RISCV_VIRTIO_WAIT_TIMEOUT)
        {
            pr_warn("wait remote clear interrupt timeout\n");
            goto out;
        }
    }

out:
    mutex_unlock(&sstar_riscv_virtio_notify_mutex);
    return true;
}

static int sstar_riscv_virtio_callback(struct notifier_block *this, unsigned long index, void *data)
{
    u32                  id = 0;
    struct sstar_virdev *virdev;

    virdev = container_of(this, struct sstar_virdev, nb);

    /*
     * We can't known which virtqueue triggers the interrupt,
     * so let's iterate all the virtqueues.
     */
    id = virdev->base_vq_id;
    for (; id < virdev->num_of_vqs; id++)
        vring_interrupt(id, virdev->vq[id]);

    return NOTIFY_DONE;
}

static int sstar_riscv_virtio_register_nb(struct notifier_block *nb)
{
    if (nb == NULL)
        return -EINVAL;

    blocking_notifier_chain_register(&(rpmsg_mbox.notifier), nb);

    return 0;
}

static int sstar_riscv_virtio_unregister_nb(struct notifier_block *nb)
{
    if (nb == NULL)
        return -EINVAL;

    blocking_notifier_chain_unregister(&(rpmsg_mbox.notifier), nb);

    return 0;
}

static struct virtqueue *rp_find_vq(struct virtio_device *vdev, unsigned int            index,
                                    void (*callback)(struct virtqueue *vq), const char *name)
{
    struct sstar_virdev *              virdev = to_sstar_virdev(vdev);
    struct sstar_riscv_virtio_vproc *  rpdev  = to_sstar_rpdev(virdev, virdev->base_vq_id / 2);
    struct sstar_riscv_virtio_vq_info *rpvq;
    struct virtqueue *                 vq;
    int                                err;

    rpvq = kmalloc(sizeof(*rpvq), GFP_KERNEL);
    if (!rpvq)
        return ERR_PTR(-ENOMEM);

    /* ioremap'ing normal memory, so we cast away sparse's complaints */
    rpvq->addr = (__force void *)ioremap_wc(virdev->vring[index], RPMSG_RING_SIZE);
    if (!rpvq->addr)
    {
        err = -ENOMEM;
        goto free_rpvq;
    }

    memset(rpvq->addr, 0, RPMSG_RING_SIZE);

    pr_debug("vring%d: phys 0x%llx, virt %px\n", index, virdev->vring[index], rpvq->addr);

    vq = vring_new_virtqueue(index, RPMSG_NUM_BUFS / 2, RPMSG_VRING_ALIGN, vdev, true, false, rpvq->addr,
                             sstar_riscv_virtio_notify, callback, name);
    if (!vq)
    {
        pr_err("vring_new_virtqueue failed\n");
        err = -ENOMEM;
        goto unmap_vring;
    }

    virdev->vq[index] = vq;
    vq->priv          = rpvq;
    /* system-wide unique id for this virtqueue */
    rpvq->vq_id = virdev->base_vq_id + index;
    rpvq->rpdev = rpdev;
    mutex_init(&rpdev->lock);

    return vq;

unmap_vring:
    /* iounmap normal memory, so make sparse happy */
    iounmap((__force void __iomem *)rpvq->addr);
free_rpvq:
    kfree(rpvq);
    return ERR_PTR(err);
}

static void sstar_riscv_virtio_del_vqs(struct virtio_device *vdev)
{
    struct virtqueue *   vq, *n;
    struct sstar_virdev *virdev = to_sstar_virdev(vdev);

    list_for_each_entry_safe(vq, n, &vdev->vqs, list)
    {
        struct sstar_riscv_virtio_vq_info *rpvq = vq->priv;

        iounmap(rpvq->addr);
        vring_del_virtqueue(vq);
        kfree(rpvq);
    }

    sstar_riscv_virtio_unregister_nb(&virdev->nb);
}

static int sstar_riscv_virtio_find_vqs(struct virtio_device *vdev, unsigned int nvqs, struct virtqueue *vqs[],
                                       vq_callback_t *callbacks[], const char *const names[], const bool *ctx,
                                       struct irq_affinity *desc)
{
    struct sstar_virdev *virdev = to_sstar_virdev(vdev);
    int                  i, err;

    /* we maintain two virtqueues per remote processor (for RX and TX) */
    if (nvqs != 2)
        return -EINVAL;

    for (i = 0; i < nvqs; ++i)
    {
        vqs[i] = rp_find_vq(vdev, i, callbacks[i], names[i]);
        if (IS_ERR(vqs[i]))
        {
            err = PTR_ERR(vqs[i]);
            goto error;
        }
    }

    virdev->num_of_vqs = nvqs;

    virdev->nb.notifier_call = sstar_riscv_virtio_callback;
    sstar_riscv_virtio_register_nb(&virdev->nb);

    return 0;

error:
    sstar_riscv_virtio_del_vqs(vdev);
    return err;
}

static void sstar_riscv_virtio_reset(struct virtio_device *vdev)
{
    dev_dbg(&vdev->dev, "reset !\n");
}

static u8 sstar_riscv_virtio_get_status(struct virtio_device *vdev)
{
    return 0;
}

static void sstar_riscv_virtio_set_status(struct virtio_device *vdev, u8 status)
{
    dev_dbg(&vdev->dev, "%s new status: %d\n", __func__, status);
}

static void sstar_riscv_virtio_vproc_release(struct device *dev)
{
    /* this handler is provided so driver core doesn't yell at us */
}

static void *sstar_riscv_virtio_alloc_buffer(struct virtio_device *vdev, size_t size)
{
    void *bufs_va;
    u64   ram_base;

    ram_base = drv_riscv_get_ram_base();
    bufs_va  = ioremap_wc(ram_base + RTOS_BUF_SIZE, size);

    if (!bufs_va)
    {
        return NULL;
    }

    memset(bufs_va, 0, size);

    pr_info("alloc buffers: va 0x%px, pa 0x%llx, size=0x%zx\n", bufs_va, (u64)(ram_base + RTOS_BUF_SIZE), size);
    return bufs_va;
}

static void sstar_riscv_virtio_free_buffer(struct virtio_device *vdev, void *addr, size_t size)
{
    pr_info("free buffers: va 0x%px, size=0x%zx\n", addr, size);
    iounmap(addr);
    vm_unmap_aliases();
    return;
}

static struct virtio_config_ops sstar_riscv_virtio_config_ops = {
    .get_features      = sstar_riscv_virtio_get_features,
    .finalize_features = sstar_riscv_virtio_finalize_features,
    .find_vqs          = sstar_riscv_virtio_find_vqs,
    .del_vqs           = sstar_riscv_virtio_del_vqs,
    .reset             = sstar_riscv_virtio_reset,
    .set_status        = sstar_riscv_virtio_set_status,
    .get_status        = sstar_riscv_virtio_get_status,
    .alloc_buffer      = sstar_riscv_virtio_alloc_buffer,
    .free_buffer       = sstar_riscv_virtio_free_buffer,
};

static const struct of_device_id sstar_riscv_virtio_dt_ids[] = {{
                                                                    .compatible = "sstar,sstar-riscv-virtio",
                                                                },
                                                                {/* sentinel */}};
MODULE_DEVICE_TABLE(of, sstar_riscv_virtio_dt_ids);

#define SHARE_SIZE (0x6000)
static u64 sstar_riscv_virtio_share_area;
static int set_vring_phy_buf(struct platform_device *pdev, struct sstar_riscv_virtio_vproc *rpdev, int vdev_nums)
{
    resource_size_t size;
    u64             start, end;
    int             i, ret = 0;

    if (sstar_riscv_virtio_share_area != 0x0)
    {
        start = sstar_riscv_virtio_share_area;
        size  = SHARE_SIZE;
        end   = start + size;
    }
    else
    {
        return -ENOMEM;
    }

    for (i = 0; i < vdev_nums; i++)
    {
        rpdev->ivdev[i].vring[0] = start;
        rpdev->ivdev[i].vring[1] = start + RPMSG_RING_SIZE;
        start += RPMSG_RING_SIZE * 2;
        if (start > end)
        {
            pr_err("Too small memory size %x!\n", (u32)size);
            ret = -EINVAL;
            break;
        }
    }

    return ret;
}

static int rpmsg_irq_handler(void *arg)
{
    u32                              idx;
    struct sstar_riscv_virtio_vproc *vproc = (struct sstar_riscv_virtio_vproc *)arg;

    DEFINE_WAIT(wait);
    while (1)
    {
        if (kthread_should_stop())
            break;

        prepare_to_wait(&vproc->ivdev[0].wq, &wait, TASK_UNINTERRUPTIBLE);
        idx = in_idx;
        if (idx == out_idx)
            schedule_timeout(60 * HZ);
        finish_wait(&vproc->ivdev[0].wq, &wait);

        while (out_idx != idx)
        {
            blocking_notifier_call_chain(&(rpmsg_mbox.notifier), 0, NULL);
            out_idx++;
        }
    }
    return 0;
}

int sstar_riscv_register_virtio(struct platform_device *pdev)
{
    struct sstar_riscv_virtio_vproc *rpdev;
    struct device_node *             intr_node;
    struct irq_domain *              intr_domain;
    struct irq_fwspec                fwspec;
    unsigned int                     virq_num;
    int                              ret = 0;

    BLOCKING_INIT_NOTIFIER_HEAD(&(rpmsg_mbox.notifier));

    rpdev = &sstar_riscv_virtio_vproc;
    if (rpdev->active)
    {
        pr_err("%s: virtio is active already!\n", __FUNCTION__);
        return 0;
    }

    intr_node   = of_find_compatible_node(NULL, NULL, "sstar,main-intc");
    intr_domain = irq_find_host(intr_node);
    if (!intr_domain)
        return -ENXIO;

    fwspec.param_count = 3;
    fwspec.param[0]    = 0; // GIC_SPI
    fwspec.param[1]    = INT_FIQ_HST0_TO_HST1;
    fwspec.param[2]    = IRQ_TYPE_EDGE_RISING;
    fwspec.fwnode      = of_node_to_fwnode(intr_node);
    virq_num           = irq_create_fwspec_mapping(&fwspec);

    rpdev->vdev_nums = 1;
    ret              = set_vring_phy_buf(NULL, rpdev, rpdev->vdev_nums);
    if (ret)
    {
        pr_err("No vring buffer.\n");
        return -ENOMEM;
    }

    pr_debug("%s rpdev%d vdev%d: vring0 0x%llx, vring1 0x%llx\n", __func__, 0, rpdev->vdev_nums,
             rpdev->ivdev[0].vring[0], rpdev->ivdev[0].vring[1]);
    rpdev->ivdev[0].vdev.id.device   = VIRTIO_ID_RPMSG;
    rpdev->ivdev[0].vdev.id.vendor   = (RPMsg_Device_RISCV << 16) | 0x0;
    rpdev->ivdev[0].vdev.config      = &sstar_riscv_virtio_config_ops;
    rpdev->ivdev[0].vdev.dev.parent  = &pdev->dev;
    rpdev->ivdev[0].vdev.dev.release = sstar_riscv_virtio_vproc_release;
    rpdev->ivdev[0].base_vq_id       = 0;
    rpdev->ivdev[0].virq_num         = virq_num;
    init_waitqueue_head(&rpdev->ivdev[0].wq);
    rpdev->ivdev[0].task = kthread_create(rpmsg_irq_handler, rpdev, "rpmsg_irq/%d", 0);
    if (IS_ERR(rpdev->ivdev[0].task))
    {
        pr_err("%s failed to create irq worker for vdev %d:%d, err %ld", __func__, 0, 0, PTR_ERR(rpdev->ivdev[0].task));
        return PTR_ERR(rpdev->ivdev[0].task);
    }
    set_user_nice(rpdev->ivdev[0].task, MIN_NICE);
    wake_up_process(rpdev->ivdev[0].task);

    ret = request_irq(virq_num, sstar_riscv_virtio_isr, IRQF_TRIGGER_RISING | IRQF_SHARED, "rtos-rpmsg", rpdev);
    if (ret)
    {
        kthread_stop(rpdev->ivdev[0].task);
        pr_err("%s: register interrupt %d failed\n", __FUNCTION__, INT_FIQ_HST0_TO_HST1);
        return ret;
    }
    irq_set_affinity_hint(virq_num, cpu_online_mask);

    ret = register_virtio_device(&rpdev->ivdev[0].vdev);
    if (ret)
    {
        kthread_stop(rpdev->ivdev[0].task);
        irq_set_affinity_hint(virq_num, NULL);
        free_irq(virq_num, rpdev);
        pr_err("%s failed to register rpdev: %d\n", __func__, ret);
        return ret;
    }
    rpdev->active = true;
    return ret;
}

int sstar_riscv_unregister_virtio_early(void)
{
    struct sstar_riscv_virtio_vproc *rpdev;
    rpmsg_device_type_t              type;
    int                              dev_id;

    rpdev = &sstar_riscv_virtio_vproc;

    if (!rpdev->active)
        return 0;
    irq_set_affinity_hint(rpdev->ivdev[0].virq_num, NULL);
    free_irq(rpdev->ivdev[0].virq_num, rpdev);
    kthread_stop(rpdev->ivdev[0].task);

    type   = rpdev->ivdev[0].vdev.id.vendor >> 16;
    dev_id = rpdev->ivdev[0].vdev.id.vendor & 0xffff;
    RPMsgDualosDestroyRProc(type, dev_id);
    return 0;
}

int sstar_riscv_unregister_virtio_late(void)
{
    struct sstar_riscv_virtio_vproc *rpdev;

    rpdev = &sstar_riscv_virtio_vproc;

    if (!rpdev->active)
        return 0;

    unregister_virtio_device(&rpdev->ivdev[0].vdev);
    sstar_riscv_reset_notify_state();
    rpdev->active = false;
    memset(rpdev, 0, sizeof(*rpdev));
    return 0;
}

int sstar_riscv_unregister_virtio(void)
{
    int ret;

    ret = sstar_riscv_unregister_virtio_early();
    if (ret)
        return ret;
    return sstar_riscv_unregister_virtio_late();
}

int sstar_riscv_virtio_wait_alive(u32 msec)
{
    interos_call_mbox_args_t *ptr_mbox_args;
    u32                       marker;
    u32                       timeout = 0;

    ptr_mbox_args = (interos_call_mbox_args_t *)(BASE_REG_MAILBOX_PA + BK_REG(0x60) + IO_OFFSET);

    do
    {
        marker = (ptr_mbox_args->arg0_h << 16) + ptr_mbox_args->arg0_l;
        if (marker == ('L' << 24 | 'I' << 16 | 'V' << 8 | 'E'))
        {
            return 1;
        }

        msleep(10);
        timeout += 10;
    } while (timeout < msec);

    return 0;
}

int sstar_riscv_virtio_shm_init(void)
{
    interos_call_mbox_args_t *ptr_mbox_args;
    u32                       marker;
    int                       count = 100;

    ptr_mbox_args         = (interos_call_mbox_args_t *)(BASE_REG_MAILBOX_PA + BK_REG(0x60) + IO_OFFSET);
    ptr_mbox_args->arg0_l = 0;
    ptr_mbox_args->arg0_h = 0;
    ptr_mbox_args->ret_l  = 0;
    ptr_mbox_args->ret_h  = 0;

    if (sstar_riscv_virtio_notify_mutex_inited == 0)
    {
        mutex_init(&sstar_riscv_virtio_notify_mutex);
        sstar_riscv_virtio_notify_mutex_inited = 1;
    }

    sstar_riscv_virtio_notify(NULL);

    while (count > 0)
    {
        marker = (ptr_mbox_args->arg0_h << 16) + ptr_mbox_args->arg0_l;
        if (marker == 0xf3f2f1f0)
            break;
        udelay(1000);
        --count;
    }

    if (marker == 0xf3f2f1f0)
    {
        u64 ram_base;

        ram_base = drv_riscv_get_ram_base();
        sstar_riscv_virtio_share_area =
            (u32)((ptr_mbox_args->ret_h << 16) + ptr_mbox_args->ret_l) + (ram_base - 0x10000000);
    }
    else
    {
        pr_err("Failed to get address of rpmsg share area\n");
        return -ENODEV;
    }
    printk(KERN_INFO "address of rpmsg share area:0x%llx,0x%x,%lu\n", sstar_riscv_virtio_share_area,
           (u32)((ptr_mbox_args->ret_h << 16) + ptr_mbox_args->ret_l), RPMSG_RING_SIZE);
    return 0;
}
