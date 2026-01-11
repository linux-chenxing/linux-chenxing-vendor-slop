/*
 * drv_dualos.c - Sigmastar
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
 * drv_dualos.c
 *   ipc rsq with LH/RTOS
 */
#include <linux/init.h>
#include <linux/printk.h>
#include <linux/ioport.h>
#include <linux/slab.h>
#include <linux/semaphore.h>
#include <linux/delay.h>
#include <linux/ctype.h>
#include <linux/module.h>
#include <linux/io.h>
#include <linux/platform_device.h>
#include <asm/compiler.h>
#include <asm/io.h>
#include "linux/arm-smccc.h"
#include "ms_platform.h"
#include "registers.h"
#include "drv_dualos.h"
#include "interos_call.h"
#include "cam_inter_os.h"
#include "rsq.h"
#include "sw_sem.h"
#include "lock.h"
#if defined(CONFIG_SSTAR_RISCV)
#include "drv_riscv.h"
#endif

/* proc */
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include <linux/version.h>
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 12, 0)
#include <linux/sched/task.h>
#endif
#include <linux/list.h>

#define INTEROS_SC_L2R_LOG_BUF_SIZE  0xF1040000
#define INTEROS_SC_L2R_LOG_BUF_GET   0xF1040001
#define INTEROS_SC_L2R_LOG_BUF_ADDR  0xF1040002
#define INTEROS_SC_L2R_LOG_BUF_SYNC  0xF1040003
#define INTEROS_SC_R2L_LOG_WAKEUP    0xF1040004
#define INTEROS_SC_R2L_CLI_EXEC_DONE 0xF1040005
#define INTEROS_SC_R2L_RTOS_PANIC    0xF1040006

#if defined(CONFIG_SSTAR_RISCV)
#define INTEROS_SC_R2L_RESET_RISCV 0xF2040000
#endif

static int               epoch_count;
static int               epoch_freeze;
static wait_queue_head_t epoch_freeze_wq;
static struct mutex      epoch_mutex;

int  interos_epoch_ref(void);
void interos_epoch_unref(void);
int  interos_epoch_freeze(int msec);
int  interos_epoch_unfreeze(void);
void interos_epoch_deinit(void);
int  interos_epoch_init(bool init);

#if defined(CONFIG_ARCH_PCUPID)
#define EPOCH_INIT_ERR_LOG(fmt, ...) pr_err(fmt, ##__VA_ARGS__)
#else
#define EPOCH_INIT_ERR_LOG(fmt, ...) panic(fmt, ##__VA_ARGS__)
#endif

#if defined(CONFIG_SSTAR_DUALOS_DRIVER)
#include <linux/skbuff.h>
#include "sstar_rpmsg.h"
#include "rpmsg_dualos.h"
#if defined(CONFIG_ARCH_PCUPID)
#include "drv_riscv.h"
#endif

#define INTEROS_TIMEOUT (HZ * 5) // 5s
#define TX_TIMEOUT      (1000)   // 1s

struct dualos_interos_node
{
    struct rpmsg_endpoint *ept;

    spinlock_t          queue_lock;
    struct sk_buff_head queue;

    wait_queue_head_t wq;

    int          remote_addr;
    unsigned int index;

    struct mutex mutex;
    void *private;
};

static struct dualos_interos_node *default_dnode;

struct dualos_interos_node *dualos_interos_node_alloc(int local_addr, int remote_addr);
void                        dualos_interos_node_release(struct dualos_interos_node *dnode);

static DEFINE_MUTEX(_gRtkinfoWriteLock);
static DEFINE_MUTEX(_gRtkCallBackLock);
struct semaphore gRtkinfoWriteSem = __SEMAPHORE_INITIALIZER(gRtkinfoWriteSem, 0);

extern void recode_timestamp(int mark, const char *name);

static int dualos_interos_recv(struct dualos_interos_node *dnode, struct dualos_interos_datagram *data,
                               unsigned int *src, signed long timeout);
static int dualos_interos_call_to(struct dualos_interos_node *dnode, int dst, unsigned int arg0, unsigned int arg1,
                                  unsigned int arg2, unsigned int arg3, struct dualos_interos_datagram *resp);
static int dualos_interos_call(struct dualos_interos_node *dnode, unsigned int arg0, unsigned int arg1,
                               unsigned int arg2, unsigned int arg3, struct dualos_interos_datagram *resp);

static int dualos_interos_cb(struct rpmsg_device *rpdev, void *data, int len, void *priv, u32 src)
{
    struct dualos_interos_node *dnode = priv;
    struct sk_buff *            skb;

    skb = alloc_skb(len + sizeof(src), GFP_ATOMIC);
    if (!skb)
        return -ENOMEM;

    memcpy(skb_put(skb, len), data, len);
    memcpy(skb_put(skb, sizeof(src)), &src, sizeof(src));

    spin_lock(&dnode->queue_lock);
    skb_queue_tail(&dnode->queue, skb);
    spin_unlock(&dnode->queue_lock);

    wake_up_all(&dnode->wq);
    return 0;
}

static int dualos_interos_sendto(struct dualos_interos_node *dnode, int dst, char *buffer, int size, int timeout)
{
    int res;

    do
    {
        res = rpmsg_sendto(dnode->ept, buffer, size, dst);
        if (!res)
            break;

        if (res && res != -ENOMEM)
        {
            pr_err(
                "dualos node (%d) rpmsg_trysendto error %d, "
                "remote_addr=%d\n",
                dnode->remote_addr, res, dst);
            goto err;
        }
        if (timeout <= 0)
            break;
        msleep(1);
    } while (timeout--);
err:
    if (timeout <= 0)
    {
        pr_err(
            "dualos node (%d) rpmsg_trysendto timeout %d, "
            "remote_addr=%d\n",
            dnode->remote_addr, res, dst);
    }
    return res;
}

static int dualos_interos_call_to(struct dualos_interos_node *dnode, int dst, unsigned int arg0, unsigned int arg1,
                                  unsigned int arg2, unsigned int arg3, struct dualos_interos_datagram *resp)
{
    struct dualos_interos_datagram req;
    int                            ret;

    ret = interos_epoch_ref();
#ifdef CONFIG_ARCH_PCUPID
    if (ret && (arg0 != INTEROS_SC_L2R_HANDSHAKE) && (arg0 != INTEROS_SC_L2R_LOG_BUF_SIZE)
        && (arg0 != INTEROS_SC_L2R_LOG_BUF_ADDR))
#else
    if (ret && (arg0 != INTEROS_SC_L2R_HANDSHAKE) && (arg0 != INTEROS_SC_L2R_LOG_BUF_SIZE))
#endif
        return ret;

    mutex_lock(&dnode->mutex);
    memset(&req, 0, sizeof(req));
    req.header.version = SSTAR_RPMSG_DUALOS_VERSION;
    req.header.index   = dnode->index++;
    req.arg0           = arg0;
    req.arg1           = arg1;
    req.arg2           = arg2;
    req.arg3           = arg3;

    ret = dualos_interos_sendto(dnode, dst, (char *)&req, sizeof(req), TX_TIMEOUT);
    if (ret)
    {
        mutex_unlock(&dnode->mutex);
        interos_epoch_unref();
        return ret;
    }

    while (1)
    {
        ret = dualos_interos_recv(dnode, resp, NULL, INTEROS_TIMEOUT);
        if (ret == -EAGAIN)
            continue;
        else if (ret)
            goto timeout;

        if (resp->header.index != req.header.index)
        {
            pr_err(
                "dualos node (%d): index not match(%d-%d) "
                "req.arg0=0x%llx,req.arg1=0x%llx,req.arg2=0x%llx,"
                "req.arg3=0x%llx,resp.arg0=0x%llx,resp.arg1=0x%llx"
                "resp.arg2=0x%llx,resp.arg3=0x%llx\n",
                dnode->remote_addr, resp->header.index, req.header.index, req.arg0, req.arg1, req.arg2, req.arg3,
                resp->arg0, resp->arg1, resp->arg2, resp->arg3);
            continue;
        }
        break;
    }

    mutex_unlock(&dnode->mutex);
    interos_epoch_unref();
    return ret;
timeout:
    mutex_unlock(&dnode->mutex);
    pr_err(
        "dualos node (%d) interos error %d, "
        "remote_addr=%d, index=0x%x, arg0=0x%llx, "
        "arg1=0x%llx, arg2=0x%llx, arg3=0x%llx\n",
        dnode->remote_addr, ret, dst, req.header.index, req.arg0, req.arg1, req.arg2, req.arg3);
    interos_epoch_unref();
    return ret;
}

