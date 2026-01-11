/*
 * cpufreq.c - Sigmastar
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
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/cpufreq.h>
#include <linux/cpu.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/clk-provider.h>
#include <linux/delay.h>
#include <linux/version.h>
#include <linux/pm_opp.h>
#include <linux/kthread.h>
#include <linux/slab.h>
#include <linux/reboot.h>

#include "ms_types.h"
#include "ms_platform.h"
#include "registers.h"
#include "ms_msys.h"
#include "voltage_ctrl.h"
#include "opp.h"
#include "cpufreq_cfg.h"

#define SSTAR_CPUFREQ_DEBUG 0

#if SSTAR_CPUFREQ_DEBUG
#define sstar_cpufreq_dbg(fmt, arg...) printk(fmt, ##arg)
#else
#define sstar_cpufreq_dbg(fmt, arg...)
#endif

#define BONDING_PACKAGE_SHIFT 4
#define BONDING_PACKAGE_MASK  0x70

#define BGA12_QFN128_SIDD_THRESHOLD 135
#define BGA12_QFN128_ROSC_THRESHOLD 230

#define BGA14_SIDD_L1_THRESHOLD 100
#define BGA14_ROSC_L1_THRESHOLD 217
#define BGA14_SIDD_L2_THRESHOLD 139
#define BGA14_ROSC_L2_THRESHOLD 229
#define BGA14_SIDD_L3_THRESHOLD 185
#define BGA14_ROSC_L3_THRESHOLD 245

static struct device *                 cpu;
static struct cpufreq_frequency_table *freq_table;
static int                             last_freq;
static int                             last_voltage_mV;
static struct clk *                    cpu_clk;
int                                    g_sCurrentTemp         = 35;
static int                             g_sCurrentTempThreshLo = 40;
static int                             g_sCurrentTempThreshHi = 60;
struct timer_list                      timer_temp;

typedef enum
{
    SSTAR_IC_TYPE_L0 = 0,
    SSTAR_IC_TYPE_L1,
    SSTAR_IC_TYPE_L2,
    SSTAR_IC_TYPE_L3,
} SSTAR_IC_TYPE;

typedef enum
{
    SSTAR_PACKAGE_TYPE_BGA14,
    SSTAR_PACKAGE_TYPE_BGA12,
    SSTAR_PACKAGE_TYPE_QFN128,
    SSTAR_PACKAGE_TYPE_UNKNOWN,
} SSTAR_PACKAGE_TYPE;

typedef struct
{
    unsigned int sidd;
    unsigned int rosc;
    unsigned int package_type;
    unsigned int chip_revision;
    unsigned int binning_ic;
    unsigned int ic_type;
} SSTAR_IC_INFO;

SSTAR_IC_INFO ic_info      = {0, 0, 0, 0, 0, SSTAR_IC_TYPE_L0};
unsigned int  largest_freq = 0;
unsigned int  opp_cnt      = 0;

static unsigned char sstar_cpufreq_get_chip_revision(void)
{
    return ((INREG16(BASE_REG_PM_TOP_PA + REG_ID_01) & 0xFF00) >> 8);
}

static unsigned char sstar_cpufreq_get_package_type(void)
{
    unsigned char bonding_id;
    unsigned char type;

    bonding_id = INREG16(BASE_REG_CHIPTOP_PA + REG_ID_48) & 0x7F;
    type       = (bonding_id & BONDING_PACKAGE_MASK) >> BONDING_PACKAGE_SHIFT;

    switch (type)
    {
        case 0x1:
            return SSTAR_PACKAGE_TYPE_QFN128;
        case 0x3:
            return SSTAR_PACKAGE_TYPE_BGA12;
        case 0x7:
            return SSTAR_PACKAGE_TYPE_BGA14;
        default:
            panic("[%s] Unknown package type! bonding_id:0x%x\n", __func__, bonding_id);
            return SSTAR_PACKAGE_TYPE_UNKNOWN;
    }
}

static void sstar_cpufreq_set_ic_info(void)
{
    ic_info.sidd          = INREG16(BASE_REG_OTP2_PA + REG_ID_0A);
    ic_info.rosc          = INREG16(BASE_REG_OTP2_PA + REG_ID_0B);
    ic_info.package_type  = sstar_cpufreq_get_package_type();
    ic_info.chip_revision = sstar_cpufreq_get_chip_revision();
    ic_info.binning_ic    = (INREG16(BASE_REG_OTP2_PA + REG_ID_70) >> 12) & 0x1;

    if (ic_info.sidd == 0 || ic_info.rosc == 0)
    {
        ic_info.ic_type = SSTAR_IC_TYPE_L0;
        return;
    }

    if (ic_info.package_type == SSTAR_PACKAGE_TYPE_BGA14)
    {
        if (ic_info.chip_revision >= CHIP_REVISION_U02 && ic_info.binning_ic)
        {
            if (ic_info.sidd > BGA14_SIDD_L3_THRESHOLD && ic_info.rosc > (BGA14_ROSC_L3_THRESHOLD + 2))
            {
                ic_info.ic_type = SSTAR_IC_TYPE_L3;
                return;
            }
            else if (ic_info.sidd > BGA14_SIDD_L2_THRESHOLD && ic_info.rosc > (BGA14_ROSC_L2_THRESHOLD + 2))
            {
                ic_info.ic_type = SSTAR_IC_TYPE_L2;
                return;
            }
            else
            {
                ic_info.ic_type = SSTAR_IC_TYPE_L1;
                return;
            }
        }
        else
        {
            if (ic_info.sidd > BGA14_SIDD_L3_THRESHOLD && ic_info.rosc > BGA14_ROSC_L3_THRESHOLD)
            {
                ic_info.ic_type = SSTAR_IC_TYPE_L3;
                return;
            }
            else if (ic_info.sidd > BGA14_SIDD_L2_THRESHOLD && ic_info.rosc > BGA14_ROSC_L2_THRESHOLD)
            {
                ic_info.ic_type = SSTAR_IC_TYPE_L2;
                return;
            }
            else if (ic_info.sidd > BGA14_SIDD_L1_THRESHOLD && ic_info.rosc > BGA14_ROSC_L1_THRESHOLD)
            {
                ic_info.ic_type = SSTAR_IC_TYPE_L1;
                return;
            }
            else
            {
                ic_info.ic_type = SSTAR_IC_TYPE_L0;
                return;
            }
        }
    }
    else if (ic_info.package_type == SSTAR_PACKAGE_TYPE_BGA12 || ic_info.package_type == SSTAR_PACKAGE_TYPE_QFN128)
    {
        if (ic_info.sidd > BGA12_QFN128_SIDD_THRESHOLD && ic_info.rosc > BGA12_QFN128_ROSC_THRESHOLD)
        {
            ic_info.ic_type = SSTAR_IC_TYPE_L1;
            return;
        }
        else
        {
            ic_info.ic_type = SSTAR_IC_TYPE_L0;
            return;
        }
    }

    ic_info.ic_type = SSTAR_IC_TYPE_L0;
}

#ifdef CONFIG_SSTAR_CPU_FREQ_THROTTLER
static unsigned int      g_HPCRunning   = 0;                  // unit: ms
static unsigned int      g_HPCThreshold = 2 * 60 * 60 * 1000; // 2 hours
static struct timespec64 g_HPCLastTimeSpec;

static void hpc_timer(struct timer_list *unused);
static DEFINE_TIMER(g_HPCTimer, hpc_timer);

static ssize_t show_hpc_account(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += scnprintf(str, end - str, "%d\n", g_HPCRunning);

    return (str - buf);
}
define_one_global_ro(hpc_account);

static inline unsigned int hpc_freq_high(void)
{
    return 1500000;
}

static inline unsigned int hpc_freq_low(void)
{
    return 1400000;
}

static inline bool hpc_timeout(void)
{
    if (g_HPCRunning >= g_HPCThreshold)
        return true;
    return false;
}

static int hpc_freq_constraint(bool high)
{
    struct cpufreq_policy *policy;
    int                    ret;

    policy = cpufreq_cpu_get(0x0);
    ret    = freq_qos_update_request(policy->max_freq_req, high ? hpc_freq_high() : hpc_freq_low());
    if (ret < 0)
    {
        pr_err("Failed to change the freq constraint!\n");
    }
    return ret;
}

static bool hpc_audit(void)
{
    struct timespec64 now;
    struct timespec64 delta;

    if (hpc_timeout())
    {
        hpc_freq_constraint(false);
        return false;
    }

    ktime_get_raw_ts64(&now);
    delta             = timespec64_sub(now, g_HPCLastTimeSpec);
    g_HPCLastTimeSpec = now;

    g_HPCRunning += delta.tv_sec * 1000 + delta.tv_nsec / 1000000;

    if (hpc_timeout())
    {
        hpc_freq_constraint(false);
        return false;
    }

    return true;
}

static void hpc_timer(struct timer_list *unused)
{
    if (hpc_audit())
        mod_timer(&g_HPCTimer, jiffies + HZ);
}
#endif

static int sstar_cpufreq_target_index(struct cpufreq_policy *policy, unsigned int index)
{
    struct cpufreq_freqs freqs;
    int                  ret;
    struct dev_pm_opp *  opp;
    unsigned long        new_freq;
    int                  opp_voltage_mV;
#if defined(CONFIG_SSTAR_VOLTAGE_IDAC_CTRL) || defined(CONFIG_SSTAR_PMIC)
    int voltage_mV;
#endif

    freqs.old = policy->cur;
    freqs.new = freq_table[index].frequency;

#ifdef CONFIG_SSTAR_CPU_FREQ_THROTTLER
    if (freqs.new == hpc_freq_high())
    {
        if (hpc_timeout())
            freqs.new = hpc_freq_low();

        ktime_get_raw_ts64(&g_HPCLastTimeSpec);
        mod_timer(&g_HPCTimer, jiffies + HZ);
    }
    else
    {
        struct timespec64 now;
        unsigned int      delta;

        del_timer_sync(&g_HPCTimer);

        if (freqs.old == hpc_freq_high() && (!hpc_timeout()))
        {
            ktime_get_raw_ts64(&now);
            if (timespec64_compare(&now, &g_HPCLastTimeSpec) > 0)
            {
                delta = ((s64)now.tv_sec - g_HPCLastTimeSpec.tv_sec) * 1000
                        + ((s64)now.tv_nsec - g_HPCLastTimeSpec.tv_nsec) / 1000000;
                // Only increase it, don't call hpc_audit() here to
                // avoid recursive calling of freq update API.
                g_HPCRunning += delta;
            }
        }
    }
#endif
    new_freq = freqs.new * 1000;

    opp = dev_pm_opp_find_freq_ceil(cpu, &new_freq);
    if (IS_ERR(opp))
    {
        pr_err("[%s] %d not found in OPP\n", __func__, freqs.new);
        return -EINVAL;
    }

    opp_voltage_mV = dev_pm_opp_get_voltage(opp) / 1000;

#if defined(CONFIG_SSTAR_VOLTAGE_IDAC_CTRL) || defined(CONFIG_SSTAR_PMIC)
    ret = clk_round_rate(policy->clk, new_freq);
    if (ret < 0)
    {
        return ret;
    }

    if (get_core_voltage("cpu_power", &voltage_mV) != 0)
    {
        return -EPERM;
    }

    if (opp_voltage_mV > voltage_mV)
    {
        if (set_core_voltage("cpu_power", VOLTAGE_DEMANDER_CPUFREQ, opp_voltage_mV) != 0)
        {
            return -EPERM;
        }
        udelay(100); // delay 100us to wait voltage be stable (from low to high).
        ret = clk_set_rate(policy->clk, new_freq);
    }
    else
    {
        ret = clk_set_rate(policy->clk, new_freq);
        udelay(100); // delay 100us to wait clock be stable (from high to low).
        if (set_core_voltage("cpu_power", VOLTAGE_DEMANDER_CPUFREQ, opp_voltage_mV) != 0)
        {
            clk_set_rate(policy->clk, freqs.old * 1000);
            return -EPERM;
        }
    }
#else
    ret = clk_set_rate(policy->clk, new_freq);
#endif

    last_voltage_mV = opp_voltage_mV;
    if (!ret)
        last_freq = new_freq;

    return ret;
}

static ssize_t show_cpufreq_testout(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    char *str       = buf;
    char *end       = buf + PAGE_SIZE;
    u16   reg_value = 0;
    u32   freq      = 0;

    // test bus enable (add for power saving)
    OUTREG8(BASE_REG_RIU_PA + (0x10221a << 1) + 1, 0x80);
    udelay(1000);

    if ((INREG8(BASE_REG_RIU_PA + (0x102216 << 1)) & BIT0) != BIT0)
    {
        OUTREG8(BASE_REG_RIU_PA + (0x102216 << 1), 0x01);
        OUTREG8(BASE_REG_RIU_PA + (0x101EEE << 1), 0x04);
        OUTREG8(BASE_REG_RIU_PA + (0x101EEA << 1), 0x04);
        OUTREG8(BASE_REG_RIU_PA + (0x101EEA << 1) + 1, 0x40);
        OUTREG8(BASE_REG_RIU_PA + (0x101EEC << 1), 0x01);
        OUTREG8(BASE_REG_RIU_PA + (0x101EE0 << 1) + 1, 0x00);
        OUTREG8(BASE_REG_RIU_PA + (0x101EE0 << 1) + 1, 0x80);
        udelay(1000);
    }
    reg_value = (INREG8(BASE_REG_RIU_PA + (0x101EE2 << 1)) | (INREG8(BASE_REG_RIU_PA + (0x101EE2 << 1) + 1) << 8));
    // freq = (reg_value * 4000)/83333;
    freq = reg_value * 48000;

    str += scnprintf(str, end - str, "%d\n", freq);

    // disable testout_sel
    OUTREG8(BASE_REG_RIU_PA + (0x102216 << 1), 0x00);

    // test bus disable (add for power saving)
    OUTREG8(BASE_REG_RIU_PA + (0x10221a << 1) + 1, 0x00);

    return (str - buf);
}

static ssize_t store_cpufreq_testout(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    u32 enable;
    if (sscanf(buf, "%d", &enable) <= 0)
        return 0;

    if (enable)
    {
        pr_info("[CPUFREQ] Freq testout ON\n");
        OUTREG8(BASE_REG_RIU_PA + (0x102216 << 1), 0x01);
        OUTREG8(BASE_REG_RIU_PA + (0x101EEE << 1), 0x04);
        OUTREG8(BASE_REG_RIU_PA + (0x101EEA << 1), 0x04);
        OUTREG8(BASE_REG_RIU_PA + (0x101EEA << 1) + 1, 0x40);
        OUTREG8(BASE_REG_RIU_PA + (0x101EEC << 1), 0x01);
        OUTREG8(BASE_REG_RIU_PA + (0x101EE0 << 1) + 1, 0x00);
        OUTREG8(BASE_REG_RIU_PA + (0x101EE0 << 1) + 1, 0x80);
    }
    else
    {
        pr_info("[CPUFREQ] Freq testout OFF\n");
        OUTREG8(BASE_REG_RIU_PA + (0x102216 << 1), 0x00);
        OUTREG8(BASE_REG_RIU_PA + (0x101EEE << 1), 0x00);
        OUTREG8(BASE_REG_RIU_PA + (0x101EEA << 1), 0x00);
        OUTREG8(BASE_REG_RIU_PA + (0x101EEA << 1) + 1, 0x00);
        OUTREG8(BASE_REG_RIU_PA + (0x101EEC << 1), 0x00);
        OUTREG8(BASE_REG_RIU_PA + (0x101EE0 << 1) + 1, 0x00);
    }

    return count;
}
define_one_global_rw(cpufreq_testout);

static ssize_t show_temp_out(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += scnprintf(str, end - str, "Temp=%d\n", g_sCurrentTemp);

    return (str - buf);
}
define_one_global_ro(temp_out);

static ssize_t show_sidd_out(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += scnprintf(str, end - str, "%d\n", ic_info.sidd);

    return (str - buf);
}
define_one_global_ro(sidd_out);

static ssize_t show_rosc_out(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += scnprintf(str, end - str, "%d\n", ic_info.rosc);

    return (str - buf);
}
define_one_global_ro(rosc_out);

static ssize_t show_temp_adjust_threshold_lo(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += scnprintf(str, end - str, "%d\n", g_sCurrentTempThreshLo);

    return (str - buf);
}

static ssize_t store_temp_adjust_threshold_lo(struct kobject *kobj, struct kobj_attribute *attr, const char *buf,
                                              size_t count)
{
    u32 value;

    if (sscanf(buf, "%d", &value) <= 0)
        return 0;

    g_sCurrentTempThreshLo = value;

    return count;
}
define_one_global_rw(temp_adjust_threshold_lo);

static ssize_t show_temp_adjust_threshold_hi(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += scnprintf(str, end - str, "%d\n", g_sCurrentTempThreshHi);

    return (str - buf);
}

static ssize_t store_temp_adjust_threshold_hi(struct kobject *kobj, struct kobj_attribute *attr, const char *buf,
                                              size_t count)
{
    u32 value;

    if (sscanf(buf, "%d", &value) <= 0)
        return 0;

    g_sCurrentTempThreshHi = value;

    return count;
}
define_one_global_rw(temp_adjust_threshold_hi);

static int monitor_temp_thread_handler(void *data)
{
    while (!kthread_should_stop())
    {
        msleep_interruptible(1000);

        g_sCurrentTemp = msys_get_temp() / 1000;
    }

    return 0;
}

int sstar_cpufreq_verify(struct cpufreq_policy_data *policy)
{
    unsigned int                    idx               = 0;
    struct cpufreq_frequency_table *freq_table_verify = freq_table;

    pr_info("request for verification of policy (%u - %u kHz) for cpu %u\n", policy->min, policy->max, policy->cpu);

    freq_table_verify = kzalloc(sizeof(struct cpufreq_frequency_table) * opp_cnt, GFP_KERNEL);
    memcpy(freq_table_verify, freq_table, sizeof(struct cpufreq_frequency_table) * opp_cnt);

    cpufreq_verify_within_cpu_limits(policy);

    if (policy->max <= largest_freq && policy->max > policy->cpuinfo.max_freq)
    {
        policy->cpuinfo.max_freq = policy->max;
    }

    while (freq_table_verify[idx].frequency != CPUFREQ_TABLE_END)
    {
        if (freq_table_verify[idx].frequency > policy->max)
        {
            freq_table_verify[idx].frequency = CPUFREQ_ENTRY_INVALID;
        }
        idx++;
    }
    memcpy(policy->freq_table, freq_table_verify, sizeof(struct cpufreq_frequency_table) * opp_cnt);

    kfree(freq_table_verify);
    cpufreq_verify_within_cpu_limits(policy);

    pr_info("verification lead to (%u - %u kHz) for cpu %u\n", policy->min, policy->max, policy->cpu);

    return 0;
}

static int sstar_cpufreq_init(struct cpufreq_policy *policy)
{
    int                 ret;
    struct task_struct *thr = NULL;
    unsigned int        idx = 0;

    if (policy->cpu != 0)
        return -EINVAL;

    policy->clk = devm_clk_get(cpu, 0);
    if (IS_ERR(policy->clk))
    {
        pr_err("[%s] get cpu clk fail\n", __func__);
        return PTR_ERR(policy->clk);
    }

    ret = dev_pm_opp_init_cpufreq_table(cpu, &freq_table);
    if (ret)
    {
        pr_err("[%s] init OPP fail\n", __func__);
        return ret;
    }

    for (idx = 0; freq_table[idx].frequency != CPUFREQ_TABLE_END; idx++)
    {
        if (freq_table[idx].frequency > largest_freq)
        {
            largest_freq = freq_table[idx].frequency;
        }
    }
    opp_cnt = idx + 1; // include CPUFREQ_TABLE_END

    sstar_cpufreq_calibration(policy, freq_table, opp_cnt);

    // We will update temperature after 1sec.
    // Drop first value due to one adc need cost 8ch*8.9usec.
    msys_get_temp();

    // create a thread for monitor temperature
    thr = kthread_run(monitor_temp_thread_handler, NULL, "monitor_temp");
    if (!thr)
    {
        pr_info("kthread_run fail");
    }

    pr_info("[%s] Current clk=%lu\n", __func__, clk_get_rate(policy->clk));

    return ret;
}

static int sstar_cpufreq_exit(struct cpufreq_policy *policy)
{
    dev_pm_opp_free_cpufreq_table(cpu, &freq_table);

    return 0;
}

#ifdef CONFIG_SSTAR_PMIC
static int pmic_reboot_notify_sys(struct notifier_block *this, unsigned long code, void *unused)
{
    /* we need set cpu_power to 1.0v for the board with PMIC */
    if (clk_get_rate(cpu_clk) >= CPU_DEFAULT_FREQUENCE)
    {
        clk_set_rate(cpu_clk, VOLTAGE_DEMANDER_INIT);
        set_core_voltage("cpu_power", VOLTAGE_DEMANDER_INIT, 1000);
    }
    else
    {
        set_core_voltage("cpu_power", VOLTAGE_DEMANDER_INIT, 1000);
        clk_set_rate(cpu_clk, CPU_DEFAULT_FREQUENCE);
    }

    return NOTIFY_DONE;
}

