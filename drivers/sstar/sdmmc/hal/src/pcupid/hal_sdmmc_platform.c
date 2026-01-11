/*
 * hal_sdmmc_platform.c- Sigmastar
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
/***************************************************************************************************************
 *
 * FileName hal_sdmmc_platform.c
 *     @author jeremy.wang (2016/11/29)
 * Desc:
 *     The platform setting of all cards will run here.
 *     Because register setting that doesn't belong to FCIE/SDIO may have different register setting at different
 *projects. The goal is that we don't need to change "other" HAL_XX.c Level code. (Timing, FCIE/SDIO)
 *
 *     The limitations were listed as below:
 *     (1) Each Project will have XX project name for different hal_card_platform_XX.c files.
 *     (2) IP init, PAD , clock, power and miu setting belong to here.
 *     (4) Timer setting doesn't belong to here, because it will be included by other HAL level.
 *     (5) FCIE/SDIO IP Reg Setting doesn't belong to here.
 *     (6) If we could, we don't need to change any code of hal_card_platform.h
 *
 ***************************************************************************************************************/
#include "gpio.h"
#include "hal_sdmmc_base.h"
#if (D_OS == D_OS__LINUX)
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include "drv_gpio.h"
#include "drv_sdmmc_lnx.h"
#elif (D_OS == D_OS__RTK)
#include "drv_sdmmc_rtk.h"
#endif
#include "cam_os_wrapper.h"
#include "hal_sdmmc_timer.h"
#include "hal_sdmmc_regs.h"
#include "hal_sdmmc_platform.h"
#include "hal_sdmmc_platform_regs.h"
#include "hal_sdmmc_platform_pri_config.h"

//***********************************************************************************************************
#if (D_OS == D_OS__LINUX)
#define pr_sd_err(fmt, arg...) printk(fmt, ##arg)
#elif (D_OS == D_OS__RTK)
#define pr_sd_err(fmt, arg...) CamOsPrintf(KERN_EMERG fmt, ##arg)
#endif
#define EN_BYPASSMODE (FALSE) // BYPASS MODE or ADVANCE MODE(SDR/DDR)
#define UNUSED(x)     (x = x)

U8_T                     gu8_Enable_C2[SDMMC_NUM_TOTAL] = {1, 1, 1};
extern struct clk *      gp_clkSlot[SDMMC_NUM_TOTAL];
extern volatile CardType geCardType[SDMMC_NUM_TOTAL];
volatile BusTimingEmType ge_BusTiming[SDMMC_NUM_TOTAL];
#if defined(CONFIG_SUPPORT_SD30) || defined(CONFIG_SUPPORT_EMMC50)
extern struct clk_hw *CLK_IP_1x_p[SDMMC_NUM_TOTAL];
extern struct clk_hw *CLK_IP_2x_p[SDMMC_NUM_TOTAL];
#endif
extern U8_T  gu8_SlotTuningSts[SDMMC_NUM_TOTAL];
extern U32_T gu32_SdmmcClk[SDMMC_NUM_TOTAL];
CamOsMutex_t sdmmc_urgent_mutex = NULL;

extern BOOL_T gb_SynPllSSCSwitch[3];
extern U16_T  gu16_SynPllSSCStep;
extern U16_T  gu16_SynPllSSCSpan;
//
//***********************************************************************************************************
// IP Setting for Card Platform
//***********************************************************************************************************
static U32_T HAL_CARD_GET_CLK_REG(IpOrder eIP)
{
    U32_T IPClkRegArr[SDMMC_NUM_TOTAL] = {A_CLK_SOURCE_IP0_REG, A_CLK_SOURCE_IP1_REG, A_CLK_SOURCE_IP2_REG};
    return IPClkRegArr[eIP];
}

static U32_T HAL_CARD_GET_BOOT_CLK(IpOrder eIP)
{
    U32_T IPClkRegArr[SDMMC_NUM_TOTAL] = {R_CKG_SD_VALUE_IP_0, R_CKG_SD_VALUE_IP_1, R_CKG_SD_VALUE_IP_2};
    return IPClkRegArr[eIP];
}

void Hal_CARD_IPOnceSetting(MMCPadMuxInfo mmc_PMuxInfo)
{
    IpSelect eIpSel = (IpSelect)mmc_PMuxInfo.u8_ipOrder;

#if (FORCE_SWITCH_PAD)
    // reg_all_pad_in => Close
    CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_CHIPTOP_BANK, 0x50), BIT15_T);
#endif

    // Clock Source
    CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_SC_GP_CTRL_BANK, 0x25), HAL_CARD_GET_BOOT_CLK(eIpSel));

    clk_set_rate(gp_clkSlot[eIpSel], CLK_6);
    CARD_REG_CLRBIT(HAL_CARD_GET_CLK_REG(eIpSel), BIT00_T | BIT01_T);

    CARD_REG_SETBIT(HAL_CARD_GET_CLK_REG(eIpSel), BIT06_T);
    if (eIpSel == IP_SD)
        CARD_REG_SETBIT(HAL_CARD_GET_CLK_REG(eIpSel), BIT07_T);

    if (eIpSel == IP_SD)
        CARD_REG_SETBIT(A_CLK_EN_REG(eIpSel), BIT14_T); // close mcg

    CARD_REG_CLRBIT(A_SDIO_DET_ON(eIpSel), R_SDIO_DET_ON | R_SDIO_DET_ON_SEL);
}

#if (PADMUX_SET == PADMUX_SET_BY_REG)
void Hal_CARD_ConfigSdPad(MMCPadMuxInfo mmc_PMuxInfo) // Hal_CARD_SetPADToPortPath
{
    IpSelect  eIpSel  = (IpSelect)mmc_PMuxInfo.u8_ipOrder;
    PadSelect ePadSel = (PadSelect)mmc_PMuxInfo.u8_padOrder;

    if (eIpSel == IP_SD)
    {
        CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x49), BIT10_T | BIT11_T);
        if (ePadSel == PAD_SD_MD1)
        {
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x49), BIT10_T); // reg_sdio_mode1
        }
        else if (ePadSel == PAD_SD_MD2)
        {
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x49), BIT11_T); // reg_sdio_mode2
        }
    }
    else if (eIpSel == IP_FCIE)
    {
        CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x61), BIT10_T | BIT11_T | BIT12_T | BIT14_T);
        CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x49), BIT07_T | BIT15_T);
        if (ePadSel == PAD_SD_MD1)
        {
            if (mmc_PMuxInfo.u8_busWidth == 8)
            {
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x61), BIT14_T); // reg_emmc8b_boot_mode
            }
            else
            {
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x61), BIT12_T); // reg_emmc4b_boot_mode
            }
        }
        else if (ePadSel == PAD_SD_MD2)
        {
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x49), BIT15_T); // reg_sd_boot_mode
        }
        else if (ePadSel == PAD_SD_MD3)
        {
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x49), BIT07_T); // reg_fcie_sd_mode
        }
    }
}