static int dualos_interos_call(struct dualos_interos_node *dnode, unsigned int arg0, unsigned int arg1,
                               unsigned int arg2, unsigned int arg3, struct dualos_interos_datagram *resp)
{
    return dualos_interos_call_to(dnode, dnode->remote_addr, arg0, arg1, arg2, arg3, resp);
}

struct dualos_interos_node *dualos_interos_node_alloc(int local_addr, int remote_addr)
{
    struct dualos_interos_node *dnode;
    struct rpmsg_channel_info   info;
    long                        res;

    dnode = kzalloc(sizeof(*dnode), GFP_KERNEL);
    if (!dnode)
    {
        pr_err("dualos_interos_node_alloc: out of memory!\n");
        return ERR_PTR(-ENOMEM);
    }
    dnode->remote_addr = remote_addr;

    init_waitqueue_head(&dnode->wq);
    spin_lock_init(&dnode->queue_lock);
    skb_queue_head_init(&dnode->queue);
    mutex_init(&dnode->mutex);

    snprintf(info.name, sizeof(info.name), "MI_EPT");
    info.src = local_addr;
    info.dst = RPMSG_ADDR_ANY;
#if defined(CONFIG_ARCH_INFINITY7) && defined(CONFIG_SSTAR_CA7_VIRTIO)
    dnode->ept = dualos_rpmsg_create_ept(RPMsg_Device_CA7, 0, dualos_interos_cb, dnode, info);
#elif defined(CONFIG_SSTAR_LH_RTOS_VIRTIO)
    dnode->ept = dualos_rpmsg_create_ept(RPMsg_Device_LH_RTOS, 0, dualos_interos_cb, dnode, info);
#elif defined(CONFIG_ARCH_PCUPID)
    dnode->ept = dualos_rpmsg_create_ept(RPMsg_Device_RISCV, 0, dualos_interos_cb, dnode, info);
#else
    dnode->ept = dualos_rpmsg_create_ept(Rpmsg_Device_SHM, 0, dualos_interos_cb, dnode, info);
#endif
    if (IS_ERR_OR_NULL(dnode->ept))
    {
        pr_err("Interos node (%d, %d) dualos_rpmsg_create_ept error\n", local_addr, remote_addr);
        res = -EINVAL;
        goto err_create_ept;
    }
    return dnode;
err_create_ept:
    kfree(dnode);
    return ERR_PTR(res);
}

void dualos_interos_node_release(struct dualos_interos_node *dnode)
{
    if (!dnode)
        return;

    if (dnode->ept)
        dualos_rpmsg_destroy_ept(dnode->ept);
    skb_queue_purge(&dnode->queue);
    kfree(dnode);
    return;
}
#endif

static int disable_rtos = 0;
#if 1
static int __init disable_rtos_func(char *str)
{
    disable_rtos = simple_strtol(str, NULL, 10);
    return 0;
}
early_param("disable_rtos", disable_rtos_func);
#else
module_param(disable_rtos, int, 0644);
MODULE_PARM_DESC(disable_rtos, "Disable RTOS IPC");
#endif

static struct file *file_open(const char *path, int flags, int rights);
static void         file_close(struct file *file);
static int          file_write(struct file *file, unsigned long long offset, unsigned char *data, unsigned int size);
static int          file_read(struct file *file, unsigned long long offset, unsigned char *data, unsigned int size);
static int          file_sync(struct file *file);
/* */
struct sstream
{
    reservoir_t *    rvr;
    struct resource *res;
    unsigned int     id;
    void *private;
};

#define SHARE_SIZE (0x1000)
static rtkinfo_t *    _rtklin  = NULL;
static struct sstream _sstr[8] = {{0}};
static u64            _rtkshare;

#if !defined(CONFIG_ARCH_PCUPID)
static struct resource *_rtkres;
#endif
struct semaphore           _interos_call_req = __SEMAPHORE_INITIALIZER(_interos_call_req, 0);
static struct task_struct *_interos_call_task;
static int                 interos_call_receiver(void *unused);
#ifdef CONFIG_SS_AMP
struct semaphore _interos_call_mbox     = __SEMAPHORE_INITIALIZER(_interos_call_mbox, 1);
struct semaphore _interos_call_resp     = __SEMAPHORE_INITIALIZER(_interos_call_resp, 0);
static int       _signal_1st_using_mbox = 1;
#endif
#if ENABLE_NBLK_CALL
struct semaphore           _interos_nblk_call_req = __SEMAPHORE_INITIALIZER(_interos_nblk_call_req, 0);
static struct task_struct *_interos_nblk_call_task;
static int                 interos_nblk_call_receiver(void *unused);
#endif

struct rsqcb
{
    struct list_head list;
    int (*rsqproc)(void *param, void *buf, int size, slot_t *slot);
    void *private;
};

LIST_HEAD(_rsqcblst);
struct rsqcb rec_rsq;
struct rsqrec
{
    struct rsqcb cb;
    char         file[32];
    reservoir_t *rvr;
    unsigned int frms;
    struct file *fp;
    long long    off;
};

#if defined(CONFIG_LH_RTOS) && defined(CONFIG_SMP)
static reroute_smc_info_t _reroute_smc_info = {.mbox_sem = __SEMAPHORE_INITIALIZER(_reroute_smc_info.mbox_sem, 1),
                                               .resp_sem = __SEMAPHORE_INITIALIZER(_reroute_smc_info.resp_sem, 0)};
#endif

typedef struct
{
    u32 id;
    u64 (*func)(u64 arg0, u64 arg1, u64 arg2, u64 arg3);
#ifdef __ADV_HYP_PROF__
    u64  count;
    char name[SYSCALL_NAME_LEN_MAX];
#endif
} stInterosSyscallEntry;

#define SYSCALL_ENTRY_MAX 64
static stInterosSyscallEntry gInterosSyscallEntry[SYSCALL_ENTRY_MAX] = {{0}};
static CamOsMutex_t          gSyscallEntryLock;
static int                   gRtosTxLogBufSize = 0;
static bool                  gRtosIsPanic;
static int                   gRtosCliExcuteCount;

#if defined(CONFIG_ARCH_PCUPID)
static char *gRtosTxLogBuf = NULL;

