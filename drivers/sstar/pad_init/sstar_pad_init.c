/*
 * sstar_pad_init.c- Sigmastar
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
#include <linux/moduleparam.h>
#include <linux/init.h>
#include <linux/sched.h>
#include <linux/kernel.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/slab.h>
#include <mdrv_types.h>
#include <pad_init.h>
#include <drv_gpio.h>
#include <gpio.h>

#define PAD_INIT_DEBUG 0

#if PAD_INIT_DEBUG
#define pad_print(x, args...) \
    {                         \
        printk(x, ##args);    \
    }
#else
#define pad_print(x, args...) \
    {                         \
    }
#endif

#define PAD_INIT_NAME "schematic"

typedef struct
{
    u32 pad_index;
    u32 direction;
    u32 level_sta;
    u32 pull_sta;
    u32 drv_level;
} pad_init_info;

static int            n_pad      = 0;
static pad_init_info *p_pad_init = NULL;

int sstar_pad_init_active(void)
{
    return (p_pad_init) ? 1 : 0;
}
EXPORT_SYMBOL(sstar_pad_init_active);

static int sstar_pad_init_dts(struct device_node *np)
{
    int nPad;

    if (0 >= (nPad = of_property_count_elems_of_size(np, PAD_INIT_NAME, sizeof(pad_init_info))))
    {
        pad_print("[%s][%d] invalid dts of pad_init.schematic\n", __FUNCTION__, __LINE__);
        return -1;
    }
    if (NULL == (p_pad_init = kmalloc(nPad * sizeof(pad_init_info), GFP_KERNEL)))
    {
        pad_print("[%s][%d] kmalloc fail\n", __FUNCTION__, __LINE__);
        return -1;
    }
    if (of_property_read_u32_array(np, PAD_INIT_NAME, (u32 *)p_pad_init, nPad * sizeof(pad_init_info) / sizeof(u32)))
    {
        pad_print("[%s][%d] of_property_read_u8_array fail\n", __FUNCTION__, __LINE__);
        kfree(p_pad_init);
        p_pad_init = NULL;
        return -1;
    }
    n_pad = nPad;

    {
        int i;
        pad_print("[%s][%d] *******************************\n", __FUNCTION__, __LINE__);
        for (i = 0; i < n_pad; i++)
        {
            pad_print(
                "[%s][%d] (Pad_index, Direction, Level_State, Pull_State, Driving_Level) = (%d, %d, %d, %d, %d)\n",
                __FUNCTION__, __LINE__, p_pad_init[i].pad_index, p_pad_init[i].direction, p_pad_init[i].level_sta,
                p_pad_init[i].pull_sta, p_pad_init[i].drv_level);

            if (p_pad_init[i].direction == GPIO_DIR_OUT)
            {
                sstar_gpio_pad_set((U8)p_pad_init[i].pad_index);
                if (p_pad_init[i].level_sta == GPIO_LEVEL_HIGH)
                {
                    sstar_gpio_set_high((U8)p_pad_init[i].pad_index);
                }
                else if (p_pad_init[i].level_sta == GPIO_LEVEL_LOW)
                {
                    sstar_gpio_set_low((U8)p_pad_init[i].pad_index);
                }
                else
                {
                    sstar_gpio_pad_oen((U8)p_pad_init[i].pad_index);
                    pad_print("PAD%d is not set direction in pad_init\n", p_pad_init[i].pad_index);
                }
            }
            else if (p_pad_init[i].direction == GPIO_DIR_IN)
            {
                sstar_gpio_pad_set((U8)p_pad_init[i].pad_index);
                sstar_gpio_pad_odn((U8)p_pad_init[i].pad_index);
            }
            else
            {
                pad_print("PAD%d is not set to gpio mode\n", p_pad_init[i].pad_index);
            }

            if (p_pad_init[i].pull_sta == PAD_HIZ)
            {
                sstar_gpio_pull_off((U8)p_pad_init[i].pad_index);
            }
            else if (p_pad_init[i].pull_sta == PAD_PULL_UP)
            {
                sstar_gpio_pull_up((U8)p_pad_init[i].pad_index);
            }
            else if (p_pad_init[i].pull_sta == PAD_PULL_DOWN)
            {
                sstar_gpio_pull_down((U8)p_pad_init[i].pad_index);
            }
            else
            {
                pad_print("PAD%d is in the default pull state\n", p_pad_init[i].pad_index);
            }

            if (p_pad_init[i].drv_level != PAD_DRV_DEFAULT)
            {
                sstar_gpio_drv_set((U8)p_pad_init[i].pad_index, (U8)p_pad_init[i].drv_level);
            }
            else
            {
                pad_print("PAD%d is in the default driving level\n", p_pad_init[i].pad_index);
            }
        }
        pad_print("[%s][%d] *******************************\n", __FUNCTION__, __LINE__);
    }

    return 0;
}

#ifdef CONFIG_PM_SLEEP
static int sstar_pad_init_suspend(struct device *dev)
{
    pad_print("%s\r\n", __FUNCTION__);
    if (p_pad_init)
    {
        kfree(p_pad_init);
        p_pad_init = NULL;
    }
    return 0;
}

static int sstar_pad_init_resume(struct device *dev)
{
    pad_print("%s\r\n", __FUNCTION__);
    sstar_pad_init_dts(dev->of_node);
    return 0;
}
#else
#define sstar_pad_init_suspend NULL
#define sstar_pad_init_resume  NULL
#endif

static int sstar_pad_init_probe(struct platform_device *pdev)
{
    sstar_pad_init_dts(pdev->dev.of_node);
    return 0;
}

static const struct of_device_id sstar_pad_init_of_match[] = {
    {.compatible = "sstar,pad-init"},
    {},
};

static const struct dev_pm_ops sstar_pad_init_pm_ops = {
    .suspend_late = sstar_pad_init_suspend,
    .resume_early = sstar_pad_init_resume,
};

static struct platform_driver sstar_pad_init_driver = {
    .driver =
        {
            .name           = "pad_init",
            .owner          = THIS_MODULE,
            .of_match_table = sstar_pad_init_of_match,
            .pm             = &sstar_pad_init_pm_ops,
        },
    .probe = sstar_pad_init_probe,
};

static int __init sstar_pad_init_init(void)
{
    return platform_driver_register(&sstar_pad_init_driver);
}

static void sstar_pad_init_exit(void)
{
    platform_driver_unregister(&sstar_pad_init_driver);
}

postcore_initcall_sync(sstar_pad_init_init);
module_exit(sstar_pad_init_exit);

MODULE_AUTHOR("SSTAR");
MODULE_DESCRIPTION("pad_init driver");
MODULE_LICENSE("GPL");