//***********************************************************************************************************
// PAD Setting for Card Platform
//***********************************************************************************************************
void Hal_CARD_InitPADPin(MMCPadMuxInfo mmc_PMuxInfo)
{
    IpSelect  eIpSel  = (IpSelect)mmc_PMuxInfo.u8_ipOrder;
    PadSelect ePadSel = (PadSelect)mmc_PMuxInfo.u8_padOrder;

    if (eIpSel == IP_SD)
    {
        if (ePadSel == PAD_SD_MD1)
        {
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2C), BIT04_T | BIT05_T); // CDZ
            // reg_sd0_pe:D3, D2, D1, D0, CMD=> pull en
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x29), BIT04_T); // CMD
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x27), BIT04_T); // D0
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x26), BIT04_T); // D1
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2B), BIT04_T); // D2
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2A), BIT04_T); // D3

            // reg_sd0_drv: CLK, D3, D2, D1, D0, CMD => drv: 1 for vCore 0.9V->0.85V
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x28), BIT07_T); // CLK
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x29), BIT07_T); // CMD
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x27), BIT07_T); // D0
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x26), BIT07_T); // D1
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2B), BIT07_T); // D2
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2A), BIT07_T); // D3
        }
        else if (ePadSel == PAD_SD_MD2)
        {
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0F), BIT04_T | BIT05_T); // CDZ
            // reg_sd0_pe:D3, D2, D1, D0, CMD=> pull en
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0C), BIT04_T); // CMD
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0A), BIT04_T); // D0
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x09), BIT04_T); // D1
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0E), BIT04_T); // D2
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0D), BIT04_T); // D3

            // reg_sd0_drv: CLK, D3, D2, D1, D0, CMD => drv: 1 for vCore 0.9V->0.85V
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0B), BIT07_T); // CLK
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0C), BIT07_T); // CMD
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0A), BIT07_T); // D0
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x09), BIT07_T); // D1
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0E), BIT07_T); // D2
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0D), BIT07_T); // D3
        }
    }
    else if (eIpSel == IP_FCIE)
    {
        if (ePadSel == PAD_SD_MD1 || ePadSel == PAD_SD_MD3)
        {
            CARD_REG(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x38)) = 0x54; // PAD_EMMC_D0
            CARD_REG(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x3A)) = 0x54; // PAD_EMMC_D1
            CARD_REG(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x3C)) = 0x54; // PAD_EMMC_D2
            CARD_REG(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x36)) = 0x54; // PAD_EMMC_D3
            if (mmc_PMuxInfo.u8_busWidth == 8)
            {
                CARD_REG(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x37)) = 0x54; // PAD_EMMC_D4
                CARD_REG(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x39)) = 0x54; // PAD_EMMC_D5
                CARD_REG(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x3B)) = 0x54; // PAD_EMMC_D6
                CARD_REG(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x3D)) = 0x54; // PAD_EMMC_D7
            }

            CARD_REG(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x33)) = 0x74; // PAD_EMMC_CLK
            CARD_REG(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x34)) = 0x54; // PAD_EMMC_CMD
            CARD_REG(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x32)) = 0x54; // PAD_EMMC_RST
        }
        else if (ePadSel == PAD_SD_MD2)
        {
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2C), BIT04_T | BIT05_T); // CDZ
            // reg_sd0_pe:D3, D2, D1, D0, CMD=> pull en
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x29), BIT04_T); // CMD
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x27), BIT04_T); // D0
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x26), BIT04_T); // D1
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2B), BIT04_T); // D2
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2A), BIT04_T); // D3

            // reg_sd0_drv: CLK, D3, D2, D1, D0, CMD => drv: 1 for vCore 0.9V->0.85V
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x28), BIT07_T); // CLK
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x29), BIT07_T); // CMD
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x27), BIT07_T); // D0
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x26), BIT07_T); // D1
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2B), BIT07_T); // D2
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2A), BIT07_T); // D3
        }
    }

    if (geCardType[eIpSel] != CARD_TYPE_EMMC)
        Hal_CARD_PullPADPin(mmc_PMuxInfo, EV_PULLDOWN); // Pull Down
}