static int c_logshow(struct seq_file *m, void *v)
{
    int   len;
    void *new_buf;

    if (!gRtosIsPanic)
    {
        len = CamInterOsSignal(INTEROS_SC_L2R_LOG_BUF_SYNC, 0, 0, 0);

        if (len <= 0)
        {
            return 0;
        }
    }
    else
    {
        len = gRtosTxLogBufSize;
    }

    if (m->size < gRtosTxLogBufSize && (new_buf = kvmalloc(gRtosTxLogBufSize, GFP_KERNEL)))
    {
        kvfree(m->buf);
        m->size = gRtosTxLogBufSize;
        m->buf  = new_buf;
        memcpy(new_buf, gRtosTxLogBuf, len);
        m->count = len;
    }
    else
    {
        gRtosTxLogBuf[len - 1] = '\0';
        seq_printf(m, "%s", gRtosTxLogBuf);
    }

    return 0;
}
#else
static int c_logshow(struct seq_file *m, void *v)
{
    void *new_buf;

    if ((new_buf = kzalloc(gRtosTxLogBufSize, GFP_KERNEL)))
    {
        kfree(m->buf);
        m->size = gRtosTxLogBufSize;
        m->buf  = new_buf;
        CamOsMemInvalidate(m->buf, m->size);
    }
    else
    {
        seq_printf(m, "%s: allocate continuous memory fail\n", __FUNCTION__);
        return 0;
    }

    m->count = CamInterOsSignal(INTEROS_SC_L2R_LOG_BUF_GET, (unsigned int)virt_to_phys(m->buf), 0, 0);
    CamOsMemInvalidate(m->buf, m->size);

    return 0;
}
#endif

static void *c_start(struct seq_file *m, loff_t *pos)
{
    int ret;

    ret = interos_epoch_ref();
    if (ret)
        return NULL;

    return *pos < 1 ? (void *)1 : NULL;
}

static void *c_next(struct seq_file *m, void *v, loff_t *pos)
{
    ++*pos;
    return NULL;
}

static void c_stop(struct seq_file *m, void *v)
{
    interos_epoch_unref();
}

const struct seq_operations rsqlog_op = {.start = c_start, .next = c_next, .stop = c_stop, .show = c_logshow};

static int rsqinfo_open(struct inode *inode, struct file *file)
{
    int              res = -ENOMEM;
    int              i;
    struct seq_file *seq;

    res = seq_open(file, NULL);
    if (res)
        return res;
    seq = file->private_data;
    for (i = 0; i < sizeof(_sstr) / sizeof(struct sstream); i++)
    {
        if (!_sstr[i].rvr)
            continue;
        if (!strncmp(file->f_path.dentry->d_iname, _sstr[i].rvr->name, sizeof(_sstr[i].rvr->name)))
        {
            seq->private = _sstr[i].rvr;
            break;
        }
    }
    if (i == (sizeof(_sstr) / sizeof(struct sstream)))
        return -ENOMEM;
    seq->op = _sstr[i].private;
    return res;
}

static ssize_t rsqinfo_write(struct file *file, const char __user *buf, size_t len, loff_t *pos)
{
    char         code[32];
    reservoir_t *rv;

    rv = (reservoir_t *)((struct seq_file *)file->private_data)->private;
    if (!rv)
        return len;
    if (copy_from_user(code, buf, 32))
        return -EFAULT;
    if (strncmp(rv->name, "log", 3) == 0)
    {
        signal_rtos(INTEROS_SC_L2R_RTK_LOG, 0, 0, 0);
    }

    return len;
}

#define TTM(s) (((s) + 3000) / 6000)
static u64 _spent = 0, _lifet = 0;
static u64 _spent_hyp = 0, _spent_sc = 0;
static int c_show_rtk(struct seq_file *m, void *v)
{
    rtkinfo_t *rtk;
    int        s;
    u64        cs, cl;
    int        sh, sc;
    u64        ch, cc;

    rtk = m->private;
    if (!rtk)
    {
        seq_printf(m, "not avaliable\n");
        return 0;
    }

#ifdef CONFIG_SS_AMP
    /* in AMP, use an IPC signal to trigger CPU statistics update */
    signal_rtos(INTEROS_SC_L2R_AMP_RTK_CPU_USAGE, 0, 0, 0);
#endif

    /* reset cpu usage after present */
    cs = rtk->spent;
    cl = rtk->lifet;
    ch = rtk->spent_hyp;
    cc = rtk->spent_sc;

    s = (int)div64_u64((cs - _spent) * 1000, (cl - _lifet));
    if (ch && cc) // It means __ADV_HYP_PROF__ enabled in rtos
    {
        sh = (int)div64_u64((ch - _spent_hyp) * 1000, (cl - _lifet));
        sc = (int)div64_u64((cc - _spent_sc) * 1000, (cl - _lifet));
    }

    seq_printf(m, "RTOS: %s\n", rtk->version);

    if (ch && cc) // It means __ADV_HYP_PROF__ enabled in rtos
    {
        seq_printf(m, "\tcpu usage(hyp/sc/rtos): %u.%u%% (%llu/%llu)\n", s / 10, s % 10, cs - _spent, cl - _lifet);
        seq_printf(m, "\tcpu usage(hyp): %u.%u%% (%llu/%llu)\n", sh / 10, sh % 10, ch - _spent_hyp, cl - _lifet);
        seq_printf(m, "\tcpu usage(sc): %u.%u%% (%llu/%llu)\n", sc / 10, sc % 10, cc - _spent_sc, cl - _lifet);
    }
    else
    {
        seq_printf(m, "\tcpu usage: %u.%u%% (%llu/%llu)\n", s / 10, s % 10, cs - _spent, cl - _lifet);
    }
    seq_printf(m, "\tttff(isp): %u ms\n", TTM(rtk->ttff_isp));
    seq_printf(m, "\tttff(scl): %u ms\n", TTM(rtk->ttff_scl));
    seq_printf(m, "\tttff(mfe): %u ms\n", TTM(rtk->ttff_mfe));
    seq_printf(m, "\tload ns  : %u ms\n", TTM(rtk->ldns_ts));
    seq_printf(m, "\tfiq count: %u\n", rtk->fiq_cnt);
    seq_printf(m, "\tsyscall  : %llu\n", rtk->syscall_cnt);
    _spent = cs;
    _lifet = cl;
    if (ch && cc) // It means __ADV_HYP_PROF__ enabled in rtk
    {
        _spent_hyp = ch;
        _spent_sc  = cc;
    }

    return 0;
}

static u32 _RtosCliExecDoneCb(u32 arg0, u32 ret, u32 unused0, u32 unused1)
{
    if (ret != 0)
    {
        printk("echo cli to RTOS execute error\n");
    }

    mutex_lock(&_gRtkCallBackLock);
    up(&gRtkinfoWriteSem);
    gRtosCliExcuteCount++;
    mutex_unlock(&_gRtkCallBackLock);

    return 0;
}

static u32 _RtosPanicCb(u32 arg0, u32 ret, u32 unused0, u32 unused1)
{
    pr_err("[dualos] rtos panic!\n");
    gRtosIsPanic = 1;

    mutex_lock(&_gRtkCallBackLock);
    while (gRtosCliExcuteCount)
    {
        up(&gRtkinfoWriteSem);
        gRtosCliExcuteCount++;
    }
    mutex_unlock(&_gRtkCallBackLock);

    return 0;
}

