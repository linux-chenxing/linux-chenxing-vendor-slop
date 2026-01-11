/*
 * suspend_info.h- Sigmastar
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
#ifndef ___SUSPEND_INFO_H
#define ___SUSPEND_INFO_H

#include "ms_platform.h"
#include "registers.h"

#ifdef CONFIG_SSTAR_MCU
#include <drv_mcu.h>
#endif

#define SUSPEND_WAKEUP 0
#define SUSPEND_SLEEP  1

#define SS_SUSPEND_LOWPOWER 0x5A5B5C5D

typedef struct
{
    char     magic[8];
    uint64_t resume_entry;
    uint32_t count;
    uint32_t status;
    uint32_t password;
    uint32_t dram_crc;
    uint64_t dram_crc_start;
    uint64_t dram_crc_size;
    uint32_t pm_mcu_enable;
    uint32_t lowpower;
    uint32_t miu_dram_size;
    uint32_t pmic_type;
    uint32_t pmic_info;
} suspend_keep_info;

enum pmic_type
{
    PMIC_RTCPOC  = 1,
    PMIC_ICP1301 = 2,
    PMIC_IP6103  = 3,
};

suspend_keep_info *get_suspend_info(void);
int                suspend_info_set_pmic_type(uint32_t pmic_type);
int                suspend_info_set_pmic_info(uint32_t pmic_info);

#endif // ___IOPOW_H