void Hal_CARD_PullPADPin(MMCPadMuxInfo mmc_PMuxInfo, PinPullEmType ePinPull)
{
    IpSelect  eIpSel  = (IpSelect)mmc_PMuxInfo.u8_ipOrder;
    PadSelect ePadSel = (PadSelect)mmc_PMuxInfo.u8_padOrder;

    if (geCardType[eIpSel] == CARD_TYPE_EMMC)
        return;

    // IP_SD
    if (eIpSel == IP_SD)
    {
        if (ePadSel == PAD_SD_MD1)
        {
            if (ePinPull == EV_PULLDOWN)
            {
                // reg_sd0_pe: D3, D2, D1, D0, CMD=> pull dis
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x26), BIT04_T); // D1
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x27), BIT04_T); // D0
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x29), BIT04_T); // CMD
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2A), BIT04_T); // D3
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2B), BIT04_T); // D2

                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x49), BIT10_T | BIT11_T);

                // Output Low
                // SD_ClK
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x28), BIT02_T);
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x28), BIT01_T);

                // SD_CMD
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x29), BIT02_T);
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x29), BIT01_T);

                // SD_D0
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x27), BIT02_T);
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x27), BIT01_T);

                // SD_D1
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x26), BIT02_T);
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x26), BIT01_T);

                // SD_D2
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2B), BIT02_T);
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2B), BIT01_T);

                // SD_D3
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2A), BIT02_T);
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2A), BIT01_T);
            }
            else if (ePinPull == EV_PULLUP)
            {
                // reg_sd0_pe:D3, D2, D1, D0, CMD=> pull en
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x26), BIT04_T); // D1
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x27), BIT04_T); // D0
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x29), BIT04_T); // CMD
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2A), BIT04_T); // D3
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2B), BIT04_T); // D2

                // Input
                // SD_CLK
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x28), BIT02_T);

                // SD_CMD
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x29), BIT02_T);

                // SD_D0
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x27), BIT02_T);

                // SD_D1
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x26), BIT02_T);

                // SD_D2
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2A), BIT02_T);

                // SD_D3
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2B), BIT02_T);

                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x49), BIT10_T);
            }
        }
        else if (ePadSel == PAD_SD_MD2)
        {
            if (ePinPull == EV_PULLDOWN)
            {
                // reg_sd0_pe: D3, D2, D1, D0, CMD=> pull dis
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x09), BIT04_T); // D1
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0A), BIT04_T); // D0
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0C), BIT04_T); // CMD
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0D), BIT04_T); // D3
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0E), BIT04_T); // D2

                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x49), BIT10_T | BIT11_T);
                // Output Low
                // SD_ClK
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0B), BIT02_T);
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0B), BIT01_T);

                // SD_CMD
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0C), BIT02_T);
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0C), BIT01_T);

                // SD_D0
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0A), BIT02_T);
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0A), BIT01_T);

                // SD_D1
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x09), BIT02_T);
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x09), BIT01_T);

                // SD_D2
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0E), BIT02_T);
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0E), BIT01_T);

                // SD_D3
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0D), BIT02_T);
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0D), BIT01_T);
            }
            else if (ePinPull == EV_PULLUP)
            {
                // reg_sd0_pe:D3, D2, D1, D0, CMD=> pull en
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x09), BIT04_T); // D1
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0A), BIT04_T); // D0
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0C), BIT04_T); // CMD
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0D), BIT04_T); // D3
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0E), BIT04_T); // D2

                // Input
                // SD_CLK
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0B), BIT02_T);

                // SD_CMD
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0C), BIT02_T);

                // SD_D0
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0A), BIT02_T);

                // SD_D1
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x09), BIT02_T);

                // SD_D2
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0E), BIT02_T);

                // SD_D3
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0D), BIT02_T);

                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x49), BIT11_T);
            }
        }
    }
    // IP_FCIE
    else if (eIpSel == IP_FCIE)
    {
        if (ePadSel == PAD_SD_MD2)
        {
            if (ePinPull == EV_PULLDOWN)
            {
                // reg_sd0_pe: D3, D2, D1, D0, CMD=> pull dis
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x09), BIT04_T); // D1
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0A), BIT04_T); // D0
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0C), BIT04_T); // CMD
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0D), BIT04_T); // D3
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0E), BIT04_T); // D2

                // PAD -> GPIO mode
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x49), BIT15_T);

                // Output Low
                // SD_ClK
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0B), BIT02_T);
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0B), BIT01_T);

                // SD_CMD
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0C), BIT02_T);
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0C), BIT01_T);

                // SD_D0
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0A), BIT02_T);
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0A), BIT01_T);

                // SD_D1
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x09), BIT02_T);
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x09), BIT01_T);

                // SD_D2
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0E), BIT02_T);
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0E), BIT01_T);

                // SD_D3
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0D), BIT02_T);
                CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0D), BIT01_T);
            }
            else if (ePinPull == EV_PULLUP)
            {
                // reg_sd0_pe:D3, D2, D1, D0, CMD=> pull en
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x09), BIT04_T); // D1
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0A), BIT04_T); // D0
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0C), BIT04_T); // CMD
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0D), BIT04_T); // D3
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0E), BIT04_T); // D2

                // Input
                // SD_CLK
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0B), BIT02_T);

                // SD_CMD
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0C), BIT02_T);

                // SD_D0
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0A), BIT02_T);

                // SD_D1
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x09), BIT02_T);

                // SD_D2
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0E), BIT02_T);

                // SD_D3
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0D), BIT02_T);

                // SD Mode
                CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x49), BIT15_T);
            }
        }
    }
}

//***********************************************************************************************************
// Signal line driving control Setting for Card Platform
//***********************************************************************************************************
void Hal_CARD_DrvCtrlPin(MMCPadMuxInfo mmc_PMuxInfo, MMCPinDrv mmc_PinDrv)
{
    U8_T u8_PadClk = 0, u8_ClkDrvMax = DRV_CTRL_7;
    U8_T u8_PadCmd = 0, u8_CmdDrvMax = DRV_CTRL_7;
    U8_T u8_PadData[8] = {0}, u8_DataDrvMax = DRV_CTRL_7, i;

    IpSelect  eIpSel  = (IpSelect)mmc_PMuxInfo.u8_ipOrder;
    PadSelect ePadSel = (PadSelect)mmc_PMuxInfo.u8_padOrder;

    if (eIpSel == IP_SD) // sd3.0 padpin specially set by reg.
    {
        if (ePadSel == PAD_SD_MD1)
        {
            u8_PadClk     = PAD_GPIOA_02;
            u8_PadCmd     = PAD_GPIOA_03;
            u8_PadData[0] = PAD_GPIOA_01;
            u8_PadData[1] = PAD_GPIOA_00;
            u8_PadData[2] = PAD_GPIOA_05;
            u8_PadData[3] = PAD_GPIOA_04;
            u8_ClkDrvMax  = DRV_CTRL_3;
            u8_CmdDrvMax  = DRV_CTRL_3;
            u8_DataDrvMax = DRV_CTRL_3;
        }
        else if (ePadSel == PAD_SD_MD2)
        {
            u8_PadClk     = PAD_GPIOE_02;
            u8_PadCmd     = PAD_GPIOE_03;
            u8_PadData[0] = PAD_GPIOE_01;
            u8_PadData[1] = PAD_GPIOE_00;
            u8_PadData[2] = PAD_GPIOE_05;
            u8_PadData[3] = PAD_GPIOE_04;
            u8_ClkDrvMax  = DRV_CTRL_1;
            u8_CmdDrvMax  = DRV_CTRL_1;
            u8_DataDrvMax = DRV_CTRL_1;
        }
    }
    else if (eIpSel == IP_FCIE) // gpio set by function
    {
        if (ePadSel == PAD_SD_MD1 || ePadSel == PAD_SD_MD3)
        {
            u8_PadClk     = PAD_EMMC_CLK;
            u8_PadCmd     = PAD_EMMC_CMD;
            u8_PadData[0] = PAD_EMMC_D0;
            u8_PadData[1] = PAD_EMMC_D1;
            u8_PadData[2] = PAD_EMMC_D2;
            u8_PadData[3] = PAD_EMMC_D3;
            if (mmc_PMuxInfo.u8_busWidth == 8)
            {
                u8_PadData[4] = PAD_EMMC_D4;
                u8_PadData[5] = PAD_EMMC_D5;
                u8_PadData[6] = PAD_EMMC_D6;
                u8_PadData[7] = PAD_EMMC_D7;
            }
            u8_ClkDrvMax  = DRV_CTRL_7;
            u8_CmdDrvMax  = DRV_CTRL_7;
            u8_DataDrvMax = DRV_CTRL_7;
        }
        else if (ePadSel == PAD_SD_MD2)
        {
            u8_PadClk     = PAD_GPIOE_02;
            u8_PadCmd     = PAD_GPIOE_03;
            u8_PadData[0] = PAD_GPIOE_01;
            u8_PadData[1] = PAD_GPIOE_00;
            u8_PadData[2] = PAD_GPIOE_05;
            u8_PadData[3] = PAD_GPIOE_04;
            u8_ClkDrvMax  = DRV_CTRL_1;
            u8_CmdDrvMax  = DRV_CTRL_1;
            u8_DataDrvMax = DRV_CTRL_1;
        }
    }

    // driving control switch
    if (mmc_PinDrv.eDrvClk != DRV_NOSET)
        sstar_gpio_drv_set(u8_PadClk, mmc_PinDrv.eDrvClk > u8_ClkDrvMax ? u8_ClkDrvMax : mmc_PinDrv.eDrvClk);

    if (mmc_PinDrv.eDrvCmd != DRV_NOSET)
        sstar_gpio_drv_set(u8_PadCmd, mmc_PinDrv.eDrvCmd > u8_CmdDrvMax ? u8_CmdDrvMax : mmc_PinDrv.eDrvCmd);

    if (mmc_PinDrv.eDrvData != DRV_NOSET)
    {
        for (i = 0; i < mmc_PMuxInfo.u8_busWidth; i++)
            sstar_gpio_drv_set(u8_PadData[i],
                               mmc_PinDrv.eDrvData > u8_DataDrvMax ? u8_DataDrvMax : mmc_PinDrv.eDrvData);
    }
}

