/*
 * hal_capture.c- Sigmastar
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

#include "hal_capture.h"

static int hal_capture_check_chan(struct hal_capture_dev *capture_dev, u8 chan)
{
    u8 i = 0;

    for (i = 0; i < capture_dev->chan_num; i++)
    {
        if (capture_dev->chan_idx[i] == chan)
        {
            return 0;
        }
    }

    capture_err("capture channel not supported\n");
    return -HAL_CAPTURE_CHAN_ERR;
}

static void hal_capture_load_en(struct hal_capture_dev *capture_dev, enum hal_capture_load_type type)
{
    HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_CAP_CTRL,
                                HAL_CAPTURE_COUNT_LOAD_EN_BIT | HAL_CAPTURE_SW_RST_BIT,
                                HAL_CAPTURE_COUNT_LOAD_EN_BIT | HAL_CAPTURE_SW_RST_BIT);

    switch (type)
    {
        case HAL_CAPTURE_LOAD_CAP:
            HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_LOAD_MODE, HAL_CAPTURE_LOAD_EN_BIT,
                                        HAL_CAPTURE_LOAD_EN_BIT | HAL_CAPTURE_LOAD_PULSE_BIT);
            break;

        case HAL_CAPTURE_LOAD_PULSE:
            HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_LOAD_MODE, HAL_CAPTURE_LOAD_PULSE_BIT,
                                        HAL_CAPTURE_LOAD_EN_BIT | HAL_CAPTURE_LOAD_PULSE_BIT);
            break;

        case HAL_CAPTURE_LOAD_BOTH:
            HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_LOAD_MODE,
                                        HAL_CAPTURE_LOAD_EN_BIT | HAL_CAPTURE_LOAD_PULSE_BIT,
                                        HAL_CAPTURE_LOAD_EN_BIT | HAL_CAPTURE_LOAD_PULSE_BIT);
            break;
    }
}

void hal_capture_enable(struct hal_capture_dev *capture_dev, u8 enable)
{
    u8  i        = 0;
    u64 cap_time = 0;

    capture_dev->cap_en = enable;

    if (enable)
    {
        HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_CAP_CTRL,
                                    HAL_CAPTURE_CAP_EN_BIT | HAL_CAPTURE_SW_RST_BIT,
                                    HAL_CAPTURE_CAP_EN_BIT | HAL_CAPTURE_SW_RST_BIT);
        cap_time = capture_dev->calbak_get_sys_time();
        for (i = 0; i < capture_dev->chan_num; i++)
        {
            capture_dev->shot_cnt[i].det_time = cap_time;
        }
    }
    else
    {
        HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_CAP_CTRL, HAL_CAPTURE_SW_RST_BIT,
                                    HAL_CAPTURE_CAP_EN_BIT | HAL_CAPTURE_SW_RST_BIT);

        // clear shot cnt
        hal_capture_load_en(capture_dev, HAL_CAPTURE_LOAD_CAP);
    }
}

void hal_capture_pulse_cal_en(struct hal_capture_dev *capture_dev, u8 enable)
{
    u8  i        = 0;
    u64 cap_time = 0;

    capture_dev->pul_en = enable;

    if (enable)
    {
        HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_CAP_CTRL,
                                    HAL_CAPTURE_CAP_EN_BIT | HAL_CAPTURE_PULSE_CNT_EN_BIT | HAL_CAPTURE_SW_RST_BIT,
                                    HAL_CAPTURE_CAP_EN_BIT | HAL_CAPTURE_PULSE_CNT_EN_BIT | HAL_CAPTURE_SW_RST_BIT);

        cap_time = capture_dev->calbak_get_sys_time();
        for (i = 0; i < capture_dev->chan_num; i++)
        {
            capture_dev->pulse_cnt[i].det_time = cap_time;
        }
    }
    else
    {
        HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_CAP_CTRL, HAL_CAPTURE_SW_RST_BIT,
                                    HAL_CAPTURE_PULSE_CNT_EN_BIT | HAL_CAPTURE_SW_RST_BIT);

        // clear pulse number
        hal_capture_load_en(capture_dev, HAL_CAPTURE_LOAD_PULSE);
    }
}

int hal_capture_pulse_cal_edge(struct hal_capture_dev *capture_dev, u8 chan, u8 edge)
{
    u8  i   = 0;
    int ret = 0;

    ret = hal_capture_check_chan(capture_dev, chan);
    if (ret)
        return ret;

    for (i = 0; i < capture_dev->chan_num; i++)
    {
        if (capture_dev->chan_idx[i] == chan)
        {
            capture_dev->pul_edge[i] = edge;
            if ((!(capture_dev->chan_num % 2)) && (capture_dev->chan_idx[i] % 2))
            {
                HAL_CAPTURE_WRITE_WORD_MASK(
                    capture_dev->base + HAL_CAPTURE_REG_PULSE_CNT_SEL,
                    (edge < 2) ? (edge ? HAL_CAPTURE_PULSE_NEGEDGE_CH1_BIT : HAL_CAPTURE_PULSE_POSEDGE_CH1_BIT)
                               : (HAL_CAPTURE_PULSE_POSEDGE_CH1_BIT | HAL_CAPTURE_PULSE_NEGEDGE_CH1_BIT),
                    HAL_CAPTURE_PULSE_POSEDGE_CH1_BIT | HAL_CAPTURE_PULSE_NEGEDGE_CH1_BIT);
            }
            else
            {
                HAL_CAPTURE_WRITE_WORD_MASK(
                    capture_dev->base + HAL_CAPTURE_REG_PULSE_CNT_SEL,
                    (edge < 2) ? (edge ? HAL_CAPTURE_PULSE_NEGEDGE_CH0_BIT : HAL_CAPTURE_PULSE_POSEDGE_CH0_BIT)
                               : (HAL_CAPTURE_PULSE_POSEDGE_CH0_BIT | HAL_CAPTURE_PULSE_NEGEDGE_CH0_BIT),
                    HAL_CAPTURE_PULSE_POSEDGE_CH0_BIT | HAL_CAPTURE_PULSE_NEGEDGE_CH0_BIT);
            }
        }
    }

    return 0;
}

int hal_capture_cap_edge_sel(struct hal_capture_dev *capture_dev, u8 chan, u8 edge)
{
    u8  i   = 0;
    int ret = 0;

    ret = hal_capture_check_chan(capture_dev, chan);
    if (ret)
        return ret;

    for (i = 0; i < capture_dev->chan_num; i++)
    {
        if (capture_dev->chan_idx[i] == chan)
        {
            capture_dev->cap_edge[i] = edge;
            if ((!(capture_dev->chan_num % 2)) && (capture_dev->chan_idx[i] % 2))
            {
                HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_EDGE_SEL_CH1,
                                            ((edge < 2)
                                                 ? (edge ? HAL_CAPTURE_NEGEDGE_CH_BIT : HAL_CAPTURE_POSEDGE_CH_BIT)
                                                 : (HAL_CAPTURE_NEGEDGE_CH_BIT | HAL_CAPTURE_POSEDGE_CH_BIT)),
                                            (HAL_CAPTURE_NEGEDGE_CH_BIT | HAL_CAPTURE_POSEDGE_CH_BIT));
            }
            else
            {
                HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_EDGE_SEL_CH0,
                                            ((edge < 2)
                                                 ? (edge ? HAL_CAPTURE_NEGEDGE_CH_BIT : HAL_CAPTURE_POSEDGE_CH_BIT)
                                                 : (HAL_CAPTURE_NEGEDGE_CH_BIT | HAL_CAPTURE_POSEDGE_CH_BIT)),
                                            (HAL_CAPTURE_NEGEDGE_CH_BIT | HAL_CAPTURE_POSEDGE_CH_BIT));
            }
        }
    }

    return 0;
}

int hal_capture_pulse_bound(struct hal_capture_dev *capture_dev, u16 up, u16 dn)
{
    u8 chan_idx = 0;

    if (capture_dev->pulse_cal_mod != HAL_CAPTURE_PUL_QUAD_MODE)
    {
        capture_dbg("pulse bound is only supported in quad mode\n");
        return -HAL_CAPTURE_PUL_MOD_ERR;
    }

    if ((!(capture_dev->chan_num % 2)) && (capture_dev->pulse_cal_ch % 2))
    {
        chan_idx = 1;
    }
    else
    {
        chan_idx = 0;
    }

    if (capture_dev->pul_edge[chan_idx] == HAL_CAPTURE_BOTH_EDGE)
    {
        capture_dev->pulse_cnt_up = up * 2;
        capture_dev->pulse_cnt_dn = dn * 2;
    }
    else
    {
        capture_dev->pulse_cnt_up = up;
        capture_dev->pulse_cnt_dn = dn;
    }

    HAL_CAPTURE_WRITE_WORD(capture_dev->base + HAL_CAPTURE_PULSE_CNT_UP, capture_dev->pulse_cnt_up);
    HAL_CAPTURE_WRITE_WORD(capture_dev->base + HAL_CAPTURE_PULSE_CNT_DN, capture_dev->pulse_cnt_dn);

    return 0;
}

static int hal_capture_pulse_cal_config(struct hal_capture_dev *capture_dev)
{
    int ret = 0;

    ret = hal_capture_check_chan(capture_dev, capture_dev->pulse_cal_ch);
    if (ret)
        return ret;

    switch (capture_dev->pulse_cal_mod)
    {
        case HAL_CAPTURE_PUL_NORMAL_MODE:
            HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_PULSE_CNT_SEL,
                                        HAL_CAPTURE_PUL_NORMAL_MODE << HAL_CAPTURE_PULSE_CAL_MOD_OFFSET,
                                        HAL_CAPTURE_PULSE_CAL_MOD_SEL_BIT);
            if (capture_dev->chan_num % 2)
            {
                HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_CAP_CTRL, 0,
                                            HAL_CAPTURE_PULSE_CH_SEL_BIT);
            }
            else
            {
                HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_CAP_CTRL,
                                            (capture_dev->pulse_cal_ch % 2), HAL_CAPTURE_PULSE_CH_SEL_BIT);
            }
            break;

        case HAL_CAPTURE_PUL_QUAD_MODE:
            if (capture_dev->chan_num % 2)
            {
                capture_err("capture pulse calculate quad mode not supported\n");
                ret = -HAL_CAPTURE_PUL_MOD_ERR;
            }
            else
            {
                HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_PULSE_CNT_SEL,
                                            HAL_CAPTURE_PUL_QUAD_MODE << HAL_CAPTURE_PULSE_CAL_MOD_OFFSET,
                                            HAL_CAPTURE_PULSE_CAL_MOD_SEL_BIT);
                HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_PULSE_CNT_SEL,
                                            HAL_CAPTURE_PULSE_QUAD_MOD_SEL_BIT, HAL_CAPTURE_PULSE_QUAD_MOD_SEL_BIT);

                HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_PULSE_CNT_SEL,
                                            HAL_CAPTURE_PULSE_INT_CLR_EN_BIT, HAL_CAPTURE_PULSE_INT_CLR_EN_BIT);
                HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_LOAD_MODE,
                                            HAL_CAPTURE_PULSE_OVERFLOW_INT_BIT, HAL_CAPTURE_PULSE_OVERFLOW_INT_BIT);
                HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_LOAD_MODE,
                                            HAL_CAPTURE_PULSE_UNDERLOW_INT_BIT, HAL_CAPTURE_PULSE_UNDERLOW_INT_BIT);

                hal_capture_pulse_bound(capture_dev, 0xFFFF, 0);
            }
            break;

        case HAL_CAPTURE_PUL_DIR_MODE:
            HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_PULSE_CNT_SEL,
                                        HAL_CAPTURE_PUL_DIR_MODE << HAL_CAPTURE_PULSE_CAL_MOD_OFFSET,
                                        HAL_CAPTURE_PULSE_CAL_MOD_SEL_BIT);
            if (capture_dev->chan_num % 2)
            {
                capture_err("capture pulse calculate dir mode not supported\n");
                ret = -HAL_CAPTURE_PUL_MOD_ERR;
            }
            else
            {
                HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_CAP_CTRL,
                                            (capture_dev->pulse_cal_ch % 2), HAL_CAPTURE_PULSE_CH_SEL_BIT);
            }
            break;

        default:
            capture_err("capture pulse calculate mode must be configured first\n");
            ret = -HAL_CAPTURE_PUL_MOD_ERR;
            break;
    }

    return ret;
}

static void hal_capture_pulse_div(struct hal_capture_dev *capture_dev, u16 div)
{
    u8  i     = 0;
    u16 value = 0;

    for (i = 0; i < capture_dev->chan_num; i++)
    {
        capture_dev->pul_div[i] = div;
        if ((!(capture_dev->chan_num % 2)) && (capture_dev->chan_idx[i] % 2))
        {
            value = div << HAL_CAPTURE_PULSE_DIV_CH1_OFFSET;
            HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_EDGE_SEL_CH1, value,
                                        HAL_CAPTURE_PULSE_DIV_CH1_BIT);
        }
        else
        {
            value = div << HAL_CAPTURE_PULSE_DIV_CH0_OFFSET;
            HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_EDGE_SEL_CH0, value,
                                        HAL_CAPTURE_PULSE_DIV_CH0_BIT);
        }
    }

    return;
}

static void hal_capture_timer_div(struct hal_capture_dev *capture_dev, u16 div)
{
    capture_dev->timer_div = div;
    HAL_CAPTURE_WRITE_WORD(capture_dev->base + HAL_CAPTURE_REG_TIMER_DIV, div);
    HAL_CAPTURE_SET_WORD(capture_dev->base + HAL_CAPTURE_REG_EDGE_SEL_CH0, BIT15);
}

static void hal_capture_reset_mode(struct hal_capture_dev *capture_dev)
{
    if (capture_dev->chan_num % 2)
    {
        HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_CAP_CTRL,
                                    HAL_CAPTURE_RESET_MODE_BIT | HAL_CAPTURE_SW_RST_BIT,
                                    HAL_CAPTURE_RESET_MODE_BIT | HAL_CAPTURE_SW_RST_BIT);
    }
    else
    {
        HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_CAP_CTRL, HAL_CAPTURE_SW_RST_BIT,
                                    HAL_CAPTURE_RESET_MODE_BIT | HAL_CAPTURE_SW_RST_BIT);
    }
}

static void hal_capture_deglitch(struct hal_capture_dev *capture_dev, u32 deglitch)
{
    u8 i      = 0;
    u8 en_ch0 = 0;
    u8 en_ch1 = 0;

    if (deglitch)
    {
        en_ch0 = HAL_CAPTURE_GLHRM_EN_CH0_BIT;
        en_ch1 = HAL_CAPTURE_GLHRM_EN_CH1_BIT;
    }

    for (i = 0; i < capture_dev->chan_num; i++)
    {
        if ((!(capture_dev->chan_num % 2)) && (capture_dev->chan_idx[i] % 2))
        {
            HAL_CAPTURE_WRITE_WORD(capture_dev->base + HAL_CAPTURE_REG_GLHRM_DIVIDE_CH1, HAL_CAPTURE_GLHRM_DIV);
            HAL_CAPTURE_WRITE_WORD(capture_dev->base + HAL_CAPTURE_REG_GLHRM_EN_CH1,
                                   (deglitch << HAL_CAPTURE_GLHRM_NUM_CH1_OFFSET) | en_ch1);
        }
        else
        {
            HAL_CAPTURE_WRITE_WORD(capture_dev->base + HAL_CAPTURE_REG_GLHRM_DIVIDE_CH0, HAL_CAPTURE_GLHRM_DIV);
            HAL_CAPTURE_WRITE_WORD(capture_dev->base + HAL_CAPTURE_REG_GLHRM_EN_CH0,
                                   (deglitch << HAL_CAPTURE_GLHRM_NUM_CH0_OFFSET) | en_ch0);
        }
    }

    return;
}

int hal_capture_init(struct hal_capture_dev *capture_dev)
{
    u8  i        = 0;
    int ret      = 0;
    u32 gcd      = 0;
    u32 divisor  = 0;
    u32 dividend = 0;

    HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_LOAD_MODE, HAL_CAPTURE_LOAD_MODE_BIT,
                                HAL_CAPTURE_LOAD_MODE_BIT);

    divisor  = HAL_CAPTURE_HIGH_PRECISION;
    dividend = capture_dev->clk_freq;
    while ((gcd = dividend % divisor))
    {
        dividend = divisor;
        divisor  = gcd;
    }
    gcd = divisor;
    capture_dev->clk_freq /= gcd;
    capture_dev->hz_to_ns = HAL_CAPTURE_HIGH_PRECISION / gcd;

    capture_dev->deglitch = (capture_dev->deglitch * capture_dev->clk_freq) / capture_dev->hz_to_ns;
    hal_capture_deglitch(capture_dev, capture_dev->deglitch);

    hal_capture_reset_mode(capture_dev);
    hal_capture_timer_div(capture_dev, 0);
    hal_capture_pulse_div(capture_dev, 3);
    ret = hal_capture_pulse_cal_config(capture_dev);
    if (ret)
        return ret;

    for (i = 0; i < capture_dev->chan_num; i++)
    {
        hal_capture_cap_edge_sel(capture_dev, capture_dev->chan_idx[i], HAL_CAPTURE_BOTH_EDGE);
        hal_capture_pulse_cal_edge(capture_dev, capture_dev->chan_idx[i], HAL_CAPTURE_BOTH_EDGE);
        capture_dev->shot_cnt[i].shot_det      = 0;
        capture_dev->shot_cnt[i].det_time      = 0;
        capture_dev->pulse_cnt[i].det_time     = 0;
        capture_dev->pulse_cnt[i].pulse_det    = 0;
        capture_dev->pulse_cnt[i].pulse_stop   = 1;
        capture_dev->pulse_cnt[i].pulse_status = HAL_CAPTURE_PUL_WAIT;
    }

    hal_capture_load_en(capture_dev, HAL_CAPTURE_LOAD_BOTH);

    return 0;
}

void hal_capture_deinit(struct hal_capture_dev *capture_dev)
{
    u8 i = 0;

    HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_LOAD_MODE, 0, HAL_CAPTURE_LOAD_MODE_BIT);

    hal_capture_deglitch(capture_dev, 0);
    hal_capture_timer_div(capture_dev, 0);
    hal_capture_pulse_div(capture_dev, 0);
    for (i = 0; i < capture_dev->chan_num; i++)
    {
        hal_capture_cap_edge_sel(capture_dev, capture_dev->chan_idx[i], HAL_CAPTURE_POS_EDGE);
        hal_capture_pulse_cal_edge(capture_dev, capture_dev->chan_idx[i], HAL_CAPTURE_POS_EDGE);
    }
    hal_capture_enable(capture_dev, 0);
    hal_capture_pulse_cal_en(capture_dev, 0);
    hal_capture_pulse_bound(capture_dev, 0, 0);
    HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_PULSE_CNT_SEL, 0, HAL_CAPTURE_PULSE_INT_CLR_EN_BIT);
    HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_LOAD_MODE, 0, HAL_CAPTURE_PULSE_OVERFLOW_INT_BIT);
    HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_LOAD_MODE, 0, HAL_CAPTURE_PULSE_UNDERLOW_INT_BIT);
}

void hal_capture_timer_int_clear(struct hal_capture_dev *capture_dev)
{
    HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_TIMER_HIT, HAL_CAPTURE_TIMER_HIT_INT_BIT,
                                HAL_CAPTURE_TIMER_HIT_INT_BIT);
}

u16 hal_capture_timer_int_flag(struct hal_capture_dev *capture_dev)
{
    u16 flag = 0;

    flag = HAL_CAPTURE_READ_WORD(capture_dev->base + HAL_CAPTURE_REG_TIMER_HIT) & HAL_CAPTURE_TIMER_HIT_INT_BIT;

    return flag ? 1 : 0;
}

void hal_capture_int_clear(struct hal_capture_dev *capture_dev)
{
    HAL_CAPTURE_WRITE_WORD_MASK(capture_dev->base + HAL_CAPTURE_REG_PULSE_CNT_SEL, HAL_CAPTURE_PULSE_CNT_INT_CLR_BIT,
                                HAL_CAPTURE_PULSE_CNT_INT_CLR_BIT);
}

u16 hal_capture_int_flag(struct hal_capture_dev *capture_dev)
{
    u16 flag = 0;

    flag =
        HAL_CAPTURE_READ_WORD(capture_dev->base + HAL_CAPTURE_REG_PULSE_CNT_SEL) & HAL_CAPTURE_PULSE_CNT_INT_FALG_BIT;

    return flag ? 1 : 0;
}

u8 hal_capture_direction(struct hal_capture_dev *capture_dev)
{
    u16 dir = 0;

    dir = HAL_CAPTURE_READ_WORD(capture_dev->base + HAL_CAPTURE_REG_PULSE_CNT_SEL) & HAL_CAPTURE_PULSE_DIRECTION_BIT;
    dir = dir >> HAL_CAPTURE_PULSE_DIRECTION_OFFSET ? 1 : 0;

    return (u8)dir;
}

int hal_capture_pulse(struct hal_capture_dev *capture_dev, u8 chan)
{
    u8  i        = 0;
    int ret      = 0;
    u32 pulse    = 0;
    u64 cap_time = 0;
    u8  chan_idx = 0;

    ret = hal_capture_check_chan(capture_dev, chan);
    if (ret)
        return ret;

    if ((!(capture_dev->chan_num % 2)) && (chan % 2))
    {
        chan_idx = 1;
    }
    else
    {
        chan_idx = 0;
    }

retry:
    cap_time = capture_dev->calbak_get_sys_time();
    if (!capture_dev->pul_en)
    {
        capture_err("capture must be enabled first\n");
        capture_dev->pulse_cnt[chan_idx].pulse_num    = 0;
        capture_dev->pulse_cnt[chan_idx].pulse_status = HAL_CAPTURE_PUL_STOP;
        return -HAL_CAPTURE_PULSE_FAIL;
    }

    hal_capture_load_en(capture_dev, HAL_CAPTURE_LOAD_PULSE);
    HAL_CAPTURE_UDELAY(1);

    pulse = HAL_CAPTURE_READ_WORD(capture_dev->base + HAL_CAPTURE_REG_PULSE_CNT);
    if (!pulse)
    {
        if (cap_time - (capture_dev->pulse_cnt[chan_idx].det_time) > (capture_dev->time_out[chan_idx]))
        {
            capture_dbg("failed to capture pulse, please check the input waveform\n");
            capture_dev->pulse_cnt[chan_idx].pulse_num    = 0;
            capture_dev->pulse_cnt[chan_idx].pulse_stop   = 1;
            capture_dev->pulse_cnt[chan_idx].pulse_status = HAL_CAPTURE_PUL_STOP;
            for (i = 0; i < capture_dev->chan_num; i++)
            {
                capture_dev->pulse_cnt[i].det_time = capture_dev->calbak_get_sys_time();
            }
            return -HAL_CAPTURE_PULSE_FAIL;
        }
        else
        {
            capture_dbg("capture pulse repeatedly\n");
            goto retry;
        }
    }

    if (pulse == capture_dev->pulse_cnt[chan_idx].pulse_det)
    {
        if (cap_time - (capture_dev->pulse_cnt[chan_idx].det_time) > (capture_dev->time_out[chan_idx]))
        {
            capture_dbg("failed to capture pulse within the specified time\n");
            capture_dev->pulse_cnt[chan_idx].pulse_num    = pulse;
            capture_dev->pulse_cnt[chan_idx].pulse_stop   = 1;
            capture_dev->pulse_cnt[chan_idx].pulse_status = HAL_CAPTURE_PUL_STOP;
            for (i = 0; i < capture_dev->chan_num; i++)
            {
                capture_dev->pulse_cnt[i].det_time = capture_dev->calbak_get_sys_time();
            }
            return -HAL_CAPTURE_PULSE_FAIL;
        }
        else
        {
            capture_dev->pulse_cnt[chan_idx].pulse_num = pulse;
            capture_dev->pulse_cnt[chan_idx].pulse_status =
                capture_dev->pulse_cnt[chan_idx].pulse_stop ? HAL_CAPTURE_PUL_STOP : HAL_CAPTURE_PUL_WAIT;
        }
    }
    else
    {
        capture_dev->pulse_cnt[chan_idx].pulse_num    = pulse;
        capture_dev->pulse_cnt[chan_idx].pulse_stop   = 0;
        capture_dev->pulse_cnt[chan_idx].pulse_status = HAL_CAPTURE_PUL_REFRESH;
        capture_dev->pulse_cnt[chan_idx].pulse_det    = capture_dev->pulse_cnt[chan_idx].pulse_num;
        capture_dev->pulse_cnt[chan_idx].det_time     = cap_time;
    }
    capture_dbg("captured pulse value is %d\n", capture_dev->pulse_cnt[chan_idx].pulse_num);

    return 0;
}

static int hal_capture_shot_cnt(struct hal_capture_dev *capture_dev, u8 chan, u8 chan_idx)
{
    u32 shot_det  = 0;
    u32 start_cnt = 0;
    u32 pshot_cnt = 0;
    u32 nshot_cnt = 0;

retry:
    if (!capture_dev->cap_en)
    {
        capture_err("capture must be enabled first\n");
        capture_dev->shot_cnt[chan_idx].s_shot = 0;
        capture_dev->shot_cnt[chan_idx].p_shot = 0;
        capture_dev->shot_cnt[chan_idx].n_shot = 0;
        return -HAL_CAPTURE_SHOT_FAIL;
    }

    hal_capture_load_en(capture_dev, HAL_CAPTURE_LOAD_CAP);
    HAL_CAPTURE_UDELAY(1);

    if (chan_idx)
    {
        start_cnt = (HAL_CAPTURE_READ_WORD(capture_dev->base + HAL_CAPTURE_REG_START_CNT_CH1_L)
                     | (HAL_CAPTURE_READ_WORD(capture_dev->base + HAL_CAPTURE_REG_START_CNT_CH1_H) << 16));
        pshot_cnt = (HAL_CAPTURE_READ_WORD(capture_dev->base + HAL_CAPTURE_REG_PSHOT_CNT_CH1_L)
                     | (HAL_CAPTURE_READ_WORD(capture_dev->base + HAL_CAPTURE_REG_PSHOT_CNT_CH1_H) << 16))
                    + 1;
        nshot_cnt = (HAL_CAPTURE_READ_WORD(capture_dev->base + HAL_CAPTURE_REG_NSHOT_CNT_CH1_L)
                     | (HAL_CAPTURE_READ_WORD(capture_dev->base + HAL_CAPTURE_REG_NSHOT_CNT_CH1_H) << 16))
                    + 1;
        capture_dbg("channel%hhu start count is %u, pshot count is %u, nshot count is %u\n", chan_idx, start_cnt,
                    pshot_cnt, nshot_cnt);
    }
    else
    {
        start_cnt = (HAL_CAPTURE_READ_WORD(capture_dev->base + HAL_CAPTURE_REG_START_CNT_CH0_L)
                     | (HAL_CAPTURE_READ_WORD(capture_dev->base + HAL_CAPTURE_REG_START_CNT_CH0_H) << 16));
        pshot_cnt = (HAL_CAPTURE_READ_WORD(capture_dev->base + HAL_CAPTURE_REG_PSHOT_CNT_CH0_L)
                     | (HAL_CAPTURE_READ_WORD(capture_dev->base + HAL_CAPTURE_REG_PSHOT_CNT_CH0_H) << 16))
                    + 1;
        nshot_cnt = (HAL_CAPTURE_READ_WORD(capture_dev->base + HAL_CAPTURE_REG_NSHOT_CNT_CH0_L)
                     | (HAL_CAPTURE_READ_WORD(capture_dev->base + HAL_CAPTURE_REG_NSHOT_CNT_CH0_H) << 16))
                    + 1;
        capture_dbg("channel%hhu start count is %u, pshot count is %u, nshot count is %u\n", chan_idx, start_cnt,
                    pshot_cnt, nshot_cnt);
    }

    switch (capture_dev->cap_edge[chan_idx])
    {
        case HAL_CAPTURE_POS_EDGE:
        case HAL_CAPTURE_BOTH_EDGE:
            shot_det = pshot_cnt;
            break;

        case HAL_CAPTURE_NEG_EDGE:
            shot_det = nshot_cnt;
            break;

        default:
            capture_err("capture egde must be configured first");
            return -HAL_CAPTURE_NO_EDGE;
    }

    if ((shot_det == capture_dev->shot_cnt[chan_idx].shot_det)
        || (capture_dev->pulse_cnt[chan_idx].pulse_status == HAL_CAPTURE_PUL_STOP))
    {
        if (!capture_dev->pul_en)
        {
            hal_capture_pulse_cal_en(capture_dev, 1);
            HAL_CAPTURE_UDELAY(1);
        }
        hal_capture_pulse(capture_dev, chan);
        switch (capture_dev->pulse_cnt[chan_idx].pulse_status)
        {
            case HAL_CAPTURE_PUL_REFRESH:
                capture_dbg("capture shot count repeatedly\n");
                /* depends on whether it is reset mode */
                if (capture_dev->chan_num % 2)
                    goto out;
                else
                    goto retry;
            case HAL_CAPTURE_PUL_WAIT:
                capture_dbg("wait to capture shot count\n");
                goto out;
            case HAL_CAPTURE_PUL_STOP:
                capture_dbg("failed to capture shot count within the specified time\n");
                capture_dev->shot_cnt[chan_idx].s_shot   = 0;
                capture_dev->shot_cnt[chan_idx].p_shot   = 0;
                capture_dev->shot_cnt[chan_idx].n_shot   = 0;
                capture_dev->shot_cnt[chan_idx].shot_det = shot_det;
                return -HAL_CAPTURE_SHOT_FAIL;
        }
    }

