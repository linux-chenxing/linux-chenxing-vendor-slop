/*
 * pmic.c- Sigmastar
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

#include <linux/module.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/regulator/of_regulator.h>
#include <linux/regulator/driver.h>
#include <linux/regulator/machine.h>
#include <linux/debugfs.h>
#include "voltage_ctrl_demander.h"

#include <linux/rtc.h>
#include <linux/bcd.h>

//#define SSTAR_PMIC_DEBUG 1
#ifdef SSTAR_PMIC_DEBUG
#define pmic_dbg printk
#else
#define pmic_dbg(fmt, ...)
#endif
#define pmic_err printk

#define SSTAR_PWR_NUM 2

struct voltage_ctrl
{
    const char *            name;
    u32                     current_voltage;
    u8                      voltage_gpio_inited;
    struct device           dev_core;
    u8                      enable_scaling_voltage;
    struct platform_device *pdev;
    struct mutex            voltage_mutex;
    u32                     gpio_vid_pin;
    u32                     regulator_max_voltage;
    u32                     regulator_min_voltage;
    u32                     regulator_base_voltage;
    u32                     voltage_demander_request_value[VOLTAGE_DEMANDER_MAX];
    struct list_head        list;
};

const char *voltage_demander_name_bak[] = {FOREACH_DEMANDER(GENERATE_STRING)};

struct voltage_ctrl sstar_voltage_ctrl[SSTAR_PWR_NUM] = {{
                                                             .name = "cpu_power",
                                                         },
                                                         {
                                                             .name = "core_power",
                                                         }};

int sstar_pmic_set_voltage(const char *name, unsigned int min_uV, unsigned int max_uV)
{
    struct regulator *my_regulator;
    int               ret = 0;

    pmic_dbg("%s %d: name = %s min_uV = %d max_uV = %d\n", __func__, __LINE__, name, min_uV, max_uV);
    if (name == NULL)
    {
        pr_err("%s: input name is NULL\n", __func__);
        return -EINVAL;
    }

    my_regulator = regulator_get(NULL, name);
    if (IS_ERR(my_regulator))
    {
        pr_err("%s: no found %s regulator\n", __func__, name);
        return -EPERM;
    }

    pmic_dbg("%s %d min_uV = %d max_uV = %d\n", __func__, __LINE__, min_uV, max_uV);
    ret = regulator_set_voltage(my_regulator, min_uV, max_uV);
    if (ret != 0)
    {
        pr_err("%s : set voltage fail\n", __func__);
        return -EPERM;
    }

    regulator_put(my_regulator);

    return 0;
}

int sstar_pmic_get_voltage(const char *name, unsigned int *uV)
{
    struct regulator *my_regulator;
    int               voltage;

    pmic_dbg("%s %d: name = %s \n", __func__, __LINE__, name);
    if (name == NULL)
    {
        pr_err("%s: input name is NULL\n", __func__);
        return -EINVAL;
    }

    my_regulator = regulator_get(NULL, name);
    if (IS_ERR(my_regulator))
    {
        pr_err("%s: no found %s regulator\n", __func__, name);
        return -EPERM;
    }

    voltage = regulator_get_voltage(my_regulator);
    if (voltage < 0)
    {
        pr_err("%s: get voltage fail\n", __func__);
        return -EPERM;
    }

    *uV = voltage;
    regulator_put(my_regulator);
    pmic_dbg("%s %d: name = %s uV = %d\n", __func__, __LINE__, name, *uV);

    return 0;
}

int sstar_voltage_ctrl_init(void)
{
    int i = 0;
    int j = 0;

    for (i = 0; i < SSTAR_PWR_NUM; i++)
    {
        if (sstar_voltage_ctrl[i].name == NULL)
        {
            continue;
        }
        for (j = 0; j < VOLTAGE_DEMANDER_MAX; j++)
        {
            sstar_voltage_ctrl[i].voltage_demander_request_value[j] = 0;
        }
        mutex_init(&sstar_voltage_ctrl[i].voltage_mutex);
    }

    return 0;
}

static struct voltage_ctrl *get_pmic_ctrl(const char *name)
{
    int i = 0;

    for (i = 0; i < SSTAR_PWR_NUM; i++)
    {
        if (!strcmp(sstar_voltage_ctrl[i].name, name))
        {
            return &sstar_voltage_ctrl[i];
        }
    }
    return NULL;
}

int set_core_voltage(const char *name, VOLTAGE_DEMANDER_E demander, u32 mV)
{
    struct voltage_ctrl *ctrl;
    u32                  vcore_max = 0;
    int                  i         = 0;
    int                  ret       = 0;

    pmic_dbg("%s: name = %s  mV = %d mv\n", __FUNCTION__, name, mV);
    if (demander >= VOLTAGE_DEMANDER_MAX)
    {
        pmic_err("[Core Voltage] %s: demander number is out of range (%d)\n", __FUNCTION__, demander);
        return -EINVAL;
    }

    ctrl = get_pmic_ctrl(name);
    if (!ctrl)
    {
        pmic_err("[Core Voltage] %s: volage ctrl is null (%s)\n", __FUNCTION__, name);
        return -EINVAL;
    }

    mutex_lock(&ctrl->voltage_mutex);
    ctrl->voltage_demander_request_value[demander] = mV;
    pmic_dbg("[Core Voltage] %s: %s request %dmV\n", __FUNCTION__, voltage_demander_name_bak[demander], mV);

    for (i = 0; i < VOLTAGE_DEMANDER_MAX; i++)
    {
        vcore_max = max(vcore_max, ctrl->voltage_demander_request_value[i]);
    }

    vcore_max = vcore_max * 1000; /* mv -> uv */

    ret = sstar_pmic_set_voltage(ctrl->name, vcore_max, vcore_max);
    if (ret != 0)
    {
        mutex_unlock(&ctrl->voltage_mutex);
        pr_err("[Core Voltage] %s: set voltage fail (%s)\n", __FUNCTION__, name);
        return -EINVAL;
    }

    ctrl->current_voltage = vcore_max / 1000; /*uv -> *mv*/

    pmic_dbg("%s:Now %s voltage is = %d mv\n", __FUNCTION__, name, vcore_max);

    mutex_unlock(&ctrl->voltage_mutex);

    return 0;
}