//***********************************************************************************************************
// Power and Voltage Setting for Card Platform
//***********************************************************************************************************
void Hal_CARD_ConfigPowerPad(MMCPadMuxInfo mmc_PMuxInfo)
{
    IpSelect eIpSel = (IpSelect)mmc_PMuxInfo.u8_ipOrder;

    if (eIpSel >= IP_TOTAL)
    {
        pr_sd_err("sdmmc error ! [%s][%d]\n", __FUNCTION__, __LINE__);
        return;
    }

    switch (mmc_PMuxInfo.u32_PinPWR)
    {
        case PAD_GPIOE_07:
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x10), BIT03_T);
            CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x10), (BIT02_T | BIT01_T | BIT00_T));
            break;
        case PAD_GPIOA_07:
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2D), BIT03_T);
            CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2D), (BIT02_T | BIT01_T | BIT00_T));
            break;

        default:
            pr_sd_err("sdmmc error ! [%s][%d]\n", __FUNCTION__, __LINE__);
            return;
            break;
    }

    // Default power off
    Hal_CARD_PowerOff(mmc_PMuxInfo, 0);
}

void Hal_CARD_PowerOn(MMCPadMuxInfo mmc_PMuxInfo, U16_T u16DelayMs)
{
    IpSelect eIpSel = (IpSelect)mmc_PMuxInfo.u8_ipOrder;

    if (eIpSel >= IP_TOTAL)
    {
        pr_sd_err("sdmmc error ! [%s][%d]\n", __FUNCTION__, __LINE__);
        return;
    }

    if (mmc_PMuxInfo.u32_PinPWR == PAD_UNKNOWN)
    {
        // Maybe we don't use power pin.
        return;
    }

    switch (mmc_PMuxInfo.u32_PinPWR)
    {
        case PAD_GPIOE_07:
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x10), BIT03_T);
            CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x10), BIT02_T);
            CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x10), BIT01_T); // output:0
            break;
        case PAD_GPIOA_07:
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2D), BIT03_T);
            CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2D), BIT02_T);
            CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2D), BIT01_T); // output:0
            break;

        default:
            pr_sd_err("sdmmc error ! [%s][%d]\n", __FUNCTION__, __LINE__);
            break;
    }

    Hal_Timer_mSleep(u16DelayMs);
    // Hal_Timer_mDelay(u16DelayMs);
}

void Hal_CARD_PowerOff(MMCPadMuxInfo mmc_PMuxInfo, U16_T u16DelayMs)
{
    IpSelect eIpSel = (IpSelect)mmc_PMuxInfo.u8_ipOrder;
    return;
    if (eIpSel >= IP_TOTAL)
    {
        pr_sd_err("sdmmc error ! [%s][%d]\n", __FUNCTION__, __LINE__);
        return;
    }

    if (mmc_PMuxInfo.u32_PinPWR == PAD_UNKNOWN)
    {
        // Maybe we don't use power pin.
        return;
    }

    switch (mmc_PMuxInfo.u32_PinPWR)
    {
        case PAD_GPIOE_07:
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x10), BIT03_T);
            CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x10), BIT02_T);
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x10), BIT01_T); // output:1
            break;
        case PAD_GPIOA_07:
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2D), BIT03_T);
            CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2D), BIT02_T);
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2D), BIT01_T); // output:1
            break;

        default:
            pr_sd_err("sdmmc error ! [%s][%d]\n", __FUNCTION__, __LINE__);
            break;
    }

    Hal_Timer_mSleep(u16DelayMs);
    // Hal_Timer_mDelay(u16DelayMs);
}

//***********************************************************************************************************
// Card Detect and GPIO Setting for Card Platform
//***********************************************************************************************************
void Hal_CARD_ConfigCdzPad(MMCPadMuxInfo mmc_PMuxInfo) // Hal_CARD_InitGPIO
{
    IpSelect eIpSel = (IpSelect)mmc_PMuxInfo.u8_ipOrder;

    if (eIpSel >= IP_TOTAL)
    {
        pr_sd_err("sdmmc error ! [%s][%d]\n", __FUNCTION__, __LINE__);
        return;
    }

    // PADMUX
    switch (mmc_PMuxInfo.u32_PinCdzRst)
    {
        case PAD_GPIOE_06:
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x68), BIT12_T);
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0F), BIT03_T | BIT02_T);
            break;
        case PAD_GPIOA_06:
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x68), BIT11_T);
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2C), BIT03_T | BIT02_T);
            break;

        default:
            pr_sd_err("sdmmc error ! [%s][%d]\n", __FUNCTION__, __LINE__);
            return;
            break;
    }
}

BOOL_T Hal_CARD_GetCdzState(MMCPadMuxInfo mmc_PMuxInfo) // Hal_CARD_GetGPIOState
{
    IpSelect eIpSel = (IpSelect)mmc_PMuxInfo.u8_ipOrder;
    U8_T     nLv    = 0;

    if (eIpSel >= IP_TOTAL)
    {
        pr_sd_err("sdmmc error ! [%s][%d]\n", __FUNCTION__, __LINE__);
        goto fail;
    }

    if (mmc_PMuxInfo.u32_PinCdzRst == PAD_UNKNOWN)
    {
        // Maybe we don't use CDZ pin.
        goto fail;
    }

    switch (mmc_PMuxInfo.u32_PinCdzRst)
    {
        case PAD_GPIOE_06:
            nLv = CARD_REG(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x0F)) & BIT00_T;
            break;
        case PAD_GPIOA_06:
            nLv = CARD_REG(GET_CARD_REG_ADDR(A_PADGPIO_BANK, 0x2C)) & BIT00_T;
            break;

        default:
            pr_sd_err("sdmmc error ! [%s][%d]\n", __FUNCTION__, __LINE__);
            goto fail;
            break;
    }

    if (!nLv) // Low Active
    {
        return TRUE;
    }