static ssize_t rtkinfo_write(struct file *file, const char __user *buf, size_t len, loff_t *pos)
{
    char       code[128] = {0};
    rtkinfo_t *rtk;

    if (gRtosIsPanic)
    {
        pr_err("rtos has panicked!\n");
        return len;
    }

    if (len > sizeof(code) - 1)
    {
        printk(KERN_ERR "command len is to long!\n");
        return len;
    }

    rtk = (rtkinfo_t *)((struct seq_file *)file->private_data)->private;
    if (!rtk || !len)
    {
        return len;
    }
    if (copy_from_user(code, buf, len))
    {
        return -EFAULT;
    }
    code[len] = '\0';
    // rtkinfo simple command parser
    // cli -
    if (!strncmp(code, "cli", 3))
    {
        char *ptr;
        // strip return and space in tail and head.
        ptr = strrchr(code, 0x0a);
        if (ptr)
        {
            *ptr = '\0';
        }
        for (ptr = code + 4; *ptr == ' ' || *ptr == '\t'; ptr++)
            ;

        mutex_lock(&_gRtkinfoWriteLock);
        // copy command to share buffer and send to S
        strncpy(rtk->sbox, ptr, sizeof(rtk->sbox) - 1);

        /* rtk->sbox is non-cacheable buffer, do MiuPipeFlush to
         * ensure that the data is synced to the drma*/
        CamOsMiuPipeFlush();

        signal_rtos(INTEROS_SC_L2R_RTK_CLI, (u32)(unsigned long)rtk, (u32)rtk->diff, 0);
        gRtosCliExcuteCount--;
        down(&gRtkinfoWriteSem);
        mutex_unlock(&_gRtkinfoWriteLock);
    }
    else if (!strncmp(code, "assert", 6))
    {
        signal_rtos(INTEROS_SC_L2R_RTK_ASSERT, 0, 0, 0);
    }
    return len;
}

const struct seq_operations rtkinfo_op = {.start = c_start, .next = c_next, .stop = c_stop, .show = c_show_rtk};

static int rtkinfo_open(struct inode *inode, struct file *file)
{
    int              res = -ENOMEM;
    struct seq_file *seq;

    res = seq_open(file, &rtkinfo_op);
    if (res)
        return res;
    seq          = file->private_data;
    seq->private = (void *)_rtklin;
    return res;
}

#if defined(CONFIG_LINUX_ON_SS_HYPERVISOR)
static unsigned int measure_interval_ms = 1000;
unsigned long       signal_hyp(u32 type, u32 arg1, u32 arg2, u32 arg3)
{
    struct arm_smccc_res res;

    arm_smccc_hvc(type, arg1, arg2, arg3, 0, 0, 0, 0, &res);
    return res.a0;
}

unsigned long signal_hyp_vm_died(void)
{
    return signal_hyp(HYPERCALL_FID_VM_STATUS, HYPERCALL_SUBCMD_VM_STATUS_SET_DIED, 0, 0);
}

static unsigned long    hyp_cpu_num           = 0;
static unsigned long    hyp_vm_num            = 0;
static unsigned long    hyp_cpu_stat_buf_addr = 0;
static struct resource *_hyp_cpu_stat_buf_res;
static int              c_show_hyp(struct seq_file *m, void *v)
{
    unsigned long total_count;
    u64 *         hyp_cpu_stat_buf = NULL;
    int           core_id          = 0;
    int           vm_id            = 0;
    int           percentage       = 0;
    int           idle_avg         = 0;

    // get total CPU number
    if (!hyp_cpu_num)
        hyp_cpu_num = signal_hyp(HYPERCALL_FID_VM_QUERY, HYPERCALL_SUBCMD_VM_QUERY_CPU_NUM, 0, 0);

    if (!hyp_vm_num)
        hyp_vm_num = signal_hyp(HYPERCALL_FID_VM_QUERY, HYPERCALL_SUBCMD_VM_QUERY_VM_NUM, 0, 0);

    // start stat
    signal_hyp(HYPERCALL_FID_SHOW_INFO, HYPERCALL_SUBCMD_SHOW_INFO_CPU_STAT, 1, 0);

    if (!hyp_cpu_stat_buf_addr)
    {
        hyp_cpu_stat_buf_addr = signal_hyp(HYPERCALL_FID_SHOW_INFO, HYPERCALL_SUBCMD_SHOW_INFO_CPU_STAT, 2, 0);
        _hyp_cpu_stat_buf_res = request_mem_region(hyp_cpu_stat_buf_addr, sizeof(u64) * hyp_cpu_num * 3, "hypcpustat");
    }

    CamOsMsSleep(measure_interval_ms);
    // stop stat
    total_count = signal_hyp(HYPERCALL_FID_SHOW_INFO, HYPERCALL_SUBCMD_SHOW_INFO_CPU_STAT, 0, 0);
    // get stat buf addr
    hyp_cpu_stat_buf = ioremap_wc(_hyp_cpu_stat_buf_res->start, resource_size(_hyp_cpu_stat_buf_res));
    if (!hyp_cpu_stat_buf)
    {
        printk(KERN_ERR "%s: Failed to map hyp CPU stat buffer\n", __FUNCTION__);
        return -ENOMEM;
    }

    seq_printf(m, "========== CPU Usage ==========\n");
    seq_printf(m, "\tIDLE    ");
    for (vm_id = 0; vm_id < hyp_vm_num; vm_id++)
        seq_printf(m, "VM%d     ", vm_id);
    seq_printf(m, "\n");
    for (core_id = 0; core_id < hyp_cpu_num; core_id++)
    {
        percentage =
            (int)div64_u64(*(hyp_cpu_stat_buf + ((hyp_vm_num + 1) * core_id) + hyp_vm_num) * 10000, total_count);
        seq_printf(m, "CPU%d\t%u.%02u%%", core_id, percentage / 100, percentage % 100);
        idle_avg += percentage;
        for (vm_id = 0; vm_id < hyp_vm_num; vm_id++)
        {
            percentage =
                (int)div64_u64(*(hyp_cpu_stat_buf + ((hyp_vm_num + 1) * core_id) + vm_id) * 10000, total_count);
            seq_printf(m, "\t%u.%02u%%", percentage / 100, percentage % 100);
        }

        seq_printf(m, "\n");
    }

    idle_avg /= hyp_cpu_num;
    seq_printf(m, "AVG\t%u.%02u%%\n", idle_avg / 100, idle_avg % 100);

    iounmap(hyp_cpu_stat_buf);

    return 0;
}

static ssize_t hyp_info_write(struct file *file, const char __user *buf, size_t len, loff_t *pos)
{
    char code[128] = {0};

    if (len > sizeof(code))
    {
        printk(KERN_ERR "command len is to long!\n");
        return len;
    }

    if (!len)
    {
        return len;
    }

    if (copy_from_user(code, buf, len))
    {
        return -EFAULT;
    }
    code[len - 1] = '\0';

    if (!strncmp(code, "intrstat", 8))
    {
        signal_hyp(HYPERCALL_FID_SHOW_INFO, HYPERCALL_SUBCMD_SHOW_INFO_INT_STAT, 0, 0);
    }
    else if (!strncmp(code, "vmstat", 6))
    {
        signal_hyp(HYPERCALL_FID_SHOW_INFO, HYPERCALL_SUBCMD_SHOW_INFO_VM_STAT, 0, 0);
    }
    else if (!strncmp(code, "esrstat", 7))
    {
        signal_hyp(HYPERCALL_FID_SHOW_INFO, HYPERCALL_SUBCMD_SHOW_INFO_ESR_STAT, 0, 0);
    }
    else if (!strncmp(code, "vgicstat", 8))
    {
        signal_hyp(HYPERCALL_FID_SHOW_INFO, HYPERCALL_SUBCMD_SHOW_INFO_VGIC_STAT, 0, 0);
    }
    else if (!strncmp(code, "boot_done", 9))
    {
        signal_hyp(HYPERCALL_FID_VM_STATUS, HYPERCALL_SUBCMD_VM_STATUS_SET_READY, 0, 0);
    }
    else if (!strncmp(code, "interval", 8))
    {
        measure_interval_ms = CamOsStrtoul(code + 9, NULL, 10);
        if (measure_interval_ms < 20)
            measure_interval_ms = 20;
        else if (measure_interval_ms > 120000)
            measure_interval_ms = 120000;
    }

    return len;
}

