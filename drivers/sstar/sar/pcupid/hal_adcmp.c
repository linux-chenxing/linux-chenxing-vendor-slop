/*
 * hal_adcmp.c- Sigmastar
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

#include <hal_adcmp.h>

#define HAL_ADCMP_FILTER_SIZE 3

static enum hal_adcmp_ch_type hal_adcmp_chan_check(struct hal_adcmp_dev *adcmp_dev, u8 channel)
{
    u8 i      = 0;
    u8 adc_ch = 0;

    if (adcmp_dev->group)
    {
        adc_ch = HAL_ADCMP_CH_NUM;
    }
    else
    {
        adc_ch = HAL_PMADCMP_CH_NUM;
    }

    if (channel >= adc_ch)
    {
        adcmp_err("adcmp%u channel%u exceed maximum\n", adcmp_dev->group, channel);
        return HAL_ADCMP_ERROR_CH;
    }

    for (i = 0; i < adcmp_dev->regu_cfg.seq_len; i++)
    {
        if (channel == adcmp_dev->regu_cfg.ch_list[i])
        {
            return HAL_ADCMP_REGULAR_CH;
        }
    }

    for (i = 0; i < adcmp_dev->inje_cfg.seq_len; i++)
    {
        if (channel == adcmp_dev->inje_cfg.ch_list[i])
        {
            return HAL_ADCMP_INJECT_CH;
        }
    }

    adcmp_err("adcmp%u channel%u is not supported\n", adcmp_dev->group, channel);
    return HAL_ADCMP_ERROR_CH;
}

static void hal_adcmp_comp_cal_en(struct hal_adcmp_dev *adcmp_dev)
{
    HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_LOAD_EN, HAL_ADCMP_LOAD_EN_BIT);
    HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CAL_EN, HAL_ADCMP_AUTO_CAL_EN_BIT);
    HAL_ADCMP_DELAY(120);
    HAL_ADCMP_CLR_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CAL_EN, HAL_ADCMP_AUTO_CAL_EN_BIT);
}

static void hal_adcmp_regular_trig_method(struct hal_adcmp_dev *adcmp_dev, u8 method)
{
    if (method)
    {
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_TRI_CRTL, HAL_ADCMP_REGU_TRI_MET_BIT);
    }
    else
    {
        HAL_ADCMP_CLR_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_TRI_CRTL, HAL_ADCMP_REGU_TRI_MET_BIT);
    }
}

static void hal_adcmp_inject_trig_method(struct hal_adcmp_dev *adcmp_dev, u8 method)
{
    if (method)
    {
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_TRI_CRTL, HAL_ADCMP_INJE_TRI_MET_BIT);
    }
    else
    {
        HAL_ADCMP_CLR_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_TRI_CRTL, HAL_ADCMP_INJE_TRI_MET_BIT);
    }
}

static void hal_adcmp_regular_con_mode(struct hal_adcmp_dev *adcmp_dev, u8 mode)
{
    if (mode)
    {
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_REGU_CONT_BIT); // continuous mode
    }
    else
    {
        HAL_ADCMP_CLR_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_REGU_CONT_BIT); // single mode
    }
}

static void hal_adcmp_inject_con_mode(struct hal_adcmp_dev *adcmp_dev, u8 mode)
{
    if (mode)
    {
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_INJE_CONT_BIT); // continuous mode
    }
    else
    {
        HAL_ADCMP_CLR_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_INJE_CONT_BIT); // single mode
    }
}

static void hal_adcmp_sample_done_int_enable(struct hal_adcmp_dev *adcmp_dev, u8 channel, u8 enable)
{
    if (enable)
    {
        if (channel < 16)
            HAL_ADCMP_SET_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_EN_L, BIT0 << channel);
        else
            HAL_ADCMP_SET_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_EN_H, BIT0 << (channel - 16));
    }
    else
    {
        if (channel < 16)
            HAL_ADCMP_CLR_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_EN_L, BIT0 << channel);
        else
            HAL_ADCMP_CLR_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_EN_H, BIT0 << (channel - 16));
    }
}

static u32 hal_adcmp_sample_done_int_flag(struct hal_adcmp_dev *adcmp_dev, u8 channel)
{
    u32 flag = 0;

    if (channel == HAL_ADCMP_TTL_CH)
    {
        flag = (HAL_ADCMP_READ_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_FLAG_H) << 16)
               | HAL_ADCMP_READ_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_FLAG_L);
    }
    else if (channel < 16)
    {
        flag = (HAL_ADCMP_READ_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_FLAG_L) & (BIT0 << channel));
    }
    else
    {
        flag = (HAL_ADCMP_READ_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_FLAG_H) & (BIT0 << (channel - 16)));
    }

    return flag;
}

static void hal_adcmp_sample_done_int_clear(struct hal_adcmp_dev *adcmp_dev, u8 channel)
{
    if (channel == HAL_ADCMP_TTL_CH)
    {
        HAL_ADCMP_WRITE_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_EN_L, 0x0);
        HAL_ADCMP_WRITE_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_EN_H, 0x0);
        HAL_ADCMP_WRITE_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_FLAG_L, 0xFFFF);
        HAL_ADCMP_WRITE_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_FLAG_H, 0xFFFF);
        HAL_ADCMP_WRITE_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_EN_L, 0xFFFF);
        HAL_ADCMP_WRITE_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_EN_H, 0xFFFF);
    }
    else if (channel < 16)
    {
        HAL_ADCMP_CLR_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_EN_L, BIT0 << channel);
        HAL_ADCMP_SET_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_FLAG_L, BIT0 << channel);
        HAL_ADCMP_SET_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_EN_L, BIT0 << channel);
    }
    else
    {
        HAL_ADCMP_CLR_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_EN_H, BIT0 << channel);
        HAL_ADCMP_SET_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_FLAG_H, BIT0 << (channel - 16));
        HAL_ADCMP_SET_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_CH_DONE_INT_EN_H, BIT0 << (channel - 16));
    }
}

void hal_adcmp_wdg_range(struct hal_adcmp_dev *adcmp_dev, u8 channel, u16 upper_bd, u16 lower_bd)
{
    HAL_ADCMP_WRITE_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_DAT_HIGH + ((channel * 2) << 2), upper_bd);
    HAL_ADCMP_WRITE_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_DAT_LOW + ((channel * 2) << 2), lower_bd);
    adcmp_dev->upper_bd[channel] = upper_bd;
    adcmp_dev->lower_bd[channel] = lower_bd;
}

int hal_adcmp_wdg_en(struct hal_adcmp_dev *adcmp_dev, u8 channel, u8 enable)
{
    int ret    = 0;
    u8  adc_ch = 0;

    if (adcmp_dev->group)
    {
        adc_ch = HAL_ADCMP_CH_NUM;
    }
    else
    {
        adc_ch = HAL_PMADCMP_CH_NUM;
    }

    if (channel >= adc_ch)
    {
        adcmp_err("adcmp%u channel%u exceed maximum\n", adcmp_dev->group, channel);
        return -HAL_ADCMP_CHANNEL_ERR;
    }

    if (enable)
    {
        if (channel < 16)
            HAL_ADCMP_SET_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_INT_EN_L, BIT0 << channel);
        else
            HAL_ADCMP_SET_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_INT_EN_H, BIT0 << (channel - 16));
    }
    else
    {
        if (channel < 16)
            HAL_ADCMP_CLR_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_INT_EN_L, BIT0 << channel);
        else
            HAL_ADCMP_CLR_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_INT_EN_H, BIT0 << (channel - 16));
    }

    return ret;
}

static void hal_adcmp_dma_config(struct hal_adcmp_dev *adcmp_dev)
{
    if (adcmp_dev->group)
    {
        HAL_ADCMP_SET_WORD(adcmp_dev->piu_base + HAL_ADCMP_REG_DMA_INT_EN, HAL_ADCMP_DMA_INT_EN_BIT);
        HAL_ADCMP_WRITE_WORD(adcmp_dev->piu_base + HAL_ADCMP_REG_MIU_SIZE_L, (adcmp_dev->dma_size) & 0xFFFF);
        HAL_ADCMP_WRITE_WORD(adcmp_dev->piu_base + HAL_ADCMP_REG_MIU_SIZE_H, (adcmp_dev->dma_size >> 16) & 0xFFFF);
        HAL_ADCMP_WRITE_WORD(adcmp_dev->piu_base + HAL_ADCMP_REG_MIU_ADDR_L, (adcmp_dev->dma_addr.miu_addr) & 0xFFFF);
        HAL_ADCMP_WRITE_WORD(adcmp_dev->piu_base + HAL_ADCMP_REG_MIU_ADDR_M,
                             (adcmp_dev->dma_addr.miu_addr >> 16) & 0xFFFF);
        HAL_ADCMP_WRITE_WORD(adcmp_dev->piu_base + HAL_ADCMP_REG_MIU_ADDR_H,
                             (adcmp_dev->dma_addr.miu_addr >> 32) & 0x000F);
    }
    else
    {
        HAL_ADCMP_SET_WORD(adcmp_dev->piu_base + HAL_PMADCMP_REG_DMA_EN, HAL_PMADCMP_DMA_INT_EN_BIT);
        HAL_ADCMP_WRITE_WORD(adcmp_dev->piu_base + HAL_PMADCMP_REG_MIU_SIZE_L, (adcmp_dev->dma_size) & 0xFFFF);
        HAL_ADCMP_WRITE_WORD(adcmp_dev->piu_base + HAL_PMADCMP_REG_MIU_SIZE_H, (adcmp_dev->dma_size >> 16) & 0xFFFF);
        HAL_ADCMP_WRITE_WORD(adcmp_dev->piu_base + HAL_PMADCMP_REG_MIU_ADDR_L, (adcmp_dev->dma_addr.miu_addr) & 0xFFFF);
        HAL_ADCMP_WRITE_WORD(adcmp_dev->piu_base + HAL_PMADCMP_REG_MIU_ADDR_M,
                             (adcmp_dev->dma_addr.miu_addr >> 16) & 0xFFFF);
        HAL_ADCMP_WRITE_WORD(adcmp_dev->piu_base + HAL_PMADCMP_REG_MIU_ADDR_H,
                             (adcmp_dev->dma_addr.miu_addr >> 32) & 0x000F);
    }

    HAL_ADCMP_SET_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_FIQ_MASK, HAL_WDG_SEQ_DONE_INT_BIT);
    HAL_ADCMP_SET_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_FIQ_MASK, HAL_WDG_ONE_CH_INT_BIT);
    HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_INT_EN, HAL_ADCMP_INT_EN_BIT);
}

static void hal_adcmp_regular_seq(struct hal_adcmp_dev *adcmp_dev, u8 index, u8 channel)
{
    if (channel < 16)
    {
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_GPIO_EN_L, BIT0 << channel);
    }
    else
    {
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_GPIO_EN_H, BIT0 << (channel - 16));
    }

    HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->adc_base + HAL_ADCMP_REG_REGU_SEQ_1ST + ((index / 3) << 2),
                              (channel << ((index % 3) * HAL_ADCMP_REGU_LIST_OFFSET)),
                              (0x1F << ((index % 3) * HAL_ADCMP_REGU_LIST_OFFSET)));
}

static void hal_adcmp_inject_seq(struct hal_adcmp_dev *adcmp_dev, u8 index, u8 channel)
{
    if (channel < 16)
    {
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_GPIO_EN_L, BIT0 << channel);
    }
    else
    {
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_GPIO_EN_H, BIT0 << (channel - 16));
    }

    HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->adc_base + HAL_ADCMP_REG_INJ_SEQ_1ST + ((index / 3) << 2),
                              (channel << ((index % 3) * HAL_ADCMP_INJE_LIST_OFFSET)),
                              (0x1F << ((index % 3) * HAL_ADCMP_INJE_LIST_OFFSET)));
}

static void hal_adcmp_seq_len(struct hal_adcmp_dev *adcmp_dev, u8 regu_len, u8 inje_len)
{
    if (regu_len)
        regu_len = regu_len - 1;
    if (inje_len)
        inje_len = inje_len - 1;

    HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->adc_base + HAL_ADCMP_REG_SEQ_LEN, inje_len << HAL_ADCMP_INJE_LEN_OFFSET,
                              HAL_ADCMP_INJE_LEN_MASK);
    HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->adc_base + HAL_ADCMP_REG_SEQ_LEN, regu_len << HAL_ADCMP_REGU_LEN_OFFSET,
                              HAL_ADCMP_REGU_LEN_MASK);
}

u32 hal_adcmp_get_ref_vol(struct hal_adcmp_dev *adcmp_dev, u8 channel)
{
    u32 voltage = 0;

    if (channel < 16)
    {
        voltage = (HAL_ADCMP_READ_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_REF_VOL_L) & (BIT0 << channel))
                      ? HAL_ADCMP_VOL_1P8
                      : HAL_ADCMP_VOL_3P3;
    }
    else
    {
        voltage = (HAL_ADCMP_READ_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_REF_VOL_H) & (BIT0 << (channel - 16)))
                      ? HAL_ADCMP_VOL_1P8
                      : HAL_ADCMP_VOL_3P3;
    }

    if (voltage == HAL_ADCMP_VOL_1P8)
    {
        if (adcmp_dev->group)
        {
            voltage =
                (HAL_ADCMP_READ_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_ANA_TEST) & (HAL_ADCMP_NONPM_ANA_TEST_BIT))
                    ? HAL_ADCMP_VOL_1P8
                    : 0;
        }
        else
        {
            voltage = (HAL_ADCMP_READ_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_ANA_TEST) & (HAL_ADCMP_PM_ANA_TEST_BIT))
                          ? HAL_ADCMP_VOL_1P8
                          : HAL_ADCMP_VOL_1P5;
        }
    }
    else if (adcmp_dev->group && (voltage != HAL_ADCMP_VOL_1P8))
    {
        voltage = 0;
    }

    return voltage;
}

static int hal_adcmp_set_ref_vol(struct hal_adcmp_dev *adcmp_dev, u8 channel, u32 ref_vol)
{
    int ret = 0;

    if (adcmp_dev->group && (ref_vol != HAL_ADCMP_VOL_1P8))
    {
        adcmp_err("adcmp%u reference voltage only support 1800mv\n", adcmp_dev->group);
        return -HAL_ADCMP_REF_VOL_ERR;
    }

    switch (ref_vol)
    {
        case HAL_ADCMP_VOL_1P5:
            HAL_ADCMP_CLR_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_ANA_TEST, HAL_ADCMP_PM_ANA_TEST_BIT);
            if (channel < 16)
            {
                HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->adc_base + HAL_ADCMP_REG_REF_VOL_L, BIT0 << channel,
                                          BIT0 << channel);
            }
            else
            {
                HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->adc_base + HAL_ADCMP_REG_REF_VOL_H, BIT0 << (channel - 16),
                                          BIT0 << (channel - 16));
            }
            break;

        case HAL_ADCMP_VOL_1P8:
            if (adcmp_dev->group)
            {
                /* annalog config */
                HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_ANA_TEST, HAL_ADCMP_NONPM_ANA_TEST_BIT);
                HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_REF_VOL_L, HAL_ADCMP_NONPM_VOL_1P8_BIT);
            }
            else
            {
                HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_ANA_TEST, HAL_ADCMP_PM_ANA_TEST_BIT);
            }
            if (channel < 16)
            {
                HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->adc_base + HAL_ADCMP_REG_REF_VOL_L, BIT0 << channel,
                                          BIT0 << channel);
            }
            else
            {
                HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->adc_base + HAL_ADCMP_REG_REF_VOL_H, BIT0 << (channel - 16),
                                          BIT0 << (channel - 16));
            }
            break;

        case HAL_ADCMP_VOL_3P3:
            HAL_ADCMP_CLR_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_ANA_TEST, HAL_ADCMP_PM_ANA_TEST_BIT);
            if (channel < 16)
            {
                HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->adc_base + HAL_ADCMP_REG_REF_VOL_L, 0, BIT0 << channel);
            }
            else
            {
                HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->adc_base + HAL_ADCMP_REG_REF_VOL_H, 0, BIT0 << (channel - 16));
            }
            break;

        default:
            adcmp_err("adcmp%u reference voltage is not supported\n", adcmp_dev->group);
            return -HAL_ADCMP_REF_VOL_ERR;
    }

    return ret;
}