EXPORT_SYMBOL(set_core_voltage);

int get_core_voltage(const char *name, u32 *mV)
{
    struct voltage_ctrl *ctrl;
    u32                  vcore_max = 0;
    int                  ret       = 0;

    pmic_dbg("%s: name = %s\n", __FUNCTION__, name);
    ctrl = get_pmic_ctrl(name);
    if (!ctrl)
    {
        pmic_dbg("[Core Voltage] %s: volage ctrl is null (%s)\n", __FUNCTION__, name);
        return -EINVAL;
    }

    mutex_lock(&ctrl->voltage_mutex);

    ret = sstar_pmic_get_voltage(name, &vcore_max);
    if (ret != 0)
    {
        mutex_unlock(&ctrl->voltage_mutex);
        pr_err("[Core Voltage] %s: get voltage fail (%s)\n", __FUNCTION__, name);
        return -EINVAL;
    }

    ctrl->current_voltage = vcore_max / 1000; /*uv -> *mv*/
    *mV                   = vcore_max / 1000;

    pmic_dbg("%s:Now %s voltage is = %d mv\n", __FUNCTION__, name, vcore_max);

    mutex_unlock(&ctrl->voltage_mutex);

    return 0;
}
EXPORT_SYMBOL(get_core_voltage);

static int sstar_pmic_debug_open(struct inode *inode, struct file *file)
{
    pmic_dbg("%s .%d\n", __func__, __LINE__);
    return 0;
}