const struct seq_operations hyp_info_op = {.start = c_start, .next = c_next, .stop = c_stop, .show = c_show_hyp};

static int hyp_info_open(struct inode *inode, struct file *file)
{
    int              res = -ENOMEM;
    struct seq_file *seq;

    res = seq_open(file, &hyp_info_op);
    if (res)
        return res;
    seq = file->private_data;
    // seq->private = (void *)_rtklin;
    return res;
}
#endif

typedef struct
{
    wait_queue_head_t log_wait_queue;
    int               size;
    struct list_head  list;
} rtklog_wq_t;

static LIST_HEAD(poll_task);
static DEFINE_SPINLOCK(poll_task_lock);

static u64 rtklog_wakeup(u64 arg0, u64 arg1, u64 arg2, u64 arg3)
{
    rtklog_wq_t *wq;

    spin_lock(&poll_task_lock);
    list_for_each_entry(wq, &poll_task, list)
    {
        wq->size = (u32)arg1;
        wake_up(&wq->log_wait_queue);
        break;
    }
    spin_unlock(&poll_task_lock);
    return 0;
}

static int rtklog_open(struct inode *inode, struct file *file)
{
    int              ret;
    rtklog_wq_t *    wq;
    struct seq_file *seq;

    wq = kzalloc(sizeof(*wq), GFP_KERNEL);
    if (!wq)
        return -ENOMEM;
    init_waitqueue_head(&wq->log_wait_queue);
    INIT_LIST_HEAD(&wq->list);

    ret = seq_open(file, &rsqlog_op);
    if (ret)
    {
        kfree(wq);
        return ret;
    }

    seq          = file->private_data;
    seq->private = wq;

    spin_lock(&poll_task_lock);
    list_add(&wq->list, &poll_task);
    spin_unlock(&poll_task_lock);
    return ret;
}

static __poll_t rtklog_poll(struct file *file, poll_table *wait)
{
    struct seq_file *seq = file->private_data;
    __poll_t         ret = 0;
    rtklog_wq_t *    wq;

    wq = seq->private;
    poll_wait(file, &wq->log_wait_queue, wait);
    if (wq->size > 0)
    {
        ret      = POLLIN;
        wq->size = 0;
    }

    return ret;
}

static int rtklog_release(struct inode *inode, struct file *file)
{
    struct seq_file *seq = file->private_data;
    rtklog_wq_t *    wq;

    wq = seq->private;
    spin_lock(&poll_task_lock);
    list_del(&wq->list);
    spin_unlock(&poll_task_lock);
    kfree(wq);
    return seq_release(inode, file);
}

static const struct proc_ops proc_rsqinfo_operations = {
    .proc_open    = rsqinfo_open,
    .proc_read    = seq_read,
    .proc_write   = rsqinfo_write,
    .proc_lseek   = seq_lseek,
    .proc_release = seq_release,
};

static const struct proc_ops proc_rtkinfo_operations = {
    .proc_open    = rtkinfo_open,
    .proc_read    = seq_read,
    .proc_write   = rtkinfo_write,
    .proc_lseek   = seq_lseek,
    .proc_release = seq_release,
};

#if defined(CONFIG_LINUX_ON_SS_HYPERVISOR)
static const struct proc_ops proc_hyp_info_operations = {
    .proc_open    = hyp_info_open,
    .proc_read    = seq_read,
    .proc_write   = hyp_info_write,
    .proc_lseek   = seq_lseek,
    .proc_release = seq_release,
};
#endif

static const struct proc_ops proc_rtklog_operations = {
    .proc_open    = rtklog_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_poll    = rtklog_poll,
    .proc_release = rtklog_release,
};

int interos_epoch_ref(void)
{
    int ret = -EBUSY;

    mutex_lock(&epoch_mutex);
    if (!epoch_freeze)
    {
        epoch_count++;
        ret = 0;
    }
    mutex_unlock(&epoch_mutex);
    return ret;
}

void interos_epoch_unref(void)
{
    mutex_lock(&epoch_mutex);
    if (epoch_count > 0)
        epoch_count--;

    if (epoch_freeze && (!epoch_count))
    {
        wake_up_all(&epoch_freeze_wq);
    }
    mutex_unlock(&epoch_mutex);
    return;
}

int interos_epoch_freeze(int msec)
{
    int ret = 0;
    DEFINE_WAIT(wait);

    mutex_lock(&epoch_mutex);
    epoch_freeze = 1;
    if (epoch_count != 0)
    {
        prepare_to_wait(&epoch_freeze_wq, &wait, TASK_UNINTERRUPTIBLE);
        mutex_unlock(&epoch_mutex);

        schedule_timeout(msecs_to_jiffies(msec));
        finish_wait(&epoch_freeze_wq, &wait);
        mutex_lock(&epoch_mutex);
    }

    if (epoch_count)
    {
        ret          = -EBUSY;
        epoch_freeze = 0;
    }
    else
    {
        ret = 0;
    }
    mutex_unlock(&epoch_mutex);

    return ret;
}

int interos_epoch_unfreeze(void)
{
    mutex_lock(&epoch_mutex);
    if (!epoch_freeze)
    {
        pr_err("%s: epoch isn't in freezing state!\n", __FUNCTION__);
    }
    epoch_freeze = 0;
    mutex_unlock(&epoch_mutex);
    return 0;
}

void interos_epoch_deinit(void)
{
#if defined(CONFIG_ARCH_PCUPID)
    gRtosTxLogBufSize = 0;
    if (gRtosTxLogBuf)
    {
        iounmap(gRtosTxLogBuf);
        gRtosTxLogBuf = NULL;
    }
#endif

#if defined(CONFIG_SSTAR_DUALOS_DRIVER)
    if (default_dnode)
    {
        dualos_interos_node_release(default_dnode);
        default_dnode = NULL;
    }
#endif

#if !defined(CONFIG_ARCH_PCUPID)
    if (_rtkres && _rtkshare)
    {
        release_mem_region(_rtkshare, SHARE_SIZE);
        _rtkres   = NULL;
        _rtkshare = 0;
    }
#endif

    if (_rtklin)
    {
        iounmap(_rtklin);
        _rtklin = NULL;
    }

#if defined(CONFIG_SSTAR_DUALOS_DRIVER)
    if (_interos_call_task)
    {
        kthread_stop(_interos_call_task);
        _interos_call_task = NULL;
    }

#if ENABLE_NBLK_CALL
    if (_interos_nblk_call_task)
    {
        kthread_stop(_interos_nblk_call_task);
        _interos_nblk_call_task = NULL;
    }
#endif
#endif

    return;
}