static void hal_adcmp_regular_swtrig(struct hal_adcmp_dev *adcmp_dev, u16 count)
{
    u16 i = 0;

    if (adcmp_dev->regu_cfg.trig_method)
    {
        /*freerun mode only need to set the trigger source once */
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_TRI_CRTL, HAL_ADCMP_REGU_SW_TRI_BIT);
    }
    else
    {
        /*oneshot mode sw trigger method must be set bit every time before obtaining data*/
        for (i = 0; i < count; i++)
        {
            HAL_ADCMP_DELAY(adcmp_dev->interval_us);
            HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_TRI_CRTL, HAL_ADCMP_REGU_SW_TRI_BIT);
        }
    }
}

static void hal_adcmp_inject_swtrig(struct hal_adcmp_dev *adcmp_dev, u16 count)
{
    u16 i = 0;

    if (adcmp_dev->inje_cfg.trig_method)
    {
        /*freerun mode only need to set the trigger source once */
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_TRI_CRTL, HAL_ADCMP_INJE_SW_TRI_BIT);
    }
    else
    {
        for (i = 0; i < count; i++)
        {
            /*sw trigger method must be set bit every time before obtaining data*/
            HAL_ADCMP_DELAY(adcmp_dev->interval_us);
            HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_TRI_CRTL, HAL_ADCMP_INJE_SW_TRI_BIT);
        }
    }
}

