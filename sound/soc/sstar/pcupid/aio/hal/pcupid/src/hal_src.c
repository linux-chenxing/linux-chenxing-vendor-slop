/*
 * hal_src.c - Sigmastar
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

#include <linux/mutex.h>
#include "hal_audio_common.h"
#include "hal_audio_sys.h"
#include "hal_audio_reg.h"
#include "hal_audio_types.h"
#include "hal_audio_api.h"
#include "hal_audio_os_api.h"

static DEFINE_MUTEX(audiomutex);
static AudAoIfCfg_t g_nAudAoCfg[E_AO_DEV_TOTAL];
static AudAoSrc_e   g_SrcFrom;
extern DmaPar_t     g_AudDmaParam[E_CHIP_AIO_DMA_TOTAL];

static volatile SrcMuxTab_t g_MuxTab[AUD_AO_SRC_MAX_MUX];
static volatile SrcMixTab_t g_MixerTab[AUD_AO_SRC_MAX_MIXER];
static volatile SrcStaTab_t g_SrvStaTab[E_AUD_SRC_NUM];

// Local
static int          _HalAudGetSrcMixer(AO_CH_e eAoCh, u16 nSrcMuxIndex);
static void         _HalAudSetSrcInputRate(SrcFrom_e nSrcFro, u32 nSampleRate);
static int          _HalAudioMuxEnToId(u16 from, AudAoSrcMux_e *nMuxList, int *pnGetNum);
static int          _HalAudComputMuxList(int nMux1, int nMux2);
static int          _HalAudioSetMuxByMuxlist(AudAoSrcMix_e nMix, AudAoSrcMux_e *nMuxList, int pnGetNum);
static void         _HalAudioSetBySrcToIf(AO_CH_e to, int mixer_index);
static int          _HalAudDealMixFroByMux(volatile int *from, int nMux);
static int          _HalAudSrcMuxDestroy(int nMux, int nMix);
static int          _HalAudSrcPathDestroy(int nAoId, int isLeft);
static int          _HalAudAobSelectDpgaById(AudAoSrcMux_e eSrcMux, int *dpga);
static void         _HalAudSetSrcOutputRate(SrcTo_e nSrcTo, u32 nSampleRate);
static int          _HalSrcMuxToEn(u16 nSrcMuxIndex);
static void         _HalAudUpdateSrcStaByMuxId(CHIP_AIO_DMA_e eAioDma, int i);
static int          _HalAudGetSrcMux(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh);
static Mmc2DinSel_e _HalAiChToDinSelEn(AI_CH_e eAiCh);
static void         _HalAudMux2LeftSelSrc(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh);
static void         _HalAudMux2RightSelSrc(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh);
static void         _HalAudMux1LeftSelSrc(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh);
static void         _HalAudMux1RightSelSrc(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh);
static int          _HalActionByMuxStatus(U32 nSrcMuxIndex, CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh);
static int          _HalAudUpdateAoPathCfg(CHIP_AIO_DMA_e eAioDma, AO_CH_e eAoCh, int nSrcMuxIndex, int nSrcMixerIndex);
// static int          _HalAudDmaGetClkRef(CHIP_AIO_DMA_e eAioDma, AO_CH_e eAoCh);
static void _HalAudEnableSrcCLK(void);

static int _HalAudGetSrcMixer(AO_CH_e eAoCh, u16 nSrcMuxIndex)
{
    int startPos = 0;
    int endPos   = 0;
    int i;
    for (i = 0; i < AUD_AO_SRC_MAX_MIXER; i++)
    {
        if (g_MixerTab[i].used != TRUE)
        {
            continue;
        }

        if (g_MixerTab[i].to == eAoCh)
        {
            g_MixerTab[i].from |= _HalSrcMuxToEn(nSrcMuxIndex);
            return i;
        }
    }

    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
        case E_AO_CH_DAC_B_0:
            startPos = AUD_AO_SRC1_START_ID;
            endPos   = AUD_AO_SRC1_MIXER_1_ID_R;
            break;
        case E_AO_CH_ECHO_A_0:
        case E_AO_CH_ECHO_A_1:
            // FIXME:
            startPos = AUD_AO_SRC2_START_ID;
            endPos   = AUD_AO_SRC2_END_ID;
            // startPos = AUD_AO_SRC1_MIXER_2_ID_L;
            // endPos   = AUD_AO_SRC1_MIXER_2_ID_R;
            break;

        case E_AO_CH_I2S_TX_A_0:
        case E_AO_CH_I2S_TX_A_1:
        case E_AO_CH_I2S_TX_B_0:
        case E_AO_CH_I2S_TX_B_1:
        case E_AO_CH_I2S_TX_C_0:
        case E_AO_CH_I2S_TX_C_1:
            startPos = AUD_AO_SRC1_MIXER_2_ID_L;
            endPos   = AUD_AO_SRC2_END_ID;
            break;

        default:
            ERRMSG("don't support this DMA[%d] !");
            break;
    }
    for (i = startPos; i <= endPos; i++)
    {
        if (g_MixerTab[i].used == TRUE)
        {
            continue;
        }

        g_MixerTab[i].used = TRUE;
        g_MixerTab[i].to   = eAoCh;
        g_MixerTab[i].from |= _HalSrcMuxToEn(nSrcMuxIndex);

        return i;
    }

    ERRMSG("have no  SRC mixer tO Select[%d] !", i);
    return AIO_NG;
}

static void _HalAudSetSrcInputRate(SrcFrom_e nSrcFro, u32 nSampleRate)
{
    AudRate_e eRate;
    int       rateCfg = 0;

    eRate = HalAudApiRateToEnum(nSampleRate);

    switch (eRate)
    {
        case E_AUD_RATE_8K:
            rateCfg = 0;
            break;
        case E_AUD_RATE_11K:
            rateCfg = 1;
            break;
        case E_AUD_RATE_12K:
            rateCfg = 2;
            break;
        case E_AUD_RATE_16K:
            rateCfg = 3;
            break;
        case E_AUD_RATE_22K:
            rateCfg = 4;
            break;
        case E_AUD_RATE_24K:
            rateCfg = 5;
            break;
        case E_AUD_RATE_32K:
            rateCfg = 6;
            break;
        case E_AUD_RATE_44K:
            rateCfg = 7;
            break;
        case E_AUD_RATE_48K:
            rateCfg = 8;
            break;
        default:
            goto FAIL;
    }

    switch (nSrcFro)
    {
        case E_AUD_SRC1:
            HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR0_SEL_ADDR, AUDIO_BANK4_REG_SR0_SEL_REG_SRC1_SEL_MASK,
                            rateCfg << AUDIO_BANK4_REG_SR0_SEL_REG_SRC1_SEL_SHIFT);
            break;

        case E_AUD_SRC2:
            HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR0_SEL_ADDR, AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_MASK,
                            rateCfg << AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_SHIFT);
            break;
        default:
            goto FAIL;
            break;
    }
FAIL:
    DBGMSG(AUDIO_DBG_LEVEL_PATH, "src[%d] rate[%d] success!", nSrcFro, eRate);
}

static int _HalAudioMuxEnToId(u16 from, AudAoSrcMux_e *nMuxList, int *pnGetNum)
{
    int i = 0;

    if (from & AUD_AO_SRC1_MUX_L)
    {
        nMuxList[i] = AUD_AO_SRC1_MUX_INDEX_L;
        i++;
    }

    if (from & AUD_AO_SRC1_MUX_R)
    {
        nMuxList[i] = AUD_AO_SRC1_MUX_INDEX_R;
        i++;
    }

    if (from & AUD_AO_SRC2_MUX_L)
    {
        nMuxList[i] = AUD_AO_SRC2_MUX_INDEX_L;
        i++;
    }

    if (from & AUD_AO_SRC2_MUX_R)
    {
        nMuxList[i] = AUD_AO_SRC2_MUX_INDEX_R;
        i++;
    }

    *pnGetNum = i;

    return AIO_OK;
}

static int _HalAudComputMuxList(int nMux1, int nMux2)
{
    int nVal;
    int nTalNmu = 0;

    nTalNmu = nMux1 + nMux2;
    switch (nTalNmu)
    {
        case (AUD_AO_SRC1_MUX_INDEX_L + AUD_AO_SRC1_MUX_INDEX_R):
            nVal = MMC1_L_ADD_MMC1_R;
            break;
        case (AUD_AO_SRC2_MUX_INDEX_L + AUD_AO_SRC2_MUX_INDEX_R):
            nVal = MMC2_L_ADD_MMC2_R;
            break;
        case (AUD_AO_SRC1_MUX_INDEX_L + AUD_AO_SRC2_MUX_INDEX_L):
            nVal = MMC1_L_ADD_MMC2_L;
            break;
        case (AUD_AO_SRC1_MUX_INDEX_R + AUD_AO_SRC2_MUX_INDEX_R):
            nVal = MMC1_R_ADD_MMC2_R;
            break;
        case (AUD_AO_SRC1_MUX_INDEX_L + AUD_AO_SRC2_MUX_INDEX_R):
            if ((nMux1 == AUD_AO_SRC1_MUX_INDEX_L) || (nMux1 == AUD_AO_SRC2_MUX_INDEX_R))
            {
                nVal = MMC1_L_ADD_MMC2_R;
            }
            else
            {
                nVal = MMC1_R_ADD_MMC2_L;
            }
            break;
        default:
            nVal = 0;
            break;
    }

    return nVal;
}

static int _HalAudioSetMuxByMuxlist(AudAoSrcMix_e nMix, AudAoSrcMux_e *nMuxList, int pnGetNum)
{
    U16 nRegMsk = 0;
    U16 nPos    = 0;
    U16 nVal    = 0;
    U16 nBank   = 0;
    U8  nOffset = 0;

    switch (nMix)
    {
        case AUD_AO_SRC1_MIXER_1_ID_L:
            nBank   = E_BACH_REG_BANK4;
            nOffset = AUDIO_BANK4_REG_SRC1_MIXER0_CTL_ADDR;
            nRegMsk = AUDIO_BANK4_REG_SRC1_MIXER0_CTL_REG_MMC1_MIXER0_SEL_L_MASK;
            nPos    = AUDIO_BANK4_REG_SRC1_MIXER0_CTL_REG_MMC1_MIXER0_SEL_L_SHIFT;
            break;

        case AUD_AO_SRC1_MIXER_1_ID_R:
            nBank   = E_BACH_REG_BANK4;
            nOffset = AUDIO_BANK4_REG_SRC1_MIXER0_CTL_ADDR;
            nRegMsk = AUDIO_BANK4_REG_SRC1_MIXER0_CTL_REG_MMC1_MIXER0_SEL_R_MASK;
            nPos    = AUDIO_BANK4_REG_SRC1_MIXER0_CTL_REG_MMC1_MIXER0_SEL_R_SHIFT;
            break;

        case AUD_AO_SRC1_MIXER_2_ID_L:
            nBank   = E_BACH_REG_BANK4;
            nOffset = AUDIO_BANK4_REG_SRC_MIXER1_CTL_ADDR;
            nRegMsk = AUDIO_BANK4_REG_SRC_MIXER1_CTL_REG_SRC_MIXER1_SEL_L_MASK;
            nPos    = AUDIO_BANK4_REG_SRC_MIXER1_CTL_REG_SRC_MIXER1_SEL_L_SHIFT;
            break;

        case AUD_AO_SRC1_MIXER_2_ID_R:
            nBank   = E_BACH_REG_BANK4;
            nOffset = AUDIO_BANK4_REG_SRC_MIXER1_CTL_ADDR;
            nRegMsk = AUDIO_BANK4_REG_SRC_MIXER1_CTL_REG_SRC_MIXER1_SEL_R_MASK;
            nPos    = AUDIO_BANK4_REG_SRC_MIXER1_CTL_REG_SRC_MIXER1_SEL_R_SHIFT;
            break;

        case AUD_AO_SRC2_MIXER_1_ID_L:
            nBank   = E_BACH_REG_BANK4;
            nOffset = AUDIO_BANK4_REG_SRC_MIXER2_CTL_ADDR;
            nRegMsk = AUDIO_BANK4_REG_SRC_MIXER2_CTL_REG_SRC_MIXER2_SEL_L_MASK;
            nPos    = AUDIO_BANK4_REG_SRC_MIXER2_CTL_REG_SRC_MIXER2_SEL_L_SHIFT;
            break;

        case AUD_AO_SRC2_MIXER_1_ID_R:
            nBank   = E_BACH_REG_BANK4;
            nOffset = AUDIO_BANK4_REG_SRC_MIXER2_CTL_ADDR;
            nRegMsk = AUDIO_BANK4_REG_SRC_MIXER2_CTL_REG_SRC_MIXER2_SEL_R_MASK;
            nPos    = AUDIO_BANK4_REG_SRC_MIXER2_CTL_REG_SRC_MIXER2_SEL_R_SHIFT;
            break;

        default:
            goto FAIL;
            break;
    }

    switch (pnGetNum)
    {
        case 1:
            switch (nMuxList[0])
            {
                case AUD_AO_SRC1_MUX_INDEX_L:
                    nVal = MMC1_L;
                    break;
                case AUD_AO_SRC1_MUX_INDEX_R:
                    nVal = MMC1_R;
                    break;
                case AUD_AO_SRC2_MUX_INDEX_L:
                    nVal = MMC2_L;
                    break;
                case AUD_AO_SRC2_MUX_INDEX_R:
                    nVal = MMC2_R;
                    break;
                default:
                    break;
            }
            break;
        case 2:
            nVal = _HalAudComputMuxList(nMuxList[0], nMuxList[1]);
            break;
        case 0:
            nVal = MMC_MIXER_MUTE;
            break;
        default:
            goto FAIL;
            break;
    }
    DBGMSG(AUDIO_DBG_LEVEL_PATH, "nMix[%d] pnGetNum[%d] nMuxList[0] = %d", nMix, pnGetNum, nMuxList[0]);
    HalBachWriteReg(nBank, nOffset, nRegMsk, nVal << nPos);

    return AIO_OK;
FAIL:
    ERRMSG("nMix[%d] pnGetNum[%d] error !", nMix, pnGetNum);
    return AIO_NG;
}

static void _HalAudioSetBySrcToIf(AO_CH_e to, int mixer_index)
{
    AudAoSrc_e nSrc = AUD_AO_SRC_NULL;

    if (mixer_index >= AUD_AO_SRC2_START_ID)
    {
        nSrc = AUD_AO_SRC2_MIXER;
    }
    else
    {
        nSrc = AUD_AO_SRC1_MIXER;
    }

    switch (to)
    {
        case E_AO_CH_DAC_A_0:
        case E_AO_CH_DAC_B_0:
        case E_AO_CH_ECHO_A_0:
        case E_AO_CH_ECHO_A_1:
            break;

        case E_AO_CH_I2S_TX_A_0:
        case E_AO_CH_I2S_TX_A_1:

            if (nSrc == AUD_AO_SRC1_MIXER)
            {
                HalAudSetMux(E_AUD_MUX_I2S_TDM_TX0_DATA_SEL, 3);
            }

            if (nSrc == AUD_AO_SRC2_MIXER)
            {
                HalAudSetMux(E_AUD_MUX_I2S_TDM_TX0_DATA_SEL, 4);
            }
            break;

        case E_AO_CH_I2S_TX_B_0:
        case E_AO_CH_I2S_TX_B_1:

            if (nSrc == AUD_AO_SRC1_MIXER)
            {
                HalAudSetMux(E_AUD_MUX_I2S_TDM_TX1_DATA_SEL, 3);
            }

            if (nSrc == AUD_AO_SRC2_MIXER)
            {
                HalAudSetMux(E_AUD_MUX_I2S_TDM_TX1_DATA_SEL, 4);
            }
            break;

        case E_AO_CH_I2S_TX_C_0:
        case E_AO_CH_I2S_TX_C_1:

            if (nSrc == AUD_AO_SRC1_MIXER)
            {
                HalAudSetMux(E_AUD_MUX_I2S_TDM_TX2_DATA_SEL, 3);
            }

            if (nSrc == AUD_AO_SRC2_MIXER)
            {
                HalAudSetMux(E_AUD_MUX_I2S_TDM_TX2_DATA_SEL, 4);
            }
            break;

        default:
            break;
    }
}

static int _HalAudDealMixFroByMux(volatile int *from, int nMux)
{
    AoSrcMux_e deleteMux;

    switch (nMux)
    {
        case AUD_AO_SRC1_MUX_INDEX_L:
            deleteMux = AUD_AO_SRC1_MUX_L;
            break;

        case AUD_AO_SRC1_MUX_INDEX_R:
            deleteMux = AUD_AO_SRC1_MUX_R;
            break;

        case AUD_AO_SRC2_MUX_INDEX_L:
            deleteMux = AUD_AO_SRC2_MUX_L;
            break;

        case AUD_AO_SRC2_MUX_INDEX_R:
            deleteMux = AUD_AO_SRC2_MUX_R;
            break;

        default:
            ERRMSG("find mux[%d] errir !", nMux);
            goto FAIL;
            break;
    }

    *from &= ~deleteMux;

    return AIO_OK;
FAIL:
    return AIO_NG;
}

static int _HalAudSrcMuxDestroy(int nMux, int nMix)
{
    int ret;

    if (nMux == 0 || nMix == 0)
    {
        return AIO_OK;
    }

    ret = _HalAudDealMixFroByMux(&g_MixerTab[nMix].from, nMux);
    if (ret != AIO_OK)
    {
        goto FAIL;
    }

    if (g_MixerTab[nMix].from == 0)
    {
        memset((void *)&g_MixerTab[nMix], 0, sizeof(volatile SrcMixTab_t));
    }

    memset((void *)&g_MuxTab[nMux], 0, sizeof(volatile SrcMuxTab_t));

    return AIO_OK;
FAIL:
    return AIO_NG;
}

static int _HalAudSrcPathDestroy(int nAoId, int isLeft)
{
    int nMux, nMix;

    if (isLeft)
    {
        nMux = g_AudDmaParam[nAoId].nLeftPath.nSrcMuxIndex;
        nMix = g_AudDmaParam[nAoId].nLeftPath.nSrcMixerIndex;
    }
    else
    {
        nMux = g_AudDmaParam[nAoId].nRightPath.nSrcMuxIndex;
        nMix = g_AudDmaParam[nAoId].nRightPath.nSrcMixerIndex;
    }

    _HalAudSrcMuxDestroy(nMux, nMix);

    if (isLeft)
    {
        memset(&g_AudDmaParam[nAoId].nLeftPath, 0, sizeof(SrcPathAttr_t));
    }
    else
    {
        memset(&g_AudDmaParam[nAoId].nRightPath, 0, sizeof(SrcPathAttr_t));
    }

    return AIO_OK;
}

static int _HalAudAobSelectDpgaById(AudAoSrcMux_e eSrcMux, int *dpga)
{
    switch (eSrcMux)
    {
        case AUD_AO_SRC1_MUX_INDEX_L:
        case AUD_AO_SRC1_MUX_INDEX_R:
            *dpga = E_CHIP_DPGA_A;
            break;
        case AUD_AO_SRC2_MUX_INDEX_L:
        case AUD_AO_SRC2_MUX_INDEX_R:
            *dpga = E_CHIP_DPGA_B;
            break;
        default:
            ERRMSG("DpgaGain can't support the set !");
            return AIO_NG;
            break;
    }

    return AIO_OK;
}

static void _HalAudSetSrcOutputRate(SrcTo_e nSrcTo, u32 nSampleRate)
{
    AudRate_e eRate;
    int       rateCfg = 0;
    int       line    = 0;

    eRate = HalAudApiRateToEnum(nSampleRate);

    switch (eRate)
    {
        case E_AUD_RATE_8K:
            rateCfg = 0;
            break;
        case E_AUD_RATE_16K:
            rateCfg = 1;
            break;
        case E_AUD_RATE_32K:
            rateCfg = 2;
            break;
        case E_AUD_RATE_48K:
            rateCfg = 3;
            break;
        default:
            line = __LINE__;
            goto FAIL;
    }

    switch (nSrcTo)
    {
        case E_AUD_MIXER_1:
            HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR0_SEL_ADDR, AUDIO_BANK4_REG_SR0_SEL_REG_CIC_1_SEL_MASK,
                            rateCfg << AUDIO_BANK4_REG_SR0_SEL_REG_CIC_1_SEL_SHIFT);
            break;

        case E_AUD_MIXER_2:
            HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR0_SEL_ADDR, AUDIO_BANK4_REG_SR0_SEL_REG_CIC_2_SEL_MASK,
                            rateCfg << AUDIO_BANK4_REG_SR0_SEL_REG_CIC_2_SEL_SHIFT);
            break;

        default:
            line = __LINE__;
            goto FAIL;
            break;
    }
FAIL:
    DBGMSG(AUDIO_DBG_LEVEL_PATH, "Line:%d src[%d] rate[%d]", line, nSrcTo, eRate);
}

static int _HalSrcMuxToEn(u16 nSrcMuxIndex)
{
    int line      = 0;
    int nSrcMuxEn = 0;

    switch (nSrcMuxIndex)
    {
        case AUD_AO_SRC1_MUX_INDEX_L:
            nSrcMuxEn = AUD_AO_SRC1_MUX_L;
            break;
        case AUD_AO_SRC1_MUX_INDEX_R:
            nSrcMuxEn = AUD_AO_SRC1_MUX_R;
            break;
        case AUD_AO_SRC2_MUX_INDEX_L:
            nSrcMuxEn = AUD_AO_SRC2_MUX_L;
            break;
        case AUD_AO_SRC2_MUX_INDEX_R:
            nSrcMuxEn = AUD_AO_SRC2_MUX_R;
            break;
        default:
            line = __LINE__;
            ERRMSG("Line:%d Src mux no support !", line);
            break;
    }
    return nSrcMuxEn;
}

static void _HalAudUpdateSrcStaByMuxId(CHIP_AIO_DMA_e eAioDma, int i)
{
    if (i <= AUD_AO_SRC1_END_INDEX)
    {
        g_SrvStaTab[E_AUD_SRC1].used     = TRUE;
        g_AudDmaParam[eAioDma].nClockRef = E_AUD_SRC1;
    }
    else
    {
        g_SrvStaTab[E_AUD_SRC2].used     = TRUE;
        g_AudDmaParam[eAioDma].nClockRef = E_AUD_SRC2;
    }
    DBGMSG(AUDIO_DBG_LEVEL_PATH, "eAioDma[%d] i[%d] nClockRef[%d]", eAioDma, i, g_AudDmaParam[eAioDma].nClockRef);
}

static int _HalAudGetSrcMux(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh)
{
    int           startPos, endPos, i;
    CHIP_AO_DMA_e eAoDma = HalAudDmaGetAoEnum(eAioDma, nDmaCh);

    for (i = 0; i < AUD_AO_SRC_MAX_MUX; i++)
    {
        if (g_MuxTab[i].from == eAoDma)
        {
            return i;
        }
    }
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            startPos = AUD_AO_SRC1_START_INDEX;
            endPos   = AUD_AO_SRC1_END_INDEX;
            break;
        case E_CHIP_AIO_DMA_AO_B:
            startPos = AUD_AO_SRC2_START_INDEX;
            endPos   = AUD_AO_SRC2_END_INDEX;
            break;
        case E_CHIP_AIO_DMA_AO_C:
            startPos = AUD_AO_SRC1_START_INDEX;
            endPos   = AUD_AO_SRC2_END_INDEX;
            break;
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
        case E_CHIP_AIO_DMA_AO_DIRECT_B:
            startPos = AUD_AO_SRC1_START_INDEX;
            endPos   = AUD_AO_SRC2_END_INDEX;
            break;
        default:
            ERRMSG("don't support this DMA[%d] !", eAioDma);
            goto FAIL;
            break;
    }
    // Find the best choice
    for (i = startPos; i <= endPos; i++)
    {
        if (g_MuxTab[i].used == true
            && g_SrvStaTab[((i > AUD_AO_SRC1_END_INDEX) ? E_AUD_SRC2 : E_AUD_SRC1)].used == TRUE)
        {
            continue;
        }
        g_MuxTab[i].used = true;
        g_MuxTab[i].from = eAoDma;
        _HalAudUpdateSrcStaByMuxId(eAioDma, i);

        return i;
    }

FAIL:
    ERRMSG("have no  SRC mux tO Select[%d] !", i);
    return AIO_NG;
}

static Mmc2DinSel_e _HalAiChToDinSelEn(AI_CH_e eAiCh)
{
    Mmc2DinSel_e DinSel = MUX_SEL_ZERO;

    switch (eAiCh)
    {
        case E_AI_CH_ADC_A_0:
            DinSel = MUX_SEL_ADC_0;
            break;
        case E_AI_CH_ADC_B_0:
            DinSel = MUX_SEL_ADC_1;
            break;
        case E_AI_CH_ADC_C_0:
            DinSel = MUX_SEL_ADC_2;
            break;
        case E_AI_CH_ADC_D_0:
            DinSel = MUX_SEL_ADC_3;
            break;
        case E_AI_CH_DMIC_A_0:
            DinSel = MUX_SEL_DMIC_0;
            break;
        case E_AI_CH_DMIC_A_1:
            DinSel = MUX_SEL_DMIC_1;
            break;
        case E_AI_CH_DMIC_A_2:
            DinSel = MUX_SEL_DMIC_2;
            break;
        case E_AI_CH_DMIC_A_3:
            DinSel = MUX_SEL_DMIC_3;
            break;
        case E_AI_CH_DMIC_A_4:
            DinSel = MUX_SEL_DMIC_4;
            break;
        case E_AI_CH_DMIC_A_5:
            DinSel = MUX_SEL_DMIC_5;
            break;
        case E_AI_CH_DMIC_A_6:
            DinSel = MUX_SEL_DMIC_6;
            break;
        case E_AI_CH_DMIC_A_7:
            DinSel = MUX_SEL_DMIC_7;
            break;
        case E_AI_CH_I2S_RX_A_0:
            DinSel = MUX_SEL_I2S0_RX0;
            break;
        case E_AI_CH_I2S_RX_A_1:
            DinSel = MUX_SEL_I2S0_RX1;
            break;
        case E_AI_CH_I2S_RX_A_2:
            DinSel = MUX_SEL_I2S0_RX2;
            break;
        case E_AI_CH_I2S_RX_A_3:
            DinSel = MUX_SEL_I2S0_RX3;
            break;
        case E_AI_CH_I2S_RX_A_4:
            DinSel = MUX_SEL_I2S0_RX4;
            break;
        case E_AI_CH_I2S_RX_A_5:
            DinSel = MUX_SEL_I2S0_RX5;
            break;
        case E_AI_CH_I2S_RX_A_6:
            DinSel = MUX_SEL_I2S0_RX6;
            break;
        case E_AI_CH_I2S_RX_A_7:
            DinSel = MUX_SEL_I2S0_RX7;
            break;
        case E_AI_CH_I2S_RX_B_0:
            DinSel = MUX_SEL_I2S1_RX0;
            break;
        case E_AI_CH_I2S_RX_B_1:
            DinSel = MUX_SEL_I2S1_RX1;
            break;
        case E_AI_CH_I2S_RX_C_0:
            DinSel = MUX_SEL_I2S2_RX0;
            break;
        case E_AI_CH_I2S_RX_C_1:
            DinSel = MUX_SEL_I2S2_RX1;
            break;
        default:
            ERRMSG("Src no support this AI IF !");
            break;
    }

    DBGMSG(AUDIO_DBG_LEVEL_PATH, "DinSel [%d]", DinSel);

    return DinSel;
}

static void _HalAudMux2LeftSelSrc(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh)
{
    Mmc2DinSel_e DinSel;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            if (nDmaCh)
            {
                HalAudSetMux(E_AUD_MUX_MMC2_DIN_L_SEL, MUX_SEL_DMA1_R);
            }
            else
            {
                HalAudSetMux(E_AUD_MUX_MMC2_DIN_L_SEL, MUX_SEL_DMA1_L);
            }
            break;
        case E_CHIP_AIO_DMA_AO_B:
            if (nDmaCh)
            {
                HalAudSetMux(E_AUD_MUX_MMC2_DIN_L_SEL, MUX_SEL_DMA2_R);
            }
            else
            {
                HalAudSetMux(E_AUD_MUX_MMC2_DIN_L_SEL, MUX_SEL_DMA2_L);
            }
            break;

        case E_CHIP_AIO_DMA_AO_C:
            if (nDmaCh)
            {
                HalAudSetMux(E_AUD_MUX_MMC2_DIN_L_SEL, MUX_SEL_DMA3_R);
            }
            else
            {
                HalAudSetMux(E_AUD_MUX_MMC2_DIN_L_SEL, MUX_SEL_DMA3_L);
            }
            break;
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
        case E_CHIP_AIO_DMA_AO_DIRECT_B:
            DinSel = _HalAiChToDinSelEn(eAiCh);
            HalAudSetMux(E_AUD_MUX_MMC2_DIN_L_SEL, DinSel);
            break;
        default:
            break;
    }
}

static void _HalAudMux2RightSelSrc(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh)
{
    Mmc2DinSel_e DinSel;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            if (nDmaCh)
            {
                HalAudSetMux(E_AUD_MUX_MMC2_DIN_R_SEL, MUX_SEL_DMA1_R);
            }
            else
            {
                HalAudSetMux(E_AUD_MUX_MMC2_DIN_R_SEL, MUX_SEL_DMA1_L);
            }
            break;
        case E_CHIP_AIO_DMA_AO_B:
            if (nDmaCh)
            {
                HalAudSetMux(E_AUD_MUX_MMC2_DIN_R_SEL, MUX_SEL_DMA2_R);
            }
            else
            {
                HalAudSetMux(E_AUD_MUX_MMC2_DIN_R_SEL, MUX_SEL_DMA2_L);
            }
            break;
        case E_CHIP_AIO_DMA_AO_C:
            if (nDmaCh)
            {
                HalAudSetMux(E_AUD_MUX_MMC2_DIN_R_SEL, MUX_SEL_DMA3_R);
            }
            else
            {
                HalAudSetMux(E_AUD_MUX_MMC2_DIN_R_SEL, MUX_SEL_DMA3_L);
            }
            break;
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
        case E_CHIP_AIO_DMA_AO_DIRECT_B:
            DinSel = _HalAiChToDinSelEn(eAiCh);
            HalAudSetMux(E_AUD_MUX_MMC2_DIN_R_SEL, DinSel);
            break;
        default:
            break;
    }
}

static void _HalAudMux1LeftSelSrc(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh)
{
    Mmc2DinSel_e DinSel;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            if (nDmaCh)
            {
                HalAudSetMux(E_AUD_MUX_MMC1_DIN_L_SEL, MUX_SEL_DMA1_R);
            }
            else
            {
                HalAudSetMux(E_AUD_MUX_MMC1_DIN_L_SEL, MUX_SEL_DMA1_L);
            }
            break;
        case E_CHIP_AIO_DMA_AO_B:
            if (nDmaCh)
            {
                HalAudSetMux(E_AUD_MUX_MMC1_DIN_L_SEL, MUX_SEL_DMA2_R);
            }
            else
            {
                HalAudSetMux(E_AUD_MUX_MMC1_DIN_L_SEL, MUX_SEL_DMA2_L);
            }
            break;

        case E_CHIP_AIO_DMA_AO_C:
            if (nDmaCh)
            {
                HalAudSetMux(E_AUD_MUX_MMC1_DIN_L_SEL, MUX_SEL_DMA3_R);
            }
            else
            {
                HalAudSetMux(E_AUD_MUX_MMC1_DIN_L_SEL, MUX_SEL_DMA3_L);
            }
            break;

        case E_CHIP_AIO_DMA_AO_DIRECT_A:
        case E_CHIP_AIO_DMA_AO_DIRECT_B:
            DinSel = _HalAiChToDinSelEn(eAiCh);
            HalAudSetMux(E_AUD_MUX_MMC1_DIN_L_SEL, DinSel);
            break;
        default:
            break;
    }
}

static void _HalAudMux1RightSelSrc(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh)
{
    Mmc2DinSel_e DinSel;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            if (nDmaCh)
            {
                HalAudSetMux(E_AUD_MUX_MMC1_DIN_R_SEL, MUX_SEL_DMA1_R);
            }
            else
            {
                HalAudSetMux(E_AUD_MUX_MMC1_DIN_R_SEL, MUX_SEL_DMA1_L);
            }
            break;
        case E_CHIP_AIO_DMA_AO_B:
            if (nDmaCh)
            {
                HalAudSetMux(E_AUD_MUX_MMC1_DIN_R_SEL, MUX_SEL_DMA2_R);
            }
            else
            {
                HalAudSetMux(E_AUD_MUX_MMC1_DIN_R_SEL, MUX_SEL_DMA2_L);
            }
            break;
        case E_CHIP_AIO_DMA_AO_C:
            if (nDmaCh)
            {
                HalAudSetMux(E_AUD_MUX_MMC1_DIN_R_SEL, MUX_SEL_DMA3_R);
            }
            else
            {
                HalAudSetMux(E_AUD_MUX_MMC1_DIN_R_SEL, MUX_SEL_DMA3_L);
            }
            break;
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
        case E_CHIP_AIO_DMA_AO_DIRECT_B:
            DinSel = _HalAiChToDinSelEn(eAiCh);
            HalAudSetMux(E_AUD_MUX_MMC1_DIN_R_SEL, DinSel);
            break;
        default:
            break;
    }
}

static int _HalActionByMuxStatus(U32 nSrcMuxIndex, CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh)
{
    int ret = AIO_OK;

    switch (nSrcMuxIndex)
    {
        case AUD_AO_SRC1_MUX_INDEX_L:
            ret = HalAudSetMux(E_AUD_MUX_MMC1, 1);
            if (ret != AIO_OK)
            {
                goto FAIL;
            }
            _HalAudMux1LeftSelSrc(eAioDma, nDmaCh, eAiCh);
            break;

        case AUD_AO_SRC1_MUX_INDEX_R:
            ret = HalAudSetMux(E_AUD_MUX_MMC1, 1);
            if (ret != AIO_OK)
            {
                goto FAIL;
            }
            _HalAudMux1RightSelSrc(eAioDma, nDmaCh, eAiCh);
            break;

        case AUD_AO_SRC2_MUX_INDEX_L:
            _HalAudMux2LeftSelSrc(eAioDma, nDmaCh, eAiCh);
            break;

        case AUD_AO_SRC2_MUX_INDEX_R:
            _HalAudMux2RightSelSrc(eAioDma, nDmaCh, eAiCh);
            break;

        default:
            break;
    }

    return AIO_OK;
FAIL:
    return AIO_NG;
}

static PathCfg_t *_HalAudSrcGetTmpPathCfg(CHIP_AIO_DMA_e eAioDma, AO_CH_e eAoCh)
{
    AO_DEV_e eDev = E_AO_DEV_DAC_START;

    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
        case E_AO_CH_DAC_B_0:
            break;
        case E_AO_CH_HDMI_A_0:
        case E_AO_CH_HDMI_A_1:
            eDev = E_AO_DEV_HDMI_A;
            break;
        case E_AO_CH_ECHO_A_0:
        case E_AO_CH_ECHO_A_1:
            eDev = E_AO_DEV_ECHO_A;
            break;
        case E_AO_CH_I2S_TX_A_0:
        case E_AO_CH_I2S_TX_A_1:
            eDev = E_AO_DEV_I2S_TX_A;
            break;
        case E_AO_CH_I2S_TX_B_0:
        case E_AO_CH_I2S_TX_B_1:
            eDev = E_AO_DEV_I2S_TX_B;
            break;
        case E_AO_CH_I2S_TX_C_0:
        case E_AO_CH_I2S_TX_C_1:
            eDev = E_AO_DEV_I2S_TX_C;
            break;
        default:
            ERRMSG("eAoCh %d  Update Cfg Fail !", eAoCh);
            goto FAIL;
            break;
    }

    if (eAioDma == E_CHIP_AIO_DMA_AO_A)
    {
        return &g_nAudAoCfg[eDev].nConnnectDmaA;
    }
    else if (eAioDma == E_CHIP_AIO_DMA_AO_B)
    {
        return &g_nAudAoCfg[eDev].nConnnectDmaB;
    }
    else if (eAioDma == E_CHIP_AIO_DMA_AO_C)
    {
        return &g_nAudAoCfg[eDev].nConnnectDmaC;
    }
    else if (eAioDma == E_CHIP_AIO_DMA_AO_DIRECT_A || eAioDma == E_CHIP_AIO_DMA_AO_DIRECT_B)
    {
        return &g_nAudAoCfg[eDev].nConnnectVirDma;
    }
FAIL:
    return NULL;
}

static int _HalAudUpdateAoPathCfg(CHIP_AIO_DMA_e eAioDma, AO_CH_e eAoCh, int nSrcMuxIndex, int nSrcMixerIndex)
{
    PathCfg_t *nTmpPathCfg = NULL;

    nTmpPathCfg = _HalAudSrcGetTmpPathCfg(eAioDma, eAoCh);
    if (nTmpPathCfg == NULL)
    {
        ERRMSG("get Cfg Fail !");
        goto FAIL;
    }

    if (nSrcMuxIndex >= AUD_AO_SRC1_START_INDEX && nSrcMuxIndex <= AUD_AO_SRC1_END_INDEX)
    {
        nTmpPathCfg->nSrcFro = E_AUD_SRC1;
    }

    if (nSrcMuxIndex >= AUD_AO_SRC2_START_INDEX && nSrcMuxIndex <= AUD_AO_SRC2_END_INDEX)
    {
        nTmpPathCfg->nSrcFro = E_AUD_SRC2;
    }

    if (nSrcMixerIndex >= AUD_AO_SRC1_MIXER_2_ID_L && nSrcMixerIndex <= AUD_AO_SRC1_END_ID)
    {
        nTmpPathCfg->nSrcTo = E_AUD_MIXER_1;
    }

    if (nSrcMixerIndex >= AUD_AO_SRC2_START_ID && nSrcMixerIndex <= AUD_AO_SRC2_END_ID)
    {
        nTmpPathCfg->nSrcTo = E_AUD_MIXER_2;
    }

    nTmpPathCfg->nUseSrc    = TRUE;
    nTmpPathCfg->nConnected = TRUE;

    return AIO_OK;
FAIL:
    return AIO_NG;
}

#if 0
static int _HalAudDmaGetClkRef(CHIP_AIO_DMA_e eAioDma, AO_CH_e eAoCh)
{
    int        i           = 0;
    PathCfg_t *nTmpPathCfg = NULL;

    nTmpPathCfg = _HalAudSrcGetTmpPathCfg(eAioDma, eAoCh);
    if (nTmpPathCfg == NULL)
    {
        ERRMSG("eAoCh get Cfg Fail !");
        goto FAIL;
    }

    for (i = E_AUD_SRC1; i <= E_AUD_SRC2; i++)
    {
        if (g_SrvStaTab[i].used == TRUE)
        {
            continue;
        }

        g_AudDmaParam[eAioDma].nClockRef = i;
        nTmpPathCfg->nConnected          = TRUE;
        nTmpPathCfg->nUseSrc             = FALSE;
        nTmpPathCfg->nSrcFro             = i;
        // g_SrvStaTab[i].nSrcInputSampleRate = g_AudDmaParam[eAioDma].nSampleRate;
        g_SrvStaTab[i].used = TRUE;

        return AIO_OK;
    }

FAIL:

    return AIO_NG;
}
#endif

static void _HalAudEnableSrcCLK(void)
{
    int i;

    for (i = E_AO_DEV_DAC_START; i < E_AO_DEV_TOTAL; i++)
    {
        if (g_nAudAoCfg[i].nConnnectDmaA.nConnected && g_nAudAoCfg[i].nIfSampleRate)
        {
            _HalAudSetSrcOutputRate(g_nAudAoCfg[i].nConnnectDmaA.nSrcTo, g_nAudAoCfg[i].nIfSampleRate);
            _HalAudSetSrcInputRate(g_nAudAoCfg[i].nConnnectDmaA.nSrcFro, g_nAudAoCfg[i].nConnnectDmaA.nDmaSampleRate);
        }
        if (g_nAudAoCfg[i].nConnnectDmaB.nConnected && g_nAudAoCfg[i].nIfSampleRate)
        {
            _HalAudSetSrcOutputRate(g_nAudAoCfg[i].nConnnectDmaB.nSrcTo, g_nAudAoCfg[i].nIfSampleRate);
            _HalAudSetSrcInputRate(g_nAudAoCfg[i].nConnnectDmaB.nSrcFro, g_nAudAoCfg[i].nConnnectDmaB.nDmaSampleRate);
        }
        if (g_nAudAoCfg[i].nConnnectDmaC.nConnected && g_nAudAoCfg[i].nIfSampleRate)
        {
            _HalAudSetSrcOutputRate(g_nAudAoCfg[i].nConnnectDmaC.nSrcTo, g_nAudAoCfg[i].nIfSampleRate);
            _HalAudSetSrcInputRate(g_nAudAoCfg[i].nConnnectDmaC.nSrcFro, g_nAudAoCfg[i].nConnnectDmaC.nDmaSampleRate);
        }

        if (g_nAudAoCfg[i].nConnnectVirDma.nConnected && g_nAudAoCfg[i].nIfSampleRate)
        {
            _HalAudSetSrcOutputRate(g_nAudAoCfg[i].nConnnectVirDma.nSrcTo, g_nAudAoCfg[i].nIfSampleRate);
            _HalAudSetSrcInputRate(g_nAudAoCfg[i].nConnnectVirDma.nSrcFro,
                                   g_nAudAoCfg[i].nConnnectVirDma.nDmaSampleRate);
        }
    }
}

static void _HalAudSrcAoSetTdmValidSel(CHIP_AIO_DMA_e eAioDma, CHIP_AIO_I2S_e eAioI2s)
{
    U16 nAddr, nMask, nShift;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_ADDR,
                            AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_REG_DMA1_READ_VALID_SEL_MASK,
                            (1 << AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_REG_DMA1_READ_VALID_SEL_SHIFT));
            nAddr  = AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_ADDR;
            nMask  = AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_REG_DMA1_READ_VALID_I2STX_SEL_MASK;
            nShift = AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_REG_DMA1_READ_VALID_I2STX_SEL_SHIFT;
            break;
        case E_CHIP_AIO_DMA_AO_B:
            HalBachWriteReg(E_BACH_REG_BANK1, AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_ADDR,
                            AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_REG_DMA2_READ_VALID_SEL_MASK,
                            (1 << AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_REG_DMA2_READ_VALID_SEL_SHIFT));
            nAddr  = AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_ADDR;
            nMask  = AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_REG_DMA2_READ_VALID_I2STX_SEL_MASK;
            nShift = AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_REG_DMA2_READ_VALID_I2STX_SEL_SHIFT;
            break;
        case E_CHIP_AIO_DMA_AO_C:
            HalBachWriteReg(E_BACH_REG_BANK1, AUDIO_BANK1_REG_DMA_SOURCE_CFG_06_ADDR,
                            AUDIO_BANK1_REG_DMA_SOURCE_CFG_06_REG_DMA3_READ_VALID_SEL_MASK,
                            (1 << AUDIO_BANK1_REG_DMA_SOURCE_CFG_06_REG_DMA3_READ_VALID_SEL_SHIFT));
            nAddr  = AUDIO_BANK1_REG_DMA_SOURCE_CFG_06_ADDR;
            nMask  = AUDIO_BANK1_REG_DMA_SOURCE_CFG_06_REG_DMA3_READ_VALID_I2STX_SEL_MASK;
            nShift = AUDIO_BANK1_REG_DMA_SOURCE_CFG_06_REG_DMA3_READ_VALID_I2STX_SEL_SHIFT;
            break;
        default:
            return;
    }
    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_TX_A:
            HalBachWriteReg(E_BACH_REG_BANK1, AUDIO_BANK1_REG_DMA_SOURCE_CFG_06_ADDR, nMask, (0 << nShift));
            HalBachWriteReg(E_BACH_REG_BANK1, nAddr, nMask, (0 << nShift));
            break;
        case E_CHIP_AIO_I2S_TX_B:
            HalBachWriteReg(E_BACH_REG_BANK1, AUDIO_BANK1_REG_DMA_SOURCE_CFG_06_ADDR, nMask, (0 << nShift));
            HalBachWriteReg(E_BACH_REG_BANK1, nAddr, nMask, (1 << nShift));
            break;
        case E_CHIP_AIO_I2S_TX_C:
            if (eAioDma == E_CHIP_AIO_DMA_AO_C)
            {
                HalBachWriteReg(E_BACH_REG_BANK1, nAddr, nMask, (2 << nShift));
            }
            else
            {
                // set 0x1502DE[6] use i2s2, ignore 0x15029A[6]
                // set 0x1502DE[7] use i2s2, ignore 0x15029A[7]
                HalBachWriteReg(E_BACH_REG_BANK1, AUDIO_BANK1_REG_DMA_SOURCE_CFG_06_ADDR, nMask, (1 << nShift));
            }
            break;
        default:
            break;
    }
}

void HalAudSrcGetAoMixInfo(int nMixId, int *from, int *to)
{
    *from = g_MixerTab[nMixId].from;
    *to   = g_MixerTab[nMixId].to;
}

int HalAudAoSetClkRef(AO_ATTACH_t *aoAttach)
{
    int           i           = 0;
    AO_DMA_e      aoDma       = 0;
    AO_IF_e       aoIf        = 0;
    BOOL          nUseSrc     = FALSE;
    AudRate_e     nSampleRate = E_AUD_RATE_NULL;
    AudAoClkRef_e eAoClkRef   = E_AUD_AO_CLK_REF_NONE;

    //
    aoDma = aoAttach->enAoDma;

    // Default
    eAoClkRef = E_AUD_AO_CLK_REF_NONE;

    // Select a clock reference object based on attch resukts
    switch (aoDma)
    {
        case E_MHAL_AO_DMA_A:
            if (g_AudDmaParam[E_CHIP_AIO_DMA_AO_A].nClockRef == E_AUD_SRC1)
            {
                eAoClkRef = E_AUD_AO_CLK_REF_A;
            }

            if (g_AudDmaParam[E_CHIP_AIO_DMA_AO_A].nClockRef == E_AUD_SRC2)
            {
                eAoClkRef = E_AUD_AO_CLK_REF_B;
            }

            nUseSrc     = g_AudDmaParam[E_CHIP_AIO_DMA_AO_A].nUseSrc;
            nSampleRate = g_AudDmaParam[E_CHIP_AIO_DMA_AO_A].nSampleRate;
            break;

        case E_MHAL_AO_DMA_B:
            if (g_AudDmaParam[E_CHIP_AIO_DMA_AO_B].nClockRef == E_AUD_SRC1)
            {
                eAoClkRef = E_AUD_AO_CLK_REF_A;
            }
            if (g_AudDmaParam[E_CHIP_AIO_DMA_AO_B].nClockRef == E_AUD_SRC2)
            {
                eAoClkRef = E_AUD_AO_CLK_REF_B;
            }

            nUseSrc     = g_AudDmaParam[E_CHIP_AIO_DMA_AO_B].nUseSrc;
            nSampleRate = g_AudDmaParam[E_CHIP_AIO_DMA_AO_B].nSampleRate;
            break;

        case E_MHAL_AO_DMA_C:
            if (g_AudDmaParam[E_CHIP_AIO_DMA_AO_C].nClockRef == E_AUD_SRC1)
            {
                eAoClkRef = E_AUD_AO_CLK_REF_A;
            }
            if (g_AudDmaParam[E_CHIP_AIO_DMA_AO_C].nClockRef == E_AUD_SRC2)
            {
                eAoClkRef = E_AUD_AO_CLK_REF_B;
            }

            nUseSrc     = g_AudDmaParam[E_CHIP_AIO_DMA_AO_C].nUseSrc;
            nSampleRate = g_AudDmaParam[E_CHIP_AIO_DMA_AO_C].nSampleRate;
            break;

        case E_MHAL_AO_DMA_DIRECT_A:
            if (g_AudDmaParam[E_MHAL_AO_DMA_DIRECT_A].nClockRef == E_AUD_SRC1)
            {
                eAoClkRef = E_AUD_AO_CLK_REF_A;
            }
            if (g_AudDmaParam[E_MHAL_AO_DMA_DIRECT_A].nClockRef == E_AUD_SRC2)
            {
                eAoClkRef = E_AUD_AO_CLK_REF_B;
            }

            nUseSrc     = g_AudDmaParam[E_MHAL_AO_DMA_DIRECT_A].nUseSrc;
            nSampleRate = g_AudDmaParam[E_MHAL_AO_DMA_DIRECT_A].nSampleRate;
            break;

        case E_MHAL_AO_DMA_DIRECT_B:
            if (g_AudDmaParam[E_MHAL_AO_DMA_DIRECT_B].nClockRef == E_AUD_SRC1)
            {
                eAoClkRef = E_AUD_AO_CLK_REF_A;
            }
            if (g_AudDmaParam[E_MHAL_AO_DMA_DIRECT_B].nClockRef == E_AUD_SRC2)
            {
                eAoClkRef = E_AUD_AO_CLK_REF_B;
            }

            nUseSrc     = g_AudDmaParam[E_MHAL_AO_DMA_DIRECT_B].nUseSrc;
            nSampleRate = g_AudDmaParam[E_MHAL_AO_DMA_DIRECT_B].nSampleRate;
            break;

        default:
            break;
    }

    for (i = 0; i < E_MHAL_AO_DMA_CH_SLOT_TOTAL; i++)
    {
        aoIf = aoAttach->eAoIf[i];

        DBGMSG(AUDIO_DBG_LEVEL_PATH, "aoIf[%d] nUseSrc[%d]", aoIf, nUseSrc);

        if (nUseSrc == TRUE)
        {
            continue;
        }

        if ((aoIf & E_MHAL_AO_IF_I2S_TX_A_0) || (aoIf & E_MHAL_AO_IF_I2S_TX_A_1))
        {
            eAoClkRef = E_AUD_AO_CLK_REF_I2S_TDM_TX_A;
        }

        if ((aoIf & E_MHAL_AO_IF_I2S_TX_B_0) || (aoIf & E_MHAL_AO_IF_I2S_TX_B_1))
        {
            eAoClkRef = E_AUD_AO_CLK_REF_I2S_TDM_TX_B;
        }

        if ((aoIf & E_MHAL_AO_IF_I2S_TX_C_0) || (aoIf & E_MHAL_AO_IF_I2S_TX_C_1))
        {
            eAoClkRef = E_AUD_AO_CLK_REF_I2S_TDM_TX_C;
        }
    }

    switch (aoDma)
    {
        case E_MHAL_AO_DMA_A:

            if (eAoClkRef == E_AUD_AO_CLK_REF_I2S_TDM_TX_A)
            {
                _HalAudSrcAoSetTdmValidSel(E_CHIP_AIO_DMA_AO_A, E_CHIP_AIO_I2S_TX_A);
            }
            else if (eAoClkRef == E_AUD_AO_CLK_REF_I2S_TDM_TX_B)
            {
                _HalAudSrcAoSetTdmValidSel(E_CHIP_AIO_DMA_AO_A, E_CHIP_AIO_I2S_TX_B);
            }
            else if (eAoClkRef == E_AUD_AO_CLK_REF_I2S_TDM_TX_C)
            {
                _HalAudSrcAoSetTdmValidSel(E_CHIP_AIO_DMA_AO_A, E_CHIP_AIO_I2S_TX_C);
            }
            else if (eAoClkRef == E_AUD_AO_CLK_REF_A)
            {
                HalBachWriteReg(E_BACH_REG_BANK1, AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_ADDR,
                                AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_REG_DMA1_READ_VALID_SEL_MASK,
                                (0 << AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_REG_DMA1_READ_VALID_SEL_SHIFT));
            }
            else if (eAoClkRef == E_AUD_AO_CLK_REF_B)
            {
                HalBachWriteReg(E_BACH_REG_BANK1, AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_ADDR,
                                AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_REG_DMA1_READ_VALID_SEL_MASK,
                                (3 << AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_REG_DMA1_READ_VALID_SEL_SHIFT));
            }
            break;

        case E_MHAL_AO_DMA_B:
            if (eAoClkRef == E_AUD_AO_CLK_REF_I2S_TDM_TX_A)
            {
                _HalAudSrcAoSetTdmValidSel(E_CHIP_AIO_DMA_AO_B, E_CHIP_AIO_I2S_TX_A);
            }
            else if (eAoClkRef == E_AUD_AO_CLK_REF_I2S_TDM_TX_B)
            {
                _HalAudSrcAoSetTdmValidSel(E_CHIP_AIO_DMA_AO_B, E_CHIP_AIO_I2S_TX_B);
            }
            else if (eAoClkRef == E_AUD_AO_CLK_REF_I2S_TDM_TX_C)
            {
                _HalAudSrcAoSetTdmValidSel(E_CHIP_AIO_DMA_AO_B, E_CHIP_AIO_I2S_TX_C);
            }
            else if (eAoClkRef == E_AUD_AO_CLK_REF_A)
            {
                HalBachWriteReg(E_BACH_REG_BANK1, AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_ADDR,
                                AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_REG_DMA2_READ_VALID_SEL_MASK,
                                (3 << AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_REG_DMA2_READ_VALID_SEL_SHIFT));
            }
            else if (eAoClkRef == E_AUD_AO_CLK_REF_B)
            {
                HalBachWriteReg(E_BACH_REG_BANK1, AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_ADDR,
                                AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_REG_DMA2_READ_VALID_SEL_MASK,
                                (0 << AUDIO_BANK1_REG_DMA_SOURCE_CFG_02_REG_DMA2_READ_VALID_SEL_SHIFT));
            }
            break;
        case E_MHAL_AO_DMA_C:
            if (eAoClkRef == E_AUD_AO_CLK_REF_I2S_TDM_TX_A)
            {
                _HalAudSrcAoSetTdmValidSel(E_CHIP_AIO_DMA_AO_C, E_CHIP_AIO_I2S_TX_A);
            }
            else if (eAoClkRef == E_AUD_AO_CLK_REF_I2S_TDM_TX_B)
            {
                _HalAudSrcAoSetTdmValidSel(E_CHIP_AIO_DMA_AO_C, E_CHIP_AIO_I2S_TX_B);
            }
            else if (eAoClkRef == E_AUD_AO_CLK_REF_I2S_TDM_TX_C)
            {
                _HalAudSrcAoSetTdmValidSel(E_CHIP_AIO_DMA_AO_C, E_CHIP_AIO_I2S_TX_C);
            }
            else if (eAoClkRef == E_AUD_AO_CLK_REF_A)
            {
                HalBachWriteReg(E_BACH_REG_BANK1, AUDIO_BANK1_REG_DMA_SOURCE_CFG_06_ADDR,
                                AUDIO_BANK1_REG_DMA_SOURCE_CFG_06_REG_DMA3_READ_VALID_SEL_MASK,
                                (0 << AUDIO_BANK1_REG_DMA_SOURCE_CFG_06_REG_DMA3_READ_VALID_SEL_SHIFT));
            }
            else if (eAoClkRef == E_AUD_AO_CLK_REF_B)
            {
                HalBachWriteReg(E_BACH_REG_BANK1, AUDIO_BANK1_REG_DMA_SOURCE_CFG_06_ADDR,
                                AUDIO_BANK1_REG_DMA_SOURCE_CFG_06_REG_DMA3_READ_VALID_SEL_MASK,
                                (3 << AUDIO_BANK1_REG_DMA_SOURCE_CFG_06_REG_DMA3_READ_VALID_SEL_SHIFT));
            }
            break;

        case E_MHAL_AO_DMA_DIRECT_A:
        case E_MHAL_AO_DMA_DIRECT_B:
            break;

        default:
            ERRMSG("aoDma %d Fail !", aoDma);
            goto FAIL;
    }

    //_HalAudSetSrcSampleRate(eAoClkRef, nSampleRate);

    return AIO_OK;
FAIL:
    return AIO_NG;
}

int HalAudSrcConfigInputClock(u32 nSampleRate)
{
    AudRate_e eRate;

    switch (nSampleRate)
    {
        case 8000:
        case 11000:
        case 12000:
        case 16000:
        case 22000:
        case 24000:
        case 32000:
        case 44000:
        case 48000:
            eRate = HalAudApiRateToEnum(nSampleRate);
            break;
        default:
            goto FAIL;
            break;
    }
    switch (eRate)
    {
        case E_AUD_RATE_8K:
            HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR0_SEL_ADDR, AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_MASK,
                            0 << AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_SHIFT);
            break;

        case E_AUD_RATE_11K:
            HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR0_SEL_ADDR, AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_MASK,
                            1 << AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_SHIFT);
            break;

        case E_AUD_RATE_12K:
            HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR0_SEL_ADDR, AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_MASK,
                            2 << AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_SHIFT);
            break;

        case E_AUD_RATE_16K:
            HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR0_SEL_ADDR, AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_MASK,
                            3 << AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_SHIFT);
            break;

        case E_AUD_RATE_22K:
            HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR0_SEL_ADDR, AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_MASK,
                            4 << AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_SHIFT);
            break;

        case E_AUD_RATE_24K:
            HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR0_SEL_ADDR, AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_MASK,
                            5 << AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_SHIFT);
            break;

        case E_AUD_RATE_32K:
            HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR0_SEL_ADDR, AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_MASK,
                            6 << AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_SHIFT);
            break;

        case E_AUD_RATE_44K:
            HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR0_SEL_ADDR, AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_MASK,
                            7 << AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_SHIFT);
            break;

        case E_AUD_RATE_48K:
            HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR0_SEL_ADDR, AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_MASK,
                            8 << AUDIO_BANK4_REG_SR0_SEL_REG_SRC2_SEL_SHIFT);
            break;

        default:
            goto FAIL;
    }

    return AIO_OK;
FAIL:
    ERRMSG("nSampleRate[%d] Fail!", nSampleRate);
    return AIO_NG;
}

int HalAudSrcConfig(AI_CH_e eAiCh, u32 nSampleRate)
{
    int ret = AIO_OK;

    switch (eAiCh)
    {
        case E_AI_CH_ECHO_A_0:
            break;

        case E_AI_CH_ECHO_A_1:
            break;

        default:
            goto FAIL;
            break;
    }

    ret |= HalAudSrcSetRate(eAiCh, HalAudApiRateToEnum(nSampleRate));
    if (ret != AIO_OK)
    {
        goto FAIL;
    }

    return AIO_OK;
FAIL:
    ERRMSG("eAiCh %d Fail !", eAiCh);
    return AIO_NG;
}

int HalAudAoDetach(CHIP_AIO_DMA_e eAioDma, AO_CH_e aoch)
{
    int        nMixId      = 0;
    PathCfg_t *nTmpPathCfg = NULL;
    SrcFrom_e  nSrcform    = g_AudDmaParam[eAioDma].nClockRef;
    DBGMSG(AUDIO_DBG_LEVEL_PATH, "eAioDma[%d] aoch[%d] nSrcform[%d]", eAioDma, aoch, nSrcform);

    for (nMixId = AUD_AO_SRC1_START_ID; nMixId < AUD_AO_SRC_MAX_MIXER; nMixId++)
    {
        if ((g_MixerTab[nMixId].to == aoch) && (g_MixerTab[nMixId].used == TRUE))
        {
            if (g_AudDmaParam[eAioDma].nLeftPath.nSrcMixerIndex == nMixId)
            {
                g_AudDmaParam[eAioDma].nLeftPath.nSrcUse = FALSE;
                g_AudDmaParam[eAioDma].nUseSrc           = FALSE;
            }

            if (g_AudDmaParam[eAioDma].nRightPath.nSrcMixerIndex == nMixId)
            {
                g_AudDmaParam[eAioDma].nRightPath.nSrcUse = FALSE;
                g_AudDmaParam[eAioDma].nUseSrc            = FALSE;
            }
            break;
        }
    }

    g_SrvStaTab[nSrcform].used = FALSE;

    nTmpPathCfg = _HalAudSrcGetTmpPathCfg(eAioDma, aoch);
    if (nTmpPathCfg != NULL)
    {
        nTmpPathCfg->nConnected = FALSE;
        nTmpPathCfg->nUseSrc    = FALSE;
    }

    return AIO_OK;
}

int HalAudAoPathSampleSet(AO_IF_e eAoIf, CHIP_AIO_DMA_e eAioDma, u32 eDmaRate, u32 eIfRate)
{
    PathCfg_t *nTmpPathCfg = NULL;
    if ((eAoIf & E_MHAL_AO_IF_DAC_A_0) || (eAoIf & E_MHAL_AO_IF_DAC_B_0))
    {
        g_nAudAoCfg[E_AO_DEV_DAC_A].nIfSampleRate = eIfRate;
        nTmpPathCfg                               = _HalAudSrcGetTmpPathCfg(eAioDma, E_AO_CH_DAC_A_0);
    }

    if ((eAoIf & E_MHAL_AO_IF_ECHO_A_0) || (eAoIf & E_MHAL_AO_IF_ECHO_A_1))
    {
        g_nAudAoCfg[E_AO_DEV_ECHO_A].nIfSampleRate = eIfRate;
        nTmpPathCfg                                = _HalAudSrcGetTmpPathCfg(eAioDma, E_AO_CH_ECHO_A_0);
    }

    if ((eAoIf & E_MHAL_AO_IF_I2S_TX_A_0) || (eAoIf & E_MHAL_AO_IF_I2S_TX_A_1))
    {
        g_nAudAoCfg[E_AO_DEV_I2S_TX_A].nIfSampleRate = eIfRate;
        nTmpPathCfg                                  = _HalAudSrcGetTmpPathCfg(eAioDma, E_AO_CH_I2S_TX_A_0);
    }

    if ((eAoIf & E_MHAL_AO_IF_I2S_TX_B_0) || (eAoIf & E_MHAL_AO_IF_I2S_TX_B_1))
    {
        g_nAudAoCfg[E_AO_DEV_I2S_TX_B].nIfSampleRate = eIfRate;
        nTmpPathCfg                                  = _HalAudSrcGetTmpPathCfg(eAioDma, E_AO_CH_I2S_TX_B_0);
    }

    if ((eAoIf & E_MHAL_AO_IF_I2S_TX_C_0) || (eAoIf & E_MHAL_AO_IF_I2S_TX_C_1))
    {
        g_nAudAoCfg[E_AO_DEV_I2S_TX_C].nIfSampleRate = eIfRate;
        nTmpPathCfg                                  = _HalAudSrcGetTmpPathCfg(eAioDma, E_AO_CH_I2S_TX_C_0);
    }

    if (nTmpPathCfg != NULL)
    {
        nTmpPathCfg->nDmaSampleRate = eDmaRate;
    }

    DBGMSG(AUDIO_DBG_LEVEL_PATH, "eAioDma[%d], eDmaRate[%d], eIfRate[%d]", eAioDma, eDmaRate, eIfRate);

    _HalAudEnableSrcCLK();

    return AIO_OK;
}

int HalAudGetAoPathInfo(int nAoId, bool lsLeft, int *nMixId, int *nMuxId, bool *nSrcUse, int *nDmaSampleRate,
                        int *nCache, int *nWrPos, int *nSetCache, int *nLevelCnt)
{
    U8            nAddr = AUDIO_BANK4_REG_MMC1_DEC_OUT_R_ADDR;
    BachRegBank_e eBank = E_BACH_REG_BANK4;
    U16           nValue;

    // get dma rw pos
    switch (nAoId)
    {
        case E_CHIP_AIO_DMA_AI_A:
            eBank = E_BACH_REG_BANK4;
            nAddr = AUDIO_BANK4_REG_MMC1_DEC_OUT_R_ADDR;
            // HalBachWriteReg(E_BACH_REG_BANK1, AUDIO_BANK1_REG_FREQ_DIFF_INT_TRIG_ADDR, REG_DMA1_WR_OFFSET_ADDR_TRIG,
            // REG_DMA1_WR_OFFSET_ADDR_TRIG);
            break;
        case E_CHIP_AIO_DMA_AI_B:
            eBank = E_BACH_REG_BANK4;
            nAddr = AUDIO_BANK4_REG_MMC2_DEC_OUT_L_ADDR;
            // HalBachWriteReg(E_BACH_REG_BANK1, AUDIO_BANK1_REG_FREQ_DIFF_INT_TRIG_ADDR, REG_DMA2_WR_OFFSET_ADDR_TRIG,
            // REG_DMA2_WR_OFFSET_ADDR_TRIG);
            break;
        case E_CHIP_AIO_DMA_AO_A:
            eBank = E_BACH_REG_BANK4;
            nAddr = AUDIO_BANK4_REG_MMC2_DEC_OUT_R_ADDR;
            // HalBachWriteReg(E_BACH_REG_BANK1, AUDIO_BANK1_REG_FREQ_DIFF_INT_TRIG_ADDR, REG_DMA1_RD_OFFSET_ADDR_TRIG,
            // REG_DMA1_RD_OFFSET_ADDR_TRIG);
            break;
        case E_CHIP_AIO_DMA_AO_B:
            eBank = E_BACH_REG_BANK4;
            nAddr = AUDIO_BANK4_REG_MMC3_DEC_OUT_L_ADDR;
            // HalBachWriteReg(E_BACH_REG_BANK1, AUDIO_BANK1_REG_FREQ_DIFF_INT_TRIG_ADDR, REG_DMA2_RD_OFFSET_ADDR_TRIG,
            // REG_DMA2_RD_OFFSET_ADDR_TRIG);
            break;
        default:
            goto FAIL;
            break;
    }
    // get dma pos
    nValue = HalBachReadReg(eBank, nAddr);

    *nWrPos = nValue;

    if (lsLeft)
    {
        *nMixId  = g_AudDmaParam[nAoId].nLeftPath.nSrcMixerIndex;
        *nMuxId  = g_AudDmaParam[nAoId].nLeftPath.nSrcMuxIndex;
        *nSrcUse = g_AudDmaParam[nAoId].nLeftPath.nSrcUse;
    }
    else
    {
        *nMixId  = g_AudDmaParam[nAoId].nRightPath.nSrcMixerIndex;
        *nMuxId  = g_AudDmaParam[nAoId].nRightPath.nSrcMuxIndex;
        *nSrcUse = g_AudDmaParam[nAoId].nRightPath.nSrcUse;
    }

    *nDmaSampleRate = g_AudDmaParam[nAoId].nSampleRate;

    return AIO_OK;
FAIL:
    return AIO_NG;
}

int HalAudSrcSetAoPath(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AO_CH_e eAoCh, BOOL nUseSrc)
{
    int ret      = AIO_OK;
    int nDataSel = 0;

    DBGMSG(AUDIO_DBG_LEVEL_PATH, "AioDma[%d] nDmaCh[%d] eAoCh[%d] nUseSrc[%d]", eAioDma, nDmaCh, eAoCh, nUseSrc);

    g_AudDmaParam[eAioDma].nUseSrc = nUseSrc;

    // 15030c[12:10] I2S Tx data sel 1:RDMA1 2:RDMA2 3:SRC1 4:SRC2 5:RDMA3
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            nDataSel = 1;
            break;
        case E_CHIP_AIO_DMA_AO_B:
            nDataSel = 2;
            break;
        case E_CHIP_AIO_DMA_AO_C:
            nDataSel = 5;
            break;
        default:
            goto FAIL;
    }
    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
        case E_AO_CH_DAC_B_0:
        case E_AO_CH_ECHO_A_0:
        case E_AO_CH_ECHO_A_1:
            ret = HalAudSrcCreatePath(eAioDma, nDmaCh, eAoCh, E_AI_CH_TOTAL);
            break;

        case E_AO_CH_I2S_TX_A_0:
        case E_AO_CH_I2S_TX_A_1:
            if (nUseSrc)
            {
                ret = HalAudSrcCreatePath(eAioDma, nDmaCh, eAoCh, E_AI_CH_TOTAL);
                if (ret != AIO_OK)
                {
                    goto FAIL;
                }
            }
            else
            {
                ret |= HalAudSetMux(E_AUD_MUX_I2S_TDM_TX0_DATA_SEL, nDataSel);
            }

            ret |= HalAudSetMux(E_AUD_MUX_I2STDM_RX, 1); // 150378[0] pad sel 0:ext l2s trx 1:tdm trx
            ret |= HalAudSetMux(E_AUD_MUX_TDM0_TX, 1);   // 150378[3] pad sel 0:simple i2s 1:dma valid
            _HalAudSrcAoSetTdmValidSel(eAioDma, E_CHIP_AIO_I2S_TX_A);
            break;

        case E_AO_CH_I2S_TX_B_0:
        case E_AO_CH_I2S_TX_B_1:
            if (nUseSrc)
            {
                ret = HalAudSrcCreatePath(eAioDma, nDmaCh, eAoCh, E_AI_CH_TOTAL);
                if (ret != AIO_OK)
                {
                    goto FAIL;
                }
            }
            else
            {
                ret |= HalAudSetMux(E_AUD_MUX_I2S_TDM_TX1_DATA_SEL, nDataSel);
            }

            ret |= HalAudSetMux(E_AUD_MUX_I2STDM1_RX, 1); // 150378[0] pad sel 0:ext l2s trx 1:tdm trx
            ret |= HalAudSetMux(E_AUD_MUX_TDM1_TX, 1);    // 150378[3] pad sel 0:simple i2s 1:dma valid
            _HalAudSrcAoSetTdmValidSel(eAioDma, E_CHIP_AIO_I2S_TX_B);
            break;

        case E_AO_CH_I2S_TX_C_0:
        case E_AO_CH_I2S_TX_C_1:
            if (nUseSrc)
            {
                ret = HalAudSrcCreatePath(eAioDma, nDmaCh, eAoCh, E_AI_CH_TOTAL);
                if (ret != AIO_OK)
                {
                    goto FAIL;
                }
            }
            else
            {
                ret |= HalAudSetMux(E_AUD_MUX_I2S_TDM_TX2_DATA_SEL, nDataSel);
            }

            ret |= HalAudSetMux(E_AUD_MUX_I2STDM2_RX, 1); // 150378[0] pad sel 0:ext l2s trx 1:tdm trx
            ret |= HalAudSetMux(E_AUD_MUX_TDM2_TX, 1);    // 150378[3] pad sel 0:simple i2s 1:dma valid
            _HalAudSrcAoSetTdmValidSel(eAioDma, E_CHIP_AIO_I2S_TX_C);
            break;

        default:
            goto FAIL;
            break;
    }

    if (ret != AIO_OK)
    {
        ERRMSG("eAioDma[%d] Fail !", eAioDma);
        goto FAIL;
    }

    return AIO_OK;
FAIL:
    ERRMSG("eAoCh %d Fail !", eAoCh);
    return AIO_NG;
}

int HalAudSrcCreatePath(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AO_CH_e eAoCh, AI_CH_e eAiCh)
{
    int            line     = 0;
    SrcPathAttr_t *pSrcPath = NULL;
    int            ret      = AIO_OK;

    mutex_lock(&audiomutex);

    if (nDmaCh == 0)
    {
        pSrcPath = &g_AudDmaParam[eAioDma].nLeftPath;
    }
    else
    {
        pSrcPath = &g_AudDmaParam[eAioDma].nRightPath;
    }

    pSrcPath->nSrcMuxIndex = _HalAudGetSrcMux(eAioDma, nDmaCh);
    if (pSrcPath->nSrcMuxIndex == AIO_NG)
    {
        line = __LINE__;
        goto FAIL;
    }
    ret = _HalActionByMuxStatus(pSrcPath->nSrcMuxIndex, eAioDma, nDmaCh, eAiCh);
    if (ret != AIO_OK)
    {
        line = __LINE__;
        goto FAIL;
    }

    pSrcPath->nSrcMixerIndex = _HalAudGetSrcMixer(eAoCh, pSrcPath->nSrcMuxIndex);
    if (pSrcPath->nSrcMixerIndex == AIO_NG)
    {
        line = __LINE__;
        goto FAIL;
    }

    pSrcPath->nSrcUse = TRUE;

    ret = _HalAudUpdateAoPathCfg(eAioDma, eAoCh, pSrcPath->nSrcMuxIndex, pSrcPath->nSrcMixerIndex);
    if (ret != AIO_OK)
    {
        line = __LINE__;
        goto FAIL;
    }

    mutex_unlock(&audiomutex);
    DBGMSG(AUDIO_DBG_LEVEL_PATH, "eAioDma[%d] nDmaCh[%d] eAoCh[%d] eAiCh[%d] nSrcMuxIndex[%d] nSrcMixerIndex[%d]",
           eAioDma, nDmaCh, eAiCh, eAoCh, pSrcPath->nSrcMuxIndex, pSrcPath->nSrcMixerIndex);

    return AIO_OK;

FAIL:
    mutex_unlock(&audiomutex);
    ERRMSG("Line:%d eAioDma[%d] nDmaCh[%d] eAoCh[%d] eAiCh[%d] nSrcMuxIndex[%d] nSrcMixerIndex[%d]", line, eAioDma,
           nDmaCh, eAiCh, eAoCh, pSrcPath->nSrcMuxIndex, pSrcPath->nSrcMixerIndex);

    return AIO_NG;
}

int HalAudSrcSetRate(AI_CH_e eAiCh, AudRate_e eRate)
{
    int rateCfg = 0;
    g_SrcFrom   = AUD_AO_SRC2_MIXER; // AUD_AO_SRC1_MIXER;

    switch (eAiCh)
    {
        case E_AI_CH_ECHO_A_0:
        case E_AI_CH_ECHO_A_1:
            switch (eRate)
            {
                case E_AUD_RATE_8K:
                    rateCfg = 0;
                    break;
                case E_AUD_RATE_16K:
                    rateCfg = 1;
                    break;
                case E_AUD_RATE_32K:
                    rateCfg = 2;
                    break;
                case E_AUD_RATE_48K:
                    rateCfg = 3;
                    break;
                default:
                    ERRMSG("eAiCh %d eRate %d Fail !", eAiCh, eRate);
                    goto FAIL;
            }
            if (g_SrcFrom == AUD_AO_SRC1_MIXER)
            {
                HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR0_SEL_ADDR,
                                AUDIO_BANK4_REG_SR0_SEL_REG_CIC_1_SEL_MASK,
                                rateCfg << AUDIO_BANK4_REG_SR0_SEL_REG_CIC_1_SEL_SHIFT);
            }
            else
            {
                HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR0_SEL_ADDR,
                                AUDIO_BANK4_REG_SR0_SEL_REG_CIC_2_SEL_MASK,
                                rateCfg << AUDIO_BANK4_REG_SR0_SEL_REG_CIC_2_SEL_SHIFT);
            }
            break;

        default:
            ERRMSG("eAiCh %d Fail !", eAiCh);
            goto FAIL;
    }

    return AIO_OK;
FAIL:
    return AIO_NG;
}

int HalAudSrcSetOutSampleRate(AudMchSel_e Src, u32 nSampleRate)
{
    int       line    = 0;
    int       rateCfg = 0;
    AudRate_e eRate;

    eRate = HalAudApiRateToEnum(nSampleRate);

    switch (eRate)
    {
        case E_AUD_RATE_8K:
            rateCfg = 0;
            break;
        case E_AUD_RATE_16K:
            rateCfg = 1;
            break;
        case E_AUD_RATE_32K:
            rateCfg = 2;
            break;
        case E_AUD_RATE_48K:
            rateCfg = 3;
            break;
        default:
            // line = __LINE__;
            // goto FAIL;
            rateCfg = 3;
            break;
    }

    switch (Src)
    {
        case E_AUD_MCH_SEL_SRC01:
            HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR0_SEL_ADDR, AUDIO_BANK4_REG_SR0_SEL_REG_CIC_1_SEL_MASK,
                            rateCfg << AUDIO_BANK4_REG_SR0_SEL_REG_CIC_1_SEL_SHIFT);
            break;
        case E_AUD_MCH_SEL_SRC23:
            HalBachWriteReg(E_BACH_REG_BANK4, AUDIO_BANK4_REG_SR0_SEL_ADDR, AUDIO_BANK4_REG_SR0_SEL_REG_CIC_2_SEL_MASK,
                            rateCfg << AUDIO_BANK4_REG_SR0_SEL_REG_CIC_2_SEL_SHIFT);
            break;
        default:
            line = __LINE__;
            goto FAIL;
            break;
    }

    return AIO_OK;

FAIL:
    ERRMSG("Line:%d src[%d] rate[%d] fail!", line, Src, eRate);
    return AIO_NG;
}

void HalAudSrcMixStatusUpdate(void)
{
    int           nAoId       = 0;
    int           i           = 0;
    AudAoSrcMux_e nMuxList[4] = {0};
    int           GetNum      = 0;
    int           ret;

    for (nAoId = E_CHIP_AIO_DMA_AO_END; nAoId >= E_CHIP_AIO_DMA_AO_START; nAoId--)
    {
        if (g_AudDmaParam[nAoId].nLeftPath.nSrcUse == FALSE)
        {
            ret = _HalAudSrcPathDestroy(nAoId, 1);
        }

        if (g_AudDmaParam[nAoId].nRightPath.nSrcUse == FALSE)
        {
            ret = _HalAudSrcPathDestroy(nAoId, 0);
        }
    }

    for (i = AUD_AO_SRC1_START_ID; i < AUD_AO_SRC_MAX_MIXER; i++)
    {
        if (g_MixerTab[i].used == TRUE)
        {
            _HalAudioMuxEnToId(g_MixerTab[i].from, nMuxList, &GetNum);
            _HalAudioSetMuxByMuxlist(i, nMuxList, GetNum);
            _HalAudioSetBySrcToIf(g_MixerTab[i].to, i);
        }
        else
        {
            _HalAudioSetMuxByMuxlist(i, nMuxList, 0);
        }
    }
}

int HalAudAoSetSideToneDpga(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, U32 nVolume, U8 nFading)
{
    int ret     = AIO_OK;
    int dpgaCh  = 0;
    int dpga    = 0;
    int i       = 0;
    S16 s16Gain = 0;

    CHIP_AO_DMA_e eAoDma = HalAudDmaGetAoEnum(eAioDma, nDmaCh);

    for (i = AUD_AO_SRC1_START_INDEX; i <= AUD_AO_SRC2_END_INDEX; i++)
    {
        if (g_MuxTab[i].used == true && g_MuxTab[i].from == eAoDma)
        {
            ret = _HalAudAobSelectDpgaById(i, &dpga);
            if (ret != AIO_OK)
            {
                goto FAIL;
            }
            break;
        }
    }

    if (!dpga)
    {
        ERRMSG("set sidetone  Fail !");
        goto FAIL;
    }

    dpgaCh = ((nDmaCh % 2) == 0) ? 0 : 1;

    ret |= HalAudDpgaSetGainFading((EN_CHIP_DPGA)dpga, nFading, dpgaCh);
    if (ret != AIO_OK)
    {
        ERRMSG("set sidetone fading  Fail !");
        goto FAIL;
    }

    // Convert SW sampling rate to hardware Settings
    s16Gain = (511 - nVolume) / 8;
    s16Gain = -s16Gain;

    ret |= HalAudDpgaSetGain((EN_CHIP_DPGA)dpga, (S8)s16Gain, dpgaCh);
    if (ret != AIO_OK)
    {
        ERRMSG("set sidetone dpga gain  Fail !");
        goto FAIL;
    }

    return AIO_OK;

FAIL:

    return AIO_NG;
}

int HalAudSrcMonoDmaSelChannel(CHIP_AIO_DMA_e eAioDma, AudAoChMode_e enChMode)
{
    int line, nLeftMix, nRightMix;

    if (g_AudDmaParam[eAioDma].nRightPath.nSrcUse != TRUE)
    {
        line = __LINE__;
        goto FAIL;
    }

    nLeftMix  = g_AudDmaParam[eAioDma].nLeftPath.nSrcMixerIndex;
    nRightMix = g_AudDmaParam[eAioDma].nRightPath.nSrcMixerIndex;

    switch (enChMode)
    {
        case E_AUD_AO_CH_MODE_STEREO:
            g_MixerTab[nLeftMix].from  = _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nLeftPath.nSrcMuxIndex);
            g_MixerTab[nRightMix].from = _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nRightPath.nSrcMuxIndex);
            break;

        case E_AUD_AO_CH_MODE_DOUBLE_MONO:
            g_MixerTab[nLeftMix].from  = _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nLeftPath.nSrcMuxIndex);
            g_MixerTab[nRightMix].from = _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nLeftPath.nSrcMuxIndex);
            break;

        case E_AUD_AO_CH_MODE_ONLY_LEFT:
            g_MixerTab[nLeftMix].from  = _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nLeftPath.nSrcMuxIndex);
            g_MixerTab[nRightMix].from = 0;
            break;

        case E_AUD_AO_CH_MODE_ONLY_RIGHT:
            g_MixerTab[nLeftMix].from  = 0;
            g_MixerTab[nRightMix].from = _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nLeftPath.nSrcMuxIndex);
            break;

        default:
            line = __LINE__;
            goto FAIL;
            break;
    }

    HalAudSrcMixStatusUpdate();

    return AIO_OK;
FAIL:
    ERRMSG("Line:%d aoDma sel eAioDma %d, channel %d  Fail !", line, eAioDma, enChMode);
    return AIO_NG;
}

int HalAudSrcStereoDmaSelChannel(CHIP_AIO_DMA_e eAioDma, AudAoChMode_e enChMode)
{
    int line = 0;
    int nLeftMix, nRightMix;

    if (g_AudDmaParam[eAioDma].nRightPath.nSrcUse != TRUE)
    {
        line = __LINE__;
        goto FAIL;
    }

    nLeftMix  = g_AudDmaParam[eAioDma].nLeftPath.nSrcMixerIndex;
    nRightMix = g_AudDmaParam[eAioDma].nRightPath.nSrcMixerIndex;

    switch (enChMode)
    {
        case E_AUD_AO_CH_MODE_STEREO:
            g_MixerTab[nLeftMix].from  = _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nLeftPath.nSrcMuxIndex);
            g_MixerTab[nRightMix].from = _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nRightPath.nSrcMuxIndex);
            break;

        case E_AUD_AO_CH_MODE_DOUBLE_MONO:
            g_MixerTab[nLeftMix].from = _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nRightPath.nSrcMuxIndex)
                                        | _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nLeftPath.nSrcMuxIndex);
            g_MixerTab[nRightMix].from = _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nRightPath.nSrcMuxIndex)
                                         | _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nLeftPath.nSrcMuxIndex);
            break;

        case E_AUD_AO_CH_MODE_DOUBLE_LEFT:
            g_MixerTab[nLeftMix].from  = _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nLeftPath.nSrcMuxIndex);
            g_MixerTab[nRightMix].from = _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nLeftPath.nSrcMuxIndex);
            break;

        case E_AUD_AO_CH_MODE_DOUBLE_RIGHT:
            g_MixerTab[nLeftMix].from  = _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nRightPath.nSrcMuxIndex);
            g_MixerTab[nRightMix].from = _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nRightPath.nSrcMuxIndex);
            break;

        case E_AUD_AO_CH_MODE_EXCHANGE:
            g_MixerTab[nLeftMix].from  = _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nRightPath.nSrcMuxIndex);
            g_MixerTab[nRightMix].from = _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nLeftPath.nSrcMuxIndex);
            break;

        case E_AUD_AO_CH_MODE_ONLY_LEFT:
            g_MixerTab[nLeftMix].from  = _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nLeftPath.nSrcMuxIndex);
            g_MixerTab[nRightMix].from = 0;
            break;

        case E_AUD_AO_CH_MODE_ONLY_RIGHT:
            g_MixerTab[nLeftMix].from  = 0;
            g_MixerTab[nRightMix].from = _HalSrcMuxToEn(g_AudDmaParam[eAioDma].nRightPath.nSrcMuxIndex);
            break;

        default:
            line = __LINE__;
            goto FAIL;
            break;
    }

    HalAudSrcMixStatusUpdate();

    return AIO_OK;
FAIL:
    ERRMSG("Line:%d aoDma sel eAioDma  %d, channel %d  Fail !", line, eAioDma, enChMode);
    return AIO_NG;
}
