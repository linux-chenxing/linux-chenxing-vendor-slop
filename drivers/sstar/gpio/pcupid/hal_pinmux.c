/*
 * hal_pinmux.c- Sigmastar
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

#include <padmux.h>
#include <gpio.h>
#include <hal_pinmux.h>

#define BASE_RIU_PA GPIO_IO_ADDRESS(BASE_REG_RIU_PA)

#define PM_PADTOP_BANK 0x003F00
#define CHIPTOP_BANK   0x101E00
#define PADTOP_BANK    0x103C00
#define PADGPIO_BANK   0x103E00
#define PM_SAR_BANK    0x001400
#define PADGPIO2_BANK  0x110400
#define PMSLEEP_BANK   0x000E00
#define MIPI1_BANK     0x153400
#define MIPI2_BANK     0x153F00
#define EMMC_BANK      0x141A00

#define GET_BASE_ADDR_BY_BANK(x, y) ((x) + ((y) << 1))
#define _RIUA_8BIT(bank, offset)    GET_BASE_ADDR_BY_BANK(BASE_RIU_PA, bank) + (((offset) & ~1) << 1) + ((offset)&1)
#define _RIUA_16BIT(bank, offset)   GET_BASE_ADDR_BY_BANK(BASE_RIU_PA, bank) + ((offset) << 2)

// PADMUX MASK MARCO START
#define REG_RISCV_EJ_MODE                 0x78
#define REG_RISCV_EJ_MODE_MASK            BIT6 | BIT7
#define REG_PM_UART0_MODE                 0x59
#define REG_PM_UART0_MODE_MASK            BIT8 | BIT9 | BIT10 | BIT11
#define REG_PM_IR_IN_MODE                 0x62
#define REG_PM_IR_IN_MODE_MASK            BIT0 | BIT1
#define REG_PM_I2CM0_MODE                 0x50
#define REG_PM_I2CM0_MODE_MASK            BIT0
#define REG_PM_PWM0_MODE                  0x51
#define REG_PM_PWM0_MODE_MASK             BIT0 | BIT1
#define REG_PM_PWM1_MODE                  0x51
#define REG_PM_PWM1_MODE_MASK             BIT2 | BIT3
#define REG_PM_ADC_INT_MODE               0x75
#define REG_PM_ADC_INT_MODE_MASK          BIT4 | BIT5
#define REG_ETH_MODE                      0x6e
#define REG_ETH_MODE_MASK                 BIT0 | BIT1
#define REG_ETH_LED_MODE                  0x6f
#define REG_ETH_LED_MODE_MASK             BIT8 | BIT9
#define REG_QSPI1_MODE                    0x37
#define REG_QSPI1_MODE_MASK               BIT1 | BIT2
#define REG_QSPI1CSZ2_MODE                0x7d
#define REG_QSPI1CSZ2_MODE_MASK           BIT1 | BIT2
#define REG_ETH1_MODE                     0x6e
#define REG_ETH1_MODE_MASK                BIT4 | BIT5
#define REG_TEST_IN_MODE                  0x24
#define REG_TEST_IN_MODE_MASK             BIT0 | BIT1
#define REG_TEST_OUT_MODE                 0x24
#define REG_TEST_OUT_MODE_MASK            BIT0 | BIT1
#define REG_EJ_MODE                       0x60
#define REG_EJ_MODE_MASK                  BIT7 | BIT8
#define REG_PM_FUART_MODE                 0x71
#define REG_PM_FUART_MODE_MASK            BIT2 | BIT3
#define REG_FUART_MODE                    0x6e
#define REG_FUART_MODE_MASK               BIT8 | BIT9
#define REG_FUART_2W_MODE                 0x6e
#define REG_FUART_2W_MODE_MASK            BIT12 | BIT13
#define REG_UART0_MODE                    0x6d
#define REG_UART0_MODE_MASK               BIT0 | BIT1
#define REG_FUART1_MODE                   0x6f
#define REG_FUART1_MODE_MASK              BIT3 | BIT4
#define REG_FUART1_2W_MODE                0x6e
#define REG_FUART1_2W_MODE_MASK           BIT6 | BIT7
#define REG_FUART2_MODE                   0x6f
#define REG_FUART2_MODE_MASK              BIT5 | BIT6
#define REG_FUART2_2W_MODE                0x70
#define REG_FUART2_2W_MODE_MASK           BIT2 | BIT3
#define REG_FUART3_MODE                   0x74
#define REG_FUART3_MODE_MASK              BIT2 | BIT3
#define REG_FUART3_2W_MODE                0x70
#define REG_FUART3_2W_MODE_MASK           BIT14 | BIT15
#define REG_UART4_MODE                    0x49
#define REG_UART4_MODE_MASK               BIT0 | BIT1 | BIT2
#define REG_UART5_MODE                    0x49
#define REG_UART5_MODE_MASK               BIT4 | BIT5 | BIT6
#define REG_UART6_MODE                    0x49
#define REG_UART6_MODE_MASK               BIT12 | BIT13 | BIT14
#define REG_UART7_MODE                    0x4a
#define REG_UART7_MODE_MASK               BIT2 | BIT3 | BIT4
#define REG_UART8_MODE                    0x4a
#define REG_UART8_MODE_MASK               BIT5 | BIT6
#define REG_I2C0_MODE                     0x6f
#define REG_I2C0_MODE_MASK                BIT0 | BIT1 | BIT2
#define REG_I2C1_MODE                     0x53
#define REG_I2C1_MODE_MASK                BIT0 | BIT1 | BIT2
#define REG_I2C1_1TO2_MODE                0x71
#define REG_I2C1_1TO2_MODE_MASK           BIT7
#define REG_I2C2_MODE                     0x3f
#define REG_I2C2_MODE_MASK                BIT8 | BIT9
#define REG_I2C3_MODE                     0x73
#define REG_I2C3_MODE_MASK                BIT0 | BIT1 | BIT2
#define REG_I2C4_MODE                     0x3f
#define REG_I2C4_MODE_MASK                BIT12 | BIT13
#define REG_MSPI0_MODE                    0x6c
#define REG_MSPI0_MODE_MASK               BIT4 | BIT5 | BIT6
#define REG_MSPI0_CZ1_MODE                0x6c
#define REG_MSPI0_CZ1_MODE_MASK           BIT0 | BIT1
#define REG_MSPI1_MODE                    0x7c
#define REG_MSPI1_MODE_MASK               BIT4 | BIT5 | BIT6
#define REG_MSPI1_CZ1_MODE                0x7c
#define REG_MSPI1_CZ1_MODE_MASK           BIT2 | BIT3
#define REG_EMMC8B_BOOT_MODE              0x61
#define REG_EMMC8B_BOOT_MODE_MASK         BIT14
#define REG_EMMC4B_BOOT_MODE              0x61
#define REG_EMMC4B_BOOT_MODE_MASK         BIT12
#define REG_FCIE_SD_MODE                  0x49
#define REG_FCIE_SD_MODE_MASK             BIT7
#define REG_SD_BOOT_MODE                  0x49
#define REG_SD_BOOT_MODE_MASK             BIT15
#define REG_SDIO_MODE                     0x49
#define REG_SDIO_MODE_MASK                BIT10 | BIT11
#define REG_SDIO_RSTN_MODE                0x7f
#define REG_SDIO_RSTN_MODE_MASK           BIT14 | BIT15
#define REG_SDIO_CDZ_MODE                 0x68
#define REG_SDIO_CDZ_MODE_MASK            BIT11 | BIT12
#define REG_I2S0_MCK_MODE                 0x50
#define REG_I2S0_MCK_MODE_MASK            BIT13 | BIT14 | BIT15
#define REG_I2S0_RX_MODE                  0x62
#define REG_I2S0_RX_MODE_MASK             BIT8 | BIT9
#define REG_I2S0_TX_MODE                  0x62
#define REG_I2S0_TX_MODE_MASK             BIT12 | BIT13
#define REG_I2S0_RXTX_MODE                0x4f
#define REG_I2S0_RXTX_MODE_MASK           BIT0 | BIT1
#define REG_I2S0_4W_TX_MODE               0x50
#define REG_I2S0_4W_TX_MODE_MASK          BIT6 | BIT7 | BIT8
#define REG_I2S0_6W_MODE                  0x4f
#define REG_I2S0_6W_MODE_MASK             BIT2 | BIT3
#define REG_I2S1_MCK_MODE                 0x50
#define REG_I2S1_MCK_MODE_MASK            BIT2 | BIT3
#define REG_I2S1_RX_MODE                  0x62
#define REG_I2S1_RX_MODE_MASK             BIT14 | BIT15
#define REG_I2S1_TX_MODE                  0x63
#define REG_I2S1_TX_MODE_MASK             BIT2 | BIT3
#define REG_I2S1_RXTX_MODE                0x4f
#define REG_I2S1_RXTX_MODE_MASK           BIT4 | BIT5 | BIT6
#define REG_I2S2_MCK_MODE                 0x51
#define REG_I2S2_MCK_MODE_MASK            BIT10 | BIT11
#define REG_I2S2_RX_MODE                  0x62
#define REG_I2S2_RX_MODE_MASK             BIT10 | BIT11
#define REG_I2S2_TX_MODE                  0x63
#define REG_I2S2_TX_MODE_MASK             BIT12 | BIT13
#define REG_I2S2_RXTX_MODE                0x4f
#define REG_I2S2_RXTX_MODE_MASK           BIT11 | BIT12
#define REG_DMIC_8CH_MODE                 0x60
#define REG_DMIC_8CH_MODE_MASK            BIT0 | BIT1 | BIT2
#define REG_DMIC_6CH_MODE                 0x79
#define REG_DMIC_6CH_MODE_MASK            BIT3 | BIT4 | BIT5
#define REG_DMIC_4CH_MODE                 0x79
#define REG_DMIC_4CH_MODE_MASK            BIT0 | BIT1 | BIT2
#define REG_DMIC_2CH_MODE                 0x79
#define REG_DMIC_2CH_MODE_MASK            BIT8 | BIT9 | BIT10
#define REG_SPDIF_MODE                    0x60
#define REG_SPDIF_MODE_MASK               BIT9 | BIT10 | BIT11
#define REG_MIPI_TX_MODE                  0x64
#define REG_MIPI_TX_MODE_MASK             BIT0 | BIT1 | BIT2
#define REG_MIPI_RX_MODE                  0x69
#define REG_MIPI_RX_MODE_MASK             BIT1 | BIT2 | BIT3
#define REG_SR00_MCLK_MODE                0x6a
#define REG_SR00_MCLK_MODE_MASK           BIT0 | BIT1
#define REG_SR01_MCLK_MODE                0x6a
#define REG_SR01_MCLK_MODE_MASK           BIT2 | BIT3
#define REG_SR00_RST_MODE                 0x54
#define REG_SR00_RST_MODE_MASK            BIT0 | BIT1
#define REG_SR01_RST_MODE                 0x54
#define REG_SR01_RST_MODE_MASK            BIT2 | BIT3
#define REG_BT656_OUT_MODE                0x72
#define REG_BT656_OUT_MODE_MASK           BIT4 | BIT5
#define REG_SR0_MODE                      0x68
#define REG_SR0_MODE_MASK                 BIT14 | BIT15
#define REG_SR0_SYNC_MODE                 0x69
#define REG_SR0_SYNC_MODE_MASK            BIT0
#define REG_SR00_PDN_MODE                 0x51
#define REG_SR00_PDN_MODE_MASK            BIT0 | BIT1
#define REG_SR01_PDN_MODE                 0x51
#define REG_SR01_PDN_MODE_MASK            BIT2 | BIT3
#define REG_BT656_IN_MODE                 0x67
#define REG_BT656_IN_MODE_MASK            BIT13
#define REG_TTL24_MODE                    0x6c
#define REG_TTL24_MODE_MASK               BIT11 | BIT12
#define REG_TTL18_MODE                    0x6c
#define REG_TTL18_MODE_MASK               BIT9 | BIT10
#define REG_TTL16_MODE                    0x6c
#define REG_TTL16_MODE_MASK               BIT13 | BIT14 | BIT15
#define REG_TTL_SRGB8_MODE                0x69
#define REG_TTL_SRGB8_MODE_MASK           BIT9 | BIT10
#define REG_LCD8_MODE                     0x5f
#define REG_LCD8_MODE_MASK                BIT4 | BIT5
#define REG_LCD16_MODE                    0x5f
#define REG_LCD16_MODE_MASK               BIT6 | BIT7
#define REG_LCD18_MODE                    0x5f
#define REG_LCD18_MODE_MASK               BIT8 | BIT9
#define REG_LCD_CS_MODE                   0x5f
#define REG_LCD_CS_MODE_MASK              BIT10 | BIT11
#define REG_LCD_CS2_MODE                  0x5f
#define REG_LCD_CS2_MODE_MASK             BIT12 | BIT13
#define REG_PWM0_MODE                     0x65
#define REG_PWM0_MODE_MASK                BIT0 | BIT1
#define REG_PWM1_MODE                     0x65
#define REG_PWM1_MODE_MASK                BIT4 | BIT5
#define REG_PWM2_MODE                     0x65
#define REG_PWM2_MODE_MASK                BIT8 | BIT9
#define REG_PWM3_MODE                     0x65
#define REG_PWM3_MODE_MASK                BIT12 | BIT13
#define REG_PWM4_MODE                     0x66
#define REG_PWM4_MODE_MASK                BIT0 | BIT1
#define REG_PWM5_MODE                     0x66
#define REG_PWM5_MODE_MASK                BIT4 | BIT5
#define REG_PWM6_MODE                     0x66
#define REG_PWM6_MODE_MASK                BIT8 | BIT9
#define REG_PWM7_MODE                     0x66
#define REG_PWM7_MODE_MASK                BIT12 | BIT13
#define REG_PWM8_MODE                     0x67
#define REG_PWM8_MODE_MASK                BIT0 | BIT1
#define REG_PWM9_MODE                     0x67
#define REG_PWM9_MODE_MASK                BIT4 | BIT5
#define REG_PWM10_MODE                    0x74
#define REG_PWM10_MODE_MASK               BIT0 | BIT1
#define REG_PWM11_MODE                    0x45
#define REG_PWM11_MODE_MASK               BIT8 | BIT9
#define REG_PWM12_MODE                    0x6b
#define REG_PWM12_MODE_MASK               BIT6 | BIT7
#define REG_PWM13_MODE                    0x69
#define REG_PWM13_MODE_MASK               BIT13 | BIT14 | BIT15
#define REG_PWM14_MODE                    0x6b
#define REG_PWM14_MODE_MASK               BIT8 | BIT9 | BIT10
#define REG_PWM15_MODE                    0x6b
#define REG_PWM15_MODE_MASK               BIT11 | BIT12 | BIT13
#define REG_PWM16_MODE                    0x68
#define REG_PWM16_MODE_MASK               BIT6 | BIT7 | BIT8
#define REG_PWM17_MODE                    0x70
#define REG_PWM17_MODE_MASK               BIT12 | BIT13
#define REG_PWMIN0_MODE                   0x5e
#define REG_PWMIN0_MODE_MASK              BIT2 | BIT3
#define REG_PWMIN1_MODE                   0x5e
#define REG_PWMIN1_MODE_MASK              BIT4 | BIT5
#define REG_PWMIN8_MODE                   0x61
#define REG_PWMIN8_MODE_MASK              BIT2 | BIT3
#define REG_PWMIN2_MODE                   0x5e
#define REG_PWMIN2_MODE_MASK              BIT6 | BIT7
#define REG_PWMIN3_MODE                   0x5e
#define REG_PWMIN3_MODE_MASK              BIT8 | BIT9
#define REG_PWMIN9_MODE                   0x61
#define REG_PWMIN9_MODE_MASK              BIT6 | BIT7
#define REG_PWMIN4_MODE                   0x5e
#define REG_PWMIN4_MODE_MASK              BIT10 | BIT11
#define REG_PWMIN5_MODE                   0x5e
#define REG_PWMIN5_MODE_MASK              BIT12 | BIT13
#define REG_PWMIN10_MODE                  0x62
#define REG_PWMIN10_MODE_MASK             BIT2 | BIT3
#define REG_PWMIN6_MODE                   0x5e
#define REG_PWMIN6_MODE_MASK              BIT14 | BIT15
#define REG_PWMIN7_MODE                   0x5f
#define REG_PWMIN7_MODE_MASK              BIT0 | BIT1
#define REG_PWMIN11_MODE                  0x62
#define REG_PWMIN11_MODE_MASK             BIT6 | BIT7
#define REG_PWM_COMP0_MODE                0x70
#define REG_PWM_COMP0_MODE_MASK           BIT8 | BIT9
#define REG_PWM_COMP1_MODE                0x70
#define REG_PWM_COMP1_MODE_MASK           BIT10 | BIT11
#define REG_PWM_COMP2_MODE                0x6f
#define REG_PWM_COMP2_MODE_MASK           BIT10 | BIT11
#define REG_PWM_COMP3_MODE                0x6f
#define REG_PWM_COMP3_MODE_MASK           BIT12 | BIT13
#define REG_PWM_COMP4_MODE                0x6f
#define REG_PWM_COMP4_MODE_MASK           BIT14 | BIT15
#define REG_PWM_COMP5_MODE                0x70
#define REG_PWM_COMP5_MODE_MASK           BIT6 | BIT7
#define REG_PWM_INT_MODE                  0x6b
#define REG_PWM_INT_MODE_MASK             BIT4 | BIT5
#define REG_KEY7X7_MODE                   0x7b
#define REG_KEY7X7_MODE_MASK              BIT5 | BIT6
#define REG_KEY6X6_MODE                   0x7b
#define REG_KEY6X6_MODE_MASK              BIT7
#define REG_KEY5X5_MODE                   0x7b
#define REG_KEY5X5_MODE_MASK              BIT8 | BIT9
#define REG_KEY4X4_MODE                   0x7b
#define REG_KEY4X4_MODE_MASK              BIT10
#define REG_KEY3X3_MODE                   0x7b
#define REG_KEY3X3_MODE_MASK              BIT11 | BIT12
#define REG_IR0_IN_MODE                   0x45
#define REG_IR0_IN_MODE_MASK              BIT4 | BIT5
#define REG_IR1_IN_MODE                   0x45
#define REG_IR1_IN_MODE_MASK              BIT6 | BIT7
#define REG_IR2_IN_MODE                   0x45
#define REG_IR2_IN_MODE_MASK              BIT10 | BIT11
#define REG_IR3_IN_MODE                   0x45
#define REG_IR3_IN_MODE_MASK              BIT12 | BIT13
#define REG_PSPI0_G_MODE                  0x7d
#define REG_PSPI0_G_MODE_MASK             BIT5
#define REG_PSPI0_MODE                    0x7c
#define REG_PSPI0_MODE_MASK               BIT7 | BIT8 | BIT9
#define REG_PSPI0_TE_MODE                 0x7c
#define REG_PSPI0_TE_MODE_MASK            BIT13
#define REG_PSPI0_CS2_MODE                0x7c
#define REG_PSPI0_CS2_MODE_MASK           BIT14
#define REG_PSPI1_G_MODE                  0x7d
#define REG_PSPI1_G_MODE_MASK             BIT6
#define REG_PSPI1_MODE                    0x7c
#define REG_PSPI1_MODE_MASK               BIT10 | BIT11 | BIT12
#define REG_PSPI1_4W_MODE                 0x7d
#define REG_PSPI1_4W_MODE_MASK            BIT8 | BIT9
#define REG_PSPI1_TE_MODE                 0x7d
#define REG_PSPI1_TE_MODE_MASK            BIT3 | BIT4
#define REG_PSPI1_CS2_MODE                0x7c
#define REG_PSPI1_CS2_MODE_MASK           BIT15
#define REG_QSPICSZ2_MODE                 0x7d
#define REG_QSPICSZ2_MODE_MASK            BIT0
#define REG_OTP_TEST                      0x64
#define REG_OTP_TEST_MASK                 BIT8
#define REG_PMADC0_MODE                   0x6a
#define REG_PMADC0_MODE_MASK              BIT2 | BIT6
#define REG_PMADC1_MODE                   0x6b
#define REG_PMADC1_MODE_MASK              BIT2 | BIT6
#define REG_PMADC2_MODE                   0x6c
#define REG_PMADC2_MODE_MASK              BIT2 | BIT6
#define REG_PMADC3_MODE                   0x6d
#define REG_PMADC3_MODE_MASK              BIT2 | BIT6
#define REG_PMADC4_MODE                   0x6e
#define REG_PMADC4_MODE_MASK              BIT2 | BIT6
#define REG_PMADC5_MODE                   0x6f
#define REG_PMADC5_MODE_MASK              BIT2 | BIT6
#define REG_PMADC6_MODE                   0x70
#define REG_PMADC6_MODE_MASK              BIT2 | BIT6
#define REG_PMADC7_MODE                   0x71
#define REG_PMADC7_MODE_MASK              BIT2 | BIT6
#define REG_PMADC8_MODE                   0x72
#define REG_PMADC8_MODE_MASK              BIT2 | BIT6
#define REG_PMADC9_MODE                   0x73
#define REG_PMADC9_MODE_MASK              BIT2 | BIT6
#define REG_PMADC10_MODE                  0x74
#define REG_PMADC10_MODE_MASK             BIT2 | BIT6
#define REG_PMADC11_MODE                  0x75
#define REG_PMADC11_MODE_MASK             BIT2 | BIT6
#define REG_PMADC12_MODE                  0x76
#define REG_PMADC12_MODE_MASK             BIT2 | BIT6
#define REG_PMADC13_MODE                  0x77
#define REG_PMADC13_MODE_MASK             BIT2 | BIT6
#define REG_PMADC14_MODE                  0x78
#define REG_PMADC14_MODE_MASK             BIT2 | BIT6
#define REG_PMADC15_MODE                  0x00
#define REG_PMADC15_MODE_MASK             BIT2 | BIT6
#define REG_PMADC16_MODE                  0x01
#define REG_PMADC16_MODE_MASK             BIT2 | BIT6
#define REG_PMADC17_MODE                  0x02
#define REG_PMADC17_MODE_MASK             BIT2 | BIT6
#define REG_PMADC18_MODE                  0x03
#define REG_PMADC18_MODE_MASK             BIT2 | BIT6
#define REG_PMADC19_MODE                  0x04
#define REG_PMADC19_MODE_MASK             BIT2 | BIT6
#define REG_PMADC20_MODE                  0x0c
#define REG_PMADC20_MODE_MASK             BIT2 | BIT6
#define REG_PMADC21_MODE                  0x07
#define REG_PMADC21_MODE_MASK             BIT2 | BIT6
#define REG_ADC0_MODE                     0x01
#define REG_ADC0_MODE_MASK                BIT2 | BIT9
#define REG_ADC1_MODE                     0x02
#define REG_ADC1_MODE_MASK                BIT2 | BIT9
#define REG_QSPI_PAD_EXT_MODE5            0x27
#define REG_QSPI_PAD_EXT_MODE5_MASK       BIT5
#define REG_QSPI_PAD_EXT_MODE4            0x27
#define REG_QSPI_PAD_EXT_MODE4_MASK       BIT4
#define REG_QSPI_PAD_EXT_MODE3            0x27
#define REG_QSPI_PAD_EXT_MODE3_MASK       BIT3
#define REG_QSPI_PAD_EXT_MODE2            0x27
#define REG_QSPI_PAD_EXT_MODE2_MASK       BIT2
#define REG_QSPI_PAD_EXT_MODE1            0x27
#define REG_QSPI_PAD_EXT_MODE1_MASK       BIT1
#define REG_QSPI_PAD_EXT_MODE0            0x27
#define REG_QSPI_PAD_EXT_MODE0_MASK       BIT0
#define REG_QSPI_MODE                     0x37
#define REG_QSPI_MODE_MASK                BIT0
#define REG_OUTP_RX0_CH0_IE_CLR_MODE      0x70
#define REG_OUTP_RX0_CH0_IE_CLR_MODE_MASK BIT0
#define REG_OUTN_RX0_CH0_IE_CLR_MODE      0x70
#define REG_OUTN_RX0_CH0_IE_CLR_MODE_MASK BIT1
#define REG_OUTP_RX0_CH1_IE_CLR_MODE      0x70
#define REG_OUTP_RX0_CH1_IE_CLR_MODE_MASK BIT2
#define REG_OUTN_RX0_CH1_IE_CLR_MODE      0x70
#define REG_OUTN_RX0_CH1_IE_CLR_MODE_MASK BIT3
#define REG_OUTP_RX0_CH2_IE_CLR_MODE      0x70
#define REG_OUTP_RX0_CH2_IE_CLR_MODE_MASK BIT4
#define REG_OUTN_RX0_CH2_IE_CLR_MODE      0x70
#define REG_OUTN_RX0_CH2_IE_CLR_MODE_MASK BIT5
#define REG_OUTP_RX0_CH3_IE_CLR_MODE      0x70
#define REG_OUTP_RX0_CH3_IE_CLR_MODE_MASK BIT6
#define REG_OUTN_RX0_CH3_IE_CLR_MODE      0x70
#define REG_OUTN_RX0_CH3_IE_CLR_MODE_MASK BIT7
#define REG_OUTP_CH0_IE_CLR_MODE          0x5c
#define REG_OUTP_CH0_IE_CLR_MODE_MASK     BIT0
#define REG_OUTN_CH0_IE_CLR_MODE          0x5c
#define REG_OUTN_CH0_IE_CLR_MODE_MASK     BIT8
#define REG_OUTP_CH1_IE_CLR_MODE          0x5c
#define REG_OUTP_CH1_IE_CLR_MODE_MASK     BIT1
#define REG_OUTN_CH1_IE_CLR_MODE          0x5c
#define REG_OUTN_CH1_IE_CLR_MODE_MASK     BIT9
#define REG_OUTP_CH2_IE_CLR_MODE          0x5c
#define REG_OUTP_CH2_IE_CLR_MODE_MASK     BIT2
#define REG_OUTN_CH2_IE_CLR_MODE          0x5c
#define REG_OUTN_CH2_IE_CLR_MODE_MASK     BIT10
#define REG_OUTP_CH3_IE_CLR_MODE          0x5c
#define REG_OUTP_CH3_IE_CLR_MODE_MASK     BIT3
#define REG_OUTN_CH3_IE_CLR_MODE          0x5c
#define REG_OUTN_CH3_IE_CLR_MODE_MASK     BIT11
#define REG_OUTP_CH4_IE_CLR_MODE          0x5c
#define REG_OUTP_CH4_IE_CLR_MODE_MASK     BIT4
#define REG_OUTN_CH4_IE_CLR_MODE          0x5c
#define REG_OUTN_CH4_IE_CLR_MODE_MASK     BIT12
#define REG_PM_PAD_EXT_MODE14             0x74
#define REG_PM_PAD_EXT_MODE14_MASK        BIT14
#define REG_PM_PAD_EXT_MODE13             0x74
#define REG_PM_PAD_EXT_MODE13_MASK        BIT13
#define REG_PM_PAD_EXT_MODE12             0x74
#define REG_PM_PAD_EXT_MODE12_MASK        BIT12
#define REG_PM_PAD_EXT_MODE11             0x74
#define REG_PM_PAD_EXT_MODE11_MASK        BIT11
#define REG_PM_PAD_EXT_MODE10             0x74
#define REG_PM_PAD_EXT_MODE10_MASK        BIT10
#define REG_PM_PAD_EXT_MODE9              0x74
#define REG_PM_PAD_EXT_MODE9_MASK         BIT9
#define REG_PM_PAD_EXT_MODE8              0x74
#define REG_PM_PAD_EXT_MODE8_MASK         BIT8
#define REG_PM_PAD_EXT_MODE7              0x74
#define REG_PM_PAD_EXT_MODE7_MASK         BIT7
#define REG_PM_PAD_EXT_MODE6              0x74
#define REG_PM_PAD_EXT_MODE6_MASK         BIT6
#define REG_PM_PAD_EXT_MODE5              0x74
#define REG_PM_PAD_EXT_MODE5_MASK         BIT5
#define REG_PM_PAD_EXT_MODE4              0x74
#define REG_PM_PAD_EXT_MODE4_MASK         BIT4
#define REG_PM_PAD_EXT_MODE3              0x74
#define REG_PM_PAD_EXT_MODE3_MASK         BIT3
#define REG_PM_PAD_EXT_MODE2              0x74
#define REG_PM_PAD_EXT_MODE2_MASK         BIT2
#define REG_PM_PAD_EXT_MODE1              0x74
#define REG_PM_PAD_EXT_MODE1_MASK         BIT1
#define REG_PM_PAD_EXT_MODE0              0x74
#define REG_PM_PAD_EXT_MODE0_MASK         BIT0
#define REG_PM_UART_GPIO_EN               0x65
#define REG_PM_UART_GPIO_EN_MASK          BIT4
// PADMUX MASK MARCO END

#define REG_UART0_TX_GPIO_MODE          0x00
#define REG_UART0_TX_GPIO_MODE_MASK     BIT3
#define REG_PWM_OUT00_GPIO_MODE         0x01
#define REG_PWM_OUT00_GPIO_MODE_MASK    BIT3
#define REG_PWM_OUT01_GPIO_MODE         0x02
#define REG_PWM_OUT01_GPIO_MODE_MASK    BIT3
#define REG_SPI_CK_GPIO_MODE            0x03
#define REG_SPI_CK_GPIO_MODE_MASK       BIT3
#define REG_SPI_HLD_GPIO_MODE           0x04
#define REG_SPI_HLD_GPIO_MODE_MASK      BIT3
#define REG_SPI_CZ_GPIO_MODE            0x05
#define REG_SPI_CZ_GPIO_MODE_MASK       BIT3
#define REG_SPI_WPZ_GPIO_MODE           0x06
#define REG_SPI_WPZ_GPIO_MODE_MASK      BIT3
#define REG_SPI_DI_GPIO_MODE            0x07
#define REG_SPI_DI_GPIO_MODE_MASK       BIT3
#define REG_SPI_DO_GPIO_MODE            0x08
#define REG_SPI_DO_GPIO_MODE_MASK       BIT3
#define REG_GPIOE_00_GPIO_MODE          0x09
#define REG_GPIOE_00_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_01_GPIO_MODE          0x0A
#define REG_GPIOE_01_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_02_GPIO_MODE          0x0B
#define REG_GPIOE_02_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_03_GPIO_MODE          0x0C
#define REG_GPIOE_03_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_04_GPIO_MODE          0x0D
#define REG_GPIOE_04_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_05_GPIO_MODE          0x0E
#define REG_GPIOE_05_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_06_GPIO_MODE          0x0F
#define REG_GPIOE_06_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_07_GPIO_MODE          0x10
#define REG_GPIOE_07_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_08_GPIO_MODE          0x11
#define REG_GPIOE_08_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_09_GPIO_MODE          0x12
#define REG_GPIOE_09_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_10_GPIO_MODE          0x13
#define REG_GPIOE_10_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_11_GPIO_MODE          0x14
#define REG_GPIOE_11_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_12_GPIO_MODE          0x15
#define REG_GPIOE_12_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_13_GPIO_MODE          0x16
#define REG_GPIOE_13_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_14_GPIO_MODE          0x17
#define REG_GPIOE_14_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_15_GPIO_MODE          0x18
#define REG_GPIOE_15_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_16_GPIO_MODE          0x19
#define REG_GPIOE_16_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_17_GPIO_MODE          0x1A
#define REG_GPIOE_17_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_18_GPIO_MODE          0x1B
#define REG_GPIOE_18_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_19_GPIO_MODE          0x1C
#define REG_GPIOE_19_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_20_GPIO_MODE          0x1D
#define REG_GPIOE_20_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_21_GPIO_MODE          0x1E
#define REG_GPIOE_21_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_22_GPIO_MODE          0x1F
#define REG_GPIOE_22_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_23_GPIO_MODE          0x20
#define REG_GPIOE_23_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_24_GPIO_MODE          0x21
#define REG_GPIOE_24_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_25_GPIO_MODE          0x22
#define REG_GPIOE_25_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_26_GPIO_MODE          0x23
#define REG_GPIOE_26_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_27_GPIO_MODE          0x24
#define REG_GPIOE_27_GPIO_MODE_MASK     BIT3
#define REG_GPIOE_28_GPIO_MODE          0x25
#define REG_GPIOE_28_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_00_GPIO_MODE          0x26
#define REG_GPIOA_00_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_01_GPIO_MODE          0x27
#define REG_GPIOA_01_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_02_GPIO_MODE          0x28
#define REG_GPIOA_02_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_03_GPIO_MODE          0x29
#define REG_GPIOA_03_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_04_GPIO_MODE          0x2A
#define REG_GPIOA_04_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_05_GPIO_MODE          0x2B
#define REG_GPIOA_05_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_06_GPIO_MODE          0x2C
#define REG_GPIOA_06_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_07_GPIO_MODE          0x2D
#define REG_GPIOA_07_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_08_GPIO_MODE          0x2E
#define REG_GPIOA_08_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_09_GPIO_MODE          0x2F
#define REG_GPIOA_09_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_10_GPIO_MODE          0x30
#define REG_GPIOA_10_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_11_GPIO_MODE          0x31
#define REG_GPIOA_11_GPIO_MODE_MASK     BIT3
#define REG_EMMC_RST_GPIO_MODE          0x32
#define REG_EMMC_RST_GPIO_MODE_MASK     BIT3
#define REG_EMMC_CLK_GPIO_MODE          0x33
#define REG_EMMC_CLK_GPIO_MODE_MASK     BIT3
#define REG_EMMC_CMD_GPIO_MODE          0x34
#define REG_EMMC_CMD_GPIO_MODE_MASK     BIT3
#define REG_EMMC_DS_GPIO_MODE           0x35
#define REG_EMMC_DS_GPIO_MODE_MASK      BIT3
#define REG_EMMC_D3_GPIO_MODE           0x36
#define REG_EMMC_D3_GPIO_MODE_MASK      BIT3
#define REG_EMMC_D4_GPIO_MODE           0x37
#define REG_EMMC_D4_GPIO_MODE_MASK      BIT3
#define REG_EMMC_D0_GPIO_MODE           0x38
#define REG_EMMC_D0_GPIO_MODE_MASK      BIT3
#define REG_EMMC_D5_GPIO_MODE           0x39
#define REG_EMMC_D5_GPIO_MODE_MASK      BIT3
#define REG_EMMC_D1_GPIO_MODE           0x3A
#define REG_EMMC_D1_GPIO_MODE_MASK      BIT3
#define REG_EMMC_D6_GPIO_MODE           0x3B
#define REG_EMMC_D6_GPIO_MODE_MASK      BIT3
#define REG_EMMC_D2_GPIO_MODE           0x3C
#define REG_EMMC_D2_GPIO_MODE_MASK      BIT3
#define REG_EMMC_D7_GPIO_MODE           0x3D
#define REG_EMMC_D7_GPIO_MODE_MASK      BIT3
#define REG_GPIOA_12_GPIO_MODE          0x3E
#define REG_GPIOA_12_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_13_GPIO_MODE          0x3F
#define REG_GPIOA_13_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_14_GPIO_MODE          0x40
#define REG_GPIOA_14_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_15_GPIO_MODE          0x41
#define REG_GPIOA_15_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_16_GPIO_MODE          0x42
#define REG_GPIOA_16_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_17_GPIO_MODE          0x43
#define REG_GPIOA_17_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_18_GPIO_MODE          0x44
#define REG_GPIOA_18_GPIO_MODE_MASK     BIT3
#define REG_GPIOA_19_GPIO_MODE          0x45
#define REG_GPIOA_19_GPIO_MODE_MASK     BIT3
#define REG_GPIOB_00_GPIO_MODE          0x46
#define REG_GPIOB_00_GPIO_MODE_MASK     BIT3
#define REG_GPIOB_01_GPIO_MODE          0x47
#define REG_GPIOB_01_GPIO_MODE_MASK     BIT3
#define REG_GPIOB_02_GPIO_MODE          0x48
#define REG_GPIOB_02_GPIO_MODE_MASK     BIT3
#define REG_GPIOB_03_GPIO_MODE          0x49
#define REG_GPIOB_03_GPIO_MODE_MASK     BIT3
#define REG_GPIOB_04_GPIO_MODE          0x4A
#define REG_GPIOB_04_GPIO_MODE_MASK     BIT3
#define REG_GPIOB_05_GPIO_MODE          0x4B
#define REG_GPIOB_05_GPIO_MODE_MASK     BIT3
#define REG_GPIOB_06_GPIO_MODE          0x4C
#define REG_GPIOB_06_GPIO_MODE_MASK     BIT3
#define REG_GPIOB_07_GPIO_MODE          0x4D
#define REG_GPIOB_07_GPIO_MODE_MASK     BIT3
#define REG_GPIOB_08_GPIO_MODE          0x4E
#define REG_GPIOB_08_GPIO_MODE_MASK     BIT3
#define REG_OUTP_RX0_CH0_GPIO_MODE      0x4F
#define REG_OUTP_RX0_CH0_GPIO_MODE_MASK BIT3
#define REG_OUTN_RX0_CH0_GPIO_MODE      0x50
#define REG_OUTN_RX0_CH0_GPIO_MODE_MASK BIT3
#define REG_OUTP_RX0_CH1_GPIO_MODE      0x51
#define REG_OUTP_RX0_CH1_GPIO_MODE_MASK BIT3
#define REG_OUTN_RX0_CH1_GPIO_MODE      0x52
#define REG_OUTN_RX0_CH1_GPIO_MODE_MASK BIT3
#define REG_OUTP_RX0_CH2_GPIO_MODE      0x53
#define REG_OUTP_RX0_CH2_GPIO_MODE_MASK BIT3
#define REG_OUTN_RX0_CH2_GPIO_MODE      0x54
#define REG_OUTN_RX0_CH2_GPIO_MODE_MASK BIT3
#define REG_OUTP_RX0_CH3_GPIO_MODE      0x55
#define REG_OUTP_RX0_CH3_GPIO_MODE_MASK BIT3
#define REG_OUTN_RX0_CH3_GPIO_MODE      0x56
#define REG_OUTN_RX0_CH3_GPIO_MODE_MASK BIT3
#define REG_GPIOC_00_GPIO_MODE          0x57
#define REG_GPIOC_00_GPIO_MODE_MASK     BIT3
#define REG_GPIOC_01_GPIO_MODE          0x58
#define REG_GPIOC_01_GPIO_MODE_MASK     BIT3
#define REG_GPIOC_02_GPIO_MODE          0x59
#define REG_GPIOC_02_GPIO_MODE_MASK     BIT3
#define REG_GPIOC_03_GPIO_MODE          0x5A
#define REG_GPIOC_03_GPIO_MODE_MASK     BIT3
#define REG_GPIOC_04_GPIO_MODE          0x5B
#define REG_GPIOC_04_GPIO_MODE_MASK     BIT3
#define REG_GPIOC_05_GPIO_MODE          0x5C
#define REG_GPIOC_05_GPIO_MODE_MASK     BIT3
#define REG_GPIOC_06_GPIO_MODE          0x5D
#define REG_GPIOC_06_GPIO_MODE_MASK     BIT3
#define REG_GPIOC_07_GPIO_MODE          0x5E
#define REG_GPIOC_07_GPIO_MODE_MASK     BIT3
#define REG_GPIOC_08_GPIO_MODE          0x5F
#define REG_GPIOC_08_GPIO_MODE_MASK     BIT3
#define REG_OUTP_CH0_GPIO_MODE          0x60
#define REG_OUTP_CH0_GPIO_MODE_MASK     BIT3
#define REG_OUTN_CH0_GPIO_MODE          0x61
#define REG_OUTN_CH0_GPIO_MODE_MASK     BIT3
#define REG_OUTP_CH1_GPIO_MODE          0x62
#define REG_OUTP_CH1_GPIO_MODE_MASK     BIT3
#define REG_OUTN_CH1_GPIO_MODE          0x63
#define REG_OUTN_CH1_GPIO_MODE_MASK     BIT3
#define REG_OUTP_CH2_GPIO_MODE          0x64
#define REG_OUTP_CH2_GPIO_MODE_MASK     BIT3
#define REG_OUTN_CH2_GPIO_MODE          0x65
#define REG_OUTN_CH2_GPIO_MODE_MASK     BIT3
#define REG_OUTP_CH3_GPIO_MODE          0x66
#define REG_OUTP_CH3_GPIO_MODE_MASK     BIT3
#define REG_OUTN_CH3_GPIO_MODE          0x67
#define REG_OUTN_CH3_GPIO_MODE_MASK     BIT3
#define REG_OUTP_CH4_GPIO_MODE          0x68
#define REG_OUTP_CH4_GPIO_MODE_MASK     BIT3
#define REG_OUTN_CH4_GPIO_MODE          0x69
#define REG_OUTN_CH4_GPIO_MODE_MASK     BIT3
#define REG_SAR_ADC0_00_GPIO_MODE       0x6A
#define REG_SAR_ADC0_00_GPIO_MODE_MASK  BIT3
#define REG_SAR_ADC0_01_GPIO_MODE       0x6B
#define REG_SAR_ADC0_01_GPIO_MODE_MASK  BIT3
#define REG_SAR_ADC0_02_GPIO_MODE       0x6C
#define REG_SAR_ADC0_02_GPIO_MODE_MASK  BIT3
#define REG_SAR_ADC0_03_GPIO_MODE       0x6D
#define REG_SAR_ADC0_03_GPIO_MODE_MASK  BIT3
#define REG_SAR_ADC0_04_GPIO_MODE       0x6E
#define REG_SAR_ADC0_04_GPIO_MODE_MASK  BIT3
#define REG_SAR_ADC0_05_GPIO_MODE       0x6F
#define REG_SAR_ADC0_05_GPIO_MODE_MASK  BIT3
#define REG_SAR_ADC0_06_GPIO_MODE       0x70
#define REG_SAR_ADC0_06_GPIO_MODE_MASK  BIT3
#define REG_SAR_ADC0_07_GPIO_MODE       0x71
#define REG_SAR_ADC0_07_GPIO_MODE_MASK  BIT3
#define REG_SAR_ADC0_08_GPIO_MODE       0x72
#define REG_SAR_ADC0_08_GPIO_MODE_MASK  BIT3
#define REG_SAR_ADC0_09_GPIO_MODE       0x73
#define REG_SAR_ADC0_09_GPIO_MODE_MASK  BIT3
#define REG_SAR_ADC0_10_GPIO_MODE       0x74
#define REG_SAR_ADC0_10_GPIO_MODE_MASK  BIT3
#define REG_SAR_ADC0_11_GPIO_MODE       0x75
#define REG_SAR_ADC0_11_GPIO_MODE_MASK  BIT3
#define REG_SAR_ADC0_12_GPIO_MODE       0x76
#define REG_SAR_ADC0_12_GPIO_MODE_MASK  BIT3
#define REG_SAR_ADC0_13_GPIO_MODE       0x77
#define REG_SAR_ADC0_13_GPIO_MODE_MASK  BIT3
#define REG_SAR_ADC0_14_GPIO_MODE       0x78
#define REG_SAR_ADC0_14_GPIO_MODE_MASK  BIT3
#define REG_PWM_ADC01_GPIO_MODE         0x79
#define REG_PWM_ADC01_GPIO_MODE_MASK    BIT3
#define REG_PWM_ADC00_GPIO_MODE         0x7A
#define REG_PWM_ADC00_GPIO_MODE_MASK    BIT3
#define REG_GPIOD_01_GPIO_MODE          0x7B
#define REG_GPIOD_01_GPIO_MODE_MASK     BIT3
#define REG_GPIOD_02_GPIO_MODE          0x7C
#define REG_GPIOD_02_GPIO_MODE_MASK     BIT3
#define REG_GPIOD_03_GPIO_MODE          0x7D
#define REG_GPIOD_03_GPIO_MODE_MASK     BIT3
#define REG_GPIOD_00_GPIO_MODE          0x7E
#define REG_GPIOD_00_GPIO_MODE_MASK     BIT3
#define REG_UART0_RX_GPIO_MODE          0x7F
#define REG_UART0_RX_GPIO_MODE_MASK     BIT3
#define REG_PM_GPIO4_GPIO_MODE          0x0D
#define REG_PM_GPIO4_GPIO_MODE_MASK     BIT3
#define REG_PM_GPIO5_GPIO_MODE          0x0E
#define REG_PM_GPIO5_GPIO_MODE_MASK     BIT3
#define REG_PM_PWM1_OUT_GPIO_MODE       0x06
#define REG_PM_PWM1_OUT_GPIO_MODE_MASK  BIT3
#define REG_PM_I2C_SDA_GPIO_MODE        0x0A
#define REG_PM_I2C_SDA_GPIO_MODE_MASK   BIT3
#define REG_PM_PWM0_OUT_GPIO_MODE       0x05
#define REG_PM_PWM0_OUT_GPIO_MODE_MASK  BIT3
#define REG_PM_I2C_SCL_GPIO_MODE        0x0B
#define REG_PM_I2C_SCL_GPIO_MODE_MASK   BIT3
#define REG_PM_GPIO1_GPIO_MODE          0x01
#define REG_PM_GPIO1_GPIO_MODE_MASK     BIT3
#define REG_PM_GPIO3_GPIO_MODE          0x03
#define REG_PM_GPIO3_GPIO_MODE_MASK     BIT3
#define REG_PM_UART1_TX_GPIO_MODE       0x08
#define REG_PM_UART1_TX_GPIO_MODE_MASK  BIT3
#define REG_PM_GPIO2_GPIO_MODE          0x02
#define REG_PM_GPIO2_GPIO_MODE_MASK     BIT3
#define REG_PM_GPIO7_GPIO_MODE          0x07
#define REG_PM_GPIO7_GPIO_MODE_MASK     BIT3
#define REG_PM_GPIO6_GPIO_MODE          0x04
#define REG_PM_GPIO6_GPIO_MODE_MASK     BIT3
#define REG_PM_UART1_RX_GPIO_MODE       0x09
#define REG_PM_UART1_RX_GPIO_MODE_MASK  BIT3
#define REG_PM_ADC00_IN_GPIO_MODE       0x0C
#define REG_PM_ADC00_IN_GPIO_MODE_MASK  BIT3
#define REG_PM_GPIO0_GPIO_MODE          0x00
#define REG_PM_GPIO0_GPIO_MODE_MASK     BIT3
#define REG_PM_SAR_GPIO0_GPIO_MODE      0x11
#define REG_PM_SAR_GPIO0_GPIO_MODE_MASK BIT0
#define REG_PM_SAR_GPIO1_GPIO_MODE      0x11
#define REG_PM_SAR_GPIO1_GPIO_MODE_MASK BIT1
#define REG_PM_SAR_GPIO2_GPIO_MODE      0x11
#define REG_PM_SAR_GPIO2_GPIO_MODE_MASK BIT2
#define REG_PM_SAR_GPIO3_GPIO_MODE      0x11
#define REG_PM_SAR_GPIO3_GPIO_MODE_MASK BIT3
#define REG_PM_SAR_GPIO4_GPIO_MODE      0x11
#define REG_PM_SAR_GPIO4_GPIO_MODE_MASK BIT4

/* for misc pad which must be added by hand start */
#define REG_EMMC_PAD0_IE_MODE      0x1a
#define REG_EMMC_PAD0_IE_MODE_MASK BIT3
#define REG_EMMC_PAD1_IE_MODE      0x1a
#define REG_EMMC_PAD1_IE_MODE_MASK BIT4
#define REG_EMMC_PAD2_IE_MODE      0x1a
#define REG_EMMC_PAD2_IE_MODE_MASK BIT5

/* EMAC : MIPI1_BANK */
#define REG_MIPI1_ID_00 0x00
#define REG_MIPI1_ID_01 0x01
#define REG_MIPI1_ID_79 0x79
#define REG_MIPI1_ID_7D 0x7D
#define REG_MIPI1_ID_7E 0x7E

/* for misc pad which must be added by hand end */

#define ENABLE_CHECK_ALL_PAD_CONFLICT 1

static s32                       pad_mode_recoder[GPIO_NR] = {[0 ... GPIO_NR - 1] = PINMUX_FOR_UNKNOWN_MODE};
static u8                        mipi1_flag                = 0;
static hal_gpio_st_mipi_pad_info mipi1_pad_info;

hal_gpio_st_pad_check_v m_hal_gpio_st_pad_checkVal;

const hal_gpio_st_padmux_info uart0_tx_tbl[] = {
    {PAD_UART0_TX, PADGPIO_BANK, REG_UART0_TX_GPIO_MODE, REG_UART0_TX_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_UART0_TX, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_UART0_TX, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_UART0_TX, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_UART0_TX, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_UART0_TX, PADTOP_BANK, REG_PM_FUART_MODE, REG_PM_FUART_MODE_MASK, BIT3 | BIT2, PINMUX_FOR_PM_FUART_MODE_3},
    {PAD_UART0_TX, PADTOP_BANK, REG_UART0_MODE, REG_UART0_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_UART0_MODE_3},
    {PAD_UART0_TX, PADTOP_BANK, REG_UART6_MODE, REG_UART6_MODE_MASK, BIT12, PINMUX_FOR_UART6_MODE_1},
    {PAD_UART0_TX, PADTOP_BANK, REG_SPDIF_MODE, REG_SPDIF_MODE_MASK, BIT9, PINMUX_FOR_SPDIF_MODE_1},
    {PAD_UART0_TX, PADTOP_BANK, REG_SPDIF_MODE, REG_SPDIF_MODE_MASK, BIT11 | BIT9, PINMUX_FOR_SPDIF_MODE_5},
    {PAD_UART0_TX, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info pwm_out00_tbl[] = {
    {PAD_PWM_OUT00, PADGPIO_BANK, REG_PWM_OUT00_GPIO_MODE, REG_PWM_OUT00_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_PWM_OUT00, PADGPIO_BANK, REG_ADC0_MODE, REG_ADC0_MODE_MASK, BIT2, PINMUX_FOR_ADC0_MODE_1},
    {PAD_PWM_OUT00, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_PWM_OUT00, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_PWM_OUT00, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_PWM_OUT00, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_PWM_OUT00, PADTOP_BANK, REG_UART7_MODE, REG_UART7_MODE_MASK, BIT2, PINMUX_FOR_UART7_MODE_1},
    {PAD_PWM_OUT00, PADTOP_BANK, REG_I2C3_MODE, REG_I2C3_MODE_MASK, BIT2, PINMUX_FOR_I2C3_MODE_4},
    {PAD_PWM_OUT00, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT7 | BIT6,
     PINMUX_FOR_I2S0_4W_TX_MODE_3},
    {PAD_PWM_OUT00, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8, PINMUX_FOR_I2S0_4W_TX_MODE_4},
    {PAD_PWM_OUT00, PADTOP_BANK, REG_PWM0_MODE, REG_PWM0_MODE_MASK, BIT1, PINMUX_FOR_PWM0_MODE_2},
    {PAD_PWM_OUT00, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info pwm_out01_tbl[] = {
    {PAD_PWM_OUT01, PADGPIO_BANK, REG_PWM_OUT01_GPIO_MODE, REG_PWM_OUT01_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_PWM_OUT01, PADGPIO_BANK, REG_ADC1_MODE, REG_ADC1_MODE_MASK, BIT2, PINMUX_FOR_ADC1_MODE_1},
    {PAD_PWM_OUT01, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_PWM_OUT01, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_PWM_OUT01, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_PWM_OUT01, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_PWM_OUT01, PADTOP_BANK, REG_UART7_MODE, REG_UART7_MODE_MASK, BIT2, PINMUX_FOR_UART7_MODE_1},
    {PAD_PWM_OUT01, PADTOP_BANK, REG_I2C3_MODE, REG_I2C3_MODE_MASK, BIT2, PINMUX_FOR_I2C3_MODE_4},
    {PAD_PWM_OUT01, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8, PINMUX_FOR_I2S0_4W_TX_MODE_4},
    {PAD_PWM_OUT01, PADTOP_BANK, REG_PWM1_MODE, REG_PWM1_MODE_MASK, BIT5, PINMUX_FOR_PWM1_MODE_2},
    {PAD_PWM_OUT01, PADTOP_BANK, REG_QSPICSZ2_MODE, REG_QSPICSZ2_MODE_MASK, BIT0, PINMUX_FOR_QSPICSZ2_MODE_1},
    {PAD_PWM_OUT01, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info spi_ck_tbl[] = {
    {PAD_SPI_CK, PADGPIO_BANK, REG_SPI_CK_GPIO_MODE, REG_SPI_CK_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_SPI_CK, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
    {PAD_SPI_CK, PADTOP_BANK, REG_QSPI_PAD_EXT_MODE0, REG_QSPI_PAD_EXT_MODE0_MASK, BIT0,
     PINMUX_FOR_QSPI_PAD_EXT_MODE0_1},
    {PAD_SPI_CK, PADTOP_BANK, REG_QSPI_MODE, REG_QSPI_MODE_MASK, 0, PINMUX_FOR_QSPI_MODE_0},
};
const hal_gpio_st_padmux_info spi_hld_tbl[] = {
    {PAD_SPI_HLD, PADGPIO_BANK, REG_SPI_HLD_GPIO_MODE, REG_SPI_HLD_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_SPI_HLD, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_SPI_HLD, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
    {PAD_SPI_HLD, PADTOP_BANK, REG_QSPI_PAD_EXT_MODE1, REG_QSPI_PAD_EXT_MODE1_MASK, BIT1,
     PINMUX_FOR_QSPI_PAD_EXT_MODE1_1},
    {PAD_SPI_HLD, PADTOP_BANK, REG_QSPI_MODE, REG_QSPI_MODE_MASK, 0, PINMUX_FOR_QSPI_MODE_0},
};
const hal_gpio_st_padmux_info spi_cz_tbl[] = {
    {PAD_SPI_CZ, PADGPIO_BANK, REG_SPI_CZ_GPIO_MODE, REG_SPI_CZ_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_SPI_CZ, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_SPI_CZ, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
    {PAD_SPI_CZ, PADTOP_BANK, REG_QSPI_PAD_EXT_MODE2, REG_QSPI_PAD_EXT_MODE2_MASK, BIT2,
     PINMUX_FOR_QSPI_PAD_EXT_MODE2_1},
    {PAD_SPI_CZ, PADTOP_BANK, REG_QSPI_MODE, REG_QSPI_MODE_MASK, 0, PINMUX_FOR_QSPI_MODE_0},
};
const hal_gpio_st_padmux_info spi_wpz_tbl[] = {
    {PAD_SPI_WPZ, PADGPIO_BANK, REG_SPI_WPZ_GPIO_MODE, REG_SPI_WPZ_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_SPI_WPZ, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_SPI_WPZ, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
    {PAD_SPI_WPZ, PADTOP_BANK, REG_QSPI_PAD_EXT_MODE3, REG_QSPI_PAD_EXT_MODE3_MASK, BIT3,
     PINMUX_FOR_QSPI_PAD_EXT_MODE3_1},
    {PAD_SPI_WPZ, PADTOP_BANK, REG_QSPI_MODE, REG_QSPI_MODE_MASK, 0, PINMUX_FOR_QSPI_MODE_0},
};
const hal_gpio_st_padmux_info spi_di_tbl[] = {
    {PAD_SPI_DI, PADGPIO_BANK, REG_SPI_DI_GPIO_MODE, REG_SPI_DI_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_SPI_DI, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_SPI_DI, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
    {PAD_SPI_DI, PADTOP_BANK, REG_QSPI_PAD_EXT_MODE4, REG_QSPI_PAD_EXT_MODE4_MASK, BIT4,
     PINMUX_FOR_QSPI_PAD_EXT_MODE4_1},
    {PAD_SPI_DI, PADTOP_BANK, REG_QSPI_MODE, REG_QSPI_MODE_MASK, 0, PINMUX_FOR_QSPI_MODE_0},
};
const hal_gpio_st_padmux_info spi_do_tbl[] = {
    {PAD_SPI_DO, PADGPIO_BANK, REG_SPI_DO_GPIO_MODE, REG_SPI_DO_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_SPI_DO, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_SPI_DO, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
    {PAD_SPI_DO, PADTOP_BANK, REG_QSPI_PAD_EXT_MODE5, REG_QSPI_PAD_EXT_MODE5_MASK, BIT5,
     PINMUX_FOR_QSPI_PAD_EXT_MODE5_1},
    {PAD_SPI_DO, PADTOP_BANK, REG_QSPI_MODE, REG_QSPI_MODE_MASK, 0, PINMUX_FOR_QSPI_MODE_0},
};
const hal_gpio_st_padmux_info gpioe_00_tbl[] = {
    {PAD_GPIOE_00, PADGPIO_BANK, REG_GPIOE_00_GPIO_MODE, REG_GPIOE_00_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_00, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT0, PINMUX_FOR_ETH_MODE_1},
    {PAD_GPIOE_00, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_00, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_GPIOE_00, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_GPIOE_00, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_00, PADTOP_BANK, REG_EJ_MODE, REG_EJ_MODE_MASK, BIT8 | BIT7, PINMUX_FOR_EJ_MODE_3},
    {PAD_GPIOE_00, PADTOP_BANK, REG_RISCV_EJ_MODE, REG_RISCV_EJ_MODE_MASK, BIT7, PINMUX_FOR_RISCV_EJ_MODE_2},
    {PAD_GPIOE_00, PADTOP_BANK, REG_FUART3_MODE, REG_FUART3_MODE_MASK, BIT2, PINMUX_FOR_FUART3_MODE_1},
    {PAD_GPIOE_00, PADTOP_BANK, REG_FUART3_2W_MODE, REG_FUART3_2W_MODE_MASK, BIT14, PINMUX_FOR_FUART3_2W_MODE_1},
    {PAD_GPIOE_00, PADTOP_BANK, REG_I2C0_MODE, REG_I2C0_MODE_MASK, BIT0, PINMUX_FOR_I2C0_MODE_1},
    {PAD_GPIOE_00, PADTOP_BANK, REG_SD_BOOT_MODE, REG_SD_BOOT_MODE_MASK, BIT15, PINMUX_FOR_SD_BOOT_MODE_1},
    {PAD_GPIOE_00, PADTOP_BANK, REG_SDIO_MODE, REG_SDIO_MODE_MASK, BIT11, PINMUX_FOR_SDIO_MODE_2},
    {PAD_GPIOE_00, PADTOP_BANK, REG_I2S0_6W_MODE, REG_I2S0_6W_MODE_MASK, BIT2, PINMUX_FOR_I2S0_6W_MODE_1},
    {PAD_GPIOE_00, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_01_tbl[] = {
    {PAD_GPIOE_01, PADGPIO_BANK, REG_GPIOE_01_GPIO_MODE, REG_GPIOE_01_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_01, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT0, PINMUX_FOR_ETH_MODE_1},
    {PAD_GPIOE_01, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_01, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_GPIOE_01, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_GPIOE_01, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_01, PADTOP_BANK, REG_EJ_MODE, REG_EJ_MODE_MASK, BIT8 | BIT7, PINMUX_FOR_EJ_MODE_3},
    {PAD_GPIOE_01, PADTOP_BANK, REG_RISCV_EJ_MODE, REG_RISCV_EJ_MODE_MASK, BIT7, PINMUX_FOR_RISCV_EJ_MODE_2},
    {PAD_GPIOE_01, PADTOP_BANK, REG_FUART3_MODE, REG_FUART3_MODE_MASK, BIT2, PINMUX_FOR_FUART3_MODE_1},
    {PAD_GPIOE_01, PADTOP_BANK, REG_FUART3_2W_MODE, REG_FUART3_2W_MODE_MASK, BIT14, PINMUX_FOR_FUART3_2W_MODE_1},
    {PAD_GPIOE_01, PADTOP_BANK, REG_I2C0_MODE, REG_I2C0_MODE_MASK, BIT0, PINMUX_FOR_I2C0_MODE_1},
    {PAD_GPIOE_01, PADTOP_BANK, REG_SD_BOOT_MODE, REG_SD_BOOT_MODE_MASK, BIT15, PINMUX_FOR_SD_BOOT_MODE_1},
    {PAD_GPIOE_01, PADTOP_BANK, REG_SDIO_MODE, REG_SDIO_MODE_MASK, BIT11, PINMUX_FOR_SDIO_MODE_2},
    {PAD_GPIOE_01, PADTOP_BANK, REG_I2S1_TX_MODE, REG_I2S1_TX_MODE_MASK, BIT3, PINMUX_FOR_I2S1_TX_MODE_2},
    {PAD_GPIOE_01, PADTOP_BANK, REG_PWMIN4_MODE, REG_PWMIN4_MODE_MASK, BIT11, PINMUX_FOR_PWMIN4_MODE_2},
    {PAD_GPIOE_01, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_02_tbl[] = {
    {PAD_GPIOE_02, PADGPIO_BANK, REG_GPIOE_02_GPIO_MODE, REG_GPIOE_02_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_02, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT0, PINMUX_FOR_ETH_MODE_1},
    {PAD_GPIOE_02, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_02, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_GPIOE_02, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_GPIOE_02, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_02, PADTOP_BANK, REG_EJ_MODE, REG_EJ_MODE_MASK, BIT8 | BIT7, PINMUX_FOR_EJ_MODE_3},
    {PAD_GPIOE_02, PADTOP_BANK, REG_RISCV_EJ_MODE, REG_RISCV_EJ_MODE_MASK, BIT7, PINMUX_FOR_RISCV_EJ_MODE_2},
    {PAD_GPIOE_02, PADTOP_BANK, REG_FUART3_MODE, REG_FUART3_MODE_MASK, BIT2, PINMUX_FOR_FUART3_MODE_1},
    {PAD_GPIOE_02, PADTOP_BANK, REG_UART4_MODE, REG_UART4_MODE_MASK, BIT2, PINMUX_FOR_UART4_MODE_4},
    {PAD_GPIOE_02, PADTOP_BANK, REG_SD_BOOT_MODE, REG_SD_BOOT_MODE_MASK, BIT15, PINMUX_FOR_SD_BOOT_MODE_1},
    {PAD_GPIOE_02, PADTOP_BANK, REG_SDIO_MODE, REG_SDIO_MODE_MASK, BIT11, PINMUX_FOR_SDIO_MODE_2},
    {PAD_GPIOE_02, PADTOP_BANK, REG_I2S1_TX_MODE, REG_I2S1_TX_MODE_MASK, BIT3, PINMUX_FOR_I2S1_TX_MODE_2},
    {PAD_GPIOE_02, PADTOP_BANK, REG_PWMIN5_MODE, REG_PWMIN5_MODE_MASK, BIT13, PINMUX_FOR_PWMIN5_MODE_2},
    {PAD_GPIOE_02, PADTOP_BANK, REG_PWMIN10_MODE, REG_PWMIN10_MODE_MASK, BIT3, PINMUX_FOR_PWMIN10_MODE_2},
    {PAD_GPIOE_02, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_03_tbl[] = {
    {PAD_GPIOE_03, PADGPIO_BANK, REG_GPIOE_03_GPIO_MODE, REG_GPIOE_03_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_03, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT0, PINMUX_FOR_ETH_MODE_1},
    {PAD_GPIOE_03, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_03, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_GPIOE_03, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_GPIOE_03, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_03, PADTOP_BANK, REG_EJ_MODE, REG_EJ_MODE_MASK, BIT8 | BIT7, PINMUX_FOR_EJ_MODE_3},
    {PAD_GPIOE_03, PADTOP_BANK, REG_RISCV_EJ_MODE, REG_RISCV_EJ_MODE_MASK, BIT7, PINMUX_FOR_RISCV_EJ_MODE_2},
    {PAD_GPIOE_03, PADTOP_BANK, REG_FUART3_MODE, REG_FUART3_MODE_MASK, BIT2, PINMUX_FOR_FUART3_MODE_1},
    {PAD_GPIOE_03, PADTOP_BANK, REG_UART4_MODE, REG_UART4_MODE_MASK, BIT2, PINMUX_FOR_UART4_MODE_4},
    {PAD_GPIOE_03, PADTOP_BANK, REG_SD_BOOT_MODE, REG_SD_BOOT_MODE_MASK, BIT15, PINMUX_FOR_SD_BOOT_MODE_1},
    {PAD_GPIOE_03, PADTOP_BANK, REG_SDIO_MODE, REG_SDIO_MODE_MASK, BIT11, PINMUX_FOR_SDIO_MODE_2},
    {PAD_GPIOE_03, PADTOP_BANK, REG_I2S1_TX_MODE, REG_I2S1_TX_MODE_MASK, BIT3, PINMUX_FOR_I2S1_TX_MODE_2},
    {PAD_GPIOE_03, PADTOP_BANK, REG_I2S1_RXTX_MODE, REG_I2S1_RXTX_MODE_MASK, BIT5, PINMUX_FOR_I2S1_RXTX_MODE_2},
    {PAD_GPIOE_03, PADTOP_BANK, REG_PWMIN6_MODE, REG_PWMIN6_MODE_MASK, BIT15, PINMUX_FOR_PWMIN6_MODE_2},
    {PAD_GPIOE_03, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_04_tbl[] = {
    {PAD_GPIOE_04, PADGPIO_BANK, REG_GPIOE_04_GPIO_MODE, REG_GPIOE_04_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_04, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT0, PINMUX_FOR_ETH_MODE_1},
    {PAD_GPIOE_04, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_04, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_GPIOE_04, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_GPIOE_04, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_04, PADTOP_BANK, REG_I2C1_MODE, REG_I2C1_MODE_MASK, BIT0, PINMUX_FOR_I2C1_MODE_1},
    {PAD_GPIOE_04, PADTOP_BANK, REG_SD_BOOT_MODE, REG_SD_BOOT_MODE_MASK, BIT15, PINMUX_FOR_SD_BOOT_MODE_1},
    {PAD_GPIOE_04, PADTOP_BANK, REG_SDIO_MODE, REG_SDIO_MODE_MASK, BIT11, PINMUX_FOR_SDIO_MODE_2},
    {PAD_GPIOE_04, PADTOP_BANK, REG_I2S1_RX_MODE, REG_I2S1_RX_MODE_MASK, BIT15, PINMUX_FOR_I2S1_RX_MODE_2},
    {PAD_GPIOE_04, PADTOP_BANK, REG_I2S1_RXTX_MODE, REG_I2S1_RXTX_MODE_MASK, BIT5, PINMUX_FOR_I2S1_RXTX_MODE_2},
    {PAD_GPIOE_04, PADTOP_BANK, REG_PWMIN7_MODE, REG_PWMIN7_MODE_MASK, BIT1, PINMUX_FOR_PWMIN7_MODE_2},
    {PAD_GPIOE_04, PADTOP_BANK, REG_PWMIN11_MODE, REG_PWMIN11_MODE_MASK, BIT7, PINMUX_FOR_PWMIN11_MODE_2},
    {PAD_GPIOE_04, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_05_tbl[] = {
    {PAD_GPIOE_05, PADGPIO_BANK, REG_GPIOE_05_GPIO_MODE, REG_GPIOE_05_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_05, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT0, PINMUX_FOR_ETH_MODE_1},
    {PAD_GPIOE_05, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_05, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_GPIOE_05, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_05, PADTOP_BANK, REG_I2C1_MODE, REG_I2C1_MODE_MASK, BIT0, PINMUX_FOR_I2C1_MODE_1},
    {PAD_GPIOE_05, PADTOP_BANK, REG_SD_BOOT_MODE, REG_SD_BOOT_MODE_MASK, BIT15, PINMUX_FOR_SD_BOOT_MODE_1},
    {PAD_GPIOE_05, PADTOP_BANK, REG_SDIO_MODE, REG_SDIO_MODE_MASK, BIT11, PINMUX_FOR_SDIO_MODE_2},
    {PAD_GPIOE_05, PADTOP_BANK, REG_I2S1_RX_MODE, REG_I2S1_RX_MODE_MASK, BIT15, PINMUX_FOR_I2S1_RX_MODE_2},
    {PAD_GPIOE_05, PADTOP_BANK, REG_I2S1_RXTX_MODE, REG_I2S1_RXTX_MODE_MASK, BIT5, PINMUX_FOR_I2S1_RXTX_MODE_2},
    {PAD_GPIOE_05, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT5, PINMUX_FOR_KEY7X7_MODE_1},
    {PAD_GPIOE_05, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_06_tbl[] = {
    {PAD_GPIOE_06, PADGPIO_BANK, REG_GPIOE_06_GPIO_MODE, REG_GPIOE_06_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_06, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT0, PINMUX_FOR_ETH_MODE_1},
    {PAD_GPIOE_06, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_06, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_GPIOE_06, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_06, PADTOP_BANK, REG_UART5_MODE, REG_UART5_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_UART5_MODE_3},
    {PAD_GPIOE_06, PADTOP_BANK, REG_I2C0_MODE, REG_I2C0_MODE_MASK, BIT1, PINMUX_FOR_I2C0_MODE_2},
    {PAD_GPIOE_06, PADTOP_BANK, REG_SD_BOOT_MODE, REG_SD_BOOT_MODE_MASK, BIT15, PINMUX_FOR_SD_BOOT_MODE_1},
    {PAD_GPIOE_06, PADTOP_BANK, REG_SDIO_RSTN_MODE, REG_SDIO_RSTN_MODE_MASK, BIT15, PINMUX_FOR_SDIO_RSTN_MODE_2},
    {PAD_GPIOE_06, PADTOP_BANK, REG_SDIO_CDZ_MODE, REG_SDIO_CDZ_MODE_MASK, BIT12, PINMUX_FOR_SDIO_CDZ_MODE_2},
    {PAD_GPIOE_06, PADTOP_BANK, REG_I2S1_RX_MODE, REG_I2S1_RX_MODE_MASK, BIT15, PINMUX_FOR_I2S1_RX_MODE_2},
    {PAD_GPIOE_06, PADTOP_BANK, REG_I2S1_RXTX_MODE, REG_I2S1_RXTX_MODE_MASK, BIT5, PINMUX_FOR_I2S1_RXTX_MODE_2},
    {PAD_GPIOE_06, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT5, PINMUX_FOR_KEY7X7_MODE_1},
    {PAD_GPIOE_06, PADTOP_BANK, REG_KEY6X6_MODE, REG_KEY6X6_MODE_MASK, BIT7, PINMUX_FOR_KEY6X6_MODE_1},
    {PAD_GPIOE_06, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_07_tbl[] = {
    {PAD_GPIOE_07, PADGPIO_BANK, REG_GPIOE_07_GPIO_MODE, REG_GPIOE_07_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_07, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT0, PINMUX_FOR_ETH_MODE_1},
    {PAD_GPIOE_07, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_07, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_GPIOE_07, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_07, PADTOP_BANK, REG_UART5_MODE, REG_UART5_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_UART5_MODE_3},
    {PAD_GPIOE_07, PADTOP_BANK, REG_I2C0_MODE, REG_I2C0_MODE_MASK, BIT1, PINMUX_FOR_I2C0_MODE_2},
    {PAD_GPIOE_07, PADTOP_BANK, REG_SD_BOOT_MODE, REG_SD_BOOT_MODE_MASK, BIT15, PINMUX_FOR_SD_BOOT_MODE_1},
    {PAD_GPIOE_07, PADTOP_BANK, REG_I2S1_MCK_MODE, REG_I2S1_MCK_MODE_MASK, BIT3, PINMUX_FOR_I2S1_MCK_MODE_2},
    {PAD_GPIOE_07, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT5, PINMUX_FOR_KEY7X7_MODE_1},
    {PAD_GPIOE_07, PADTOP_BANK, REG_KEY6X6_MODE, REG_KEY6X6_MODE_MASK, BIT7, PINMUX_FOR_KEY6X6_MODE_1},
    {PAD_GPIOE_07, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT8, PINMUX_FOR_KEY5X5_MODE_1},
    {PAD_GPIOE_07, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_08_tbl[] = {
    {PAD_GPIOE_08, PADGPIO_BANK, REG_GPIOE_08_GPIO_MODE, REG_GPIOE_08_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_08, PADTOP_BANK, REG_ETH_LED_MODE, REG_ETH_LED_MODE_MASK, BIT8, PINMUX_FOR_ETH_LED_MODE_1},
    {PAD_GPIOE_08, PADTOP_BANK, REG_PWM10_MODE, REG_PWM10_MODE_MASK, BIT0, PINMUX_FOR_PWM10_MODE_1},
};
const hal_gpio_st_padmux_info gpioe_09_tbl[] = {
    {PAD_GPIOE_09, PADGPIO_BANK, REG_GPIOE_09_GPIO_MODE, REG_GPIOE_09_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_09, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT0, PINMUX_FOR_ETH_MODE_1},
    {PAD_GPIOE_09, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_09, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_GPIOE_09, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_09, PADTOP_BANK, REG_I2C2_MODE, REG_I2C2_MODE_MASK, BIT9 | BIT8, PINMUX_FOR_I2C2_MODE_3},
    {PAD_GPIOE_09, PADTOP_BANK, REG_I2S2_TX_MODE, REG_I2S2_TX_MODE_MASK, BIT13, PINMUX_FOR_I2S2_TX_MODE_2},
    {PAD_GPIOE_09, PADTOP_BANK, REG_PWMIN0_MODE, REG_PWMIN0_MODE_MASK, BIT3 | BIT2, PINMUX_FOR_PWMIN0_MODE_3},
    {PAD_GPIOE_09, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT5, PINMUX_FOR_KEY7X7_MODE_1},
    {PAD_GPIOE_09, PADTOP_BANK, REG_KEY6X6_MODE, REG_KEY6X6_MODE_MASK, BIT7, PINMUX_FOR_KEY6X6_MODE_1},
    {PAD_GPIOE_09, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT8, PINMUX_FOR_KEY5X5_MODE_1},
    {PAD_GPIOE_09, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT9, PINMUX_FOR_KEY5X5_MODE_2},
    {PAD_GPIOE_09, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_10_tbl[] = {
    {PAD_GPIOE_10, PADGPIO_BANK, REG_GPIOE_10_GPIO_MODE, REG_GPIOE_10_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_10, PADTOP_BANK, REG_ETH_LED_MODE, REG_ETH_LED_MODE_MASK, BIT8, PINMUX_FOR_ETH_LED_MODE_1},
    {PAD_GPIOE_10, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_10, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_GPIOE_10, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_10, PADTOP_BANK, REG_EJ_MODE, REG_EJ_MODE_MASK, BIT7, PINMUX_FOR_EJ_MODE_1},
    {PAD_GPIOE_10, PADTOP_BANK, REG_FUART_MODE, REG_FUART_MODE_MASK, BIT8, PINMUX_FOR_FUART_MODE_1},
    {PAD_GPIOE_10, PADTOP_BANK, REG_FUART_2W_MODE, REG_FUART_2W_MODE_MASK, BIT12, PINMUX_FOR_FUART_2W_MODE_1},
    {PAD_GPIOE_10, PADTOP_BANK, REG_I2C2_MODE, REG_I2C2_MODE_MASK, BIT9 | BIT8, PINMUX_FOR_I2C2_MODE_3},
    {PAD_GPIOE_10, PADTOP_BANK, REG_I2S2_TX_MODE, REG_I2S2_TX_MODE_MASK, BIT13, PINMUX_FOR_I2S2_TX_MODE_2},
    {PAD_GPIOE_10, PADTOP_BANK, REG_PWMIN1_MODE, REG_PWMIN1_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_PWMIN1_MODE_3},
    {PAD_GPIOE_10, PADTOP_BANK, REG_PWMIN8_MODE, REG_PWMIN8_MODE_MASK, BIT3 | BIT2, PINMUX_FOR_PWMIN8_MODE_3},
    {PAD_GPIOE_10, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT5, PINMUX_FOR_KEY7X7_MODE_1},
    {PAD_GPIOE_10, PADTOP_BANK, REG_KEY6X6_MODE, REG_KEY6X6_MODE_MASK, BIT7, PINMUX_FOR_KEY6X6_MODE_1},
    {PAD_GPIOE_10, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT8, PINMUX_FOR_KEY5X5_MODE_1},
    {PAD_GPIOE_10, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT9, PINMUX_FOR_KEY5X5_MODE_2},
    {PAD_GPIOE_10, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_11_tbl[] = {
    {PAD_GPIOE_11, PADGPIO_BANK, REG_GPIOE_11_GPIO_MODE, REG_GPIOE_11_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_11, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT1, PINMUX_FOR_ETH_MODE_2},
    {PAD_GPIOE_11, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_11, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_GPIOE_11, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_11, PADTOP_BANK, REG_EJ_MODE, REG_EJ_MODE_MASK, BIT7, PINMUX_FOR_EJ_MODE_1},
    {PAD_GPIOE_11, PADTOP_BANK, REG_FUART_MODE, REG_FUART_MODE_MASK, BIT8, PINMUX_FOR_FUART_MODE_1},
    {PAD_GPIOE_11, PADTOP_BANK, REG_FUART_2W_MODE, REG_FUART_2W_MODE_MASK, BIT12, PINMUX_FOR_FUART_2W_MODE_1},
    {PAD_GPIOE_11, PADTOP_BANK, REG_I2S2_TX_MODE, REG_I2S2_TX_MODE_MASK, BIT13, PINMUX_FOR_I2S2_TX_MODE_2},
    {PAD_GPIOE_11, PADTOP_BANK, REG_I2S2_RXTX_MODE, REG_I2S2_RXTX_MODE_MASK, BIT12, PINMUX_FOR_I2S2_RXTX_MODE_2},
    {PAD_GPIOE_11, PADTOP_BANK, REG_PWM11_MODE, REG_PWM11_MODE_MASK, BIT8, PINMUX_FOR_PWM11_MODE_1},
    {PAD_GPIOE_11, PADTOP_BANK, REG_PWMIN2_MODE, REG_PWMIN2_MODE_MASK, BIT7 | BIT6, PINMUX_FOR_PWMIN2_MODE_3},
    {PAD_GPIOE_11, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT5, PINMUX_FOR_KEY7X7_MODE_1},
    {PAD_GPIOE_11, PADTOP_BANK, REG_KEY6X6_MODE, REG_KEY6X6_MODE_MASK, BIT7, PINMUX_FOR_KEY6X6_MODE_1},
    {PAD_GPIOE_11, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT8, PINMUX_FOR_KEY5X5_MODE_1},
    {PAD_GPIOE_11, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT9, PINMUX_FOR_KEY5X5_MODE_2},
    {PAD_GPIOE_11, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_12_tbl[] = {
    {PAD_GPIOE_12, PADGPIO_BANK, REG_GPIOE_12_GPIO_MODE, REG_GPIOE_12_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_12, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT1, PINMUX_FOR_ETH_MODE_2},
    {PAD_GPIOE_12, PADTOP_BANK, REG_QSPI1CSZ2_MODE, REG_QSPI1CSZ2_MODE_MASK, BIT1, PINMUX_FOR_QSPI1CSZ2_MODE_1},
    {PAD_GPIOE_12, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_12, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_GPIOE_12, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_12, PADTOP_BANK, REG_EJ_MODE, REG_EJ_MODE_MASK, BIT7, PINMUX_FOR_EJ_MODE_1},
    {PAD_GPIOE_12, PADTOP_BANK, REG_FUART_MODE, REG_FUART_MODE_MASK, BIT8, PINMUX_FOR_FUART_MODE_1},
    {PAD_GPIOE_12, PADTOP_BANK, REG_I2S2_RX_MODE, REG_I2S2_RX_MODE_MASK, BIT11, PINMUX_FOR_I2S2_RX_MODE_2},
    {PAD_GPIOE_12, PADTOP_BANK, REG_I2S2_RXTX_MODE, REG_I2S2_RXTX_MODE_MASK, BIT12, PINMUX_FOR_I2S2_RXTX_MODE_2},
    {PAD_GPIOE_12, PADTOP_BANK, REG_PWM12_MODE, REG_PWM12_MODE_MASK, BIT6, PINMUX_FOR_PWM12_MODE_1},
    {PAD_GPIOE_12, PADTOP_BANK, REG_PWMIN3_MODE, REG_PWMIN3_MODE_MASK, BIT9 | BIT8, PINMUX_FOR_PWMIN3_MODE_3},
    {PAD_GPIOE_12, PADTOP_BANK, REG_PWMIN9_MODE, REG_PWMIN9_MODE_MASK, BIT7 | BIT6, PINMUX_FOR_PWMIN9_MODE_3},
    {PAD_GPIOE_12, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT5, PINMUX_FOR_KEY7X7_MODE_1},
    {PAD_GPIOE_12, PADTOP_BANK, REG_KEY6X6_MODE, REG_KEY6X6_MODE_MASK, BIT7, PINMUX_FOR_KEY6X6_MODE_1},
    {PAD_GPIOE_12, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT8, PINMUX_FOR_KEY5X5_MODE_1},
    {PAD_GPIOE_12, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT9, PINMUX_FOR_KEY5X5_MODE_2},
    {PAD_GPIOE_12, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_13_tbl[] = {
    {PAD_GPIOE_13, PADGPIO_BANK, REG_GPIOE_13_GPIO_MODE, REG_GPIOE_13_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_13, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT1, PINMUX_FOR_ETH_MODE_2},
    {PAD_GPIOE_13, PADTOP_BANK, REG_QSPI1_MODE, REG_QSPI1_MODE_MASK, BIT1, PINMUX_FOR_QSPI1_MODE_1},
    {PAD_GPIOE_13, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_13, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_13, PADTOP_BANK, REG_EJ_MODE, REG_EJ_MODE_MASK, BIT7, PINMUX_FOR_EJ_MODE_1},
    {PAD_GPIOE_13, PADTOP_BANK, REG_FUART_MODE, REG_FUART_MODE_MASK, BIT8, PINMUX_FOR_FUART_MODE_1},
    {PAD_GPIOE_13, PADTOP_BANK, REG_MSPI0_CZ1_MODE, REG_MSPI0_CZ1_MODE_MASK, BIT0, PINMUX_FOR_MSPI0_CZ1_MODE_1},
    {PAD_GPIOE_13, PADTOP_BANK, REG_I2S2_RX_MODE, REG_I2S2_RX_MODE_MASK, BIT11, PINMUX_FOR_I2S2_RX_MODE_2},
    {PAD_GPIOE_13, PADTOP_BANK, REG_I2S2_RXTX_MODE, REG_I2S2_RXTX_MODE_MASK, BIT12, PINMUX_FOR_I2S2_RXTX_MODE_2},
    {PAD_GPIOE_13, PADTOP_BANK, REG_PWMIN4_MODE, REG_PWMIN4_MODE_MASK, BIT11 | BIT10, PINMUX_FOR_PWMIN4_MODE_3},
    {PAD_GPIOE_13, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT5, PINMUX_FOR_KEY7X7_MODE_1},
    {PAD_GPIOE_13, PADTOP_BANK, REG_KEY6X6_MODE, REG_KEY6X6_MODE_MASK, BIT7, PINMUX_FOR_KEY6X6_MODE_1},
    {PAD_GPIOE_13, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT8, PINMUX_FOR_KEY5X5_MODE_1},
    {PAD_GPIOE_13, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT9, PINMUX_FOR_KEY5X5_MODE_2},
    {PAD_GPIOE_13, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_14_tbl[] = {
    {PAD_GPIOE_14, PADGPIO_BANK, REG_GPIOE_14_GPIO_MODE, REG_GPIOE_14_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_14, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT1, PINMUX_FOR_ETH_MODE_2},
    {PAD_GPIOE_14, PADTOP_BANK, REG_QSPI1_MODE, REG_QSPI1_MODE_MASK, BIT1, PINMUX_FOR_QSPI1_MODE_1},
    {PAD_GPIOE_14, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_14, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_14, PADTOP_BANK, REG_MSPI0_MODE, REG_MSPI0_MODE_MASK, BIT4, PINMUX_FOR_MSPI0_MODE_1},
    {PAD_GPIOE_14, PADTOP_BANK, REG_I2S2_RX_MODE, REG_I2S2_RX_MODE_MASK, BIT11, PINMUX_FOR_I2S2_RX_MODE_2},
    {PAD_GPIOE_14, PADTOP_BANK, REG_I2S2_RXTX_MODE, REG_I2S2_RXTX_MODE_MASK, BIT12, PINMUX_FOR_I2S2_RXTX_MODE_2},
    {PAD_GPIOE_14, PADTOP_BANK, REG_PWMIN5_MODE, REG_PWMIN5_MODE_MASK, BIT13 | BIT12, PINMUX_FOR_PWMIN5_MODE_3},
    {PAD_GPIOE_14, PADTOP_BANK, REG_PWMIN10_MODE, REG_PWMIN10_MODE_MASK, BIT3 | BIT2, PINMUX_FOR_PWMIN10_MODE_3},
    {PAD_GPIOE_14, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT5, PINMUX_FOR_KEY7X7_MODE_1},
    {PAD_GPIOE_14, PADTOP_BANK, REG_KEY6X6_MODE, REG_KEY6X6_MODE_MASK, BIT7, PINMUX_FOR_KEY6X6_MODE_1},
    {PAD_GPIOE_14, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT8, PINMUX_FOR_KEY5X5_MODE_1},
    {PAD_GPIOE_14, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT9, PINMUX_FOR_KEY5X5_MODE_2},
    {PAD_GPIOE_14, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_15_tbl[] = {
    {PAD_GPIOE_15, PADGPIO_BANK, REG_GPIOE_15_GPIO_MODE, REG_GPIOE_15_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_15, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT1, PINMUX_FOR_ETH_MODE_2},
    {PAD_GPIOE_15, PADTOP_BANK, REG_QSPI1_MODE, REG_QSPI1_MODE_MASK, BIT1, PINMUX_FOR_QSPI1_MODE_1},
    {PAD_GPIOE_15, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_15, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_15, PADTOP_BANK, REG_UART8_MODE, REG_UART8_MODE_MASK, BIT5, PINMUX_FOR_UART8_MODE_1},
    {PAD_GPIOE_15, PADTOP_BANK, REG_MSPI0_MODE, REG_MSPI0_MODE_MASK, BIT4, PINMUX_FOR_MSPI0_MODE_1},
    {PAD_GPIOE_15, PADTOP_BANK, REG_I2S2_MCK_MODE, REG_I2S2_MCK_MODE_MASK, BIT11, PINMUX_FOR_I2S2_MCK_MODE_2},
    {PAD_GPIOE_15, PADTOP_BANK, REG_PWMIN6_MODE, REG_PWMIN6_MODE_MASK, BIT15 | BIT14, PINMUX_FOR_PWMIN6_MODE_3},
    {PAD_GPIOE_15, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT5, PINMUX_FOR_KEY7X7_MODE_1},
    {PAD_GPIOE_15, PADTOP_BANK, REG_KEY6X6_MODE, REG_KEY6X6_MODE_MASK, BIT7, PINMUX_FOR_KEY6X6_MODE_1},
    {PAD_GPIOE_15, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT8, PINMUX_FOR_KEY5X5_MODE_1},
    {PAD_GPIOE_15, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT9, PINMUX_FOR_KEY5X5_MODE_2},
    {PAD_GPIOE_15, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_16_tbl[] = {
    {PAD_GPIOE_16, PADGPIO_BANK, REG_GPIOE_16_GPIO_MODE, REG_GPIOE_16_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_16, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT1, PINMUX_FOR_ETH_MODE_2},
    {PAD_GPIOE_16, PADTOP_BANK, REG_QSPI1_MODE, REG_QSPI1_MODE_MASK, BIT1, PINMUX_FOR_QSPI1_MODE_1},
    {PAD_GPIOE_16, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_16, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_16, PADTOP_BANK, REG_UART8_MODE, REG_UART8_MODE_MASK, BIT5, PINMUX_FOR_UART8_MODE_1},
    {PAD_GPIOE_16, PADTOP_BANK, REG_MSPI0_MODE, REG_MSPI0_MODE_MASK, BIT4, PINMUX_FOR_MSPI0_MODE_1},
    {PAD_GPIOE_16, PADTOP_BANK, REG_PWMIN7_MODE, REG_PWMIN7_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_PWMIN7_MODE_3},
    {PAD_GPIOE_16, PADTOP_BANK, REG_PWMIN11_MODE, REG_PWMIN11_MODE_MASK, BIT7 | BIT6, PINMUX_FOR_PWMIN11_MODE_3},
    {PAD_GPIOE_16, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT5, PINMUX_FOR_KEY7X7_MODE_1},
    {PAD_GPIOE_16, PADTOP_BANK, REG_KEY6X6_MODE, REG_KEY6X6_MODE_MASK, BIT7, PINMUX_FOR_KEY6X6_MODE_1},
    {PAD_GPIOE_16, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT8, PINMUX_FOR_KEY5X5_MODE_1},
    {PAD_GPIOE_16, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT9, PINMUX_FOR_KEY5X5_MODE_2},
    {PAD_GPIOE_16, PADTOP_BANK, REG_IR0_IN_MODE, REG_IR0_IN_MODE_MASK, BIT5, PINMUX_FOR_IR0_IN_MODE_2},
    {PAD_GPIOE_16, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_17_tbl[] = {
    {PAD_GPIOE_17, PADGPIO_BANK, REG_GPIOE_17_GPIO_MODE, REG_GPIOE_17_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_17, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT1, PINMUX_FOR_ETH_MODE_2},
    {PAD_GPIOE_17, PADTOP_BANK, REG_QSPI1_MODE, REG_QSPI1_MODE_MASK, BIT1, PINMUX_FOR_QSPI1_MODE_1},
    {PAD_GPIOE_17, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_17, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_17, PADTOP_BANK, REG_MSPI0_MODE, REG_MSPI0_MODE_MASK, BIT4, PINMUX_FOR_MSPI0_MODE_1},
    {PAD_GPIOE_17, PADTOP_BANK, REG_I2S0_6W_MODE, REG_I2S0_6W_MODE_MASK, BIT3, PINMUX_FOR_I2S0_6W_MODE_2},
    {PAD_GPIOE_17, PADTOP_BANK, REG_PWM_COMP0_MODE, REG_PWM_COMP0_MODE_MASK, BIT8, PINMUX_FOR_PWM_COMP0_MODE_1},
    {PAD_GPIOE_17, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT5, PINMUX_FOR_KEY7X7_MODE_1},
    {PAD_GPIOE_17, PADTOP_BANK, REG_KEY6X6_MODE, REG_KEY6X6_MODE_MASK, BIT7, PINMUX_FOR_KEY6X6_MODE_1},
    {PAD_GPIOE_17, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT8, PINMUX_FOR_KEY5X5_MODE_1},
    {PAD_GPIOE_17, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT9, PINMUX_FOR_KEY5X5_MODE_2},
    {PAD_GPIOE_17, PADTOP_BANK, REG_IR1_IN_MODE, REG_IR1_IN_MODE_MASK, BIT7, PINMUX_FOR_IR1_IN_MODE_2},
    {PAD_GPIOE_17, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_18_tbl[] = {
    {PAD_GPIOE_18, PADGPIO_BANK, REG_GPIOE_18_GPIO_MODE, REG_GPIOE_18_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_18, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT1, PINMUX_FOR_ETH_MODE_2},
    {PAD_GPIOE_18, PADTOP_BANK, REG_QSPI1_MODE, REG_QSPI1_MODE_MASK, BIT1, PINMUX_FOR_QSPI1_MODE_1},
    {PAD_GPIOE_18, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_18, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_GPIOE_18, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_18, PADTOP_BANK, REG_I2S0_6W_MODE, REG_I2S0_6W_MODE_MASK, BIT3, PINMUX_FOR_I2S0_6W_MODE_2},
    {PAD_GPIOE_18, PADTOP_BANK, REG_PWM_COMP0_MODE, REG_PWM_COMP0_MODE_MASK, BIT8, PINMUX_FOR_PWM_COMP0_MODE_1},
    {PAD_GPIOE_18, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT5, PINMUX_FOR_KEY7X7_MODE_1},
    {PAD_GPIOE_18, PADTOP_BANK, REG_KEY6X6_MODE, REG_KEY6X6_MODE_MASK, BIT7, PINMUX_FOR_KEY6X6_MODE_1},
    {PAD_GPIOE_18, PADTOP_BANK, REG_KEY5X5_MODE, REG_KEY5X5_MODE_MASK, BIT9, PINMUX_FOR_KEY5X5_MODE_2},
    {PAD_GPIOE_18, PADTOP_BANK, REG_IR2_IN_MODE, REG_IR2_IN_MODE_MASK, BIT11, PINMUX_FOR_IR2_IN_MODE_2},
    {PAD_GPIOE_18, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_19_tbl[] = {
    {PAD_GPIOE_19, PADGPIO_BANK, REG_GPIOE_19_GPIO_MODE, REG_GPIOE_19_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_19, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT1, PINMUX_FOR_ETH_MODE_2},
    {PAD_GPIOE_19, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_GPIOE_19, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_GPIOE_19, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_GPIOE_19, PADTOP_BANK, REG_UART7_MODE, REG_UART7_MODE_MASK, BIT3, PINMUX_FOR_UART7_MODE_2},
    {PAD_GPIOE_19, PADTOP_BANK, REG_I2S0_6W_MODE, REG_I2S0_6W_MODE_MASK, BIT3, PINMUX_FOR_I2S0_6W_MODE_2},
    {PAD_GPIOE_19, PADTOP_BANK, REG_SPDIF_MODE, REG_SPDIF_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_SPDIF_MODE_3},
    {PAD_GPIOE_19, PADTOP_BANK, REG_SPDIF_MODE, REG_SPDIF_MODE_MASK, BIT11 | BIT10, PINMUX_FOR_SPDIF_MODE_6},
    {PAD_GPIOE_19, PADTOP_BANK, REG_PWM_COMP0_MODE, REG_PWM_COMP0_MODE_MASK, BIT9, PINMUX_FOR_PWM_COMP0_MODE_2},
    {PAD_GPIOE_19, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT5, PINMUX_FOR_KEY7X7_MODE_1},
    {PAD_GPIOE_19, PADTOP_BANK, REG_IR3_IN_MODE, REG_IR3_IN_MODE_MASK, BIT13, PINMUX_FOR_IR3_IN_MODE_2},
    {PAD_GPIOE_19, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioe_20_tbl[] = {
    {PAD_GPIOE_20, PADGPIO_BANK, REG_GPIOE_20_GPIO_MODE, REG_GPIOE_20_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_20, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_ETH_MODE_3},
    {PAD_GPIOE_20, PADTOP_BANK, REG_QSPI1CSZ2_MODE, REG_QSPI1CSZ2_MODE_MASK, BIT2, PINMUX_FOR_QSPI1CSZ2_MODE_2},
    {PAD_GPIOE_20, PADTOP_BANK, REG_UART7_MODE, REG_UART7_MODE_MASK, BIT3, PINMUX_FOR_UART7_MODE_2},
    {PAD_GPIOE_20, PADTOP_BANK, REG_SPDIF_MODE, REG_SPDIF_MODE_MASK, BIT11, PINMUX_FOR_SPDIF_MODE_4},
    {PAD_GPIOE_20, PADTOP_BANK, REG_SPDIF_MODE, REG_SPDIF_MODE_MASK, BIT11 | BIT10, PINMUX_FOR_SPDIF_MODE_6},
    {PAD_GPIOE_20, PADTOP_BANK, REG_PWM_COMP0_MODE, REG_PWM_COMP0_MODE_MASK, BIT9, PINMUX_FOR_PWM_COMP0_MODE_2},
};
const hal_gpio_st_padmux_info gpioe_21_tbl[] = {
    {PAD_GPIOE_21, PADGPIO_BANK, REG_GPIOE_21_GPIO_MODE, REG_GPIOE_21_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_21, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_ETH_MODE_3},
    {PAD_GPIOE_21, PADTOP_BANK, REG_QSPI1_MODE, REG_QSPI1_MODE_MASK, BIT2, PINMUX_FOR_QSPI1_MODE_2},
    {PAD_GPIOE_21, PADTOP_BANK, REG_EJ_MODE, REG_EJ_MODE_MASK, BIT8, PINMUX_FOR_EJ_MODE_2},
    {PAD_GPIOE_21, PADTOP_BANK, REG_I2C2_MODE, REG_I2C2_MODE_MASK, BIT8, PINMUX_FOR_I2C2_MODE_1},
    {PAD_GPIOE_21, PADTOP_BANK, REG_MSPI0_MODE, REG_MSPI0_MODE_MASK, BIT6, PINMUX_FOR_MSPI0_MODE_4},
    {PAD_GPIOE_21, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT6 | BIT4, PINMUX_FOR_MSPI1_MODE_5},
    {PAD_GPIOE_21, PADTOP_BANK, REG_I2S1_TX_MODE, REG_I2S1_TX_MODE_MASK, BIT3 | BIT2, PINMUX_FOR_I2S1_TX_MODE_3},
    {PAD_GPIOE_21, PADTOP_BANK, REG_PWM2_MODE, REG_PWM2_MODE_MASK, BIT9, PINMUX_FOR_PWM2_MODE_2},
    {PAD_GPIOE_21, PADTOP_BANK, REG_PWM_COMP0_MODE, REG_PWM_COMP0_MODE_MASK, BIT9 | BIT8, PINMUX_FOR_PWM_COMP0_MODE_3},
};
const hal_gpio_st_padmux_info gpioe_22_tbl[] = {
    {PAD_GPIOE_22, PADGPIO_BANK, REG_GPIOE_22_GPIO_MODE, REG_GPIOE_22_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_22, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_ETH_MODE_3},
    {PAD_GPIOE_22, PADTOP_BANK, REG_QSPI1_MODE, REG_QSPI1_MODE_MASK, BIT2, PINMUX_FOR_QSPI1_MODE_2},
    {PAD_GPIOE_22, PADTOP_BANK, REG_EJ_MODE, REG_EJ_MODE_MASK, BIT8, PINMUX_FOR_EJ_MODE_2},
    {PAD_GPIOE_22, PADTOP_BANK, REG_I2C2_MODE, REG_I2C2_MODE_MASK, BIT8, PINMUX_FOR_I2C2_MODE_1},
    {PAD_GPIOE_22, PADTOP_BANK, REG_MSPI0_MODE, REG_MSPI0_MODE_MASK, BIT6, PINMUX_FOR_MSPI0_MODE_4},
    {PAD_GPIOE_22, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT6 | BIT4, PINMUX_FOR_MSPI1_MODE_5},
    {PAD_GPIOE_22, PADTOP_BANK, REG_I2S1_TX_MODE, REG_I2S1_TX_MODE_MASK, BIT3 | BIT2, PINMUX_FOR_I2S1_TX_MODE_3},
    {PAD_GPIOE_22, PADTOP_BANK, REG_PWM3_MODE, REG_PWM3_MODE_MASK, BIT13, PINMUX_FOR_PWM3_MODE_2},
    {PAD_GPIOE_22, PADTOP_BANK, REG_PWM_COMP0_MODE, REG_PWM_COMP0_MODE_MASK, BIT9 | BIT8, PINMUX_FOR_PWM_COMP0_MODE_3},
};
const hal_gpio_st_padmux_info gpioe_23_tbl[] = {
    {PAD_GPIOE_23, PADGPIO_BANK, REG_GPIOE_23_GPIO_MODE, REG_GPIOE_23_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_23, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_ETH_MODE_3},
    {PAD_GPIOE_23, PADTOP_BANK, REG_QSPI1_MODE, REG_QSPI1_MODE_MASK, BIT2, PINMUX_FOR_QSPI1_MODE_2},
    {PAD_GPIOE_23, PADTOP_BANK, REG_EJ_MODE, REG_EJ_MODE_MASK, BIT8, PINMUX_FOR_EJ_MODE_2},
    {PAD_GPIOE_23, PADTOP_BANK, REG_I2C3_MODE, REG_I2C3_MODE_MASK, BIT0, PINMUX_FOR_I2C3_MODE_1},
    {PAD_GPIOE_23, PADTOP_BANK, REG_MSPI0_MODE, REG_MSPI0_MODE_MASK, BIT6, PINMUX_FOR_MSPI0_MODE_4},
    {PAD_GPIOE_23, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT6 | BIT4, PINMUX_FOR_MSPI1_MODE_5},
    {PAD_GPIOE_23, PADTOP_BANK, REG_I2S1_TX_MODE, REG_I2S1_TX_MODE_MASK, BIT3 | BIT2, PINMUX_FOR_I2S1_TX_MODE_3},
    {PAD_GPIOE_23, PADTOP_BANK, REG_I2S1_RXTX_MODE, REG_I2S1_RXTX_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_I2S1_RXTX_MODE_3},
    {PAD_GPIOE_23, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT2, PINMUX_FOR_DMIC_8CH_MODE_4},
    {PAD_GPIOE_23, PADTOP_BANK, REG_DMIC_6CH_MODE, REG_DMIC_6CH_MODE_MASK, BIT5, PINMUX_FOR_DMIC_6CH_MODE_4},
    {PAD_GPIOE_23, PADTOP_BANK, REG_DMIC_4CH_MODE, REG_DMIC_4CH_MODE_MASK, BIT2, PINMUX_FOR_DMIC_4CH_MODE_4},
    {PAD_GPIOE_23, PADTOP_BANK, REG_DMIC_2CH_MODE, REG_DMIC_2CH_MODE_MASK, BIT10, PINMUX_FOR_DMIC_2CH_MODE_4},
    {PAD_GPIOE_23, PADTOP_BANK, REG_PWM4_MODE, REG_PWM4_MODE_MASK, BIT1, PINMUX_FOR_PWM4_MODE_2},
    {PAD_GPIOE_23, PADTOP_BANK, REG_PWM_COMP1_MODE, REG_PWM_COMP1_MODE_MASK, BIT10, PINMUX_FOR_PWM_COMP1_MODE_1},
};
const hal_gpio_st_padmux_info gpioe_24_tbl[] = {
    {PAD_GPIOE_24, PADGPIO_BANK, REG_GPIOE_24_GPIO_MODE, REG_GPIOE_24_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_24, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_ETH_MODE_3},
    {PAD_GPIOE_24, PADTOP_BANK, REG_QSPI1_MODE, REG_QSPI1_MODE_MASK, BIT2, PINMUX_FOR_QSPI1_MODE_2},
    {PAD_GPIOE_24, PADTOP_BANK, REG_EJ_MODE, REG_EJ_MODE_MASK, BIT8, PINMUX_FOR_EJ_MODE_2},
    {PAD_GPIOE_24, PADTOP_BANK, REG_I2C3_MODE, REG_I2C3_MODE_MASK, BIT0, PINMUX_FOR_I2C3_MODE_1},
    {PAD_GPIOE_24, PADTOP_BANK, REG_MSPI0_MODE, REG_MSPI0_MODE_MASK, BIT6, PINMUX_FOR_MSPI0_MODE_4},
    {PAD_GPIOE_24, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT6 | BIT4, PINMUX_FOR_MSPI1_MODE_5},
    {PAD_GPIOE_24, PADTOP_BANK, REG_I2S1_RX_MODE, REG_I2S1_RX_MODE_MASK, BIT15 | BIT14, PINMUX_FOR_I2S1_RX_MODE_3},
    {PAD_GPIOE_24, PADTOP_BANK, REG_I2S1_RXTX_MODE, REG_I2S1_RXTX_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_I2S1_RXTX_MODE_3},
    {PAD_GPIOE_24, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT2, PINMUX_FOR_DMIC_8CH_MODE_4},
    {PAD_GPIOE_24, PADTOP_BANK, REG_DMIC_6CH_MODE, REG_DMIC_6CH_MODE_MASK, BIT5, PINMUX_FOR_DMIC_6CH_MODE_4},
    {PAD_GPIOE_24, PADTOP_BANK, REG_DMIC_4CH_MODE, REG_DMIC_4CH_MODE_MASK, BIT2, PINMUX_FOR_DMIC_4CH_MODE_4},
    {PAD_GPIOE_24, PADTOP_BANK, REG_DMIC_2CH_MODE, REG_DMIC_2CH_MODE_MASK, BIT10, PINMUX_FOR_DMIC_2CH_MODE_4},
    {PAD_GPIOE_24, PADTOP_BANK, REG_PWM5_MODE, REG_PWM5_MODE_MASK, BIT5, PINMUX_FOR_PWM5_MODE_2},
    {PAD_GPIOE_24, PADTOP_BANK, REG_PWM_COMP1_MODE, REG_PWM_COMP1_MODE_MASK, BIT10, PINMUX_FOR_PWM_COMP1_MODE_1},
};
const hal_gpio_st_padmux_info gpioe_25_tbl[] = {
    {PAD_GPIOE_25, PADGPIO_BANK, REG_GPIOE_25_GPIO_MODE, REG_GPIOE_25_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_25, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_ETH_MODE_3},
    {PAD_GPIOE_25, PADTOP_BANK, REG_QSPI1_MODE, REG_QSPI1_MODE_MASK, BIT2, PINMUX_FOR_QSPI1_MODE_2},
    {PAD_GPIOE_25, PADTOP_BANK, REG_UART5_MODE, REG_UART5_MODE_MASK, BIT6, PINMUX_FOR_UART5_MODE_4},
    {PAD_GPIOE_25, PADTOP_BANK, REG_I2C0_MODE, REG_I2C0_MODE_MASK, BIT2 | BIT0, PINMUX_FOR_I2C0_MODE_5},
    {PAD_GPIOE_25, PADTOP_BANK, REG_I2S1_RX_MODE, REG_I2S1_RX_MODE_MASK, BIT15 | BIT14, PINMUX_FOR_I2S1_RX_MODE_3},
    {PAD_GPIOE_25, PADTOP_BANK, REG_I2S1_RXTX_MODE, REG_I2S1_RXTX_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_I2S1_RXTX_MODE_3},
    {PAD_GPIOE_25, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT2, PINMUX_FOR_DMIC_8CH_MODE_4},
    {PAD_GPIOE_25, PADTOP_BANK, REG_DMIC_6CH_MODE, REG_DMIC_6CH_MODE_MASK, BIT5, PINMUX_FOR_DMIC_6CH_MODE_4},
    {PAD_GPIOE_25, PADTOP_BANK, REG_DMIC_4CH_MODE, REG_DMIC_4CH_MODE_MASK, BIT2, PINMUX_FOR_DMIC_4CH_MODE_4},
    {PAD_GPIOE_25, PADTOP_BANK, REG_PWM6_MODE, REG_PWM6_MODE_MASK, BIT9, PINMUX_FOR_PWM6_MODE_2},
    {PAD_GPIOE_25, PADTOP_BANK, REG_PWM_COMP1_MODE, REG_PWM_COMP1_MODE_MASK, BIT11, PINMUX_FOR_PWM_COMP1_MODE_2},
};
const hal_gpio_st_padmux_info gpioe_26_tbl[] = {
    {PAD_GPIOE_26, PADGPIO_BANK, REG_GPIOE_26_GPIO_MODE, REG_GPIOE_26_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_26, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_ETH_MODE_3},
    {PAD_GPIOE_26, PADTOP_BANK, REG_QSPI1_MODE, REG_QSPI1_MODE_MASK, BIT2, PINMUX_FOR_QSPI1_MODE_2},
    {PAD_GPIOE_26, PADTOP_BANK, REG_UART5_MODE, REG_UART5_MODE_MASK, BIT6, PINMUX_FOR_UART5_MODE_4},
    {PAD_GPIOE_26, PADTOP_BANK, REG_I2C0_MODE, REG_I2C0_MODE_MASK, BIT2 | BIT0, PINMUX_FOR_I2C0_MODE_5},
    {PAD_GPIOE_26, PADTOP_BANK, REG_I2S1_RX_MODE, REG_I2S1_RX_MODE_MASK, BIT15 | BIT14, PINMUX_FOR_I2S1_RX_MODE_3},
    {PAD_GPIOE_26, PADTOP_BANK, REG_I2S1_RXTX_MODE, REG_I2S1_RXTX_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_I2S1_RXTX_MODE_3},
    {PAD_GPIOE_26, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT2, PINMUX_FOR_DMIC_8CH_MODE_4},
    {PAD_GPIOE_26, PADTOP_BANK, REG_DMIC_6CH_MODE, REG_DMIC_6CH_MODE_MASK, BIT5, PINMUX_FOR_DMIC_6CH_MODE_4},
    {PAD_GPIOE_26, PADTOP_BANK, REG_PWM7_MODE, REG_PWM7_MODE_MASK, BIT13, PINMUX_FOR_PWM7_MODE_2},
    {PAD_GPIOE_26, PADTOP_BANK, REG_PWM_COMP1_MODE, REG_PWM_COMP1_MODE_MASK, BIT11, PINMUX_FOR_PWM_COMP1_MODE_2},
};
const hal_gpio_st_padmux_info gpioe_27_tbl[] = {
    {PAD_GPIOE_27, PADGPIO_BANK, REG_GPIOE_27_GPIO_MODE, REG_GPIOE_27_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_27, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_ETH_MODE_3},
    {PAD_GPIOE_27, PADTOP_BANK, REG_UART4_MODE, REG_UART4_MODE_MASK, BIT0, PINMUX_FOR_UART4_MODE_1},
    {PAD_GPIOE_27, PADTOP_BANK, REG_I2S1_MCK_MODE, REG_I2S1_MCK_MODE_MASK, BIT3 | BIT2, PINMUX_FOR_I2S1_MCK_MODE_3},
    {PAD_GPIOE_27, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT2, PINMUX_FOR_DMIC_8CH_MODE_4},
    {PAD_GPIOE_27, PADTOP_BANK, REG_PWM8_MODE, REG_PWM8_MODE_MASK, BIT1, PINMUX_FOR_PWM8_MODE_2},
    {PAD_GPIOE_27, PADTOP_BANK, REG_PWM_COMP1_MODE, REG_PWM_COMP1_MODE_MASK, BIT11 | BIT10,
     PINMUX_FOR_PWM_COMP1_MODE_3},
};
const hal_gpio_st_padmux_info gpioe_28_tbl[] = {
    {PAD_GPIOE_28, PADGPIO_BANK, REG_GPIOE_28_GPIO_MODE, REG_GPIOE_28_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOE_28, PADTOP_BANK, REG_ETH_MODE, REG_ETH_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_ETH_MODE_3},
    {PAD_GPIOE_28, PADTOP_BANK, REG_UART4_MODE, REG_UART4_MODE_MASK, BIT0, PINMUX_FOR_UART4_MODE_1},
    {PAD_GPIOE_28, PADTOP_BANK, REG_PWM9_MODE, REG_PWM9_MODE_MASK, BIT5, PINMUX_FOR_PWM9_MODE_2},
    {PAD_GPIOE_28, PADTOP_BANK, REG_PWM_COMP1_MODE, REG_PWM_COMP1_MODE_MASK, BIT11 | BIT10,
     PINMUX_FOR_PWM_COMP1_MODE_3},
};
const hal_gpio_st_padmux_info gpioa_00_tbl[] = {
    {PAD_GPIOA_00, PADGPIO_BANK, REG_GPIOA_00_GPIO_MODE, REG_GPIOA_00_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_00, PADTOP_BANK, REG_SDIO_MODE, REG_SDIO_MODE_MASK, BIT10, PINMUX_FOR_SDIO_MODE_1},
    {PAD_GPIOA_00, PADTOP_BANK, REG_PWM10_MODE, REG_PWM10_MODE_MASK, BIT1, PINMUX_FOR_PWM10_MODE_2},
    {PAD_GPIOA_00, PADTOP_BANK, REG_PWM_COMP2_MODE, REG_PWM_COMP2_MODE_MASK, BIT10, PINMUX_FOR_PWM_COMP2_MODE_1},
};
const hal_gpio_st_padmux_info gpioa_01_tbl[] = {
    {PAD_GPIOA_01, PADGPIO_BANK, REG_GPIOA_01_GPIO_MODE, REG_GPIOA_01_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_01, PADTOP_BANK, REG_SDIO_MODE, REG_SDIO_MODE_MASK, BIT10, PINMUX_FOR_SDIO_MODE_1},
    {PAD_GPIOA_01, PADTOP_BANK, REG_I2S0_TX_MODE, REG_I2S0_TX_MODE_MASK, BIT13, PINMUX_FOR_I2S0_TX_MODE_2},
    {PAD_GPIOA_01, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8 | BIT6,
     PINMUX_FOR_I2S0_4W_TX_MODE_5},
    {PAD_GPIOA_01, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8 | BIT7,
     PINMUX_FOR_I2S0_4W_TX_MODE_6},
    {PAD_GPIOA_01, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8 | BIT7 | BIT6,
     PINMUX_FOR_I2S0_4W_TX_MODE_7},
    {PAD_GPIOA_01, PADTOP_BANK, REG_I2S0_6W_MODE, REG_I2S0_6W_MODE_MASK, BIT2, PINMUX_FOR_I2S0_6W_MODE_1},
    {PAD_GPIOA_01, PADTOP_BANK, REG_PWM11_MODE, REG_PWM11_MODE_MASK, BIT9, PINMUX_FOR_PWM11_MODE_2},
    {PAD_GPIOA_01, PADTOP_BANK, REG_PWM_COMP2_MODE, REG_PWM_COMP2_MODE_MASK, BIT10, PINMUX_FOR_PWM_COMP2_MODE_1},
};
const hal_gpio_st_padmux_info gpioa_02_tbl[] = {
    {PAD_GPIOA_02, PADGPIO_BANK, REG_GPIOA_02_GPIO_MODE, REG_GPIOA_02_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_02, PADTOP_BANK, REG_SDIO_MODE, REG_SDIO_MODE_MASK, BIT10, PINMUX_FOR_SDIO_MODE_1},
    {PAD_GPIOA_02, PADTOP_BANK, REG_I2S0_TX_MODE, REG_I2S0_TX_MODE_MASK, BIT13, PINMUX_FOR_I2S0_TX_MODE_2},
    {PAD_GPIOA_02, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8 | BIT6,
     PINMUX_FOR_I2S0_4W_TX_MODE_5},
    {PAD_GPIOA_02, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8 | BIT7,
     PINMUX_FOR_I2S0_4W_TX_MODE_6},
    {PAD_GPIOA_02, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8 | BIT7 | BIT6,
     PINMUX_FOR_I2S0_4W_TX_MODE_7},
    {PAD_GPIOA_02, PADTOP_BANK, REG_I2S0_6W_MODE, REG_I2S0_6W_MODE_MASK, BIT2, PINMUX_FOR_I2S0_6W_MODE_1},
    {PAD_GPIOA_02, PADTOP_BANK, REG_PWM12_MODE, REG_PWM12_MODE_MASK, BIT7, PINMUX_FOR_PWM12_MODE_2},
    {PAD_GPIOA_02, PADTOP_BANK, REG_PWM_COMP2_MODE, REG_PWM_COMP2_MODE_MASK, BIT11, PINMUX_FOR_PWM_COMP2_MODE_2},
};
const hal_gpio_st_padmux_info gpioa_03_tbl[] = {
    {PAD_GPIOA_03, PADGPIO_BANK, REG_GPIOA_03_GPIO_MODE, REG_GPIOA_03_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_03, PADTOP_BANK, REG_SDIO_MODE, REG_SDIO_MODE_MASK, BIT10, PINMUX_FOR_SDIO_MODE_1},
    {PAD_GPIOA_03, PADTOP_BANK, REG_I2S0_TX_MODE, REG_I2S0_TX_MODE_MASK, BIT13, PINMUX_FOR_I2S0_TX_MODE_2},
    {PAD_GPIOA_03, PADTOP_BANK, REG_I2S0_RXTX_MODE, REG_I2S0_RXTX_MODE_MASK, BIT1, PINMUX_FOR_I2S0_RXTX_MODE_2},
    {PAD_GPIOA_03, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8 | BIT6,
     PINMUX_FOR_I2S0_4W_TX_MODE_5},
    {PAD_GPIOA_03, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8 | BIT7,
     PINMUX_FOR_I2S0_4W_TX_MODE_6},
    {PAD_GPIOA_03, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8 | BIT7 | BIT6,
     PINMUX_FOR_I2S0_4W_TX_MODE_7},
    {PAD_GPIOA_03, PADTOP_BANK, REG_PWM13_MODE, REG_PWM13_MODE_MASK, BIT14, PINMUX_FOR_PWM13_MODE_2},
    {PAD_GPIOA_03, PADTOP_BANK, REG_PWM_COMP2_MODE, REG_PWM_COMP2_MODE_MASK, BIT11, PINMUX_FOR_PWM_COMP2_MODE_2},
};
const hal_gpio_st_padmux_info gpioa_04_tbl[] = {
    {PAD_GPIOA_04, PADGPIO_BANK, REG_GPIOA_04_GPIO_MODE, REG_GPIOA_04_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_04, PADTOP_BANK, REG_SDIO_MODE, REG_SDIO_MODE_MASK, BIT10, PINMUX_FOR_SDIO_MODE_1},
    {PAD_GPIOA_04, PADTOP_BANK, REG_I2S0_RX_MODE, REG_I2S0_RX_MODE_MASK, BIT9, PINMUX_FOR_I2S0_RX_MODE_2},
    {PAD_GPIOA_04, PADTOP_BANK, REG_I2S0_RXTX_MODE, REG_I2S0_RXTX_MODE_MASK, BIT1, PINMUX_FOR_I2S0_RXTX_MODE_2},
    {PAD_GPIOA_04, PADTOP_BANK, REG_PWM14_MODE, REG_PWM14_MODE_MASK, BIT9, PINMUX_FOR_PWM14_MODE_2},
    {PAD_GPIOA_04, PADTOP_BANK, REG_PWM_COMP2_MODE, REG_PWM_COMP2_MODE_MASK, BIT11 | BIT10,
     PINMUX_FOR_PWM_COMP2_MODE_3},
};
const hal_gpio_st_padmux_info gpioa_05_tbl[] = {
    {PAD_GPIOA_05, PADGPIO_BANK, REG_GPIOA_05_GPIO_MODE, REG_GPIOA_05_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_05, PADTOP_BANK, REG_SDIO_MODE, REG_SDIO_MODE_MASK, BIT10, PINMUX_FOR_SDIO_MODE_1},
    {PAD_GPIOA_05, PADTOP_BANK, REG_I2S0_RX_MODE, REG_I2S0_RX_MODE_MASK, BIT9, PINMUX_FOR_I2S0_RX_MODE_2},
    {PAD_GPIOA_05, PADTOP_BANK, REG_I2S0_RXTX_MODE, REG_I2S0_RXTX_MODE_MASK, BIT1, PINMUX_FOR_I2S0_RXTX_MODE_2},
    {PAD_GPIOA_05, PADTOP_BANK, REG_PWM15_MODE, REG_PWM15_MODE_MASK, BIT12, PINMUX_FOR_PWM15_MODE_2},
    {PAD_GPIOA_05, PADTOP_BANK, REG_PWM_COMP2_MODE, REG_PWM_COMP2_MODE_MASK, BIT11 | BIT10,
     PINMUX_FOR_PWM_COMP2_MODE_3},
};
const hal_gpio_st_padmux_info gpioa_06_tbl[] = {
    {PAD_GPIOA_06, PADGPIO_BANK, REG_GPIOA_06_GPIO_MODE, REG_GPIOA_06_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_06, PADTOP_BANK, REG_SDIO_RSTN_MODE, REG_SDIO_RSTN_MODE_MASK, BIT14, PINMUX_FOR_SDIO_RSTN_MODE_1},
    {PAD_GPIOA_06, PADTOP_BANK, REG_SDIO_CDZ_MODE, REG_SDIO_CDZ_MODE_MASK, BIT11, PINMUX_FOR_SDIO_CDZ_MODE_1},
    {PAD_GPIOA_06, PADTOP_BANK, REG_I2S0_RX_MODE, REG_I2S0_RX_MODE_MASK, BIT9, PINMUX_FOR_I2S0_RX_MODE_2},
    {PAD_GPIOA_06, PADTOP_BANK, REG_I2S0_RXTX_MODE, REG_I2S0_RXTX_MODE_MASK, BIT1, PINMUX_FOR_I2S0_RXTX_MODE_2},
    {PAD_GPIOA_06, PADTOP_BANK, REG_PWM16_MODE, REG_PWM16_MODE_MASK, BIT7, PINMUX_FOR_PWM16_MODE_2},
    {PAD_GPIOA_06, PADTOP_BANK, REG_PWM_COMP3_MODE, REG_PWM_COMP3_MODE_MASK, BIT12, PINMUX_FOR_PWM_COMP3_MODE_1},
};
const hal_gpio_st_padmux_info gpioa_07_tbl[] = {
    {PAD_GPIOA_07, PADGPIO_BANK, REG_GPIOA_07_GPIO_MODE, REG_GPIOA_07_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_07, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8 | BIT6,
     PINMUX_FOR_I2S0_4W_TX_MODE_5},
    {PAD_GPIOA_07, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8 | BIT7,
     PINMUX_FOR_I2S0_4W_TX_MODE_6},
    {PAD_GPIOA_07, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8 | BIT7 | BIT6,
     PINMUX_FOR_I2S0_4W_TX_MODE_7},
    {PAD_GPIOA_07, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_DMIC_8CH_MODE_3},
    {PAD_GPIOA_07, PADTOP_BANK, REG_DMIC_6CH_MODE, REG_DMIC_6CH_MODE_MASK, BIT4 | BIT3, PINMUX_FOR_DMIC_6CH_MODE_3},
    {PAD_GPIOA_07, PADTOP_BANK, REG_DMIC_4CH_MODE, REG_DMIC_4CH_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_DMIC_4CH_MODE_3},
    {PAD_GPIOA_07, PADTOP_BANK, REG_DMIC_2CH_MODE, REG_DMIC_2CH_MODE_MASK, BIT9 | BIT8, PINMUX_FOR_DMIC_2CH_MODE_3},
    {PAD_GPIOA_07, PADTOP_BANK, REG_PWM17_MODE, REG_PWM17_MODE_MASK, BIT13, PINMUX_FOR_PWM17_MODE_2},
    {PAD_GPIOA_07, PADTOP_BANK, REG_PWM_COMP3_MODE, REG_PWM_COMP3_MODE_MASK, BIT12, PINMUX_FOR_PWM_COMP3_MODE_1},
};
const hal_gpio_st_padmux_info gpioa_08_tbl[] = {
    {PAD_GPIOA_08, PADGPIO_BANK, REG_GPIOA_08_GPIO_MODE, REG_GPIOA_08_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_08, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8 | BIT7,
     PINMUX_FOR_I2S0_4W_TX_MODE_6},
    {PAD_GPIOA_08, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8 | BIT7 | BIT6,
     PINMUX_FOR_I2S0_4W_TX_MODE_7},
    {PAD_GPIOA_08, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_DMIC_8CH_MODE_3},
    {PAD_GPIOA_08, PADTOP_BANK, REG_DMIC_6CH_MODE, REG_DMIC_6CH_MODE_MASK, BIT4 | BIT3, PINMUX_FOR_DMIC_6CH_MODE_3},
    {PAD_GPIOA_08, PADTOP_BANK, REG_DMIC_4CH_MODE, REG_DMIC_4CH_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_DMIC_4CH_MODE_3},
    {PAD_GPIOA_08, PADTOP_BANK, REG_DMIC_2CH_MODE, REG_DMIC_2CH_MODE_MASK, BIT9 | BIT8, PINMUX_FOR_DMIC_2CH_MODE_3},
    {PAD_GPIOA_08, PADTOP_BANK, REG_PWM_COMP3_MODE, REG_PWM_COMP3_MODE_MASK, BIT13, PINMUX_FOR_PWM_COMP3_MODE_2},
};
const hal_gpio_st_padmux_info gpioa_09_tbl[] = {
    {PAD_GPIOA_09, PADGPIO_BANK, REG_GPIOA_09_GPIO_MODE, REG_GPIOA_09_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_09, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8 | BIT7 | BIT6,
     PINMUX_FOR_I2S0_4W_TX_MODE_7},
    {PAD_GPIOA_09, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_DMIC_8CH_MODE_3},
    {PAD_GPIOA_09, PADTOP_BANK, REG_DMIC_6CH_MODE, REG_DMIC_6CH_MODE_MASK, BIT4 | BIT3, PINMUX_FOR_DMIC_6CH_MODE_3},
    {PAD_GPIOA_09, PADTOP_BANK, REG_DMIC_4CH_MODE, REG_DMIC_4CH_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_DMIC_4CH_MODE_3},
    {PAD_GPIOA_09, PADTOP_BANK, REG_PWM_COMP3_MODE, REG_PWM_COMP3_MODE_MASK, BIT13, PINMUX_FOR_PWM_COMP3_MODE_2},
};
const hal_gpio_st_padmux_info gpioa_10_tbl[] = {
    {PAD_GPIOA_10, PADGPIO_BANK, REG_GPIOA_10_GPIO_MODE, REG_GPIOA_10_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_10, PADTOP_BANK, REG_I2S0_MCK_MODE, REG_I2S0_MCK_MODE_MASK, BIT14, PINMUX_FOR_I2S0_MCK_MODE_2},
    {PAD_GPIOA_10, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_DMIC_8CH_MODE_3},
    {PAD_GPIOA_10, PADTOP_BANK, REG_DMIC_6CH_MODE, REG_DMIC_6CH_MODE_MASK, BIT4 | BIT3, PINMUX_FOR_DMIC_6CH_MODE_3},
    {PAD_GPIOA_10, PADTOP_BANK, REG_PWM_COMP3_MODE, REG_PWM_COMP3_MODE_MASK, BIT13 | BIT12,
     PINMUX_FOR_PWM_COMP3_MODE_3},
};
const hal_gpio_st_padmux_info gpioa_11_tbl[] = {
    {PAD_GPIOA_11, PADGPIO_BANK, REG_GPIOA_11_GPIO_MODE, REG_GPIOA_11_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_11, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_DMIC_8CH_MODE_3},
    {PAD_GPIOA_11, PADTOP_BANK, REG_PWM_COMP3_MODE, REG_PWM_COMP3_MODE_MASK, BIT13 | BIT12,
     PINMUX_FOR_PWM_COMP3_MODE_3},
};
const hal_gpio_st_padmux_info emmc_rst_tbl[] = {
    {PAD_EMMC_RST, PADGPIO_BANK, REG_EMMC_RST_GPIO_MODE, REG_EMMC_RST_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_RST, EMMC_BANK, REG_EMMC_PAD1_IE_MODE, REG_EMMC_PAD1_IE_MODE_MASK, 0, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_RST, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_EMMC_RST, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_EMMC_RST, PADTOP_BANK, REG_EMMC8B_BOOT_MODE, REG_EMMC8B_BOOT_MODE_MASK, BIT14, PINMUX_FOR_EMMC8B_BOOT_MODE_1},
    {PAD_EMMC_RST, PADTOP_BANK, REG_EMMC4B_BOOT_MODE, REG_EMMC4B_BOOT_MODE_MASK, BIT12, PINMUX_FOR_EMMC4B_BOOT_MODE_1},
    {PAD_EMMC_RST, PADTOP_BANK, REG_FCIE_SD_MODE, REG_FCIE_SD_MODE_MASK, BIT7, PINMUX_FOR_FCIE_SD_MODE_1},
    {PAD_EMMC_RST, PADTOP_BANK, REG_PWM_COMP4_MODE, REG_PWM_COMP4_MODE_MASK, BIT14, PINMUX_FOR_PWM_COMP4_MODE_1},
    {PAD_EMMC_RST, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info emmc_clk_tbl[] = {
    {PAD_EMMC_CLK, PADGPIO_BANK, REG_EMMC_CLK_GPIO_MODE, REG_EMMC_CLK_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_CLK, EMMC_BANK, REG_EMMC_PAD0_IE_MODE, REG_EMMC_PAD0_IE_MODE_MASK, 0, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_CLK, PADTOP_BANK, REG_ETH1_MODE, REG_ETH1_MODE_MASK, BIT4, PINMUX_FOR_ETH1_MODE_1},
    {PAD_EMMC_CLK, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_EMMC_CLK, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_EMMC_CLK, PADTOP_BANK, REG_EMMC8B_BOOT_MODE, REG_EMMC8B_BOOT_MODE_MASK, BIT14, PINMUX_FOR_EMMC8B_BOOT_MODE_1},
    {PAD_EMMC_CLK, PADTOP_BANK, REG_EMMC4B_BOOT_MODE, REG_EMMC4B_BOOT_MODE_MASK, BIT12, PINMUX_FOR_EMMC4B_BOOT_MODE_1},
    {PAD_EMMC_CLK, PADTOP_BANK, REG_FCIE_SD_MODE, REG_FCIE_SD_MODE_MASK, BIT7, PINMUX_FOR_FCIE_SD_MODE_1},
    {PAD_EMMC_CLK, PADTOP_BANK, REG_PWM_COMP4_MODE, REG_PWM_COMP4_MODE_MASK, BIT14, PINMUX_FOR_PWM_COMP4_MODE_1},
    {PAD_EMMC_CLK, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info emmc_cmd_tbl[] = {
    {PAD_EMMC_CMD, PADGPIO_BANK, REG_EMMC_CMD_GPIO_MODE, REG_EMMC_CMD_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_CMD, EMMC_BANK, REG_EMMC_PAD1_IE_MODE, REG_EMMC_PAD1_IE_MODE_MASK, 0, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_CMD, PADTOP_BANK, REG_ETH1_MODE, REG_ETH1_MODE_MASK, BIT4, PINMUX_FOR_ETH1_MODE_1},
    {PAD_EMMC_CMD, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_EMMC_CMD, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_EMMC_CMD, PADTOP_BANK, REG_EMMC8B_BOOT_MODE, REG_EMMC8B_BOOT_MODE_MASK, BIT14, PINMUX_FOR_EMMC8B_BOOT_MODE_1},
    {PAD_EMMC_CMD, PADTOP_BANK, REG_EMMC4B_BOOT_MODE, REG_EMMC4B_BOOT_MODE_MASK, BIT12, PINMUX_FOR_EMMC4B_BOOT_MODE_1},
    {PAD_EMMC_CMD, PADTOP_BANK, REG_FCIE_SD_MODE, REG_FCIE_SD_MODE_MASK, BIT7, PINMUX_FOR_FCIE_SD_MODE_1},
    {PAD_EMMC_CMD, PADTOP_BANK, REG_PWM_COMP4_MODE, REG_PWM_COMP4_MODE_MASK, BIT15, PINMUX_FOR_PWM_COMP4_MODE_2},
    {PAD_EMMC_CMD, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info emmc_ds_tbl[] = {
    {PAD_EMMC_DS, PADGPIO_BANK, REG_EMMC_DS_GPIO_MODE, REG_EMMC_DS_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_DS, EMMC_BANK, REG_EMMC_PAD1_IE_MODE, REG_EMMC_PAD1_IE_MODE_MASK, 0, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_DS, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_EMMC_DS, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_EMMC_DS, PADTOP_BANK, REG_EMMC8B_BOOT_MODE, REG_EMMC8B_BOOT_MODE_MASK, BIT14, PINMUX_FOR_EMMC8B_BOOT_MODE_1},
    {PAD_EMMC_DS, PADTOP_BANK, REG_EMMC4B_BOOT_MODE, REG_EMMC4B_BOOT_MODE_MASK, BIT12, PINMUX_FOR_EMMC4B_BOOT_MODE_1},
    {PAD_EMMC_DS, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_EMMC_DS, PADTOP_BANK, REG_PWM13_MODE, REG_PWM13_MODE_MASK, BIT13, PINMUX_FOR_PWM13_MODE_1},
    {PAD_EMMC_DS, PADTOP_BANK, REG_PWM_COMP4_MODE, REG_PWM_COMP4_MODE_MASK, BIT15, PINMUX_FOR_PWM_COMP4_MODE_2},
    {PAD_EMMC_DS, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info emmc_d3_tbl[] = {
    {PAD_EMMC_D3, PADGPIO_BANK, REG_EMMC_D3_GPIO_MODE, REG_EMMC_D3_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_D3, EMMC_BANK, REG_EMMC_PAD2_IE_MODE, REG_EMMC_PAD2_IE_MODE_MASK, 0, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_D3, PADTOP_BANK, REG_ETH1_MODE, REG_ETH1_MODE_MASK, BIT4, PINMUX_FOR_ETH1_MODE_1},
    {PAD_EMMC_D3, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_EMMC_D3, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_EMMC_D3, PADTOP_BANK, REG_EMMC8B_BOOT_MODE, REG_EMMC8B_BOOT_MODE_MASK, BIT14, PINMUX_FOR_EMMC8B_BOOT_MODE_1},
    {PAD_EMMC_D3, PADTOP_BANK, REG_EMMC4B_BOOT_MODE, REG_EMMC4B_BOOT_MODE_MASK, BIT12, PINMUX_FOR_EMMC4B_BOOT_MODE_1},
    {PAD_EMMC_D3, PADTOP_BANK, REG_FCIE_SD_MODE, REG_FCIE_SD_MODE_MASK, BIT7, PINMUX_FOR_FCIE_SD_MODE_1},
    {PAD_EMMC_D3, PADTOP_BANK, REG_PWM_COMP4_MODE, REG_PWM_COMP4_MODE_MASK, BIT15 | BIT14, PINMUX_FOR_PWM_COMP4_MODE_3},
    {PAD_EMMC_D3, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info emmc_d4_tbl[] = {
    {PAD_EMMC_D4, PADGPIO_BANK, REG_EMMC_D4_GPIO_MODE, REG_EMMC_D4_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_D4, EMMC_BANK, REG_EMMC_PAD2_IE_MODE, REG_EMMC_PAD2_IE_MODE_MASK, 0, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_D4, PADTOP_BANK, REG_ETH1_MODE, REG_ETH1_MODE_MASK, BIT4, PINMUX_FOR_ETH1_MODE_1},
    {PAD_EMMC_D4, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_EMMC_D4, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_EMMC_D4, PADTOP_BANK, REG_FUART_MODE, REG_FUART_MODE_MASK, BIT9 | BIT8, PINMUX_FOR_FUART_MODE_3},
    {PAD_EMMC_D4, PADTOP_BANK, REG_FUART_2W_MODE, REG_FUART_2W_MODE_MASK, BIT13 | BIT12, PINMUX_FOR_FUART_2W_MODE_3},
    {PAD_EMMC_D4, PADTOP_BANK, REG_I2C2_MODE, REG_I2C2_MODE_MASK, BIT9, PINMUX_FOR_I2C2_MODE_2},
    {PAD_EMMC_D4, PADTOP_BANK, REG_EMMC8B_BOOT_MODE, REG_EMMC8B_BOOT_MODE_MASK, BIT14, PINMUX_FOR_EMMC8B_BOOT_MODE_1},
    {PAD_EMMC_D4, PADTOP_BANK, REG_PWM14_MODE, REG_PWM14_MODE_MASK, BIT8, PINMUX_FOR_PWM14_MODE_1},
    {PAD_EMMC_D4, PADTOP_BANK, REG_PWM_COMP4_MODE, REG_PWM_COMP4_MODE_MASK, BIT15 | BIT14, PINMUX_FOR_PWM_COMP4_MODE_3},
    {PAD_EMMC_D4, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info emmc_d0_tbl[] = {
    {PAD_EMMC_D0, PADGPIO_BANK, REG_EMMC_D0_GPIO_MODE, REG_EMMC_D0_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_D0, EMMC_BANK, REG_EMMC_PAD2_IE_MODE, REG_EMMC_PAD2_IE_MODE_MASK, 0, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_D0, PADTOP_BANK, REG_ETH1_MODE, REG_ETH1_MODE_MASK, BIT4, PINMUX_FOR_ETH1_MODE_1},
    {PAD_EMMC_D0, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_EMMC_D0, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_EMMC_D0, PADTOP_BANK, REG_EMMC8B_BOOT_MODE, REG_EMMC8B_BOOT_MODE_MASK, BIT14, PINMUX_FOR_EMMC8B_BOOT_MODE_1},
    {PAD_EMMC_D0, PADTOP_BANK, REG_EMMC4B_BOOT_MODE, REG_EMMC4B_BOOT_MODE_MASK, BIT12, PINMUX_FOR_EMMC4B_BOOT_MODE_1},
    {PAD_EMMC_D0, PADTOP_BANK, REG_FCIE_SD_MODE, REG_FCIE_SD_MODE_MASK, BIT7, PINMUX_FOR_FCIE_SD_MODE_1},
    {PAD_EMMC_D0, PADTOP_BANK, REG_PWM_COMP5_MODE, REG_PWM_COMP5_MODE_MASK, BIT6, PINMUX_FOR_PWM_COMP5_MODE_1},
    {PAD_EMMC_D0, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info emmc_d5_tbl[] = {
    {PAD_EMMC_D5, PADGPIO_BANK, REG_EMMC_D5_GPIO_MODE, REG_EMMC_D5_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_D5, EMMC_BANK, REG_EMMC_PAD2_IE_MODE, REG_EMMC_PAD2_IE_MODE_MASK, 0, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_D5, PADTOP_BANK, REG_ETH1_MODE, REG_ETH1_MODE_MASK, BIT4, PINMUX_FOR_ETH1_MODE_1},
    {PAD_EMMC_D5, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_EMMC_D5, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_EMMC_D5, PADTOP_BANK, REG_FUART_MODE, REG_FUART_MODE_MASK, BIT9 | BIT8, PINMUX_FOR_FUART_MODE_3},
    {PAD_EMMC_D5, PADTOP_BANK, REG_FUART_2W_MODE, REG_FUART_2W_MODE_MASK, BIT13 | BIT12, PINMUX_FOR_FUART_2W_MODE_3},
    {PAD_EMMC_D5, PADTOP_BANK, REG_I2C2_MODE, REG_I2C2_MODE_MASK, BIT9, PINMUX_FOR_I2C2_MODE_2},
    {PAD_EMMC_D5, PADTOP_BANK, REG_EMMC8B_BOOT_MODE, REG_EMMC8B_BOOT_MODE_MASK, BIT14, PINMUX_FOR_EMMC8B_BOOT_MODE_1},
    {PAD_EMMC_D5, PADTOP_BANK, REG_PWM15_MODE, REG_PWM15_MODE_MASK, BIT11, PINMUX_FOR_PWM15_MODE_1},
    {PAD_EMMC_D5, PADTOP_BANK, REG_PWM_COMP5_MODE, REG_PWM_COMP5_MODE_MASK, BIT6, PINMUX_FOR_PWM_COMP5_MODE_1},
    {PAD_EMMC_D5, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info emmc_d1_tbl[] = {
    {PAD_EMMC_D1, PADGPIO_BANK, REG_EMMC_D1_GPIO_MODE, REG_EMMC_D1_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_D1, EMMC_BANK, REG_EMMC_PAD2_IE_MODE, REG_EMMC_PAD2_IE_MODE_MASK, 0, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_D1, PADTOP_BANK, REG_ETH1_MODE, REG_ETH1_MODE_MASK, BIT4, PINMUX_FOR_ETH1_MODE_1},
    {PAD_EMMC_D1, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_EMMC_D1, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_EMMC_D1, PADTOP_BANK, REG_EMMC8B_BOOT_MODE, REG_EMMC8B_BOOT_MODE_MASK, BIT14, PINMUX_FOR_EMMC8B_BOOT_MODE_1},
    {PAD_EMMC_D1, PADTOP_BANK, REG_EMMC4B_BOOT_MODE, REG_EMMC4B_BOOT_MODE_MASK, BIT12, PINMUX_FOR_EMMC4B_BOOT_MODE_1},
    {PAD_EMMC_D1, PADTOP_BANK, REG_FCIE_SD_MODE, REG_FCIE_SD_MODE_MASK, BIT7, PINMUX_FOR_FCIE_SD_MODE_1},
    {PAD_EMMC_D1, PADTOP_BANK, REG_PWM_COMP5_MODE, REG_PWM_COMP5_MODE_MASK, BIT7, PINMUX_FOR_PWM_COMP5_MODE_2},
    {PAD_EMMC_D1, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info emmc_d6_tbl[] = {
    {PAD_EMMC_D6, PADGPIO_BANK, REG_EMMC_D6_GPIO_MODE, REG_EMMC_D6_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_D6, EMMC_BANK, REG_EMMC_PAD2_IE_MODE, REG_EMMC_PAD2_IE_MODE_MASK, 0, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_D6, PADTOP_BANK, REG_ETH1_MODE, REG_ETH1_MODE_MASK, BIT4, PINMUX_FOR_ETH1_MODE_1},
    {PAD_EMMC_D6, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_EMMC_D6, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_EMMC_D6, PADTOP_BANK, REG_FUART_MODE, REG_FUART_MODE_MASK, BIT9 | BIT8, PINMUX_FOR_FUART_MODE_3},
    {PAD_EMMC_D6, PADTOP_BANK, REG_I2C1_MODE, REG_I2C1_MODE_MASK, BIT1, PINMUX_FOR_I2C1_MODE_2},
    {PAD_EMMC_D6, PADTOP_BANK, REG_EMMC8B_BOOT_MODE, REG_EMMC8B_BOOT_MODE_MASK, BIT14, PINMUX_FOR_EMMC8B_BOOT_MODE_1},
    {PAD_EMMC_D6, PADTOP_BANK, REG_PWM16_MODE, REG_PWM16_MODE_MASK, BIT6, PINMUX_FOR_PWM16_MODE_1},
    {PAD_EMMC_D6, PADTOP_BANK, REG_PWM_COMP5_MODE, REG_PWM_COMP5_MODE_MASK, BIT7, PINMUX_FOR_PWM_COMP5_MODE_2},
    {PAD_EMMC_D6, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info emmc_d2_tbl[] = {
    {PAD_EMMC_D2, PADGPIO_BANK, REG_EMMC_D2_GPIO_MODE, REG_EMMC_D2_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_D2, EMMC_BANK, REG_EMMC_PAD2_IE_MODE, REG_EMMC_PAD2_IE_MODE_MASK, 0, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_D2, PADTOP_BANK, REG_ETH1_MODE, REG_ETH1_MODE_MASK, BIT4, PINMUX_FOR_ETH1_MODE_1},
    {PAD_EMMC_D2, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_EMMC_D2, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_EMMC_D2, PADTOP_BANK, REG_EMMC8B_BOOT_MODE, REG_EMMC8B_BOOT_MODE_MASK, BIT14, PINMUX_FOR_EMMC8B_BOOT_MODE_1},
    {PAD_EMMC_D2, PADTOP_BANK, REG_EMMC4B_BOOT_MODE, REG_EMMC4B_BOOT_MODE_MASK, BIT12, PINMUX_FOR_EMMC4B_BOOT_MODE_1},
    {PAD_EMMC_D2, PADTOP_BANK, REG_FCIE_SD_MODE, REG_FCIE_SD_MODE_MASK, BIT7, PINMUX_FOR_FCIE_SD_MODE_1},
    {PAD_EMMC_D2, PADTOP_BANK, REG_PWM_COMP5_MODE, REG_PWM_COMP5_MODE_MASK, BIT7 | BIT6, PINMUX_FOR_PWM_COMP5_MODE_3},
    {PAD_EMMC_D2, PADTOP_BANK, REG_PSPI1_4W_MODE, REG_PSPI1_4W_MODE_MASK, BIT8, PINMUX_FOR_PSPI1_4W_MODE_1},
    {PAD_EMMC_D2, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info emmc_d7_tbl[] = {
    {PAD_EMMC_D7, PADGPIO_BANK, REG_EMMC_D7_GPIO_MODE, REG_EMMC_D7_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_D7, EMMC_BANK, REG_EMMC_PAD2_IE_MODE, REG_EMMC_PAD2_IE_MODE_MASK, 0, PINMUX_FOR_GPIO_MODE},
    {PAD_EMMC_D7, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_EMMC_D7, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_EMMC_D7, PADTOP_BANK, REG_FUART_MODE, REG_FUART_MODE_MASK, BIT9 | BIT8, PINMUX_FOR_FUART_MODE_3},
    {PAD_EMMC_D7, PADTOP_BANK, REG_I2C1_MODE, REG_I2C1_MODE_MASK, BIT1, PINMUX_FOR_I2C1_MODE_2},
    {PAD_EMMC_D7, PADTOP_BANK, REG_MSPI0_CZ1_MODE, REG_MSPI0_CZ1_MODE_MASK, BIT1, PINMUX_FOR_MSPI0_CZ1_MODE_2},
    {PAD_EMMC_D7, PADTOP_BANK, REG_EMMC8B_BOOT_MODE, REG_EMMC8B_BOOT_MODE_MASK, BIT14, PINMUX_FOR_EMMC8B_BOOT_MODE_1},
    {PAD_EMMC_D7, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_EMMC_D7, PADTOP_BANK, REG_PWM17_MODE, REG_PWM17_MODE_MASK, BIT12, PINMUX_FOR_PWM17_MODE_1},
    {PAD_EMMC_D7, PADTOP_BANK, REG_PWM_COMP5_MODE, REG_PWM_COMP5_MODE_MASK, BIT7 | BIT6, PINMUX_FOR_PWM_COMP5_MODE_3},
    {PAD_EMMC_D7, PADTOP_BANK, REG_PSPI1_4W_MODE, REG_PSPI1_4W_MODE_MASK, BIT8, PINMUX_FOR_PSPI1_4W_MODE_1},
    {PAD_EMMC_D7, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
};
const hal_gpio_st_padmux_info gpioa_12_tbl[] = {
    {PAD_GPIOA_12, PADGPIO_BANK, REG_GPIOA_12_GPIO_MODE, REG_GPIOA_12_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_12, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_GPIOA_12, PADTOP_BANK, REG_I2C0_MODE, REG_I2C0_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_I2C0_MODE_3},
    {PAD_GPIOA_12, PADTOP_BANK, REG_MSPI0_MODE, REG_MSPI0_MODE_MASK, BIT5, PINMUX_FOR_MSPI0_MODE_2},
    {PAD_GPIOA_12, PADTOP_BANK, REG_I2S1_TX_MODE, REG_I2S1_TX_MODE_MASK, BIT2, PINMUX_FOR_I2S1_TX_MODE_1},
    {PAD_GPIOA_12, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_GPIOA_12, PADTOP_BANK, REG_LCD_CS2_MODE, REG_LCD_CS2_MODE_MASK, BIT12, PINMUX_FOR_LCD_CS2_MODE_1},
    {PAD_GPIOA_12, PADTOP_BANK, REG_PWM_INT_MODE, REG_PWM_INT_MODE_MASK, BIT4, PINMUX_FOR_PWM_INT_MODE_1},
    {PAD_GPIOA_12, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT6, PINMUX_FOR_KEY7X7_MODE_2},
    {PAD_GPIOA_12, PADTOP_BANK, REG_KEY3X3_MODE, REG_KEY3X3_MODE_MASK, BIT11, PINMUX_FOR_KEY3X3_MODE_1},
    {PAD_GPIOA_12, PADTOP_BANK, REG_PSPI1_G_MODE, REG_PSPI1_G_MODE_MASK, BIT6, PINMUX_FOR_PSPI1_G_MODE_1},
    {PAD_GPIOA_12, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT10, PINMUX_FOR_PSPI1_MODE_1},
};
const hal_gpio_st_padmux_info gpioa_13_tbl[] = {
    {PAD_GPIOA_13, PADGPIO_BANK, REG_GPIOA_13_GPIO_MODE, REG_GPIOA_13_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_13, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_GPIOA_13, PADTOP_BANK, REG_I2C0_MODE, REG_I2C0_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_I2C0_MODE_3},
    {PAD_GPIOA_13, PADTOP_BANK, REG_MSPI0_MODE, REG_MSPI0_MODE_MASK, BIT5, PINMUX_FOR_MSPI0_MODE_2},
    {PAD_GPIOA_13, PADTOP_BANK, REG_I2S1_TX_MODE, REG_I2S1_TX_MODE_MASK, BIT2, PINMUX_FOR_I2S1_TX_MODE_1},
    {PAD_GPIOA_13, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_GPIOA_13, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL_SRGB8_MODE_3},
    {PAD_GPIOA_13, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_LCD8_MODE_3},
    {PAD_GPIOA_13, PADTOP_BANK, REG_LCD_CS2_MODE, REG_LCD_CS2_MODE_MASK, BIT13, PINMUX_FOR_LCD_CS2_MODE_2},
    {PAD_GPIOA_13, PADTOP_BANK, REG_PWM_INT_MODE, REG_PWM_INT_MODE_MASK, BIT4, PINMUX_FOR_PWM_INT_MODE_1},
    {PAD_GPIOA_13, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT6, PINMUX_FOR_KEY7X7_MODE_2},
    {PAD_GPIOA_13, PADTOP_BANK, REG_KEY3X3_MODE, REG_KEY3X3_MODE_MASK, BIT11, PINMUX_FOR_KEY3X3_MODE_1},
    {PAD_GPIOA_13, PADTOP_BANK, REG_PSPI1_G_MODE, REG_PSPI1_G_MODE_MASK, BIT6, PINMUX_FOR_PSPI1_G_MODE_1},
    {PAD_GPIOA_13, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT10, PINMUX_FOR_PSPI1_MODE_1},
};
const hal_gpio_st_padmux_info gpioa_14_tbl[] = {
    {PAD_GPIOA_14, PADGPIO_BANK, REG_GPIOA_14_GPIO_MODE, REG_GPIOA_14_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_14, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_GPIOA_14, PADTOP_BANK, REG_I2C3_MODE, REG_I2C3_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_I2C3_MODE_3},
    {PAD_GPIOA_14, PADTOP_BANK, REG_MSPI0_MODE, REG_MSPI0_MODE_MASK, BIT5, PINMUX_FOR_MSPI0_MODE_2},
    {PAD_GPIOA_14, PADTOP_BANK, REG_I2S1_TX_MODE, REG_I2S1_TX_MODE_MASK, BIT2, PINMUX_FOR_I2S1_TX_MODE_1},
    {PAD_GPIOA_14, PADTOP_BANK, REG_I2S1_RXTX_MODE, REG_I2S1_RXTX_MODE_MASK, BIT4, PINMUX_FOR_I2S1_RXTX_MODE_1},
    {PAD_GPIOA_14, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT1, PINMUX_FOR_DMIC_8CH_MODE_2},
    {PAD_GPIOA_14, PADTOP_BANK, REG_DMIC_6CH_MODE, REG_DMIC_6CH_MODE_MASK, BIT4, PINMUX_FOR_DMIC_6CH_MODE_2},
    {PAD_GPIOA_14, PADTOP_BANK, REG_DMIC_4CH_MODE, REG_DMIC_4CH_MODE_MASK, BIT1, PINMUX_FOR_DMIC_4CH_MODE_2},
    {PAD_GPIOA_14, PADTOP_BANK, REG_DMIC_2CH_MODE, REG_DMIC_2CH_MODE_MASK, BIT9, PINMUX_FOR_DMIC_2CH_MODE_2},
    {PAD_GPIOA_14, PADTOP_BANK, REG_SR00_MCLK_MODE, REG_SR00_MCLK_MODE_MASK, BIT0, PINMUX_FOR_SR00_MCLK_MODE_1},
    {PAD_GPIOA_14, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_GPIOA_14, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL_SRGB8_MODE_3},
    {PAD_GPIOA_14, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_LCD8_MODE_3},
    {PAD_GPIOA_14, PADTOP_BANK, REG_PWM_INT_MODE, REG_PWM_INT_MODE_MASK, BIT5, PINMUX_FOR_PWM_INT_MODE_2},
    {PAD_GPIOA_14, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT6, PINMUX_FOR_KEY7X7_MODE_2},
    {PAD_GPIOA_14, PADTOP_BANK, REG_KEY3X3_MODE, REG_KEY3X3_MODE_MASK, BIT11, PINMUX_FOR_KEY3X3_MODE_1},
    {PAD_GPIOA_14, PADTOP_BANK, REG_PSPI1_G_MODE, REG_PSPI1_G_MODE_MASK, BIT6, PINMUX_FOR_PSPI1_G_MODE_1},
    {PAD_GPIOA_14, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT10, PINMUX_FOR_PSPI1_MODE_1},
};
const hal_gpio_st_padmux_info gpioa_15_tbl[] = {
    {PAD_GPIOA_15, PADGPIO_BANK, REG_GPIOA_15_GPIO_MODE, REG_GPIOA_15_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_15, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_GPIOA_15, PADTOP_BANK, REG_I2C3_MODE, REG_I2C3_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_I2C3_MODE_3},
    {PAD_GPIOA_15, PADTOP_BANK, REG_MSPI0_MODE, REG_MSPI0_MODE_MASK, BIT5, PINMUX_FOR_MSPI0_MODE_2},
    {PAD_GPIOA_15, PADTOP_BANK, REG_I2S1_RX_MODE, REG_I2S1_RX_MODE_MASK, BIT14, PINMUX_FOR_I2S1_RX_MODE_1},
    {PAD_GPIOA_15, PADTOP_BANK, REG_I2S1_RXTX_MODE, REG_I2S1_RXTX_MODE_MASK, BIT4, PINMUX_FOR_I2S1_RXTX_MODE_1},
    {PAD_GPIOA_15, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT1, PINMUX_FOR_DMIC_8CH_MODE_2},
    {PAD_GPIOA_15, PADTOP_BANK, REG_DMIC_6CH_MODE, REG_DMIC_6CH_MODE_MASK, BIT4, PINMUX_FOR_DMIC_6CH_MODE_2},
    {PAD_GPIOA_15, PADTOP_BANK, REG_DMIC_4CH_MODE, REG_DMIC_4CH_MODE_MASK, BIT1, PINMUX_FOR_DMIC_4CH_MODE_2},
    {PAD_GPIOA_15, PADTOP_BANK, REG_DMIC_2CH_MODE, REG_DMIC_2CH_MODE_MASK, BIT9, PINMUX_FOR_DMIC_2CH_MODE_2},
    {PAD_GPIOA_15, PADTOP_BANK, REG_SR00_RST_MODE, REG_SR00_RST_MODE_MASK, BIT0, PINMUX_FOR_SR00_RST_MODE_1},
    {PAD_GPIOA_15, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_GPIOA_15, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL_SRGB8_MODE_3},
    {PAD_GPIOA_15, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_LCD8_MODE_3},
    {PAD_GPIOA_15, PADTOP_BANK, REG_PWM_INT_MODE, REG_PWM_INT_MODE_MASK, BIT5, PINMUX_FOR_PWM_INT_MODE_2},
    {PAD_GPIOA_15, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT6, PINMUX_FOR_KEY7X7_MODE_2},
    {PAD_GPIOA_15, PADTOP_BANK, REG_KEY3X3_MODE, REG_KEY3X3_MODE_MASK, BIT11, PINMUX_FOR_KEY3X3_MODE_1},
    {PAD_GPIOA_15, PADTOP_BANK, REG_PSPI1_G_MODE, REG_PSPI1_G_MODE_MASK, BIT6, PINMUX_FOR_PSPI1_G_MODE_1},
    {PAD_GPIOA_15, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT10, PINMUX_FOR_PSPI1_MODE_1},
    {PAD_GPIOA_15, PADTOP_BANK, REG_PSPI1_CS2_MODE, REG_PSPI1_CS2_MODE_MASK, BIT15, PINMUX_FOR_PSPI1_CS2_MODE_1},
};
const hal_gpio_st_padmux_info gpioa_16_tbl[] = {
    {PAD_GPIOA_16, PADGPIO_BANK, REG_GPIOA_16_GPIO_MODE, REG_GPIOA_16_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_16, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_GPIOA_16, PADTOP_BANK, REG_UART4_MODE, REG_UART4_MODE_MASK, BIT1, PINMUX_FOR_UART4_MODE_2},
    {PAD_GPIOA_16, PADTOP_BANK, REG_I2C1_MODE, REG_I2C1_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_I2C1_MODE_3},
    {PAD_GPIOA_16, PADTOP_BANK, REG_I2S1_RX_MODE, REG_I2S1_RX_MODE_MASK, BIT14, PINMUX_FOR_I2S1_RX_MODE_1},
    {PAD_GPIOA_16, PADTOP_BANK, REG_I2S1_RXTX_MODE, REG_I2S1_RXTX_MODE_MASK, BIT4, PINMUX_FOR_I2S1_RXTX_MODE_1},
    {PAD_GPIOA_16, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT1, PINMUX_FOR_DMIC_8CH_MODE_2},
    {PAD_GPIOA_16, PADTOP_BANK, REG_DMIC_6CH_MODE, REG_DMIC_6CH_MODE_MASK, BIT4, PINMUX_FOR_DMIC_6CH_MODE_2},
    {PAD_GPIOA_16, PADTOP_BANK, REG_DMIC_4CH_MODE, REG_DMIC_4CH_MODE_MASK, BIT1, PINMUX_FOR_DMIC_4CH_MODE_2},
    {PAD_GPIOA_16, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_GPIOA_16, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_GPIOA_16, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL_SRGB8_MODE_3},
    {PAD_GPIOA_16, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_LCD8_MODE_3},
    {PAD_GPIOA_16, PADTOP_BANK, REG_PWM_INT_MODE, REG_PWM_INT_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_PWM_INT_MODE_3},
    {PAD_GPIOA_16, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT6, PINMUX_FOR_KEY7X7_MODE_2},
    {PAD_GPIOA_16, PADTOP_BANK, REG_KEY3X3_MODE, REG_KEY3X3_MODE_MASK, BIT11, PINMUX_FOR_KEY3X3_MODE_1},
    {PAD_GPIOA_16, PADTOP_BANK, REG_PSPI1_G_MODE, REG_PSPI1_G_MODE_MASK, BIT6, PINMUX_FOR_PSPI1_G_MODE_1},
    {PAD_GPIOA_16, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT12, PINMUX_FOR_PSPI1_MODE_4},
    {PAD_GPIOA_16, PADTOP_BANK, REG_PSPI1_TE_MODE, REG_PSPI1_TE_MODE_MASK, BIT3, PINMUX_FOR_PSPI1_TE_MODE_1},
};
const hal_gpio_st_padmux_info gpioa_17_tbl[] = {
    {PAD_GPIOA_17, PADGPIO_BANK, REG_GPIOA_17_GPIO_MODE, REG_GPIOA_17_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_17, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_GPIOA_17, PADTOP_BANK, REG_UART4_MODE, REG_UART4_MODE_MASK, BIT1, PINMUX_FOR_UART4_MODE_2},
    {PAD_GPIOA_17, PADTOP_BANK, REG_I2C1_MODE, REG_I2C1_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_I2C1_MODE_3},
    {PAD_GPIOA_17, PADTOP_BANK, REG_I2S1_RX_MODE, REG_I2S1_RX_MODE_MASK, BIT14, PINMUX_FOR_I2S1_RX_MODE_1},
    {PAD_GPIOA_17, PADTOP_BANK, REG_I2S1_RXTX_MODE, REG_I2S1_RXTX_MODE_MASK, BIT4, PINMUX_FOR_I2S1_RXTX_MODE_1},
    {PAD_GPIOA_17, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT1, PINMUX_FOR_DMIC_8CH_MODE_2},
    {PAD_GPIOA_17, PADTOP_BANK, REG_DMIC_6CH_MODE, REG_DMIC_6CH_MODE_MASK, BIT4, PINMUX_FOR_DMIC_6CH_MODE_2},
    {PAD_GPIOA_17, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_GPIOA_17, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_GPIOA_17, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL_SRGB8_MODE_3},
    {PAD_GPIOA_17, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5, PINMUX_FOR_LCD8_MODE_2},
    {PAD_GPIOA_17, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_LCD8_MODE_3},
    {PAD_GPIOA_17, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_GPIOA_17, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_GPIOA_17, PADTOP_BANK, REG_PWM_INT_MODE, REG_PWM_INT_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_PWM_INT_MODE_3},
    {PAD_GPIOA_17, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT6, PINMUX_FOR_KEY7X7_MODE_2},
    {PAD_GPIOA_17, PADTOP_BANK, REG_KEY3X3_MODE, REG_KEY3X3_MODE_MASK, BIT11, PINMUX_FOR_KEY3X3_MODE_1},
    {PAD_GPIOA_17, PADTOP_BANK, REG_PSPI1_G_MODE, REG_PSPI1_G_MODE_MASK, BIT6, PINMUX_FOR_PSPI1_G_MODE_1},
    {PAD_GPIOA_17, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT12, PINMUX_FOR_PSPI1_MODE_4},
};
const hal_gpio_st_padmux_info gpioa_18_tbl[] = {
    {PAD_GPIOA_18, PADGPIO_BANK, REG_GPIOA_18_GPIO_MODE, REG_GPIOA_18_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_18, PADTOP_BANK, REG_UART5_MODE, REG_UART5_MODE_MASK, BIT5, PINMUX_FOR_UART5_MODE_2},
    {PAD_GPIOA_18, PADTOP_BANK, REG_I2S1_MCK_MODE, REG_I2S1_MCK_MODE_MASK, BIT2, PINMUX_FOR_I2S1_MCK_MODE_1},
    {PAD_GPIOA_18, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT1, PINMUX_FOR_DMIC_8CH_MODE_2},
    {PAD_GPIOA_18, PADTOP_BANK, REG_SR01_MCLK_MODE, REG_SR01_MCLK_MODE_MASK, BIT2, PINMUX_FOR_SR01_MCLK_MODE_1},
    {PAD_GPIOA_18, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_GPIOA_18, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_GPIOA_18, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_GPIOA_18, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_GPIOA_18, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_GPIOA_18, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT6, PINMUX_FOR_KEY7X7_MODE_2},
    {PAD_GPIOA_18, PADTOP_BANK, REG_KEY4X4_MODE, REG_KEY4X4_MODE_MASK, BIT10, PINMUX_FOR_KEY4X4_MODE_1},
    {PAD_GPIOA_18, PADTOP_BANK, REG_PSPI1_G_MODE, REG_PSPI1_G_MODE_MASK, BIT6, PINMUX_FOR_PSPI1_G_MODE_1},
    {PAD_GPIOA_18, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT12, PINMUX_FOR_PSPI1_MODE_4},
};
const hal_gpio_st_padmux_info gpioa_19_tbl[] = {
    {PAD_GPIOA_19, PADGPIO_BANK, REG_GPIOA_19_GPIO_MODE, REG_GPIOA_19_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOA_19, PADTOP_BANK, REG_UART5_MODE, REG_UART5_MODE_MASK, BIT5, PINMUX_FOR_UART5_MODE_2},
    {PAD_GPIOA_19, PADTOP_BANK, REG_SR01_RST_MODE, REG_SR01_RST_MODE_MASK, BIT2, PINMUX_FOR_SR01_RST_MODE_1},
    {PAD_GPIOA_19, PADTOP_BANK, REG_SR00_PDN_MODE, REG_SR00_PDN_MODE_MASK, BIT0, PINMUX_FOR_SR00_PDN_MODE_1},
    {PAD_GPIOA_19, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_GPIOA_19, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_GPIOA_19, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_GPIOA_19, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_GPIOA_19, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_GPIOA_19, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT6, PINMUX_FOR_KEY7X7_MODE_2},
    {PAD_GPIOA_19, PADTOP_BANK, REG_KEY4X4_MODE, REG_KEY4X4_MODE_MASK, BIT10, PINMUX_FOR_KEY4X4_MODE_1},
    {PAD_GPIOA_19, PADTOP_BANK, REG_PSPI1_G_MODE, REG_PSPI1_G_MODE_MASK, BIT6, PINMUX_FOR_PSPI1_G_MODE_1},
    {PAD_GPIOA_19, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT12, PINMUX_FOR_PSPI1_MODE_4},
};
const hal_gpio_st_padmux_info gpiob_00_tbl[] = {
    {PAD_GPIOB_00, PADGPIO_BANK, REG_GPIOB_00_GPIO_MODE, REG_GPIOB_00_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOB_00, PADTOP_BANK, REG_ETH1_MODE, REG_ETH1_MODE_MASK, BIT5, PINMUX_FOR_ETH1_MODE_2},
    {PAD_GPIOB_00, PADTOP_BANK, REG_UART8_MODE, REG_UART8_MODE_MASK, BIT6, PINMUX_FOR_UART8_MODE_2},
    {PAD_GPIOB_00, PADTOP_BANK, REG_I2C0_MODE, REG_I2C0_MODE_MASK, BIT2, PINMUX_FOR_I2C0_MODE_4},
    {PAD_GPIOB_00, PADTOP_BANK, REG_I2C1_1TO2_MODE, REG_I2C1_1TO2_MODE_MASK, BIT7, PINMUX_FOR_I2C1_1TO2_MODE_1},
    {PAD_GPIOB_00, PADTOP_BANK, REG_SR01_PDN_MODE, REG_SR01_PDN_MODE_MASK, BIT2, PINMUX_FOR_SR01_PDN_MODE_1},
    {PAD_GPIOB_00, PADTOP_BANK, REG_PWM0_MODE, REG_PWM0_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_PWM0_MODE_3},
    {PAD_GPIOB_00, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT6, PINMUX_FOR_KEY7X7_MODE_2},
    {PAD_GPIOB_00, PADTOP_BANK, REG_KEY4X4_MODE, REG_KEY4X4_MODE_MASK, BIT10, PINMUX_FOR_KEY4X4_MODE_1},
    {PAD_GPIOB_00, PADTOP_BANK, REG_PSPI1_G_MODE, REG_PSPI1_G_MODE_MASK, BIT6, PINMUX_FOR_PSPI1_G_MODE_1},
};
const hal_gpio_st_padmux_info gpiob_01_tbl[] = {
    {PAD_GPIOB_01, PADGPIO_BANK, REG_GPIOB_01_GPIO_MODE, REG_GPIOB_01_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOB_01, PADTOP_BANK, REG_ETH1_MODE, REG_ETH1_MODE_MASK, BIT5, PINMUX_FOR_ETH1_MODE_2},
    {PAD_GPIOB_01, PADTOP_BANK, REG_UART8_MODE, REG_UART8_MODE_MASK, BIT6, PINMUX_FOR_UART8_MODE_2},
    {PAD_GPIOB_01, PADTOP_BANK, REG_I2C0_MODE, REG_I2C0_MODE_MASK, BIT2, PINMUX_FOR_I2C0_MODE_4},
    {PAD_GPIOB_01, PADTOP_BANK, REG_I2C1_1TO2_MODE, REG_I2C1_1TO2_MODE_MASK, BIT7, PINMUX_FOR_I2C1_1TO2_MODE_1},
    {PAD_GPIOB_01, PADTOP_BANK, REG_PWM1_MODE, REG_PWM1_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_PWM1_MODE_3},
    {PAD_GPIOB_01, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT6, PINMUX_FOR_KEY7X7_MODE_2},
    {PAD_GPIOB_01, PADTOP_BANK, REG_KEY4X4_MODE, REG_KEY4X4_MODE_MASK, BIT10, PINMUX_FOR_KEY4X4_MODE_1},
    {PAD_GPIOB_01, PADTOP_BANK, REG_PSPI1_G_MODE, REG_PSPI1_G_MODE_MASK, BIT6, PINMUX_FOR_PSPI1_G_MODE_1},
};
const hal_gpio_st_padmux_info gpiob_02_tbl[] = {
    {PAD_GPIOB_02, PADGPIO_BANK, REG_GPIOB_02_GPIO_MODE, REG_GPIOB_02_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOB_02, PADTOP_BANK, REG_ETH1_MODE, REG_ETH1_MODE_MASK, BIT5, PINMUX_FOR_ETH1_MODE_2},
    {PAD_GPIOB_02, PADTOP_BANK, REG_SR00_MCLK_MODE, REG_SR00_MCLK_MODE_MASK, BIT1, PINMUX_FOR_SR00_MCLK_MODE_2},
    {PAD_GPIOB_02, PADTOP_BANK, REG_PWM2_MODE, REG_PWM2_MODE_MASK, BIT9 | BIT8, PINMUX_FOR_PWM2_MODE_3},
    {PAD_GPIOB_02, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT6, PINMUX_FOR_KEY7X7_MODE_2},
    {PAD_GPIOB_02, PADTOP_BANK, REG_KEY4X4_MODE, REG_KEY4X4_MODE_MASK, BIT10, PINMUX_FOR_KEY4X4_MODE_1},
    {PAD_GPIOB_02, PADTOP_BANK, REG_PSPI1_G_MODE, REG_PSPI1_G_MODE_MASK, BIT6, PINMUX_FOR_PSPI1_G_MODE_1},
};
const hal_gpio_st_padmux_info gpiob_03_tbl[] = {
    {PAD_GPIOB_03, PADGPIO_BANK, REG_GPIOB_03_GPIO_MODE, REG_GPIOB_03_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOB_03, PADTOP_BANK, REG_ETH1_MODE, REG_ETH1_MODE_MASK, BIT5, PINMUX_FOR_ETH1_MODE_2},
    {PAD_GPIOB_03, PADTOP_BANK, REG_SR00_RST_MODE, REG_SR00_RST_MODE_MASK, BIT1, PINMUX_FOR_SR00_RST_MODE_2},
    {PAD_GPIOB_03, PADTOP_BANK, REG_PWM3_MODE, REG_PWM3_MODE_MASK, BIT13 | BIT12, PINMUX_FOR_PWM3_MODE_3},
    {PAD_GPIOB_03, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT6, PINMUX_FOR_KEY7X7_MODE_2},
    {PAD_GPIOB_03, PADTOP_BANK, REG_KEY4X4_MODE, REG_KEY4X4_MODE_MASK, BIT10, PINMUX_FOR_KEY4X4_MODE_1},
    {PAD_GPIOB_03, PADTOP_BANK, REG_PSPI1_G_MODE, REG_PSPI1_G_MODE_MASK, BIT6, PINMUX_FOR_PSPI1_G_MODE_1},
    {PAD_GPIOB_03, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT11, PINMUX_FOR_PSPI1_MODE_2},
};
const hal_gpio_st_padmux_info gpiob_04_tbl[] = {
    {PAD_GPIOB_04, PADGPIO_BANK, REG_GPIOB_04_GPIO_MODE, REG_GPIOB_04_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOB_04, PADTOP_BANK, REG_ETH1_MODE, REG_ETH1_MODE_MASK, BIT5, PINMUX_FOR_ETH1_MODE_2},
    {PAD_GPIOB_04, PADTOP_BANK, REG_UART8_MODE, REG_UART8_MODE_MASK, BIT6 | BIT5, PINMUX_FOR_UART8_MODE_3},
    {PAD_GPIOB_04, PADTOP_BANK, REG_I2C1_MODE, REG_I2C1_MODE_MASK, BIT2, PINMUX_FOR_I2C1_MODE_4},
    {PAD_GPIOB_04, PADTOP_BANK, REG_I2C1_1TO2_MODE, REG_I2C1_1TO2_MODE_MASK, BIT7, PINMUX_FOR_I2C1_1TO2_MODE_1},
    {PAD_GPIOB_04, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT0, PINMUX_FOR_DMIC_8CH_MODE_1},
    {PAD_GPIOB_04, PADTOP_BANK, REG_DMIC_6CH_MODE, REG_DMIC_6CH_MODE_MASK, BIT3, PINMUX_FOR_DMIC_6CH_MODE_1},
    {PAD_GPIOB_04, PADTOP_BANK, REG_DMIC_4CH_MODE, REG_DMIC_4CH_MODE_MASK, BIT0, PINMUX_FOR_DMIC_4CH_MODE_1},
    {PAD_GPIOB_04, PADTOP_BANK, REG_DMIC_2CH_MODE, REG_DMIC_2CH_MODE_MASK, BIT8, PINMUX_FOR_DMIC_2CH_MODE_1},
    {PAD_GPIOB_04, PADTOP_BANK, REG_SR0_SYNC_MODE, REG_SR0_SYNC_MODE_MASK, BIT0, PINMUX_FOR_SR0_SYNC_MODE_1},
    {PAD_GPIOB_04, PADTOP_BANK, REG_PWM4_MODE, REG_PWM4_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_PWM4_MODE_3},
    {PAD_GPIOB_04, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT6, PINMUX_FOR_KEY7X7_MODE_2},
    {PAD_GPIOB_04, PADTOP_BANK, REG_KEY4X4_MODE, REG_KEY4X4_MODE_MASK, BIT10, PINMUX_FOR_KEY4X4_MODE_1},
    {PAD_GPIOB_04, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT11, PINMUX_FOR_PSPI1_MODE_2},
};
const hal_gpio_st_padmux_info gpiob_05_tbl[] = {
    {PAD_GPIOB_05, PADGPIO_BANK, REG_GPIOB_05_GPIO_MODE, REG_GPIOB_05_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOB_05, PADTOP_BANK, REG_ETH1_MODE, REG_ETH1_MODE_MASK, BIT5, PINMUX_FOR_ETH1_MODE_2},
    {PAD_GPIOB_05, PADTOP_BANK, REG_UART8_MODE, REG_UART8_MODE_MASK, BIT6 | BIT5, PINMUX_FOR_UART8_MODE_3},
    {PAD_GPIOB_05, PADTOP_BANK, REG_I2C1_MODE, REG_I2C1_MODE_MASK, BIT2, PINMUX_FOR_I2C1_MODE_4},
    {PAD_GPIOB_05, PADTOP_BANK, REG_I2C1_1TO2_MODE, REG_I2C1_1TO2_MODE_MASK, BIT7, PINMUX_FOR_I2C1_1TO2_MODE_1},
    {PAD_GPIOB_05, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT0, PINMUX_FOR_DMIC_8CH_MODE_1},
    {PAD_GPIOB_05, PADTOP_BANK, REG_DMIC_6CH_MODE, REG_DMIC_6CH_MODE_MASK, BIT3, PINMUX_FOR_DMIC_6CH_MODE_1},
    {PAD_GPIOB_05, PADTOP_BANK, REG_DMIC_4CH_MODE, REG_DMIC_4CH_MODE_MASK, BIT0, PINMUX_FOR_DMIC_4CH_MODE_1},
    {PAD_GPIOB_05, PADTOP_BANK, REG_DMIC_2CH_MODE, REG_DMIC_2CH_MODE_MASK, BIT8, PINMUX_FOR_DMIC_2CH_MODE_1},
    {PAD_GPIOB_05, PADTOP_BANK, REG_SR0_SYNC_MODE, REG_SR0_SYNC_MODE_MASK, BIT0, PINMUX_FOR_SR0_SYNC_MODE_1},
    {PAD_GPIOB_05, PADTOP_BANK, REG_SR01_PDN_MODE, REG_SR01_PDN_MODE_MASK, BIT3, PINMUX_FOR_SR01_PDN_MODE_2},
    {PAD_GPIOB_05, PADTOP_BANK, REG_PWM5_MODE, REG_PWM5_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_PWM5_MODE_3},
    {PAD_GPIOB_05, PADTOP_BANK, REG_KEY7X7_MODE, REG_KEY7X7_MODE_MASK, BIT6, PINMUX_FOR_KEY7X7_MODE_2},
    {PAD_GPIOB_05, PADTOP_BANK, REG_KEY4X4_MODE, REG_KEY4X4_MODE_MASK, BIT10, PINMUX_FOR_KEY4X4_MODE_1},
    {PAD_GPIOB_05, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT8, PINMUX_FOR_PSPI0_MODE_2},
    {PAD_GPIOB_05, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT11, PINMUX_FOR_PSPI1_MODE_2},
};
const hal_gpio_st_padmux_info gpiob_06_tbl[] = {
    {PAD_GPIOB_06, PADGPIO_BANK, REG_GPIOB_06_GPIO_MODE, REG_GPIOB_06_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOB_06, PADTOP_BANK, REG_ETH1_MODE, REG_ETH1_MODE_MASK, BIT5, PINMUX_FOR_ETH1_MODE_2},
    {PAD_GPIOB_06, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT0, PINMUX_FOR_DMIC_8CH_MODE_1},
    {PAD_GPIOB_06, PADTOP_BANK, REG_DMIC_6CH_MODE, REG_DMIC_6CH_MODE_MASK, BIT3, PINMUX_FOR_DMIC_6CH_MODE_1},
    {PAD_GPIOB_06, PADTOP_BANK, REG_DMIC_4CH_MODE, REG_DMIC_4CH_MODE_MASK, BIT0, PINMUX_FOR_DMIC_4CH_MODE_1},
    {PAD_GPIOB_06, PADTOP_BANK, REG_SR01_MCLK_MODE, REG_SR01_MCLK_MODE_MASK, BIT3, PINMUX_FOR_SR01_MCLK_MODE_2},
    {PAD_GPIOB_06, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT14, PINMUX_FOR_SR0_MODE_1},
    {PAD_GPIOB_06, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT15, PINMUX_FOR_SR0_MODE_2},
    {PAD_GPIOB_06, PADTOP_BANK, REG_BT656_IN_MODE, REG_BT656_IN_MODE_MASK, BIT13, PINMUX_FOR_BT656_IN_MODE_1},
    {PAD_GPIOB_06, PADTOP_BANK, REG_PWM6_MODE, REG_PWM6_MODE_MASK, BIT9 | BIT8, PINMUX_FOR_PWM6_MODE_3},
    {PAD_GPIOB_06, PADTOP_BANK, REG_PSPI0_G_MODE, REG_PSPI0_G_MODE_MASK, BIT5, PINMUX_FOR_PSPI0_G_MODE_1},
    {PAD_GPIOB_06, PADTOP_BANK, REG_PSPI0_CS2_MODE, REG_PSPI0_CS2_MODE_MASK, BIT14, PINMUX_FOR_PSPI0_CS2_MODE_1},
    {PAD_GPIOB_06, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT11, PINMUX_FOR_PSPI1_MODE_2},
};
const hal_gpio_st_padmux_info gpiob_07_tbl[] = {
    {PAD_GPIOB_07, PADGPIO_BANK, REG_GPIOB_07_GPIO_MODE, REG_GPIOB_07_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOB_07, PADTOP_BANK, REG_ETH1_MODE, REG_ETH1_MODE_MASK, BIT5, PINMUX_FOR_ETH1_MODE_2},
    {PAD_GPIOB_07, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT0, PINMUX_FOR_DMIC_8CH_MODE_1},
    {PAD_GPIOB_07, PADTOP_BANK, REG_DMIC_6CH_MODE, REG_DMIC_6CH_MODE_MASK, BIT3, PINMUX_FOR_DMIC_6CH_MODE_1},
    {PAD_GPIOB_07, PADTOP_BANK, REG_SR01_RST_MODE, REG_SR01_RST_MODE_MASK, BIT3, PINMUX_FOR_SR01_RST_MODE_2},
    {PAD_GPIOB_07, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT15, PINMUX_FOR_SR0_MODE_2},
    {PAD_GPIOB_07, PADTOP_BANK, REG_SR00_PDN_MODE, REG_SR00_PDN_MODE_MASK, BIT1, PINMUX_FOR_SR00_PDN_MODE_2},
    {PAD_GPIOB_07, PADTOP_BANK, REG_PWM7_MODE, REG_PWM7_MODE_MASK, BIT13 | BIT12, PINMUX_FOR_PWM7_MODE_3},
    {PAD_GPIOB_07, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT8, PINMUX_FOR_PSPI0_MODE_2},
    {PAD_GPIOB_07, PADTOP_BANK, REG_PSPI1_TE_MODE, REG_PSPI1_TE_MODE_MASK, BIT4, PINMUX_FOR_PSPI1_TE_MODE_2},
};
const hal_gpio_st_padmux_info gpiob_08_tbl[] = {
    {PAD_GPIOB_08, PADGPIO_BANK, REG_GPIOB_08_GPIO_MODE, REG_GPIOB_08_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOB_08, PADTOP_BANK, REG_ETH1_MODE, REG_ETH1_MODE_MASK, BIT5, PINMUX_FOR_ETH1_MODE_2},
    {PAD_GPIOB_08, PADTOP_BANK, REG_MSPI1_CZ1_MODE, REG_MSPI1_CZ1_MODE_MASK, BIT2, PINMUX_FOR_MSPI1_CZ1_MODE_1},
    {PAD_GPIOB_08, PADTOP_BANK, REG_DMIC_8CH_MODE, REG_DMIC_8CH_MODE_MASK, BIT0, PINMUX_FOR_DMIC_8CH_MODE_1},
    {PAD_GPIOB_08, PADTOP_BANK, REG_BT656_OUT_MODE, REG_BT656_OUT_MODE_MASK, BIT5, PINMUX_FOR_BT656_OUT_MODE_2},
    {PAD_GPIOB_08, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT15, PINMUX_FOR_SR0_MODE_2},
    {PAD_GPIOB_08, PADTOP_BANK, REG_PWM8_MODE, REG_PWM8_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_PWM8_MODE_3},
    {PAD_GPIOB_08, PADTOP_BANK, REG_PSPI0_TE_MODE, REG_PSPI0_TE_MODE_MASK, BIT13, PINMUX_FOR_PSPI0_TE_MODE_1},
};
const hal_gpio_st_padmux_info outp_rx0_ch0_tbl[] = {
    {PAD_OUTP_RX0_CH0, PADGPIO_BANK, REG_OUTP_RX0_CH0_GPIO_MODE, REG_OUTP_RX0_CH0_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_OUTP_RX0_CH0, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_OUTP_RX0_CH0, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_FUART1_MODE, REG_FUART1_MODE_MASK, BIT4 | BIT3, PINMUX_FOR_FUART1_MODE_3},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_FUART1_2W_MODE, REG_FUART1_2W_MODE_MASK, BIT7 | BIT6,
     PINMUX_FOR_FUART1_2W_MODE_3},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT4, PINMUX_FOR_MSPI1_MODE_1},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_I2S2_RX_MODE, REG_I2S2_RX_MODE_MASK, BIT10, PINMUX_FOR_I2S2_RX_MODE_1},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_I2S2_RXTX_MODE, REG_I2S2_RXTX_MODE_MASK, BIT11, PINMUX_FOR_I2S2_RXTX_MODE_1},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT1, PINMUX_FOR_MIPI_RX_MODE_1},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT2 | BIT1, PINMUX_FOR_MIPI_RX_MODE_3},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT3 | BIT1, PINMUX_FOR_MIPI_RX_MODE_5},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT14, PINMUX_FOR_SR0_MODE_1},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT15, PINMUX_FOR_SR0_MODE_2},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_BT656_IN_MODE, REG_BT656_IN_MODE_MASK, BIT13, PINMUX_FOR_BT656_IN_MODE_1},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10 | BIT9,
     PINMUX_FOR_TTL_SRGB8_MODE_3},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_LCD8_MODE_3},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_PWM9_MODE, REG_PWM9_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_PWM9_MODE_3},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_PSPI0_G_MODE, REG_PSPI0_G_MODE_MASK, BIT5, PINMUX_FOR_PSPI0_G_MODE_1},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT7, PINMUX_FOR_PSPI0_MODE_1},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT8 | BIT7, PINMUX_FOR_PSPI0_MODE_3},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT9, PINMUX_FOR_PSPI0_MODE_4},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT9 | BIT7, PINMUX_FOR_PSPI0_MODE_5},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT12 | BIT10, PINMUX_FOR_PSPI1_MODE_5},
    {PAD_OUTP_RX0_CH0, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
    {PAD_OUTP_RX0_CH0, MIPI2_BANK, REG_OUTP_RX0_CH0_IE_CLR_MODE, REG_OUTP_RX0_CH0_IE_CLR_MODE_MASK, 0,
     PINMUX_FOR_OUTP_RX0_CH0_IE_CLR_MODE_0},
};
const hal_gpio_st_padmux_info outn_rx0_ch0_tbl[] = {
    {PAD_OUTN_RX0_CH0, PADGPIO_BANK, REG_OUTN_RX0_CH0_GPIO_MODE, REG_OUTN_RX0_CH0_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_OUTN_RX0_CH0, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_OUTN_RX0_CH0, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_FUART1_MODE, REG_FUART1_MODE_MASK, BIT4 | BIT3, PINMUX_FOR_FUART1_MODE_3},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_FUART1_2W_MODE, REG_FUART1_2W_MODE_MASK, BIT7 | BIT6,
     PINMUX_FOR_FUART1_2W_MODE_3},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT4, PINMUX_FOR_MSPI1_MODE_1},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_I2S2_MCK_MODE, REG_I2S2_MCK_MODE_MASK, BIT10, PINMUX_FOR_I2S2_MCK_MODE_1},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT1, PINMUX_FOR_MIPI_RX_MODE_1},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT2 | BIT1, PINMUX_FOR_MIPI_RX_MODE_3},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT3 | BIT1, PINMUX_FOR_MIPI_RX_MODE_5},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT14, PINMUX_FOR_SR0_MODE_1},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT15, PINMUX_FOR_SR0_MODE_2},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_BT656_IN_MODE, REG_BT656_IN_MODE_MASK, BIT13, PINMUX_FOR_BT656_IN_MODE_1},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10 | BIT9,
     PINMUX_FOR_TTL_SRGB8_MODE_3},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_LCD8_MODE_3},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_PWM10_MODE, REG_PWM10_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_PWM10_MODE_3},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_PSPI0_G_MODE, REG_PSPI0_G_MODE_MASK, BIT5, PINMUX_FOR_PSPI0_G_MODE_1},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT7, PINMUX_FOR_PSPI0_MODE_1},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT8 | BIT7, PINMUX_FOR_PSPI0_MODE_3},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT9, PINMUX_FOR_PSPI0_MODE_4},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT9 | BIT7, PINMUX_FOR_PSPI0_MODE_5},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT12 | BIT10, PINMUX_FOR_PSPI1_MODE_5},
    {PAD_OUTN_RX0_CH0, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
    {PAD_OUTN_RX0_CH0, MIPI2_BANK, REG_OUTN_RX0_CH0_IE_CLR_MODE, REG_OUTN_RX0_CH0_IE_CLR_MODE_MASK, 0,
     PINMUX_FOR_OUTN_RX0_CH0_IE_CLR_MODE_0},
};
const hal_gpio_st_padmux_info outp_rx0_ch1_tbl[] = {
    {PAD_OUTP_RX0_CH1, PADGPIO_BANK, REG_OUTP_RX0_CH1_GPIO_MODE, REG_OUTP_RX0_CH1_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_OUTP_RX0_CH1, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_OUTP_RX0_CH1, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_FUART1_MODE, REG_FUART1_MODE_MASK, BIT4 | BIT3, PINMUX_FOR_FUART1_MODE_3},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT4, PINMUX_FOR_MSPI1_MODE_1},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_I2S2_RX_MODE, REG_I2S2_RX_MODE_MASK, BIT10, PINMUX_FOR_I2S2_RX_MODE_1},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_I2S2_RXTX_MODE, REG_I2S2_RXTX_MODE_MASK, BIT11, PINMUX_FOR_I2S2_RXTX_MODE_1},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT1, PINMUX_FOR_MIPI_RX_MODE_1},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT2, PINMUX_FOR_MIPI_RX_MODE_2},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT2 | BIT1, PINMUX_FOR_MIPI_RX_MODE_3},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT3 | BIT1, PINMUX_FOR_MIPI_RX_MODE_5},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_BT656_OUT_MODE, REG_BT656_OUT_MODE_MASK, BIT5, PINMUX_FOR_BT656_OUT_MODE_2},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT14, PINMUX_FOR_SR0_MODE_1},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT15, PINMUX_FOR_SR0_MODE_2},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_BT656_IN_MODE, REG_BT656_IN_MODE_MASK, BIT13, PINMUX_FOR_BT656_IN_MODE_1},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10 | BIT9,
     PINMUX_FOR_TTL_SRGB8_MODE_3},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_LCD8_MODE_3},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_PWM11_MODE, REG_PWM11_MODE_MASK, BIT9 | BIT8, PINMUX_FOR_PWM11_MODE_3},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_PSPI0_G_MODE, REG_PSPI0_G_MODE_MASK, BIT5, PINMUX_FOR_PSPI0_G_MODE_1},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT7, PINMUX_FOR_PSPI0_MODE_1},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT8, PINMUX_FOR_PSPI0_MODE_2},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT8 | BIT7, PINMUX_FOR_PSPI0_MODE_3},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT9, PINMUX_FOR_PSPI0_MODE_4},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT9 | BIT7, PINMUX_FOR_PSPI0_MODE_5},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT12 | BIT10, PINMUX_FOR_PSPI1_MODE_5},
    {PAD_OUTP_RX0_CH1, PADTOP_BANK, REG_OTP_TEST, REG_OTP_TEST_MASK, BIT8, PINMUX_FOR_OTP_TEST_1},
    {PAD_OUTP_RX0_CH1, MIPI2_BANK, REG_OUTP_RX0_CH1_IE_CLR_MODE, REG_OUTP_RX0_CH1_IE_CLR_MODE_MASK, 0,
     PINMUX_FOR_OUTP_RX0_CH1_IE_CLR_MODE_0},
};
const hal_gpio_st_padmux_info outn_rx0_ch1_tbl[] = {
    {PAD_OUTN_RX0_CH1, PADGPIO_BANK, REG_OUTN_RX0_CH1_GPIO_MODE, REG_OUTN_RX0_CH1_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_OUTN_RX0_CH1, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_OUTN_RX0_CH1, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_FUART1_MODE, REG_FUART1_MODE_MASK, BIT4 | BIT3, PINMUX_FOR_FUART1_MODE_3},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT4, PINMUX_FOR_MSPI1_MODE_1},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_I2S2_RX_MODE, REG_I2S2_RX_MODE_MASK, BIT10, PINMUX_FOR_I2S2_RX_MODE_1},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_I2S2_RXTX_MODE, REG_I2S2_RXTX_MODE_MASK, BIT11, PINMUX_FOR_I2S2_RXTX_MODE_1},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT1, PINMUX_FOR_MIPI_RX_MODE_1},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT2, PINMUX_FOR_MIPI_RX_MODE_2},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT2 | BIT1, PINMUX_FOR_MIPI_RX_MODE_3},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT3 | BIT1, PINMUX_FOR_MIPI_RX_MODE_5},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_BT656_OUT_MODE, REG_BT656_OUT_MODE_MASK, BIT5, PINMUX_FOR_BT656_OUT_MODE_2},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT14, PINMUX_FOR_SR0_MODE_1},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT15, PINMUX_FOR_SR0_MODE_2},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_BT656_IN_MODE, REG_BT656_IN_MODE_MASK, BIT13, PINMUX_FOR_BT656_IN_MODE_1},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_PWM12_MODE, REG_PWM12_MODE_MASK, BIT7 | BIT6, PINMUX_FOR_PWM12_MODE_3},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_PSPI0_G_MODE, REG_PSPI0_G_MODE_MASK, BIT5, PINMUX_FOR_PSPI0_G_MODE_1},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT7, PINMUX_FOR_PSPI0_MODE_1},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT8, PINMUX_FOR_PSPI0_MODE_2},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT8 | BIT7, PINMUX_FOR_PSPI0_MODE_3},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT9, PINMUX_FOR_PSPI0_MODE_4},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT9 | BIT7, PINMUX_FOR_PSPI0_MODE_5},
    {PAD_OUTN_RX0_CH1, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT12 | BIT10, PINMUX_FOR_PSPI1_MODE_5},
    {PAD_OUTN_RX0_CH1, MIPI2_BANK, REG_OUTN_RX0_CH1_IE_CLR_MODE, REG_OUTN_RX0_CH1_IE_CLR_MODE_MASK, 0,
     PINMUX_FOR_OUTN_RX0_CH1_IE_CLR_MODE_0},
};
const hal_gpio_st_padmux_info outp_rx0_ch2_tbl[] = {
    {PAD_OUTP_RX0_CH2, PADGPIO_BANK, REG_OUTP_RX0_CH2_GPIO_MODE, REG_OUTP_RX0_CH2_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_OUTP_RX0_CH2, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_OUTP_RX0_CH2, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_FUART2_MODE, REG_FUART2_MODE_MASK, BIT6 | BIT5, PINMUX_FOR_FUART2_MODE_3},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_FUART2_2W_MODE, REG_FUART2_2W_MODE_MASK, BIT3 | BIT2,
     PINMUX_FOR_FUART2_2W_MODE_3},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT6, PINMUX_FOR_MSPI1_MODE_4},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_I2S2_TX_MODE, REG_I2S2_TX_MODE_MASK, BIT12, PINMUX_FOR_I2S2_TX_MODE_1},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT1, PINMUX_FOR_MIPI_RX_MODE_1},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT2, PINMUX_FOR_MIPI_RX_MODE_2},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT3, PINMUX_FOR_MIPI_RX_MODE_4},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT3 | BIT1, PINMUX_FOR_MIPI_RX_MODE_5},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_BT656_OUT_MODE, REG_BT656_OUT_MODE_MASK, BIT5, PINMUX_FOR_BT656_OUT_MODE_2},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT14, PINMUX_FOR_SR0_MODE_1},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT15, PINMUX_FOR_SR0_MODE_2},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_BT656_IN_MODE, REG_BT656_IN_MODE_MASK, BIT13, PINMUX_FOR_BT656_IN_MODE_1},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_PWM13_MODE, REG_PWM13_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_PWM13_MODE_3},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_PSPI0_G_MODE, REG_PSPI0_G_MODE_MASK, BIT5, PINMUX_FOR_PSPI0_G_MODE_1},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT7, PINMUX_FOR_PSPI0_MODE_1},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT8, PINMUX_FOR_PSPI0_MODE_2},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT8 | BIT7, PINMUX_FOR_PSPI0_MODE_3},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT9, PINMUX_FOR_PSPI0_MODE_4},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT12, PINMUX_FOR_PSPI1_MODE_4},
    {PAD_OUTP_RX0_CH2, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT12 | BIT10, PINMUX_FOR_PSPI1_MODE_5},
    {PAD_OUTP_RX0_CH2, MIPI2_BANK, REG_OUTP_RX0_CH2_IE_CLR_MODE, REG_OUTP_RX0_CH2_IE_CLR_MODE_MASK, 0,
     PINMUX_FOR_OUTP_RX0_CH2_IE_CLR_MODE_0},
};
const hal_gpio_st_padmux_info outn_rx0_ch2_tbl[] = {
    {PAD_OUTN_RX0_CH2, PADGPIO_BANK, REG_OUTN_RX0_CH2_GPIO_MODE, REG_OUTN_RX0_CH2_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_OUTN_RX0_CH2, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_OUTN_RX0_CH2, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_FUART2_MODE, REG_FUART2_MODE_MASK, BIT6 | BIT5, PINMUX_FOR_FUART2_MODE_3},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_FUART2_2W_MODE, REG_FUART2_2W_MODE_MASK, BIT3 | BIT2,
     PINMUX_FOR_FUART2_2W_MODE_3},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT6, PINMUX_FOR_MSPI1_MODE_4},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_I2S2_TX_MODE, REG_I2S2_TX_MODE_MASK, BIT12, PINMUX_FOR_I2S2_TX_MODE_1},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_I2S2_RXTX_MODE, REG_I2S2_RXTX_MODE_MASK, BIT11, PINMUX_FOR_I2S2_RXTX_MODE_1},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT1, PINMUX_FOR_MIPI_RX_MODE_1},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT2, PINMUX_FOR_MIPI_RX_MODE_2},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT3, PINMUX_FOR_MIPI_RX_MODE_4},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT3 | BIT1, PINMUX_FOR_MIPI_RX_MODE_5},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_BT656_OUT_MODE, REG_BT656_OUT_MODE_MASK, BIT5, PINMUX_FOR_BT656_OUT_MODE_2},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT14, PINMUX_FOR_SR0_MODE_1},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT15, PINMUX_FOR_SR0_MODE_2},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_BT656_IN_MODE, REG_BT656_IN_MODE_MASK, BIT13, PINMUX_FOR_BT656_IN_MODE_1},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_PWM14_MODE, REG_PWM14_MODE_MASK, BIT9 | BIT8, PINMUX_FOR_PWM14_MODE_3},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_PSPI0_G_MODE, REG_PSPI0_G_MODE_MASK, BIT5, PINMUX_FOR_PSPI0_G_MODE_1},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT7, PINMUX_FOR_PSPI0_MODE_1},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT8, PINMUX_FOR_PSPI0_MODE_2},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT8 | BIT7, PINMUX_FOR_PSPI0_MODE_3},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT12, PINMUX_FOR_PSPI1_MODE_4},
    {PAD_OUTN_RX0_CH2, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT12 | BIT10, PINMUX_FOR_PSPI1_MODE_5},
    {PAD_OUTN_RX0_CH2, MIPI2_BANK, REG_OUTN_RX0_CH2_IE_CLR_MODE, REG_OUTN_RX0_CH2_IE_CLR_MODE_MASK, 0,
     PINMUX_FOR_OUTN_RX0_CH2_IE_CLR_MODE_0},
};
const hal_gpio_st_padmux_info outp_rx0_ch3_tbl[] = {
    {PAD_OUTP_RX0_CH3, PADGPIO_BANK, REG_OUTP_RX0_CH3_GPIO_MODE, REG_OUTP_RX0_CH3_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_OUTP_RX0_CH3, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_OUTP_RX0_CH3, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_FUART2_MODE, REG_FUART2_MODE_MASK, BIT6 | BIT5, PINMUX_FOR_FUART2_MODE_3},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_I2C4_MODE, REG_I2C4_MODE_MASK, BIT13 | BIT12, PINMUX_FOR_I2C4_MODE_3},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT6, PINMUX_FOR_MSPI1_MODE_4},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT2, PINMUX_FOR_MIPI_RX_MODE_2},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT3, PINMUX_FOR_MIPI_RX_MODE_4},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT3 | BIT1, PINMUX_FOR_MIPI_RX_MODE_5},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_BT656_OUT_MODE, REG_BT656_OUT_MODE_MASK, BIT5, PINMUX_FOR_BT656_OUT_MODE_2},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT14, PINMUX_FOR_SR0_MODE_1},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT15, PINMUX_FOR_SR0_MODE_2},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_BT656_IN_MODE, REG_BT656_IN_MODE_MASK, BIT13, PINMUX_FOR_BT656_IN_MODE_1},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10, PINMUX_FOR_TTL_SRGB8_MODE_2},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5, PINMUX_FOR_LCD8_MODE_2},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_PWM15_MODE, REG_PWM15_MODE_MASK, BIT12 | BIT11, PINMUX_FOR_PWM15_MODE_3},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_PSPI0_G_MODE, REG_PSPI0_G_MODE_MASK, BIT5, PINMUX_FOR_PSPI0_G_MODE_1},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT7, PINMUX_FOR_PSPI0_MODE_1},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_PSPI0_MODE, REG_PSPI0_MODE_MASK, BIT8, PINMUX_FOR_PSPI0_MODE_2},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT12, PINMUX_FOR_PSPI1_MODE_4},
    {PAD_OUTP_RX0_CH3, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT12 | BIT10, PINMUX_FOR_PSPI1_MODE_5},
    {PAD_OUTP_RX0_CH3, MIPI2_BANK, REG_OUTP_RX0_CH3_IE_CLR_MODE, REG_OUTP_RX0_CH3_IE_CLR_MODE_MASK, 0,
     PINMUX_FOR_OUTP_RX0_CH3_IE_CLR_MODE_0},
};
const hal_gpio_st_padmux_info outn_rx0_ch3_tbl[] = {
    {PAD_OUTN_RX0_CH3, PADGPIO_BANK, REG_OUTN_RX0_CH3_GPIO_MODE, REG_OUTN_RX0_CH3_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_OUTN_RX0_CH3, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_OUTN_RX0_CH3, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_FUART2_MODE, REG_FUART2_MODE_MASK, BIT6 | BIT5, PINMUX_FOR_FUART2_MODE_3},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_I2C4_MODE, REG_I2C4_MODE_MASK, BIT13 | BIT12, PINMUX_FOR_I2C4_MODE_3},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT6, PINMUX_FOR_MSPI1_MODE_4},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_I2S2_TX_MODE, REG_I2S2_TX_MODE_MASK, BIT12, PINMUX_FOR_I2S2_TX_MODE_1},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT2, PINMUX_FOR_MIPI_RX_MODE_2},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT3, PINMUX_FOR_MIPI_RX_MODE_4},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_MIPI_RX_MODE, REG_MIPI_RX_MODE_MASK, BIT3 | BIT1, PINMUX_FOR_MIPI_RX_MODE_5},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_BT656_OUT_MODE, REG_BT656_OUT_MODE_MASK, BIT5, PINMUX_FOR_BT656_OUT_MODE_2},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT14, PINMUX_FOR_SR0_MODE_1},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_SR0_MODE, REG_SR0_MODE_MASK, BIT15, PINMUX_FOR_SR0_MODE_2},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_BT656_IN_MODE, REG_BT656_IN_MODE_MASK, BIT13, PINMUX_FOR_BT656_IN_MODE_1},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10, PINMUX_FOR_TTL_SRGB8_MODE_2},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5, PINMUX_FOR_LCD8_MODE_2},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_PWM16_MODE, REG_PWM16_MODE_MASK, BIT7 | BIT6, PINMUX_FOR_PWM16_MODE_3},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_PSPI0_G_MODE, REG_PSPI0_G_MODE_MASK, BIT5, PINMUX_FOR_PSPI0_G_MODE_1},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT12, PINMUX_FOR_PSPI1_MODE_4},
    {PAD_OUTN_RX0_CH3, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT12 | BIT10, PINMUX_FOR_PSPI1_MODE_5},
    {PAD_OUTN_RX0_CH3, MIPI2_BANK, REG_OUTN_RX0_CH3_IE_CLR_MODE, REG_OUTN_RX0_CH3_IE_CLR_MODE_MASK, 0,
     PINMUX_FOR_OUTN_RX0_CH3_IE_CLR_MODE_0},
};
const hal_gpio_st_padmux_info gpioc_00_tbl[] = {
    {PAD_GPIOC_00, PADGPIO_BANK, REG_GPIOC_00_GPIO_MODE, REG_GPIOC_00_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOC_00, PADTOP_BANK, REG_BT656_OUT_MODE, REG_BT656_OUT_MODE_MASK, BIT4, PINMUX_FOR_BT656_OUT_MODE_1},
    {PAD_GPIOC_00, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_GPIOC_00, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_GPIOC_00, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_GPIOC_00, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
    {PAD_GPIOC_00, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_GPIOC_00, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT9, PINMUX_FOR_TTL_SRGB8_MODE_1},
    {PAD_GPIOC_00, PADTOP_BANK, REG_LCD_CS_MODE, REG_LCD_CS_MODE_MASK, BIT10, PINMUX_FOR_LCD_CS_MODE_1},
    {PAD_GPIOC_00, PADTOP_BANK, REG_PWM0_MODE, REG_PWM0_MODE_MASK, BIT0, PINMUX_FOR_PWM0_MODE_1},
    {PAD_GPIOC_00, PADTOP_BANK, REG_IR0_IN_MODE, REG_IR0_IN_MODE_MASK, BIT4, PINMUX_FOR_IR0_IN_MODE_1},
    {PAD_GPIOC_00, PADTOP_BANK, REG_PSPI0_G_MODE, REG_PSPI0_G_MODE_MASK, BIT5, PINMUX_FOR_PSPI0_G_MODE_1},
};
const hal_gpio_st_padmux_info gpioc_01_tbl[] = {
    {PAD_GPIOC_01, PADGPIO_BANK, REG_GPIOC_01_GPIO_MODE, REG_GPIOC_01_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOC_01, PADTOP_BANK, REG_BT656_OUT_MODE, REG_BT656_OUT_MODE_MASK, BIT4, PINMUX_FOR_BT656_OUT_MODE_1},
    {PAD_GPIOC_01, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_GPIOC_01, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_GPIOC_01, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_GPIOC_01, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
    {PAD_GPIOC_01, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_GPIOC_01, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT9, PINMUX_FOR_TTL_SRGB8_MODE_1},
    {PAD_GPIOC_01, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT4, PINMUX_FOR_LCD8_MODE_1},
    {PAD_GPIOC_01, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_GPIOC_01, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_GPIOC_01, PADTOP_BANK, REG_PWM1_MODE, REG_PWM1_MODE_MASK, BIT4, PINMUX_FOR_PWM1_MODE_1},
    {PAD_GPIOC_01, PADTOP_BANK, REG_IR1_IN_MODE, REG_IR1_IN_MODE_MASK, BIT6, PINMUX_FOR_IR1_IN_MODE_1},
    {PAD_GPIOC_01, PADTOP_BANK, REG_PSPI0_G_MODE, REG_PSPI0_G_MODE_MASK, BIT5, PINMUX_FOR_PSPI0_G_MODE_1},
};
const hal_gpio_st_padmux_info gpioc_02_tbl[] = {
    {PAD_GPIOC_02, PADGPIO_BANK, REG_GPIOC_02_GPIO_MODE, REG_GPIOC_02_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOC_02, PADTOP_BANK, REG_FUART_MODE, REG_FUART_MODE_MASK, BIT9, PINMUX_FOR_FUART_MODE_2},
    {PAD_GPIOC_02, PADTOP_BANK, REG_FUART_2W_MODE, REG_FUART_2W_MODE_MASK, BIT13, PINMUX_FOR_FUART_2W_MODE_2},
    {PAD_GPIOC_02, PADTOP_BANK, REG_I2S0_MCK_MODE, REG_I2S0_MCK_MODE_MASK, BIT13, PINMUX_FOR_I2S0_MCK_MODE_1},
    {PAD_GPIOC_02, PADTOP_BANK, REG_BT656_OUT_MODE, REG_BT656_OUT_MODE_MASK, BIT4, PINMUX_FOR_BT656_OUT_MODE_1},
    {PAD_GPIOC_02, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_GPIOC_02, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_GPIOC_02, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_GPIOC_02, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
    {PAD_GPIOC_02, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_GPIOC_02, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT9, PINMUX_FOR_TTL_SRGB8_MODE_1},
    {PAD_GPIOC_02, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT4, PINMUX_FOR_LCD8_MODE_1},
    {PAD_GPIOC_02, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_GPIOC_02, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_GPIOC_02, PADTOP_BANK, REG_PWM2_MODE, REG_PWM2_MODE_MASK, BIT8, PINMUX_FOR_PWM2_MODE_1},
    {PAD_GPIOC_02, PADTOP_BANK, REG_IR2_IN_MODE, REG_IR2_IN_MODE_MASK, BIT10, PINMUX_FOR_IR2_IN_MODE_1},
    {PAD_GPIOC_02, PADTOP_BANK, REG_PSPI0_G_MODE, REG_PSPI0_G_MODE_MASK, BIT5, PINMUX_FOR_PSPI0_G_MODE_1},
    {PAD_GPIOC_02, PADTOP_BANK, REG_PSPI1_4W_MODE, REG_PSPI1_4W_MODE_MASK, BIT9, PINMUX_FOR_PSPI1_4W_MODE_2},
};
const hal_gpio_st_padmux_info gpioc_03_tbl[] = {
    {PAD_GPIOC_03, PADGPIO_BANK, REG_GPIOC_03_GPIO_MODE, REG_GPIOC_03_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOC_03, PADTOP_BANK, REG_FUART_MODE, REG_FUART_MODE_MASK, BIT9, PINMUX_FOR_FUART_MODE_2},
    {PAD_GPIOC_03, PADTOP_BANK, REG_FUART_2W_MODE, REG_FUART_2W_MODE_MASK, BIT13, PINMUX_FOR_FUART_2W_MODE_2},
    {PAD_GPIOC_03, PADTOP_BANK, REG_MSPI0_CZ1_MODE, REG_MSPI0_CZ1_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_MSPI0_CZ1_MODE_3},
    {PAD_GPIOC_03, PADTOP_BANK, REG_I2S0_RX_MODE, REG_I2S0_RX_MODE_MASK, BIT8, PINMUX_FOR_I2S0_RX_MODE_1},
    {PAD_GPIOC_03, PADTOP_BANK, REG_I2S0_RXTX_MODE, REG_I2S0_RXTX_MODE_MASK, BIT0, PINMUX_FOR_I2S0_RXTX_MODE_1},
    {PAD_GPIOC_03, PADTOP_BANK, REG_BT656_OUT_MODE, REG_BT656_OUT_MODE_MASK, BIT4, PINMUX_FOR_BT656_OUT_MODE_1},
    {PAD_GPIOC_03, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_GPIOC_03, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_GPIOC_03, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_GPIOC_03, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
    {PAD_GPIOC_03, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_GPIOC_03, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT9, PINMUX_FOR_TTL_SRGB8_MODE_1},
    {PAD_GPIOC_03, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT4, PINMUX_FOR_LCD8_MODE_1},
    {PAD_GPIOC_03, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_GPIOC_03, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_GPIOC_03, PADTOP_BANK, REG_PWM3_MODE, REG_PWM3_MODE_MASK, BIT12, PINMUX_FOR_PWM3_MODE_1},
    {PAD_GPIOC_03, PADTOP_BANK, REG_IR3_IN_MODE, REG_IR3_IN_MODE_MASK, BIT12, PINMUX_FOR_IR3_IN_MODE_1},
    {PAD_GPIOC_03, PADTOP_BANK, REG_PSPI1_4W_MODE, REG_PSPI1_4W_MODE_MASK, BIT9, PINMUX_FOR_PSPI1_4W_MODE_2},
};
const hal_gpio_st_padmux_info gpioc_04_tbl[] = {
    {PAD_GPIOC_04, PADGPIO_BANK, REG_GPIOC_04_GPIO_MODE, REG_GPIOC_04_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOC_04, PADTOP_BANK, REG_FUART_MODE, REG_FUART_MODE_MASK, BIT9, PINMUX_FOR_FUART_MODE_2},
    {PAD_GPIOC_04, PADTOP_BANK, REG_UART7_MODE, REG_UART7_MODE_MASK, BIT3 | BIT2, PINMUX_FOR_UART7_MODE_3},
    {PAD_GPIOC_04, PADTOP_BANK, REG_MSPI0_MODE, REG_MSPI0_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_MSPI0_MODE_3},
    {PAD_GPIOC_04, PADTOP_BANK, REG_I2S0_RX_MODE, REG_I2S0_RX_MODE_MASK, BIT8, PINMUX_FOR_I2S0_RX_MODE_1},
    {PAD_GPIOC_04, PADTOP_BANK, REG_I2S0_RXTX_MODE, REG_I2S0_RXTX_MODE_MASK, BIT0, PINMUX_FOR_I2S0_RXTX_MODE_1},
    {PAD_GPIOC_04, PADTOP_BANK, REG_BT656_OUT_MODE, REG_BT656_OUT_MODE_MASK, BIT4, PINMUX_FOR_BT656_OUT_MODE_1},
    {PAD_GPIOC_04, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_GPIOC_04, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_GPIOC_04, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_GPIOC_04, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT9, PINMUX_FOR_TTL_SRGB8_MODE_1},
    {PAD_GPIOC_04, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT4, PINMUX_FOR_LCD8_MODE_1},
    {PAD_GPIOC_04, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_GPIOC_04, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_GPIOC_04, PADTOP_BANK, REG_PWM4_MODE, REG_PWM4_MODE_MASK, BIT0, PINMUX_FOR_PWM4_MODE_1},
    {PAD_GPIOC_04, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT11 | BIT10, PINMUX_FOR_PSPI1_MODE_3},
};
const hal_gpio_st_padmux_info gpioc_05_tbl[] = {
    {PAD_GPIOC_05, PADGPIO_BANK, REG_GPIOC_05_GPIO_MODE, REG_GPIOC_05_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOC_05, PADTOP_BANK, REG_FUART_MODE, REG_FUART_MODE_MASK, BIT9, PINMUX_FOR_FUART_MODE_2},
    {PAD_GPIOC_05, PADTOP_BANK, REG_UART7_MODE, REG_UART7_MODE_MASK, BIT3 | BIT2, PINMUX_FOR_UART7_MODE_3},
    {PAD_GPIOC_05, PADTOP_BANK, REG_MSPI0_MODE, REG_MSPI0_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_MSPI0_MODE_3},
    {PAD_GPIOC_05, PADTOP_BANK, REG_I2S0_RX_MODE, REG_I2S0_RX_MODE_MASK, BIT8, PINMUX_FOR_I2S0_RX_MODE_1},
    {PAD_GPIOC_05, PADTOP_BANK, REG_I2S0_RXTX_MODE, REG_I2S0_RXTX_MODE_MASK, BIT0, PINMUX_FOR_I2S0_RXTX_MODE_1},
    {PAD_GPIOC_05, PADTOP_BANK, REG_BT656_OUT_MODE, REG_BT656_OUT_MODE_MASK, BIT4, PINMUX_FOR_BT656_OUT_MODE_1},
    {PAD_GPIOC_05, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_GPIOC_05, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_GPIOC_05, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_GPIOC_05, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT9, PINMUX_FOR_TTL_SRGB8_MODE_1},
    {PAD_GPIOC_05, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT4, PINMUX_FOR_LCD8_MODE_1},
    {PAD_GPIOC_05, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_GPIOC_05, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_GPIOC_05, PADTOP_BANK, REG_PWM5_MODE, REG_PWM5_MODE_MASK, BIT4, PINMUX_FOR_PWM5_MODE_1},
    {PAD_GPIOC_05, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT11 | BIT10, PINMUX_FOR_PSPI1_MODE_3},
};
const hal_gpio_st_padmux_info gpioc_06_tbl[] = {
    {PAD_GPIOC_06, PADGPIO_BANK, REG_GPIOC_06_GPIO_MODE, REG_GPIOC_06_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOC_06, PADTOP_BANK, REG_UART6_MODE, REG_UART6_MODE_MASK, BIT13 | BIT12, PINMUX_FOR_UART6_MODE_3},
    {PAD_GPIOC_06, PADTOP_BANK, REG_MSPI0_MODE, REG_MSPI0_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_MSPI0_MODE_3},
    {PAD_GPIOC_06, PADTOP_BANK, REG_I2S0_TX_MODE, REG_I2S0_TX_MODE_MASK, BIT12, PINMUX_FOR_I2S0_TX_MODE_1},
    {PAD_GPIOC_06, PADTOP_BANK, REG_I2S0_RXTX_MODE, REG_I2S0_RXTX_MODE_MASK, BIT0, PINMUX_FOR_I2S0_RXTX_MODE_1},
    {PAD_GPIOC_06, PADTOP_BANK, REG_BT656_OUT_MODE, REG_BT656_OUT_MODE_MASK, BIT4, PINMUX_FOR_BT656_OUT_MODE_1},
    {PAD_GPIOC_06, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_GPIOC_06, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_GPIOC_06, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_GPIOC_06, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_GPIOC_06, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT9, PINMUX_FOR_TTL_SRGB8_MODE_1},
    {PAD_GPIOC_06, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT4, PINMUX_FOR_LCD8_MODE_1},
    {PAD_GPIOC_06, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_GPIOC_06, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_GPIOC_06, PADTOP_BANK, REG_PWM6_MODE, REG_PWM6_MODE_MASK, BIT8, PINMUX_FOR_PWM6_MODE_1},
    {PAD_GPIOC_06, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT11 | BIT10, PINMUX_FOR_PSPI1_MODE_3},
};
const hal_gpio_st_padmux_info gpioc_07_tbl[] = {
    {PAD_GPIOC_07, PADGPIO_BANK, REG_GPIOC_07_GPIO_MODE, REG_GPIOC_07_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOC_07, PADTOP_BANK, REG_UART6_MODE, REG_UART6_MODE_MASK, BIT13 | BIT12, PINMUX_FOR_UART6_MODE_3},
    {PAD_GPIOC_07, PADTOP_BANK, REG_MSPI0_MODE, REG_MSPI0_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_MSPI0_MODE_3},
    {PAD_GPIOC_07, PADTOP_BANK, REG_I2S0_TX_MODE, REG_I2S0_TX_MODE_MASK, BIT12, PINMUX_FOR_I2S0_TX_MODE_1},
    {PAD_GPIOC_07, PADTOP_BANK, REG_BT656_OUT_MODE, REG_BT656_OUT_MODE_MASK, BIT4, PINMUX_FOR_BT656_OUT_MODE_1},
    {PAD_GPIOC_07, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_GPIOC_07, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_GPIOC_07, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_GPIOC_07, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
    {PAD_GPIOC_07, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_GPIOC_07, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT9, PINMUX_FOR_TTL_SRGB8_MODE_1},
    {PAD_GPIOC_07, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT4, PINMUX_FOR_LCD8_MODE_1},
    {PAD_GPIOC_07, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_GPIOC_07, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_GPIOC_07, PADTOP_BANK, REG_PWM7_MODE, REG_PWM7_MODE_MASK, BIT12, PINMUX_FOR_PWM7_MODE_1},
    {PAD_GPIOC_07, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT11 | BIT10, PINMUX_FOR_PSPI1_MODE_3},
};
const hal_gpio_st_padmux_info gpioc_08_tbl[] = {
    {PAD_GPIOC_08, PADGPIO_BANK, REG_GPIOC_08_GPIO_MODE, REG_GPIOC_08_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOC_08, PADTOP_BANK, REG_I2S0_TX_MODE, REG_I2S0_TX_MODE_MASK, BIT12, PINMUX_FOR_I2S0_TX_MODE_1},
    {PAD_GPIOC_08, PADTOP_BANK, REG_BT656_OUT_MODE, REG_BT656_OUT_MODE_MASK, BIT4, PINMUX_FOR_BT656_OUT_MODE_1},
    {PAD_GPIOC_08, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_GPIOC_08, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_GPIOC_08, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_GPIOC_08, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
    {PAD_GPIOC_08, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_GPIOC_08, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT9, PINMUX_FOR_TTL_SRGB8_MODE_1},
    {PAD_GPIOC_08, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT4, PINMUX_FOR_LCD8_MODE_1},
    {PAD_GPIOC_08, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_GPIOC_08, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_GPIOC_08, PADTOP_BANK, REG_PWM8_MODE, REG_PWM8_MODE_MASK, BIT0, PINMUX_FOR_PWM8_MODE_1},
    {PAD_GPIOC_08, PADTOP_BANK, REG_PSPI1_MODE, REG_PSPI1_MODE_MASK, BIT11 | BIT10, PINMUX_FOR_PSPI1_MODE_3},
};
const hal_gpio_st_padmux_info outp_ch0_tbl[] = {
    {PAD_OUTP_CH0, PADGPIO_BANK, REG_OUTP_CH0_GPIO_MODE, REG_OUTP_CH0_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_OUTP_CH0, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_OUTP_CH0, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_FUART3_MODE, REG_FUART3_MODE_MASK, BIT3, PINMUX_FOR_FUART3_MODE_2},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_FUART3_2W_MODE, REG_FUART3_2W_MODE_MASK, BIT15, PINMUX_FOR_FUART3_2W_MODE_2},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT0, PINMUX_FOR_MIPI_TX_MODE_1},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT1, PINMUX_FOR_MIPI_TX_MODE_2},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_MIPI_TX_MODE_3},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT2, PINMUX_FOR_MIPI_TX_MODE_4},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_BT656_OUT_MODE, REG_BT656_OUT_MODE_MASK, BIT5, PINMUX_FOR_BT656_OUT_MODE_2},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT9, PINMUX_FOR_TTL_SRGB8_MODE_1},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10, PINMUX_FOR_TTL_SRGB8_MODE_2},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT4, PINMUX_FOR_LCD8_MODE_1},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5, PINMUX_FOR_LCD8_MODE_2},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_PWM9_MODE, REG_PWM9_MODE_MASK, BIT4, PINMUX_FOR_PWM9_MODE_1},
    {PAD_OUTP_CH0, PADTOP_BANK, REG_PWMIN0_MODE, REG_PWMIN0_MODE_MASK, BIT2, PINMUX_FOR_PWMIN0_MODE_1},
    {PAD_OUTP_CH0, MIPI1_BANK, REG_OUTP_CH0_IE_CLR_MODE, REG_OUTP_CH0_IE_CLR_MODE_MASK, 0,
     PINMUX_FOR_OUTP_CH0_IE_CLR_MODE_0},
};
const hal_gpio_st_padmux_info outn_ch0_tbl[] = {
    {PAD_OUTN_CH0, PADGPIO_BANK, REG_OUTN_CH0_GPIO_MODE, REG_OUTN_CH0_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_OUTN_CH0, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_OUTN_CH0, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_FUART3_MODE, REG_FUART3_MODE_MASK, BIT3, PINMUX_FOR_FUART3_MODE_2},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_FUART3_2W_MODE, REG_FUART3_2W_MODE_MASK, BIT15, PINMUX_FOR_FUART3_2W_MODE_2},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT0, PINMUX_FOR_MIPI_TX_MODE_1},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT1, PINMUX_FOR_MIPI_TX_MODE_2},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_MIPI_TX_MODE_3},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT2, PINMUX_FOR_MIPI_TX_MODE_4},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_BT656_OUT_MODE, REG_BT656_OUT_MODE_MASK, BIT5, PINMUX_FOR_BT656_OUT_MODE_2},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT9, PINMUX_FOR_TTL_SRGB8_MODE_1},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10, PINMUX_FOR_TTL_SRGB8_MODE_2},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT4, PINMUX_FOR_LCD8_MODE_1},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5, PINMUX_FOR_LCD8_MODE_2},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_PWMIN1_MODE, REG_PWMIN1_MODE_MASK, BIT4, PINMUX_FOR_PWMIN1_MODE_1},
    {PAD_OUTN_CH0, PADTOP_BANK, REG_PWMIN8_MODE, REG_PWMIN8_MODE_MASK, BIT2, PINMUX_FOR_PWMIN8_MODE_1},
    {PAD_OUTN_CH0, MIPI1_BANK, REG_OUTN_CH0_IE_CLR_MODE, REG_OUTN_CH0_IE_CLR_MODE_MASK, 0,
     PINMUX_FOR_OUTN_CH0_IE_CLR_MODE_0},
};
const hal_gpio_st_padmux_info outp_ch1_tbl[] = {
    {PAD_OUTP_CH1, PADGPIO_BANK, REG_OUTP_CH1_GPIO_MODE, REG_OUTP_CH1_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_OUTP_CH1, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_OUTP_CH1, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_FUART3_MODE, REG_FUART3_MODE_MASK, BIT3, PINMUX_FOR_FUART3_MODE_2},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT0, PINMUX_FOR_MIPI_TX_MODE_1},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT1, PINMUX_FOR_MIPI_TX_MODE_2},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_MIPI_TX_MODE_3},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT9, PINMUX_FOR_TTL_SRGB8_MODE_1},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10, PINMUX_FOR_TTL_SRGB8_MODE_2},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT4, PINMUX_FOR_LCD8_MODE_1},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5, PINMUX_FOR_LCD8_MODE_2},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_OUTP_CH1, PADTOP_BANK, REG_PWMIN2_MODE, REG_PWMIN2_MODE_MASK, BIT6, PINMUX_FOR_PWMIN2_MODE_1},
    {PAD_OUTP_CH1, MIPI1_BANK, REG_OUTP_CH1_IE_CLR_MODE, REG_OUTP_CH1_IE_CLR_MODE_MASK, 0,
     PINMUX_FOR_OUTP_CH1_IE_CLR_MODE_0},
};
const hal_gpio_st_padmux_info outn_ch1_tbl[] = {
    {PAD_OUTN_CH1, PADGPIO_BANK, REG_OUTN_CH1_GPIO_MODE, REG_OUTN_CH1_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_OUTN_CH1, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1, PINMUX_FOR_TEST_IN_MODE_2},
    {PAD_OUTN_CH1, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1, PINMUX_FOR_TEST_OUT_MODE_2},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_FUART3_MODE, REG_FUART3_MODE_MASK, BIT3, PINMUX_FOR_FUART3_MODE_2},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_I2S0_MCK_MODE, REG_I2S0_MCK_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_I2S0_MCK_MODE_3},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT0, PINMUX_FOR_MIPI_TX_MODE_1},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT1, PINMUX_FOR_MIPI_TX_MODE_2},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_MIPI_TX_MODE_3},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10, PINMUX_FOR_TTL_SRGB8_MODE_2},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5, PINMUX_FOR_LCD8_MODE_2},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_PWMIN3_MODE, REG_PWMIN3_MODE_MASK, BIT8, PINMUX_FOR_PWMIN3_MODE_1},
    {PAD_OUTN_CH1, PADTOP_BANK, REG_PWMIN9_MODE, REG_PWMIN9_MODE_MASK, BIT6, PINMUX_FOR_PWMIN9_MODE_1},
    {PAD_OUTN_CH1, MIPI1_BANK, REG_OUTN_CH1_IE_CLR_MODE, REG_OUTN_CH1_IE_CLR_MODE_MASK, 0,
     PINMUX_FOR_OUTN_CH1_IE_CLR_MODE_0},
};
const hal_gpio_st_padmux_info outp_ch2_tbl[] = {
    {PAD_OUTP_CH2, PADGPIO_BANK, REG_OUTP_CH2_GPIO_MODE, REG_OUTP_CH2_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_OUTP_CH2, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_I2S0_RX_MODE, REG_I2S0_RX_MODE_MASK, BIT9 | BIT8, PINMUX_FOR_I2S0_RX_MODE_3},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_I2S0_RXTX_MODE, REG_I2S0_RXTX_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_I2S0_RXTX_MODE_3},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT0, PINMUX_FOR_MIPI_TX_MODE_1},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT1, PINMUX_FOR_MIPI_TX_MODE_2},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_MIPI_TX_MODE_3},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT2, PINMUX_FOR_MIPI_TX_MODE_4},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10, PINMUX_FOR_TTL_SRGB8_MODE_2},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5, PINMUX_FOR_LCD8_MODE_2},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_OUTP_CH2, PADTOP_BANK, REG_PWMIN4_MODE, REG_PWMIN4_MODE_MASK, BIT10, PINMUX_FOR_PWMIN4_MODE_1},
    {PAD_OUTP_CH2, MIPI1_BANK, REG_OUTP_CH2_IE_CLR_MODE, REG_OUTP_CH2_IE_CLR_MODE_MASK, 0,
     PINMUX_FOR_OUTP_CH2_IE_CLR_MODE_0},
};
const hal_gpio_st_padmux_info outn_ch2_tbl[] = {
    {PAD_OUTN_CH2, PADGPIO_BANK, REG_OUTN_CH2_GPIO_MODE, REG_OUTN_CH2_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_OUTN_CH2, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_I2S0_RX_MODE, REG_I2S0_RX_MODE_MASK, BIT9 | BIT8, PINMUX_FOR_I2S0_RX_MODE_3},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_I2S0_RXTX_MODE, REG_I2S0_RXTX_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_I2S0_RXTX_MODE_3},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT0, PINMUX_FOR_MIPI_TX_MODE_1},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT1, PINMUX_FOR_MIPI_TX_MODE_2},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_MIPI_TX_MODE_3},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT2, PINMUX_FOR_MIPI_TX_MODE_4},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10, PINMUX_FOR_TTL_SRGB8_MODE_2},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5, PINMUX_FOR_LCD8_MODE_2},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_LCD8_MODE_3},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_PWMIN5_MODE, REG_PWMIN5_MODE_MASK, BIT12, PINMUX_FOR_PWMIN5_MODE_1},
    {PAD_OUTN_CH2, PADTOP_BANK, REG_PWMIN10_MODE, REG_PWMIN10_MODE_MASK, BIT2, PINMUX_FOR_PWMIN10_MODE_1},
    {PAD_OUTN_CH2, MIPI1_BANK, REG_OUTN_CH2_IE_CLR_MODE, REG_OUTN_CH2_IE_CLR_MODE_MASK, 0,
     PINMUX_FOR_OUTN_CH2_IE_CLR_MODE_0},
};
const hal_gpio_st_padmux_info outp_ch3_tbl[] = {
    {PAD_OUTP_CH3, PADGPIO_BANK, REG_OUTP_CH3_GPIO_MODE, REG_OUTP_CH3_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_OUTP_CH3, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_I2S0_RX_MODE, REG_I2S0_RX_MODE_MASK, BIT9 | BIT8, PINMUX_FOR_I2S0_RX_MODE_3},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_I2S0_RXTX_MODE, REG_I2S0_RXTX_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_I2S0_RXTX_MODE_3},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT0, PINMUX_FOR_MIPI_TX_MODE_1},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT1, PINMUX_FOR_MIPI_TX_MODE_2},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10, PINMUX_FOR_TTL_SRGB8_MODE_2},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL_SRGB8_MODE_3},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5, PINMUX_FOR_LCD8_MODE_2},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_LCD8_MODE_3},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_OUTP_CH3, PADTOP_BANK, REG_PWMIN6_MODE, REG_PWMIN6_MODE_MASK, BIT14, PINMUX_FOR_PWMIN6_MODE_1},
    {PAD_OUTP_CH3, MIPI1_BANK, REG_OUTP_CH3_IE_CLR_MODE, REG_OUTP_CH3_IE_CLR_MODE_MASK, 0,
     PINMUX_FOR_OUTP_CH3_IE_CLR_MODE_0},
};
const hal_gpio_st_padmux_info outn_ch3_tbl[] = {
    {PAD_OUTN_CH3, PADGPIO_BANK, REG_OUTN_CH3_GPIO_MODE, REG_OUTN_CH3_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_OUTN_CH3, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_I2S0_TX_MODE, REG_I2S0_TX_MODE_MASK, BIT13 | BIT12, PINMUX_FOR_I2S0_TX_MODE_3},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_I2S0_RXTX_MODE, REG_I2S0_RXTX_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_I2S0_RXTX_MODE_3},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT0, PINMUX_FOR_MIPI_TX_MODE_1},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT1, PINMUX_FOR_MIPI_TX_MODE_2},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10, PINMUX_FOR_TTL_SRGB8_MODE_2},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL_SRGB8_MODE_3},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5, PINMUX_FOR_LCD8_MODE_2},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_LCD8_MODE_3},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_PWMIN7_MODE, REG_PWMIN7_MODE_MASK, BIT0, PINMUX_FOR_PWMIN7_MODE_1},
    {PAD_OUTN_CH3, PADTOP_BANK, REG_PWMIN11_MODE, REG_PWMIN11_MODE_MASK, BIT6, PINMUX_FOR_PWMIN11_MODE_1},
    {PAD_OUTN_CH3, MIPI1_BANK, REG_OUTN_CH3_IE_CLR_MODE, REG_OUTN_CH3_IE_CLR_MODE_MASK, 0,
     PINMUX_FOR_OUTN_CH3_IE_CLR_MODE_0},
};
const hal_gpio_st_padmux_info outp_ch4_tbl[] = {
    {PAD_OUTP_CH4, PADGPIO_BANK, REG_OUTP_CH4_GPIO_MODE, REG_OUTP_CH4_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_OUTP_CH4, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_OUTP_CH4, PADTOP_BANK, REG_I2S0_TX_MODE, REG_I2S0_TX_MODE_MASK, BIT13 | BIT12, PINMUX_FOR_I2S0_TX_MODE_3},
    {PAD_OUTP_CH4, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT0, PINMUX_FOR_MIPI_TX_MODE_1},
    {PAD_OUTP_CH4, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_OUTP_CH4, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_OUTP_CH4, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_OUTP_CH4, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_OUTP_CH4, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_OUTP_CH4, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
    {PAD_OUTP_CH4, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_OUTP_CH4, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_OUTP_CH4, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10, PINMUX_FOR_TTL_SRGB8_MODE_2},
    {PAD_OUTP_CH4, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL_SRGB8_MODE_3},
    {PAD_OUTP_CH4, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5, PINMUX_FOR_LCD8_MODE_2},
    {PAD_OUTP_CH4, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_LCD8_MODE_3},
    {PAD_OUTP_CH4, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_OUTP_CH4, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT7, PINMUX_FOR_LCD16_MODE_2},
    {PAD_OUTP_CH4, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_OUTP_CH4, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
    {PAD_OUTP_CH4, MIPI1_BANK, REG_OUTP_CH4_IE_CLR_MODE, REG_OUTP_CH4_IE_CLR_MODE_MASK, 0,
     PINMUX_FOR_OUTP_CH4_IE_CLR_MODE_0},
};
const hal_gpio_st_padmux_info outn_ch4_tbl[] = {
    {PAD_OUTN_CH4, PADGPIO_BANK, REG_OUTN_CH4_GPIO_MODE, REG_OUTN_CH4_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_OUTN_CH4, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_OUTN_CH4, PADTOP_BANK, REG_I2S0_TX_MODE, REG_I2S0_TX_MODE_MASK, BIT13 | BIT12, PINMUX_FOR_I2S0_TX_MODE_3},
    {PAD_OUTN_CH4, PADTOP_BANK, REG_MIPI_TX_MODE, REG_MIPI_TX_MODE_MASK, BIT0, PINMUX_FOR_MIPI_TX_MODE_1},
    {PAD_OUTN_CH4, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_OUTN_CH4, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT12, PINMUX_FOR_TTL24_MODE_2},
    {PAD_OUTN_CH4, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_OUTN_CH4, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_OUTN_CH4, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL18_MODE_3},
    {PAD_OUTN_CH4, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
    {PAD_OUTN_CH4, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_OUTN_CH4, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14 | BIT13, PINMUX_FOR_TTL16_MODE_3},
    {PAD_OUTN_CH4, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10, PINMUX_FOR_TTL_SRGB8_MODE_2},
    {PAD_OUTN_CH4, PADTOP_BANK, REG_TTL_SRGB8_MODE, REG_TTL_SRGB8_MODE_MASK, BIT10 | BIT9, PINMUX_FOR_TTL_SRGB8_MODE_3},
    {PAD_OUTN_CH4, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_OUTN_CH4, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_OUTN_CH4, PADTOP_BANK, REG_LCD_CS_MODE, REG_LCD_CS_MODE_MASK, BIT11, PINMUX_FOR_LCD_CS_MODE_2},
    {PAD_OUTN_CH4, MIPI1_BANK, REG_OUTN_CH4_IE_CLR_MODE, REG_OUTN_CH4_IE_CLR_MODE_MASK, 0,
     PINMUX_FOR_OUTN_CH4_IE_CLR_MODE_0},
};
const hal_gpio_st_padmux_info sar_adc0_00_tbl[] = {
    {PAD_SAR_ADC0_00, PADGPIO_BANK, REG_SAR_ADC0_00_GPIO_MODE, REG_SAR_ADC0_00_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_SAR_ADC0_00, PADGPIO_BANK, REG_PMADC0_MODE, REG_PMADC0_MODE_MASK, BIT2, PINMUX_FOR_PMADC0_MODE_1},
    {PAD_SAR_ADC0_00, PADTOP_BANK, REG_FUART1_MODE, REG_FUART1_MODE_MASK, BIT4, PINMUX_FOR_FUART1_MODE_2},
    {PAD_SAR_ADC0_00, PADTOP_BANK, REG_FUART1_2W_MODE, REG_FUART1_2W_MODE_MASK, BIT7, PINMUX_FOR_FUART1_2W_MODE_2},
    {PAD_SAR_ADC0_00, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_SAR_ADC0_00, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_SAR_ADC0_00, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_SAR_ADC0_00, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
    {PAD_SAR_ADC0_00, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT14, PINMUX_FOR_TTL16_MODE_2},
    {PAD_SAR_ADC0_00, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_SAR_ADC0_00, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_SAR_ADC0_00, PADTOP_BANK, REG_PWM13_MODE, REG_PWM13_MODE_MASK, BIT15, PINMUX_FOR_PWM13_MODE_4},
};
const hal_gpio_st_padmux_info sar_adc0_01_tbl[] = {
    {PAD_SAR_ADC0_01, PADGPIO_BANK, REG_SAR_ADC0_01_GPIO_MODE, REG_SAR_ADC0_01_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_SAR_ADC0_01, PADGPIO_BANK, REG_PMADC1_MODE, REG_PMADC1_MODE_MASK, BIT2, PINMUX_FOR_PMADC1_MODE_1},
    {PAD_SAR_ADC0_01, PADTOP_BANK, REG_FUART1_MODE, REG_FUART1_MODE_MASK, BIT4, PINMUX_FOR_FUART1_MODE_2},
    {PAD_SAR_ADC0_01, PADTOP_BANK, REG_FUART1_2W_MODE, REG_FUART1_2W_MODE_MASK, BIT7, PINMUX_FOR_FUART1_2W_MODE_2},
    {PAD_SAR_ADC0_01, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_SAR_ADC0_01, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_SAR_ADC0_01, PADTOP_BANK, REG_LCD8_MODE, REG_LCD8_MODE_MASK, BIT4, PINMUX_FOR_LCD8_MODE_1},
    {PAD_SAR_ADC0_01, PADTOP_BANK, REG_LCD16_MODE, REG_LCD16_MODE_MASK, BIT6, PINMUX_FOR_LCD16_MODE_1},
    {PAD_SAR_ADC0_01, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_SAR_ADC0_01, PADTOP_BANK, REG_PWM14_MODE, REG_PWM14_MODE_MASK, BIT10, PINMUX_FOR_PWM14_MODE_4},
};
const hal_gpio_st_padmux_info sar_adc0_02_tbl[] = {
    {PAD_SAR_ADC0_02, PADGPIO_BANK, REG_SAR_ADC0_02_GPIO_MODE, REG_SAR_ADC0_02_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_SAR_ADC0_02, PADGPIO_BANK, REG_PMADC2_MODE, REG_PMADC2_MODE_MASK, BIT2, PINMUX_FOR_PMADC2_MODE_1},
    {PAD_SAR_ADC0_02, PADTOP_BANK, REG_FUART1_MODE, REG_FUART1_MODE_MASK, BIT4, PINMUX_FOR_FUART1_MODE_2},
    {PAD_SAR_ADC0_02, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_SAR_ADC0_02, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT10, PINMUX_FOR_TTL18_MODE_2},
    {PAD_SAR_ADC0_02, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_SAR_ADC0_02, PADTOP_BANK, REG_PWM15_MODE, REG_PWM15_MODE_MASK, BIT13, PINMUX_FOR_PWM15_MODE_4},
};
const hal_gpio_st_padmux_info sar_adc0_03_tbl[] = {
    {PAD_SAR_ADC0_03, PADGPIO_BANK, REG_SAR_ADC0_03_GPIO_MODE, REG_SAR_ADC0_03_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_SAR_ADC0_03, PADGPIO_BANK, REG_PMADC3_MODE, REG_PMADC3_MODE_MASK, BIT2, PINMUX_FOR_PMADC3_MODE_1},
    {PAD_SAR_ADC0_03, PADTOP_BANK, REG_FUART1_MODE, REG_FUART1_MODE_MASK, BIT4, PINMUX_FOR_FUART1_MODE_2},
    {PAD_SAR_ADC0_03, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_SAR_ADC0_03, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_SAR_ADC0_03, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT8, PINMUX_FOR_LCD18_MODE_1},
    {PAD_SAR_ADC0_03, PADTOP_BANK, REG_PWM16_MODE, REG_PWM16_MODE_MASK, BIT8, PINMUX_FOR_PWM16_MODE_4},
};
const hal_gpio_st_padmux_info sar_adc0_04_tbl[] = {
    {PAD_SAR_ADC0_04, PADGPIO_BANK, REG_SAR_ADC0_04_GPIO_MODE, REG_SAR_ADC0_04_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_SAR_ADC0_04, PADGPIO_BANK, REG_PMADC4_MODE, REG_PMADC4_MODE_MASK, BIT2, PINMUX_FOR_PMADC4_MODE_1},
    {PAD_SAR_ADC0_04, PADTOP_BANK, REG_FUART2_MODE, REG_FUART2_MODE_MASK, BIT5, PINMUX_FOR_FUART2_MODE_1},
    {PAD_SAR_ADC0_04, PADTOP_BANK, REG_FUART2_2W_MODE, REG_FUART2_2W_MODE_MASK, BIT2, PINMUX_FOR_FUART2_2W_MODE_1},
    {PAD_SAR_ADC0_04, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_SAR_ADC0_04, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_SAR_ADC0_04, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
    {PAD_SAR_ADC0_04, PADTOP_BANK, REG_PWM17_MODE, REG_PWM17_MODE_MASK, BIT13 | BIT12, PINMUX_FOR_PWM17_MODE_3},
};
const hal_gpio_st_padmux_info sar_adc0_05_tbl[] = {
    {PAD_SAR_ADC0_05, PADGPIO_BANK, REG_SAR_ADC0_05_GPIO_MODE, REG_SAR_ADC0_05_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_SAR_ADC0_05, PADGPIO_BANK, REG_PMADC5_MODE, REG_PMADC5_MODE_MASK, BIT2, PINMUX_FOR_PMADC5_MODE_1},
    {PAD_SAR_ADC0_05, PADTOP_BANK, REG_FUART2_MODE, REG_FUART2_MODE_MASK, BIT5, PINMUX_FOR_FUART2_MODE_1},
    {PAD_SAR_ADC0_05, PADTOP_BANK, REG_FUART2_2W_MODE, REG_FUART2_2W_MODE_MASK, BIT2, PINMUX_FOR_FUART2_2W_MODE_1},
    {PAD_SAR_ADC0_05, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_SAR_ADC0_05, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_SAR_ADC0_05, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
};
const hal_gpio_st_padmux_info sar_adc0_06_tbl[] = {
    {PAD_SAR_ADC0_06, PADGPIO_BANK, REG_SAR_ADC0_06_GPIO_MODE, REG_SAR_ADC0_06_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_SAR_ADC0_06, PADGPIO_BANK, REG_PMADC6_MODE, REG_PMADC6_MODE_MASK, BIT2, PINMUX_FOR_PMADC6_MODE_1},
    {PAD_SAR_ADC0_06, PADTOP_BANK, REG_FUART2_MODE, REG_FUART2_MODE_MASK, BIT5, PINMUX_FOR_FUART2_MODE_1},
    {PAD_SAR_ADC0_06, PADTOP_BANK, REG_MSPI1_CZ1_MODE, REG_MSPI1_CZ1_MODE_MASK, BIT3, PINMUX_FOR_MSPI1_CZ1_MODE_2},
    {PAD_SAR_ADC0_06, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_SAR_ADC0_06, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_SAR_ADC0_06, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
};
const hal_gpio_st_padmux_info sar_adc0_07_tbl[] = {
    {PAD_SAR_ADC0_07, PADGPIO_BANK, REG_SAR_ADC0_07_GPIO_MODE, REG_SAR_ADC0_07_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_SAR_ADC0_07, PADGPIO_BANK, REG_PMADC7_MODE, REG_PMADC7_MODE_MASK, BIT2, PINMUX_FOR_PMADC7_MODE_1},
    {PAD_SAR_ADC0_07, PADTOP_BANK, REG_FUART2_MODE, REG_FUART2_MODE_MASK, BIT5, PINMUX_FOR_FUART2_MODE_1},
    {PAD_SAR_ADC0_07, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT5, PINMUX_FOR_MSPI1_MODE_2},
    {PAD_SAR_ADC0_07, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_SAR_ADC0_07, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_SAR_ADC0_07, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
};
const hal_gpio_st_padmux_info sar_adc0_08_tbl[] = {
    {PAD_SAR_ADC0_08, PADGPIO_BANK, REG_SAR_ADC0_08_GPIO_MODE, REG_SAR_ADC0_08_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_SAR_ADC0_08, PADGPIO_BANK, REG_PMADC8_MODE, REG_PMADC8_MODE_MASK, BIT2, PINMUX_FOR_PMADC8_MODE_1},
    {PAD_SAR_ADC0_08, PADTOP_BANK, REG_FUART3_MODE, REG_FUART3_MODE_MASK, BIT3 | BIT2, PINMUX_FOR_FUART3_MODE_3},
    {PAD_SAR_ADC0_08, PADTOP_BANK, REG_FUART3_2W_MODE, REG_FUART3_2W_MODE_MASK, BIT15 | BIT14,
     PINMUX_FOR_FUART3_2W_MODE_3},
    {PAD_SAR_ADC0_08, PADTOP_BANK, REG_I2C4_MODE, REG_I2C4_MODE_MASK, BIT13, PINMUX_FOR_I2C4_MODE_2},
    {PAD_SAR_ADC0_08, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT5, PINMUX_FOR_MSPI1_MODE_2},
    {PAD_SAR_ADC0_08, PADTOP_BANK, REG_TTL24_MODE, REG_TTL24_MODE_MASK, BIT11, PINMUX_FOR_TTL24_MODE_1},
    {PAD_SAR_ADC0_08, PADTOP_BANK, REG_TTL18_MODE, REG_TTL18_MODE_MASK, BIT9, PINMUX_FOR_TTL18_MODE_1},
    {PAD_SAR_ADC0_08, PADTOP_BANK, REG_TTL16_MODE, REG_TTL16_MODE_MASK, BIT13, PINMUX_FOR_TTL16_MODE_1},
};
const hal_gpio_st_padmux_info sar_adc0_09_tbl[] = {
    {PAD_SAR_ADC0_09, PADGPIO_BANK, REG_SAR_ADC0_09_GPIO_MODE, REG_SAR_ADC0_09_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_SAR_ADC0_09, PADGPIO_BANK, REG_PMADC9_MODE, REG_PMADC9_MODE_MASK, BIT2, PINMUX_FOR_PMADC9_MODE_1},
    {PAD_SAR_ADC0_09, PADTOP_BANK, REG_FUART3_MODE, REG_FUART3_MODE_MASK, BIT3 | BIT2, PINMUX_FOR_FUART3_MODE_3},
    {PAD_SAR_ADC0_09, PADTOP_BANK, REG_FUART3_2W_MODE, REG_FUART3_2W_MODE_MASK, BIT15 | BIT14,
     PINMUX_FOR_FUART3_2W_MODE_3},
    {PAD_SAR_ADC0_09, PADTOP_BANK, REG_I2C4_MODE, REG_I2C4_MODE_MASK, BIT13, PINMUX_FOR_I2C4_MODE_2},
    {PAD_SAR_ADC0_09, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT5, PINMUX_FOR_MSPI1_MODE_2},
};
const hal_gpio_st_padmux_info sar_adc0_10_tbl[] = {
    {PAD_SAR_ADC0_10, PADGPIO_BANK, REG_SAR_ADC0_10_GPIO_MODE, REG_SAR_ADC0_10_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_SAR_ADC0_10, PADGPIO_BANK, REG_PMADC10_MODE, REG_PMADC10_MODE_MASK, BIT2, PINMUX_FOR_PMADC10_MODE_1},
    {PAD_SAR_ADC0_10, PADTOP_BANK, REG_FUART3_MODE, REG_FUART3_MODE_MASK, BIT3 | BIT2, PINMUX_FOR_FUART3_MODE_3},
    {PAD_SAR_ADC0_10, PADTOP_BANK, REG_UART4_MODE, REG_UART4_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_UART4_MODE_3},
    {PAD_SAR_ADC0_10, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT5, PINMUX_FOR_MSPI1_MODE_2},
};
const hal_gpio_st_padmux_info sar_adc0_11_tbl[] = {
    {PAD_SAR_ADC0_11, PADGPIO_BANK, REG_SAR_ADC0_11_GPIO_MODE, REG_SAR_ADC0_11_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_SAR_ADC0_11, PADGPIO_BANK, REG_PMADC11_MODE, REG_PMADC11_MODE_MASK, BIT2, PINMUX_FOR_PMADC11_MODE_1},
    {PAD_SAR_ADC0_11, PADTOP_BANK, REG_FUART3_MODE, REG_FUART3_MODE_MASK, BIT3 | BIT2, PINMUX_FOR_FUART3_MODE_3},
    {PAD_SAR_ADC0_11, PADTOP_BANK, REG_UART4_MODE, REG_UART4_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_UART4_MODE_3},
};
const hal_gpio_st_padmux_info sar_adc0_12_tbl[] = {
    {PAD_SAR_ADC0_12, PADGPIO_BANK, REG_SAR_ADC0_12_GPIO_MODE, REG_SAR_ADC0_12_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_SAR_ADC0_12, PADGPIO_BANK, REG_PMADC12_MODE, REG_PMADC12_MODE_MASK, BIT2, PINMUX_FOR_PMADC12_MODE_1},
    {PAD_SAR_ADC0_12, PADTOP_BANK, REG_UART5_MODE, REG_UART5_MODE_MASK, BIT4, PINMUX_FOR_UART5_MODE_1},
};
const hal_gpio_st_padmux_info sar_adc0_13_tbl[] = {
    {PAD_SAR_ADC0_13, PADGPIO_BANK, REG_SAR_ADC0_13_GPIO_MODE, REG_SAR_ADC0_13_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_SAR_ADC0_13, PADGPIO_BANK, REG_PMADC13_MODE, REG_PMADC13_MODE_MASK, BIT2, PINMUX_FOR_PMADC13_MODE_1},
    {PAD_SAR_ADC0_13, PADTOP_BANK, REG_UART5_MODE, REG_UART5_MODE_MASK, BIT4, PINMUX_FOR_UART5_MODE_1},
};
const hal_gpio_st_padmux_info sar_adc0_14_tbl[] = {
    {PAD_SAR_ADC0_14, PADGPIO_BANK, REG_SAR_ADC0_14_GPIO_MODE, REG_SAR_ADC0_14_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_SAR_ADC0_14, PADGPIO_BANK, REG_PMADC14_MODE, REG_PMADC14_MODE_MASK, BIT2, PINMUX_FOR_PMADC14_MODE_1},
};
const hal_gpio_st_padmux_info pwm_adc01_tbl[] = {
    {PAD_PWM_ADC01, PADGPIO_BANK, REG_PWM_ADC01_GPIO_MODE, REG_PWM_ADC01_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_PWM_ADC01, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_PWM_ADC01, PADTOP_BANK, REG_UART5_MODE, REG_UART5_MODE_MASK, BIT6 | BIT4, PINMUX_FOR_UART5_MODE_5},
    {PAD_PWM_ADC01, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT6, PINMUX_FOR_I2S0_4W_TX_MODE_1},
    {PAD_PWM_ADC01, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT7, PINMUX_FOR_I2S0_4W_TX_MODE_2},
    {PAD_PWM_ADC01, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT7 | BIT6,
     PINMUX_FOR_I2S0_4W_TX_MODE_3},
    {PAD_PWM_ADC01, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8, PINMUX_FOR_I2S0_4W_TX_MODE_4},
    {PAD_PWM_ADC01, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
};
const hal_gpio_st_padmux_info pwm_adc00_tbl[] = {
    {PAD_PWM_ADC00, PADGPIO_BANK, REG_PWM_ADC00_GPIO_MODE, REG_PWM_ADC00_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_PWM_ADC00, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_PWM_ADC00, PADTOP_BANK, REG_UART5_MODE, REG_UART5_MODE_MASK, BIT6 | BIT4, PINMUX_FOR_UART5_MODE_5},
    {PAD_PWM_ADC00, PADTOP_BANK, REG_MSPI1_CZ1_MODE, REG_MSPI1_CZ1_MODE_MASK, BIT3 | BIT2, PINMUX_FOR_MSPI1_CZ1_MODE_3},
    {PAD_PWM_ADC00, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT6, PINMUX_FOR_I2S0_4W_TX_MODE_1},
    {PAD_PWM_ADC00, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT7, PINMUX_FOR_I2S0_4W_TX_MODE_2},
    {PAD_PWM_ADC00, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT7 | BIT6,
     PINMUX_FOR_I2S0_4W_TX_MODE_3},
    {PAD_PWM_ADC00, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8, PINMUX_FOR_I2S0_4W_TX_MODE_4},
    {PAD_PWM_ADC00, PADTOP_BANK, REG_LCD18_MODE, REG_LCD18_MODE_MASK, BIT9, PINMUX_FOR_LCD18_MODE_2},
};
const hal_gpio_st_padmux_info gpiod_01_tbl[] = {
    {PAD_GPIOD_01, PADGPIO_BANK, REG_GPIOD_01_GPIO_MODE, REG_GPIOD_01_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOD_01, PADTOP_BANK, REG_UART6_MODE, REG_UART6_MODE_MASK, BIT13, PINMUX_FOR_UART6_MODE_2},
    {PAD_GPIOD_01, PADTOP_BANK, REG_I2C4_MODE, REG_I2C4_MODE_MASK, BIT12, PINMUX_FOR_I2C4_MODE_1},
    {PAD_GPIOD_01, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_MSPI1_MODE_3},
    {PAD_GPIOD_01, PADTOP_BANK, REG_PWMIN0_MODE, REG_PWMIN0_MODE_MASK, BIT3, PINMUX_FOR_PWMIN0_MODE_2},
};
const hal_gpio_st_padmux_info gpiod_02_tbl[] = {
    {PAD_GPIOD_02, PADGPIO_BANK, REG_GPIOD_02_GPIO_MODE, REG_GPIOD_02_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOD_02, PADTOP_BANK, REG_UART6_MODE, REG_UART6_MODE_MASK, BIT13, PINMUX_FOR_UART6_MODE_2},
    {PAD_GPIOD_02, PADTOP_BANK, REG_I2C4_MODE, REG_I2C4_MODE_MASK, BIT12, PINMUX_FOR_I2C4_MODE_1},
    {PAD_GPIOD_02, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_MSPI1_MODE_3},
    {PAD_GPIOD_02, PADTOP_BANK, REG_PWMIN1_MODE, REG_PWMIN1_MODE_MASK, BIT5, PINMUX_FOR_PWMIN1_MODE_2},
    {PAD_GPIOD_02, PADTOP_BANK, REG_PWMIN8_MODE, REG_PWMIN8_MODE_MASK, BIT3, PINMUX_FOR_PWMIN8_MODE_2},
};
const hal_gpio_st_padmux_info gpiod_03_tbl[] = {
    {PAD_GPIOD_03, PADGPIO_BANK, REG_GPIOD_03_GPIO_MODE, REG_GPIOD_03_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOD_03, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_GPIOD_03, PADTOP_BANK, REG_I2C3_MODE, REG_I2C3_MODE_MASK, BIT1, PINMUX_FOR_I2C3_MODE_2},
    {PAD_GPIOD_03, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_MSPI1_MODE_3},
    {PAD_GPIOD_03, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT6, PINMUX_FOR_I2S0_4W_TX_MODE_1},
    {PAD_GPIOD_03, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT7, PINMUX_FOR_I2S0_4W_TX_MODE_2},
    {PAD_GPIOD_03, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT7 | BIT6,
     PINMUX_FOR_I2S0_4W_TX_MODE_3},
    {PAD_GPIOD_03, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8, PINMUX_FOR_I2S0_4W_TX_MODE_4},
    {PAD_GPIOD_03, PADTOP_BANK, REG_PWMIN2_MODE, REG_PWMIN2_MODE_MASK, BIT7, PINMUX_FOR_PWMIN2_MODE_2},
};
const hal_gpio_st_padmux_info gpiod_00_tbl[] = {
    {PAD_GPIOD_00, PADGPIO_BANK, REG_GPIOD_00_GPIO_MODE, REG_GPIOD_00_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_GPIOD_00, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_GPIOD_00, PADTOP_BANK, REG_I2C3_MODE, REG_I2C3_MODE_MASK, BIT1, PINMUX_FOR_I2C3_MODE_2},
    {PAD_GPIOD_00, PADTOP_BANK, REG_MSPI1_MODE, REG_MSPI1_MODE_MASK, BIT5 | BIT4, PINMUX_FOR_MSPI1_MODE_3},
    {PAD_GPIOD_00, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT7, PINMUX_FOR_I2S0_4W_TX_MODE_2},
    {PAD_GPIOD_00, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT7 | BIT6,
     PINMUX_FOR_I2S0_4W_TX_MODE_3},
    {PAD_GPIOD_00, PADTOP_BANK, REG_I2S0_4W_TX_MODE, REG_I2S0_4W_TX_MODE_MASK, BIT8, PINMUX_FOR_I2S0_4W_TX_MODE_4},
    {PAD_GPIOD_00, PADTOP_BANK, REG_PWMIN3_MODE, REG_PWMIN3_MODE_MASK, BIT9, PINMUX_FOR_PWMIN3_MODE_2},
    {PAD_GPIOD_00, PADTOP_BANK, REG_PWMIN9_MODE, REG_PWMIN9_MODE_MASK, BIT7, PINMUX_FOR_PWMIN9_MODE_2},
};
const hal_gpio_st_padmux_info uart0_rx_tbl[] = {
    {PAD_UART0_RX, PADGPIO_BANK, REG_UART0_RX_GPIO_MODE, REG_UART0_RX_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_UART0_RX, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_UART0_RX, PADTOP_BANK, REG_PM_FUART_MODE, REG_PM_FUART_MODE_MASK, BIT3 | BIT2, PINMUX_FOR_PM_FUART_MODE_3},
    {PAD_UART0_RX, PADTOP_BANK, REG_UART0_MODE, REG_UART0_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_UART0_MODE_3},
    {PAD_UART0_RX, PADTOP_BANK, REG_UART6_MODE, REG_UART6_MODE_MASK, BIT12, PINMUX_FOR_UART6_MODE_1},
    {PAD_UART0_RX, PADTOP_BANK, REG_I2S0_MCK_MODE, REG_I2S0_MCK_MODE_MASK, BIT15, PINMUX_FOR_I2S0_MCK_MODE_4},
    {PAD_UART0_RX, PADTOP_BANK, REG_SPDIF_MODE, REG_SPDIF_MODE_MASK, BIT10, PINMUX_FOR_SPDIF_MODE_2},
    {PAD_UART0_RX, PADTOP_BANK, REG_SPDIF_MODE, REG_SPDIF_MODE_MASK, BIT11 | BIT9, PINMUX_FOR_SPDIF_MODE_5},
};
const hal_gpio_st_padmux_info pm_gpio4_tbl[] = {
    {PAD_PM_GPIO4, PM_PADTOP_BANK, REG_PM_GPIO4_GPIO_MODE, REG_PM_GPIO4_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_PM_GPIO4, PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE13, REG_PM_PAD_EXT_MODE13_MASK, BIT13,
     PINMUX_FOR_PM_PAD_EXT_MODE13_1},
};
const hal_gpio_st_padmux_info pm_gpio5_tbl[] = {
    {PAD_PM_GPIO5, PM_PADTOP_BANK, REG_PM_GPIO5_GPIO_MODE, REG_PM_GPIO5_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_PM_GPIO5, PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE14, REG_PM_PAD_EXT_MODE14_MASK, BIT14,
     PINMUX_FOR_PM_PAD_EXT_MODE14_1},
};
const hal_gpio_st_padmux_info pm_pwm1_out_tbl[] = {
    {PAD_PM_PWM1_OUT, PM_PADTOP_BANK, REG_PM_PWM1_OUT_GPIO_MODE, REG_PM_PWM1_OUT_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_PM_PWM1_OUT, PM_PADTOP_BANK, REG_PM_PWM1_MODE, REG_PM_PWM1_MODE_MASK, BIT2, PINMUX_FOR_PM_PWM1_MODE_1},
    {PAD_PM_PWM1_OUT, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_PM_PWM1_OUT, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_PM_PWM1_OUT, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_PM_PWM1_OUT, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_PM_PWM1_OUT, PADTOP_BANK, REG_FUART1_MODE, REG_FUART1_MODE_MASK, BIT3, PINMUX_FOR_FUART1_MODE_1},
    {PAD_PM_PWM1_OUT, PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE6, REG_PM_PAD_EXT_MODE6_MASK, BIT6,
     PINMUX_FOR_PM_PAD_EXT_MODE6_1},
};
const hal_gpio_st_padmux_info pm_i2c_sda_tbl[] = {
    {PAD_PM_I2C_SDA, PM_PADTOP_BANK, REG_PM_I2C_SDA_GPIO_MODE, REG_PM_I2C_SDA_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_PM_I2C_SDA, PM_PADTOP_BANK, REG_PM_I2CM0_MODE, REG_PM_I2CM0_MODE_MASK, BIT0, PINMUX_FOR_PM_I2CM0_MODE_1},
    {PAD_PM_I2C_SDA, PM_PADTOP_BANK, REG_PM_PWM0_MODE, REG_PM_PWM0_MODE_MASK, BIT1, PINMUX_FOR_PM_PWM0_MODE_2},
    {PAD_PM_I2C_SDA, PM_PADTOP_BANK, REG_PM_ADC_INT_MODE, REG_PM_ADC_INT_MODE_MASK, BIT5 | BIT4,
     PINMUX_FOR_PM_ADC_INT_MODE_3},
    {PAD_PM_I2C_SDA, PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE10, REG_PM_PAD_EXT_MODE10_MASK, BIT10,
     PINMUX_FOR_PM_PAD_EXT_MODE10_1},
};
const hal_gpio_st_padmux_info pm_pwm0_out_tbl[] = {
    {PAD_PM_PWM0_OUT, PM_PADTOP_BANK, REG_PM_PWM0_OUT_GPIO_MODE, REG_PM_PWM0_OUT_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_PM_PWM0_OUT, PM_PADTOP_BANK, REG_PM_UART0_MODE, REG_PM_UART0_MODE_MASK, BIT9 | BIT8,
     PINMUX_FOR_PM_UART0_MODE_3},
    {PAD_PM_PWM0_OUT, PM_PADTOP_BANK, REG_PM_PWM0_MODE, REG_PM_PWM0_MODE_MASK, BIT0, PINMUX_FOR_PM_PWM0_MODE_1},
    {PAD_PM_PWM0_OUT, PM_PADTOP_BANK, REG_PM_ADC_INT_MODE, REG_PM_ADC_INT_MODE_MASK, BIT5,
     PINMUX_FOR_PM_ADC_INT_MODE_2},
    {PAD_PM_PWM0_OUT, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT0, PINMUX_FOR_TEST_IN_MODE_1},
    {PAD_PM_PWM0_OUT, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_PM_PWM0_OUT, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_PM_PWM0_OUT, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_OUT_MODE_3},
    {PAD_PM_PWM0_OUT, PADTOP_BANK, REG_FUART1_MODE, REG_FUART1_MODE_MASK, BIT3, PINMUX_FOR_FUART1_MODE_1},
    {PAD_PM_PWM0_OUT, PADTOP_BANK, REG_FUART1_2W_MODE, REG_FUART1_2W_MODE_MASK, BIT6, PINMUX_FOR_FUART1_2W_MODE_1},
    {PAD_PM_PWM0_OUT, PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE5, REG_PM_PAD_EXT_MODE5_MASK, BIT5,
     PINMUX_FOR_PM_PAD_EXT_MODE5_1},
};
const hal_gpio_st_padmux_info pm_i2c_scl_tbl[] = {
    {PAD_PM_I2C_SCL, PM_PADTOP_BANK, REG_PM_I2C_SCL_GPIO_MODE, REG_PM_I2C_SCL_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_PM_I2C_SCL, PM_PADTOP_BANK, REG_PM_I2CM0_MODE, REG_PM_I2CM0_MODE_MASK, BIT0, PINMUX_FOR_PM_I2CM0_MODE_1},
    {PAD_PM_I2C_SCL, PM_PADTOP_BANK, REG_PM_PWM1_MODE, REG_PM_PWM1_MODE_MASK, BIT3, PINMUX_FOR_PM_PWM1_MODE_2},
    {PAD_PM_I2C_SCL, PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE11, REG_PM_PAD_EXT_MODE11_MASK, BIT11,
     PINMUX_FOR_PM_PAD_EXT_MODE11_1},
};
const hal_gpio_st_padmux_info pm_gpio1_tbl[] = {
    {PAD_PM_GPIO1, PM_PADTOP_BANK, REG_PM_GPIO1_GPIO_MODE, REG_PM_GPIO1_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_PM_GPIO1, PM_PADTOP_BANK, REG_PMADC16_MODE, REG_PMADC16_MODE_MASK, BIT2, PINMUX_FOR_PMADC16_MODE_1},
    {PAD_PM_GPIO1, PADTOP_BANK, REG_RISCV_EJ_MODE, REG_RISCV_EJ_MODE_MASK, BIT6, PINMUX_FOR_RISCV_EJ_MODE_1},
    {PAD_PM_GPIO1, PM_PADTOP_BANK, REG_PM_UART0_MODE, REG_PM_UART0_MODE_MASK, BIT9, PINMUX_FOR_PM_UART0_MODE_2},
    {PAD_PM_GPIO1, PADTOP_BANK, REG_UART0_MODE, REG_UART0_MODE_MASK, BIT1, PINMUX_FOR_UART0_MODE_2},
    {PAD_PM_GPIO1, PADTOP_BANK, REG_FUART2_MODE, REG_FUART2_MODE_MASK, BIT6, PINMUX_FOR_FUART2_MODE_2},
    {PAD_PM_GPIO1, PADTOP_BANK, REG_FUART2_2W_MODE, REG_FUART2_2W_MODE_MASK, BIT3, PINMUX_FOR_FUART2_2W_MODE_2},
    {PAD_PM_GPIO1, PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE1, REG_PM_PAD_EXT_MODE1_MASK, BIT1,
     PINMUX_FOR_PM_PAD_EXT_MODE1_1},
};
const hal_gpio_st_padmux_info pm_gpio3_tbl[] = {
    {PAD_PM_GPIO3, PM_PADTOP_BANK, REG_PM_GPIO3_GPIO_MODE, REG_PM_GPIO3_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_PM_GPIO3, PM_PADTOP_BANK, REG_PMADC18_MODE, REG_PMADC18_MODE_MASK, BIT2, PINMUX_FOR_PMADC18_MODE_1},
    {PAD_PM_GPIO3, PADTOP_BANK, REG_RISCV_EJ_MODE, REG_RISCV_EJ_MODE_MASK, BIT6, PINMUX_FOR_RISCV_EJ_MODE_1},
    {PAD_PM_GPIO3, PADTOP_BANK, REG_FUART2_MODE, REG_FUART2_MODE_MASK, BIT6, PINMUX_FOR_FUART2_MODE_2},
    {PAD_PM_GPIO3, PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE3, REG_PM_PAD_EXT_MODE3_MASK, BIT3,
     PINMUX_FOR_PM_PAD_EXT_MODE3_1},
};
const hal_gpio_st_padmux_info pm_uart1_tx_tbl[] = {
    {PAD_PM_UART1_TX, PM_PADTOP_BANK, REG_PM_UART1_TX_GPIO_MODE, REG_PM_UART1_TX_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_PM_UART1_TX, PM_PADTOP_BANK, REG_PM_UART0_MODE, REG_PM_UART0_MODE_MASK, BIT8, PINMUX_FOR_PM_UART0_MODE_1},
    {PAD_PM_UART1_TX, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_PM_UART1_TX, PADTOP_BANK, REG_UART0_MODE, REG_UART0_MODE_MASK, BIT0, PINMUX_FOR_UART0_MODE_1},
    {PAD_PM_UART1_TX, PADTOP_BANK, REG_UART6_MODE, REG_UART6_MODE_MASK, BIT14, PINMUX_FOR_UART6_MODE_4},
    {PAD_PM_UART1_TX, PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE8, REG_PM_PAD_EXT_MODE8_MASK, BIT8,
     PINMUX_FOR_PM_PAD_EXT_MODE8_1},
    {PAD_PM_UART1_TX, PM_PADTOP_BANK, REG_PM_UART_GPIO_EN, REG_PM_UART_GPIO_EN_MASK, 0, PINMUX_FOR_PM_UART_GPIO_EN_0},
};
const hal_gpio_st_padmux_info pm_gpio2_tbl[] = {
    {PAD_PM_GPIO2, PM_PADTOP_BANK, REG_PM_GPIO2_GPIO_MODE, REG_PM_GPIO2_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_PM_GPIO2, PM_PADTOP_BANK, REG_PMADC17_MODE, REG_PMADC17_MODE_MASK, BIT2, PINMUX_FOR_PMADC17_MODE_1},
    {PAD_PM_GPIO2, PADTOP_BANK, REG_RISCV_EJ_MODE, REG_RISCV_EJ_MODE_MASK, BIT6, PINMUX_FOR_RISCV_EJ_MODE_1},
    {PAD_PM_GPIO2, PM_PADTOP_BANK, REG_PM_IR_IN_MODE, REG_PM_IR_IN_MODE_MASK, BIT0, PINMUX_FOR_PM_IR_IN_MODE_1},
    {PAD_PM_GPIO2, PADTOP_BANK, REG_FUART2_MODE, REG_FUART2_MODE_MASK, BIT6, PINMUX_FOR_FUART2_MODE_2},
    {PAD_PM_GPIO2, PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE2, REG_PM_PAD_EXT_MODE2_MASK, BIT2,
     PINMUX_FOR_PM_PAD_EXT_MODE2_1},
};
const hal_gpio_st_padmux_info pm_gpio7_tbl[] = {
    {PAD_PM_GPIO7, PM_PADTOP_BANK, REG_PM_GPIO7_GPIO_MODE, REG_PM_GPIO7_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_PM_GPIO7, PM_PADTOP_BANK, REG_PMADC21_MODE, REG_PMADC21_MODE_MASK, BIT2, PINMUX_FOR_PMADC21_MODE_1},
    {PAD_PM_GPIO7, CHIPTOP_BANK, REG_TEST_IN_MODE, REG_TEST_IN_MODE_MASK, BIT1 | BIT0, PINMUX_FOR_TEST_IN_MODE_3},
    {PAD_PM_GPIO7, PADTOP_BANK, REG_FUART1_MODE, REG_FUART1_MODE_MASK, BIT3, PINMUX_FOR_FUART1_MODE_1},
    {PAD_PM_GPIO7, PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE7, REG_PM_PAD_EXT_MODE7_MASK, BIT7,
     PINMUX_FOR_PM_PAD_EXT_MODE7_1},
};
const hal_gpio_st_padmux_info pm_gpio6_tbl[] = {
    {PAD_PM_GPIO6, PM_PADTOP_BANK, REG_PM_GPIO6_GPIO_MODE, REG_PM_GPIO6_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_PM_GPIO6, PM_PADTOP_BANK, REG_PMADC19_MODE, REG_PMADC19_MODE_MASK, BIT2, PINMUX_FOR_PMADC19_MODE_1},
    {PAD_PM_GPIO6, PM_PADTOP_BANK, REG_PM_ADC_INT_MODE, REG_PM_ADC_INT_MODE_MASK, BIT4, PINMUX_FOR_PM_ADC_INT_MODE_1},
    {PAD_PM_GPIO6, PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE4, REG_PM_PAD_EXT_MODE4_MASK, BIT4,
     PINMUX_FOR_PM_PAD_EXT_MODE4_1},
};
const hal_gpio_st_padmux_info pm_uart1_rx_tbl[] = {
    {PAD_PM_UART1_RX, PM_PADTOP_BANK, REG_PM_UART1_RX_GPIO_MODE, REG_PM_UART1_RX_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_PM_UART1_RX, PM_PADTOP_BANK, REG_PM_UART0_MODE, REG_PM_UART0_MODE_MASK, BIT8, PINMUX_FOR_PM_UART0_MODE_1},
    {PAD_PM_UART1_RX, CHIPTOP_BANK, REG_TEST_OUT_MODE, REG_TEST_OUT_MODE_MASK, BIT0, PINMUX_FOR_TEST_OUT_MODE_1},
    {PAD_PM_UART1_RX, PADTOP_BANK, REG_UART0_MODE, REG_UART0_MODE_MASK, BIT0, PINMUX_FOR_UART0_MODE_1},
    {PAD_PM_UART1_RX, PADTOP_BANK, REG_UART6_MODE, REG_UART6_MODE_MASK, BIT14, PINMUX_FOR_UART6_MODE_4},
    {PAD_PM_UART1_RX, PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE9, REG_PM_PAD_EXT_MODE9_MASK, BIT9,
     PINMUX_FOR_PM_PAD_EXT_MODE9_1},
    {PAD_PM_UART1_RX, PM_PADTOP_BANK, REG_PM_UART_GPIO_EN, REG_PM_UART_GPIO_EN_MASK, 0, PINMUX_FOR_PM_UART_GPIO_EN_0},
};
const hal_gpio_st_padmux_info pm_adc00_in_tbl[] = {
    {PAD_PM_ADC00_IN, PM_PADTOP_BANK, REG_PM_ADC00_IN_GPIO_MODE, REG_PM_ADC00_IN_GPIO_MODE_MASK, BIT3,
     PINMUX_FOR_GPIO_MODE},
    {PAD_PM_ADC00_IN, PM_PADTOP_BANK, REG_PMADC20_MODE, REG_PMADC20_MODE_MASK, BIT2, PINMUX_FOR_PMADC20_MODE_1},
    {PAD_PM_ADC00_IN, PM_PADTOP_BANK, REG_PM_UART0_MODE, REG_PM_UART0_MODE_MASK, BIT9 | BIT8,
     PINMUX_FOR_PM_UART0_MODE_3},
    {PAD_PM_ADC00_IN, PM_PADTOP_BANK, REG_PM_IR_IN_MODE, REG_PM_IR_IN_MODE_MASK, BIT1, PINMUX_FOR_PM_IR_IN_MODE_2},
    {PAD_PM_ADC00_IN, PADTOP_BANK, REG_FUART1_MODE, REG_FUART1_MODE_MASK, BIT3, PINMUX_FOR_FUART1_MODE_1},
    {PAD_PM_ADC00_IN, PADTOP_BANK, REG_FUART1_2W_MODE, REG_FUART1_2W_MODE_MASK, BIT6, PINMUX_FOR_FUART1_2W_MODE_1},
    {PAD_PM_ADC00_IN, PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE12, REG_PM_PAD_EXT_MODE12_MASK, BIT12,
     PINMUX_FOR_PM_PAD_EXT_MODE12_1},
};
const hal_gpio_st_padmux_info pm_gpio0_tbl[] = {
    {PAD_PM_GPIO0, PM_PADTOP_BANK, REG_PM_GPIO0_GPIO_MODE, REG_PM_GPIO0_GPIO_MODE_MASK, BIT3, PINMUX_FOR_GPIO_MODE},
    {PAD_PM_GPIO0, PM_PADTOP_BANK, REG_PMADC15_MODE, REG_PMADC15_MODE_MASK, BIT2, PINMUX_FOR_PMADC15_MODE_1},
    {PAD_PM_GPIO0, PADTOP_BANK, REG_RISCV_EJ_MODE, REG_RISCV_EJ_MODE_MASK, BIT6, PINMUX_FOR_RISCV_EJ_MODE_1},
    {PAD_PM_GPIO0, PM_PADTOP_BANK, REG_PM_UART0_MODE, REG_PM_UART0_MODE_MASK, BIT9, PINMUX_FOR_PM_UART0_MODE_2},
    {PAD_PM_GPIO0, PADTOP_BANK, REG_UART0_MODE, REG_UART0_MODE_MASK, BIT1, PINMUX_FOR_UART0_MODE_2},
    {PAD_PM_GPIO0, PADTOP_BANK, REG_FUART2_MODE, REG_FUART2_MODE_MASK, BIT6, PINMUX_FOR_FUART2_MODE_2},
    {PAD_PM_GPIO0, PADTOP_BANK, REG_FUART2_2W_MODE, REG_FUART2_2W_MODE_MASK, BIT3, PINMUX_FOR_FUART2_2W_MODE_2},
    {PAD_PM_GPIO0, PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE0, REG_PM_PAD_EXT_MODE0_MASK, BIT0,
     PINMUX_FOR_PM_PAD_EXT_MODE0_1},
};
const hal_gpio_st_padmux_info pm_sar_gpio0_tbl[] = {
    {PAD_PM_SAR_GPIO0, PM_SAR_BANK, REG_PM_SAR_GPIO0_GPIO_MODE, REG_PM_SAR_GPIO0_GPIO_MODE_MASK, 0,
     PINMUX_FOR_GPIO_MODE},
};
const hal_gpio_st_padmux_info pm_sar_gpio1_tbl[] = {
    {PAD_PM_SAR_GPIO1, PM_SAR_BANK, REG_PM_SAR_GPIO1_GPIO_MODE, REG_PM_SAR_GPIO1_GPIO_MODE_MASK, 0,
     PINMUX_FOR_GPIO_MODE},
};
const hal_gpio_st_padmux_info pm_sar_gpio2_tbl[] = {
    {PAD_PM_SAR_GPIO2, PM_SAR_BANK, REG_PM_SAR_GPIO2_GPIO_MODE, REG_PM_SAR_GPIO2_GPIO_MODE_MASK, 0,
     PINMUX_FOR_GPIO_MODE},
};
const hal_gpio_st_padmux_info pm_sar_gpio3_tbl[] = {
    {PAD_PM_SAR_GPIO3, PM_SAR_BANK, REG_PM_SAR_GPIO3_GPIO_MODE, REG_PM_SAR_GPIO3_GPIO_MODE_MASK, 0,
     PINMUX_FOR_GPIO_MODE},
};
const hal_gpio_st_padmux_info pm_sar_gpio4_tbl[] = {
    {PAD_PM_SAR_GPIO4, PM_SAR_BANK, REG_PM_SAR_GPIO4_GPIO_MODE, REG_PM_SAR_GPIO4_GPIO_MODE_MASK, 0,
     PINMUX_FOR_GPIO_MODE},
};

const hal_gpio_st_padmux_en m_hal_gpio_st_padmux_entry[] = {
    {(sizeof(uart0_tx_tbl) / sizeof(hal_gpio_st_padmux_info)), uart0_tx_tbl},
    {(sizeof(pwm_out00_tbl) / sizeof(hal_gpio_st_padmux_info)), pwm_out00_tbl},
    {(sizeof(pwm_out01_tbl) / sizeof(hal_gpio_st_padmux_info)), pwm_out01_tbl},
    {(sizeof(spi_ck_tbl) / sizeof(hal_gpio_st_padmux_info)), spi_ck_tbl},
    {(sizeof(spi_hld_tbl) / sizeof(hal_gpio_st_padmux_info)), spi_hld_tbl},
    {(sizeof(spi_cz_tbl) / sizeof(hal_gpio_st_padmux_info)), spi_cz_tbl},
    {(sizeof(spi_wpz_tbl) / sizeof(hal_gpio_st_padmux_info)), spi_wpz_tbl},
    {(sizeof(spi_di_tbl) / sizeof(hal_gpio_st_padmux_info)), spi_di_tbl},
    {(sizeof(spi_do_tbl) / sizeof(hal_gpio_st_padmux_info)), spi_do_tbl},
    {(sizeof(gpioe_00_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_00_tbl},
    {(sizeof(gpioe_01_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_01_tbl},
    {(sizeof(gpioe_02_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_02_tbl},
    {(sizeof(gpioe_03_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_03_tbl},
    {(sizeof(gpioe_04_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_04_tbl},
    {(sizeof(gpioe_05_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_05_tbl},
    {(sizeof(gpioe_06_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_06_tbl},
    {(sizeof(gpioe_07_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_07_tbl},
    {(sizeof(gpioe_08_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_08_tbl},
    {(sizeof(gpioe_09_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_09_tbl},
    {(sizeof(gpioe_10_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_10_tbl},
    {(sizeof(gpioe_11_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_11_tbl},
    {(sizeof(gpioe_12_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_12_tbl},
    {(sizeof(gpioe_13_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_13_tbl},
    {(sizeof(gpioe_14_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_14_tbl},
    {(sizeof(gpioe_15_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_15_tbl},
    {(sizeof(gpioe_16_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_16_tbl},
    {(sizeof(gpioe_17_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_17_tbl},
    {(sizeof(gpioe_18_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_18_tbl},
    {(sizeof(gpioe_19_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_19_tbl},
    {(sizeof(gpioe_20_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_20_tbl},
    {(sizeof(gpioe_21_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_21_tbl},
    {(sizeof(gpioe_22_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_22_tbl},
    {(sizeof(gpioe_23_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_23_tbl},
    {(sizeof(gpioe_24_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_24_tbl},
    {(sizeof(gpioe_25_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_25_tbl},
    {(sizeof(gpioe_26_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_26_tbl},
    {(sizeof(gpioe_27_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_27_tbl},
    {(sizeof(gpioe_28_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioe_28_tbl},
    {(sizeof(gpioa_00_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_00_tbl},
    {(sizeof(gpioa_01_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_01_tbl},
    {(sizeof(gpioa_02_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_02_tbl},
    {(sizeof(gpioa_03_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_03_tbl},
    {(sizeof(gpioa_04_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_04_tbl},
    {(sizeof(gpioa_05_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_05_tbl},
    {(sizeof(gpioa_06_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_06_tbl},
    {(sizeof(gpioa_07_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_07_tbl},
    {(sizeof(gpioa_08_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_08_tbl},
    {(sizeof(gpioa_09_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_09_tbl},
    {(sizeof(gpioa_10_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_10_tbl},
    {(sizeof(gpioa_11_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_11_tbl},
    {(sizeof(emmc_rst_tbl) / sizeof(hal_gpio_st_padmux_info)), emmc_rst_tbl},
    {(sizeof(emmc_clk_tbl) / sizeof(hal_gpio_st_padmux_info)), emmc_clk_tbl},
    {(sizeof(emmc_cmd_tbl) / sizeof(hal_gpio_st_padmux_info)), emmc_cmd_tbl},
    {(sizeof(emmc_ds_tbl) / sizeof(hal_gpio_st_padmux_info)), emmc_ds_tbl},
    {(sizeof(emmc_d3_tbl) / sizeof(hal_gpio_st_padmux_info)), emmc_d3_tbl},
    {(sizeof(emmc_d4_tbl) / sizeof(hal_gpio_st_padmux_info)), emmc_d4_tbl},
    {(sizeof(emmc_d0_tbl) / sizeof(hal_gpio_st_padmux_info)), emmc_d0_tbl},
    {(sizeof(emmc_d5_tbl) / sizeof(hal_gpio_st_padmux_info)), emmc_d5_tbl},
    {(sizeof(emmc_d1_tbl) / sizeof(hal_gpio_st_padmux_info)), emmc_d1_tbl},
    {(sizeof(emmc_d6_tbl) / sizeof(hal_gpio_st_padmux_info)), emmc_d6_tbl},
    {(sizeof(emmc_d2_tbl) / sizeof(hal_gpio_st_padmux_info)), emmc_d2_tbl},
    {(sizeof(emmc_d7_tbl) / sizeof(hal_gpio_st_padmux_info)), emmc_d7_tbl},
    {(sizeof(gpioa_12_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_12_tbl},
    {(sizeof(gpioa_13_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_13_tbl},
    {(sizeof(gpioa_14_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_14_tbl},
    {(sizeof(gpioa_15_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_15_tbl},
    {(sizeof(gpioa_16_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_16_tbl},
    {(sizeof(gpioa_17_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_17_tbl},
    {(sizeof(gpioa_18_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_18_tbl},
    {(sizeof(gpioa_19_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioa_19_tbl},
    {(sizeof(gpiob_00_tbl) / sizeof(hal_gpio_st_padmux_info)), gpiob_00_tbl},
    {(sizeof(gpiob_01_tbl) / sizeof(hal_gpio_st_padmux_info)), gpiob_01_tbl},
    {(sizeof(gpiob_02_tbl) / sizeof(hal_gpio_st_padmux_info)), gpiob_02_tbl},
    {(sizeof(gpiob_03_tbl) / sizeof(hal_gpio_st_padmux_info)), gpiob_03_tbl},
    {(sizeof(gpiob_04_tbl) / sizeof(hal_gpio_st_padmux_info)), gpiob_04_tbl},
    {(sizeof(gpiob_05_tbl) / sizeof(hal_gpio_st_padmux_info)), gpiob_05_tbl},
    {(sizeof(gpiob_06_tbl) / sizeof(hal_gpio_st_padmux_info)), gpiob_06_tbl},
    {(sizeof(gpiob_07_tbl) / sizeof(hal_gpio_st_padmux_info)), gpiob_07_tbl},
    {(sizeof(gpiob_08_tbl) / sizeof(hal_gpio_st_padmux_info)), gpiob_08_tbl},
    {(sizeof(outp_rx0_ch0_tbl) / sizeof(hal_gpio_st_padmux_info)), outp_rx0_ch0_tbl},
    {(sizeof(outn_rx0_ch0_tbl) / sizeof(hal_gpio_st_padmux_info)), outn_rx0_ch0_tbl},
    {(sizeof(outp_rx0_ch1_tbl) / sizeof(hal_gpio_st_padmux_info)), outp_rx0_ch1_tbl},
    {(sizeof(outn_rx0_ch1_tbl) / sizeof(hal_gpio_st_padmux_info)), outn_rx0_ch1_tbl},
    {(sizeof(outp_rx0_ch2_tbl) / sizeof(hal_gpio_st_padmux_info)), outp_rx0_ch2_tbl},
    {(sizeof(outn_rx0_ch2_tbl) / sizeof(hal_gpio_st_padmux_info)), outn_rx0_ch2_tbl},
    {(sizeof(outp_rx0_ch3_tbl) / sizeof(hal_gpio_st_padmux_info)), outp_rx0_ch3_tbl},
    {(sizeof(outn_rx0_ch3_tbl) / sizeof(hal_gpio_st_padmux_info)), outn_rx0_ch3_tbl},
    {(sizeof(gpioc_00_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioc_00_tbl},
    {(sizeof(gpioc_01_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioc_01_tbl},
    {(sizeof(gpioc_02_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioc_02_tbl},
    {(sizeof(gpioc_03_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioc_03_tbl},
    {(sizeof(gpioc_04_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioc_04_tbl},
    {(sizeof(gpioc_05_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioc_05_tbl},
    {(sizeof(gpioc_06_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioc_06_tbl},
    {(sizeof(gpioc_07_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioc_07_tbl},
    {(sizeof(gpioc_08_tbl) / sizeof(hal_gpio_st_padmux_info)), gpioc_08_tbl},
    {(sizeof(outp_ch0_tbl) / sizeof(hal_gpio_st_padmux_info)), outp_ch0_tbl},
    {(sizeof(outn_ch0_tbl) / sizeof(hal_gpio_st_padmux_info)), outn_ch0_tbl},
    {(sizeof(outp_ch1_tbl) / sizeof(hal_gpio_st_padmux_info)), outp_ch1_tbl},
    {(sizeof(outn_ch1_tbl) / sizeof(hal_gpio_st_padmux_info)), outn_ch1_tbl},
    {(sizeof(outp_ch2_tbl) / sizeof(hal_gpio_st_padmux_info)), outp_ch2_tbl},
    {(sizeof(outn_ch2_tbl) / sizeof(hal_gpio_st_padmux_info)), outn_ch2_tbl},
    {(sizeof(outp_ch3_tbl) / sizeof(hal_gpio_st_padmux_info)), outp_ch3_tbl},
    {(sizeof(outn_ch3_tbl) / sizeof(hal_gpio_st_padmux_info)), outn_ch3_tbl},
    {(sizeof(outp_ch4_tbl) / sizeof(hal_gpio_st_padmux_info)), outp_ch4_tbl},
    {(sizeof(outn_ch4_tbl) / sizeof(hal_gpio_st_padmux_info)), outn_ch4_tbl},
    {(sizeof(sar_adc0_00_tbl) / sizeof(hal_gpio_st_padmux_info)), sar_adc0_00_tbl},
    {(sizeof(sar_adc0_01_tbl) / sizeof(hal_gpio_st_padmux_info)), sar_adc0_01_tbl},
    {(sizeof(sar_adc0_02_tbl) / sizeof(hal_gpio_st_padmux_info)), sar_adc0_02_tbl},
    {(sizeof(sar_adc0_03_tbl) / sizeof(hal_gpio_st_padmux_info)), sar_adc0_03_tbl},
    {(sizeof(sar_adc0_04_tbl) / sizeof(hal_gpio_st_padmux_info)), sar_adc0_04_tbl},
    {(sizeof(sar_adc0_05_tbl) / sizeof(hal_gpio_st_padmux_info)), sar_adc0_05_tbl},
    {(sizeof(sar_adc0_06_tbl) / sizeof(hal_gpio_st_padmux_info)), sar_adc0_06_tbl},
    {(sizeof(sar_adc0_07_tbl) / sizeof(hal_gpio_st_padmux_info)), sar_adc0_07_tbl},
    {(sizeof(sar_adc0_08_tbl) / sizeof(hal_gpio_st_padmux_info)), sar_adc0_08_tbl},
    {(sizeof(sar_adc0_09_tbl) / sizeof(hal_gpio_st_padmux_info)), sar_adc0_09_tbl},
    {(sizeof(sar_adc0_10_tbl) / sizeof(hal_gpio_st_padmux_info)), sar_adc0_10_tbl},
    {(sizeof(sar_adc0_11_tbl) / sizeof(hal_gpio_st_padmux_info)), sar_adc0_11_tbl},
    {(sizeof(sar_adc0_12_tbl) / sizeof(hal_gpio_st_padmux_info)), sar_adc0_12_tbl},
    {(sizeof(sar_adc0_13_tbl) / sizeof(hal_gpio_st_padmux_info)), sar_adc0_13_tbl},
    {(sizeof(sar_adc0_14_tbl) / sizeof(hal_gpio_st_padmux_info)), sar_adc0_14_tbl},
    {(sizeof(pwm_adc01_tbl) / sizeof(hal_gpio_st_padmux_info)), pwm_adc01_tbl},
    {(sizeof(pwm_adc00_tbl) / sizeof(hal_gpio_st_padmux_info)), pwm_adc00_tbl},
    {(sizeof(gpiod_01_tbl) / sizeof(hal_gpio_st_padmux_info)), gpiod_01_tbl},
    {(sizeof(gpiod_02_tbl) / sizeof(hal_gpio_st_padmux_info)), gpiod_02_tbl},
    {(sizeof(gpiod_03_tbl) / sizeof(hal_gpio_st_padmux_info)), gpiod_03_tbl},
    {(sizeof(gpiod_00_tbl) / sizeof(hal_gpio_st_padmux_info)), gpiod_00_tbl},
    {(sizeof(uart0_rx_tbl) / sizeof(hal_gpio_st_padmux_info)), uart0_rx_tbl},
    {(sizeof(pm_gpio4_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_gpio4_tbl},
    {(sizeof(pm_gpio5_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_gpio5_tbl},
    {(sizeof(pm_pwm1_out_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_pwm1_out_tbl},
    {(sizeof(pm_i2c_sda_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_i2c_sda_tbl},
    {(sizeof(pm_pwm0_out_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_pwm0_out_tbl},
    {(sizeof(pm_i2c_scl_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_i2c_scl_tbl},
    {(sizeof(pm_gpio1_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_gpio1_tbl},
    {(sizeof(pm_gpio3_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_gpio3_tbl},
    {(sizeof(pm_uart1_tx_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_uart1_tx_tbl},
    {(sizeof(pm_gpio2_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_gpio2_tbl},
    {(sizeof(pm_gpio7_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_gpio7_tbl},
    {(sizeof(pm_gpio6_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_gpio6_tbl},
    {(sizeof(pm_uart1_rx_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_uart1_rx_tbl},
    {(sizeof(pm_adc00_in_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_adc00_in_tbl},
    {(sizeof(pm_gpio0_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_gpio0_tbl},
    {(sizeof(pm_sar_gpio0_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_sar_gpio0_tbl},
    {(sizeof(pm_sar_gpio1_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_sar_gpio1_tbl},
    {(sizeof(pm_sar_gpio2_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_sar_gpio2_tbl},
    {(sizeof(pm_sar_gpio3_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_sar_gpio3_tbl},
    {(sizeof(pm_sar_gpio4_tbl) / sizeof(hal_gpio_st_padmux_info)), pm_sar_gpio4_tbl},
};
u32 hal_gpio_st_padmux_size = sizeof(m_hal_gpio_st_padmux_entry) / sizeof(m_hal_gpio_st_padmux_entry[0]);

const hal_gpio_st_padmode_info m_hal_gpio_st_padmode_info_tbl[] = {
    {"GPIO_MODE", 0, 0, 0},
    {"QSPI_MODE_0", _RIUA_16BIT(PADTOP_BANK, REG_QSPI_MODE), REG_QSPI_MODE_MASK, 0},
    {"RISCV_EJ_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_RISCV_EJ_MODE), REG_RISCV_EJ_MODE_MASK, BIT6},
    {"PM_UART0_MODE_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_UART0_MODE), REG_PM_UART0_MODE_MASK, BIT8},
    {"PM_UART0_MODE_2", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_UART0_MODE), REG_PM_UART0_MODE_MASK, BIT9},
    {"PM_UART0_MODE_3", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_UART0_MODE), REG_PM_UART0_MODE_MASK, BIT9 | BIT8},
    {"PM_IR_IN_MODE_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_IR_IN_MODE), REG_PM_IR_IN_MODE_MASK, BIT0},
    {"PM_IR_IN_MODE_2", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_IR_IN_MODE), REG_PM_IR_IN_MODE_MASK, BIT1},
    {"PM_I2CM0_MODE_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_I2CM0_MODE), REG_PM_I2CM0_MODE_MASK, BIT0},
    {"PM_PWM0_MODE_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PWM0_MODE), REG_PM_PWM0_MODE_MASK, BIT0},
    {"PM_PWM0_MODE_2", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PWM0_MODE), REG_PM_PWM0_MODE_MASK, BIT1},
    {"PM_PWM1_MODE_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PWM1_MODE), REG_PM_PWM1_MODE_MASK, BIT2},
    {"PM_PWM1_MODE_2", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PWM1_MODE), REG_PM_PWM1_MODE_MASK, BIT3},
    {"PM_ADC_INT_MODE_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_ADC_INT_MODE), REG_PM_ADC_INT_MODE_MASK, BIT4},
    {"PM_ADC_INT_MODE_2", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_ADC_INT_MODE), REG_PM_ADC_INT_MODE_MASK, BIT5},
    {"PM_ADC_INT_MODE_3", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_ADC_INT_MODE), REG_PM_ADC_INT_MODE_MASK, BIT5 | BIT4},
    {"ETH_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_ETH_MODE), REG_ETH_MODE_MASK, BIT0},
    {"ETH_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_ETH_MODE), REG_ETH_MODE_MASK, BIT1},
    {"ETH_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_ETH_MODE), REG_ETH_MODE_MASK, BIT1 | BIT0},
    {"ETH_LED_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_ETH_LED_MODE), REG_ETH_LED_MODE_MASK, BIT8},
    {"QSPI1_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_QSPI1_MODE), REG_QSPI1_MODE_MASK, BIT1},
    {"QSPI1_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_QSPI1_MODE), REG_QSPI1_MODE_MASK, BIT2},
    {"QSPI1CSZ2_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_QSPI1CSZ2_MODE), REG_QSPI1CSZ2_MODE_MASK, BIT1},
    {"QSPI1CSZ2_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_QSPI1CSZ2_MODE), REG_QSPI1CSZ2_MODE_MASK, BIT2},
    {"ETH1_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_ETH1_MODE), REG_ETH1_MODE_MASK, BIT4},
    {"ETH1_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_ETH1_MODE), REG_ETH1_MODE_MASK, BIT5},
    {"TEST_IN_MODE_1", _RIUA_16BIT(CHIPTOP_BANK, REG_TEST_IN_MODE), REG_TEST_IN_MODE_MASK, BIT0},
    {"TEST_IN_MODE_2", _RIUA_16BIT(CHIPTOP_BANK, REG_TEST_IN_MODE), REG_TEST_IN_MODE_MASK, BIT1},
    {"TEST_IN_MODE_3", _RIUA_16BIT(CHIPTOP_BANK, REG_TEST_IN_MODE), REG_TEST_IN_MODE_MASK, BIT1 | BIT0},
    {"TEST_OUT_MODE_1", _RIUA_16BIT(CHIPTOP_BANK, REG_TEST_OUT_MODE), REG_TEST_OUT_MODE_MASK, BIT0},
    {"TEST_OUT_MODE_2", _RIUA_16BIT(CHIPTOP_BANK, REG_TEST_OUT_MODE), REG_TEST_OUT_MODE_MASK, BIT1},
    {"TEST_OUT_MODE_3", _RIUA_16BIT(CHIPTOP_BANK, REG_TEST_OUT_MODE), REG_TEST_OUT_MODE_MASK, BIT1 | BIT0},
    {"EJ_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_EJ_MODE), REG_EJ_MODE_MASK, BIT7},
    {"EJ_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_EJ_MODE), REG_EJ_MODE_MASK, BIT8},
    {"EJ_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_EJ_MODE), REG_EJ_MODE_MASK, BIT8 | BIT7},
    {"RISCV_EJ_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_RISCV_EJ_MODE), REG_RISCV_EJ_MODE_MASK, BIT7},
    {"PM_FUART_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PM_FUART_MODE), REG_PM_FUART_MODE_MASK, BIT3 | BIT2},
    {"FUART_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_FUART_MODE), REG_FUART_MODE_MASK, BIT8},
    {"FUART_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_FUART_MODE), REG_FUART_MODE_MASK, BIT9},
    {"FUART_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_FUART_MODE), REG_FUART_MODE_MASK, BIT9 | BIT8},
    {"FUART_2W_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_FUART_2W_MODE), REG_FUART_2W_MODE_MASK, BIT12},
    {"FUART_2W_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_FUART_2W_MODE), REG_FUART_2W_MODE_MASK, BIT13},
    {"FUART_2W_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_FUART_2W_MODE), REG_FUART_2W_MODE_MASK, BIT13 | BIT12},
    {"UART0_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_UART0_MODE), REG_UART0_MODE_MASK, BIT0},
    {"UART0_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_UART0_MODE), REG_UART0_MODE_MASK, BIT1},
    {"UART0_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_UART0_MODE), REG_UART0_MODE_MASK, BIT1 | BIT0},
    {"FUART1_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_FUART1_MODE), REG_FUART1_MODE_MASK, BIT3},
    {"FUART1_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_FUART1_MODE), REG_FUART1_MODE_MASK, BIT4},
    {"FUART1_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_FUART1_MODE), REG_FUART1_MODE_MASK, BIT4 | BIT3},
    {"FUART1_2W_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_FUART1_2W_MODE), REG_FUART1_2W_MODE_MASK, BIT6},
    {"FUART1_2W_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_FUART1_2W_MODE), REG_FUART1_2W_MODE_MASK, BIT7},
    {"FUART1_2W_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_FUART1_2W_MODE), REG_FUART1_2W_MODE_MASK, BIT7 | BIT6},
    {"FUART2_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_FUART2_MODE), REG_FUART2_MODE_MASK, BIT5},
    {"FUART2_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_FUART2_MODE), REG_FUART2_MODE_MASK, BIT6},
    {"FUART2_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_FUART2_MODE), REG_FUART2_MODE_MASK, BIT6 | BIT5},
    {"FUART2_2W_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_FUART2_2W_MODE), REG_FUART2_2W_MODE_MASK, BIT2},
    {"FUART2_2W_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_FUART2_2W_MODE), REG_FUART2_2W_MODE_MASK, BIT3},
    {"FUART2_2W_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_FUART2_2W_MODE), REG_FUART2_2W_MODE_MASK, BIT3 | BIT2},
    {"FUART3_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_FUART3_MODE), REG_FUART3_MODE_MASK, BIT2},
    {"FUART3_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_FUART3_MODE), REG_FUART3_MODE_MASK, BIT3},
    {"FUART3_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_FUART3_MODE), REG_FUART3_MODE_MASK, BIT3 | BIT2},
    {"FUART3_2W_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_FUART3_2W_MODE), REG_FUART3_2W_MODE_MASK, BIT14},
    {"FUART3_2W_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_FUART3_2W_MODE), REG_FUART3_2W_MODE_MASK, BIT15},
    {"FUART3_2W_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_FUART3_2W_MODE), REG_FUART3_2W_MODE_MASK, BIT15 | BIT14},
    {"UART4_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_UART4_MODE), REG_UART4_MODE_MASK, BIT0},
    {"UART4_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_UART4_MODE), REG_UART4_MODE_MASK, BIT1},
    {"UART4_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_UART4_MODE), REG_UART4_MODE_MASK, BIT1 | BIT0},
    {"UART4_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_UART4_MODE), REG_UART4_MODE_MASK, BIT2},
    {"UART5_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_UART5_MODE), REG_UART5_MODE_MASK, BIT4},
    {"UART5_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_UART5_MODE), REG_UART5_MODE_MASK, BIT5},
    {"UART5_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_UART5_MODE), REG_UART5_MODE_MASK, BIT5 | BIT4},
    {"UART5_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_UART5_MODE), REG_UART5_MODE_MASK, BIT6},
    {"UART5_MODE_5", _RIUA_16BIT(PADTOP_BANK, REG_UART5_MODE), REG_UART5_MODE_MASK, BIT6 | BIT4},
    {"UART6_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_UART6_MODE), REG_UART6_MODE_MASK, BIT12},
    {"UART6_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_UART6_MODE), REG_UART6_MODE_MASK, BIT13},
    {"UART6_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_UART6_MODE), REG_UART6_MODE_MASK, BIT13 | BIT12},
    {"UART6_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_UART6_MODE), REG_UART6_MODE_MASK, BIT14},
    {"UART7_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_UART7_MODE), REG_UART7_MODE_MASK, BIT2},
    {"UART7_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_UART7_MODE), REG_UART7_MODE_MASK, BIT3},
    {"UART7_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_UART7_MODE), REG_UART7_MODE_MASK, BIT3 | BIT2},
    {"UART8_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_UART8_MODE), REG_UART8_MODE_MASK, BIT5},
    {"UART8_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_UART8_MODE), REG_UART8_MODE_MASK, BIT6},
    {"UART8_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_UART8_MODE), REG_UART8_MODE_MASK, BIT6 | BIT5},
    {"I2C0_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2C0_MODE), REG_I2C0_MODE_MASK, BIT0},
    {"I2C0_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2C0_MODE), REG_I2C0_MODE_MASK, BIT1},
    {"I2C0_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_I2C0_MODE), REG_I2C0_MODE_MASK, BIT1 | BIT0},
    {"I2C0_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_I2C0_MODE), REG_I2C0_MODE_MASK, BIT2},
    {"I2C0_MODE_5", _RIUA_16BIT(PADTOP_BANK, REG_I2C0_MODE), REG_I2C0_MODE_MASK, BIT2 | BIT0},
    {"I2C1_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2C1_MODE), REG_I2C1_MODE_MASK, BIT0},
    {"I2C1_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2C1_MODE), REG_I2C1_MODE_MASK, BIT1},
    {"I2C1_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_I2C1_MODE), REG_I2C1_MODE_MASK, BIT1 | BIT0},
    {"I2C1_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_I2C1_MODE), REG_I2C1_MODE_MASK, BIT2},
    {"I2C1_1TO2_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2C1_1TO2_MODE), REG_I2C1_1TO2_MODE_MASK, BIT7},
    {"I2C2_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2C2_MODE), REG_I2C2_MODE_MASK, BIT8},
    {"I2C2_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2C2_MODE), REG_I2C2_MODE_MASK, BIT9},
    {"I2C2_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_I2C2_MODE), REG_I2C2_MODE_MASK, BIT9 | BIT8},
    {"I2C3_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2C3_MODE), REG_I2C3_MODE_MASK, BIT0},
    {"I2C3_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2C3_MODE), REG_I2C3_MODE_MASK, BIT1},
    {"I2C3_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_I2C3_MODE), REG_I2C3_MODE_MASK, BIT1 | BIT0},
    {"I2C3_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_I2C3_MODE), REG_I2C3_MODE_MASK, BIT2},
    {"I2C4_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2C4_MODE), REG_I2C4_MODE_MASK, BIT12},
    {"I2C4_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2C4_MODE), REG_I2C4_MODE_MASK, BIT13},
    {"I2C4_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_I2C4_MODE), REG_I2C4_MODE_MASK, BIT13 | BIT12},
    {"MSPI0_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_MSPI0_MODE), REG_MSPI0_MODE_MASK, BIT4},
    {"MSPI0_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_MSPI0_MODE), REG_MSPI0_MODE_MASK, BIT5},
    {"MSPI0_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_MSPI0_MODE), REG_MSPI0_MODE_MASK, BIT5 | BIT4},
    {"MSPI0_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_MSPI0_MODE), REG_MSPI0_MODE_MASK, BIT6},
    {"MSPI0_CZ1_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_MSPI0_CZ1_MODE), REG_MSPI0_CZ1_MODE_MASK, BIT0},
    {"MSPI0_CZ1_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_MSPI0_CZ1_MODE), REG_MSPI0_CZ1_MODE_MASK, BIT1},
    {"MSPI0_CZ1_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_MSPI0_CZ1_MODE), REG_MSPI0_CZ1_MODE_MASK, BIT1 | BIT0},
    {"MSPI1_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_MSPI1_MODE), REG_MSPI1_MODE_MASK, BIT4},
    {"MSPI1_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_MSPI1_MODE), REG_MSPI1_MODE_MASK, BIT5},
    {"MSPI1_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_MSPI1_MODE), REG_MSPI1_MODE_MASK, BIT5 | BIT4},
    {"MSPI1_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_MSPI1_MODE), REG_MSPI1_MODE_MASK, BIT6},
    {"MSPI1_MODE_5", _RIUA_16BIT(PADTOP_BANK, REG_MSPI1_MODE), REG_MSPI1_MODE_MASK, BIT6 | BIT4},
    {"MSPI1_CZ1_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_MSPI1_CZ1_MODE), REG_MSPI1_CZ1_MODE_MASK, BIT2},
    {"MSPI1_CZ1_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_MSPI1_CZ1_MODE), REG_MSPI1_CZ1_MODE_MASK, BIT3},
    {"MSPI1_CZ1_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_MSPI1_CZ1_MODE), REG_MSPI1_CZ1_MODE_MASK, BIT3 | BIT2},
    {"EMMC8B_BOOT_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_EMMC8B_BOOT_MODE), REG_EMMC8B_BOOT_MODE_MASK, BIT14},
    {"EMMC4B_BOOT_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_EMMC4B_BOOT_MODE), REG_EMMC4B_BOOT_MODE_MASK, BIT12},
    {"FCIE_SD_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_FCIE_SD_MODE), REG_FCIE_SD_MODE_MASK, BIT7},
    {"SD_BOOT_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_SD_BOOT_MODE), REG_SD_BOOT_MODE_MASK, BIT15},
    {"SDIO_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_SDIO_MODE), REG_SDIO_MODE_MASK, BIT10},
    {"SDIO_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_SDIO_MODE), REG_SDIO_MODE_MASK, BIT11},
    {"SDIO_RSTN_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_SDIO_RSTN_MODE), REG_SDIO_RSTN_MODE_MASK, BIT14},
    {"SDIO_RSTN_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_SDIO_RSTN_MODE), REG_SDIO_RSTN_MODE_MASK, BIT15},
    {"SDIO_CDZ_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_SDIO_CDZ_MODE), REG_SDIO_CDZ_MODE_MASK, BIT11},
    {"SDIO_CDZ_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_SDIO_CDZ_MODE), REG_SDIO_CDZ_MODE_MASK, BIT12},
    {"I2S0_MCK_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_MCK_MODE), REG_I2S0_MCK_MODE_MASK, BIT13},
    {"I2S0_MCK_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_MCK_MODE), REG_I2S0_MCK_MODE_MASK, BIT14},
    {"I2S0_MCK_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_MCK_MODE), REG_I2S0_MCK_MODE_MASK, BIT14 | BIT13},
    {"I2S0_MCK_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_MCK_MODE), REG_I2S0_MCK_MODE_MASK, BIT15},
    {"I2S0_RX_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_RX_MODE), REG_I2S0_RX_MODE_MASK, BIT8},
    {"I2S0_RX_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_RX_MODE), REG_I2S0_RX_MODE_MASK, BIT9},
    {"I2S0_RX_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_RX_MODE), REG_I2S0_RX_MODE_MASK, BIT9 | BIT8},
    {"I2S0_TX_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_TX_MODE), REG_I2S0_TX_MODE_MASK, BIT12},
    {"I2S0_TX_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_TX_MODE), REG_I2S0_TX_MODE_MASK, BIT13},
    {"I2S0_TX_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_TX_MODE), REG_I2S0_TX_MODE_MASK, BIT13 | BIT12},
    {"I2S0_RXTX_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_RXTX_MODE), REG_I2S0_RXTX_MODE_MASK, BIT0},
    {"I2S0_RXTX_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_RXTX_MODE), REG_I2S0_RXTX_MODE_MASK, BIT1},
    {"I2S0_RXTX_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_RXTX_MODE), REG_I2S0_RXTX_MODE_MASK, BIT1 | BIT0},
    {"I2S0_4W_TX_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_4W_TX_MODE), REG_I2S0_4W_TX_MODE_MASK, BIT6},
    {"I2S0_4W_TX_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_4W_TX_MODE), REG_I2S0_4W_TX_MODE_MASK, BIT7},
    {"I2S0_4W_TX_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_4W_TX_MODE), REG_I2S0_4W_TX_MODE_MASK, BIT7 | BIT6},
    {"I2S0_4W_TX_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_4W_TX_MODE), REG_I2S0_4W_TX_MODE_MASK, BIT8},
    {"I2S0_4W_TX_MODE_5", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_4W_TX_MODE), REG_I2S0_4W_TX_MODE_MASK, BIT8 | BIT6},
    {"I2S0_4W_TX_MODE_6", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_4W_TX_MODE), REG_I2S0_4W_TX_MODE_MASK, BIT8 | BIT7},
    {"I2S0_4W_TX_MODE_7", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_4W_TX_MODE), REG_I2S0_4W_TX_MODE_MASK, BIT8 | BIT7 | BIT6},
    {"I2S0_6W_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_6W_MODE), REG_I2S0_6W_MODE_MASK, BIT2},
    {"I2S0_6W_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2S0_6W_MODE), REG_I2S0_6W_MODE_MASK, BIT3},
    {"I2S1_MCK_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2S1_MCK_MODE), REG_I2S1_MCK_MODE_MASK, BIT2},
    {"I2S1_MCK_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2S1_MCK_MODE), REG_I2S1_MCK_MODE_MASK, BIT3},
    {"I2S1_MCK_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_I2S1_MCK_MODE), REG_I2S1_MCK_MODE_MASK, BIT3 | BIT2},
    {"I2S1_RX_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2S1_RX_MODE), REG_I2S1_RX_MODE_MASK, BIT14},
    {"I2S1_RX_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2S1_RX_MODE), REG_I2S1_RX_MODE_MASK, BIT15},
    {"I2S1_RX_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_I2S1_RX_MODE), REG_I2S1_RX_MODE_MASK, BIT15 | BIT14},
    {"I2S1_TX_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2S1_TX_MODE), REG_I2S1_TX_MODE_MASK, BIT2},
    {"I2S1_TX_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2S1_TX_MODE), REG_I2S1_TX_MODE_MASK, BIT3},
    {"I2S1_TX_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_I2S1_TX_MODE), REG_I2S1_TX_MODE_MASK, BIT3 | BIT2},
    {"I2S1_RXTX_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2S1_RXTX_MODE), REG_I2S1_RXTX_MODE_MASK, BIT4},
    {"I2S1_RXTX_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2S1_RXTX_MODE), REG_I2S1_RXTX_MODE_MASK, BIT5},
    {"I2S1_RXTX_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_I2S1_RXTX_MODE), REG_I2S1_RXTX_MODE_MASK, BIT5 | BIT4},
    {"I2S2_MCK_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2S2_MCK_MODE), REG_I2S2_MCK_MODE_MASK, BIT10},
    {"I2S2_MCK_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2S2_MCK_MODE), REG_I2S2_MCK_MODE_MASK, BIT11},
    {"I2S2_RX_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2S2_RX_MODE), REG_I2S2_RX_MODE_MASK, BIT10},
    {"I2S2_RX_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2S2_RX_MODE), REG_I2S2_RX_MODE_MASK, BIT11},
    {"I2S2_TX_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2S2_TX_MODE), REG_I2S2_TX_MODE_MASK, BIT12},
    {"I2S2_TX_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2S2_TX_MODE), REG_I2S2_TX_MODE_MASK, BIT13},
    {"I2S2_RXTX_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_I2S2_RXTX_MODE), REG_I2S2_RXTX_MODE_MASK, BIT11},
    {"I2S2_RXTX_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_I2S2_RXTX_MODE), REG_I2S2_RXTX_MODE_MASK, BIT12},
    {"DMIC_8CH_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_DMIC_8CH_MODE), REG_DMIC_8CH_MODE_MASK, BIT0},
    {"DMIC_8CH_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_DMIC_8CH_MODE), REG_DMIC_8CH_MODE_MASK, BIT1},
    {"DMIC_8CH_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_DMIC_8CH_MODE), REG_DMIC_8CH_MODE_MASK, BIT1 | BIT0},
    {"DMIC_8CH_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_DMIC_8CH_MODE), REG_DMIC_8CH_MODE_MASK, BIT2},
    {"DMIC_6CH_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_DMIC_6CH_MODE), REG_DMIC_6CH_MODE_MASK, BIT3},
    {"DMIC_6CH_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_DMIC_6CH_MODE), REG_DMIC_6CH_MODE_MASK, BIT4},
    {"DMIC_6CH_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_DMIC_6CH_MODE), REG_DMIC_6CH_MODE_MASK, BIT4 | BIT3},
    {"DMIC_6CH_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_DMIC_6CH_MODE), REG_DMIC_6CH_MODE_MASK, BIT5},
    {"DMIC_4CH_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_DMIC_4CH_MODE), REG_DMIC_4CH_MODE_MASK, BIT0},
    {"DMIC_4CH_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_DMIC_4CH_MODE), REG_DMIC_4CH_MODE_MASK, BIT1},
    {"DMIC_4CH_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_DMIC_4CH_MODE), REG_DMIC_4CH_MODE_MASK, BIT1 | BIT0},
    {"DMIC_4CH_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_DMIC_4CH_MODE), REG_DMIC_4CH_MODE_MASK, BIT2},
    {"DMIC_2CH_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_DMIC_2CH_MODE), REG_DMIC_2CH_MODE_MASK, BIT8},
    {"DMIC_2CH_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_DMIC_2CH_MODE), REG_DMIC_2CH_MODE_MASK, BIT9},
    {"DMIC_2CH_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_DMIC_2CH_MODE), REG_DMIC_2CH_MODE_MASK, BIT9 | BIT8},
    {"DMIC_2CH_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_DMIC_2CH_MODE), REG_DMIC_2CH_MODE_MASK, BIT10},
    {"SPDIF_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_SPDIF_MODE), REG_SPDIF_MODE_MASK, BIT9},
    {"SPDIF_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_SPDIF_MODE), REG_SPDIF_MODE_MASK, BIT10},
    {"SPDIF_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_SPDIF_MODE), REG_SPDIF_MODE_MASK, BIT10 | BIT9},
    {"SPDIF_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_SPDIF_MODE), REG_SPDIF_MODE_MASK, BIT11},
    {"SPDIF_MODE_5", _RIUA_16BIT(PADTOP_BANK, REG_SPDIF_MODE), REG_SPDIF_MODE_MASK, BIT11 | BIT9},
    {"SPDIF_MODE_6", _RIUA_16BIT(PADTOP_BANK, REG_SPDIF_MODE), REG_SPDIF_MODE_MASK, BIT11 | BIT10},
    {"MIPI_TX_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_MIPI_TX_MODE), REG_MIPI_TX_MODE_MASK, BIT0},
    {"MIPI_TX_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_MIPI_TX_MODE), REG_MIPI_TX_MODE_MASK, BIT1},
    {"MIPI_TX_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_MIPI_TX_MODE), REG_MIPI_TX_MODE_MASK, BIT1 | BIT0},
    {"MIPI_TX_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_MIPI_TX_MODE), REG_MIPI_TX_MODE_MASK, BIT2},
    {"MIPI_RX_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_MIPI_RX_MODE), REG_MIPI_RX_MODE_MASK, BIT1},
    {"MIPI_RX_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_MIPI_RX_MODE), REG_MIPI_RX_MODE_MASK, BIT2},
    {"MIPI_RX_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_MIPI_RX_MODE), REG_MIPI_RX_MODE_MASK, BIT2 | BIT1},
    {"MIPI_RX_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_MIPI_RX_MODE), REG_MIPI_RX_MODE_MASK, BIT3},
    {"MIPI_RX_MODE_5", _RIUA_16BIT(PADTOP_BANK, REG_MIPI_RX_MODE), REG_MIPI_RX_MODE_MASK, BIT3 | BIT1},
    {"SR00_MCLK_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_SR00_MCLK_MODE), REG_SR00_MCLK_MODE_MASK, BIT0},
    {"SR00_MCLK_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_SR00_MCLK_MODE), REG_SR00_MCLK_MODE_MASK, BIT1},
    {"SR01_MCLK_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_SR01_MCLK_MODE), REG_SR01_MCLK_MODE_MASK, BIT2},
    {"SR01_MCLK_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_SR01_MCLK_MODE), REG_SR01_MCLK_MODE_MASK, BIT3},
    {"SR00_RST_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_SR00_RST_MODE), REG_SR00_RST_MODE_MASK, BIT0},
    {"SR00_RST_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_SR00_RST_MODE), REG_SR00_RST_MODE_MASK, BIT1},
    {"SR01_RST_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_SR01_RST_MODE), REG_SR01_RST_MODE_MASK, BIT2},
    {"SR01_RST_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_SR01_RST_MODE), REG_SR01_RST_MODE_MASK, BIT3},
    {"BT656_OUT_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_BT656_OUT_MODE), REG_BT656_OUT_MODE_MASK, BIT4},
    {"BT656_OUT_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_BT656_OUT_MODE), REG_BT656_OUT_MODE_MASK, BIT5},
    {"SR0_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_SR0_MODE), REG_SR0_MODE_MASK, BIT14},
    {"SR0_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_SR0_MODE), REG_SR0_MODE_MASK, BIT15},
    {"SR0_SYNC_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_SR0_SYNC_MODE), REG_SR0_SYNC_MODE_MASK, BIT0},
    {"SR00_PDN_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_SR00_PDN_MODE), REG_SR00_PDN_MODE_MASK, BIT0},
    {"SR00_PDN_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_SR00_PDN_MODE), REG_SR00_PDN_MODE_MASK, BIT1},
    {"SR01_PDN_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_SR01_PDN_MODE), REG_SR01_PDN_MODE_MASK, BIT2},
    {"SR01_PDN_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_SR01_PDN_MODE), REG_SR01_PDN_MODE_MASK, BIT3},
    {"BT656_IN_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_BT656_IN_MODE), REG_BT656_IN_MODE_MASK, BIT13},
    {"TTL24_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_TTL24_MODE), REG_TTL24_MODE_MASK, BIT11},
    {"TTL24_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_TTL24_MODE), REG_TTL24_MODE_MASK, BIT12},
    {"TTL18_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_TTL18_MODE), REG_TTL18_MODE_MASK, BIT9},
    {"TTL18_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_TTL18_MODE), REG_TTL18_MODE_MASK, BIT10},
    {"TTL18_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_TTL18_MODE), REG_TTL18_MODE_MASK, BIT10 | BIT9},
    {"TTL16_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_TTL16_MODE), REG_TTL16_MODE_MASK, BIT13},
    {"TTL16_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_TTL16_MODE), REG_TTL16_MODE_MASK, BIT14},
    {"TTL16_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_TTL16_MODE), REG_TTL16_MODE_MASK, BIT14 | BIT13},
    {"TTL_SRGB8_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_TTL_SRGB8_MODE), REG_TTL_SRGB8_MODE_MASK, BIT9},
    {"TTL_SRGB8_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_TTL_SRGB8_MODE), REG_TTL_SRGB8_MODE_MASK, BIT10},
    {"TTL_SRGB8_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_TTL_SRGB8_MODE), REG_TTL_SRGB8_MODE_MASK, BIT10 | BIT9},
    {"LCD8_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_LCD8_MODE), REG_LCD8_MODE_MASK, BIT4},
    {"LCD8_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_LCD8_MODE), REG_LCD8_MODE_MASK, BIT5},
    {"LCD8_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_LCD8_MODE), REG_LCD8_MODE_MASK, BIT5 | BIT4},
    {"LCD16_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_LCD16_MODE), REG_LCD16_MODE_MASK, BIT6},
    {"LCD16_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_LCD16_MODE), REG_LCD16_MODE_MASK, BIT7},
    {"LCD18_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_LCD18_MODE), REG_LCD18_MODE_MASK, BIT8},
    {"LCD18_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_LCD18_MODE), REG_LCD18_MODE_MASK, BIT9},
    {"LCD_CS_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_LCD_CS_MODE), REG_LCD_CS_MODE_MASK, BIT10},
    {"LCD_CS_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_LCD_CS_MODE), REG_LCD_CS_MODE_MASK, BIT11},
    {"LCD_CS2_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_LCD_CS2_MODE), REG_LCD_CS2_MODE_MASK, BIT12},
    {"LCD_CS2_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_LCD_CS2_MODE), REG_LCD_CS2_MODE_MASK, BIT13},
    {"PWM0_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM0_MODE), REG_PWM0_MODE_MASK, BIT0},
    {"PWM0_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM0_MODE), REG_PWM0_MODE_MASK, BIT1},
    {"PWM0_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM0_MODE), REG_PWM0_MODE_MASK, BIT1 | BIT0},
    {"PWM1_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM1_MODE), REG_PWM1_MODE_MASK, BIT4},
    {"PWM1_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM1_MODE), REG_PWM1_MODE_MASK, BIT5},
    {"PWM1_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM1_MODE), REG_PWM1_MODE_MASK, BIT5 | BIT4},
    {"PWM2_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM2_MODE), REG_PWM2_MODE_MASK, BIT8},
    {"PWM2_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM2_MODE), REG_PWM2_MODE_MASK, BIT9},
    {"PWM2_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM2_MODE), REG_PWM2_MODE_MASK, BIT9 | BIT8},
    {"PWM3_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM3_MODE), REG_PWM3_MODE_MASK, BIT12},
    {"PWM3_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM3_MODE), REG_PWM3_MODE_MASK, BIT13},
    {"PWM3_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM3_MODE), REG_PWM3_MODE_MASK, BIT13 | BIT12},
    {"PWM4_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM4_MODE), REG_PWM4_MODE_MASK, BIT0},
    {"PWM4_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM4_MODE), REG_PWM4_MODE_MASK, BIT1},
    {"PWM4_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM4_MODE), REG_PWM4_MODE_MASK, BIT1 | BIT0},
    {"PWM5_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM5_MODE), REG_PWM5_MODE_MASK, BIT4},
    {"PWM5_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM5_MODE), REG_PWM5_MODE_MASK, BIT5},
    {"PWM5_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM5_MODE), REG_PWM5_MODE_MASK, BIT5 | BIT4},
    {"PWM6_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM6_MODE), REG_PWM6_MODE_MASK, BIT8},
    {"PWM6_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM6_MODE), REG_PWM6_MODE_MASK, BIT9},
    {"PWM6_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM6_MODE), REG_PWM6_MODE_MASK, BIT9 | BIT8},
    {"PWM7_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM7_MODE), REG_PWM7_MODE_MASK, BIT12},
    {"PWM7_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM7_MODE), REG_PWM7_MODE_MASK, BIT13},
    {"PWM7_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM7_MODE), REG_PWM7_MODE_MASK, BIT13 | BIT12},
    {"PWM8_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM8_MODE), REG_PWM8_MODE_MASK, BIT0},
    {"PWM8_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM8_MODE), REG_PWM8_MODE_MASK, BIT1},
    {"PWM8_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM8_MODE), REG_PWM8_MODE_MASK, BIT1 | BIT0},
    {"PWM9_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM9_MODE), REG_PWM9_MODE_MASK, BIT4},
    {"PWM9_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM9_MODE), REG_PWM9_MODE_MASK, BIT5},
    {"PWM9_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM9_MODE), REG_PWM9_MODE_MASK, BIT5 | BIT4},
    {"PWM10_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM10_MODE), REG_PWM10_MODE_MASK, BIT0},
    {"PWM10_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM10_MODE), REG_PWM10_MODE_MASK, BIT1},
    {"PWM10_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM10_MODE), REG_PWM10_MODE_MASK, BIT1 | BIT0},
    {"PWM11_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM11_MODE), REG_PWM11_MODE_MASK, BIT8},
    {"PWM11_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM11_MODE), REG_PWM11_MODE_MASK, BIT9},
    {"PWM11_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM11_MODE), REG_PWM11_MODE_MASK, BIT9 | BIT8},
    {"PWM12_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM12_MODE), REG_PWM12_MODE_MASK, BIT6},
    {"PWM12_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM12_MODE), REG_PWM12_MODE_MASK, BIT7},
    {"PWM12_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM12_MODE), REG_PWM12_MODE_MASK, BIT7 | BIT6},
    {"PWM13_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM13_MODE), REG_PWM13_MODE_MASK, BIT13},
    {"PWM13_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM13_MODE), REG_PWM13_MODE_MASK, BIT14},
    {"PWM13_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM13_MODE), REG_PWM13_MODE_MASK, BIT14 | BIT13},
    {"PWM13_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_PWM13_MODE), REG_PWM13_MODE_MASK, BIT15},
    {"PWM14_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM14_MODE), REG_PWM14_MODE_MASK, BIT8},
    {"PWM14_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM14_MODE), REG_PWM14_MODE_MASK, BIT9},
    {"PWM14_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM14_MODE), REG_PWM14_MODE_MASK, BIT9 | BIT8},
    {"PWM14_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_PWM14_MODE), REG_PWM14_MODE_MASK, BIT10},
    {"PWM15_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM15_MODE), REG_PWM15_MODE_MASK, BIT11},
    {"PWM15_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM15_MODE), REG_PWM15_MODE_MASK, BIT12},
    {"PWM15_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM15_MODE), REG_PWM15_MODE_MASK, BIT12 | BIT11},
    {"PWM15_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_PWM15_MODE), REG_PWM15_MODE_MASK, BIT13},
    {"PWM16_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM16_MODE), REG_PWM16_MODE_MASK, BIT6},
    {"PWM16_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM16_MODE), REG_PWM16_MODE_MASK, BIT7},
    {"PWM16_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM16_MODE), REG_PWM16_MODE_MASK, BIT7 | BIT6},
    {"PWM16_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_PWM16_MODE), REG_PWM16_MODE_MASK, BIT8},
    {"PWM17_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM17_MODE), REG_PWM17_MODE_MASK, BIT12},
    {"PWM17_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM17_MODE), REG_PWM17_MODE_MASK, BIT13},
    {"PWM17_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM17_MODE), REG_PWM17_MODE_MASK, BIT13 | BIT12},
    {"PWMIN0_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN0_MODE), REG_PWMIN0_MODE_MASK, BIT2},
    {"PWMIN0_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN0_MODE), REG_PWMIN0_MODE_MASK, BIT3},
    {"PWMIN0_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN0_MODE), REG_PWMIN0_MODE_MASK, BIT3 | BIT2},
    {"PWMIN1_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN1_MODE), REG_PWMIN1_MODE_MASK, BIT4},
    {"PWMIN1_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN1_MODE), REG_PWMIN1_MODE_MASK, BIT5},
    {"PWMIN1_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN1_MODE), REG_PWMIN1_MODE_MASK, BIT5 | BIT4},
    {"PWMIN8_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN8_MODE), REG_PWMIN8_MODE_MASK, BIT2},
    {"PWMIN8_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN8_MODE), REG_PWMIN8_MODE_MASK, BIT3},
    {"PWMIN8_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN8_MODE), REG_PWMIN8_MODE_MASK, BIT3 | BIT2},
    {"PWMIN2_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN2_MODE), REG_PWMIN2_MODE_MASK, BIT6},
    {"PWMIN2_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN2_MODE), REG_PWMIN2_MODE_MASK, BIT7},
    {"PWMIN2_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN2_MODE), REG_PWMIN2_MODE_MASK, BIT7 | BIT6},
    {"PWMIN3_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN3_MODE), REG_PWMIN3_MODE_MASK, BIT8},
    {"PWMIN3_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN3_MODE), REG_PWMIN3_MODE_MASK, BIT9},
    {"PWMIN3_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN3_MODE), REG_PWMIN3_MODE_MASK, BIT9 | BIT8},
    {"PWMIN9_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN9_MODE), REG_PWMIN9_MODE_MASK, BIT6},
    {"PWMIN9_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN9_MODE), REG_PWMIN9_MODE_MASK, BIT7},
    {"PWMIN9_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN9_MODE), REG_PWMIN9_MODE_MASK, BIT7 | BIT6},
    {"PWMIN4_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN4_MODE), REG_PWMIN4_MODE_MASK, BIT10},
    {"PWMIN4_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN4_MODE), REG_PWMIN4_MODE_MASK, BIT11},
    {"PWMIN4_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN4_MODE), REG_PWMIN4_MODE_MASK, BIT11 | BIT10},
    {"PWMIN5_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN5_MODE), REG_PWMIN5_MODE_MASK, BIT12},
    {"PWMIN5_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN5_MODE), REG_PWMIN5_MODE_MASK, BIT13},
    {"PWMIN5_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN5_MODE), REG_PWMIN5_MODE_MASK, BIT13 | BIT12},
    {"PWMIN10_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN10_MODE), REG_PWMIN10_MODE_MASK, BIT2},
    {"PWMIN10_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN10_MODE), REG_PWMIN10_MODE_MASK, BIT3},
    {"PWMIN10_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN10_MODE), REG_PWMIN10_MODE_MASK, BIT3 | BIT2},
    {"PWMIN6_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN6_MODE), REG_PWMIN6_MODE_MASK, BIT14},
    {"PWMIN6_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN6_MODE), REG_PWMIN6_MODE_MASK, BIT15},
    {"PWMIN6_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN6_MODE), REG_PWMIN6_MODE_MASK, BIT15 | BIT14},
    {"PWMIN7_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN7_MODE), REG_PWMIN7_MODE_MASK, BIT0},
    {"PWMIN7_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN7_MODE), REG_PWMIN7_MODE_MASK, BIT1},
    {"PWMIN7_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN7_MODE), REG_PWMIN7_MODE_MASK, BIT1 | BIT0},
    {"PWMIN11_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN11_MODE), REG_PWMIN11_MODE_MASK, BIT6},
    {"PWMIN11_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN11_MODE), REG_PWMIN11_MODE_MASK, BIT7},
    {"PWMIN11_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWMIN11_MODE), REG_PWMIN11_MODE_MASK, BIT7 | BIT6},
    {"PWM_COMP0_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM_COMP0_MODE), REG_PWM_COMP0_MODE_MASK, BIT8},
    {"PWM_COMP0_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM_COMP0_MODE), REG_PWM_COMP0_MODE_MASK, BIT9},
    {"PWM_COMP0_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM_COMP0_MODE), REG_PWM_COMP0_MODE_MASK, BIT9 | BIT8},
    {"PWM_COMP1_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM_COMP1_MODE), REG_PWM_COMP1_MODE_MASK, BIT10},
    {"PWM_COMP1_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM_COMP1_MODE), REG_PWM_COMP1_MODE_MASK, BIT11},
    {"PWM_COMP1_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM_COMP1_MODE), REG_PWM_COMP1_MODE_MASK, BIT11 | BIT10},
    {"PWM_COMP2_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM_COMP2_MODE), REG_PWM_COMP2_MODE_MASK, BIT10},
    {"PWM_COMP2_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM_COMP2_MODE), REG_PWM_COMP2_MODE_MASK, BIT11},
    {"PWM_COMP2_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM_COMP2_MODE), REG_PWM_COMP2_MODE_MASK, BIT11 | BIT10},
    {"PWM_COMP3_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM_COMP3_MODE), REG_PWM_COMP3_MODE_MASK, BIT12},
    {"PWM_COMP3_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM_COMP3_MODE), REG_PWM_COMP3_MODE_MASK, BIT13},
    {"PWM_COMP3_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM_COMP3_MODE), REG_PWM_COMP3_MODE_MASK, BIT13 | BIT12},
    {"PWM_COMP4_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM_COMP4_MODE), REG_PWM_COMP4_MODE_MASK, BIT14},
    {"PWM_COMP4_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM_COMP4_MODE), REG_PWM_COMP4_MODE_MASK, BIT15},
    {"PWM_COMP4_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM_COMP4_MODE), REG_PWM_COMP4_MODE_MASK, BIT15 | BIT14},
    {"PWM_COMP5_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM_COMP5_MODE), REG_PWM_COMP5_MODE_MASK, BIT6},
    {"PWM_COMP5_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM_COMP5_MODE), REG_PWM_COMP5_MODE_MASK, BIT7},
    {"PWM_COMP5_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM_COMP5_MODE), REG_PWM_COMP5_MODE_MASK, BIT7 | BIT6},
    {"PWM_INT_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PWM_INT_MODE), REG_PWM_INT_MODE_MASK, BIT4},
    {"PWM_INT_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PWM_INT_MODE), REG_PWM_INT_MODE_MASK, BIT5},
    {"PWM_INT_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PWM_INT_MODE), REG_PWM_INT_MODE_MASK, BIT5 | BIT4},
    {"KEY7X7_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_KEY7X7_MODE), REG_KEY7X7_MODE_MASK, BIT5},
    {"KEY7X7_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_KEY7X7_MODE), REG_KEY7X7_MODE_MASK, BIT6},
    {"KEY6X6_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_KEY6X6_MODE), REG_KEY6X6_MODE_MASK, BIT7},
    {"KEY5X5_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_KEY5X5_MODE), REG_KEY5X5_MODE_MASK, BIT8},
    {"KEY5X5_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_KEY5X5_MODE), REG_KEY5X5_MODE_MASK, BIT9},
    {"KEY4X4_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_KEY4X4_MODE), REG_KEY4X4_MODE_MASK, BIT10},
    {"KEY3X3_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_KEY3X3_MODE), REG_KEY3X3_MODE_MASK, BIT11},
    {"IR0_IN_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_IR0_IN_MODE), REG_IR0_IN_MODE_MASK, BIT4},
    {"IR0_IN_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_IR0_IN_MODE), REG_IR0_IN_MODE_MASK, BIT5},
    {"IR1_IN_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_IR1_IN_MODE), REG_IR1_IN_MODE_MASK, BIT6},
    {"IR1_IN_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_IR1_IN_MODE), REG_IR1_IN_MODE_MASK, BIT7},
    {"IR2_IN_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_IR2_IN_MODE), REG_IR2_IN_MODE_MASK, BIT10},
    {"IR2_IN_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_IR2_IN_MODE), REG_IR2_IN_MODE_MASK, BIT11},
    {"IR3_IN_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_IR3_IN_MODE), REG_IR3_IN_MODE_MASK, BIT12},
    {"IR3_IN_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_IR3_IN_MODE), REG_IR3_IN_MODE_MASK, BIT13},
    {"PSPI0_G_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PSPI0_G_MODE), REG_PSPI0_G_MODE_MASK, BIT5},
    {"PSPI0_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PSPI0_MODE), REG_PSPI0_MODE_MASK, BIT7},
    {"PSPI0_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PSPI0_MODE), REG_PSPI0_MODE_MASK, BIT8},
    {"PSPI0_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PSPI0_MODE), REG_PSPI0_MODE_MASK, BIT8 | BIT7},
    {"PSPI0_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_PSPI0_MODE), REG_PSPI0_MODE_MASK, BIT9},
    {"PSPI0_MODE_5", _RIUA_16BIT(PADTOP_BANK, REG_PSPI0_MODE), REG_PSPI0_MODE_MASK, BIT9 | BIT7},
    {"PSPI0_TE_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PSPI0_TE_MODE), REG_PSPI0_TE_MODE_MASK, BIT13},
    {"PSPI0_CS2_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PSPI0_CS2_MODE), REG_PSPI0_CS2_MODE_MASK, BIT14},
    {"PSPI1_G_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PSPI1_G_MODE), REG_PSPI1_G_MODE_MASK, BIT6},
    {"PSPI1_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PSPI1_MODE), REG_PSPI1_MODE_MASK, BIT10},
    {"PSPI1_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PSPI1_MODE), REG_PSPI1_MODE_MASK, BIT11},
    {"PSPI1_MODE_3", _RIUA_16BIT(PADTOP_BANK, REG_PSPI1_MODE), REG_PSPI1_MODE_MASK, BIT11 | BIT10},
    {"PSPI1_4W_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PSPI1_4W_MODE), REG_PSPI1_4W_MODE_MASK, BIT8},
    {"PSPI1_4W_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PSPI1_4W_MODE), REG_PSPI1_4W_MODE_MASK, BIT9},
    {"PSPI1_MODE_4", _RIUA_16BIT(PADTOP_BANK, REG_PSPI1_MODE), REG_PSPI1_MODE_MASK, BIT12},
    {"PSPI1_MODE_5", _RIUA_16BIT(PADTOP_BANK, REG_PSPI1_MODE), REG_PSPI1_MODE_MASK, BIT12 | BIT10},
    {"PSPI1_TE_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PSPI1_TE_MODE), REG_PSPI1_TE_MODE_MASK, BIT3},
    {"PSPI1_TE_MODE_2", _RIUA_16BIT(PADTOP_BANK, REG_PSPI1_TE_MODE), REG_PSPI1_TE_MODE_MASK, BIT4},
    {"PSPI1_CS2_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_PSPI1_CS2_MODE), REG_PSPI1_CS2_MODE_MASK, BIT15},
    {"QSPICSZ2_MODE_1", _RIUA_16BIT(PADTOP_BANK, REG_QSPICSZ2_MODE), REG_QSPICSZ2_MODE_MASK, BIT0},
    {"OTP_TEST_1", _RIUA_16BIT(PADTOP_BANK, REG_OTP_TEST), REG_OTP_TEST_MASK, BIT8},
    {"PMADC0_MODE_1", _RIUA_16BIT(PADGPIO_BANK, REG_PMADC0_MODE), REG_PMADC0_MODE_MASK, BIT2},
    {"PMADC1_MODE_1", _RIUA_16BIT(PADGPIO_BANK, REG_PMADC1_MODE), REG_PMADC1_MODE_MASK, BIT2},
    {"PMADC2_MODE_1", _RIUA_16BIT(PADGPIO_BANK, REG_PMADC2_MODE), REG_PMADC2_MODE_MASK, BIT2},
    {"PMADC3_MODE_1", _RIUA_16BIT(PADGPIO_BANK, REG_PMADC3_MODE), REG_PMADC3_MODE_MASK, BIT2},
    {"PMADC4_MODE_1", _RIUA_16BIT(PADGPIO_BANK, REG_PMADC4_MODE), REG_PMADC4_MODE_MASK, BIT2},
    {"PMADC5_MODE_1", _RIUA_16BIT(PADGPIO_BANK, REG_PMADC5_MODE), REG_PMADC5_MODE_MASK, BIT2},
    {"PMADC6_MODE_1", _RIUA_16BIT(PADGPIO_BANK, REG_PMADC6_MODE), REG_PMADC6_MODE_MASK, BIT2},
    {"PMADC7_MODE_1", _RIUA_16BIT(PADGPIO_BANK, REG_PMADC7_MODE), REG_PMADC7_MODE_MASK, BIT2},
    {"PMADC8_MODE_1", _RIUA_16BIT(PADGPIO_BANK, REG_PMADC8_MODE), REG_PMADC8_MODE_MASK, BIT2},
    {"PMADC9_MODE_1", _RIUA_16BIT(PADGPIO_BANK, REG_PMADC9_MODE), REG_PMADC9_MODE_MASK, BIT2},
    {"PMADC10_MODE_1", _RIUA_16BIT(PADGPIO_BANK, REG_PMADC10_MODE), REG_PMADC10_MODE_MASK, BIT2},
    {"PMADC11_MODE_1", _RIUA_16BIT(PADGPIO_BANK, REG_PMADC11_MODE), REG_PMADC11_MODE_MASK, BIT2},
    {"PMADC12_MODE_1", _RIUA_16BIT(PADGPIO_BANK, REG_PMADC12_MODE), REG_PMADC12_MODE_MASK, BIT2},
    {"PMADC13_MODE_1", _RIUA_16BIT(PADGPIO_BANK, REG_PMADC13_MODE), REG_PMADC13_MODE_MASK, BIT2},
    {"PMADC14_MODE_1", _RIUA_16BIT(PADGPIO_BANK, REG_PMADC14_MODE), REG_PMADC14_MODE_MASK, BIT2},
    {"PMADC15_MODE_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PMADC15_MODE), REG_PMADC15_MODE_MASK, BIT2},
    {"PMADC16_MODE_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PMADC16_MODE), REG_PMADC16_MODE_MASK, BIT2},
    {"PMADC17_MODE_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PMADC17_MODE), REG_PMADC17_MODE_MASK, BIT2},
    {"PMADC18_MODE_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PMADC18_MODE), REG_PMADC18_MODE_MASK, BIT2},
    {"PMADC19_MODE_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PMADC19_MODE), REG_PMADC19_MODE_MASK, BIT2},
    {"PMADC20_MODE_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PMADC20_MODE), REG_PMADC20_MODE_MASK, BIT2},
    {"PMADC21_MODE_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PMADC21_MODE), REG_PMADC21_MODE_MASK, BIT2},
    {"ADC0_MODE_1", _RIUA_16BIT(PADGPIO_BANK, REG_ADC0_MODE), REG_ADC0_MODE_MASK, BIT2},
    {"ADC1_MODE_1", _RIUA_16BIT(PADGPIO_BANK, REG_ADC1_MODE), REG_ADC1_MODE_MASK, BIT2},
    {"QSPI_PAD_EXT_MODE5_1", _RIUA_16BIT(PADTOP_BANK, REG_QSPI_PAD_EXT_MODE5), REG_QSPI_PAD_EXT_MODE5_MASK, BIT5},
    {"QSPI_PAD_EXT_MODE4_1", _RIUA_16BIT(PADTOP_BANK, REG_QSPI_PAD_EXT_MODE4), REG_QSPI_PAD_EXT_MODE4_MASK, BIT4},
    {"QSPI_PAD_EXT_MODE3_1", _RIUA_16BIT(PADTOP_BANK, REG_QSPI_PAD_EXT_MODE3), REG_QSPI_PAD_EXT_MODE3_MASK, BIT3},
    {"QSPI_PAD_EXT_MODE2_1", _RIUA_16BIT(PADTOP_BANK, REG_QSPI_PAD_EXT_MODE2), REG_QSPI_PAD_EXT_MODE2_MASK, BIT2},
    {"QSPI_PAD_EXT_MODE1_1", _RIUA_16BIT(PADTOP_BANK, REG_QSPI_PAD_EXT_MODE1), REG_QSPI_PAD_EXT_MODE1_MASK, BIT1},
    {"QSPI_PAD_EXT_MODE0_1", _RIUA_16BIT(PADTOP_BANK, REG_QSPI_PAD_EXT_MODE0), REG_QSPI_PAD_EXT_MODE0_MASK, BIT0},
    {"OUTP_RX0_CH0_IE_CLR_MODE_0", _RIUA_16BIT(MIPI2_BANK, REG_OUTP_RX0_CH0_IE_CLR_MODE),
     REG_OUTP_RX0_CH0_IE_CLR_MODE_MASK, 0},
    {"OUTN_RX0_CH0_IE_CLR_MODE_0", _RIUA_16BIT(MIPI2_BANK, REG_OUTN_RX0_CH0_IE_CLR_MODE),
     REG_OUTN_RX0_CH0_IE_CLR_MODE_MASK, 0},
    {"OUTP_RX0_CH1_IE_CLR_MODE_0", _RIUA_16BIT(MIPI2_BANK, REG_OUTP_RX0_CH1_IE_CLR_MODE),
     REG_OUTP_RX0_CH1_IE_CLR_MODE_MASK, 0},
    {"OUTN_RX0_CH1_IE_CLR_MODE_0", _RIUA_16BIT(MIPI2_BANK, REG_OUTN_RX0_CH1_IE_CLR_MODE),
     REG_OUTN_RX0_CH1_IE_CLR_MODE_MASK, 0},
    {"OUTP_RX0_CH2_IE_CLR_MODE_0", _RIUA_16BIT(MIPI2_BANK, REG_OUTP_RX0_CH2_IE_CLR_MODE),
     REG_OUTP_RX0_CH2_IE_CLR_MODE_MASK, 0},
    {"OUTN_RX0_CH2_IE_CLR_MODE_0", _RIUA_16BIT(MIPI2_BANK, REG_OUTN_RX0_CH2_IE_CLR_MODE),
     REG_OUTN_RX0_CH2_IE_CLR_MODE_MASK, 0},
    {"OUTP_RX0_CH3_IE_CLR_MODE_0", _RIUA_16BIT(MIPI2_BANK, REG_OUTP_RX0_CH3_IE_CLR_MODE),
     REG_OUTP_RX0_CH3_IE_CLR_MODE_MASK, 0},
    {"OUTN_RX0_CH3_IE_CLR_MODE_0", _RIUA_16BIT(MIPI2_BANK, REG_OUTN_RX0_CH3_IE_CLR_MODE),
     REG_OUTN_RX0_CH3_IE_CLR_MODE_MASK, 0},
    {"OUTP_CH0_IE_CLR_MODE_0", _RIUA_16BIT(MIPI1_BANK, REG_OUTP_CH0_IE_CLR_MODE), REG_OUTP_CH0_IE_CLR_MODE_MASK, 0},
    {"OUTN_CH0_IE_CLR_MODE_0", _RIUA_16BIT(MIPI1_BANK, REG_OUTN_CH0_IE_CLR_MODE), REG_OUTN_CH0_IE_CLR_MODE_MASK, 0},
    {"OUTP_CH1_IE_CLR_MODE_0", _RIUA_16BIT(MIPI1_BANK, REG_OUTP_CH1_IE_CLR_MODE), REG_OUTP_CH1_IE_CLR_MODE_MASK, 0},
    {"OUTN_CH1_IE_CLR_MODE_0", _RIUA_16BIT(MIPI1_BANK, REG_OUTN_CH1_IE_CLR_MODE), REG_OUTN_CH1_IE_CLR_MODE_MASK, 0},
    {"OUTP_CH2_IE_CLR_MODE_0", _RIUA_16BIT(MIPI1_BANK, REG_OUTP_CH2_IE_CLR_MODE), REG_OUTP_CH2_IE_CLR_MODE_MASK, 0},
    {"OUTN_CH2_IE_CLR_MODE_0", _RIUA_16BIT(MIPI1_BANK, REG_OUTN_CH2_IE_CLR_MODE), REG_OUTN_CH2_IE_CLR_MODE_MASK, 0},
    {"OUTP_CH3_IE_CLR_MODE_0", _RIUA_16BIT(MIPI1_BANK, REG_OUTP_CH3_IE_CLR_MODE), REG_OUTP_CH3_IE_CLR_MODE_MASK, 0},
    {"OUTN_CH3_IE_CLR_MODE_0", _RIUA_16BIT(MIPI1_BANK, REG_OUTN_CH3_IE_CLR_MODE), REG_OUTN_CH3_IE_CLR_MODE_MASK, 0},
    {"OUTP_CH4_IE_CLR_MODE_0", _RIUA_16BIT(MIPI1_BANK, REG_OUTP_CH4_IE_CLR_MODE), REG_OUTP_CH4_IE_CLR_MODE_MASK, 0},
    {"OUTN_CH4_IE_CLR_MODE_0", _RIUA_16BIT(MIPI1_BANK, REG_OUTN_CH4_IE_CLR_MODE), REG_OUTN_CH4_IE_CLR_MODE_MASK, 0},
    {"PM_PAD_EXT_MODE14_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE14), REG_PM_PAD_EXT_MODE14_MASK, BIT14},
    {"PM_PAD_EXT_MODE13_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE13), REG_PM_PAD_EXT_MODE13_MASK, BIT13},
    {"PM_PAD_EXT_MODE12_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE12), REG_PM_PAD_EXT_MODE12_MASK, BIT12},
    {"PM_PAD_EXT_MODE11_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE11), REG_PM_PAD_EXT_MODE11_MASK, BIT11},
    {"PM_PAD_EXT_MODE10_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE10), REG_PM_PAD_EXT_MODE10_MASK, BIT10},
    {"PM_PAD_EXT_MODE9_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE9), REG_PM_PAD_EXT_MODE9_MASK, BIT9},
    {"PM_PAD_EXT_MODE8_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE8), REG_PM_PAD_EXT_MODE8_MASK, BIT8},
    {"PM_PAD_EXT_MODE7_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE7), REG_PM_PAD_EXT_MODE7_MASK, BIT7},
    {"PM_PAD_EXT_MODE6_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE6), REG_PM_PAD_EXT_MODE6_MASK, BIT6},
    {"PM_PAD_EXT_MODE5_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE5), REG_PM_PAD_EXT_MODE5_MASK, BIT5},
    {"PM_PAD_EXT_MODE4_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE4), REG_PM_PAD_EXT_MODE4_MASK, BIT4},
    {"PM_PAD_EXT_MODE3_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE3), REG_PM_PAD_EXT_MODE3_MASK, BIT3},
    {"PM_PAD_EXT_MODE2_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE2), REG_PM_PAD_EXT_MODE2_MASK, BIT2},
    {"PM_PAD_EXT_MODE1_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE1), REG_PM_PAD_EXT_MODE1_MASK, BIT1},
    {"PM_PAD_EXT_MODE0_1", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_PAD_EXT_MODE0), REG_PM_PAD_EXT_MODE0_MASK, BIT0},
    {"PM_UART_GPIO_EN_0", _RIUA_16BIT(PM_PADTOP_BANK, REG_PM_UART_GPIO_EN), REG_PM_UART_GPIO_EN_MASK, 0},
};
u32 hal_gpio_st_padmode_size = sizeof(m_hal_gpio_st_padmode_info_tbl) / sizeof(m_hal_gpio_st_padmode_info_tbl[0]);

static s32 hal_gpio_check_pin(u32 pad_id)
{
    if (GPIO_NR <= pad_id)
    {
        return FALSE;
    }
    return TRUE;
}

void hal_gpio_dis_padmux(u32 pad_mode_id)
{
    if (_GPIO_R_WORD_MASK(m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_riu,
                          m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_mask))
    {
        _GPIO_W_WORD_MASK(m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_riu, 0,
                          m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_mask);
    }
}

void hal_gpio_en_padmux(u32 pad_mode_id)
{
    _GPIO_W_WORD_MASK(m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_riu,
                      m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_val,
                      m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_mask);
}

void hal_gpio_set_external_data(u32 pad_id, u16 index)
{
    u64 reg_addr = 0;
    u16 reg_val  = 0;

    if (pad_id >= PAD_EMMC_RST && pad_id <= PAD_EMMC_D7)
    {
        reg_addr = _RIUA_16BIT(EMMC_BANK, REG_EMMC_PAD1_IE_MODE);
        _GPIO_W_WORD_MASK(reg_addr, 0,
                          REG_EMMC_PAD0_IE_MODE_MASK | REG_EMMC_PAD1_IE_MODE_MASK | REG_EMMC_PAD2_IE_MODE_MASK);
    }
    else
    {
        reg_addr = _RIUA_16BIT(m_hal_gpio_st_padmux_entry[pad_id].padmux[index].base,
                               m_hal_gpio_st_padmux_entry[pad_id].padmux[index].offset);
        reg_val  = _GPIO_R_WORD_MASK(reg_addr, 0xFFFF);
        reg_val &= ~(m_hal_gpio_st_padmux_entry[pad_id].padmux[index].mask);
        reg_val |= m_hal_gpio_st_padmux_entry[pad_id].padmux[index].val; // CHECK Multi-Pad Mode

        _GPIO_W_WORD_MASK(reg_addr, reg_val, 0xFFFF);
    }
}

static s32 hal_gpio_pad_set_mode_general(u32 pad_id, u32 mode)
{
    u64 reg_addr     = 0;
    u16 reg_val      = 0;
    u8  mode_is_find = 0;
    u16 i, ext_item_id = 0;
    u16 no_pm_flag  = 0;
    u16 clr_ie_flag = 0;
    u16 clr_ie_id   = 0;

    for (i = 0; i < m_hal_gpio_st_padmux_entry[pad_id].size; i++)
    {
        reg_addr = _RIUA_16BIT(m_hal_gpio_st_padmux_entry[pad_id].padmux[i].base,
                               m_hal_gpio_st_padmux_entry[pad_id].padmux[i].offset);
        if (mode == m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode)
        {
            reg_val = _GPIO_R_WORD_MASK(reg_addr, 0xFFFF);
            reg_val &= ~(m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mask);
            reg_val |= m_hal_gpio_st_padmux_entry[pad_id].padmux[i].val; // CHECK Multi-Pad Mode
            _GPIO_W_WORD_MASK(reg_addr, reg_val, 0xFFFF);
            mode_is_find             = 1;
            pad_mode_recoder[pad_id] = mode;
            if (m_hal_gpio_st_padmux_entry[pad_id].padmux[i].base == PADTOP_BANK)
            {
                no_pm_flag = 1;
            }
            else
            {
                no_pm_flag = 0;
            }
            if (((mode >= PINMUX_FOR_MIPI_TX_MODE_1) && (mode <= PINMUX_FOR_MIPI_RX_MODE_5))
                || (pad_id >= PAD_EMMC_RST && pad_id <= PAD_EMMC_D7 && mode != PINMUX_FOR_EMMC8B_BOOT_MODE_1
                    && mode != PINMUX_FOR_EMMC4B_BOOT_MODE_1))
            {
                clr_ie_flag = 1;
            }
            else
            {
                clr_ie_flag = 0;
            }
#if (ENABLE_CHECK_ALL_PAD_CONFLICT == 0)
            break;
#endif
        }
        else if ((m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode >= PINMUX_FOR_QSPI_PAD_EXT_MODE5_1)
                 && (m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode <= PINMUX_FOR_QSPI_PAD_EXT_MODE0_1)
                 && mode != PINMUX_FOR_QSPI_MODE_0)
        {
            no_pm_flag  = 1;
            ext_item_id = i;
        }
        else
        {
            if ((m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode >= PINMUX_FOR_OUTP_RX0_CH0_IE_CLR_MODE_0)
                && (m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode <= PINMUX_FOR_OUTN_CH4_IE_CLR_MODE_0))
            {
                clr_ie_id = i;
            }
            if (pad_id >= PAD_EMMC_RST && pad_id <= PAD_EMMC_D7
                && m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode != PINMUX_FOR_EMMC8B_BOOT_MODE_1
                && m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode != PINMUX_FOR_EMMC4B_BOOT_MODE_1)
            {
                clr_ie_id = i;
            }
            // the perpose of adding (!clr_ie_id) is to set IE mode by default
            if ((mode == PINMUX_FOR_GPIO_MODE) && (!clr_ie_id)
                && (m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode > PRIORITY_GREATER_GPIO))
            {
                if ((m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode < PINMUX_FOR_PM_PAD_EXT_MODE14_1)
                    || (m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode > PINMUX_FOR_PM_PAD_EXT_MODE0_1))
                {
                    continue;
                }
            }

            reg_val = _GPIO_R_WORD_MASK(reg_addr, m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mask);
            if (reg_val == m_hal_gpio_st_padmux_entry[pad_id].padmux[i].val)
            {
                hal_pinmux_info(
                    "[Padmux]reset PAD%d(reg 0x%x:%x; mask0x%x) t0 %s (org: %s)\n", pad_id,
                    m_hal_gpio_st_padmux_entry[pad_id].padmux[i].base,
                    m_hal_gpio_st_padmux_entry[pad_id].padmux[i].offset,
                    m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mask, m_hal_gpio_st_padmode_info_tbl[mode].pad_name,
                    m_hal_gpio_st_padmode_info_tbl[m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode].pad_name);
                if (m_hal_gpio_st_padmux_entry[pad_id].padmux[i].val != 0)
                {
                    _GPIO_W_WORD_MASK(reg_addr, 0, m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mask);
                }
                else
                {
                    _GPIO_W_WORD_MASK(reg_addr, m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mask,
                                      m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mask);
                }
            }
        }
        if ((m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode >= PINMUX_FOR_PM_PAD_EXT_MODE14_1)
            && (m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode <= PINMUX_FOR_PM_PAD_EXT_MODE0_1))
        {
            ext_item_id = i;
        }
    }

    if ((mode_is_find && ext_item_id && no_pm_flag))
    {
        hal_gpio_set_external_data(pad_id, ext_item_id);
    }

    // when clr_ie_id != 0 && clr_ie_flag != 0, IE mode need to be clear
    if ((clr_ie_id && clr_ie_flag))
    {
        hal_gpio_set_external_data(pad_id, clr_ie_id);
    }

    return (mode_is_find) ? 0 : 1;
}

static s32 hal_gpio_pad_clr_mode_general(u32 pad_id, u32 mode)
{
    u64 reg_addr     = 0;
    u8  mode_is_find = 0;
    u16 i            = 0;

    for (i = 0; i < m_hal_gpio_st_padmux_entry[pad_id].size; i++)
    {
        reg_addr = _RIUA_16BIT(m_hal_gpio_st_padmux_entry[pad_id].padmux[i].base,
                               m_hal_gpio_st_padmux_entry[pad_id].padmux[i].offset);
        if (mode == m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode)
        {
            _GPIO_W_WORD_MASK(reg_addr, 0, m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mask);
            if (pad_mode_recoder[pad_id] == mode)
            {
                pad_mode_recoder[pad_id] = PINMUX_FOR_UNKNOWN_MODE;
            }
            mode_is_find = 1;
        }
    }

    return (mode_is_find) ? 0 : 1;
}

static void hal_gpio_mipi_pad_ext_config(u32 pad_id, u32 mode)
{
    if (pad_id >= PAD_OUTP_CH0 && pad_id <= PAD_OUTN_CH4)
    {
        if ((mode >= PINMUX_FOR_MIPI_TX_MODE_1) && (mode <= PINMUX_FOR_MIPI_RX_MODE_5))
        {
            if (mipi1_flag)
            {
                _GPIO_W_WORD(_RIUA_16BIT(MIPI1_BANK, REG_MIPI1_ID_7D), mipi1_pad_info.reg_id_7d);
                _GPIO_W_WORD(_RIUA_16BIT(MIPI1_BANK, REG_MIPI1_ID_01), mipi1_pad_info.reg_id_01);
                _GPIO_W_WORD(_RIUA_16BIT(MIPI1_BANK, REG_MIPI1_ID_00), mipi1_pad_info.reg_id_00);
                _GPIO_W_WORD(_RIUA_16BIT(MIPI1_BANK, REG_MIPI1_ID_79), mipi1_pad_info.reg_id_79);
                _GPIO_W_WORD(_RIUA_16BIT(MIPI1_BANK, REG_MIPI1_ID_7E), mipi1_pad_info.reg_id_7e);
                mipi1_flag = 0;
            }
        }
        else
        {
            if (!mipi1_flag)
            {
                mipi1_pad_info.reg_id_7d = _GPIO_R_WORD_MASK(_RIUA_16BIT(MIPI1_BANK, REG_MIPI1_ID_7D), 0xFFFF);
                mipi1_pad_info.reg_id_01 = _GPIO_R_WORD_MASK(_RIUA_16BIT(MIPI1_BANK, REG_MIPI1_ID_01), 0xFFFF);
                mipi1_pad_info.reg_id_00 = _GPIO_R_WORD_MASK(_RIUA_16BIT(MIPI1_BANK, REG_MIPI1_ID_00), 0xFFFF);
                mipi1_pad_info.reg_id_79 = _GPIO_R_WORD_MASK(_RIUA_16BIT(MIPI1_BANK, REG_MIPI1_ID_79), 0xFFFF);
                mipi1_pad_info.reg_id_7e = _GPIO_R_WORD_MASK(_RIUA_16BIT(MIPI1_BANK, REG_MIPI1_ID_7E), 0xFFFF);
                // script: mipi_tx4_attop_pd_for_sw.scr
                _GPIO_W_WORD(_RIUA_16BIT(MIPI1_BANK, REG_MIPI1_ID_7D), 0x1F00);
                _GPIO_W_WORD(_RIUA_16BIT(MIPI1_BANK, REG_MIPI1_ID_01), 0x1003);
                _GPIO_W_WORD(_RIUA_16BIT(MIPI1_BANK, REG_MIPI1_ID_00), 0x00C3);
                _GPIO_W_WORD(_RIUA_16BIT(MIPI1_BANK, REG_MIPI1_ID_79), 0x0000);
                _GPIO_W_WORD(_RIUA_16BIT(MIPI1_BANK, REG_MIPI1_ID_7E), 0x0000);
                mipi1_flag = 1;
            }
        }
    }
}

s32 hal_gpio_pad_set_val(u32 pad_id, u32 mode)
{
    if (FALSE == hal_gpio_check_pin(pad_id))
    {
        return 1;
    }
    else
    {
        hal_gpio_mipi_pad_ext_config(pad_id, mode);
        return hal_gpio_pad_set_mode_general(pad_id, mode);
    }
}

s32 hal_gpio_pad_clr_val(u32 pad_id, u32 mode)
{
    if (FALSE == hal_gpio_check_pin(pad_id))
    {
        return 1;
    }
    else
    {
        return hal_gpio_pad_clr_mode_general(pad_id, mode);
    }
}

s32 hal_gpio_pad_get_val(u32 pad_id, u32* mode)
{
    if (FALSE == hal_gpio_check_pin(pad_id))
    {
        return 1;
    }
    *mode = pad_mode_recoder[pad_id];
    return 0;
}

void hal_gpio_set_vol(u32 group, u32 mode) {}

s32 hal_gpio_pad_set_mode(u32 mode)
{
    u32 pad_id;
    u16 k = 0;
    u16 i = 0;

    for (k = 0; k < sizeof(m_hal_gpio_st_padmux_entry) / sizeof(struct hal_gpio_st_padmux_entry); k++)
    {
        for (i = 0; i < m_hal_gpio_st_padmux_entry[k].size; i++)
        {
            if (mode == m_hal_gpio_st_padmux_entry[k].padmux[i].mode)
            {
                pad_id = m_hal_gpio_st_padmux_entry[k].padmux[i].pad_id;
                if (pad_id >= GPIO_NR)
                {
                    return 1;
                }
                else
                {
                    if (hal_gpio_pad_set_mode_general(pad_id, mode))
                    {
                        hal_gpio_mipi_pad_ext_config(pad_id, mode);
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

s32 hal_gpio_pad_check_dis_padmux(u32 pad_mode_id)
{
    u16 reg_val = 0;

    reg_val = _GPIO_R_WORD_MASK(m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_riu,
                                m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_mask);

    if (reg_val != 0)
    {
        m_hal_gpio_st_pad_checkVal.infos[m_hal_gpio_st_pad_checkVal.infocount].base =
            (u16)((m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_riu & 0xFFFF00) >> 9);
        m_hal_gpio_st_pad_checkVal.infos[m_hal_gpio_st_pad_checkVal.infocount].offset =
            (u16)((m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_riu & 0x1FF) >> 2);
        m_hal_gpio_st_pad_checkVal.infos[m_hal_gpio_st_pad_checkVal.infocount].mask =
            m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_mask;
        m_hal_gpio_st_pad_checkVal.infos[m_hal_gpio_st_pad_checkVal.infocount].val    = 0;
        m_hal_gpio_st_pad_checkVal.infos[m_hal_gpio_st_pad_checkVal.infocount].regval = reg_val;
        m_hal_gpio_st_pad_checkVal.infocount++;
        return 1;
    }
    return 0;
}

s32 hal_gpio_pad_check_en_padmux(u32 pad_mode_id)
{
    u16 reg_val = 0;

    reg_val = _GPIO_R_WORD_MASK(m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_riu,
                                m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_mask);

    if (reg_val != m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_val)
    {
        m_hal_gpio_st_pad_checkVal.infos[m_hal_gpio_st_pad_checkVal.infocount].base =
            (u16)((m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_riu & 0xFFFF00) >> 9);
        m_hal_gpio_st_pad_checkVal.infos[m_hal_gpio_st_pad_checkVal.infocount].offset =
            (u16)((m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_riu & 0x1FF) >> 2);
        m_hal_gpio_st_pad_checkVal.infos[m_hal_gpio_st_pad_checkVal.infocount].mask =
            m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_mask;
        m_hal_gpio_st_pad_checkVal.infos[m_hal_gpio_st_pad_checkVal.infocount].val =
            m_hal_gpio_st_padmode_info_tbl[pad_mode_id].mode_val;
        m_hal_gpio_st_pad_checkVal.infos[m_hal_gpio_st_pad_checkVal.infocount].regval = reg_val;
        m_hal_gpio_st_pad_checkVal.infocount++;
        return 1;
    }
    return 0;
}

static void hal_gpio_pad_check_info_record(u32 pad_id, u16 index, u16 reg_val)
{
    m_hal_gpio_st_pad_checkVal.infos[m_hal_gpio_st_pad_checkVal.infocount].base =
        (u16)(m_hal_gpio_st_padmux_entry[pad_id].padmux[index].base >> 8);
    m_hal_gpio_st_pad_checkVal.infos[m_hal_gpio_st_pad_checkVal.infocount].offset =
        m_hal_gpio_st_padmux_entry[pad_id].padmux[index].offset;
    m_hal_gpio_st_pad_checkVal.infos[m_hal_gpio_st_pad_checkVal.infocount].mask =
        m_hal_gpio_st_padmux_entry[pad_id].padmux[index].mask;
    m_hal_gpio_st_pad_checkVal.infos[m_hal_gpio_st_pad_checkVal.infocount].val =
        m_hal_gpio_st_padmux_entry[pad_id].padmux[index].val;
    m_hal_gpio_st_pad_checkVal.infos[m_hal_gpio_st_pad_checkVal.infocount].regval = reg_val;
    m_hal_gpio_st_pad_checkVal.infocount++;
}

static s32 hal_gpio_pad_check_mode_general(u32 pad_id, u32 mode)
{
    u64 reg_addr     = 0;
    u16 reg_val      = 0;
    u8  mode_is_find = 0;
    u8  mode_is_err  = 0;
    u16 i, ext_item_id = 0;
    u16 no_pm_flag  = 0;
    u16 clr_ie_flag = 0;
    u16 clr_ie_id   = 0;

    for (i = 0; i < m_hal_gpio_st_padmux_entry[pad_id].size; i++)
    {
        if (pad_id == m_hal_gpio_st_padmux_entry[pad_id].padmux[i].pad_id)
        {
            reg_addr = _RIUA_16BIT(m_hal_gpio_st_padmux_entry[pad_id].padmux[i].base,
                                   m_hal_gpio_st_padmux_entry[pad_id].padmux[i].offset);

            if (mode == m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode)
            {
                reg_val = _GPIO_R_WORD_MASK(reg_addr, 0xFFFF);
                reg_val &= (m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mask);
                if (reg_val != m_hal_gpio_st_padmux_entry[pad_id].padmux[i].val) // CHECK Multi-Pad Mode
                {
                    mode_is_err++;

                    hal_gpio_pad_check_info_record(pad_id, i, reg_val);
                }

                mode_is_find = 1;
                if (m_hal_gpio_st_padmux_entry[pad_id].padmux[i].base == PADTOP_BANK)
                {
                    no_pm_flag = 1;
                }
                else
                {
                    no_pm_flag = 0;
                }
                if (((mode >= PINMUX_FOR_MIPI_TX_MODE_1) && (mode <= PINMUX_FOR_MIPI_RX_MODE_5))
                    || (pad_id >= PAD_EMMC_RST && pad_id <= PAD_EMMC_D7 && mode != PINMUX_FOR_EMMC8B_BOOT_MODE_1
                        && mode != PINMUX_FOR_EMMC4B_BOOT_MODE_1))
                {
                    clr_ie_flag = 1;
                }
                else
                {
                    clr_ie_flag = 0;
                }
#if (ENABLE_CHECK_ALL_PAD_CONFLICT == 0)
                break;
#endif
            }
            else if ((m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode >= PINMUX_FOR_QSPI_PAD_EXT_MODE5_1)
                     && (m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode <= PINMUX_FOR_QSPI_PAD_EXT_MODE0_1)
                     && mode != PINMUX_FOR_QSPI_MODE_0)
            {
                no_pm_flag  = 1;
                ext_item_id = i;
            }
            else
            {
                if ((m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode >= PINMUX_FOR_OUTP_RX0_CH0_IE_CLR_MODE_0)
                    && (m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode <= PINMUX_FOR_OUTN_CH4_IE_CLR_MODE_0))
                {
                    clr_ie_id = i;
                }
                if (pad_id >= PAD_EMMC_RST && pad_id <= PAD_EMMC_D7
                    && m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode != PINMUX_FOR_EMMC8B_BOOT_MODE_1
                    && m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode != PINMUX_FOR_EMMC4B_BOOT_MODE_1)
                {
                    clr_ie_id = i;
                }
                if ((mode == PINMUX_FOR_GPIO_MODE) && (!clr_ie_id)
                    && (m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode > PRIORITY_GREATER_GPIO))
                {
                    if ((m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode < PINMUX_FOR_PM_PAD_EXT_MODE14_1)
                        || (m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode > PINMUX_FOR_PM_PAD_EXT_MODE0_1))
                    {
                        continue;
                    }
                }

                reg_val = _GPIO_R_WORD_MASK(reg_addr, m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mask);
                if (reg_val == m_hal_gpio_st_padmux_entry[pad_id].padmux[i].val)
                {
                    mode_is_err++;

                    hal_gpio_pad_check_info_record(pad_id, i, reg_val);
                }
            }
            if ((m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode >= PINMUX_FOR_PM_PAD_EXT_MODE14_1)
                && (m_hal_gpio_st_padmux_entry[pad_id].padmux[i].mode <= PINMUX_FOR_PM_PAD_EXT_MODE0_1))
            {
                ext_item_id = i;
            }
        }
    }

    if (mode_is_find && ext_item_id && no_pm_flag)
    {
        // set external data mode
        reg_addr = _RIUA_16BIT(m_hal_gpio_st_padmux_entry[pad_id].padmux[ext_item_id].base,
                               m_hal_gpio_st_padmux_entry[pad_id].padmux[ext_item_id].offset);
        reg_val  = _GPIO_R_WORD_MASK(reg_addr, 0xFFFF);
        reg_val &= (m_hal_gpio_st_padmux_entry[pad_id].padmux[ext_item_id].mask);
        if (reg_val != m_hal_gpio_st_padmux_entry[pad_id].padmux[ext_item_id].val)
        {
            mode_is_err++;

            hal_gpio_pad_check_info_record(pad_id, ext_item_id, reg_val);
        }
    }

    if (clr_ie_id && clr_ie_flag)
    {
        // set external data mode
        reg_addr = _RIUA_16BIT(m_hal_gpio_st_padmux_entry[pad_id].padmux[clr_ie_id].base,
                               m_hal_gpio_st_padmux_entry[pad_id].padmux[clr_ie_id].offset);
        reg_val  = _GPIO_R_WORD_MASK(reg_addr, 0xFFFF);
        reg_val &= (m_hal_gpio_st_padmux_entry[pad_id].padmux[clr_ie_id].mask);
        if (reg_val != m_hal_gpio_st_padmux_entry[pad_id].padmux[clr_ie_id].val)
        {
            mode_is_err++;

            hal_gpio_pad_check_info_record(pad_id, clr_ie_id, reg_val);
        }
    }

    return (mode_is_find && !mode_is_err) ? 0 : 1;
}

s32 hal_gpio_pad_check_val(u32 pad_id, u32 mode)
{
    if (FALSE == hal_gpio_check_pin(pad_id))
    {
        return 1;
    }

    memset(&m_hal_gpio_st_pad_checkVal, 0, sizeof(m_hal_gpio_st_pad_checkVal));

    return hal_gpio_pad_check_mode_general(pad_id, mode);
}

u8 hal_gpio_pad_check_info_count(void)
{
    return m_hal_gpio_st_pad_checkVal.infocount;
}

void* hal_gpio_pad_check_info_get(u8 index)
{
    return (void*)&m_hal_gpio_st_pad_checkVal.infos[index];
}

u8 hal_gpio_padmux_to_val(u8* p_mode, u32* mode_to_val)
{
    u32 index;
    for (index = 0; index < (sizeof(m_hal_gpio_st_padmode_info_tbl) / sizeof(m_hal_gpio_st_padmode_info_tbl[0]));
         index++)
    {
        if (!strcmp((const char*)m_hal_gpio_st_padmode_info_tbl[index].pad_name, (const char*)p_mode))
        {
            *mode_to_val = index;
            return 0;
        }
    }
    return 1;
}

static u32 pad_id_list[GPIO_NR + 1] = {0};

u32* hal_gpio_padmdoe_to_padindex(u32 mode)
{
    u16 k     = 0;
    u16 i     = 0;
    u16 Count = 0;

    for (k = 0; k < sizeof(m_hal_gpio_st_padmux_entry) / sizeof(struct hal_gpio_st_padmux_entry); k++)
    {
        for (i = 0; i < m_hal_gpio_st_padmux_entry[k].size; i++)
        {
            if (mode == m_hal_gpio_st_padmux_entry[k].padmux[i].mode)
            {
                pad_id_list[Count] = m_hal_gpio_st_padmux_entry[k].padmux[i].pad_id;
                Count += 1;
            }
        }
    }
    pad_id_list[Count] = PAD_UNKNOWN;
    return pad_id_list;
}