out:
    capture_dev->shot_cnt[chan_idx].s_shot   = start_cnt;
    capture_dev->shot_cnt[chan_idx].p_shot   = pshot_cnt;
    capture_dev->shot_cnt[chan_idx].n_shot   = nshot_cnt;
    capture_dev->shot_cnt[chan_idx].shot_det = shot_det;

    return 0;
}

int hal_capture_period(struct hal_capture_dev *capture_dev, u8 chan)
{
    u8  i          = 0;
    int ret        = 0;
    u8  div        = 0;
    u8  index      = 0;
    u8  chan_idx   = 0;
    u64 cap_time   = 0;
    u32 start_cnt  = 0;
    u32 pshot_cnt  = 0;
    u32 nshot_cnt  = 0;
    u32 time_div   = 0;
    u32 pulse_div  = 0;
    u32 period_cnt = 0;
    u32 duty_cnt   = 0;
    u64 period_ns  = 0;
    u64 duty_ns    = 0;

    ret = hal_capture_check_chan(capture_dev, chan);
    if (ret)
        return ret;

    if ((!(capture_dev->chan_num % 2)) && (chan % 2))
    {
        chan_idx = 1;
    }
    else
    {
        chan_idx = 0;
    }

retry:
    cap_time = capture_dev->calbak_get_sys_time();
    hal_capture_shot_cnt(capture_dev, chan, chan_idx);

    start_cnt = capture_dev->shot_cnt[chan_idx].s_shot;
    pshot_cnt = capture_dev->shot_cnt[chan_idx].p_shot;
    nshot_cnt = capture_dev->shot_cnt[chan_idx].n_shot;
    if (!start_cnt && !pshot_cnt && !nshot_cnt)
    {
        capture_dev->duty_d[chan_idx] = 0;
        capture_dev->duty_i[chan_idx] = 0;
        capture_dev->period[chan_idx] = 0;
        return -HAL_CAPTURE_SHOT_FAIL;
    }

    div       = 1;
    time_div  = capture_dev->timer_div + 1;
    pulse_div = capture_dev->pul_div[chan_idx];
    for (index = 0; index < pulse_div; index++)
    {
        div *= 2;
    }
    pulse_div = div;

    switch (capture_dev->cap_edge[chan_idx])
    {
        case HAL_CAPTURE_POS_EDGE:
            period_cnt = pshot_cnt - start_cnt;
            period_cnt = period_cnt / pulse_div;
            duty_cnt   = 0;
            break;

        case HAL_CAPTURE_NEG_EDGE:
            period_cnt = nshot_cnt - start_cnt;
            period_cnt = period_cnt / pulse_div;
            duty_cnt   = 0;
            break;

        case HAL_CAPTURE_BOTH_EDGE:
            period_cnt = pshot_cnt - start_cnt;
            period_cnt = period_cnt / pulse_div;
            duty_cnt   = period_cnt - pshot_cnt + nshot_cnt;
            break;

        default:
            capture_err("capture egde must be configured first");
            return -HAL_CAPTURE_NO_EDGE;
    }
    capture_dbg("channel%hhu: time div is %u, pulse div is %u, period_cnt is %u , duty_cnt is %u \n", chan, time_div,
                pulse_div, period_cnt, duty_cnt);

    duty_ns   = capture_dev->hz_to_ns * time_div * duty_cnt / capture_dev->clk_freq;
    period_ns = capture_dev->hz_to_ns * time_div * period_cnt / capture_dev->clk_freq;

    if (!period_cnt)
    {
        if (cap_time - (capture_dev->shot_cnt[chan_idx].det_time) > (capture_dev->time_out[chan_idx]))
        {
            capture_dbg("failed to capture period, please check the input waveform\n");
            capture_dev->duty_d[chan_idx] = 0;
            capture_dev->duty_i[chan_idx] = 0;
            capture_dev->period[chan_idx] = 0;
            for (i = 0; i < capture_dev->chan_num; i++)
            {
                capture_dev->shot_cnt[i].det_time = capture_dev->calbak_get_sys_time();
            }
            return -HAL_CAPTURE_PERIOD_FAIL;
        }
        else
        {
            capture_dbg("capture period count repeatedly\n");
            goto retry;
        }
    }

    if (!duty_cnt)
    {
        capture_dev->duty_d[chan_idx]            = 0;
        capture_dev->duty_i[chan_idx]            = 0;
        capture_dev->period[chan_idx]            = period_ns;
        capture_dev->shot_cnt[chan_idx].det_time = cap_time;
        return 0;
    }

    capture_dev->duty_d[chan_idx]            = (10000 * duty_ns / period_ns) % 100;
    capture_dev->duty_i[chan_idx]            = (100 * duty_cnt) / period_cnt;
    capture_dev->period[chan_idx]            = period_ns;
    capture_dev->shot_cnt[chan_idx].det_time = cap_time;
    return 0;
}