static void hal_adcmp_enable(struct hal_adcmp_dev *adcmp_dev, u8 enable)
{
    if (enable)
    {
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_SAR_EN_BIT);
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_BG_EN, HAL_ADCMP_BG_EN_BIT);
    }
    else
    {
        HAL_ADCMP_CLR_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_BG_EN, HAL_ADCMP_BG_EN_BIT);
        HAL_ADCMP_CLR_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_SAR_EN_BIT);
    }
}

static int hal_adcmp_channel_switch(struct hal_adcmp_dev *adcmp_dev)
{
    u32 flag  = 0;
    u32 times = 0;

    if ((adcmp_dev->regu_cfg.trig_method == 0) && (adcmp_dev->regu_cfg.trig_mode != HAL_ADCMP_FREEERUN))
    {
        hal_adcmp_sw_reset(adcmp_dev, 0);
        hal_adcmp_sw_reset(adcmp_dev, 1);
        adcmp_dev->regu_cfg.triggered = 0;
    }

    hal_adcmp_sample_done_int_clear(adcmp_dev, HAL_ADCMP_TTL_CH);

    /*inject trigger*/
    HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_INJE_STR_BIT);
    if (adcmp_dev->inje_cfg.trig_mode == HAL_ADCMP_SW_TRIGGER)
    {
        HAL_ADCMP_DELAY(adcmp_dev->interval_us);
        hal_adcmp_inject_swtrig(adcmp_dev, adcmp_dev->inje_cfg.seq_len);
    }
    for (times = 0; times < HAL_ADCMP_SAMPLE_TIME_OUT; times++)
    {
        flag = hal_adcmp_sample_done_int_flag(adcmp_dev, HAL_ADCMP_TTL_CH);
        flag = (flag & adcmp_dev->inje_cfg.ch_mask) == adcmp_dev->inje_cfg.ch_mask;
        if (flag)
        {
            break;
        }
        HAL_ADCMP_DELAY(1);
    }
    if (times == HAL_ADCMP_SAMPLE_TIME_OUT)
    {
        adcmp_err("adcmp%u inject channel switch sample time out\n", adcmp_dev->group);
        return -HAL_ADCMP_TRIGGER_ERR;
    }

    /*regular trigger*/
    if (!adcmp_dev->regu_cfg.triggered)
    {
        adcmp_dev->regu_cfg.triggered = 1;
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_REGU_STR_BIT);
    }
    if (adcmp_dev->regu_cfg.trig_mode == HAL_ADCMP_SW_TRIGGER)
    {
        hal_adcmp_regular_swtrig(adcmp_dev, adcmp_dev->regu_cfg.seq_len);
    }
    for (times = 0; times < HAL_ADCMP_SAMPLE_TIME_OUT; times++)
    {
        flag = hal_adcmp_sample_done_int_flag(adcmp_dev, HAL_ADCMP_TTL_CH);
        flag = (flag & adcmp_dev->ch_mask) == adcmp_dev->ch_mask;
        if (flag)
        {
            break;
        }
        HAL_ADCMP_DELAY(1);
    }
    if (times == HAL_ADCMP_SAMPLE_TIME_OUT)
    {
        adcmp_err("adcmp%u regular channel switch sample time out\n", adcmp_dev->group);
        return -HAL_ADCMP_TRIGGER_ERR;
    }

    /*load data*/
    HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_LOAD_EN, HAL_ADCMP_LOAD_EN_BIT);
    HAL_ADCMP_DELAY(1);

    return 0;
}

static int hal_adcmp_trigger_inject(struct hal_adcmp_dev *adcmp_dev, u8 channel)
{
    u32 flag  = 0;
    u32 times = 0;

    hal_adcmp_sample_done_int_clear(adcmp_dev, channel);

    /* inject single mode must be trigger start bit every time before obtaining data.
     * Note that when the trigger source is PWM trigger and trigger method = 0,
     * the interval between each start bit needs to be greater than the PWM period
     * multiplied the number of inject channels.
     */
    HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_INJE_STR_BIT);

    if (adcmp_dev->inje_cfg.trig_mode == HAL_ADCMP_SW_TRIGGER)
    {
        hal_adcmp_inject_swtrig(adcmp_dev, adcmp_dev->inje_cfg.seq_len);
    }

    for (times = 0; times < HAL_ADCMP_SAMPLE_TIME_OUT; times++)
    {
        flag = hal_adcmp_sample_done_int_flag(adcmp_dev, HAL_ADCMP_TTL_CH);
        flag = (flag & adcmp_dev->inje_cfg.ch_mask) == adcmp_dev->inje_cfg.ch_mask;
        if (flag)
        {
            break;
        }
        HAL_ADCMP_DELAY(1);
    }

    if (times == HAL_ADCMP_SAMPLE_TIME_OUT)
    {
        adcmp_err("adcmp%u inject sample time out\n", adcmp_dev->group);
        return -HAL_ADCMP_TRIGGER_ERR;
    }

    /*load data*/
    HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_LOAD_EN, HAL_ADCMP_LOAD_EN_BIT);
    HAL_ADCMP_DELAY(1);

    return 0;
}

static int hal_adcmp_trigger_regular(struct hal_adcmp_dev *adcmp_dev, u8 channel)
{
    u32 flag  = 0;
    u32 times = 0;

    hal_adcmp_sample_done_int_clear(adcmp_dev, channel);

    if (!adcmp_dev->regu_cfg.triggered)
    {
        /*regular continuous mode start bit only needs to be executed once before end bit is set*/
        adcmp_dev->regu_cfg.triggered = 1;
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_REGU_STR_BIT);
    }

    if (adcmp_dev->regu_cfg.trig_mode == HAL_ADCMP_SW_TRIGGER)
    {
        hal_adcmp_regular_swtrig(adcmp_dev, adcmp_dev->regu_cfg.seq_len);
    }

    for (times = 0; times < HAL_ADCMP_SAMPLE_TIME_OUT; times++)
    {
        flag = hal_adcmp_sample_done_int_flag(adcmp_dev, channel);
        if (channel == HAL_ADCMP_TTL_CH)
        {
            flag = (flag & adcmp_dev->regu_cfg.ch_mask) == adcmp_dev->regu_cfg.ch_mask;
        }
        if (flag)
        {
            break;
        }
        HAL_ADCMP_DELAY(1);
    }

    if (times == HAL_ADCMP_SAMPLE_TIME_OUT)
    {
        adcmp_err("adcmp%u regular sample time out\n", adcmp_dev->group);
        return -HAL_ADCMP_TRIGGER_ERR;
    }

    /*load data*/
    HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_LOAD_EN, HAL_ADCMP_LOAD_EN_BIT);
    HAL_ADCMP_DELAY(1);

    return 0;
}

static int hal_adcmp_trigger_load_ch(struct hal_adcmp_dev *adcmp_dev, u8 channel, enum hal_adcmp_ch_type type)
{
    int ret = 0;

    if ((type == HAL_ADCMP_REGULAR_CH) && (adcmp_dev->regu_cfg.enable))
    {
        ret = hal_adcmp_trigger_regular(adcmp_dev, channel);
    }
    else if ((type == HAL_ADCMP_INJECT_CH) && (adcmp_dev->inje_cfg.enable))
    {
        ret = hal_adcmp_trigger_inject(adcmp_dev, channel);
    }
    else
    {
        adcmp_err("adcmp%u must be enabled before obtaining data\n", adcmp_dev->group);
        ret = -HAL_ADCMP_TRIGGER_ERR;
    }

    return ret;
}

static int hal_adcmp_trigger_load_seq(struct hal_adcmp_dev *adcmp_dev)
{
    int ret = 0;

    if (adcmp_dev->group)
    {
        if ((adcmp_dev->inje_cfg.enable) && (adcmp_dev->regu_cfg.enable))
        {
            adcmp_err("adcmp%u does not support enabling both inject and regular sequence at the same time\n",
                      adcmp_dev->group);
            return -HAL_ADCMP_TRIGGER_ERR;
        }
    }

    if ((!adcmp_dev->inje_cfg.enable) && (adcmp_dev->regu_cfg.enable))
    {
        ret = hal_adcmp_trigger_regular(adcmp_dev, HAL_ADCMP_TTL_CH);
    }
    else if ((adcmp_dev->inje_cfg.enable) && (!adcmp_dev->regu_cfg.enable))
    {
        ret = hal_adcmp_trigger_inject(adcmp_dev, HAL_ADCMP_TTL_CH);
    }
    else if ((adcmp_dev->inje_cfg.enable) && (adcmp_dev->regu_cfg.enable))
    {
        ret = hal_adcmp_channel_switch(adcmp_dev);
    }
    else
    {
        adcmp_err("adcmp%u must be enabled before obtaining data\n", adcmp_dev->group);
        ret = -HAL_ADCMP_TRIGGER_ERR;
    }

    return ret;
}

