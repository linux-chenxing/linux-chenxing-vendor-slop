/*
 * hal_spdif.c - Sigmastar
 *
 * Copyright (c) [2019~2022] SigmaStar Technology.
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

#include "hal_audio_common.h"
#include "hal_audio_sys.h"
#include "hal_audio_reg.h"
#include "hal_audio_types.h"
#include "hal_audio_api.h"
#include "hal_audio_os_api.h"

#include <drv_padmux.h>
#include <drv_puse.h>
#include <drv_gpio.h>

static U32 _HalAudSpdifCalculate(AudRate_e eRate)
{
    U32 rate       = 0;
    U32 nSpdifFreq = 0;
    U32 i          = 0;
    U32 div        = 0;

    struct _DIV_TABLE
    {
        U32 rate;
        U32 div;
    } div_table[] = {
        {32000, 6}, {44100, 4}, {48000, 4}, {88200, 2}, {96000, 2}, {192000, 1},
    };

    rate = HalAudApiEnumToRate(eRate);
    if (rate <= 0)
    {
        goto FAIL;
    }

    // Spdif use the special div.
    for (i = 0; i < ARRAY_SIZE(div_table); i++)
    {
        if (div_table[i].rate == rate)
        {
            div = div_table[i].div;
            break;
        }
    }

    if (div == 0)
    {
        goto FAIL;
    }

    nSpdifFreq = rate * 128 * div * 8;
    DBGMSG(AUDIO_DBG_LEVEL_I2S, "eRate[%d] nSpdifFreq[%d]", eRate, nSpdifFreq);

    return nSpdifFreq;
FAIL:
    ERRMSG("eRate[%d] nSpdifFreq[%d] Fail!", eRate, nSpdifFreq);
    return 0;
}

int HalAudSpdifEnable(CHIP_AI_SPDIF_e eSpdif, BOOL bEn)
{
    int mask =
        AUDIO_BANK5_REG_SPDIF_RX_CTRL_1_REG_RESAMPLE_EN_MASK | AUDIO_BANK5_REG_SPDIF_RX_CTRL_1_REG_CLKGEN_EN_MASK;

    // 1.Reset
    if (bEn)
    {
        HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR1_SEL_ADDR, AUDIO_BANK4_REG_SR1_SEL_REG_RESET_SPDIF_MASK,
                        AUDIO_BANK4_REG_SR1_SEL_REG_RESET_SPDIF_MASK);
        _UDelay(10);
        HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR1_SEL_ADDR, AUDIO_BANK4_REG_SR1_SEL_REG_RESET_SPDIF_MASK,
                        0);
    }

    // 2.Enable clk trigger
    HalBachWriteReg(E_BACH_REG_BANK7, AUDIO_BANK5_REG_SPDIF_RX_CTRL_1_ADDR,
                    AUDIO_BANK5_REG_SPDIF_RX_CTRL_1_REG_TRIG_FREQ_MASK,
                    bEn ? AUDIO_BANK5_REG_SPDIF_RX_CTRL_1_REG_TRIG_FREQ_MASK : 0);
    // 3.Enable clk generate & resample
    HalBachWriteReg(E_BACH_REG_BANK7, AUDIO_BANK5_REG_SPDIF_RX_CTRL_1_ADDR, mask, bEn ? mask : 0);
    DBGMSG(AUDIO_DBG_LEVEL_SPDIF, "");

    return AIO_OK;
}

int HalAudSpdifSetRate(CHIP_AI_SPDIF_e eSpdif, U32 nSampleRate)
{
    AudRate_e eRate;
    int       rateCfg = 0;
    U32       nNfValue, nNfValueLo, nNfValueHi;

    eRate = HalAudApiRateToEnum(nSampleRate);

    nNfValue = _HalAudSpdifCalculate(eRate);
    HalAudSetBachPLLandMclkFreq(E_CLK_SRC_DYN_384M, nNfValue);
    nNfValueLo = nNfValue & 0xFFFF;
    nNfValueHi = (nNfValue >> 16) & 0xFFFF;

    switch (eRate)
    {
        case E_AUD_RATE_32K:
            rateCfg = 0;
            break;
        case E_AUD_RATE_44K:
            rateCfg = 1;
            break;
        case E_AUD_RATE_48K:
            rateCfg = 2;
            break;
        case E_AUD_RATE_88K:
            rateCfg = 3;
            break;
        case E_AUD_RATE_96K:
            rateCfg = 4;
            break;
        case E_AUD_RATE_192K:
            rateCfg = 5;
            break;
        default:
            goto FAIL;
    }

    switch (eSpdif)
    {
        case E_CHIP_AI_SPDIF_A:
        case E_CHIP_AI_SPDIF_B:
            // set sample rate
            HalBachWriteReg(E_BACH_REG_BANK7, AUDIO_BANK5_REG_SPDIF_RX_CTRL_1_ADDR,
                            AUDIO_BANK5_REG_SPDIF_RX_CTRL_1_REG_SAMPLE_RATE_MASK,
                            rateCfg << AUDIO_BANK5_REG_SPDIF_RX_CTRL_1_REG_SAMPLE_RATE_SHIFT);
            // set synth_nf clk
            HalBachWriteReg(E_BACH_REG_BANK7, AUDIO_BANK5_REG_SPDIF_RX_SYNTH_NF_HIGH_ADDR,
                            AUDIO_BANK5_REG_SPDIF_RX_SYNTH_NF_HIGH_REG_SYNTH_NF_HIGH_MASK,
                            nNfValueHi << AUDIO_BANK5_REG_SPDIF_RX_SYNTH_NF_HIGH_REG_SYNTH_NF_HIGH_SHIFT);
            HalBachWriteReg(E_BACH_REG_BANK7, AUDIO_BANK5_REG_SPDIF_RX_SYNTH_NF_LOW_ADDR,
                            AUDIO_BANK5_REG_SPDIF_RX_SYNTH_NF_LOW_REG_SYNTH_NF_LOW_MASK,
                            nNfValueLo << AUDIO_BANK5_REG_SPDIF_RX_SYNTH_NF_LOW_REG_SYNTH_NF_LOW_SHIFT);
            break;
        default:
            break;
    }

    // DBGMSG(AUDIO_DBG_LEVEL_SPDIF, "nSampleRate[%d] nNfValue[%d]", nSampleRate, nNfValue);
    DBGMSG(AUDIO_DBG_LEVEL_SPDIF, "nSampleRate[%d]", nSampleRate);

    return AIO_OK;
FAIL:
    ERRMSG("nSampleRate %d don't support!", nSampleRate);
    return AIO_NG;
}

int HalAudSpdifSetPadmux(CHIP_AI_SPDIF_e eSpdif)
{
    DBGMSG(AUDIO_DBG_LEVEL_SPDIF, "");

    switch (eSpdif)
    {
        case E_CHIP_AI_SPDIF_A:
            HalBachWriteReg(E_BACH_REG_BANK7, AUDIO_BANK5_REG_SPDIF_PAD_MUX_ADDR,
                            AUDIO_BANK5_REG_SPDIF_PAD_MUX_SPDIF_PAD_MUX_MASK,
                            AUDIO_BANK5_REG_SPDIF_PAD_MUX_SPDIF_PAD_MUX_MASK);
            break;
        case E_CHIP_AI_SPDIF_B:
            HalBachWriteReg(E_BACH_REG_BANK7, AUDIO_BANK5_REG_SPDIF_PAD_MUX_ADDR,
                            AUDIO_BANK5_REG_SPDIF_PAD_MUX_SPDIF_PAD_MUX_MASK,
                            0 << AUDIO_BANK5_REG_SPDIF_PAD_MUX_SPDIF_PAD_MUX_SHIFT);
            break;
        default:
            break;
    }

    return AIO_OK;
}

void HalAudSpdifGetAudioFormat(U32 *nIslpcm, U32 *nSampleRate)
{
    int nValue     = HalBachReadReg(E_BACH_REG_BANK7, AUDIO_BANK5_REG_SPDIF_RX_CHANNEL_STATE1_ADDR) & 0x0F00;
    int checkError = HalBachReadReg(E_BACH_REG_BANK7, AUDIO_BANK5_REG_SPDIF_RX_CTRL_3_ADDR)
                     & AUDIO_BANK5_REG_SPDIF_RX_CTRL_3_REG_CHECK_ERROR_MASK;
    int decoder_state = HalBachReadReg(E_BACH_REG_BANK7, AUDIO_BANK5_REG_SPDIF_RX_CTRL_3_ADDR)
                        & AUDIO_BANK5_REG_SPDIF_RX_CTRL_3_REG_DECODER_STATE_MASK;

    *nIslpcm = HalBachReadReg(E_BACH_REG_BANK7, AUDIO_BANK5_REG_SPDIF_RX_CHANNEL_STATE0_ADDR) & (0x1 << 1);

    if (checkError == AUDIO_BANK5_REG_SPDIF_RX_CTRL_3_REG_CHECK_ERROR_MASK || decoder_state == 0)
    {
        DBGMSG(AUDIO_DBG_LEVEL_SPDIF, "check code error %d, decoder_state = %d, nValue = %d\n", checkError,
               decoder_state, nValue);
        return;
    }

    switch (nValue)
    {
        case 0x0200:
            *nSampleRate = 48000;
            break;
        case 0x0300:
            *nSampleRate = 32000;
            break;
        case 0x0000:
            *nSampleRate = 44100;
            break;
        case 0x0800:
            *nSampleRate = 88200;
            break;
        case 0x0A00:
            *nSampleRate = 96000;
            break;
        case 0x0E00:
            *nSampleRate = 192000;
            break;
        default:
            *nSampleRate = 0;
            break;
    }

    DBGMSG(AUDIO_DBG_LEVEL_SPDIF, "rate = %d, is_nlpcm = %d\n", *nSampleRate, *nIslpcm);
}
