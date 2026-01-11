/*
 * drv_capture.h- Sigmastar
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
#ifndef __DRV_CAPTURE_H__
#define __DRV_CAPTURE_H__

#include <cam_os_wrapper.h>

struct capture_config
{
    u8  channel;
    u64 timeout;
    u8  cap_edge;
    u8  pul_edge;
    u8  cap_enable;
    u8  pul_enable;
    u16 quad_pul_up;
    u16 quad_pul_dn;
};

struct capture_info
{
    u8  dir;
    u32 pulse;
    u64 period;
    u64 duty_i;
    u64 duty_d;
    u8  channel;
};

#define CAPTURE_IOC_MAXNR 4

#define IOCTL_CAPTURE_SET_CFG_NR   (0)
#define IOCTL_CAPTURE_GET_CFG_NR   (1)
#define IOCTL_CAPTURE_RD_PERIOD_NR (2)
#define IOCTL_CAPTURE_RD_PULSE_NR  (3)

#define CAPTURE_IOC_MAGIC        'c'
#define IOCTL_CAPTURE_SET_CONFIG _IOW(CAPTURE_IOC_MAGIC, IOCTL_CAPTURE_SET_CFG_NR, struct capture_config)
#define IOCTL_CAPTURE_GET_CONFIG _IOW(CAPTURE_IOC_MAGIC, IOCTL_CAPTURE_GET_CFG_NR, struct capture_config)
#define IOCTL_CAPTURE_RD_PERIOD  _IOR(CAPTURE_IOC_MAGIC, IOCTL_CAPTURE_RD_PERIOD_NR, struct capture_config)
#define IOCTL_CAPTURE_RD_PULSE   _IOR(CAPTURE_IOC_MAGIC, IOCTL_CAPTURE_RD_PULSE_NR, struct capture_config)

#endif