static s16 hal_adcmp_trim_offset(struct hal_adcmp_dev *adcmp_dev, u8 channel, u16 reg_data)
{
    u16 ofs_opr    = 0;
    u16 ofs_val    = 0;
    s16 reg_offset = 0;

    if (adcmp_dev->group)
    {
        ofs_opr = adcmp_dev->ofs_opr;
        ofs_val = adcmp_dev->ofs_val;
    }
    else if (channel < 14)
    {
        ofs_opr = adcmp_dev->ofs_opr;
        ofs_val = adcmp_dev->ofs_val;
    }
    else
    {
        ofs_opr = adcmp_dev->ofs2_opr;
        ofs_val = adcmp_dev->ofs2_val;
    }

    if (ofs_opr)
        reg_offset = reg_data + ofs_val;
    else
        reg_offset = reg_data - ofs_val;

    if (reg_offset < 0)
        reg_offset = 0;
    else if (reg_offset > 0xFFF)
        reg_offset = 0xFFF;

    return reg_offset;
}

static s16 hal_adcmp_vbg_offset(struct hal_adcmp_dev *adcmp_dev, u16 reg_data)
{
    u8  operand    = 0;
    u16 opt_value  = 0;
    s16 reg_offset = 0;

    opt_value = HAL_ADCMP_READ_WORD(adcmp_dev->opt_base + (0x56 << 2));
    operand   = (opt_value & BIT7) >> 7;

    if (operand)
        reg_offset = reg_data - ((opt_value & 0x1F00) >> 8);
    else
        reg_offset = reg_data + ((opt_value & 0x1F00) >> 8);

    if (reg_offset < 0)
        reg_offset = 0;
    else if (reg_offset > 0xFFF)
        reg_offset = 0xFFF;

    return reg_offset;
}

static u16 hal_adcmp_restore(struct hal_adcmp_dev *adcmp_dev, u8 channel, u16 reg_data)
{
    u32 adc_restore = 0;

    adc_restore =
        reg_data * (adcmp_dev->inter_res[channel] + adcmp_dev->exter_res[channel]) / adcmp_dev->inter_res[channel];
    adc_restore = (adc_restore >= 0xFFF) ? 0xFFF : adc_restore;

    return (u16)adc_restore;
}

static u16 hal_adcmp_fifo_data_handing(struct hal_adcmp_dev *adcmp_dev, u8 channel)
{
    u32 ref_vol     = 0;
    u16 adc_data    = 0;
    u16 adc_reg_val = 0;

    if (channel < 16)
    {
        ref_vol = HAL_ADCMP_READ_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_REF_VOL_L) & (BIT0 << channel);
    }
    else
    {
        ref_vol = HAL_ADCMP_READ_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_REF_VOL_H) & (BIT0 << (channel - 16));
    }

    adc_reg_val = HAL_ADCMP_READ_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_ADC_DATA + (channel << 2));

    /* when the offset register width is insufficient, special processing is performed on the adc data */
    if (adcmp_dev->group && adcmp_dev->ft_width)
    {
        adc_reg_val = (u16)hal_adcmp_vbg_offset(adcmp_dev, adc_reg_val);
    }

    /* when the 1.5M adc data is less than 1024, remove the tirm offset*/
    if (!adcmp_dev->group && adc_reg_val < 1024)
    {
        adc_reg_val = (u16)hal_adcmp_trim_offset(adcmp_dev, channel, adc_reg_val);
    }

    if ((ref_vol) || (!adcmp_dev->inter_res[channel]))
    {
        /* ADC data with non-3.3V reference voltage does not require special processing */
        adc_data = (adc_reg_val >= 0xFFF) ? 0xFFF : adc_reg_val;
    }
    else
    {
        /*
         * if the reference voltage is 3.3V, it will be affected by external resistance
         * and data needs to be restored.
         */
        adc_data = hal_adcmp_restore(adcmp_dev, channel, adc_reg_val);
    }

    return adc_data;
}

u32 hal_adcmp_wdg_data_check(struct hal_adcmp_dev *adcmp_dev)
{
    u32 value = 0;

    value = HAL_ADCMP_READ_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_DAT_FAIL_H) << 16
            | HAL_ADCMP_READ_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_DAT_FAIL_L);

    value = value & adcmp_dev->ch_mask;

    return value;
}

enum hal_adcmp_int_type hal_adcmp_int_status(struct hal_adcmp_dev *adcmp_dev)
{
    u8 status = 0;

    status = HAL_ADCMP_READ_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_FIQ_STA);

    if (status & HAL_WDG_INT_BIT)
        return HAL_ADCMP_WDG_INT;

    if (status & HAL_WDG_DMA_DONE_INT_BIT)
        return HAL_ADCMP_DMA_INT;

    return HAL_ADCMP_NO_INT;
}

void hal_adcmp_int_clear(struct hal_adcmp_dev *adcmp_dev, enum hal_adcmp_int_type type)
{
    switch (type)
    {
        case HAL_ADCMP_WDG_INT:
            HAL_ADCMP_SET_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_FIQ_CLR, HAL_WDG_INT_BIT);
            HAL_ADCMP_CLR_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_FIQ_CLR, HAL_WDG_INT_BIT);
            break;
        case HAL_ADCMP_DMA_INT:
            HAL_ADCMP_SET_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_FIQ_CLR, HAL_WDG_DMA_DONE_INT_BIT);
            HAL_ADCMP_CLR_WORD(adcmp_dev->wdg_base + HAL_WDG_REG_FIQ_CLR, HAL_WDG_DMA_DONE_INT_BIT);
            break;
        case HAL_ADCMP_NO_INT:
            break;
        default:
            break;
    }
}

void hal_adcmp_sw_reset(struct hal_adcmp_dev *adcmp_dev, u8 reset)
{
    if (reset)
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_SW_RESET, HAL_ADCMP_SW_RESET_BIT);
    else
        HAL_ADCMP_CLR_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_SW_RESET, HAL_ADCMP_SW_RESET_BIT);
}

int hal_adcmp_regular_dma_trigger(struct hal_adcmp_dev *adcmp_dev, u8 enable)
{
    u32 flag  = 0;
    u32 times = 0;

    if (enable)
    {
        if (adcmp_dev->inje_cfg.enable)
        {
            for (times = 0; times < HAL_ADCMP_SAMPLE_TIME_OUT; times++)
            {
                flag = hal_adcmp_sample_done_int_flag(adcmp_dev, HAL_ADCMP_TTL_CH);
                flag = (flag & adcmp_dev->inje_cfg.ch_mask) == adcmp_dev->inje_cfg.ch_mask;
                if (flag)
                    break;
                HAL_ADCMP_DELAY(1);
            }
            if (times == HAL_ADCMP_SAMPLE_TIME_OUT)
            {
                adcmp_err("adcmp%u inject dma sample time out\n", adcmp_dev->group);
                return -HAL_ADCMP_TRIGGER_ERR;
            }

            adcmp_dev->regu_cfg.triggered = 1;
            HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_REGU_STR_BIT);
            if (adcmp_dev->regu_cfg.trig_mode == HAL_ADCMP_SW_TRIGGER)
            {
                hal_adcmp_regular_swtrig(adcmp_dev, (adcmp_dev->dma_size / 2 - adcmp_dev->inje_cfg.seq_len));
            }
        }
        else
        {
            adcmp_dev->regu_cfg.triggered = 1;
            HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_REGU_STR_BIT);
            if (adcmp_dev->regu_cfg.trig_mode == HAL_ADCMP_SW_TRIGGER)
            {
                hal_adcmp_regular_swtrig(adcmp_dev, (adcmp_dev->dma_size / 2));
            }
        }
    }
    else
    {
        adcmp_dev->regu_cfg.triggered = 0;
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_REGU_END_BIT);
    }

    return 0;
}

