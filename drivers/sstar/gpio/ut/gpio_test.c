/*
 * gpio_test.c- Sigmastar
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

///////////////////////////////////////////////////////////////////////////////
/// @file      gpio_test.c
/// @brief     GPIO IRQ Test Code for Linux Kernel Space
///////////////////////////////////////////////////////////////////////////////

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/rtc.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/types.h>
#include <linux/sched.h>
#include "cam_os_wrapper.h"
#include <linux/gpio.h>
#include <linux/interrupt.h>
#include <linux/delay.h>

#define MAX_PARAM 5

int num_param      = 0;
int pin[MAX_PARAM] = {0};
module_param_array(pin, int, &num_param, 0644);
MODULE_PARM_DESC(pin, "gpio index");
int out[MAX_PARAM] = {0};
module_param_array(out, int, &num_param, 0644);
MODULE_PARM_DESC(out, "gpio direction, 0 as in, 1 as out");
int level[MAX_PARAM] = {0};
module_param_array(level, int, &num_param, 0644);
MODULE_PARM_DESC(level, "gpio out val, valid only as output");
int irq[MAX_PARAM] = {0};
module_param_array(irq, int, &num_param, 0644);
MODULE_PARM_DESC(irq, "irq type, 0-no, 1-falling, 2-rising, 3-both_edge, 4-high, 5-low");

int gpio_set_success[MAX_PARAM] = {0};
int gpio_irq_num[MAX_PARAM]     = {0};

irqreturn_t gpio_test_isr(int irq, void *dev_instance)
{
    CamOsTimespec_t ptRes;
    CamOsGetMonotonicTime(&ptRes);
    printk("%s  [%lld.%09lld]\n", __func__, ptRes.nSec, ptRes.nNanoSec);

    return IRQ_HANDLED;
}

static int __init GpioTestInit(void)
{
    int ret      = 0;
    int i        = 0;
    int tri_type = 0;
    for (i = 0; i < num_param; i++)
    {
        switch (irq[i])
        {
            case 0:
                tri_type = 0;
                break;
            case 1:
                tri_type = IRQF_TRIGGER_FALLING;
                break;
            case 2:
                tri_type = IRQF_TRIGGER_RISING;
                break;
            case 3:
                tri_type = IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING;
                break;
            case 4:
                tri_type = IRQF_TRIGGER_HIGH;
                break;
            case 5:
                tri_type = IRQF_TRIGGER_LOW;
                break;
            default:
                tri_type = 0;
        }

        ret = gpio_request(pin[i], "gpio_test");
        if (ret < 0 && ret != -EBUSY)
        {
            printk("request gpio[%d] failed...\n", pin[i]);
            return 0;
        }

        if (out[i] == 0 && gpio_direction_input(pin[i]) < 0)
        {
            printk("gpio_direction_input[%d] failed...\n", pin[i]);
            return 0;
        }
        else if (out[i] == 1 && gpio_direction_output(pin[i], level[i]) < 0)
        {
            printk("gpio_direction_output[%d] failed...\n", pin[i]);
            return 0;
        }

        if (tri_type != 0)
        {
            gpio_irq_num[i] = gpio_to_irq(pin[i]);
            if (request_irq(gpio_irq_num[i], gpio_test_isr, tri_type | IRQF_ONESHOT, "PAD", NULL))
            {
                printk(KERN_ERR "can't allocate irq\n");
                return 0;
            }
            gpio_set_success[i] = 1;
        }

        if (out[i] == 0)
        {
            printk("gpio %d in val:%d\n", pin[i], gpio_get_value(pin[i]));
        }
    }
    return 0;
}

static void __exit GpioTestExit(void)
{
    int i = 0;
    for (i = 0; i < num_param; i++)
    {
        if (gpio_set_success[i])
            free_irq(gpio_irq_num[i], NULL);
        gpio_free(pin[i]);
    }
}

module_init(GpioTestInit);
module_exit(GpioTestExit);

MODULE_AUTHOR("SSTAR");
MODULE_DESCRIPTION("SStar GPIO Test");
MODULE_LICENSE("GPL");
