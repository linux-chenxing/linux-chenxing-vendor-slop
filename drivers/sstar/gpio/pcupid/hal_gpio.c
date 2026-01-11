/*
 * hal_gpio.c - Sigmastar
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

#include <gpio_os.h>
#include <hal_gpio.h>
#include <hal_gpio_common.h>
#include <gpio.h>
#include <padmux.h>
#include <hal_pinmux.h>

#define GPIO_DBG 0
#if GPIO_DBG
#define gpio_err(args...) gpio_print(args)
#else
#define gpio_err(args...)
#endif

typedef struct
{
    u32 reg;
    u16 mask;
} hal_gpio_reg_info;

typedef struct hal_gpio_spe_gpioinfo
{
    U16 pad_id;
    U32 base;
    U16 offset;
    U16 mask;
    U16 val;
} hal_gpio_s_info;

typedef struct hal_gpio_spe_gpiolist
{
    U32                    size;
    const hal_gpio_s_info *gpio;
} hal_gpio_s_list;

#define EMMC_BANK            0x141a00
#define REG_EMMC             0X45 << 1
#define REG_EMMC_MODE_MASK_0 BIT0
#define REG_EMMC_MODE_MASK_1 BIT1
#define REG_EMMC_MODE_MASK_2 BIT2

const hal_gpio_s_info emmc_rst[] = {
    {PAD_EMMC_RST, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_0, BIT1},
    {PAD_EMMC_RST, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_1, BIT5},
    {PAD_EMMC_RST, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_2, BIT9},
};
const hal_gpio_s_info emmc_clk[] = {
    {PAD_EMMC_CLK, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_0, BIT1},
    {PAD_EMMC_CLK, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_1, BIT5},
    {PAD_EMMC_CLK, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_2, BIT9},
};
const hal_gpio_s_info emmc_cmd[] = {
    {PAD_EMMC_CMD, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_0, BIT2},
    {PAD_EMMC_CMD, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_1, BIT6},
    {PAD_EMMC_CMD, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_2, BIT10},
};
const hal_gpio_s_info emmc_ds[] = {
    {PAD_EMMC_DS, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_0, BIT2},
    {PAD_EMMC_DS, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_1, BIT6},
    {PAD_EMMC_DS, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_2, BIT10},
};
const hal_gpio_s_info emmc_d3[] = {
    {PAD_EMMC_D3, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_0, BIT3},
    {PAD_EMMC_D3, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_1, BIT7},
    {PAD_EMMC_D3, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_2, BIT11},
};
const hal_gpio_s_info emmc_d4[] = {
    {PAD_EMMC_D4, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_0, BIT3},
    {PAD_EMMC_D4, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_1, BIT7},
    {PAD_EMMC_D4, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_2, BIT11},
};
const hal_gpio_s_info emmc_d0[] = {
    {PAD_EMMC_D0, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_0, BIT2},
    {PAD_EMMC_D0, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_1, BIT6},
    {PAD_EMMC_D0, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_2, BIT10},
};
const hal_gpio_s_info emmc_d5[] = {
    {PAD_EMMC_D5, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_0, BIT2},
    {PAD_EMMC_D5, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_1, BIT6},
    {PAD_EMMC_D5, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_2, BIT10},
};
const hal_gpio_s_info emmc_d1[] = {
    {PAD_EMMC_D1, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_0, BIT1},
    {PAD_EMMC_D1, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_1, BIT5},
    {PAD_EMMC_D1, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_2, BIT9},
};
const hal_gpio_s_info emmc_d6[] = {
    {PAD_EMMC_D6, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_0, BIT1},
    {PAD_EMMC_D6, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_1, BIT5},
    {PAD_EMMC_D6, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_2, BIT9},
};
const hal_gpio_s_info emmc_d2[] = {
    {PAD_EMMC_D2, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_0, BIT0},
    {PAD_EMMC_D2, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_1, BIT4},
    {PAD_EMMC_D2, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_2, BIT8},
};
const hal_gpio_s_info emmc_d7[] = {
    {PAD_EMMC_D7, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_0, BIT0},
    {PAD_EMMC_D7, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_1, BIT4},
    {PAD_EMMC_D7, EMMC_BANK, REG_EMMC, REG_EMMC_MODE_MASK_2, BIT8},
};

const hal_gpio_s_list EMMCGpioList[] = {
    {(sizeof(emmc_rst) / sizeof(hal_gpio_s_info)), emmc_rst}, {(sizeof(emmc_clk) / sizeof(hal_gpio_s_info)), emmc_clk},
    {(sizeof(emmc_cmd) / sizeof(hal_gpio_s_info)), emmc_cmd}, {(sizeof(emmc_ds) / sizeof(hal_gpio_s_info)), emmc_ds},
    {(sizeof(emmc_d3) / sizeof(hal_gpio_s_info)), emmc_d3},   {(sizeof(emmc_d4) / sizeof(hal_gpio_s_info)), emmc_d4},
    {(sizeof(emmc_d0) / sizeof(hal_gpio_s_info)), emmc_d0},   {(sizeof(emmc_d5) / sizeof(hal_gpio_s_info)), emmc_d5},
    {(sizeof(emmc_d1) / sizeof(hal_gpio_s_info)), emmc_d1},   {(sizeof(emmc_d6) / sizeof(hal_gpio_s_info)), emmc_d6},
    {(sizeof(emmc_d2) / sizeof(hal_gpio_s_info)), emmc_d2},   {(sizeof(emmc_d7) / sizeof(hal_gpio_s_info)), emmc_d7},
};

#ifdef CONFIG_ARM64
u64 gChipBaseAddr    = GPIO_IO_ADDRESS(BASE_REG_RIU_PA + (0x101E00 << 1));
u64 gPmSleepBaseAddr = GPIO_IO_ADDRESS(BASE_REG_RIU_PA + (0x000E00 << 1));
u64 gSarBaseAddr     = GPIO_IO_ADDRESS(BASE_REG_RIU_PA + (0x001400 << 1));
u64 gRIUBaseAddr     = GPIO_IO_ADDRESS(BASE_REG_RIU_PA);

#define HAL_GPIO_CHIPTOP_REG(addr)  (*(volatile u16 *)(uintptr_t)(gChipBaseAddr + (addr << 1)))
#define HAL_GPIO_PM_SLEEP_REG(addr) (*(volatile u16 *)(uintptr_t)(gPmSleepBaseAddr + (addr << 1)))
#define HAL_GPIO_SAR_REG(addr)      (*(volatile u16 *)(uintptr_t)(gSarBaseAddr + (addr << 1)))
#define HAL_GPIO_RIU_REG(addr)      (*(volatile u16 *)(uintptr_t)(gRIUBaseAddr + (addr << 1)))
#else

u32 gChipBaseAddr    = GPIO_IO_ADDRESS(BASE_REG_RIU_PA + (0x101E00 << 1));
u32 gPmSleepBaseAddr = GPIO_IO_ADDRESS(BASE_REG_RIU_PA + (0x000E00 << 1));
u32 gSarBaseAddr     = GPIO_IO_ADDRESS(BASE_REG_RIU_PA + (0x001400 << 1));
u32 gRIUBaseAddr     = GPIO_IO_ADDRESS(BASE_REG_RIU_PA);

#define HAL_GPIO_CHIPTOP_REG(addr)  (*(volatile u16 *)(gChipBaseAddr + (addr << 1)))
#define HAL_GPIO_PM_SLEEP_REG(addr) (*(volatile u16 *)(gPmSleepBaseAddr + (addr << 1)))
#define HAL_GPIO_SAR_REG(addr)      (*(volatile u16 *)(gSarBaseAddr + (addr << 1)))
#define HAL_GPIO_RIU_REG(addr)      (*(volatile u16 *)(gRIUBaseAddr + (addr << 1)))
#endif

#define REG_ALL_PAD_IN 0xA1

static int _pmsleep_to_irq_table[] = {
#ifdef CONFIG_CPU_ARCH_RISCV
    INT_PMSLEEP_PM_GPIO4,     INT_PMSLEEP_PM_GPIO5,     INT_PMSLEEP_PM_PWM1_OUT,  INT_PMSLEEP_PM_I2C_SDA,
    INT_PMSLEEP_PM_PWM0_OUT,  INT_PMSLEEP_PM_I2C_SCL,   INT_PMSLEEP_PM_GPIO1,     INT_PMSLEEP_PM_GPIO3,
    INT_PMSLEEP_PM_UART1_TX,  INT_PMSLEEP_PM_GPIO2,     INT_PMSLEEP_PM_GPIO7,     INT_PMSLEEP_PM_GPIO6,
    INT_PMSLEEP_PM_UART1_RX,  INT_PMSLEEP_PM_ADC00_IN,  INT_PMSLEEP_PM_GPIO0,     INT_PMSLEEP_PM_SAR_GPIO0,
    INT_PMSLEEP_PM_SAR_GPIO1, INT_PMSLEEP_PM_SAR_GPIO2, INT_PMSLEEP_PM_SAR_GPIO3, INT_PMSLEEP_PM_SAR_GPIO4,
#elif defined NO_SUPPORT_INTERRUPT

#else
    INT_PM_GPI_FIQ_PAD_PM_GPIO4,     INT_PM_GPI_FIQ_PAD_PM_GPIO5,     INT_PM_GPI_FIQ_PAD_PM_PWM1_OUT,
    INT_PM_GPI_FIQ_PAD_PM_I2C_SDA,   INT_PM_GPI_FIQ_PAD_PM_PWM0_OUT,  INT_PM_GPI_FIQ_PAD_PM_I2C_SCL,
    INT_PM_GPI_FIQ_PAD_PM_GPIO1,     INT_PM_GPI_FIQ_PAD_PM_GPIO3,     INT_PM_GPI_FIQ_PAD_PM_UART1_TX,
    INT_PM_GPI_FIQ_PAD_PM_GPIO2,     INT_PM_GPI_FIQ_PAD_PM_GPIO7,     INT_PM_GPI_FIQ_PAD_PM_GPIO6,
    INT_PM_GPI_FIQ_PAD_PM_UART1_RX,  INT_PM_GPI_FIQ_PAD_PM_ADC00_IN,  INT_PM_GPI_FIQ_PAD_PM_GPIO0,
    INT_PM_GPI_FIQ_PAD_PM_SAR_GPIO0, INT_PM_GPI_FIQ_PAD_PM_SAR_GPIO1, INT_PM_GPI_FIQ_PAD_PM_SAR_GPIO2,
    INT_PM_GPI_FIQ_PAD_PM_SAR_GPIO3, INT_PM_GPI_FIQ_PAD_PM_SAR_GPIO4,
#endif
};

static int _gpi_to_irq_table[] = {
#ifndef NO_SUPPORT_INTERRUPT
    INT_GPI_FIQ_PAD_UART0_TX,     INT_GPI_FIQ_PAD_PWM_OUT00,    INT_GPI_FIQ_PAD_PWM_OUT01,
    INT_GPI_FIQ_PAD_SPI_CK,       INT_GPI_FIQ_PAD_SPI_HLD,      INT_GPI_FIQ_PAD_SPI_CZ,
    INT_GPI_FIQ_PAD_SPI_WPZ,      INT_GPI_FIQ_PAD_SPI_DI,       INT_GPI_FIQ_PAD_SPI_DO,
    INT_GPI_FIQ_PAD_GPIOE_00,     INT_GPI_FIQ_PAD_GPIOE_01,     INT_GPI_FIQ_PAD_GPIOE_02,
    INT_GPI_FIQ_PAD_GPIOE_03,     INT_GPI_FIQ_PAD_GPIOE_04,     INT_GPI_FIQ_PAD_GPIOE_05,
    INT_GPI_FIQ_PAD_GPIOE_06,     INT_GPI_FIQ_PAD_GPIOE_07,     INT_GPI_FIQ_PAD_GPIOE_08,
    INT_GPI_FIQ_PAD_GPIOE_09,     INT_GPI_FIQ_PAD_GPIOE_10,     INT_GPI_FIQ_PAD_GPIOE_11,
    INT_GPI_FIQ_PAD_GPIOE_12,     INT_GPI_FIQ_PAD_GPIOE_13,     INT_GPI_FIQ_PAD_GPIOE_14,
    INT_GPI_FIQ_PAD_GPIOE_15,     INT_GPI_FIQ_PAD_GPIOE_16,     INT_GPI_FIQ_PAD_GPIOE_17,
    INT_GPI_FIQ_PAD_GPIOE_18,     INT_GPI_FIQ_PAD_GPIOE_19,     INT_GPI_FIQ_PAD_GPIOE_20,
    INT_GPI_FIQ_PAD_GPIOE_21,     INT_GPI_FIQ_PAD_GPIOE_22,     INT_GPI_FIQ_PAD_GPIOE_23,
    INT_GPI_FIQ_PAD_GPIOE_24,     INT_GPI_FIQ_PAD_GPIOE_25,     INT_GPI_FIQ_PAD_GPIOE_26,
    INT_GPI_FIQ_PAD_GPIOE_27,     INT_GPI_FIQ_PAD_GPIOE_28,     INT_GPI_FIQ_PAD_GPIOA_00,
    INT_GPI_FIQ_PAD_GPIOA_01,     INT_GPI_FIQ_PAD_GPIOA_02,     INT_GPI_FIQ_PAD_GPIOA_03,
    INT_GPI_FIQ_PAD_GPIOA_04,     INT_GPI_FIQ_PAD_GPIOA_05,     INT_GPI_FIQ_PAD_GPIOA_06,
    INT_GPI_FIQ_PAD_GPIOA_07,     INT_GPI_FIQ_PAD_GPIOA_08,     INT_GPI_FIQ_PAD_GPIOA_09,
    INT_GPI_FIQ_PAD_GPIOA_10,     INT_GPI_FIQ_PAD_GPIOA_11,     INT_GPI_FIQ_PAD_EMMC_RST,
    INT_GPI_FIQ_PAD_EMMC_CLK,     INT_GPI_FIQ_PAD_EMMC_CMD,     INT_GPI_FIQ_PAD_EMMC_DS,
    INT_GPI_FIQ_PAD_EMMC_D3,      INT_GPI_FIQ_PAD_EMMC_D4,      INT_GPI_FIQ_PAD_EMMC_D0,
    INT_GPI_FIQ_PAD_EMMC_D5,      INT_GPI_FIQ_PAD_EMMC_D1,      INT_GPI_FIQ_PAD_EMMC_D6,
    INT_GPI_FIQ_PAD_EMMC_D2,      INT_GPI_FIQ_PAD_EMMC_D7,      INT_GPI_FIQ_PAD_GPIOA_12,
    INT_GPI_FIQ_PAD_GPIOA_13,     INT_GPI_FIQ_PAD_GPIOA_14,     INT_GPI_FIQ_PAD_GPIOA_15,
    INT_GPI_FIQ_PAD_GPIOA_16,     INT_GPI_FIQ_PAD_GPIOA_17,     INT_GPI_FIQ_PAD_GPIOA_18,
    INT_GPI_FIQ_PAD_GPIOA_19,     INT_GPI_FIQ_PAD_GPIOB_00,     INT_GPI_FIQ_PAD_GPIOB_01,
    INT_GPI_FIQ_PAD_GPIOB_02,     INT_GPI_FIQ_PAD_GPIOB_03,     INT_GPI_FIQ_PAD_GPIOB_04,
    INT_GPI_FIQ_PAD_GPIOB_05,     INT_GPI_FIQ_PAD_GPIOB_06,     INT_GPI_FIQ_PAD_GPIOB_07,
    INT_GPI_FIQ_PAD_GPIOB_08,     INT_GPI_FIQ_PAD_OUTP_RX0_CH0, INT_GPI_FIQ_PAD_OUTN_RX0_CH0,
    INT_GPI_FIQ_PAD_OUTP_RX0_CH1, INT_GPI_FIQ_PAD_OUTN_RX0_CH1, INT_GPI_FIQ_PAD_OUTP_RX0_CH2,
    INT_GPI_FIQ_PAD_OUTN_RX0_CH2, INT_GPI_FIQ_PAD_OUTP_RX0_CH3, INT_GPI_FIQ_PAD_OUTN_RX0_CH3,
    INT_GPI_FIQ_PAD_GPIOC_00,     INT_GPI_FIQ_PAD_GPIOC_01,     INT_GPI_FIQ_PAD_GPIOC_02,
    INT_GPI_FIQ_PAD_GPIOC_03,     INT_GPI_FIQ_PAD_GPIOC_04,     INT_GPI_FIQ_PAD_GPIOC_05,
    INT_GPI_FIQ_PAD_GPIOC_06,     INT_GPI_FIQ_PAD_GPIOC_07,     INT_GPI_FIQ_PAD_GPIOC_08,
    INT_GPI_FIQ_PAD_OUTP_CH0,     INT_GPI_FIQ_PAD_OUTN_CH0,     INT_GPI_FIQ_PAD_OUTP_CH1,
    INT_GPI_FIQ_PAD_OUTN_CH1,     INT_GPI_FIQ_PAD_OUTP_CH2,     INT_GPI_FIQ_PAD_OUTN_CH2,
    INT_GPI_FIQ_PAD_OUTP_CH3,     INT_GPI_FIQ_PAD_OUTN_CH3,     INT_GPI_FIQ_PAD_OUTP_CH4,
    INT_GPI_FIQ_PAD_OUTN_CH4,     INT_GPI_FIQ_PAD_SAR_ADC0_00,  INT_GPI_FIQ_PAD_SAR_ADC0_01,
    INT_GPI_FIQ_PAD_SAR_ADC0_02,  INT_GPI_FIQ_PAD_SAR_ADC0_03,  INT_GPI_FIQ_PAD_SAR_ADC0_04,
    INT_GPI_FIQ_PAD_SAR_ADC0_05,  INT_GPI_FIQ_PAD_SAR_ADC0_06,  INT_GPI_FIQ_PAD_SAR_ADC0_07,
    INT_GPI_FIQ_PAD_SAR_ADC0_08,  INT_GPI_FIQ_PAD_SAR_ADC0_09,  INT_GPI_FIQ_PAD_SAR_ADC0_10,
    INT_GPI_FIQ_PAD_SAR_ADC0_11,  INT_GPI_FIQ_PAD_SAR_ADC0_12,  INT_GPI_FIQ_PAD_SAR_ADC0_13,
    INT_GPI_FIQ_PAD_SAR_ADC0_14,  INT_GPI_FIQ_PAD_PWM_ADC01,    INT_GPI_FIQ_PAD_PWM_ADC00,
    INT_GPI_FIQ_PAD_GPIOD_01,     INT_GPI_FIQ_PAD_GPIOD_02,     INT_GPI_FIQ_PAD_GPIOD_03,
    INT_GPI_FIQ_PAD_GPIOD_00,     INT_GPI_FIQ_PAD_UART0_RX,
#endif
};

void hal_gpio_init(void)
{
    HAL_GPIO_CHIPTOP_REG(REG_ALL_PAD_IN) &= ~(BIT0 | BIT1);
}

void hal_gpio_pad_set(u8 gpio_index)
{
    hal_gpio_pad_set_val(gpio_index, PINMUX_FOR_GPIO_MODE);
}

void hal_gpio_pad_clr(u8 gpio_index)
{
    hal_gpio_pad_clr_val(gpio_index, PINMUX_FOR_GPIO_MODE);
}

u8 hal_gpio_padgroupmode_set(u32 pad_mode)
{
    return hal_gpio_pad_set_mode(pad_mode);
}

u8 hal_gpio_pad_val_set(u8 gpio_index, u32 pad_mode)
{
    return hal_gpio_pad_set_val((u32)gpio_index, pad_mode);
}

u8 hal_gpio_pad_val_get(u8 gpio_index, u32 *pad_mode)
{
    return hal_gpio_pad_get_val((u32)gpio_index, pad_mode);
}

void hal_gpio_vol_val_set(u8 group, u32 mode)
{
    hal_gpio_set_vol((u32)group, mode);
}

u8 hal_gpio_pad_val_check(u8 gpio_index, u32 pad_mode)
{
    return hal_gpio_pad_check_val((u32)gpio_index, pad_mode);
}

u8 hal_gpio_pad_oen(u8 gpio_index)
{
    u32 pad_mode;
    if (gpio_index >= GPIO_NR)
    {
        return 1;
    }
    hal_gpio_pad_get_val(gpio_index, &pad_mode);
    if (pad_mode == PINMUX_FOR_GPIO_MODE)
    {
        HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_oen) &= (~gpio_table[gpio_index].m_oen);
        return 0;
    }
    else
    {
        gpio_err("GPIO[%d] not in GPIO MODE\n", gpio_index);
        return 1;
    }
}

u8 hal_gpio_pad_odn(u8 gpio_index)
{
    u32 pad_mode;
    if (gpio_index >= GPIO_NR)
    {
        return 1;
    }
    hal_gpio_pad_get_val(gpio_index, &pad_mode);
    if (pad_mode == PINMUX_FOR_GPIO_MODE)
    {
        HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_oen) |= gpio_table[gpio_index].m_oen;
        return 0;
    }
    else
    {
        gpio_err("GPIO[%d] not in GPIO MODE\n", gpio_index);
        return 1;
    }
}

u8 hal_gpio_pad_level(u8 gpio_index, u8 *pad_level)
{
    if (gpio_index >= GPIO_NR)
    {
        return 1;
    }
    *pad_level = ((HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_in) & gpio_table[gpio_index].m_in) ? 1 : 0);
    return 0;
}

u8 hal_gpio_pad_in_out(u8 gpio_index, u8 *pad_in_out)
{
    u32 pad_mode;
    if (gpio_index >= GPIO_NR)
    {
        return 1;
    }
    hal_gpio_pad_get_val(gpio_index, &pad_mode);
    if (pad_mode == PINMUX_FOR_GPIO_MODE)
    {
        *pad_in_out = ((HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_oen) & gpio_table[gpio_index].m_oen) ? 1 : 0);
        return 0;
    }
    else
    {
        gpio_err("GPIO[%d] not in GPIO MODE\n", gpio_index);
        return 1;
    }
}

u8 hal_gpio_pull_high(u8 gpio_index)
{
    u32 pad_mode;
    if (gpio_index >= GPIO_NR)
    {
        return 1;
    }
    hal_gpio_pad_get_val(gpio_index, &pad_mode);
    if (pad_mode == PINMUX_FOR_GPIO_MODE)
    {
        HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_out) |= gpio_table[gpio_index].m_out;
        return 0;
    }
    else
    {
        gpio_err("GPIO[%d] not in GPIO MODE\n", gpio_index);
        return 1;
    }
}

u8 hal_gpio_pull_low(u8 gpio_index)
{
    u32 pad_mode;
    if (gpio_index >= GPIO_NR)
    {
        return 1;
    }
    hal_gpio_pad_get_val(gpio_index, &pad_mode);
    if (pad_mode == PINMUX_FOR_GPIO_MODE)
    {
        HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_out) &= (~gpio_table[gpio_index].m_out);
        return 0;
    }
    else
    {
        gpio_err("GPIO[%d] not in GPIO MODE\n", gpio_index);
        return 1;
    }
}

u8 hal_gpio_pull_up(u8 gpio_index)
{
    if (gpio_index >= GPIO_NR)
    {
        return 1;
    }
    else if (gpio_table[gpio_index].r_pe)
    {
        HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_pe) |= gpio_table[gpio_index].m_pe;
        if (gpio_table[gpio_index].r_ps)
        {
            HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_ps) |= gpio_table[gpio_index].m_ps;
        }
    }
    else
    {
        return 1; // no support pull up
    }
    return 0;
}

u8 hal_gpio_pull_down(u8 gpio_index)
{
    if (gpio_index >= GPIO_NR)
    {
        return 1;
    }
    else if (gpio_table[gpio_index].r_pe)
    {
        HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_pe) |= gpio_table[gpio_index].m_pe;
        if (gpio_table[gpio_index].r_ps)
        {
            HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_ps) &= ~gpio_table[gpio_index].m_ps;
        }
    }
    else
    {
        return 1; // no support pull down
    }
    return 0;
}

u8 hal_gpio_pull_off(u8 gpio_index)
{
    if (gpio_index >= GPIO_NR)
    {
        return 1;
    }
    else if (gpio_table[gpio_index].r_pe)
    {
        HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_pe) &= ~gpio_table[gpio_index].m_pe;
    }
    else
    {
        return 1; // no support pull enable
    }
    return 0;
}

u8 hal_gpio_pull_status(u8 gpio_index, u8 *pull_status)
{
    if (gpio_index >= GPIO_NR)
    {
        return 1;
    }
    else if (gpio_table[gpio_index].r_pe)
    {
        if (HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_pe) & gpio_table[gpio_index].m_pe)
        {
            if (HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_ps) & gpio_table[gpio_index].m_ps)
                *pull_status = MHAL_PULL_UP;
            else
                *pull_status = MHAL_PULL_DOWN;
        }
        else
            *pull_status = MHAL_PULL_OFF;
    }
    else
    {
        return 1;
    }
    return 0;
}

u8 hal_gpio_set_high(u8 gpio_index)
{
    u32 pad_mode;
    if (gpio_index >= GPIO_NR)
    {
        return 1;
    }
    hal_gpio_pad_get_val(gpio_index, &pad_mode);
    if (pad_mode == PINMUX_FOR_GPIO_MODE)
    {
        HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_oen) &= (~gpio_table[gpio_index].m_oen);
        HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_out) |= gpio_table[gpio_index].m_out;
        return 0;
    }
    else
    {
        gpio_err("GPIO[%d] not in GPIO MODE\n", gpio_index);
        return 1;
    }
}

u8 hal_gpio_set_low(u8 gpio_index)
{
    u32 pad_mode;
    if (gpio_index >= GPIO_NR)
    {
        return 1;
    }
    hal_gpio_pad_get_val(gpio_index, &pad_mode);
    if (pad_mode == PINMUX_FOR_GPIO_MODE)
    {
        HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_oen) &= (~gpio_table[gpio_index].m_oen);
        HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_out) &= (~gpio_table[gpio_index].m_out);
        return 0;
    }
    else
    {
        gpio_err("GPIO[%d] not in GPIO MODE\n", gpio_index);
        return 1;
    }
}

u8 hal_gpio_drv_set(u8 gpio_index, u8 level)
{
    u8  lsb  = 0;
    u16 mask = 0;
    u8  i;
    u16 level_bit;
    u16 pad_bit;
    u32 addr_sd;

    if (gpio_index >= GPIO_NR)
    {
        return 1;
    }
    else if (gpio_table[gpio_index].r_drv)
    {
        mask = gpio_table[gpio_index].m_drv;

        if (!mask)
        {
            return 1;
        }

        // Calculate LSB by dichotomy
        if ((mask & 0xFF) == 0)
        {
            mask >>= 8;
            lsb += 8;
        }
        if ((mask & 0xF) == 0)
        {
            mask >>= 4;
            lsb += 4;
        }
        if ((mask & 0x3) == 0)
        {
            mask >>= 2;
            lsb += 2;
        }
        if ((mask & 0x1) == 0)
        {
            lsb += 1;
        }

        if (level > (gpio_table[gpio_index].m_drv >> lsb))
        {
            return 1;
        }
        HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_drv) &= ~gpio_table[gpio_index].m_drv;
        HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_drv) |= ((level << lsb) & gpio_table[gpio_index].m_drv);
    }
    else if ((gpio_index >= PAD_EMMC_RST) && (gpio_index <= PAD_EMMC_D7))
    {
        for (i = 0; i < EMMCGpioList[gpio_index - PAD_EMMC_RST].size; i++)
        {
            level_bit = EMMCGpioList[gpio_index - PAD_EMMC_RST].gpio[i].mask;
            pad_bit   = EMMCGpioList[gpio_index - PAD_EMMC_RST].gpio[i].val;
            addr_sd   = EMMCGpioList[gpio_index - PAD_EMMC_RST].gpio[i].offset
                      + EMMCGpioList[gpio_index - PAD_EMMC_RST].gpio[i].base;
            ((level & level_bit) == level_bit) ? (HAL_GPIO_RIU_REG(addr_sd) |= pad_bit)
                                               : (HAL_GPIO_RIU_REG(addr_sd) &= ~pad_bit);
        }
    }
    else
    {
        return 1; // no support set driving
    }
    return 0;
}

u8 hal_gpio_drv_get(u8 gpio_index, u8 *level)
{
    u8  bit  = 0;
    u16 val  = 0;
    u16 mask = 0;

    if (gpio_index >= GPIO_NR)
    {
        return 1;
    }
    if (gpio_table[gpio_index].r_drv)
    {
        val  = (HAL_GPIO_RIU_REG(gpio_table[gpio_index].r_drv) & gpio_table[gpio_index].m_drv);
        mask = gpio_table[gpio_index].m_drv;

        while (mask != 0)
        {
            if (!(mask & BIT0))
            {
                val >>= 1;
            }
            else
            {
                *level |= ((val & BIT0) << bit);
                val >>= 1;
                bit++;
            }
            mask >>= 1;
        }
    }
    else
    {
        return 1;
    }
    return 0;
}

int hal_gpio_pm_to_irq(u8 gpio_index)
{
    if ((gpio_index >= PAD_PM_GPIO4) && (gpio_index <= PAD_PM_SAR_GPIO4))
    {
        return _pmsleep_to_irq_table[gpio_index - PAD_PM_GPIO4];
    }
    else
    {
        return -1;
    }
}

int hal_gpio_gpi_to_irq(u8 gpio_index)
{
    if ((gpio_index >= PAD_UART0_TX) && gpio_index <= PAD_UART0_RX)
    {
        return _gpi_to_irq_table[gpio_index - PAD_UART0_TX];
    }
    else
    {
        return -1;
    }
}

u8 hal_gpio_get_check_count(void)
{
    return hal_gpio_pad_check_info_count();
}

void *hal_gpio_get_check_info(u8 index)
{
    return hal_gpio_pad_check_info_get(index);
}

u8 hal_gpio_name_to_num(u8 *p_name, u8 *gpio_index)
{
    u8 index;
    for (index = 0; index < gpio_table_size; index++)
    {
        if (!strcmp((const char *)gpio_table[index].p_name, (const char *)p_name))
        {
            *gpio_index = index;
            return 0;
        }
    }
    return 1;
}

u8 hal_gpio_num_to_name(u8 gpio_index, const u8 **p_name)
{
    if (gpio_index >= GPIO_NR)
    {
        p_name = NULL;
        return 1;
    }
    *p_name = gpio_table[gpio_index].p_name;
    return 0;
}

u8 hal_gpio_padmode_to_val(u8 *p_mode, u32 *mode_to_val)
{
    return hal_gpio_padmux_to_val(p_mode, mode_to_val);
}

u32 *hal_gpio_padmode_to_padindex(u32 mode)
{
    return hal_gpio_padmdoe_to_padindex(mode);
}

u8 hal_gpio_get_reg_cfg(u8 gpio_index, void *reg_cfg)
{
    hal_gpio_reg_info *reg_info = (hal_gpio_reg_info *)reg_cfg;

    if (gpio_index >= GPIO_NR)
    {
        return 1;
    }

    reg_info->reg  = gpio_table[gpio_index].r_out;
    reg_info->mask = gpio_table[gpio_index].m_out;

    return 0;
}