int hal_adcmp_inject_dma_trigger(struct hal_adcmp_dev *adcmp_dev, u8 enable)
{
    u8  i     = 0;
    u32 flag  = 0;
    u32 times = 0;
    u32 count = 0;

    if (enable)
    {
        if (!adcmp_dev->regu_cfg.enable)
        {
            count = ((adcmp_dev->dma_size / 2) / adcmp_dev->inje_cfg.seq_len) + 1;
            for (i = 0; i < count; i++)
            {
                HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_INJE_STR_BIT);
                if (adcmp_dev->inje_cfg.trig_mode == HAL_ADCMP_SW_TRIGGER)
                {
                    hal_adcmp_inject_swtrig(adcmp_dev, adcmp_dev->inje_cfg.seq_len);
                }
                for (times = 0; times < HAL_ADCMP_SAMPLE_TIME_OUT; times++)
                {
                    flag = hal_adcmp_sample_done_int_flag(adcmp_dev, HAL_ADCMP_TTL_CH);
                    flag = (flag & adcmp_dev->inje_cfg.ch_mask) == adcmp_dev->inje_cfg.ch_mask;
                    if (flag)
                    {
                        hal_adcmp_sample_done_int_clear(adcmp_dev, HAL_ADCMP_TTL_CH);
                        break;
                    }
                    HAL_ADCMP_DELAY(1);
                }
                if (times == HAL_ADCMP_SAMPLE_TIME_OUT)
                {
                    adcmp_err("adcmp%u inject dma sample time out\n", adcmp_dev->group);
                    return -HAL_ADCMP_TRIGGER_ERR;
                }
            }
        }
        else
        {
            /*
             * when both regular and inject sequences are sampled using DMA mode,
             * the channel of the inject sequence is sampled only once.
             */
            HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_INJE_STR_BIT);
            if (adcmp_dev->inje_cfg.trig_mode == HAL_ADCMP_SW_TRIGGER)
            {
                hal_adcmp_inject_swtrig(adcmp_dev, adcmp_dev->inje_cfg.seq_len);
            }
        }
    }
    else
    {
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_INJE_END_BIT);
    }

    return 0;
}

void hal_adcmp_dma_en(struct hal_adcmp_dev *adcmp_dev, u8 enable)
{
    if (adcmp_dev->group)
    {
        HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->piu_base + HAL_ADCMP_REG_DMA_EN, enable << HAL_ADCMP_SW_RST_OFFSET,
                                  HAL_ADCMP_SW_RST_BIT);
        HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->piu_base + HAL_ADCMP_REG_DMA_EN, enable << HAL_ADCMP_DMA_EN_OFFSET,
                                  HAL_ADCMP_DMA_EN_BIT);
    }
    else
    {
        HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->piu_base + HAL_PMADCMP_REG_DMA_EN, enable << HAL_PMADCMP_SW_RST_OFFSET,
                                  HAL_PMADCMP_SW_RST_BIT);
        HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->piu_base + HAL_PMADCMP_REG_DMA_EN, enable << HAL_PMADCMP_DMA_EN_OFFSET,
                                  HAL_PMADCMP_DMA_EN_BIT);
    }
}

int hal_adcmp_dma_sample_enable(struct hal_adcmp_dev *adcmp_dev, u8 enable)
{
    int ret = 0;

    if (adcmp_dev->group)
    {
        if ((adcmp_dev->inje_cfg.enable) && (adcmp_dev->regu_cfg.enable))
        {
            adcmp_err("adcmp%u does not support enabling both inject and regular sequence at the same time\n",
                      adcmp_dev->group);
            return -HAL_ADCMP_TRIGGER_ERR;
        }
    }

    hal_adcmp_sw_reset(adcmp_dev, 0);
    hal_adcmp_sw_reset(adcmp_dev, 1);
    adcmp_dev->regu_cfg.triggered = 0;
    hal_adcmp_dma_en(adcmp_dev, enable);

    if (enable)
    {
        ret = hal_adcmp_inject_dma_trigger(adcmp_dev, adcmp_dev->inje_cfg.enable);
        if (ret)
        {
            adcmp_err("adcmp%u inject dma trigger fail\n", adcmp_dev->group);
            return ret;
        }

        ret = hal_adcmp_regular_dma_trigger(adcmp_dev, adcmp_dev->regu_cfg.enable);
        if (ret)
        {
            adcmp_err("adcmp%u regular dma trigger fail\n", adcmp_dev->group);
            return ret;
        }
    }

    return 0;
}

void hal_adcmp_dma_data_handing(struct hal_adcmp_dev *adcmp_dev)
{
    HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_LOAD_EN, HAL_ADCMP_LOAD_EN_BIT);
    HAL_ADCMP_CACHE_INVALIDATE(adcmp_dev->dma_addr.virt_addr, hal_adcmp_cache_line_size_align(adcmp_dev->dma_size));
    memcpy(adcmp_dev->dma_data, adcmp_dev->dma_addr.virt_addr, adcmp_dev->dma_size);
}

int hal_adcmp_direct_read_ch(struct hal_adcmp_dev *adcmp_dev, u8 channel, u16 *adc_data)
{
    enum hal_adcmp_ch_type type = 0;

    type = hal_adcmp_chan_check(adcmp_dev, channel);
    if (type != HAL_ADCMP_REGULAR_CH)
    {
        adcmp_err("channel outside the regular sequence is not supported\n");
        return -HAL_ADCMP_CHANNEL_ERR;
    }

    if ((!adcmp_dev->regu_cfg.triggered) || (!adcmp_dev->regu_cfg.enable))
    {
        adcmp_err("regular sample must be enabled and triggered\n");
        return -HAL_ADCMP_TRIGGER_ERR;
    }

    if ((adcmp_dev->regu_cfg.trig_mode == HAL_ADCMP_SW_TRIGGER)
        || (adcmp_dev->regu_cfg.trig_mode == HAL_ADCMP_EXT_TRIGGER))
    {
        adcmp_err("sw trigger and ext trigger are not supported\n");
        return -HAL_ADCMP_TRIGGER_ERR;
    }

    HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_LOAD_EN, HAL_ADCMP_LOAD_EN_BIT);
    HAL_ADCMP_DELAY(1);

    *adc_data = hal_adcmp_fifo_data_handing(adcmp_dev, channel);

    return 0;
}

int hal_adcmp_direct_read_seq(struct hal_adcmp_dev *adcmp_dev, u8 linear_map, u16 *adc_data)
{
    u8 i      = 0;
    u8 ch_idx = 0;

    if ((!adcmp_dev->regu_cfg.triggered) || (!adcmp_dev->regu_cfg.enable))
    {
        adcmp_err("regular sample must be enabled and triggered\n");
        return -HAL_ADCMP_TRIGGER_ERR;
    }

    if ((adcmp_dev->regu_cfg.trig_mode == HAL_ADCMP_SW_TRIGGER)
        || (adcmp_dev->regu_cfg.trig_mode == HAL_ADCMP_EXT_TRIGGER))
    {
        adcmp_err("sw trigger and ext trigger are not supported\n");
        return -HAL_ADCMP_TRIGGER_ERR;
    }

    HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_LOAD_EN, HAL_ADCMP_LOAD_EN_BIT);
    HAL_ADCMP_DELAY(1);

    for (i = 0; i < adcmp_dev->regu_cfg.seq_len; i++)
    {
        ch_idx = adcmp_dev->regu_cfg.ch_list[i];
        if (linear_map)
        {
            adc_data[ch_idx] = hal_adcmp_fifo_data_handing(adcmp_dev, ch_idx);
        }
        else
        {
            adc_data[i] = hal_adcmp_fifo_data_handing(adcmp_dev, ch_idx);
        }
    }

    return 0;
}

int hal_adcmp_channel_data(struct hal_adcmp_dev *adcmp_dev, u8 channel, u16 *adc_data)
{
    int                    ret  = 0;
    enum hal_adcmp_ch_type type = 0;

    type = hal_adcmp_chan_check(adcmp_dev, channel);
    if (type == HAL_ADCMP_ERROR_CH)
    {
        return -HAL_ADCMP_CHANNEL_ERR;
    }

    ret = hal_adcmp_trigger_load_ch(adcmp_dev, channel, type);
    if (ret)
    {
        return ret;
    }

    *adc_data = hal_adcmp_fifo_data_handing(adcmp_dev, channel);

    return 0;
}

