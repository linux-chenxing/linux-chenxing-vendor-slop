/*
 * drv_aesdma_rtk.c- Sigmastar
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

#include "cam_os_wrapper.h"
#include "initcall.h"

#include "drv_aesdma_internal.h"

extern CamOsMutex_t skcipher_hash_lock;
extern CamOsMutex_t akcipher_lock;
extern CamOsMutex_t;

//***********************************************************************************************************
// AESDMA_LOG Setting
//***********************************************************************************************************

int drv_aesdma_log_level = DRV_AESDMA_LOG_LEVEL_ERROR;

void drv_aesdma_log_debug_dump_data(void *addr, int size)
{
    unsigned char *out_buf = (unsigned char *)addr;
    int            i;
    if (DRV_AESDMA_LOG_LEVEL_DEBUG > drv_aesdma_log_level)
    {
        return;
    }
    for (i = 0; i < size; i++)
    {
        drv_aesdma_log_debug("%02x ", out_buf[i]);
        if (i % 16 == 15)
            drv_aesdma_log_debug("\r\n");
    }
}

void drv_aesdma_log_error_dump_data(void *addr, int size)
{
    unsigned char *out_buf = (unsigned char *)addr;
    int            i;
    if (DRV_AESDMA_LOG_LEVEL_ERROR > drv_aesdma_log_level)
    {
        return;
    }
    for (i = 0; i < size; i++)
    {
        drv_aesdma_log_error("%02x ", out_buf[i]);
        if (i % 16 == 15)
            drv_aesdma_log_error("\r\n");
    }
    drv_aesdma_log_error("\r\n");
}

void drv_aesdma_init(void)
{
    CamOsMutexInit(&skcipher_hash_lock);
    CamOsMutexInit(&akcipher_lock);
}

rtos_device_initcall(drv_aesdma_init);