int interos_epoch_init(bool init)
{
#ifndef CONFIG_DISABLE_DUALOS_NODE
    char proc[32];
#endif
    u64                share;
    struct rlink_head *rl;

    pr_info("[dualos] wait dualos announce...");
#if defined(CONFIG_SSTAR_DUALOS_DRIVER)
#if defined(CONFIG_ARCH_INFINITY7) && defined(CONFIG_SSTAR_CA7_VIRTIO)
    if (dualos_rpmsg_wait_remote_device(RPMsg_Device_CA7, 0, 5000))
    {
        EPOCH_INIT_ERR_LOG("[dualos] wait for remote dualos announce timeout!");
        disable_rtos = 1;
        return -ETIMEDOUT;
    }
#elif defined(CONFIG_SSTAR_LH_RTOS_VIRTIO)
    if (dualos_rpmsg_wait_remote_device(RPMsg_Device_LH_RTOS, 0, 5000))
    {
        EPOCH_INIT_ERR_LOG("[dualos] wait for remote dualos announce timeout!");
        disable_rtos = 1;
        return -ETIMEDOUT;
    }
#elif defined(CONFIG_ARCH_PCUPID)
    if (!drv_riscv_is_running())
        return -ENODEV;

    if (dualos_rpmsg_wait_remote_device(RPMsg_Device_RISCV, 0, 1000))
    {
        EPOCH_INIT_ERR_LOG("[dualos] wait for remote dualos announce timeout!");
        disable_rtos = 1;
        return -ETIMEDOUT;
    }
#else
    if (dualos_rpmsg_wait_remote_device(Rpmsg_Device_SHM, 0, 5000))
    {
        EPOCH_INIT_ERR_LOG("[dualos] wait for remote dualos announce timeout!");
        disable_rtos = 1;
        return -ETIMEDOUT;
    }
#endif
#ifdef CONFIG_SS_PROFILING_TIME
    recode_timestamp(__LINE__, "dualos_announce_recv");
#endif
    pr_info("[dualos] dualos announce received!");

    default_dnode = dualos_interos_node_alloc(RPMSG_ADDR_ANY, RPMSG_ADDR_ANY);
    if (IS_ERR_VALUE(default_dnode))
    {
        int ret = PTR_ERR(default_dnode);

        default_dnode = NULL;
        EPOCH_INIT_ERR_LOG("[dualos] dualos_interos_node_alloc return %d\n", ret);
        return ret;
    }
    default_dnode->remote_addr =
        EPT_ADDR_PREFIX(EPT_TYPE_SIGMASTAR, EPT_SOC_DEFAULT, EPT_OS_RTOS) | EPT_CLASS(EPT_CLASS_RESERVED) | 0x30;
#endif

#ifndef CONFIG_DISABLE_DUALOS_NODE
    if (init)
        proc_mkdir("dualos", NULL);
#endif
#if defined(CONFIG_LINUX_ON_SS_HYPERVISOR)
    proc_mkdir("hyp", NULL);
    snprintf(proc, sizeof(proc), "hyp/info");
    proc_create(proc, 0, NULL, &proc_hyp_info_operations);
#endif

    /* get RTOS info */
    share = (long)signal_rtos(INTEROS_SC_L2R_HANDSHAKE, (u32)0, (u32)0, (u32)0);
    if (share == (long)-1)
    {
        EPOCH_INIT_ERR_LOG("[dualos] failed to get share memory (0x%llx)\n", share);
        return -EIO;
    }

#ifdef CONFIG_SS_AMP
    _signal_1st_using_mbox = 0;
#endif
#if defined(CONFIG_ARCH_PCUPID)
    share     = share + (drv_riscv_get_ram_base() - 0x10000000);
    _rtkshare = share;
    _rtklin   = (rtkinfo_t *)ioremap_wc(share, SHARE_SIZE);
#else
#if defined(CONFIG_ARCH_INFINITY7) && defined(CONFIG_ENABLE_CA7)
    share     = share + (CONFIG_CA7_MEM_PHY_ADDR - MIU0_LOW_BASE);
#endif
    _rtkshare = share;
    _rtkres   = request_mem_region(share, SHARE_SIZE, "dualos");
    _rtklin   = (rtkinfo_t *)ioremap_wc(_rtkres->start, resource_size(_rtkres));
#endif

#if defined(CONFIG_SS_AMP) || (defined(CONFIG_LH_RTOS) && defined(CONFIG_SMP))
    intercore_sem_init((unsigned long)_rtklin + SHARE_SIZE - SW_SEM_LOCK_TOTAL_NUM * sizeof(intercore_sem_t));
#endif

    if (INTEROS_CALL_SHMEM_PARAM_SIZE < sizeof(interos_call_args_t))
    {
        printk(KERN_ERR "[dualos] Error!! interos shmem param address\n");
        *(int *)0 = 0;
    }

    if (init && (!_rtklin || _rtklin->size != sizeof(*_rtklin) || _rtklin->verid != RSQ_VERSION_ID))
    {
#ifndef CONFIG_DISABLE_DUALOS_NODE
        proc_create("dualos/version_not_match", 0, NULL, &proc_rtkinfo_operations);
#endif
        printk(KERN_ERR "[dualos] Error!! RTOS version not match\n");
        _rtklin = NULL;
        return -EIO;
    }
#ifndef CONFIG_DISABLE_DUALOS_NODE
    if (init)
    {
        snprintf(proc, sizeof(proc), "dualos/%s", _rtklin->name);
        proc_create(proc, 0, NULL, &proc_rtkinfo_operations);
        snprintf(proc, sizeof(proc), "dualos/log");
        proc_create(proc, 0x0444, NULL, &proc_rtklog_operations); // set log read op

        CamInterOsSignalReg(INTEROS_SC_R2L_CLI_EXEC_DONE, _RtosCliExecDoneCb, "RtosCliExecDoneCb");
        CamInterOsSignalReg(INTEROS_SC_R2L_RTOS_PANIC, _RtosPanicCb, "RtosPanicCb");
    }

    gRtosTxLogBufSize = CamInterOsSignal(INTEROS_SC_L2R_LOG_BUF_SIZE, 0, 0, 0);
    if (gRtosTxLogBufSize <= 0)
    {
        EPOCH_INIT_ERR_LOG("[dualos] failed to get rtos tx buffer size (0x%x)\n", gRtosTxLogBufSize);
        return -EIO;
    }
#ifdef CONFIG_ARCH_PCUPID
    share = CamInterOsSignal(INTEROS_SC_L2R_LOG_BUF_ADDR, 0, 0, 0);
    if (share == 0x0 || share == (unsigned long)-1)
    {
        EPOCH_INIT_ERR_LOG("[dualos] failed to get rtos tx buffer address (0x%llx)\n", share);
        return -EIO;
    }
    share = share + (drv_riscv_get_ram_base() - 0x10000000);

    gRtosTxLogBuf = ioremap(share, gRtosTxLogBufSize);
    if (!gRtosTxLogBuf)
    {
        EPOCH_INIT_ERR_LOG("[dualos] failed to ioremap rtos tx buffer (0x%llx)\n", share);
        return -EIO;
    }
#endif
#endif
    /* */
    for (rl = &(_rtklin->root); rl->nphys && rl->nsize;)
    {
        struct sstream sst;

#if defined(CONFIG_ARCH_PCUPID)
        sst.res = NULL;
        sst.rvr = (reservoir_t *)ioremap_wc((u64)rl->nphys + (drv_riscv_get_ram_base() - 0x10000000), rl->nsize);
#else
#if defined(CONFIG_ARCH_INFINITY7) && defined(CONFIG_ENABLE_CA7)
        sst.res = request_mem_region((long)rl->nphys + (CONFIG_CA7_MEM_PHY_ADDR - MIU0_LOW_BASE), rl->nsize, "rsq");
#else
        sst.res = request_mem_region((long)rl->nphys, rl->nsize, "rsq");
#endif
        sst.rvr = (reservoir_t *)ioremap_wc(sst.res->start, resource_size(sst.res));
        rename_region(sst.res, sst.rvr->name);
#endif
        init_rsq_rcvr(sst.rvr);
#ifndef CONFIG_DISABLE_DUALOS_NODE
        if (init)
        {
            snprintf(proc, sizeof(proc), "dualos/%s", sst.rvr->name);
            proc_create(proc, 0, NULL, &proc_rsqinfo_operations);
        }
#endif
        sst.id = sst.rvr->iid;
        if (strncmp(sst.rvr->name, "log", 3) == 0)
            sst.private = (void *)&rsqlog_op; // set log read op
        else
            sst.private = NULL;
        _sstr[sst.id] = sst;
        rl            = &(sst.rvr->link);
    }
    _rtklin->diff = (u64)share - (u64)(unsigned long)_rtklin; // offset for address transfer

#if defined(CONFIG_SSTAR_RISCV)
    if (init)
        CamInterOsSignalReg(INTEROS_SC_R2L_RESET_RISCV, drv_riscv_reset_riscv, "reset_riscv");
#endif

#if defined(CONFIG_SSTAR_DUALOS_DRIVER)
    /* create a thread to get interos call */
    _interos_call_task = kthread_create(interos_call_receiver, NULL, "interos_call");
    if (IS_ERR(_interos_call_task))
    {
        printk(KERN_ERR "Failed to create kthread interos_call!\n");
    }
    else
    {
        wake_up_process(_interos_call_task);
    }

#if ENABLE_NBLK_CALL
    _interos_nblk_call_task = kthread_create(interos_nblk_call_receiver, NULL, "interos_nlk_call");
    if (IS_ERR(_interos_nblk_call_task))
    {
        printk(KERN_ERR "Failed to create kthread interos_nlk_call!\n");
    }
    else
    {
        wake_up_process(_interos_nblk_call_task);
    }
#endif
#endif

    return 0;
}

