/*
 * gyro_pm.c - Sigmastar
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
#include <linux/pm.h>
#include <linux/device.h>

#include "gyro_internal.h"
#include "gyro_core.h"

static int gyro_pm_resume(struct device *dev)
{
    int              ret       = GYRO_SUCCESS;
    struct gyro_dev *p_gyrodev = NULL;

    PARAM_SAFE(dev, NULL);

    p_gyrodev = dev_get_drvdata(dev);
    gyro_resume(p_gyrodev);

    return ret;
}

static int gyro_pm_suspend(struct device *dev)
{
    int              ret       = GYRO_SUCCESS;
    struct gyro_dev *p_gyrodev = NULL;

    PARAM_SAFE(dev, NULL);

    p_gyrodev = dev_get_drvdata(dev);
    gyro_suspend(p_gyrodev);

    return ret;
}

const struct dev_pm_ops gyro_pm_ops = {
    .resume  = gyro_pm_resume,
    .suspend = gyro_pm_suspend,
};

MODULE_LICENSE("GPL");