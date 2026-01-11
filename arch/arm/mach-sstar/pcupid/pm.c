/*
* pm.c - Sigmastar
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

#include <linux/suspend.h>
#include <linux/io.h>
#include <linux/delay.h>
#include <asm/suspend.h>
#include <asm/fncpy.h>
#include <asm/cacheflush.h>
#include <asm/secure_cntvoff.h>

#include "ms_platform.h"
#include "registers.h"
#include "suspend_info.h"

#ifdef CONFIG_SSTAR_MCU
#include <drv_mcu.h>
#endif

#ifdef CONFIG_ARM64
extern void sstar_flush_cache_all(void);
#endif
extern int psci_system_suspend(unsigned long unused);

int suspend_status = SUSPEND_WAKEUP;
static uint64_t dram_crc_end;
static uint64_t dram_crc_start;

static void reset_ipu(void)
{
    OUTREG16(BASE_REG_CLKGEN_PA + REG_ID_50, 0x0000);
    OUTREG16(BASE_REG_CHIPTOP_PA + REG_ID_6C, 0x0001);
    while (!(INREG16(GET_REG_ADDR(BASE_REG_CHIPTOP_PA, 0x6C)) & BIT8))
        ;
    OUTREG16(BASE_REG_IPUPLL_PA + REG_ID_62, 0x0001);
    OUTREG16(BASE_REG_IPUPLL_PA + REG_ID_11, 0x0080);
    SETREG16(BASE_REG_CHIPTOP_PA + REG_ID_1F, BIT8);
    OUTREG16(BASE_REG_IPUPLL_PA + REG_ID_15, 0x0001);
    OUTREG16(BASE_REG_IPU_TOP0_PATGEN_PA + REG_ID_21, 0x0001);
    CLRREG16(BASE_REG_DIG_GP_CTRL + REG_ID_12, BIT2);
    OUTREG16(BASE_REG_IPU_TOP0_PATGEN_PA + REG_ID_21, 0x0000);
    OUTREG16(BASE_REG_IPU_DIE_PA + REG_ID_15, 0x0000);
    CLRREG16(BASE_REG_CHIPTOP_PA + REG_ID_1F, BIT8);
    OUTREG16(BASE_REG_CHIPTOP_PA + REG_ID_6C, 0x0000);
    SETREG16(BASE_REG_CHIPTOP_PA + REG_ID_1F, BIT8);
    SETREG16(BASE_REG_CHIPTOP_PA + REG_ID_03, BIT1);
    udelay(1);
}
static int __init suspend_crc_setup(char *param)
{
    if ((NULL == param) || ('\0' == *param))
    {
        return 0;
    }

    sscanf(param, "%llx,%llx", &dram_crc_start, &dram_crc_end);

    return 0;
}
early_param("suspend_crc", suspend_crc_setup);

static int sstar_suspend_ready(unsigned long ret)
{
    suspend_keep_info *suspend_info = NULL;

    suspend_info = get_suspend_info();
    suspend_status = SUSPEND_SLEEP;

    // switch clk_mcu_pm to 12m
    CLRREG16(BASE_REG_PM_SLEEP_PA + REG_ID_20, BIT7);

    //flush cache to ensure memory is updated before self-refresh
#ifdef CONFIG_ARM64
    sstar_flush_cache_all();
#else
    __cpuc_flush_kern_all();
#endif
    //flush tlb to ensure following translation is all in tlb
    local_flush_tlb_all();
    // pcpid need to config the ipu
    reset_ipu();
#ifdef CONFIG_SSTAR_LOWPWR_STR
    suspend_info->lowpower = SS_SUSPEND_LOWPOWER;
#endif

#ifdef CONFIG_SSTAR_PMIC
    if ((suspend_info->pmic_type == PMIC_RTCPOC))
    {
       printk("%s pmic type is wrong\n", __func__);
       return -1;
    }
#endif
    printk("suspend_info->pmic_info = 0x%x\n", suspend_info->pmic_info);
    psci_system_suspend(0);
    return 0;
}

static int sstar_suspend_enter(suspend_state_t state)
{
    switch (state)
    {
        case PM_SUSPEND_MEM:
            printk(KERN_INFO "%s PM_SUSPEND_MEM\n", __func__);
            cpu_suspend(0, sstar_suspend_ready);
#ifdef CONFIG_SMP
            //secure_cntvoff_init();
#endif
            break;
        default:
            return -EINVAL;
    }

    return 0;
}

static void sstar_suspend_wake(void)
{
    suspend_status = SUSPEND_WAKEUP;
}

struct platform_suspend_ops sstar_suspend_ops = {
    .enter    = sstar_suspend_enter,
    .wake     = sstar_suspend_wake,
    .valid    = suspend_valid_only_mem,
};

int __init sstar_pm_init(void)
{
    suspend_keep_info *suspend_info = NULL;

    printk(KERN_INFO "%s init ...\n", __func__);

    suspend_info = get_suspend_info();

    if ((dram_crc_start >= MIU0_BASE) && (dram_crc_end > dram_crc_start))
    {
        suspend_info->dram_crc_start = dram_crc_start - MIU0_BASE;
        suspend_info->dram_crc_size = dram_crc_end - dram_crc_start;
    }
    else
    {
        suspend_info->dram_crc_size = 0;
    }

#ifdef CONFIG_SSTAR_MCU
    suspend_info->pm_mcu_enable = 1;
#else
    suspend_info->pm_mcu_enable = 0;
#endif
    suspend_info->miu_dram_size = ((INREG16(BASE_REG_MIU_MMU + REG_ID_0D) & 0xFF) << 8) | (INREG16(BASE_REG_MIU_PA + REG_ID_3E) & 0xFF);

    suspend_set_ops(&sstar_suspend_ops);

    return 0;
}

u32 sstar_suspend_count(void)
{
    suspend_keep_info *suspend_info = NULL;

    suspend_info = get_suspend_info();
    return suspend_info->count;
}
EXPORT_SYMBOL(sstar_suspend_count);
