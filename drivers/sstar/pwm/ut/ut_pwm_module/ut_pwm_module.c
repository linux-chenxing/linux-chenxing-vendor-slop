/*
 * ut_pwm_module.c- Sigmastar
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
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/pwm.h>
#include <linux/err.h>
#include <cam_drv_pwm.h>

struct pwm_device * gpwm_dev = NULL;
static unsigned int period;
static unsigned int duty;
static unsigned int polarity;
static unsigned int enable;

module_param(period, int, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
MODULE_PARM_DESC(period, "Pwm period");
module_param(duty, int, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
MODULE_PARM_DESC(duty, "Pwm duty_cycle");
module_param(polarity, int, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
MODULE_PARM_DESC(polarity, "Pwm polarity");
module_param(enable, int, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
MODULE_PARM_DESC(enable, "Pwm enable");

// Request the pwmdev and check it's state
static int check_pwm_state(unsigned int channel, struct pwm_state pre_state)
{
    gpwm_dev = (struct pwm_device *)CamPwmRequest(channel, "pwm_ut");
    if (IS_ERR_OR_NULL(gpwm_dev))
    {
        pr_err("Failed to request pwm dev - %d\n", channel);
        return -1;
    }
    if (pre_state.period != gpwm_dev->state.period || pre_state.duty_cycle != gpwm_dev->state.duty_cycle
        || pre_state.polarity != gpwm_dev->state.polarity || pre_state.enabled != gpwm_dev->state.enabled)
    {
        pr_err("Incorrect init pwm - %d state\n", channel);
        pr_err(
            "pwm->state.period = %llu\n, pwm->state.duty_cycle = %llu\n,pwm->state.polarity = %d\n, pwm->state.enabled "
            "= %d\n",
            gpwm_dev->state.period, gpwm_dev->state.duty_cycle, gpwm_dev->state.polarity, gpwm_dev->state.enabled);
        return -1;
    }

    return 0;
}

static int __init pwm_customer_init(void)
{
    int                channel = 0;
    struct pwm_state   pre_state;
    struct CamPwmState cam_state;
    pre_state.period     = 500;
    pre_state.duty_cycle = 250;
    pre_state.polarity   = 1;
    pre_state.enabled    = 1;
    if (check_pwm_state(channel, pre_state))
        return -EINVAL;
    cam_state.period   = period;
    cam_state.duty     = duty;
    cam_state.polarity = polarity;
    cam_state.enabled  = enable;
    if (CamPwmConfig(gpwm_dev, CAM_PWM_ALL, &cam_state))
        return -EINVAL;
    pr_info("Pwm test module loaded.\n");
    return 0;
}

static void __exit pwm_customer_exit(void)
{
    if (!IS_ERR_OR_NULL(gpwm_dev))
        CamPwmFree(gpwm_dev);
    pr_err("Pwm test module unloaded.\n");
}

module_init(pwm_customer_init);
module_exit(pwm_customer_exit);

MODULE_AUTHOR("SSTAR");
MODULE_DESCRIPTION("Sigmastar PWM KENRLE SPACE UT");
MODULE_LICENSE("GPL v2");