static ssize_t sstar_pmic_debug_write(struct file *file, const char __user *data, size_t len, loff_t *ppos)
{
    char buf[100];
    char name[50];
    int  voltage  = 0;
    int  demander = 0;
    int  n        = 0;
    int  ret      = -1;

    pmic_dbg("%s .%d\n", __func__, __LINE__);

    if (copy_from_user(buf, data, len))
    {
        pmic_err("copy_from_user error %s\n", __func__);
        goto OUT;
    }
    n = sscanf(buf, "%s %d %d", (char *)&name, (unsigned int *)&voltage, (unsigned int *)&demander);
    if (n != 3)
    {
        printk("input: [name] [voltage] [demander]\n");
        printk("        name : cpu_power/core_power/\n");
        printk("        voltage:  unit mv\n");
        printk("        demander: 0 - VOLTAGE_DEMANDER_INIT\n");
        printk("                  1 - VOLTAGE_DEMANDER_CPUFREQ\n");
        printk("                  2 - VOLTAGE_DEMANDER_TEMPERATURE\n");
        printk("                  3 - VOLTAGE_DEMANDER_USER\n");
        goto OUT;
    }

    printk("[%s] : %s request %dmV\n", name, voltage_demander_name_bak[demander], voltage);

    ret = set_core_voltage(name, demander, voltage);

    get_core_voltage(name, &voltage);
    printk("Now  %s voltage is: %10d  mv \n\n", name, voltage);
OUT:
    return len;
}

static ssize_t sstar_pmic_debug_read(struct file *filp, char __user *to, size_t len, loff_t *ppos)
{
    int i       = 0;
    int voltage = 0;
    int ret     = 0;

    for (i = 0; i < SSTAR_PWR_NUM - 1; i++)
    {
        if (sstar_voltage_ctrl[i].name == NULL)
            continue;
        voltage = 0;
        ret     = get_core_voltage(sstar_voltage_ctrl[i].name, &voltage);
        if (ret != 0)
            continue;

        printk("-------------------------------------------   ---------\n");
        printk("       Regulator: %10s             now Voltage is: %10d  mv \n\n", sstar_voltage_ctrl[i].name, voltage);
        printk("                 VOLTAGE_DEMANDER_INIT        -- %10d\n",
               sstar_voltage_ctrl[i].voltage_demander_request_value[0]);
        printk("                 VOLTAGE_DEMANDER_CPUFREQ     -- %10d\n",
               sstar_voltage_ctrl[i].voltage_demander_request_value[1]);
        printk("                 VOLTAGE_DEMANDER_TEMPERATURE -- %10d\n",
               sstar_voltage_ctrl[i].voltage_demander_request_value[2]);
        printk("                 VOLTAGE_DEMANDER_USER        -- %10d\n",
               sstar_voltage_ctrl[i].voltage_demander_request_value[3]);
    }

    return 0;
}

static const struct file_operations sstar_pmic_debug_fops = {
    .open  = sstar_pmic_debug_open,
    .write = sstar_pmic_debug_write,
    .read  = sstar_pmic_debug_read,
};

static int sstar_pmic_open(struct inode *inode, struct file *file)
{
    pmic_dbg("%s .%d\n", __func__, __LINE__);
    return 0;
}

static ssize_t sstar_pmic_write(struct file *file, const char __user *data, size_t len, loff_t *ppos)
{
    pmic_dbg("%s .%d\n", __func__, __LINE__);
    return 0;
}

static ssize_t sstar_pmic_read(struct file *filp, char __user *to, size_t len, loff_t *ppos)
{
    pmic_dbg("%s .%d\n", __func__, __LINE__);
    return 0;
}

static const struct file_operations sstar_pmic_fops = {
    .open  = sstar_pmic_open,
    .write = sstar_pmic_write,
    .read  = sstar_pmic_read,
};

static const struct file_operations pmic_fops = {
    .owner = THIS_MODULE,
};

static struct miscdevice pmic_miscdev = {
    .minor = MISC_DYNAMIC_MINOR, // 动态分配次设备号
    .name  = "sstar_pmic",       // 设备节点名
    .fops  = &sstar_pmic_fops    // 设备文件操作
};

static int __init pmic_init(void)
{
    int ret;

    ret = misc_register(&pmic_miscdev);
    if (ret)
    {
        pmic_err(KERN_ERR "pmic_dev: misc_register failed\n");
        return ret;
    }
    sstar_voltage_ctrl_init();
    debugfs_create_file("sstar_pmic", S_IFREG | S_IRUGO, NULL, NULL, &sstar_pmic_debug_fops);
    return 0;
}

static void __exit pmic_exit(void)
{
    misc_deregister(&pmic_miscdev);
    pmic_dbg(KERN_INFO "pmic_dev: unregistered\n");
}

module_init(pmic_init);
module_exit(pmic_exit);

MODULE_LICENSE("GPL");
