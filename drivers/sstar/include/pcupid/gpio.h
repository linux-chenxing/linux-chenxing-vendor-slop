/*
 * gpio.h - Sigmastar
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

#ifndef _GPIO_H_
#define _GPIO_H_

#define PAD_UART0_TX     0
#define PAD_PWM_OUT00    1
#define PAD_PWM_OUT01    2
#define PAD_SPI_CK       3
#define PAD_SPI_HLD      4
#define PAD_SPI_CZ       5
#define PAD_SPI_WPZ      6
#define PAD_SPI_DI       7
#define PAD_SPI_DO       8
#define PAD_GPIOE_00     9
#define PAD_GPIOE_01     10
#define PAD_GPIOE_02     11
#define PAD_GPIOE_03     12
#define PAD_GPIOE_04     13
#define PAD_GPIOE_05     14
#define PAD_GPIOE_06     15
#define PAD_GPIOE_07     16
#define PAD_GPIOE_08     17
#define PAD_GPIOE_09     18
#define PAD_GPIOE_10     19
#define PAD_GPIOE_11     20
#define PAD_GPIOE_12     21
#define PAD_GPIOE_13     22
#define PAD_GPIOE_14     23
#define PAD_GPIOE_15     24
#define PAD_GPIOE_16     25
#define PAD_GPIOE_17     26
#define PAD_GPIOE_18     27
#define PAD_GPIOE_19     28
#define PAD_GPIOE_20     29
#define PAD_GPIOE_21     30
#define PAD_GPIOE_22     31
#define PAD_GPIOE_23     32
#define PAD_GPIOE_24     33
#define PAD_GPIOE_25     34
#define PAD_GPIOE_26     35
#define PAD_GPIOE_27     36
#define PAD_GPIOE_28     37
#define PAD_GPIOA_00     38
#define PAD_GPIOA_01     39
#define PAD_GPIOA_02     40
#define PAD_GPIOA_03     41
#define PAD_GPIOA_04     42
#define PAD_GPIOA_05     43
#define PAD_GPIOA_06     44
#define PAD_GPIOA_07     45
#define PAD_GPIOA_08     46
#define PAD_GPIOA_09     47
#define PAD_GPIOA_10     48
#define PAD_GPIOA_11     49
#define PAD_EMMC_RST     50
#define PAD_EMMC_CLK     51
#define PAD_EMMC_CMD     52
#define PAD_EMMC_DS      53
#define PAD_EMMC_D3      54
#define PAD_EMMC_D4      55
#define PAD_EMMC_D0      56
#define PAD_EMMC_D5      57
#define PAD_EMMC_D1      58
#define PAD_EMMC_D6      59
#define PAD_EMMC_D2      60
#define PAD_EMMC_D7      61
#define PAD_GPIOA_12     62
#define PAD_GPIOA_13     63
#define PAD_GPIOA_14     64
#define PAD_GPIOA_15     65
#define PAD_GPIOA_16     66
#define PAD_GPIOA_17     67
#define PAD_GPIOA_18     68
#define PAD_GPIOA_19     69
#define PAD_GPIOB_00     70
#define PAD_GPIOB_01     71
#define PAD_GPIOB_02     72
#define PAD_GPIOB_03     73
#define PAD_GPIOB_04     74
#define PAD_GPIOB_05     75
#define PAD_GPIOB_06     76
#define PAD_GPIOB_07     77
#define PAD_GPIOB_08     78
#define PAD_OUTP_RX0_CH0 79
#define PAD_OUTN_RX0_CH0 80
#define PAD_OUTP_RX0_CH1 81
#define PAD_OUTN_RX0_CH1 82
#define PAD_OUTP_RX0_CH2 83
#define PAD_OUTN_RX0_CH2 84
#define PAD_OUTP_RX0_CH3 85
#define PAD_OUTN_RX0_CH3 86
#define PAD_GPIOC_00     87
#define PAD_GPIOC_01     88
#define PAD_GPIOC_02     89
#define PAD_GPIOC_03     90
#define PAD_GPIOC_04     91
#define PAD_GPIOC_05     92
#define PAD_GPIOC_06     93
#define PAD_GPIOC_07     94
#define PAD_GPIOC_08     95
#define PAD_OUTP_CH0     96
#define PAD_OUTN_CH0     97
#define PAD_OUTP_CH1     98
#define PAD_OUTN_CH1     99
#define PAD_OUTP_CH2     100
#define PAD_OUTN_CH2     101
#define PAD_OUTP_CH3     102
#define PAD_OUTN_CH3     103
#define PAD_OUTP_CH4     104
#define PAD_OUTN_CH4     105
#define PAD_SAR_ADC0_00  106
#define PAD_SAR_ADC0_01  107
#define PAD_SAR_ADC0_02  108
#define PAD_SAR_ADC0_03  109
#define PAD_SAR_ADC0_04  110
#define PAD_SAR_ADC0_05  111
#define PAD_SAR_ADC0_06  112
#define PAD_SAR_ADC0_07  113
#define PAD_SAR_ADC0_08  114
#define PAD_SAR_ADC0_09  115
#define PAD_SAR_ADC0_10  116
#define PAD_SAR_ADC0_11  117
#define PAD_SAR_ADC0_12  118
#define PAD_SAR_ADC0_13  119
#define PAD_SAR_ADC0_14  120
#define PAD_PWM_ADC01    121
#define PAD_PWM_ADC00    122
#define PAD_GPIOD_01     123
#define PAD_GPIOD_02     124
#define PAD_GPIOD_03     125
#define PAD_GPIOD_00     126
#define PAD_UART0_RX     127
#define PAD_PM_GPIO4     128
#define PAD_PM_GPIO5     129
#define PAD_PM_PWM1_OUT  130
#define PAD_PM_I2C_SDA   131
#define PAD_PM_PWM0_OUT  132
#define PAD_PM_I2C_SCL   133
#define PAD_PM_GPIO1     134
#define PAD_PM_GPIO3     135
#define PAD_PM_UART1_TX  136
#define PAD_PM_GPIO2     137
#define PAD_PM_GPIO7     138
#define PAD_PM_GPIO6     139
#define PAD_PM_UART1_RX  140
#define PAD_PM_ADC00_IN  141
#define PAD_PM_GPIO0     142
#define PAD_PM_SAR_GPIO0 143
#define PAD_PM_SAR_GPIO1 144
#define PAD_PM_SAR_GPIO2 145
#define PAD_PM_SAR_GPIO3 146
#define PAD_PM_SAR_GPIO4 147

#define GPIO_NR     148
#define PAD_UNKNOWN 0xFFFF

#define PAD_PM_START  PAD_PM_GPIO4
#define PAD_PM_END    PAD_PM_SAR_GPIO4
#define PAD_PM_NR     (PAD_PM_END - PAD_PM_START + 1)
#define PAD_SAR_START PAD_PM_SAR_GPIO0
#define PAD_SAR_NR    (5)

#endif /* _GPIO_H_ */