fail:

    return FALSE;
}

U32_T Hal_CARD_CheckCdzMode(MMCPadMuxInfo mmc_PMuxInfo)
{
    return 1;
}
#endif

#if defined(CONFIG_SUPPORT_SD30)
static BOOL_T _PLTSD_PLL_Switch_AVDD(MMCPadMuxInfo mmc_PMuxInfo, PADVddEmType ePADVdd)
{
    if (mmc_PMuxInfo.u8_ipOrder == IP_ORDER_0) // SD3.0
    {
        if (ePADVdd == EV_NORVOL)
        {
            // Do nothing
        }
        else if (ePADVdd == EV_LOWVOL)
        {
            // Do nothing
        }
    }
    else if ((mmc_PMuxInfo.u8_ipOrder == IP_ORDER_1)) // SDIO3.0
    {
        // Do nothing
    }

    return 0;
}

/*----------------------------------------------------------------------------------------------------------
 *
 * Function: Hal_CARD_SetPADVdd
 *     @author jeremy.wang (2018/1/29)
 * Desc:
 *
 * @param eIP : FCIE1/FCIE2/...
 * @param ePAD : PAD
 * @param ePADVdd :
 * @param u16DelayMs : Delay ms after set PAD power
 *
 * @return BOOL_T  :
 ----------------------------------------------------------------------------------------------------------*/
BOOL_T Hal_CARD_SetPADVdd(MMCPadMuxInfo mmc_PMuxInfo, PADVddEmType ePADVdd, U16_T u16DelayMs)
{
    BOOL_T bRet = FALSE;

    bRet = _PLTSD_PLL_Switch_AVDD(mmc_PMuxInfo, ePADVdd);

    if (mmc_PMuxInfo.u8_padOrder == PAD_ORDER_0) // Pad SD0
    {
    }
    else if (mmc_PMuxInfo.u8_padOrder == PAD_ORDER_1) // PAD_SD1
    {
    }

    Hal_Timer_mSleep(u16DelayMs);

    return bRet;
}
#endif

//***********************************************************************************************************
// Clock & BusTiming Setting for Card Platform
//***********************************************************************************************************
void Hal_CARD_SetBustiming(MMCPadMuxInfo *mmc_PMuxInfo, BusTimingEmType eBusTiming)
{
    IpOrder eIP = mmc_PMuxInfo->u8_ipOrder;
    pr_err("SDMMC%d >> [Hal_CARD_SetBustiming] %s mode. <<\r\n", eIP,
           (eBusTiming == EV_BUS_LOW)        ? "LS"
           : (eBusTiming == EV_BUS_DEF)      ? "DEFS"
           : (eBusTiming == EV_BUS_HS)       ? "HS"
           : (eBusTiming == EV_BUS_HS_DDR52) ? "HS DDR52"
           : (eBusTiming == EV_BUS_SDR50)    ? "SDR50"
           : (eBusTiming == EV_BUS_SDR104)   ? "SDR104"
           : (eBusTiming == EV_BUS_DDR50)    ? "DDR50"
           : (eBusTiming == EV_BUS_HS200)    ? "HS200"
           : (eBusTiming == EV_BUS_HS400)    ? "HS400"
                                             : "Unknow");

    //    fcie
    CARD_REG_CLRBIT(A_DDR_MOD_REG(eIP), R_PAD_IN_BYPASS | R_CIFD_MODE_MASK | R_MACRO_MODE_MASK);
    gu8_SlotTuningSts[eIP] = 0;

    switch (eBusTiming)
    {
        case EV_BUS_LOW:
        case EV_BUS_DEF:
        case EV_BUS_HS:
// fcie
#if (EN_BYPASSMODE)
            CARD_REG_SETBIT(A_DDR_MOD_REG(eIP), R_PAD_IN_BYPASS);
#else
            CARD_REG_SETBIT(A_DDR_MOD_REG(eIP),
                            R_FALL_LATCH | R_PAD_IN_SEL | (gu8_Enable_C2[eIP] == 1 ? R_PAD_CLK_SEL : 0));
#endif
            Hal_CARD_PllSetting(mmc_PMuxInfo, eBusTiming);
            break;

        case EV_BUS_SDR50:
        case EV_BUS_SDR104:
            CARD_REG_W(A_DDR_MOD_REG(eIP), R_DDR_MACRO32_EN);
            CARD_REG_H8(GET_CARD_REG_ADDR(A_CLKGEN_BANK, 0x44)) = 0x14;
            Hal_CARD_PllSetting(mmc_PMuxInfo, eBusTiming);
            break;

        case EV_BUS_DDR50:
            CARD_REG_W(A_DDR_MOD_REG(eIP), R_DDR_MACRO_EN | R_DDR_EN);
            CARD_REG_H8(GET_CARD_REG_ADDR(A_CLKGEN_BANK, 0x44)) = 0x14;
            Hal_CARD_PllSetting(mmc_PMuxInfo, eBusTiming);
            break;

        case EV_BUS_HS_DDR52:
            CARD_REG_W(A_DDR_MOD_REG(eIP), R_DDR_MACRO_EN | R_DDR_EN);
            CARD_REG_L8(GET_CARD_REG_ADDR(A_CLKGEN_BANK, 0x4D)) = 0x14;
            Hal_CARD_PllSetting(mmc_PMuxInfo, eBusTiming);
            break;

        case EV_BUS_HS200:
            CARD_REG_W(A_DDR_MOD_REG(eIP), R_DDR_MACRO32_EN);
            CARD_REG_L8(GET_CARD_REG_ADDR(A_CLKGEN_BANK, 0x4D))  = 0x14;
            CARD_REG(GET_CARD_REG_ADDR(A_SD_PLL_POS(eIP), 0x04)) = 0x6;
            Hal_CARD_PllSetting(mmc_PMuxInfo, eBusTiming);
            gu8_SlotTuningSts[eIP] = 1;
            break;

        case EV_BUS_HS400:
            CARD_REG_W(A_DDR_MOD_REG(eIP), R_DDR_MACRO32_EN | R_DDR_EN);
            CARD_REG_L8(GET_CARD_REG_ADDR(A_CLKGEN_BANK, 0x4D)) = 0x14;
            Hal_CARD_PllSetting(mmc_PMuxInfo, eBusTiming);
            break;

        default:
            pr_err("SDMMC%d Err: wrong parameter for switch bus timing: %d\n", eIP, eBusTiming);
    }
    ge_BusTiming[eIP] = eBusTiming;
}