int hal_adcmp_sequence_data(struct hal_adcmp_dev *adcmp_dev, u8 linear_map, u16 *adc_data)
{
    u8  i      = 0;
    u8  j      = 0;
    int ret    = 0;
    u8  ch_idx = 0;

    ret = hal_adcmp_trigger_load_seq(adcmp_dev);
    if (ret)
    {
        return ret;
    }

    if (adcmp_dev->regu_cfg.enable && adcmp_dev->inje_cfg.enable)
    {
        for (i = 0; i < adcmp_dev->inje_cfg.seq_len; i++)
        {
            ch_idx = adcmp_dev->inje_cfg.ch_list[i];
            if (linear_map)
            {
                adc_data[ch_idx] = hal_adcmp_fifo_data_handing(adcmp_dev, ch_idx);
            }
            else
            {
                adc_data[i] = hal_adcmp_fifo_data_handing(adcmp_dev, ch_idx);
            }
        }

        for (j = 0; j < adcmp_dev->regu_cfg.seq_len; j++)
        {
            ch_idx = adcmp_dev->regu_cfg.ch_list[j];
            if (linear_map)
            {
                adc_data[ch_idx] = hal_adcmp_fifo_data_handing(adcmp_dev, ch_idx);
            }
            else
            {
                adc_data[i + j] = hal_adcmp_fifo_data_handing(adcmp_dev, ch_idx);
            }
        }
    }
    else if (adcmp_dev->regu_cfg.enable && !adcmp_dev->inje_cfg.enable)
    {
        for (i = 0; i < adcmp_dev->regu_cfg.seq_len; i++)
        {
            ch_idx = adcmp_dev->regu_cfg.ch_list[i];
            if (linear_map)
            {
                adc_data[ch_idx] = hal_adcmp_fifo_data_handing(adcmp_dev, ch_idx);
            }
            else
            {
                adc_data[i] = hal_adcmp_fifo_data_handing(adcmp_dev, ch_idx);
            }
        }
    }
    else if (!adcmp_dev->regu_cfg.enable && adcmp_dev->inje_cfg.enable)
    {
        for (i = 0; i < adcmp_dev->inje_cfg.seq_len; i++)
        {
            ch_idx = adcmp_dev->inje_cfg.ch_list[i];
            if (linear_map)
            {
                adc_data[ch_idx] = hal_adcmp_fifo_data_handing(adcmp_dev, ch_idx);
            }
            else
            {
                adc_data[i] = hal_adcmp_fifo_data_handing(adcmp_dev, ch_idx);
            }
        }
    }

    return 0;
}

#ifdef CONFIG_SSTAR_ADCMP_FILTER

void hal_adcmp_bubble_sort(u16 *data, int size)
{
    u8  i    = 0;
    u8  j    = 0;
    u16 temp = 0;

    for (i = 0; i < size - 1; i++)
    {
        for (j = 0; j < size - 1 - i; j++)
        {
            if (data[j] > data[j + 1])
            {
                temp        = data[j];
                data[j]     = data[j + 1];
                data[j + 1] = temp;
            }
        }
    }
}

int hal_adcmp_channel_data_filter(struct hal_adcmp_dev *adcmp_dev, u8 channel, u16 *adc_data)
{
    u8  i                                 = 0;
    int ret                               = 0;
    u16 adc_temp                          = 0;
    u16 adc_sample[HAL_ADCMP_FILTER_SIZE] = {0};

    for (i = 0; i < HAL_ADCMP_FILTER_SIZE; i++)
    {
        ret = hal_adcmp_channel_data(adcmp_dev, channel, &adc_temp);
        if (ret)
            return ret;
        adc_sample[i] = adc_temp;
    }

    hal_adcmp_bubble_sort(adc_sample, HAL_ADCMP_FILTER_SIZE);
    *adc_data = adc_sample[HAL_ADCMP_FILTER_SIZE / 2];

    return 0;
}

int hal_adcmp_sequence_data_filter(struct hal_adcmp_dev *adcmp_dev, u8 linear_map, u16 *adc_data)
{
    u8  i                                                   = 0;
    u8  j                                                   = 0;
    int ret                                                 = 0;
    u16 data_len                                            = 0;
    u16 adc_temp[HAL_ADCMP_FILTER_SIZE]                     = {0};
    u16 adc_sample[HAL_ADCMP_FILTER_SIZE][HAL_ADCMP_TTL_CH] = {0};

    data_len = adcmp_dev->inje_cfg.seq_len + adcmp_dev->regu_cfg.seq_len;
    for (i = 0; i < HAL_ADCMP_FILTER_SIZE; i++)
    {
        ret = hal_adcmp_sequence_data(adcmp_dev, linear_map, adc_sample[i]);
        if (ret)
            return ret;
    }

    for (i = 0; i < HAL_ADCMP_TTL_CH; i++)
    {
        for (j = 0; j < HAL_ADCMP_FILTER_SIZE; j++)
        {
            adc_temp[j] = adc_sample[j][i];
        }
        hal_adcmp_bubble_sort(adc_temp, HAL_ADCMP_FILTER_SIZE);
        if (i < data_len)
        {
            adc_data[i] = adc_temp[HAL_ADCMP_FILTER_SIZE / 2];
        }
    }

    return 0;
}

#endif

int hal_adcmp_inject_trig_delay(struct hal_adcmp_dev *adcmp_dev, u32 p_delay, u32 n_delay)
{
    if (!adcmp_dev->inje_cfg.seq_len)
    {
        adcmp_err("adcmp%u trigger delay sample must use inject mode\n", adcmp_dev->group);
        return -HAL_ADCMP_TRIG_DELAY_ERR;
    }

    HAL_ADCMP_WRITE_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_P_DELAY_L, p_delay & 0xFFFF);
    HAL_ADCMP_WRITE_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_P_DELAY_H, (p_delay >> 16) & 0x3);
    HAL_ADCMP_WRITE_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_N_DELAY_L, n_delay);
    HAL_ADCMP_WRITE_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_N_DELAY_H, (n_delay >> 16) & 0x3);
    adcmp_dev->inje_cfg.p_delay = p_delay;
    adcmp_dev->inje_cfg.n_delay = n_delay;

    return 0;
}

void hal_adcmp_regular_enable(struct hal_adcmp_dev *adcmp_dev, u8 enable)
{
    adcmp_dev->regu_cfg.enable = enable;
    if (adcmp_dev->dma_en)
    {
        return;
    }

    if (enable)
    {
        adcmp_dev->regu_cfg.triggered = 1;
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_REGU_STR_BIT);
    }
    else
    {
        adcmp_dev->regu_cfg.triggered = 0;
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_REGU_END_BIT);
    }
}

void hal_adcmp_inject_enable(struct hal_adcmp_dev *adcmp_dev, u8 enable)
{
    adcmp_dev->inje_cfg.enable = enable;
    if (adcmp_dev->dma_en)
    {
        return;
    }

    if (enable)
    {
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_INJE_STR_BIT);
    }
    else
    {
        HAL_ADCMP_SET_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, HAL_ADCMP_INJE_END_BIT);
    }
}

u8 hal_adcmp_get_regular_mode(struct hal_adcmp_dev *adcmp_dev)
{
    u8 value = 0;

    value = HAL_ADCMP_READ_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_TRI_CRTL);
    value &= HAL_ADCMP_REGU_TRIG_SEL_MASK;

    return value;
}

int hal_adcmp_regular_trig_mode(struct hal_adcmp_dev *adcmp_dev, enum hal_adcmp_trig_mode mode)
{
    if (mode >= HAL_ADCMP_NO_SUPPORT)
    {
        adcmp_err("out of adcmp%u regular trigger mode support range\n", adcmp_dev->group);
        return -HAL_ADCMP_REGU_MODE_ERR;
    }

    if (adcmp_dev->group && (mode <= HAL_ADCMP_N5_RISE_EDGE))
    {
        adcmp_err("adcmp%u trigger mode do not support pwm out p/n trigger\n", adcmp_dev->group);
        return -HAL_ADCMP_REGU_MODE_ERR;
    }

    HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->adc_base + HAL_ADCMP_REG_TRI_CRTL, (mode << HAL_ADCMP_REGU_TRI_SEL),
                              HAL_ADCMP_REGU_TRIG_SEL_MASK);

    hal_adcmp_sw_reset(adcmp_dev, 0);
    hal_adcmp_sw_reset(adcmp_dev, 1);
    adcmp_dev->regu_cfg.triggered = 0;
    adcmp_dev->interval_us        = (1000000UL / (adcmp_dev->clk_rate / 16) + 1)
                             + (1000000UL / (adcmp_dev->clk_rate / 4) + 1) * (adcmp_dev->regu_cfg.sample_time & 0x1FF);
    adcmp_dev->regu_cfg.trig_mode = mode;

    return 0;
}

u8 hal_adcmp_get_inject_mode(struct hal_adcmp_dev *adcmp_dev)
{
    u16 value = 0;

    value = HAL_ADCMP_READ_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_TRI_CRTL);
    value = (value & HAL_ADCMP_INJE_TRIG_SEL_MASK) >> HAL_ADCMP_INJE_TRI_SEL;

    return value;
}