u64 do_interos_call(u64 arg0, u64 arg1, u64 arg2, u64 arg3)
{
    u64 ret = 0;
    u32 i;

#ifdef CONFIG_SS_SWTOE
    if (arg0 == INTEROS_SC_L2R_SWTOE)
    {
        extern int drv_swtoe_cb_hdl(u32 arg0, u32 arg1, u32 arg2, u32 arg3);
        drv_swtoe_cb_hdl(type, arg1, arg2, arg3);
        return ret;
    }
#endif

    CamOsMutexLock(&gSyscallEntryLock);
    for (i = 0; i < SYSCALL_ENTRY_MAX; i++)
    {
        if (gInterosSyscallEntry[i].id == (u32)arg0 && gInterosSyscallEntry[i].func)
        {
            ret = gInterosSyscallEntry[i].func(arg0, arg1, arg2, arg3);
#ifdef __ADV_HYP_PROF__
            gInterosSyscallEntry[i].count++;
#endif
        }
    }
    CamOsMutexUnlock(&gSyscallEntryLock);

    return ret;
}

#if defined(CONFIG_SSTAR_DUALOS_DRIVER)
static int dualos_interos_recv(struct dualos_interos_node *dnode, struct dualos_interos_datagram *data,
                               unsigned int *src, signed long timeout)
{
    struct dualos_interos_datagram *resp;
    struct sk_buff *                skb;
    unsigned long                   flags;
    signed long                     ret = timeout;
    DEFINE_WAIT(wait);

    spin_lock_irqsave(&dnode->queue_lock, flags);
    if (skb_queue_empty(&dnode->queue))
    {
        prepare_to_wait(&dnode->wq, &wait, TASK_INTERRUPTIBLE);
        spin_unlock_irqrestore(&dnode->queue_lock, flags);

        ret = schedule_timeout(timeout);
        finish_wait(&dnode->wq, &wait);
        spin_lock_irqsave(&dnode->queue_lock, flags);
    }
    skb = skb_dequeue(&dnode->queue);
    spin_unlock_irqrestore(&dnode->queue_lock, flags);

    if (!skb)
    {
        if (ret == 0)
            return -ETIMEDOUT;
        return -EAGAIN;
    }
    resp = (struct dualos_interos_datagram *)skb->data;
    if (data)
        memcpy(data, resp, sizeof(*data));
    if (src)
        *src = *((unsigned int *)((unsigned char *)resp + sizeof(*resp)));
    kfree_skb(skb);
    return 0;
}

static int interos_call_receiver(void *unused)
{
    struct dualos_interos_datagram req;
    struct dualos_interos_datagram resp;
    int                            ret;
    unsigned int                   src;
    struct dualos_interos_node *   dnode;
    int                            addr =
        EPT_ADDR_PREFIX(EPT_TYPE_SIGMASTAR, EPT_SOC_DEFAULT, EPT_OS_LINUX) | EPT_CLASS(EPT_CLASS_RESERVED) | 0x31;

    dnode = dualos_interos_node_alloc(addr, RPMSG_ADDR_ANY);
    if (IS_ERR_VALUE(dnode))
    {
        pr_err("interos_call_receiver: dualos_interos_node_alloc return %p\n", dnode);
        return PTR_ERR(dnode);
    }

    while (1)
    {
        if (kthread_should_stop())
            break;

        ret = dualos_interos_recv(dnode, &req, &src, INTEROS_TIMEOUT);
        if (ret)
            continue;

        memset(&resp, 0, sizeof(resp));
        resp.header.version = SSTAR_RPMSG_DUALOS_VERSION;
        resp.header.index   = req.header.index;
        resp.arg0           = do_interos_call(req.arg0, req.arg1, req.arg2, req.arg3);

        ret = dualos_interos_sendto(dnode, src, (char *)&resp, sizeof(resp), TX_TIMEOUT);
        if (ret)
        {
            pr_err(
                "interos_call_receiver: index=0x%x,"
                "req.arg0=0x%llx,req.arg1=0x%llx,req.arg2=0x%llx,"
                "req.arg3=0x%llx,"
                "resp.arg0=0x%llx,resp.arg1=0x%llx,resp.arg2=0x%llx,"
                "resp.arg3=0x%llx => %d\n",
                req.header.index, req.arg0, req.arg1, req.arg2, req.arg3, resp.arg0, resp.arg1, resp.arg2, resp.arg3,
                ret);
        }
    }

    return 0;
}

static int interos_nblk_call_receiver(void *unused)
{
    struct dualos_interos_datagram req;
    int                            ret;
    struct dualos_interos_node *   dnode;
    int                            addr =
        EPT_ADDR_PREFIX(EPT_TYPE_SIGMASTAR, EPT_SOC_DEFAULT, EPT_OS_LINUX) | EPT_CLASS(EPT_CLASS_RESERVED) | 0x32;

    dnode = dualos_interos_node_alloc(addr, RPMSG_ADDR_ANY);
    if (IS_ERR_VALUE(dnode))
    {
        pr_err("interos_nblk_call_receiver: dualos_interos_node_alloc return %p\n", dnode);
        return PTR_ERR(dnode);
    }

    while (1)
    {
        if (kthread_should_stop())
            break;

        ret = dualos_interos_recv(dnode, &req, NULL, INTEROS_TIMEOUT);
        if (ret)
            continue;

        do_interos_call(req.arg0, req.arg1, req.arg2, req.arg3);
    }

    return 0;
}
#endif