void Hal_CARD_PllSetting(MMCPadMuxInfo *mmc_PMuxInfo, BusTimingEmType eBusTiming)
{
    U32_T                  rate = 0;
    IpOrder                eIP  = mmc_PMuxInfo->u8_ipOrder;
    struct sstar_mmc_priv *priv = container_of(mmc_PMuxInfo, struct sstar_mmc_priv, mmc_PMuxInfo);

    if ((priv->u8_supportEMMC50 != 1) && (priv->u8_supportSD30 != 1))
    {
        return;
    }

    RATE_SET_BUS_WIDTH(rate, mmc_PMuxInfo->u8_busWidth);
    RATE_SET_CLK_SETTING(rate, priv->u32_maxClk / 1000 / 1000);
#if defined(CONFIG_SUPPORT_SD30) || defined(CONFIG_SUPPORT_EMMC50)
    switch (eBusTiming)
    {
        case EV_BUS_LOW:
        case EV_BUS_DEF:
        case EV_BUS_HS:
            RATE_SET_BUS_TIMING(rate, EV_BUS_HS);
            CARD_REG(GET_CARD_REG_ADDR(A_EMMCPLL_BANK, 0x68)) = 0x0000;
            clk_set_rate(CLK_IP_1x_p[eIP]->clk, rate);
            break;

        case EV_BUS_SDR50:
        case EV_BUS_SDR104:
            clk_set_parent(gp_clkSlot[eIP], CLK_IP_1x_p[eIP]->clk);
            RATE_SET_BUS_TIMING(rate, EV_BUS_SDR104);
            CARD_REG(GET_CARD_REG_ADDR(A_EMMCPLL_BANK, 0x68)) = 0x0001;
            clk_set_rate(CLK_IP_1x_p[eIP]->clk, rate);
            gu32_SdmmcClk[eIP] = clk_get_rate(CLK_IP_1x_p[eIP]->clk);
            break;

        case EV_BUS_DDR50:
            RATE_SET_BUS_TIMING(rate, EV_BUS_DDR50);
            clk_set_parent(gp_clkSlot[eIP], CLK_IP_1x_p[eIP]->clk);
            CARD_REG(GET_CARD_REG_ADDR(A_EMMCPLL_BANK, 0x68)) = 0x0001;
            clk_set_rate(CLK_IP_1x_p[eIP]->clk, rate);
            gu32_SdmmcClk[eIP] = clk_get_rate(CLK_IP_1x_p[eIP]->clk) / 4;
            break;

        case EV_BUS_HS_DDR52:
            RATE_SET_BUS_TIMING(rate, EV_BUS_HS_DDR52);
            clk_set_parent(gp_clkSlot[eIP], CLK_IP_1x_p[eIP]->clk);
            CARD_REG(GET_CARD_REG_ADDR(A_EMMCPLL_BANK, 0x68)) = 0x0001;
            clk_set_rate(CLK_IP_1x_p[eIP]->clk, rate);
            gu32_SdmmcClk[eIP] = clk_get_rate(CLK_IP_1x_p[eIP]->clk) / 4;
            break;

        case EV_BUS_HS200:
            RATE_SET_BUS_TIMING(rate, EV_BUS_HS200);
            clk_set_parent(gp_clkSlot[eIP], CLK_IP_1x_p[eIP]->clk);
            CARD_REG(GET_CARD_REG_ADDR(A_EMMCPLL_BANK, 0x68)) = 0x0001;
            clk_set_rate(CLK_IP_1x_p[eIP]->clk, rate);
            gu32_SdmmcClk[eIP] = clk_get_rate(CLK_IP_1x_p[eIP]->clk);
            break;

        case EV_BUS_HS400:
            RATE_SET_BUS_TIMING(rate, EV_BUS_HS400);
            clk_set_parent(gp_clkSlot[eIP], CLK_IP_2x_p[eIP]->clk);
            CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_EMMCPLL_BANK, 0x68), BIT00_T | BIT01_T);
            clk_set_rate(CLK_IP_2x_p[eIP]->clk, rate);
            gu32_SdmmcClk[eIP] = clk_get_rate(CLK_IP_2x_p[eIP]->clk);
            break;

        default:
            pr_err("SDMMC%d Err: wrong parameter for switch bus timing: %d\n", eIP, eBusTiming);
    }
    Hal_Timer_uDelay(100); // asked by Irwin
#else
    UNUSED(eIP);
#endif
}

//***********************************************************************************************************
// Clock Setting for Card Platform
//***********************************************************************************************************
void Hal_CARD_SetClock(MMCPadMuxInfo *mmc_PMuxInfo, U32_T u32ClkFromIPSet)
{
    IpSelect eIpSel = (IpSelect)mmc_PMuxInfo->u8_ipOrder;

#if (D_OS == D_OS__LINUX)
    struct sstar_mmc_priv *priv = container_of(mmc_PMuxInfo, struct sstar_mmc_priv, mmc_PMuxInfo);

    if (eIpSel == IP_SD || eIpSel == IP_FCIE)
    {
        CARD_REG_CLRBIT(HAL_CARD_GET_CLK_REG(eIpSel), BIT13_T | BIT08_T);
        CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_CLKGEN_BANK, 0x4e), BIT00_T | BIT08_T);

        if (priv->mmc_clkPha.u8_clkPhaEn && u32ClkFromIPSet != CLK_6)
        {
            CARD_REG_SETBIT(HAL_CARD_GET_CLK_REG(eIpSel),
                            BIT13_T | BIT08_T | priv->mmc_clkPha.eClkPha_TX << 9 | priv->mmc_clkPha.eClkPha_RX << 11);

            if (priv->mmc_clkPha.u8_eightPhaEn)
            {
                if (eIpSel == IP_FCIE)
                {
                    CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_CLKGEN_BANK, 0x4e),
                                    priv->mmc_clkPha.u8_eightPhaEn << 8); // eight phase enable

                    CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_CLKGEN_BANK, 0x4e),
                                    priv->mmc_clkPha.u8_eightPha_TX << 9 | priv->mmc_clkPha.u8_eightPha_RX << 10);
                }
                else
                {
                    CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_CLKGEN_BANK, 0x4e),
                                    priv->mmc_clkPha.u8_eightPhaEn << 0); // eight phase enable

                    CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_CLKGEN_BANK, 0x4e),
                                    priv->mmc_clkPha.u8_eightPha_TX << 1 | priv->mmc_clkPha.u8_eightPha_RX << 2);
                }
                u32ClkFromIPSet = u32ClkFromIPSet * 8;
            }
            else
            {
                u32ClkFromIPSet = u32ClkFromIPSet * 4;
            }
        }
    }

    clk_set_rate(gp_clkSlot[eIpSel], u32ClkFromIPSet);

    if (gb_SynPllSSCSwitch[eIpSel] && ((u32ClkFromIPSet == CLK_D) || (u32ClkFromIPSet == CLK_C)))
    {
        // clear
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x0))  = 0;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x1))  = 0;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x5))  = 0;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x6))  = 0;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x33)) = 0;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x34)) = 0;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x37)) = 0;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x38)) = 0;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x36)) = 0;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x46)) = 0;

        // set
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x0))  = 0;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x1))  = 0x24;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x5))  = gu16_SynPllSSCStep;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x6))  = gu16_SynPllSSCSpan;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x33)) = 0;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x34)) = 0x2;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x35)) = 0;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x37)) = 4;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x38)) = 0;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x36)) = 0;
        CARD_REG(GET_CARD_REG_ADDR(A_SPI_SYNTHPLL, 0x46)) = 0x2;

        CARD_REG_CLRBIT(HAL_CARD_GET_CLK_REG(eIpSel), BIT02_T);
        CARD_REG_SETBIT(HAL_CARD_GET_CLK_REG(eIpSel), BIT05_T);
        return;
    }
