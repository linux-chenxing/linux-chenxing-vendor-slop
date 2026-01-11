/*
 * hal_capture.h- Sigmastar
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

#ifndef _HAL_CAPTURE_H_
#define _HAL_CAPTURE_H_

#include <capture_os.h>

#ifdef CONFIG_ARM64
#define HAL_CAPTURE_READ_WORD(_reg)        (*(volatile u16 *)(u64)(_reg))
#define HAL_CAPTURE_WRITE_WORD(_reg, _val) ((*(volatile u16 *)(u64)(_reg)) = (u16)(_val))
#define HAL_CAPTURE_WRITE_WORD_MASK(_reg, _val, _mask) \
    ((*(volatile u16 *)(u64)(_reg)) = ((*(volatile u16 *)(u64)(_reg)) & ~(_mask)) | ((u16)(_val) & (_mask)))
#define HAL_CAPTURE_SET_WORD(_reg, _mask) \
    ((*(volatile u16 *)(u64)(_reg)) = (u16)((*(volatile u16 *)(u64)(_reg)) | (_mask)))
#define HAL_CAPTURE_CLR_WORD(_reg, _mask) \
    ((*(volatile u16 *)(u64)(_reg)) = (u16)((*(volatile u16 *)(u64)(_reg)) & ~(_mask)))
#else
#define HAL_CAPTURE_READ_WORD(_reg)        (*(volatile u16 *)(u32)(_reg))
#define HAL_CAPTURE_WRITE_WORD(_reg, _val) ((*(volatile u16 *)(u32)(_reg)) = (u16)(_val))
#define HAL_CAPTURE_WRITE_WORD_MASK(_reg, _val, _mask) \
    ((*(volatile u16 *)(u32)(_reg)) = ((*(volatile u16 *)(u32)(_reg)) & ~(_mask)) | ((u16)(_val) & (_mask)))
#define HAL_CAPTURE_SET_WORD(_reg, _mask) \
    ((*(volatile u16 *)(u32)(_reg)) = (u16)((*(volatile u16 *)(u32)(_reg)) | (_mask)))
#define HAL_CAPTURE_CLR_WORD(_reg, _mask) \
    ((*(volatile u16 *)(u32)(_reg)) = (u16)((*(volatile u16 *)(u32)(_reg)) & ~(_mask)))
#endif

#if !defined(BIT0) && !defined(BIT1)
#define BIT0  0x0001
#define BIT1  0x0002
#define BIT2  0x0004
#define BIT3  0x0008
#define BIT4  0x0010
#define BIT5  0x0020
#define BIT6  0x0040
#define BIT7  0x0080
#define BIT8  0x0100
#define BIT9  0x0200
#define BIT10 0x0400
#define BIT11 0x0800
#define BIT12 0x1000
#define BIT13 0x2000
#define BIT14 0x4000
#define BIT15 0x8000
#endif

#define HAL_CAPTURE_MAX_CH         (2)
#define HAL_CAPTURE_GLHRM_DIV      (0x0000)
#define HAL_CAPTURE_HIGH_PRECISION (1000000000)

#define HAL_CAPTURE_REG_CAP_CTRL       (0x00 << 2)
#define HAL_CAPTURE_CAP_EN_BIT         BIT0
#define HAL_CAPTURE_RESET_MODE_BIT     BIT1
#define HAL_CAPTURE_RESET_MODE_SEL_BIT BIT2
#define HAL_CAPTURE_PULSE_CNT_EN_BIT   BIT4
#define HAL_CAPTURE_PULSE_CH_SEL_BIT   BIT5
#define HAL_CAPTURE_DETECT_MODE_BIT    BIT8
#define HAL_CAPTURE_COUNT_LOAD_EN_BIT  BIT12
#define HAL_CAPTURE_SW_RST_BIT         BIT15

#define HAL_CAPTURE_REG_TIMER_DIV          (0x01 << 2)
#define HAL_CAPTURE_REG_EDGE_SEL_CH0       (0x04 << 2)
#define HAL_CAPTURE_POSEDGE_CH_BIT         BIT0
#define HAL_CAPTURE_NEGEDGE_CH_BIT         BIT1
#define HAL_CAPTURE_PULSE_DIV_CH0_BIT      BIT4 | BIT3 | BIT2
#define HAL_CAPTURE_PULSE_DIV_CH0_OFFSET   2
#define HAL_CAPTURE_TRI_MODE_EN_CH0_OFFSET 8

#define HAL_CAPTURE_REG_TIMER_HIT     (0x04 << 2)
#define HAL_CAPTURE_TIMER_HIT_INT_BIT BIT11

#define HAL_CAPTURE_REG_GLHRM_EN_CH0     (0x05 << 2)
#define HAL_CAPTURE_GLHRM_EN_CH0_BIT     BIT0
#define HAL_CAPTURE_GLHRM_NUM_CH0_OFFSET 1

#define HAL_CAPTURE_REG_GLHRM_DIVIDE_CH0 (0x06 << 2)
#define HAL_CAPTURE_REG_START_CNT_CH0_L  (0x07 << 2)
#define HAL_CAPTURE_REG_START_CNT_CH0_H  (0x08 << 2)
#define HAL_CAPTURE_REG_PSHOT_CNT_CH0_L  (0x09 << 2)
#define HAL_CAPTURE_REG_PSHOT_CNT_CH0_H  (0x0A << 2)
#define HAL_CAPTURE_REG_NSHOT_CNT_CH0_L  (0x0B << 2)
#define HAL_CAPTURE_REG_NSHOT_CNT_CH0_H  (0x0C << 2)

#define HAL_CAPTURE_REG_EDGE_SEL_CH1     (0x0F << 2)
#define HAL_CAPTURE_PULSE_DIV_CH1_BIT    BIT6 | BIT5 | BIT4
#define HAL_CAPTURE_PULSE_DIV_CH1_OFFSET 4

#define HAL_CAPTURE_REG_TRI_MODE_CH1 (0x10 << 2)

#define HAL_CAPTURE_REG_GLHRM_EN_CH1     (0x11 << 2)
#define HAL_CAPTURE_GLHRM_EN_CH1_BIT     BIT0
#define HAL_CAPTURE_GLHRM_NUM_CH1_OFFSET 1

#define HAL_CAPTURE_REG_GLHRM_DIVIDE_CH1 (0x12 << 2)
#define HAL_CAPTURE_REG_START_CNT_CH1_L  (0x13 << 2)
#define HAL_CAPTURE_REG_START_CNT_CH1_H  (0x14 << 2)
#define HAL_CAPTURE_REG_PSHOT_CNT_CH1_L  (0x15 << 2)
#define HAL_CAPTURE_REG_PSHOT_CNT_CH1_H  (0x16 << 2)
#define HAL_CAPTURE_REG_NSHOT_CNT_CH1_L  (0x17 << 2)
#define HAL_CAPTURE_REG_NSHOT_CNT_CH1_H  (0x18 << 2)

#define HAL_CAPTURE_REG_PULSE_CNT_SEL      (0x19 << 2)
#define HAL_CAPTURE_PULSE_POSEDGE_CH0_BIT  BIT0
#define HAL_CAPTURE_PULSE_NEGEDGE_CH0_BIT  BIT1
#define HAL_CAPTURE_PULSE_POSEDGE_CH1_BIT  BIT2
#define HAL_CAPTURE_PULSE_NEGEDGE_CH1_BIT  BIT3
#define HAL_CAPTURE_PULSE_CAL_MOD_SEL_BIT  BIT5 | BIT4
#define HAL_CAPTURE_PULSE_INT_CLR_EN_BIT   BIT7
#define HAL_CAPTURE_PULSE_DIRECTION_BIT    BIT8
#define HAL_CAPTURE_PULSE_DIR_LASTTURN_BIT BIT9
#define HAL_CAPTURE_PULSE_QUAD_MOD_SEL_BIT BIT13 | BIT12
#define HAL_CAPTURE_PULSE_CNT_INT_FALG_BIT BIT14
#define HAL_CAPTURE_PULSE_CNT_INT_CLR_BIT  BIT15
#define HAL_CAPTURE_PULSE_CAL_MOD_OFFSET   4
#define HAL_CAPTURE_PULSE_DIRECTION_OFFSET 8

#define HAL_CAPTURE_REG_PULSE_CNT (0x1A << 2)

#define HAL_CAPTURE_REG_LOAD_MODE          (0x1B << 2)
#define HAL_CAPTURE_LOAD_EN_BIT            BIT0
#define HAL_CAPTURE_LOAD_PULSE_BIT         BIT1
#define HAL_CAPTURE_LOAD_MODE_BIT          BIT8
#define HAL_CAPTURE_PULSE_OVERFLOW_INT_BIT BIT12
#define HAL_CAPTURE_PULSE_UNDERLOW_INT_BIT BIT13

#define HAL_CAPTURE_PULSE_CNT_LAST_TURN (0x1C << 2)

#define HAL_CAPTURE_PULSE_CNT_UP (0x1D << 2)

#define HAL_CAPTURE_PULSE_CNT_DN (0x1E << 2)

enum hal_captur_error
{
    HAL_CAPTURE_CHAN_ERR    = 1,
    HAL_CAPTURE_PUL_MOD_ERR = 2,
    HAL_CAPTURE_NO_EDGE     = 3,
    HAL_CAPTURE_SHOT_FAIL   = 4,
    HAL_CAPTURE_PULSE_FAIL  = 5,
    HAL_CAPTURE_PERIOD_FAIL = 6,
};

enum hal_capture_load_type
{
    HAL_CAPTURE_LOAD_CAP   = 0,
    HAL_CAPTURE_LOAD_PULSE = 1,
    HAL_CAPTURE_LOAD_BOTH  = 2,
};

enum hal_capture_pulse_cal_mode
{
    HAL_CAPTURE_PUL_NORMAL_MODE = 0,
    HAL_CAPTURE_PUL_QUAD_MODE   = 1,
    HAL_CAPTURE_PUL_DIR_MODE    = 2,
};

enum hal_capture_pulse_status
{
    HAL_CAPTURE_PUL_STOP    = 0,
    HAL_CAPTURE_PUL_WAIT    = 1,
    HAL_CAPTURE_PUL_REFRESH = 2,
};

enum hal_capture_edge
{
    HAL_CAPTURE_POS_EDGE  = 0,
    HAL_CAPTURE_NEG_EDGE  = 1,
    HAL_CAPTURE_BOTH_EDGE = 2,
};

struct hal_capture_pulse
{
    u64 det_time;
    u32 pulse_num;
    u32 pulse_det;
    u8  pulse_stop;
    u8  pulse_status;
};

struct hal_capture_shot
{
    u32 s_shot;
    u32 p_shot;
    u32 n_shot;
    u32 shot_det;
    u64 det_time;
};

struct hal_capture_dev
{
    u64                      base;
    u8                       cap_en;
    u8                       pul_en;
    u32                      deglitch;
    u32                      clk_freq;
    u32                      hz_to_ns;
    u8                       chan_num;
    u16                      timer_div;
    u16                      pulse_cnt_up;
    u16                      pulse_cnt_dn;
    u8                       pulse_cal_ch;
    u8                       pulse_cal_mod;
    u64                      duty_d[HAL_CAPTURE_MAX_CH];
    u64                      duty_i[HAL_CAPTURE_MAX_CH];
    u64                      period[HAL_CAPTURE_MAX_CH];
    u16                      pul_div[HAL_CAPTURE_MAX_CH];
    u8                       chan_idx[HAL_CAPTURE_MAX_CH];
    u8                       cap_edge[HAL_CAPTURE_MAX_CH];
    u8                       pul_edge[HAL_CAPTURE_MAX_CH];
    u64                      time_out[HAL_CAPTURE_MAX_CH];
    struct hal_capture_shot  shot_cnt[HAL_CAPTURE_MAX_CH];
    struct hal_capture_pulse pulse_cnt[HAL_CAPTURE_MAX_CH];
    u64 (*calbak_get_sys_time)(void);
};

void hal_capture_enable(struct hal_capture_dev *capture_dev, u8 enable);
void hal_capture_pulse_cal_en(struct hal_capture_dev *capture_dev, u8 enable);
int  hal_capture_pulse_bound(struct hal_capture_dev *capture_dev, u16 up, u16 dn);
int  hal_capture_pulse_cal_edge(struct hal_capture_dev *capture_dev, u8 chan, u8 edge);
int  hal_capture_cap_edge_sel(struct hal_capture_dev *capture_dev, u8 chan, u8 edge);
int  hal_capture_init(struct hal_capture_dev *capture_dev);
void hal_capture_deinit(struct hal_capture_dev *capture_dev);
void hal_capture_timer_int_clear(struct hal_capture_dev *capture_dev);
u16  hal_capture_timer_int_flag(struct hal_capture_dev *capture_dev);
void hal_capture_int_clear(struct hal_capture_dev *capture_dev);
u16  hal_capture_int_flag(struct hal_capture_dev *capture_dev);
u8   hal_capture_direction(struct hal_capture_dev *capture_dev);
int  hal_capture_pulse(struct hal_capture_dev *capture_dev, u8 chan);
int  hal_capture_period(struct hal_capture_dev *capture_dev, u8 chan);

#endif