static int epoch_init(void)
{
    int ret;

    CamOsMutexInit(&gSyscallEntryLock);
    init_waitqueue_head(&epoch_freeze_wq);
    mutex_init(&epoch_mutex);

    if (disable_rtos)
        return 0;

#ifndef CONFIG_ARCH_PCUPID
    if (NULL == driver_find("sstar-lh-rtos-virtio", &platform_bus_type))
    {
        pr_err("[dualos] %s: sstar-lh-rtos-virtio driver not found, disable rtos\n", __FUNCTION__);
        disable_rtos = 1;
        return 0;
    }
#endif

    CamInterOsSignalReg(INTEROS_SC_R2L_LOG_WAKEUP, rtklog_wakeup, "rtklog_wakeup");
    ret = interos_epoch_init(true);
    if (ret)
        return 0;

    /* for debug */
    signal_rtos(INTEROS_SC_L2R_RSQ_INIT, (u32)(unsigned long)_rtklin, (u32)_rtklin->diff, 0);
    return 0;
}

/*
 * kerenl file I/O
 */
struct file *file_open(const char *path, int flags, int rights)
{
    struct file *filp = NULL;
#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
    mm_segment_t oldfs;
#endif
    int err = 0;

#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
    oldfs = get_fs();
    set_fs(KERNEL_DS);
#endif
    filp = filp_open(path, flags, rights);
#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
    set_fs(oldfs);
#endif
    if (IS_ERR(filp))
    {
        err = PTR_ERR(filp);
        return NULL;
    }
    return filp;
}

void file_close(struct file *file)
{
    filp_close(file, NULL);
}

int file_read(struct file *file, unsigned long long offset, unsigned char *data, unsigned int size)
{
#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
    mm_segment_t oldfs;
#endif
    int ret;

#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
    oldfs = get_fs();
    set_fs(KERNEL_DS);
#endif

    ret = vfs_read(file, data, size, &offset);

#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
    set_fs(oldfs);
#endif
    return ret;
}

int file_write(struct file *file, unsigned long long offset, unsigned char *data, unsigned int size)
{
#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
    mm_segment_t oldfs;
#endif
    int ret;

#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
    oldfs = get_fs();
    set_fs(KERNEL_DS);
#endif

    ret = vfs_write(file, data, size, &offset);

#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
    set_fs(oldfs);
#endif
    return ret;
}

int file_sync(struct file *file)
{
    vfs_fsync(file, 0);
    return 0;
}

rtkinfo_t *get_rtkinfo(void)
{
    return _rtklin;
}
EXPORT_SYMBOL(get_rtkinfo);

bool dualos_rtos_exist(void)
{
    return (_rtklin == NULL) ? FALSE : TRUE;
}
EXPORT_SYMBOL(dualos_rtos_exist);

#if defined(CONFIG_SSTAR_DUALOS_DRIVER)
unsigned long signal_rtos(u32 type, u32 arg1, u32 arg2, u32 arg3)
{
    struct dualos_interos_datagram resp;
    int                            ret;

    if (default_dnode == NULL)
        return (unsigned long)-1;

    ret = dualos_interos_call(default_dnode, type, arg1, arg2, arg3, &resp);
    if (ret < 0)
        return (unsigned long)-1;
    return resp.arg0;
}
#else
unsigned long signal_rtos(u32 type, u32 arg1, u32 arg2, u32 arg3)
{
    return 0;
}
#endif

s32 CamInterOsSignalReg(u32 id, void *func, const char *name)
{
    u32 i;
    s32 ret = -1;

    CamOsMutexLock(&gSyscallEntryLock);
    for (i = 0; i < SYSCALL_ENTRY_MAX; i++)
    {
        if (!gInterosSyscallEntry[i].id && !gInterosSyscallEntry[i].func)
        {
            gInterosSyscallEntry[i].id   = id;
            gInterosSyscallEntry[i].func = func;
#ifdef __ADV_HYP_PROF__
            gInterosSyscallEntry[i].count = 0;
            snprintf(gInterosSyscallEntry[i].name, SYSCALL_NAME_LEN_MAX, "%s", name);
#endif
            ret = 0;
            break;
        }
    }

    CamOsMutexUnlock(&gSyscallEntryLock);
    return ret;
}

s32 CamInterOsSignalDereg(u32 id, void *func)
{
    u32 i;
    s32 ret = -1;

    CamOsMutexLock(&gSyscallEntryLock);
    for (i = 0; i < SYSCALL_ENTRY_MAX; i++)
    {
        if (gInterosSyscallEntry[i].id == id && gInterosSyscallEntry[i].func == func)
        {
            gInterosSyscallEntry[i].id   = 0;
            gInterosSyscallEntry[i].func = NULL;
#ifdef __ADV_HYP_PROF__
            gInterosSyscallEntry[i].count = 0;
            memset(gInterosSyscallEntry[i].name, 0, SYSCALL_NAME_LEN_MAX);
#endif
            ret = 0;
            break;
        }
    }

    CamOsMutexUnlock(&gSyscallEntryLock);
    return ret;
}

int CamInterOsSignal(unsigned int id, unsigned int arg0, unsigned int arg1, unsigned int arg2)
{
    return signal_rtos(id, arg0, arg1, arg2);
}

EXPORT_SYMBOL(CamInterOsSignal);

int CamInterOsSignalAsync(unsigned int id, unsigned int arg0, unsigned int arg1, unsigned int arg2)
{
    printk(KERN_ERR "CamInterOsSignalAsync not supported in linux\n");
    return 0;
}

unsigned int CamInterOsRequestLock(void)
{
    return intercore_sem_lock_request();
}

void CamInterOsFreeLock(unsigned int sem_id)
{
    if (sem_id)
        intercore_sem_lock_free(sem_id);

    return;
}

void CamInterOsLock(unsigned int *lock, unsigned int sem_id)
{
#if defined(CONFIG_SS_AMP) // Multi-core AMP
    unsigned long cpu_sr = 0;
    local_irq_save(cpu_sr);
    *lock = cpu_sr;
    intercore_sem_lock(sem_id);
#elif defined(CONFIG_LH_RTOS)
#ifdef CONFIG_SMP // Multi-core SMPLH
    unsigned long cpu_sr = 0;
    if (get_cpu() == 0)
    {
        local_fiq_disable();
    }
    local_irq_save(cpu_sr);
    *lock = cpu_sr;
    intercore_sem_lock(sem_id);
#else             // Single-core LH
    local_fiq_disable();
#endif
#endif
}

void CamInterOsUnlock(unsigned int *lock, unsigned int sem_id)
{
#if defined(CONFIG_SS_AMP) // Multi-core AMP
    unsigned long cpu_sr = 0;
    intercore_sem_unlock(sem_id);
    cpu_sr = *lock;
    local_irq_restore(cpu_sr);
#elif defined(CONFIG_LH_RTOS)
#ifdef CONFIG_SMP // Multi-core SMPLH
    unsigned long cpu_sr = 0;
    intercore_sem_unlock(sem_id);
    cpu_sr = *lock;
    local_irq_restore(cpu_sr);
    if (smp_processor_id() == 0)
    {
        local_fiq_enable();
        put_cpu();
    }
#else             // Single-core LH
    local_fiq_enable();
#endif
#endif
}

#if defined(CONFIG_ARCH_INFINITY7) && defined(CONFIG_SSTAR_CA7_VIRTIO)
module_init(epoch_init);
#elif defined(CONFIG_ARCH_PCUPID)
module_init(epoch_init);
#else
fs_initcall(epoch_init);
#endif