#elif (D_OS == D_OS__RTK)
    CARD_REG_CLRBIT(HAL_CARD_GET_CLK_REG(eIpSel), BIT05_T | BIT04_T | BIT03_T | BIT02_T | BIT00_T);
    switch (u32ClkFromIPSet)
    {
        case CLK_D: // 48000KHz
            break;
        case CLK_C:                                                 // 43200KHz
            CARD_REG_SETBIT(HAL_CARD_GET_CLK_REG(eIpSel), BIT02_T); // 1
            break;
        case CLK_B:                                                 // 40000KHz
            CARD_REG_SETBIT(HAL_CARD_GET_CLK_REG(eIpSel), BIT03_T); // 2
            break;
        case CLK_A:                                                           // 36000KHz
            CARD_REG_SETBIT(HAL_CARD_GET_CLK_REG(eIpSel), BIT03_T | BIT02_T); // 3
            break;
        case CLK_9:                                                 // 32000KHz
            CARD_REG_SETBIT(HAL_CARD_GET_CLK_REG(eIpSel), BIT04_T); // 4
            break;
        case CLK_8:                                                           // 20000KHz
            CARD_REG_SETBIT(HAL_CARD_GET_CLK_REG(eIpSel), BIT04_T | BIT02_T); // 5
            break;
        case CLK_7:                                                           // 12000KHz
            CARD_REG_SETBIT(HAL_CARD_GET_CLK_REG(eIpSel), BIT04_T | BIT03_T); // 6
            break;
        case CLK_6:                                                                     // 300KHz
            CARD_REG_SETBIT(HAL_CARD_GET_CLK_REG(eIpSel), BIT04_T | BIT03_T | BIT02_T); // 7
            break;
    }
#endif
}

U32_T Hal_CARD_FindClockSetting(IpOrder eIP, U32_T u32ReffClk)
{
    U8_T  u8LV          = 0;
    U32_T u32RealClk    = 0;
    U64_T u32ClkArr[16] = {CLK_F, CLK_E, CLK_D, CLK_C, CLK_B, CLK_A, CLK_9, CLK_8,
                           CLK_7, CLK_6, CLK_5, CLK_4, CLK_3, CLK_2, CLK_1, CLK_0};

    for (; u8LV < 16; u8LV++)
    {
        if ((u32ReffClk >= u32ClkArr[u8LV]) || (u8LV == 15) || (u32ClkArr[u8LV + 1] == 0))
        {
            u32RealClk = u32ClkArr[u8LV];
            break;
        }
    }

    return u32RealClk;
}

#ifdef CONFIG_PM_SLEEP
//***********************************************************************************************************
// Get pm clock from Card Platform
//***********************************************************************************************************

void Hal_CARD_devpm_GetClock(IpOrder eIP, U32_T *pu32PmIPClk, U32_T *pu32PmBlockClk)
{
    IpSelect eIpSel = (IpSelect)eIP;

    *pu32PmBlockClk = CARD_REG(GET_CARD_REG_ADDR(A_SC_GP_CTRL_BANK, 0x25));

    if (eIpSel == IP_SD)
    {
        *pu32PmIPClk = CARD_REG(GET_CARD_REG_ADDR(A_CLKGEN_BANK, REG_CLK_IP_SD));
    }
    else if (eIpSel == IP_SDIO)
    {
        *pu32PmIPClk = CARD_REG(GET_CARD_REG_ADDR(A_CLKGEN_BANK, REG_CLK_IP_SDIO));
    }
    else if (eIpSel == IP_FCIE)
    {
        *pu32PmIPClk = CARD_REG(GET_CARD_REG_ADDR(A_CLKGEN_BANK, REG_CLK_IP_FCIE));
    }
}
//***********************************************************************************************************
// Set pm clock to Card Platform
//***********************************************************************************************************

void Hal_CARD_devpm_setClock(IpOrder eIP, U32_T u32PmIPClk, U32_T u32PmBlockClk)
{
    CARD_REG(GET_CARD_REG_ADDR(A_SC_GP_CTRL_BANK, 0x25)) = u32PmBlockClk;
    if ((u32PmIPClk & 0x3C) == (0x0 << 2))
    {
        clk_set_rate(gp_clkSlot[eIP], 48000000);
    }
    else if ((u32PmIPClk & 0x3C) == (0x1 << 2))
    {
        clk_set_rate(gp_clkSlot[eIP], 43200000);
    }
    else if ((u32PmIPClk & 0x3C) == (0x2 << 2))
    {
        clk_set_rate(gp_clkSlot[eIP], 40000000);
    }
    else if ((u32PmIPClk & 0x3C) == (0x3 << 2))
    {
        clk_set_rate(gp_clkSlot[eIP], 36000000);
    }
    else if ((u32PmIPClk & 0x3C) == (0x4 << 2))
    {
        clk_set_rate(gp_clkSlot[eIP], 32000000);
    }
    else if ((u32PmIPClk & 0x3C) == (0x5 << 2))
    {
        clk_set_rate(gp_clkSlot[eIP], 20000000);
    }
    else if ((u32PmIPClk & 0x3C) == (0x6 << 2))
    {
        clk_set_rate(gp_clkSlot[eIP], 12000000);
    }
    else if ((u32PmIPClk & 0x3C) == (0x7 << 2))
    {
        clk_set_rate(gp_clkSlot[eIP], 300000);
    }
    else if ((u32PmIPClk & 0x3C) == (0x9 << 2))
    {
        clk_set_rate(gp_clkSlot[eIP], 432000000);
    }
    else if ((u32PmIPClk & 0x3C) == (0xA << 2))
    {
        clk_set_rate(gp_clkSlot[eIP], 384000000);
    }
    else if ((u32PmIPClk & 0x3C) == (0xB << 2))
    {
        clk_set_rate(gp_clkSlot[eIP], 320000000);
    }
    else if ((u32PmIPClk & 0x3C) == (0xC << 2))
    {
        clk_set_rate(gp_clkSlot[eIP], 288000000);
    }
    else if ((u32PmIPClk & 0x3C) == (0xD << 2))
    {
        clk_set_rate(gp_clkSlot[eIP], 216000000);
    }
    else if ((u32PmIPClk & 0x3C) == (0xE << 2))
    {
        clk_set_rate(gp_clkSlot[eIP], 108000000);
    }
    else if ((u32PmIPClk & 0x3C) == (0xF << 2))
    {
        clk_set_rate(gp_clkSlot[eIP], 86000000);
    }
}