static struct notifier_block pmic_reboot_notifier = {
    .notifier_call = pmic_reboot_notify_sys,
};
#endif

static struct cpufreq_driver sstar_cpufreq_driver = {
    .flags        = CPUFREQ_IS_COOLING_DEV,
    .verify       = sstar_cpufreq_verify,
    .attr         = cpufreq_generic_attr,
    .target_index = sstar_cpufreq_target_index,
    .get          = cpufreq_generic_get,
    .init         = sstar_cpufreq_init,
    .exit         = sstar_cpufreq_exit,
    .name         = "sstar cpufreq",
};

static int sstar_cpufreq_probe(struct platform_device *pdev)
{
    int            ret;
    struct clk *   clk;
    struct clk_hw *hw_parent;

    cpu = get_cpu_device(0);

    cpu_clk = devm_clk_get(cpu, 0);
    if (IS_ERR(cpu_clk))
    {
        pr_err("[%s] get cpu clk fail\n", __func__);
        return PTR_ERR(cpu_clk);
    }

    clk = of_clk_get(pdev->dev.of_node, 0);
    if (IS_ERR(clk))
    {
        ret = PTR_ERR(clk);
        return ret;
    }
    else
    {
        hw_parent = clk_hw_get_parent_by_index(__clk_get_hw(clk), 0); // select mux 0
        if (!hw_parent)
            return -ENXIO;

        ret = clk_set_parent(clk, hw_parent->clk);
        if (ret)
            return ret;

        ret = clk_prepare_enable(clk);
        if (ret)
            return ret;
    }

    sstar_cpufreq_set_ic_info();

    if (ic_info.ic_type == SSTAR_IC_TYPE_L0)
        dev_pm_opp_set_prop_name(cpu, "L0");
    else if (ic_info.ic_type == SSTAR_IC_TYPE_L1)
        dev_pm_opp_set_prop_name(cpu, "L1");
    else if (ic_info.ic_type == SSTAR_IC_TYPE_L2)
        dev_pm_opp_set_prop_name(cpu, "L2");
    else if (ic_info.ic_type == SSTAR_IC_TYPE_L3)
        dev_pm_opp_set_prop_name(cpu, "L3");

    if (dev_pm_opp_of_add_table(cpu))
    {
        pr_err("[%s] add OPP fail\n", __func__);
        return -EINVAL;
    }

    platform_set_drvdata(pdev, clk);

    ret = sysfs_create_file(cpufreq_global_kobject, &cpufreq_testout.attr);
    ret |= sysfs_create_file(cpufreq_global_kobject, &temp_adjust_threshold_lo.attr);
    ret |= sysfs_create_file(cpufreq_global_kobject, &temp_adjust_threshold_hi.attr);
    ret |= sysfs_create_file(cpufreq_global_kobject, &temp_out.attr);
    ret |= sysfs_create_file(cpufreq_global_kobject, &sidd_out.attr);
    ret |= sysfs_create_file(cpufreq_global_kobject, &rosc_out.attr);
#ifdef CONFIG_SSTAR_CPU_FREQ_THROTTLER
    ret |= sysfs_create_file(cpufreq_global_kobject, &hpc_account.attr);
#endif

    if (ret)
    {
        pr_err("[%s] create file fail\n", __func__);
    }

#ifdef CONFIG_SSTAR_PMIC
    if (0 != register_reboot_notifier(&pmic_reboot_notifier))
    {
        return -EINVAL;
    }
#endif

    return cpufreq_register_driver(&sstar_cpufreq_driver);
}

