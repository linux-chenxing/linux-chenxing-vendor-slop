/*
 * drv_riscv.c - Sigmastar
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

#include <linux/clk.h>
#include <linux/err.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/notifier.h>
#include <linux/version.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_device.h>
#include <linux/of_irq.h>
#include <linux/platform_device.h>
#include <linux/delay.h>
#include <linux/mutex.h>
#include "ms_platform.h"
#include "registers.h"
#include "ms_msys.h"
#include "rpmsg_dualos.h"
#include "drv_dualos.h"
#include "drv_riscv.h"
#include "drv_riscv_virtio.h"
#include "hal_bdma.h"
#include "drv_miu.h"

#define RISCV_MODE_HALT 1
#define RISCV_MODE_DRAM 2
#define RISCV_MODE_TCM  3

#define RISCV_TCM_MAX_SIZE 0x2000 // 8KB

#define RISCVFW_RUN_ADDR (0x06800000)

static struct sstar_riscv *sstar_riscv_instance = NULL;

struct sstar_riscv
{
    struct device *         sysdev;
    struct platform_device *pdev;
    struct mutex            mutex;
    int                     resume_req;
    struct semaphore        resume_task_wait;
    struct task_struct *    resume_task;
    struct semaphore        reset_riscv_task_wait;
    struct task_struct *    reset_riscv_task;
    struct clk *            clk;
    u8                      mode;
    bool                    reload;
    bool                    interos_epoch_inited;
    void *                  buffer;
};

static void sstar_riscv_mask_intr(void);
static void sstar_riscv_reset(struct sstar_riscv *sstar_riscv);
static int  sstar_riscv_reload(const char *path);
static int  sstar_riscv_powersave(const char *path, void *buffer);
static void sstar_riscv_powersave_setup(struct sstar_riscv *sstar_riscv);
static void sstar_riscv_setup(struct sstar_riscv *sstar_riscv, u64 u64RunAddr);
static void sstar_riscv_start(struct sstar_riscv *sstar_riscv);
u64         drv_riscv_get_arch_time_us(void);

void drv_riscv_bdma_reset(void)
{
    SETREG32(GET_REG_ADDR(BASE_REG_PIU_PA, 0x0d), 0x0002);
    sstar_miu_module_reset_byid(MIU_CLIENTW_BDMA2, 1);
    sstar_miu_module_reset_byid(MIU_CLIENTW_BDMA2, 2);
    CLRREG32(GET_REG_ADDR(BASE_REG_PIU_PA, 0x0d), 0x0002);
    // bdma mcm
    CLRREG16(GET_REG_ADDR(BASE_REG_MCM_SC_GP_PA, 0x09), 0xFF00);

    CLRREG16(GET_REG_ADDR(BASE_REG_BDMA4_PA, 0x03), 0x0002);
    SETREG16(GET_REG_ADDR(BASE_REG_BDMA4_PA, 0x01), 0x0004);
    SETREG16(GET_REG_ADDR(BASE_REG_BDMA4_PA, 0x01), 0x0008);

    CLRREG16(GET_REG_ADDR(BASE_REG_BDMA5_PA, 0x03), 0x0002);
    SETREG16(GET_REG_ADDR(BASE_REG_BDMA5_PA, 0x01), 0x0004);
    SETREG16(GET_REG_ADDR(BASE_REG_BDMA5_PA, 0x01), 0x0008);

    CLRREG16(GET_REG_ADDR(BASE_REG_BDMA6_PA, 0x03), 0x0002);
    SETREG16(GET_REG_ADDR(BASE_REG_BDMA6_PA, 0x01), 0x0004);
    SETREG16(GET_REG_ADDR(BASE_REG_BDMA6_PA, 0x01), 0x0008);

    CLRREG16(GET_REG_ADDR(BASE_REG_BDMA7_PA, 0x03), 0x0002);
    SETREG16(GET_REG_ADDR(BASE_REG_BDMA7_PA, 0x01), 0x0004);
    SETREG16(GET_REG_ADDR(BASE_REG_BDMA7_PA, 0x01), 0x0008);
    // bdma mcm
    SETREG16(GET_REG_ADDR(BASE_REG_MCM_SC_GP_PA, 0x09), 0xF000);
}

u64 drv_riscv_get_ram_base(void)
{
    u32 offset;
    u64 addr;

    offset = INREG32(GET_REG_ADDR(BASE_REG_PM_RISCV_0, 0x54));
    addr   = offset << 4;
    addr += MIU0_LOW_BASE;
    return addr;
}

bool drv_riscv_is_running(void)
{
    u16 value;

    value = INREG16(BASE_REG_PM_TOP_PA + REG_ID_35);
    return value & 0x1 ? true : false;
}

static int sstar_riscv_rpmsg_init(struct sstar_riscv *sstar_riscv, int resume)
{
    int ret;

    ret = sstar_riscv_virtio_wait_alive(2000);
    if (!ret)
    {
        pr_err("%s: wait for riscv virtio timeout\n", __FUNCTION__);
        return -ETIMEDOUT;
    }

    ret = sstar_riscv_virtio_shm_init();
    if (ret)
    {
        pr_err("%s: failed to get shm memory\n", __FUNCTION__);
        return ret;
    }

    ret = sstar_riscv_register_virtio(sstar_riscv->pdev);
    if (ret)
    {
        pr_err("%s: failed to register virtio\n", __FUNCTION__);
        return ret;
    }

    if (resume)
        wait_for_device_probe();

    ret = dualos_rpmsg_wait_remote_device(RPMsg_Device_RISCV, 0, 5000);
    if (ret)
    {
        pr_err("%s: wait for remote device timeout", __FUNCTION__);
        sstar_riscv_unregister_virtio();
        return ret;
    }

    if (sstar_riscv->interos_epoch_inited)
        ret = interos_epoch_init(false);
    else
        ret = interos_epoch_init(true);

    if (ret)
    {
        pr_err("%s: failed to initialize epoch", __FUNCTION__);
        interos_epoch_deinit();
        sstar_riscv_unregister_virtio();
        return ret;
    }

    sstar_riscv->interos_epoch_inited = true;

    interos_epoch_unfreeze();

    return 0;
}

static int sstar_riscv_rpmsg_deinit(void)
{
    int ret;

    ret = interos_epoch_freeze(2000);
    if (ret)
    {
        pr_err("%s: failed to freeze epoch\n", __FUNCTION__);
        return ret;
    }

    interos_epoch_deinit();

    ret = sstar_riscv_unregister_virtio();
    if (ret)
    {
        pr_err("%s: failed to unregister virtio\n", __FUNCTION__);
        return ret;
    }

    return 0;
}

static int sstar_riscv_reset_riscv_task(void *priv)
{
    struct sstar_riscv *sstar_riscv = priv;
    int                 ret;
    unsigned long       timeout = msecs_to_jiffies(5 * 1000);

    while (1)
    {
        if (kthread_should_stop())
            break;

        ret = down_timeout(&sstar_riscv->reset_riscv_task_wait, timeout);
        if (ret)
            continue;

        if (kthread_should_stop())
            break;

        mutex_lock(&sstar_riscv->mutex);

        if (sstar_riscv->mode == RISCV_MODE_HALT)
        {
            mutex_unlock(&sstar_riscv->mutex);
            continue;
        }

        ret = sstar_riscv_rpmsg_deinit();
        if (ret)
        {
            mutex_unlock(&sstar_riscv->mutex);
            continue;
        }

        sstar_riscv_reset(sstar_riscv);
        sstar_riscv_mask_intr();
        sstar_riscv_setup(sstar_riscv, RISCVFW_RUN_ADDR);
        // Set a flag to indicate that this reset riscv request was triggered by riscv rtos
        OUTREG16(GET_REG_ADDR(BASE_REG_PM_POR_PA, 0x03), 0x1);
        sstar_riscv_start(sstar_riscv);
        sstar_riscv->mode = RISCV_MODE_DRAM;

        ret = sstar_riscv_rpmsg_init(sstar_riscv, 0);
        if (ret)
        {
            mutex_unlock(&sstar_riscv->mutex);
            continue;
        }

        mutex_unlock(&sstar_riscv->mutex);
    }

    return 0;
}

u64 drv_riscv_reset_riscv(u64 arg0, u64 arg1, u64 arg2, u64 arg3)
{
    struct sstar_riscv *sstar_riscv = sstar_riscv_instance;

    if (!sstar_riscv || sstar_riscv->mode == RISCV_MODE_HALT)
        return 0;

    smp_mb();
    up(&sstar_riscv->reset_riscv_task_wait);

    return 0;
}

static ssize_t sstar_riscv_reset_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    int                 ret;
    u32                 value;
    struct sstar_riscv *sstar_riscv = (struct sstar_riscv *)dev_get_drvdata(dev);

    ret = kstrtou32(buf, 0, &value);
    if (ret)
        return ret;

    if (value != 1 && value != 2 && value != 3)
    {
        pr_err("usage:\n");
        pr_err("echo 1: reset riscv\n");
        pr_err("echo 2:  stop riscv\n");
        pr_err("echo 3: reset riscv to powersave\n");
        return count;
    }

    if (value == 2 && sstar_riscv->mode == RISCV_MODE_HALT)
        return count;

    mutex_lock(&sstar_riscv->mutex);

    if (sstar_riscv->mode != RISCV_MODE_HALT)
    {
        ret = sstar_riscv_rpmsg_deinit();
        if (ret)
            goto out;

        sstar_riscv_reset(sstar_riscv);
        sstar_riscv_mask_intr();
        sstar_riscv->mode = RISCV_MODE_HALT;
    }

    if (value == 1)
    {
        sstar_riscv_setup(sstar_riscv, RISCVFW_RUN_ADDR);
        sstar_riscv_start(sstar_riscv);
        sstar_riscv->mode = RISCV_MODE_DRAM;

        ret = sstar_riscv_rpmsg_init(sstar_riscv, 0);
    }
    else if ((value == 3) && (sstar_riscv->buffer))
    {
        sstar_riscv_powersave_setup(sstar_riscv);
        sstar_riscv_start(sstar_riscv);
        sstar_riscv->mode = RISCV_MODE_TCM;
    }

out:
    mutex_unlock(&sstar_riscv->mutex);
    return ret ? ret : count;
}

DEVICE_ATTR(reset, 0220, NULL, sstar_riscv_reset_store);

static ssize_t sstar_riscv_reload_store(struct device *dev, struct device_attribute *attr, const char *buf,
                                        size_t count)
{
    char                riscvfw_path[64] = {0};
    int                 ret;
    struct sstar_riscv *sstar_riscv = (struct sstar_riscv *)dev_get_drvdata(dev);

    sscanf(buf, "%63s", riscvfw_path);

    ret = sstar_riscv_reload(riscvfw_path);
    if (ret)
    {
        pr_err("reload riscv fail, ret %d\n", ret);
        return ret;
    }
    sstar_riscv->reload = true;

    return count;
}

DEVICE_ATTR(reload, 0220, NULL, sstar_riscv_reload_store);

static ssize_t sstar_riscv_powersave_store(struct device *dev, struct device_attribute *attr, const char *buf,
                                           size_t count)
{
    int                 ret;
    char                riscvfw_path[64] = {0};
    struct sstar_riscv *sstar_riscv      = (struct sstar_riscv *)dev_get_drvdata(dev);

    sscanf(buf, "%63s", riscvfw_path);

    if (!sstar_riscv->buffer)
    {
        sstar_riscv->buffer = kmalloc(RISCV_TCM_MAX_SIZE, GFP_KERNEL);
        if (!sstar_riscv->buffer)
        {
            pr_err("riscv powersave image buffer alloc fail\n");
            return count;
        }
    }

    ret = sstar_riscv_powersave(riscvfw_path, sstar_riscv->buffer);
    if (ret)
    {
        pr_err("riscv load powersave image fail\n");
        return count;
    }

    return count;
}

DEVICE_ATTR(powersave, 0220, NULL, sstar_riscv_powersave_store);
static ssize_t sstar_riscv_timestamp_store(struct device *dev, struct device_attribute *attr, const char *buf,
                                           size_t count)
{
    return count;
}

static ssize_t sstar_riscv_timestamp_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    u64 timestamp = 0;

    timestamp = drv_riscv_get_arch_time_us();
    return sprintf(buf, "timestamp:%lldus,%lldms\n", timestamp, (timestamp / 1000));
}

DEVICE_ATTR(timestamp, 0644, sstar_riscv_timestamp_show, sstar_riscv_timestamp_store);

static int sstar_riscv_resume_task(void *priv)
{
    struct sstar_riscv *sstar_riscv = priv;
    int                 ret;
    unsigned long       timeout = msecs_to_jiffies(5 * 1000);

    while (1)
    {
        if (kthread_should_stop())
            break;

        ret = down_timeout(&sstar_riscv->resume_task_wait, timeout);
        if (ret)
            continue;

        if (kthread_should_stop())
            break;

        if (!sstar_riscv->resume_req)
            continue;

        sstar_riscv->mode = RISCV_MODE_DRAM;

        ret = sstar_riscv_rpmsg_init(sstar_riscv, 1);
        if (ret)
            continue;

        sstar_riscv->resume_req = 0;
        continue;
    }

    return 0;
}

static int sstar_riscv_probe(struct platform_device *pdev)
{
    struct sstar_riscv *sstar_riscv;
    struct device *     sysdev;
    int                 ret;
    struct task_struct *task;
    struct clk *        clk;

    sstar_riscv = kzalloc(sizeof(struct sstar_riscv), GFP_KERNEL);
    mutex_init(&sstar_riscv->mutex);
    sema_init(&sstar_riscv->resume_task_wait, 0);
    sema_init(&sstar_riscv->reset_riscv_task_wait, 0);
    sstar_riscv->pdev                 = pdev;
    sstar_riscv->mode                 = RISCV_MODE_DRAM;
    sstar_riscv->interos_epoch_inited = false;

    clk = of_clk_get(pdev->dev.of_node, 0);
    if (IS_ERR(clk))
    {
        pr_err("%s: failed to get clk", __FUNCTION__);
        kfree(sstar_riscv);
        return PTR_ERR(clk);
    }
    sstar_riscv->clk = clk;

    ret = clk_prepare(sstar_riscv->clk);
    if (ret)
    {
        pr_err("%s: failed to prepare clk", __FUNCTION__);
        clk_put(sstar_riscv->clk);
        kfree(sstar_riscv);
        return ret;
    }

    ret = clk_enable(sstar_riscv->clk);
    if (ret)
    {
        pr_err("%s: failed to enable clk", __FUNCTION__);
        clk_unprepare(sstar_riscv->clk);
        clk_put(sstar_riscv->clk);
        kfree(sstar_riscv);
        return ret;
    }

    task = kthread_create(sstar_riscv_resume_task, sstar_riscv, "riscv_resume_task");
    if (IS_ERR(task))
    {
        pr_err("%s: failed to create resume task\n", __FUNCTION__);
        clk_unprepare(sstar_riscv->clk);
        clk_put(sstar_riscv->clk);
        kfree(sstar_riscv);
        return PTR_ERR(task);
    }
    wake_up_process(task);
    sstar_riscv->resume_task = task;

    task = kthread_create(sstar_riscv_reset_riscv_task, sstar_riscv, "riscv_reset_riscv_task");
    if (IS_ERR(task))
    {
        pr_err("%s: failed to create reset riscv task\n", __FUNCTION__);
        kthread_stop(sstar_riscv->resume_task);
        clk_unprepare(sstar_riscv->clk);
        clk_put(sstar_riscv->clk);
        kfree(sstar_riscv);
        return PTR_ERR(task);
    }
    wake_up_process(task);
    sstar_riscv->reset_riscv_task = task;

    sysdev = device_create(msys_get_sysfs_class(), NULL, MKDEV(0, 0), NULL, "riscv");
    if (IS_ERR(sysdev))
    {
        kthread_stop(sstar_riscv->reset_riscv_task);
        kthread_stop(sstar_riscv->resume_task);
        clk_unprepare(sstar_riscv->clk);
        clk_put(sstar_riscv->clk);
        kfree(sstar_riscv);
        return PTR_ERR(sysdev);
    }
    sstar_riscv->sysdev = sysdev;
    dev_set_drvdata(sstar_riscv->sysdev, (void *)sstar_riscv);

    ret = device_create_file(sstar_riscv->sysdev, &dev_attr_reset);
    if (ret)
    {
        pr_err("%s: failed to create reset file", __FUNCTION__);
        device_unregister(sysdev);
        kthread_stop(sstar_riscv->reset_riscv_task);
        kthread_stop(sstar_riscv->resume_task);
        clk_unprepare(sstar_riscv->clk);
        clk_put(sstar_riscv->clk);
        kfree(sstar_riscv);
        return ret;
    }

    device_create_file(sstar_riscv->sysdev, &dev_attr_reload);
    device_create_file(sstar_riscv->sysdev, &dev_attr_powersave);

    platform_set_drvdata(pdev, sstar_riscv);

    sstar_riscv_instance = sstar_riscv;

    if (!drv_riscv_is_running())
    {
        sstar_riscv->mode = RISCV_MODE_HALT;
        return 0;
    }

    ret = sstar_riscv_register_virtio(pdev);
    if (ret)
    {
        pr_err("%s: failed to register virtio", __FUNCTION__);
        return 0;
    }

    ret = dualos_rpmsg_wait_remote_device(RPMsg_Device_RISCV, 0, 1000);
    if (ret)
    {
        pr_err("%s: wait for remote device timeout", __FUNCTION__);
        sstar_riscv_unregister_virtio();
        return 0;
    }

    sstar_riscv->interos_epoch_inited = true;

    return 0;
}

static u32 sstar_get_remap_offset(u64 addr, u32 region_start)
{
    u64 offset, offset2;

    offset  = addr - region_start;
    offset2 = (offset + 0x10000000) >> 4;
    return (u32)(offset2 & 0xFFFFFFFF);
}

static void sstar_riscv_reset(struct sstar_riscv *sstar_riscv)
{
    int  loop;
    bool done;

    // clear riscv reset mask
    CLRREG16(GET_REG_ADDR(BASE_REG_PM_SLEEP_PA, 0x67), BIT13);

    // clear reset flag register
    OUTREG16(BASE_REG_PM_POR_PA + REG_ID_03, 0x0);
    OUTREG16(BASE_REG_PM_POR_PA + REG_ID_06, 0x0);

    // Step1
    SETREG16(BASE_REG_RIU_DBG_PA + REG_ID_02, BIT0);
    SETREG16(BASE_REG_PM_RIU_DBG_PA + REG_ID_02, BIT0);

    // miu clk gating
    SETREG16(BASE_REG_MIU_GRP_SC1 + REG_ID_6B, BIT9);
    // Step2
    CLRREG16(BASE_REG_MIU_GRP_SC1 + REG_ID_6C, BIT10);
    CLRREG16(BASE_REG_MIU_GRP_SC1 + REG_ID_6D, BIT10);
    CLRREG16(BASE_REG_MIU_GRP_SC1 + REG_ID_6E, BIT10);
    SETREG16(BASE_REG_MIU_GRP_SC1 + REG_ID_43, BIT0);
    SETREG16(BASE_REG_MIU_GRP_SC1 + REG_ID_13, BIT0);

    // Step3
    SETREG16(BASE_REG_MIU_EFFI_SC1 + REG_ID_1A, BIT0);
    SETREG16(BASE_REG_MIU_EFFI_SC1 + REG_ID_2A, BIT0);
    // miu clk gating
    CLRREG16(BASE_REG_MIU_GRP_SC1 + REG_ID_6B, BIT9);

    // Step4
    CLRREG16(BASE_REG_SC_GP_CTRL_PA + REG_ID_35, BIT0);

    // Step5
    CLRREG16(BASE_REG_PM_TOP_PA + REG_ID_35, BIT2 | BIT3 | BIT6);

    // Step6
    CLRREG16(BASE_REG_PM_TOP_PA + REG_ID_35, BIT1);

    // Step7
    CLRREG16(BASE_REG_PM_TOP_PA + REG_ID_35, BIT0);

    // Step8
    loop = 100; // 100ms timeout
    done = false;
    while (loop)
    {
        if (INREG16(BASE_REG_MIU_EFFI_SC1 + REG_ID_30) & BIT10)
        {
            loop--;
            mdelay(1);
            continue;
        }

        if (INREG16(BASE_REG_MIU_EFFI_SC1 + REG_ID_31) & BIT10)
        {
            loop--;
            mdelay(1);
            continue;
        }

        done = true;
        break;
    }

    if (!done)
    {
        pr_err("Failed to wait cmd clean done\n");
        return;
    }
    hal_bdma_reset();
    drv_riscv_bdma_reset();

    // miu clk gating
    SETREG16(BASE_REG_MIU_GRP_SC1 + REG_ID_6B, BIT9);
    // Step9
    CLRREG16(BASE_REG_MIU_EFFI_SC1 + REG_ID_1A, BIT0);
    CLRREG16(BASE_REG_MIU_EFFI_SC1 + REG_ID_2A, BIT0);
    // miu clk gating
    CLRREG16(BASE_REG_MIU_GRP_SC1 + REG_ID_6B, BIT9);

    // Step10
    SETREG16(BASE_REG_PM_TOP_PA + REG_ID_35, BIT1);

    // Step11
    SETREG16(BASE_REG_SC_GP_CTRL_PA + REG_ID_35, BIT0);

    // Step12
    SETREG16(BASE_REG_PM_TOP_PA + REG_ID_35, BIT2 | BIT3 | BIT6);

    // miu clk gating
    SETREG16(BASE_REG_MIU_GRP_SC1 + REG_ID_6B, BIT9);
    // Step13
    SETREG16(BASE_REG_MIU_GRP_SC1 + REG_ID_6C, BIT10);
    SETREG16(BASE_REG_MIU_GRP_SC1 + REG_ID_6D, BIT10);
    SETREG16(BASE_REG_MIU_GRP_SC1 + REG_ID_6E, BIT10);
    SETREG16(BASE_REG_MIU_GRP_SC1 + REG_ID_43, BIT0);
    SETREG16(BASE_REG_MIU_GRP_SC1 + REG_ID_13, BIT0);
    // miu clk gating
    CLRREG16(BASE_REG_MIU_GRP_SC1 + REG_ID_6B, BIT9);

    // Step14
    CLRREG16(BASE_REG_RIU_DBG_PA + REG_ID_02, BIT0);
    CLRREG16(BASE_REG_PM_RIU_DBG_PA + REG_ID_02, BIT0);

    return;
}

static void sstar_riscv_start(struct sstar_riscv *sstar_riscv)
{
    if (sstar_riscv->clk)
    {
        clk_enable(sstar_riscv->clk);
        udelay(100);
    }

    // Set a flag to indicate that linux has been reset riscv
    OUTREG16(BASE_REG_PM_POR_PA + REG_ID_06, 0x1);

    sstar_riscv->reload = false;
    // Step15
    SETREG16(BASE_REG_PM_TOP_PA + REG_ID_35, BIT0);
}

#if 0
static void TurnOnISOFlow(void)
{
    u8  timeout;
    u8  retry_time = 0;
    u16 reg;

    OUTREG16(0x1F0068CC, 0x62);
    OUTREG16(0x1F0068d0, 0x00);
retry:
    if (retry_time > 20)
    {
        printk("RTC timeout-\n");
        return;
    }
    timeout = 100;
    OUTREG8(0x1F0068C8, 0x01);
    while ((INREG8(0x1F0068C4) & 0x01) && (--timeout))
    {
        udelay(100);
    }
    if (timeout == 0)
    {
        retry_time += 1;
        goto retry;
    }

    if (retry_time)
    {
        reg = INREG8(0x1F0068D4);
        OUTREG8(0x1F0068D4, reg | (0x1));
    }
    timeout = 100;
    // Turn-on ISO flow
    OUTREG8(0x1F0068C0, 0x01);
    while ((!(INREG8(0x1F0068C4) & 0x01)) && (--timeout))
    {
        udelay(100);
    }
    if (timeout == 0)
    {
        retry_time += 1;
        goto retry;
    }

    timeout = 100;
    OUTREG8(0x1F0068C8, 0x01);
    while ((INREG8(0x1F0068C4) & 0x01) && (--timeout))
    {
        udelay(100);
    }
    if (timeout == 0)
    {
        retry_time += 1;
        goto retry;
    }

    reg = INREG8(0x1F0068D4);
    if ((retry_time) && (reg & 0x1))
    {
        OUTREG8(0x1F0068D4, reg & ~(0x1));
    }
}
#endif

static void sstar_riscv_setup(struct sstar_riscv *sstar_riscv, u64 u64RunAddr)
{
    u32 offset;

    // Debug uart
    // OUTREGMSK16(GET_REG_ADDR(BASE_REG_CHIPTOP_PA, 0x59), 0xE, 0xF);

    // clk
    SETREG16(GET_REG_ADDR(BASE_REG_PM_SLEEP_PA, 0x23), BIT15); // glitch select
    OUTREGMSK16(GET_REG_ADDR(BASE_REG_PM_SLEEP_PA, 0x23), (0x00 << 10), 0x7C00);
    SETREG16(GET_REG_ADDR(BASE_REG_PM_SLEEP_PA, 0x20), BIT7);

    // switch to xtal
    CLRREG16(GET_REG_ADDR(BASE_REG_PM_TOP_PA, 0x5F), BIT8);
    CLRREG16(GET_REG_ADDR(BASE_REG_PM_TOP_PA, 0x5E), BIT0);

    SETREG16(GET_REG_ADDR(BASE_REG_PM_SLEEP_PA, 0x29), BIT12); // cm4_sw_rstz
    // SETREG16(GET_REG_ADDR(BASE_REG_RTCPWC_PA, 0x28), BIT1); // mcu51_on
    // TurnOnISOFlow();

    // enable all riscv related clocks
    OUTREGMSK16(GET_REG_ADDR(BASE_REG_PM_TOP_PA, 0x36), 0xF, 0xF);

    // clear itcm and dtcm mode
    OUTREG32(GET_REG_ADDR(BASE_REG_PM_RISCV_0, 0x18), 0x0);
    OUTREG32(GET_REG_ADDR(BASE_REG_PM_RISCV_0, 0x22), 0x0);

    // set boot addr
    OUTREG16(GET_REG_ADDR(BASE_REG_PM_TOP_PA, 0x39), 0x1000);
    OUTREG16(GET_REG_ADDR(BASE_REG_PM_TOP_PA, 0x38), 0x0000);

    // remap
    OUTREG32(GET_REG_ADDR(BASE_REG_PM_RISCV_0, 0x52), 0x10000000);
    OUTREG32(GET_REG_ADDR(BASE_REG_PM_RISCV_0, 0x53), 0x20000000 - 1);

    offset = sstar_get_remap_offset(u64RunAddr, (u32)0x10000000);
    OUTREG32(GET_REG_ADDR(BASE_REG_PM_RISCV_0, 0x54), offset);

    OUTREG32(GET_REG_ADDR(BASE_REG_PM_RISCV_0, 0x51), 0x1);

    // remap
    OUTREG32(GET_REG_ADDR(BASE_REG_PM_RISCV_0, 0x56), 0x90000000);
    OUTREG32(GET_REG_ADDR(BASE_REG_PM_RISCV_0, 0x57), (0xA0000000 - 1));

    offset = sstar_get_remap_offset(u64RunAddr, (u32)0x90000000);
    OUTREG32(GET_REG_ADDR(BASE_REG_PM_RISCV_0, 0x58), offset);

    OUTREG32(GET_REG_ADDR(BASE_REG_PM_RISCV_0, 0x55), 0x1);

    // set str flag
    if (!sstar_riscv->reload)
        OUTREG32(GET_REG_ADDR(BASE_REG_PM_RISCV_0, 0x70), 0x1);
    else
        OUTREG32(GET_REG_ADDR(BASE_REG_PM_RISCV_0, 0x70), 0x0);

    // CLK_SHUTDOWN_SUBSYS_WFI
    OUTREG32(GET_REG_ADDR(BASE_REG_PM_RISCV_0, 0x4C), 0x0);
}

#define RISCV_BDMA_CHANNEL 0

static void sstar_riscv_powersave_setup(struct sstar_riscv *sstar_riscv)
{
    u32            itcm_size;
    u32            dtcm_size;
    hal_bdma_param bdma_param;

    memset(&bdma_param, 0, sizeof(hal_bdma_param));

    // cfg itcm and dtcm mode
    OUTREG32(GET_REG_ADDR(BASE_REG_PM_RISCV_0, 0x18), 0x2);
    OUTREG32(GET_REG_ADDR(BASE_REG_PM_RISCV_0, 0x22), 0x2);

    itcm_size = ((riscv_powersave_header_t *)sstar_riscv->buffer)->text_size;
    dtcm_size = ((riscv_powersave_header_t *)sstar_riscv->buffer)->data_size;

    CamOsMemFlush(sstar_riscv->buffer, ALIGN(itcm_size + dtcm_size, cache_line_size()));
    hal_bdma_initialize(RISCV_BDMA_CHANNEL);
    if (itcm_size)
    {
        bdma_param.ePathSel   = HAL_BDMA_MIU0_TO_MIU1;
        bdma_param.pSrcAddr   = virt_to_phys(sstar_riscv->buffer);
        bdma_param.pDstAddr   = 0x30000;
        bdma_param.u32TxCount = itcm_size;
        hal_bdma_transfer(RISCV_BDMA_CHANNEL, &bdma_param);
    }

    if (dtcm_size)
    {
        bdma_param.ePathSel   = HAL_BDMA_MIU0_TO_MIU1;
        bdma_param.pSrcAddr   = virt_to_phys(sstar_riscv->buffer) + itcm_size;
        bdma_param.pDstAddr   = 0x20000;
        bdma_param.u32TxCount = dtcm_size;
        hal_bdma_transfer(RISCV_BDMA_CHANNEL, &bdma_param);
    }

    // cfg boot addr
    OUTREG16(GET_REG_ADDR(BASE_REG_PM_TOP_PA, 0x38), 0x0);
    OUTREG16(GET_REG_ADDR(BASE_REG_PM_TOP_PA, 0x39), 0x3);

    // switch to fro
    SETREG16(GET_REG_ADDR(BASE_REG_PM_TOP_PA, 0x5E), BIT0);
    SETREG16(GET_REG_ADDR(BASE_REG_PM_TOP_PA, 0x5F), BIT8);

    OUTREGMSK16(GET_REG_ADDR(BASE_REG_PM_SLEEP_PA, 0x23), (0x14 << 10), 0x7C00);
    CLRREG16(GET_REG_ADDR(BASE_REG_PM_SLEEP_PA, 0x20), BIT7);
}

static int sstar_riscv_reload(const char *path)
{
    struct file *      ptFp     = NULL;
    void *             read_buf = NULL;
    loff_t             tPos;
    void *             header = NULL;
    struct riscv_image image;

    header = kmalloc(sizeof(uimage_header_t), GFP_KERNEL);
    if (header == NULL)
        return -ENOMEM;

    ptFp = filp_open(path, O_RDONLY, 0);
    if (IS_ERR(ptFp))
    {
        kfree(header);
        return -ENOENT;
    }

    tPos = ptFp->f_pos;

    kernel_read(ptFp, header, sizeof(uimage_header_t), &tPos);

    if (uimage_check_magic((uimage_header_t *)header) == 0)
    {
        filp_close(ptFp, NULL);
        kfree(header);
        return -EINVAL;
    }

    image.header_size = uimage_get_header_size();
    image.data_size   = uimage_get_size((uimage_header_t *)header);
    image.ld_addr     = uimage_get_load((uimage_header_t *)header);
    image.data_offset = image.header_size;

    // convert from MIU0_LOW_BASE based address to MIU0_BASE based address
    image.ld_addr = image.ld_addr - MIU0_LOW_BASE + MIU0_BASE;

    vfs_llseek(ptFp, image.data_offset, SEEK_SET);
    tPos = ptFp->f_pos;

    read_buf = (char *)ioremap_cache((phys_addr_t)image.ld_addr, image.data_size);

    kernel_read(ptFp, (void *)read_buf, image.data_size, &tPos);

    CamOsMemFlush((void *)read_buf, ALIGN(image.data_size, cache_line_size()));

    iounmap(read_buf);
    filp_close(ptFp, NULL);
    kfree(header);

    return 0;
}

static int sstar_riscv_powersave(const char *path, void *buffer)
{
    loff_t tPos;
#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
    mm_segment_t tFs;
#endif
    struct file *ptFp = NULL;
    u32          data_size;

#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
    tFs = get_fs();
    set_fs(KERNEL_DS);
#endif

    ptFp = filp_open(path, O_RDONLY, 0);
    if (IS_ERR(ptFp))
    {
        return -ENOENT;
    }

    tPos = ptFp->f_pos;

    vfs_read(ptFp, buffer, sizeof(riscv_powersave_header_t), &tPos);
    if (((riscv_powersave_header_t *)buffer)->magic != RISCV_POWERSAVE_MAGIC)
    {
        pr_err("riscv image magic is mismatch\n");
#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
        set_fs(tFs);
#endif
        filp_close(ptFp, NULL);
        return -EINVAL;
    }

    data_size = ((riscv_powersave_header_t *)buffer)->data_size + ((riscv_powersave_header_t *)buffer)->text_size;
    if (data_size > RISCV_TCM_MAX_SIZE)
    {
        pr_err("riscv powersave image larger than hardware suuport\n");
#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
        set_fs(tFs);
#endif
        filp_close(ptFp, NULL);
        return -EINVAL;
    }

    vfs_llseek(ptFp, 0, SEEK_SET);
    tPos = ptFp->f_pos;
    vfs_read(ptFp, buffer, data_size, &tPos);

#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
    set_fs(tFs);
#endif
    filp_close(ptFp, NULL);

    return 0;
}

static void sstar_riscv_mask_intr(void)
{
    int i;

    for (i = 0; i < 2; i++)
    {
        OUTREG16(BASE_REG_INTR_CTRL0_0_PA + BK_REG(0x04 + i), 0xFFFF);
        OUTREG16(BASE_REG_INTR_CTRL0_1_PA + BK_REG(0x04 + i), 0xFFFF);
    }

    for (i = 0; i < 4; i++)
    {
        OUTREG16(BASE_REG_INTR_CTRL0_0_PA + BK_REG(0x14 + i), 0xFFFF);
        OUTREG16(BASE_REG_INTR_CTRL0_1_PA + BK_REG(0x14 + i), 0xFFFF);
    }

    for (i = 0; i < 3; i++)
    {
        OUTREG16(BASE_REG_PM_INTR_CTRL_PA + BK_REG(0x04 + i), 0xFFFF);
        OUTREG16(BASE_REG_PM_INTR_CTRL_PA + BK_REG(0x14 + i), 0xFFFF);
    }
}

u64 drv_riscv_get_arch_time_us(void)
{
    u64 counter = 0;

    if (!(INREG16(GET_REG_ADDR(BASE_REG_PM_SLEEP_PA, 0x23)) & BIT10))
        counter = ((u64)INREG32(GET_REG_ADDR(BASE_REG_PM_RISCV_0, 0x4)) << 32)
                  | ((u64)INREG32(GET_REG_ADDR(BASE_REG_PM_RISCV_0, 0x3)));

    return counter / (12000000 / 1000 / 1000);
}
EXPORT_SYMBOL(drv_riscv_get_arch_time_us);

#ifdef CONFIG_PM_SLEEP
static void sstar_riscv_stop(struct sstar_riscv *sstar_riscv)
{
    // rstn
    CLRREG16(BASE_REG_PM_TOP_PA + REG_ID_35, BIT0);

    // mask all interrupts
    sstar_riscv_mask_intr();

    if (sstar_riscv->clk)
    {
        udelay(100);
        clk_disable(sstar_riscv->clk);
    }
}

static int sstar_riscv_suspend(struct platform_device *pdev, pm_message_t state)
{
    struct sstar_riscv *sstar_riscv = (struct sstar_riscv *)platform_get_drvdata(pdev);
    int                 timeout     = 0;
    int                 ret         = 0;

    do
    {
        if (!sstar_riscv->resume_req)
            break;
        msleep(10);
        timeout += 10;
    } while (timeout < 5000);

    if (sstar_riscv->resume_req)
        return -EBUSY;

    if (sstar_riscv->mode == RISCV_MODE_DRAM)
    {
        ret = interos_epoch_freeze(2000);
        if (ret)
        {
            pr_err("%s: failed to freeze epoch\n", __FUNCTION__);
            goto out;
        }
        interos_epoch_deinit();

        sstar_riscv_unregister_virtio_early();

        sstar_riscv_stop(sstar_riscv);
    }
out:
    return ret;
}

static int sstar_riscv_resume(struct platform_device *pdev)
{
    struct sstar_riscv *sstar_riscv = (struct sstar_riscv *)platform_get_drvdata(pdev);

    if (sstar_riscv->mode == RISCV_MODE_HALT)
        return 0;

    sstar_riscv_unregister_virtio_late();

    if (sstar_riscv->mode == RISCV_MODE_TCM)
    {
        sstar_riscv_reset(sstar_riscv);
        sstar_riscv_mask_intr();
    }
    sstar_riscv_setup(sstar_riscv, RISCVFW_RUN_ADDR);
    sstar_riscv_start(sstar_riscv);

    sstar_riscv->resume_req = 1;
    smp_mb();
    up(&sstar_riscv->resume_task_wait);
    return 0;
}
#endif

static const struct of_device_id sstar_riscv_dt_ids[] = {{
                                                             .compatible = "sstar,sstar-riscv",
                                                         },
                                                         {/* sentinel */}};

MODULE_DEVICE_TABLE(of, sstar_riscv_dt_ids);

static struct platform_driver sstar_riscv_driver = {
    .driver =
        {
            .owner          = THIS_MODULE,
            .name           = "sstar-riscv",
            .of_match_table = sstar_riscv_dt_ids,
        },
    .probe = sstar_riscv_probe,
#ifdef CONFIG_PM_SLEEP
    .suspend = sstar_riscv_suspend,
    .resume  = sstar_riscv_resume,
#endif
};

static int __init sstar_riscv_init(void)
{
    int ret;

    if (drv_riscv_is_running())
        sstar_riscv_virtio_shm_init();

    ret = platform_driver_register(&sstar_riscv_driver);
    if (ret)
        pr_err("Unable to register riscv driver\n");
    else
        pr_info("sstar riscv driver is registered\n");

    return ret;
}

MODULE_AUTHOR("SSTAR");
MODULE_DESCRIPTION("SSTAR riscv device driver");
MODULE_LICENSE("GPL");
module_init(sstar_riscv_init);