#endif

//***********************************************************************************************************
// MIU Setting for Card Platform
//***********************************************************************************************************

/*----------------------------------------------------------------------------------------------------------
 *
 * Function: Hal_CARD_TransMIUAddr
 *     @author jeremy.wang (2015/7/31)
 * Desc: Transfer original address to HW special dma address (MIU0/MIU1)
 *
 * @param u32Addr : Original address
 *
 * @return U32_T  : DMA address
 ----------------------------------------------------------------------------------------------------------*/
dma_addr_t Hal_CARD_TransMIUAddr(dma_addr_t ptr_Addr, U8_T *pu8MIUSel)
{
#if defined(PHYS_TO_MIU_USE_FUNC) && PHYS_TO_MIU_USE_FUNC
    return Chip_Phys_to_MIU(ptr_Addr);
#elif (D_OS == D_OS__RTK)
    return (dma_addr_t)CamOsMemPhysToMiu(CamOsMemVirtToPhys((void *)ptr_Addr)); // Convert to physical address for DM
#else
    u64 U64MiuBase = 0x20000000;
    if (ptr_Addr >= 0X1000000000)
        U64MiuBase = 0x1000000000;
    return ptr_Addr - U64MiuBase;

#endif
}

//***********************************************************************************************************
// Hard Ware Resetting for eMMC Card
//***********************************************************************************************************
void Hal_eMMC_HardWare_Reset(MMCPadMuxInfo mmc_PMuxInfo)
{
    IpSelect eIpSel = (IpSelect)mmc_PMuxInfo.u8_ipOrder;

    // RST low & high
    CARD_REG_SETBIT(A_BOOT_MOD_REG(eIpSel), BIT01_T);
    CARD_REG_CLRBIT(A_BOOT_MOD_REG(eIpSel), BIT00_T);
    Hal_Timer_mDelay(5);
    CARD_REG_SETBIT(A_BOOT_MOD_REG(eIpSel), BIT00_T);
    CARD_REG_CLRBIT(A_BOOT_MOD_REG(eIpSel), BIT01_T);
    Hal_Timer_mDelay(5);
    return;
}

// Check clk and cmd line's driving control is setting by the same reg?
BOOL_T Hal_Check_ClkCmd_Interrelate(IpOrder eIP, PadOrder ePAD)
{
    return FALSE;
}

//***********************************************************************************************************
// Error Status Set or Clear
//***********************************************************************************************************
void SDMMC_Read_Timeout_Set(MMCPadMuxInfo mmc_PMuxInfo)
{
    IpSelect eIpSel = (IpSelect)mmc_PMuxInfo.u8_ipOrder;

    if (eIpSel == IP_SD)
    {
        CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x49), BIT10_T | BIT11_T);
    }
    else if (eIpSel == IP_FCIE)
    {
        CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x61), BIT12_T | BIT14_T);
        CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_PADTOP_BANK, 0x49), BIT07_T | BIT15_T);
    }
    CARD_REG_W(A_RD_SBIT_TIMER_REG(mmc_PMuxInfo.u8_ipOrder), 0x8001);
}

void SDMMC_Read_Timeout_Clear(MMCPadMuxInfo mmc_PMuxInfo)
{
    Hal_CARD_ConfigSdPad(mmc_PMuxInfo);
    CARD_REG_W(A_RD_SBIT_TIMER_REG(mmc_PMuxInfo.u8_ipOrder), 0x0);
}

void SDMMC_Write_Timeout_Set(IpOrder eIP)
{
    if ((IpSelect)eIP == IP_SD)
    {
        CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_MIU_BANK, 0x33), BIT12_T); // mask fcie read miu
    }
    else if ((IpSelect)eIP == IP_FCIE)
    {
        CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_MIU_BANK, 0x33), BIT11_T); // mask fcie read miu
    }
    CARD_REG(GET_CARD_REG_ADDR(A_MIU_BANK, 0x13)) = 0x0017;
    CARD_REG(GET_CARD_REG_ADDR(A_MIU_BANK, 0x43)) = 0x0017;
    Hal_Timer_mDelay(1);
    CARD_REG_W(A_WR_SBIT_TIMER_REG(eIP), 0x8001);
}

void SDMMC_Write_Timeout_Clear(IpOrder eIP)
{
    if ((IpSelect)eIP == IP_SD)
    {
        CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_MIU_BANK, 0x14), BIT12_T); // mask fcie read miu
    }
    else if ((IpSelect)eIP == IP_FCIE)
    {
        CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_MIU_BANK, 0x14), BIT11_T); // mask fcie read miu
    }
    CARD_REG(GET_CARD_REG_ADDR(A_MIU_BANK, 0x13)) = 0x0017;
    CARD_REG(GET_CARD_REG_ADDR(A_MIU_BANK, 0x43)) = 0x0017;
    CARD_REG_W(A_WR_SBIT_TIMER_REG(eIP), 0x0);
}

void SDMMC_Set_Urgent_Ip(IpOrder eIP, BOOL_T urgent)
{
    static U8_T urgent_ip_count = 0;

    CamOsMutexLock(&sdmmc_urgent_mutex);

    if (urgent)
    {
        urgent_ip_count++;
        CARD_REG_SETBIT(GET_CARD_REG_ADDR(A_DIG_GP_CTRL_BANK, 0x41), BIT03_T);
    }
    else
    {
        if (urgent_ip_count == 1)
        {
            CARD_REG_CLRBIT(GET_CARD_REG_ADDR(A_DIG_GP_CTRL_BANK, 0x41), BIT03_T);
        }
        urgent_ip_count--;
    }

    CamOsMutexUnlock(&sdmmc_urgent_mutex);
}