static int sstar_cpufreq_remove(struct platform_device *pdev)
{
    struct clk *clk = platform_get_drvdata(pdev);

    clk_disable_unprepare(clk);

    sysfs_remove_file(cpufreq_global_kobject, &cpufreq_testout.attr);
    sysfs_remove_file(cpufreq_global_kobject, &temp_adjust_threshold_lo.attr);
    sysfs_remove_file(cpufreq_global_kobject, &temp_adjust_threshold_hi.attr);
    sysfs_remove_file(cpufreq_global_kobject, &temp_out.attr);
    sysfs_remove_file(cpufreq_global_kobject, &sidd_out.attr);
    sysfs_remove_file(cpufreq_global_kobject, &rosc_out.attr);
#ifdef CONFIG_SSTAR_CPU_FREQ_THROTTLER
    sysfs_remove_file(cpufreq_global_kobject, &hpc_account.attr);
#endif

    return cpufreq_unregister_driver(&sstar_cpufreq_driver);
}

#ifdef CONFIG_PM_SLEEP
static int sstar_cpufreq_suspend(struct platform_device *pdev, pm_message_t state)
{
#ifdef CONFIG_SSTAR_CPU_FREQ_THROTTLER
    g_HPCRunning = 0;
    hpc_freq_constraint(true);
#endif

#ifdef CONFIG_SSTAR_PMIC
    /* we need set cpu_power to 1.0v for the board with PMIC */
    if (clk_get_rate(cpu_clk) >= CPU_DEFAULT_FREQUENCE)
    {
        clk_set_rate(cpu_clk, CPU_DEFAULT_FREQUENCE);
        udelay(100); // delay 100us to wait voltage be stable (from low to high).
        if (set_core_voltage("cpu_power", VOLTAGE_DEMANDER_CPUFREQ, 1000) != 0)
        {
            return -EPERM;
        }
    }
    else
    {
        if (set_core_voltage("cpu_power", VOLTAGE_DEMANDER_CPUFREQ, 1000) != 0)
        {
            return -EPERM;
        }
        udelay(100); // delay 100us to wait voltage be stable (from low to high).
        clk_set_rate(cpu_clk, CPU_DEFAULT_FREQUENCE);
    }
#endif

    return 0;
}

