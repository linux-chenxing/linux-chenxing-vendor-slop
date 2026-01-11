/*
 * adcmp_os.h- Sigmastar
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

#ifndef _ADCMP_OS_H_
#define _ADCMP_OS_H_

#include <ms_platform.h>
#include <linux/cache.h>
#include <linux/string.h>
#include <cam_os_wrapper.h>

#define ADCMP_DBG 0
#if ADCMP_DBG
#define adcmp_dbg(fmt, ...) CamOsPrintf("[%s]: " fmt, __func__, ##__VA_ARGS__);
#define adcmp_err(fmt, ...) CamOsPrintf("[%s]: " fmt, __func__, ##__VA_ARGS__);
#else
#define adcmp_dbg(fmt, ...)
#define adcmp_err(fmt, ...) CamOsPrintf("[%s]: " fmt, __func__, ##__VA_ARGS__);
#endif

static inline u32 hal_adcmp_cache_line_size_align(u32 length)
{
    u32 size;

    size = (length + cache_line_size() - 1) & (~(cache_line_size() - 1));

    return size;
}

static inline u8 hal_adcmp_chip_revision(void)
{
    u32 version;

    version = Chip_Get_Revision();

    if (version > 1)
        return 1;
    else
        return 0;
}

#define HAL_ADCMP_DELAY(_x)                       CamOsUsDelay(_x)
#define HAL_ADCMP_CACHE_INVALIDATE(_ptr_, _size_) CamOsMemInvalidate((void *)_ptr_, (u32)_size_)

#endif