int hal_adcmp_inject_trig_mode(struct hal_adcmp_dev *adcmp_dev, enum hal_adcmp_trig_mode mode)
{
    if (mode >= HAL_ADCMP_FREEERUN)
    {
        adcmp_err("out of adcmp%u inject trigger mode support range\n", adcmp_dev->group);
        return -HAL_ADCMP_INJE_MODE_ERR;
    }

    if (adcmp_dev->group && (mode <= HAL_ADCMP_N5_RISE_EDGE))
    {
        adcmp_err("adcmp%u trigger mode do not support pwm out p/n trigger\n", adcmp_dev->group);
        return -HAL_ADCMP_REGU_MODE_ERR;
    }

    HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->adc_base + HAL_ADCMP_REG_TRI_CRTL, (mode << HAL_ADCMP_INJE_TRI_SEL),
                              HAL_ADCMP_INJE_TRIG_SEL_MASK);

    hal_adcmp_sw_reset(adcmp_dev, 0);
    hal_adcmp_sw_reset(adcmp_dev, 1);
    adcmp_dev->regu_cfg.triggered = 0;
    adcmp_dev->inje_cfg.trig_mode = mode;

    return 0;
}

int hal_adcmp_freerun(struct hal_adcmp_dev *adcmp_dev, u8 avg_cnt, u16 sample_time)
{
    if (!adcmp_dev->regu_cfg.seq_len)
    {
        adcmp_err("adcmp%u freerun sample must use regular mode\n", adcmp_dev->group);
        return -HAL_ADCMP_FREERUN_ERR;
    }
    else if (sample_time > 0x1FF)
    {
        adcmp_err("adcmp%u freerun sample time maximum is 0x1FF\n", adcmp_dev->group);
    }

    if (sample_time && adcmp_dev->regu_cfg.trig_method)
    {
        adcmp_err("adcmp%u freerun sample time must use conversion method\n", adcmp_dev->group);
        return -HAL_ADCMP_FREERUN_ERR;
    }

    HAL_ADCMP_WRITE_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_ONESHOT_PRD, (sample_time & 0x1FF));
    HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->adc_base + HAL_ADCMP_REG_AVG_CNT, (avg_cnt << HAL_ADCMP_AVG_CNT_OFFSET),
                              HAL_ADCMP_AVG_CNT_MASK);
    adcmp_dev->regu_cfg.avg_cnt     = avg_cnt;
    adcmp_dev->regu_cfg.sample_time = sample_time;

    hal_adcmp_regular_trig_mode(adcmp_dev, HAL_ADCMP_FREEERUN);

    return 0;
}

void hal_adcmp_analog_disable(struct hal_adcmp_dev *adcmp_dev)
{
    u8 i = 0;

    if (!adcmp_dev->group)
    {
        return;
    }

    for (i = 0; i < HAL_ADCMP_INJE_CH; i++)
    {
        hal_adcmp_inject_seq(adcmp_dev, i, HAL_ADCMP_INVALID_CHAN);
    }
    for (i = 0; i < HAL_ADCMP_REGU_CH; i++)
    {
        hal_adcmp_regular_seq(adcmp_dev, i, HAL_ADCMP_INVALID_CHAN);
    }
    HAL_ADCMP_DELAY(1);

    HAL_ADCMP_WRITE_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, 0x1);
    HAL_ADCMP_DELAY(1);
    HAL_ADCMP_WRITE_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_CTRL, 0x0);

    HAL_ADCMP_WRITE_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_ANA_TEST, 0x0);
    HAL_ADCMP_WRITE_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_GPIO_EN_L, 0x0);
    HAL_ADCMP_WRITE_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_GPIO_EN_H, 0x0);
    HAL_ADCMP_WRITE_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_SW_RESET, 0x1);
    HAL_ADCMP_WRITE_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_TRIM, 0x0);
}