static int sstar_cpufreq_resume(struct platform_device *pdev)
{
    int cur_freq;
    int ret = 0;

    cur_freq = clk_get_rate(cpu_clk);
    if ((cur_freq != last_freq) && (last_freq != 0x0))
    {
#if defined(CONFIG_SSTAR_VOLTAGE_IDAC_CTRL) || defined(CONFIG_SSTAR_PMIC)
        int voltage_mV;
        if (get_core_voltage("cpu_power", &voltage_mV) != 0)
        {
            return -EPERM;
        }

        if (last_voltage_mV > voltage_mV)
        {
            if (set_core_voltage("cpu_power", VOLTAGE_DEMANDER_CPUFREQ, last_voltage_mV) != 0)
            {
                return -EPERM;
            }
            udelay(100); // delay 100us to wait voltage be stable (from low to high).
            ret = clk_set_rate(cpu_clk, last_freq);
        }
        else
        {
            ret = clk_set_rate(cpu_clk, last_freq);
            udelay(100); // delay 100us to wait voltage be stable (from low to high).
            if (set_core_voltage("cpu_power", VOLTAGE_DEMANDER_CPUFREQ, last_voltage_mV) != 0)
            {
                clk_set_rate(cpu_clk, cur_freq);
                return -EPERM;
            }
        }
#else
        ret = clk_set_rate(cpu_clk, last_freq);
#endif
    }

    return ret;
}
#endif /* CONFIG_PM_SLEEP */

static const struct of_device_id sstar_cpufreq_of_match_table[] = {{.compatible = "sstar,cpufreq"}, {}};
MODULE_DEVICE_TABLE(of, sstar_cpufreq_of_match_table);

static struct platform_driver sstar_cpufreq_platdrv = {
    .driver =
        {
            .name           = "sstar_cpufreq",
            .owner          = THIS_MODULE,
            .of_match_table = sstar_cpufreq_of_match_table,
        },
    .probe  = sstar_cpufreq_probe,
    .remove = sstar_cpufreq_remove,
#ifdef CONFIG_PM_SLEEP
    .suspend = sstar_cpufreq_suspend,
    .resume  = sstar_cpufreq_resume,
#endif
};

module_platform_driver(sstar_cpufreq_platdrv);
