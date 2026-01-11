/*
 * sstar_thermal.c- Sigmastar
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
#include <linux/thermal.h>
#include <ms_types.h>
#include <ms_platform.h>
#include <registers.h>
#include <ms_msys.h>

#define SSTAR_THERMAL_CRITICAL_THRESHOLD (120000)

struct sstar_thermal_priv
{
    struct thermal_zone_device *tzd;
    struct mutex                lock;
    struct device *             dev;
};

static u32 test_temp = 0;

static int sstar_thermal_get_temp(void *data, int *temp)
{
    struct sstar_thermal_priv *priv = data;

    if (!priv->tzd)
        return -EAGAIN;

    mutex_lock(&priv->lock);
    *temp = msys_get_temp();
    mutex_unlock(&priv->lock);

    return 0;
}

static const struct thermal_zone_of_device_ops sstar_of_thermal_ops = {
    .get_temp = sstar_thermal_get_temp,
};

static ssize_t test_temp_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    int ret;
    u32 value;

    ret = kstrtou32(buf, 0, &value);
    if (ret)
    {
        printk("correct format: echo xxx > test_temp\n");
        return ret;
    }

    test_temp = value;

    return count;
}
static DEVICE_ATTR_WO(test_temp);

static struct attribute *attrs[] = {
    &dev_attr_test_temp.attr,
    NULL,
};

static struct attribute_group attr_group = {
    .attrs = attrs,
};

static int sstar_thermal_probe(struct platform_device *pdev)
{
    struct sstar_thermal_priv *priv;
    int                        ret;

    priv = devm_kzalloc(&pdev->dev, sizeof(*priv), GFP_KERNEL);
    if (!priv)
        return -ENOMEM;

    mutex_init(&priv->lock);
    priv->tzd = thermal_zone_of_sensor_register(&pdev->dev, 0, priv, &sstar_of_thermal_ops);

    if (devm_device_add_group(&priv->tzd->device, &attr_group))
    {
        ret = PTR_ERR(priv->tzd);
        dev_err(&pdev->dev, "failed to devm_device_add_group: %d\n", ret);
        goto err;
    }

    if (IS_ERR(priv->tzd))
    {
        ret = PTR_ERR(priv->tzd);
        dev_err(&pdev->dev, "failed to register sensor: %d\n", ret);
        goto err;
    }

    if (priv->tzd->tzp->slope == 0)
    {
        thermal_zone_of_sensor_unregister(&pdev->dev, priv->tzd);
        dev_err(&pdev->dev, "coefficients of sensor is invalid\n");
        ret = -EINVAL;
        goto err;
    }

    priv->dev = &pdev->dev;
    platform_set_drvdata(pdev, priv);

    return 0;

err:
    return ret;
}

static int sstar_thermal_exit(struct platform_device *pdev)
{
    // struct sstar_thermal_priv *priv = platform_get_drvdata(pdev);
    return 0;
}

static const struct of_device_id sstar_thermal_id_table[] = {{.compatible = "sstar,thermal"}, {}};
MODULE_DEVICE_TABLE(of, sstar_thermal_id_table);

#ifdef CONFIG_PM_SLEEP
static int sstar_thermal_suspend(struct device *dev)
{
    // struct sstar_thermal_priv *priv = dev_get_drvdata(dev);
    return 0;
}

static int sstar_thermal_resume(struct device *dev)
{
    int                        temp;
    struct sstar_thermal_priv *priv = dev_get_drvdata(dev);

    // Drop first value due to one adc need cost 8ch*8.9usec.
    sstar_thermal_get_temp(priv, &temp);

    return 0;
}
#endif

static SIMPLE_DEV_PM_OPS(sstar_thermal_pm_ops, sstar_thermal_suspend, sstar_thermal_resume);

static struct platform_driver sstar_thermal_driver = {
    .probe  = sstar_thermal_probe,
    .remove = sstar_thermal_exit,
    .driver =
        {
            .name           = "sstar_thermal",
            .of_match_table = sstar_thermal_id_table,
            .pm             = &sstar_thermal_pm_ops,
        },
};
module_platform_driver(sstar_thermal_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Sstar thermal driver");
MODULE_AUTHOR("SSTAR");