int hal_adcmp_init(struct hal_adcmp_dev *adcmp_dev)
{
    u8  i           = 0;
    int ret         = 0;
    u8  adc_ch      = 0;
    u8  ch_idx      = 0;
    u16 ofs_opr     = 0;
    u16 ofs_val     = 0;
    u16 ofs2_opr    = 0;
    u16 ofs2_val    = 0;
    u16 trim_sel    = 0;
    u16 trim_gain   = 0;
    u16 trim_offset = 0;

    adcmp_dev->adc_base = adcmp_dev->bank_base[0];
    adcmp_dev->wdg_base = adcmp_dev->bank_base[1];
    adcmp_dev->piu_base = adcmp_dev->bank_base[2];
    adcmp_dev->opt_base = adcmp_dev->bank_base[3];
    adcmp_dev->mix_base = adcmp_dev->bank_base[4];

    adcmp_dev->interval_us = 1000000UL / (adcmp_dev->clk_rate / 16) + 1;

    if (adcmp_dev->group)
    {
        adc_ch = HAL_ADCMP_CH_NUM;

        /* nonpm adcmp does not support pwm out p/n trigger */
        if (adcmp_dev->regu_cfg.trig_mode < HAL_ADCMP_SW_TRIGGER)
            adcmp_dev->regu_cfg.trig_mode = HAL_ADCMP_FREEERUN;
        if (adcmp_dev->inje_cfg.trig_mode < HAL_ADCMP_SW_TRIGGER)
            adcmp_dev->inje_cfg.trig_mode = HAL_ADCMP_EXT_TRIGGER;

        /* nonpm adcmp need check offset register bit width */
        adcmp_dev->ft_width = HAL_ADCMP_READ_WORD(adcmp_dev->mix_base + (0x36 << 2)) & BIT0;

        /* nonpm adcmp does not support 3.3V reference voltage, no need to calculate internal resistance*/
        memset(adcmp_dev->inter_res, 0, sizeof(adcmp_dev->inter_res));
    }
    else
    {
        adc_ch = HAL_PMADCMP_CH_NUM;

        /* pm adcmp support 3.3V reference voltage, need to calculate internal resistance */
        for (i = 0; i < adc_ch; i++)
        {
            if (i < HAL_ADCMP_PMPAD_INX)
            {
                adcmp_dev->inter_res[i] =
                    (HAL_ADCMP_READ_WORD(adcmp_dev->opt_base + HAL_ADCMP_REG_OTP_R1) & HAL_ADCMP_OTP_R1_MASK_0)
                    >> HAL_ADCMP_OTP_R1_SHIFT_0;
            }
            else
            {
                adcmp_dev->inter_res[i] =
                    ((HAL_ADCMP_READ_WORD(adcmp_dev->opt_base + HAL_ADCMP_REG_OTP_R1) & HAL_ADCMP_OTP_R1_MASK_1)
                     >> HAL_ADCMP_OTP_R1_SHIFT_1)
                    | ((HAL_ADCMP_READ_WORD(adcmp_dev->opt_base + HAL_ADCMP_REG_OTP_R2) & HAL_ADCMP_OTP_R2_MASK)
                       << HAL_ADCMP_OTP_R2_SHIFT);
            }
        }

        /* pm adcmp determines whether 1.8V mode trim is supported, 0:trim 3.3V, 1:trim 3.3V & 1.8V */
        trim_sel = HAL_ADCMP_READ_WORD(adcmp_dev->mix_base + (0x57 << 2)) & BIT2;
        if (trim_sel && (adcmp_dev->ref_vol[0] == HAL_ADCMP_VOL_1P8))
        {
            trim_gain = HAL_ADCMP_READ_WORD(adcmp_dev->opt_base + HAL_ADCMP_REG_OTP_1P8) & HAL_ADCMP_OTP_1P8_TRIM_MASK;
            trim_offset =
                (HAL_ADCMP_READ_WORD(adcmp_dev->opt_base + HAL_ADCMP_REG_OTP_1P8) & HAL_ADCMP_OTP_1P8_OFT_MASK)
                >> HAL_ADCMP_OTP_1P8_SHIFT;
            HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->adc_base + HAL_ADCMP_REG_TRIM, trim_gain << HAL_ADCMP_TRIM_SHIFT,
                                      HAL_ADCMP_TRIM_MASK);
            HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->adc_base + HAL_ADCMP_REG_ADC_OFFSET,
                                      trim_offset << HAL_ADCMP_OFFSET_OPR_SHIFT, HAL_ADCMP_OFFSET_MASK);
            HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->adc_base + HAL_ADCMP_REG_ADC_OFFSET2,
                                      trim_offset << HAL_ADCMP_OFFSET2_OPR_SHIFT, HAL_ADCMP_OFFSET2_MASK);
        }
    }

    adcmp_dev->inje_cfg.conver_mode = HAL_ADCMP_SINGLE_CONVER;
    adcmp_dev->regu_cfg.conver_mode = HAL_ADCMP_CONTIN_CONVER;
    if (adcmp_dev->inje_cfg.trig_method || adcmp_dev->regu_cfg.trig_method)
    {
        if (hal_adcmp_chip_revision())
        {
            HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->wdg_base + HAL_WDG_REG_DATA_SIG, 0x1, HAL_WDG_DATA_SIG_BIT);
        }
        else
        {
            adcmp_err("adcmp%u trigger method is not supported\n", adcmp_dev->group);
            return -HAL_ADCMP_TRIG_METHOD_ERR;
        }
    }

    ofs_opr = (HAL_ADCMP_READ_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_ADC_OFFSET) & HAL_ADCMP_OFFSET_OPR_BIT) ? 1 : 0;
    ofs2_opr =
        (HAL_ADCMP_READ_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_ADC_OFFSET2) & HAL_ADCMP_OFFSET2_OPR_BIT) ? 1 : 0;
    ofs_val = (HAL_ADCMP_READ_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_ADC_OFFSET) & HAL_ADCMP_OFFSET_CALIBRA_MASK)
              >> HAL_ADCMP_OFFSET_CALIBRA_SHIFT;
    ofs2_val = (HAL_ADCMP_READ_WORD(adcmp_dev->adc_base + HAL_ADCMP_REG_ADC_OFFSET2) & HAL_ADCMP_OFFSET2_CALIBRA_MASK)
               >> HAL_ADCMP_OFFSET2_CALIBRA_SHIFT;
    adcmp_dev->ofs_opr  = ofs_opr;
    adcmp_dev->ofs_val  = ofs_val;
    adcmp_dev->ofs2_opr = ofs2_opr;
    adcmp_dev->ofs2_val = ofs2_val;
    /* prevent data overflow caused by inconsistent offset operators */
    if (ofs_opr != ofs2_opr)
    {
        HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->adc_base + HAL_ADCMP_REG_ADC_OFFSET2,
                                  ofs_opr << HAL_ADCMP_OFFSET2_OPR_SHIFT, HAL_ADCMP_OFFSET2_OPR_BIT);
        HAL_ADCMP_WRITE_WORD_MASK(adcmp_dev->adc_base + HAL_ADCMP_REG_ADC_OFFSET2,
                                  ofs_val << HAL_ADCMP_OFFSET2_CALIBRA_SHIFT, HAL_ADCMP_OFFSET2_CALIBRA_MASK);
        adcmp_dev->ofs2_opr = ofs_opr;
        adcmp_dev->ofs2_val = ofs_val;
    }

    for (i = 0; i < adcmp_dev->regu_cfg.seq_len; i++)
    {
        ch_idx = adcmp_dev->regu_cfg.ch_list[i];
        if (ch_idx >= adc_ch)
        {
            adcmp_err("adcmp%u channel%u is not supported\n", adcmp_dev->group, ch_idx);
            return -HAL_ADCMP_CHANNEL_ERR;
        }

        adcmp_dev->ch_mask |= 0x1 << ch_idx;
        hal_adcmp_wdg_en(adcmp_dev, ch_idx, 1);
        hal_adcmp_sample_done_int_enable(adcmp_dev, ch_idx, 1);
        hal_adcmp_wdg_range(adcmp_dev, ch_idx, adcmp_dev->upper_bd[ch_idx], adcmp_dev->lower_bd[ch_idx]);
        ret = hal_adcmp_set_ref_vol(adcmp_dev, ch_idx, adcmp_dev->ref_vol[ch_idx]);
        if (ret)
        {
            return ret;
        }
    }
    adcmp_dev->regu_cfg.ch_mask = adcmp_dev->ch_mask;

    for (i = 0; i < adcmp_dev->inje_cfg.seq_len; i++)
    {
        ch_idx = adcmp_dev->inje_cfg.ch_list[i];
        if (ch_idx >= adc_ch)
        {
            adcmp_err("adcmp%u channel%u is not supported\n", adcmp_dev->group, ch_idx);
            return -HAL_ADCMP_CHANNEL_ERR;
        }

        adcmp_dev->ch_mask |= 0x1 << ch_idx;
        hal_adcmp_wdg_en(adcmp_dev, ch_idx, 1);
        hal_adcmp_sample_done_int_enable(adcmp_dev, ch_idx, 1);
        hal_adcmp_wdg_range(adcmp_dev, ch_idx, adcmp_dev->upper_bd[ch_idx], adcmp_dev->lower_bd[ch_idx]);
        ret = hal_adcmp_set_ref_vol(adcmp_dev, ch_idx, adcmp_dev->ref_vol[ch_idx]);
        if (ret)
        {
            return ret;
        }
    }
    adcmp_dev->inje_cfg.ch_mask = adcmp_dev->ch_mask & (~adcmp_dev->regu_cfg.ch_mask);

    hal_adcmp_enable(adcmp_dev, 1);
    hal_adcmp_seq_len(adcmp_dev, adcmp_dev->regu_cfg.seq_len, adcmp_dev->inje_cfg.seq_len);

    for (i = 0; i < HAL_ADCMP_INJE_CH; i++)
    {
        hal_adcmp_inject_seq(adcmp_dev, i, HAL_ADCMP_INVALID_CHAN);
    }
    for (i = 0; i < HAL_ADCMP_REGU_CH; i++)
    {
        hal_adcmp_regular_seq(adcmp_dev, i, HAL_ADCMP_INVALID_CHAN);
    }
    for (i = 0; i < adcmp_dev->inje_cfg.seq_len; i++)
    {
        hal_adcmp_inject_seq(adcmp_dev, i, adcmp_dev->inje_cfg.ch_list[i]);
    }
    for (i = 0; i < adcmp_dev->regu_cfg.seq_len; i++)
    {
        hal_adcmp_regular_seq(adcmp_dev, i, adcmp_dev->regu_cfg.ch_list[i]);
    }

    if (adcmp_dev->dma_en)
    {
        hal_adcmp_dma_config(adcmp_dev);
    }

    hal_adcmp_inject_con_mode(adcmp_dev, adcmp_dev->inje_cfg.conver_mode);
    hal_adcmp_regular_con_mode(adcmp_dev, adcmp_dev->regu_cfg.conver_mode);
    hal_adcmp_inject_trig_method(adcmp_dev, adcmp_dev->inje_cfg.trig_method);
    hal_adcmp_regular_trig_method(adcmp_dev, adcmp_dev->regu_cfg.trig_method);
    hal_adcmp_comp_cal_en(adcmp_dev);
    hal_adcmp_sw_reset(adcmp_dev, 0);
    hal_adcmp_sw_reset(adcmp_dev, 1);
    adcmp_dev->regu_cfg.triggered = 0;

    return ret;
}

void hal_adcmp_deinit(struct hal_adcmp_dev *adcmp_dev)
{
    u8 i      = 0;
    u8 ch_idx = 0;

    for (i = 0; i < adcmp_dev->regu_cfg.seq_len; i++)
    {
        ch_idx = adcmp_dev->regu_cfg.ch_list[i];
        hal_adcmp_wdg_en(adcmp_dev, ch_idx, 0);
        hal_adcmp_wdg_range(adcmp_dev, ch_idx, 0, 0);
        hal_adcmp_set_ref_vol(adcmp_dev, ch_idx, HAL_ADCMP_VOL_1P8);
    }

    for (i = 0; i < adcmp_dev->inje_cfg.seq_len; i++)
    {
        ch_idx = adcmp_dev->inje_cfg.ch_list[i];
        hal_adcmp_wdg_en(adcmp_dev, ch_idx, 0);
        hal_adcmp_wdg_range(adcmp_dev, ch_idx, 0, 0);
        hal_adcmp_set_ref_vol(adcmp_dev, ch_idx, HAL_ADCMP_VOL_1P8);
    }

    hal_adcmp_enable(adcmp_dev, 0);
    hal_adcmp_seq_len(adcmp_dev, 0, 0);

    for (i = 0; i < HAL_ADCMP_INJE_CH; i++)
    {
        hal_adcmp_inject_seq(adcmp_dev, i, HAL_ADCMP_INVALID_CHAN);
    }
    for (i = 0; i < HAL_ADCMP_REGU_CH; i++)
    {
        hal_adcmp_regular_seq(adcmp_dev, i, HAL_ADCMP_INVALID_CHAN);
    }

    hal_adcmp_inject_con_mode(adcmp_dev, 0);
    hal_adcmp_regular_con_mode(adcmp_dev, 0);
    hal_adcmp_inject_trig_method(adcmp_dev, 0);
    hal_adcmp_regular_trig_method(adcmp_dev, 0);

    hal_adcmp_regular_trig_mode(adcmp_dev, 0);
    hal_adcmp_regular_enable(adcmp_dev, 0);
    hal_adcmp_inject_trig_mode(adcmp_dev, 0);
    hal_adcmp_inject_enable(adcmp_dev, 0);
    hal_adcmp_inject_trig_delay(adcmp_dev, 0, 0);
    hal_adcmp_freerun(adcmp_dev, 0, 0);
}
