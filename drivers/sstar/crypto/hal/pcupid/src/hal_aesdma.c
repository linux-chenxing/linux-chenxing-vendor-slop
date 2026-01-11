/*
 * hal_aesdma.c- Sigmastar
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

#include "ms_platform.h"
#include "drv_miu.h"
#include "hal_aesdma.h"

#define BASE_RIU_ADDR_AESDMA (0x1F000000 + AESDMA_BASE_ADDR * 2)
#define CONFIG_SRAM_DUMMY_ACCESS_RSA
#define DUMMY_CNT_RST    1
#define DUMMY_CNT_COMMON 6

#define CONFIG_RIU_BASE_ADDRESS (MS_IO_OFFSET + 0x1f000000UL)

#define CONFIG_XIU_BASE_ADDRESS  0x1F600000
#define CONFIG_EMMC_BASE_ADDRESS 0x1FC00000

#define RIU               ((u16 volatile *)CONFIG_RIU_BASE_ADDRESS)
#define RIU8              ((unsigned char volatile *)CONFIG_RIU_BASE_ADDRESS)
#define XIU               ((unsigned int volatile *)CONFIG_XIU_BASE_ADDRESS)
#define XIU8              ((unsigned char volatile *)CONFIG_XIU_BASE_ADDRESS)
#define MIU_BASE          (0x40000000)
#define VIR_TO_PHY(x)     ((u32)(x)-MIU_BASE)
#define AESDMA_BASE_ADDR  (0x112200)
#define SHARNG_BASE_ADDR  (0x112200)
#define RSA_BASE_ADDR     (0x112200)
#define AESDMA2_BASE_ADDR (0x112E00)
#define RNG_BASE_ADDR     (0x112F00)
#define RNG_CLK_ADDR      (0x103F00)

#define RSA_SIGNATURE_LEN (256)

#define RSA_A_BASE_ADDR (0x00)
#define RSA_E_BASE_ADDR (0x80)
#define RSA_N_BASE_ADDR (0x100)
#define RSA_Z_BASE_ADDR (0x180)

#define SECURE_RSA_OUT_DRAM_ADDRESS (0x20109000)
#define SECURE_SHA_OUT_DRAM_ADDRESS (0x20109100)
#define SECURE_RSA_OUT_SRAM_ADDRESS (0x1FC03600)
#define SECURE_SHA_OUT_SRAM_ADDRESS (0x1FC03680)
#define SECURE_WB_FIFO_OUT_ADDRESS  (0x1FC01C00)

#define SHARNG_CTRL_SHA_SEL_SHA256    0x0200
#define SHARNG_CTRL_SHA_CLR           0x0040
#define SHARNG_CTRL_SHA_MSG_BLOCK_NUM 0x0001
#define SHARNG_CTRL_SHA_FIRE_ONCE     0x0001
#define SHARNG_CTRL_SHA_READY         0x0001
#define SHARNG_CTRL_SHA_RST           0x0080
#define SHARNG_CTRL_SHA_BUSY          0x0002
#define SHARNG_CTRL_WORK_MODE_MANUAL  0x4000
#define SHARNG_CTRL_SHA_INIT_HASH     0x2000
#define SHARNG_CTRL_SEL_SM3           0x0008
#define SHARNG_CTRL_SHA_SRC_IMI       0x0040
#define SHA_INT_CLR                   0x0040

#define RSA_INT_CLR                      0x0002
#define RSA_CTRL_RSA_RST                 0x0001
#define RSA_IND32_START                  0x0001
#define RSA_IND32_CTRL_DIRECTION_WRITE   0x0002
#define RSA_IND32_CTRL_ADDR_AUTO_INC     0x0004
#define RSA_IND32_CTRL_ACCESS_AUTO_START 0x0008
#define RSA_EXP_START                    0x0001
#define RSA_STATUS_RSA_BUSY              0x0001
#define RSA_STATUS_RSA_DONE              0x0002
#define RSA_SEL_HW_KEY                   0x0002
#define RSA_SEL_PUBLIC_KEY               0x0004

#define ECC_MODE_POINT_MULT         (0x4)
#define ECC_MODE_POINT_MULT_AND_ADD (0x5)
#define ECC_MODE_POINT_VERIFY       (0x6)

#define DMA_SECURE_CTRL_AES_SECURE_PROTECT 0x0001
#define DMA_SECURE_CTRL_AES_SECRET_KEY1    0x0020
#define DMA_SECURE_CTRL_AES_SECRET_KEY2    0x0040
#define DMA_SECURE_CTRL_WB2DMA_R_EN        0x0200
#define DMA_SECURE_CTRL_WB2DMA_W_EN        0x0100

#define AESDMA_CTRL_XIU_SEL_CA9  0x1000
#define AESDMA_CTRL_MIU_SEL_12M  0x8000
#define AESDMA_CTRL_SHA_FROM_IN  0x0100
#define AESDMA_CTRL_SHA_FROM_OUT 0x0200
#define AESDMA_CTRL_DMA_DONE     0x0001

#define AESDMA_CTRL_FILE_ST        0x0001
#define AESDMA_CTRL_FOUT_EN        0x0100
#define AESDMA_CTRL_CBC_MODE       0x2000
#define AESDMA_CTRL_CIPHER_DECRYPT 0x0200
#define AESDMA_CTRL_AES_EN         0x0100
#define AESDMA_CTRL_DES_EN         0x0004
#define AESDMA_CTRL_TDES_EN        0x0008
#define AESDMA_CTRL_SM4_EN         0x0100
#define AESDMA_CTRL_CHAINMODE_ECB  0x0000
#define AESDMA_CTRL_CHAINMODE_CTR  (0x0001 << 12)
#define AESDMA_CTRL_CHAINMODE_CBC  (0x0001 << 13)
#define AESDMA_CTRL_CHAINMODE_CLEAR \
    (~(AESDMA_CTRL_CHAINMODE_ECB | AESDMA_CTRL_CHAINMODE_CTR | AESDMA_CTRL_CHAINMODE_CBC))
#define AESDMA_CTRL_SW_RST         (0x0001 << 7)
#define AESDMA_USE_SECRET_KEY_MASK (0x0007 << 5)
#define AESDMA_USE_CIPHER_KEY      0x0000
#define AESDMA_USE_EFUSE_KEY       (0x0001 << 5)
#define AESDMA_USE_HW_KEY          (0x0002 << 5)

#define AESDMA_OTP_KEY_MAX            (8)
#define AESDMA_USE_OTP_KEY(id)        (id << 5)
#define AESDMA_KEY_OTP_EFUSE_KEY8     DRV_SKCIPHER_KEY_SEL_HW_8
#define AESDMA_KEY_OTP_EFUSE_USE_KEY8 (0x0001 << 10)
#define AESDMA_INT_CLR                (0x0001)
#define OFFSET_REG_ENG3_CTRL_S        0x77
#define KEY_LEN_AES128                0
#define KEY_LEN_AES192                0x00001000
#define KEY_LEN_AES256                0x00002000
#define KEY_LEN_MASK                  0x00003000

#define HAL_RNG_READY (1 << 15)

//***********************************************************************************************************
// Aesdma
//***********************************************************************************************************

#ifdef SUPPORT_DRV_AESDMA_MCG
void hal_aesdma_mcg_init(int enable)
{
    if (enable)
    {
        RIU[(AESDMA_BASE_ADDR + (0x50 << 1))] = RIU[(AESDMA_BASE_ADDR + (0x50 << 1))] | (1U << 1); // AES/DMA
        RIU[(AESDMA_BASE_ADDR + (0x07 << 1))] = RIU[(AESDMA_BASE_ADDR + (0x07 << 1))] | (1U << 4); // SHA
        RIU[(AESDMA_BASE_ADDR + (0x28 << 1))] = RIU[(AESDMA_BASE_ADDR + (0x28 << 1))] | (1U << 6); // RSA
#ifdef SUPPORT_DRV_AESDMA_SCA
        RIU[(AESDMA2_BASE_ADDR + (0x20 << 1))] = RIU[(AESDMA2_BASE_ADDR + (0x20 << 1))] | (1U << 14); // AES SCA
#endif
    }
    else
    {
        RIU[(AESDMA_BASE_ADDR + (0x50 << 1))] = RIU[(AESDMA_BASE_ADDR + (0x50 << 1))] & ~(1U << 1); // AES/DMA
        RIU[(AESDMA_BASE_ADDR + (0x07 << 1))] = RIU[(AESDMA_BASE_ADDR + (0x07 << 1))] & ~(1U << 4); // SHA
        RIU[(AESDMA_BASE_ADDR + (0x28 << 1))] = RIU[(AESDMA_BASE_ADDR + (0x28 << 1))] & ~(1U << 6); // RSA
#ifdef SUPPORT_DRV_AESDMA_SCA
        RIU[(AESDMA2_BASE_ADDR + (0x20 << 1))] = RIU[(AESDMA2_BASE_ADDR + (0x20 << 1))] & ~(1U << 14); // AES SCA
#endif
    }
}
#endif

#ifdef SUPPORT_DRV_AESDMA_PA
void hal_aesdma_pa_init(int enable)
{
    if (enable)
    {
        RIU[(AESDMA2_BASE_ADDR + (0x21 << 1))] = RIU[(AESDMA_BASE_ADDR + (0x21 << 1))] | (1U << 0); // AES/DMA
        RIU[(AESDMA2_BASE_ADDR + (0x21 << 1))] = RIU[(AESDMA_BASE_ADDR + (0x21 << 1))] | (1U << 1); // AES/DMA
    }
    else
    {
        RIU[(AESDMA2_BASE_ADDR + (0x21 << 1))] = RIU[(AESDMA_BASE_ADDR + (0x21 << 1))] & ~(1U << 0); // AES/DMA
        RIU[(AESDMA2_BASE_ADDR + (0x21 << 1))] = RIU[(AESDMA_BASE_ADDR + (0x21 << 1))] & ~(1U << 1); // AES/DMA
    }
}
#endif

#ifdef SUPPORT_DRV_AESDMA_SCA
void hal_aesdma_sca_init(int enable)
{
    if (enable)
    {
        if (RIU[(AESDMA2_BASE_ADDR + (0x24 << 1))] != 0x1)
        {
            RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] = (1 << 8);
            RIU[(AESDMA_BASE_ADDR + (0x50 << 1))] = RIU[(AESDMA_BASE_ADDR + (0x50 << 1))] | (AESDMA_CTRL_SW_RST);
            // reset done bit 7f[4], wait for aes reset done
            while ((RIU[(AESDMA_BASE_ADDR + (0x7f << 1))] & 0x10) != 0x10)
            {
                ;
            }
            RIU[(AESDMA_BASE_ADDR + (0x50 << 1))] = RIU[(AESDMA_BASE_ADDR + (0x50 << 1))] & (~AESDMA_CTRL_SW_RST);

            while (RIU[(AESDMA2_BASE_ADDR + (0x24 << 1))] != 0x1)
            {
                ;
            }

            RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] = 0x0;
        }
        // Enable sca function used with default value
        RIU[(AESDMA2_BASE_ADDR + (0x20 << 1))] = 0x0021;
    }
    else
    {
        // Disable sca function
        RIU[(AESDMA2_BASE_ADDR + (0x20 << 1))] = 0x8300;
    }
}
#endif

u16 hal_aesdma_dummy_read(u16 u16Index, u8 dummy)
{
    u8  i;
    u16 data = 0;
    for (i = 0; i < dummy; i++)
    {
        data = RIU[AESDMA_BASE_ADDR + (u16Index << 1)];
    }
    return data;
}

//***********************************************************************************************************
// Skcipher
//***********************************************************************************************************

#ifdef SUPPORT_DRV_SKCIPHER_MULTIPLE_ROUND
void hal_skcipher_multi_round(u8 u8multiple_num)
{
    RIU[(AESDMA_BASE_ADDR + (0x77 << 1))] = RIU[(AESDMA_BASE_ADDR + (0x77 << 1))] | ((u8multiple_num & 0x3) << 14);
}
#endif

void hal_skcipher_set_int_enable(u8 enable)
{
    if (enable)
    {
        RIU[(AESDMA_BASE_ADDR + (0x5e << 1))] = ((RIU[(AESDMA_BASE_ADDR + (0x5e << 1))]) | (1 << 7));
    }
    else
    {
        RIU[(AESDMA_BASE_ADDR + (0x5e << 1))] = ((RIU[(AESDMA_BASE_ADDR + (0x5e << 1))]) & ~(1 << 7));
    }
}

void hal_skcipher_set_xiu_length(u64 u32Size)
{
    unsigned int value;
    value = (RIU[(AESDMA_BASE_ADDR + (0x5A << 1))]) & 0xF0FF;

    // AESDMA XIU length (byte):54~55
    RIU[(AESDMA_BASE_ADDR + (0x54 << 1))] = (u16)((0x0000ffff) & (u32Size));
    RIU[(AESDMA_BASE_ADDR + (0x55 << 1))] = (u16)(((0xffff0000) & (u32Size)) >> 16);
    RIU[(AESDMA_BASE_ADDR + (0x5A << 1))] = value | ((((u32Size) >> 32) & 0xf) << 8);
}

void hal_skcipher_use_aes_key(u16 u32KeySel)
{
    // AESDMA using key
    if (u32KeySel != AESDMA_KEY_OTP_EFUSE_KEY8)
    {
        RIU[(AESDMA_BASE_ADDR + (0x79 << 1))] =
            (((RIU[(AESDMA_BASE_ADDR + (0x79 << 1))]) & (~(AESDMA_USE_SECRET_KEY_MASK | AESDMA_KEY_OTP_EFUSE_USE_KEY8)))
             | AESDMA_USE_OTP_KEY(u32KeySel));
    }
    else
    {
        RIU[(AESDMA_BASE_ADDR + (0x79 << 1))] =
            (((RIU[(AESDMA_BASE_ADDR + (0x79 << 1))]) & (~AESDMA_USE_SECRET_KEY_MASK)) | AESDMA_KEY_OTP_EFUSE_USE_KEY8);
    }
}

void hal_skcipher_use_hw_key(u16 u32KeySel)
{
    if (u32KeySel < AESDMA_KEY_OTP_EFUSE_KEY8)
    {
        RIU[(AESDMA_BASE_ADDR + (0x79 << 1))] =
            (((RIU[(AESDMA_BASE_ADDR + (0x79 << 1))]) & (~(AESDMA_USE_SECRET_KEY_MASK | AESDMA_KEY_OTP_EFUSE_USE_KEY8)))
             | AESDMA_USE_OTP_KEY(u32KeySel));
    }
    else
    {
        RIU[(AESDMA_BASE_ADDR + (0x79 << 1))] =
            (((RIU[(AESDMA_BASE_ADDR + (0x79 << 1))]) & (~AESDMA_USE_SECRET_KEY_MASK)) | AESDMA_KEY_OTP_EFUSE_USE_KEY8);
    }
}

void hal_skcipher_use_efuse_key(void)
{
    RIU[(AESDMA_BASE_ADDR + (0x79 << 1))] =
        (((RIU[(AESDMA_BASE_ADDR + (0x79 << 1))]) & (~AESDMA_USE_SECRET_KEY_MASK)) | AESDMA_USE_EFUSE_KEY);
}

void hal_skcipher_use_cipher_key(void)
{
    RIU[(AESDMA_BASE_ADDR + (0x79 << 1))] =
        (((RIU[(AESDMA_BASE_ADDR + (0x79 << 1))]) & (~AESDMA_USE_SECRET_KEY_MASK)) | AESDMA_USE_CIPHER_KEY);
}

void hal_skcipher_cipher_encrypt(void)
{
    RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] = ((RIU[(AESDMA_BASE_ADDR + (0x51 << 1))]) & (~AESDMA_CTRL_CIPHER_DECRYPT));
}

void hal_skcipher_cipher_decrypt(void)
{
    RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] = ((RIU[(AESDMA_BASE_ADDR + (0x51 << 1))]) | (AESDMA_CTRL_CIPHER_DECRYPT));
}

u16 hal_skcipher_set_op_dir(drv_skcipher_op_dir op_dir)
{
    switch (op_dir)
    {
        case DRV_SKCIPHER_OP_DIR_ENCRYPT:
            RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] =
                ((RIU[(AESDMA_BASE_ADDR + (0x51 << 1))]) & (~AESDMA_CTRL_CIPHER_DECRYPT));
            break;

        case DRV_SKCIPHER_OP_DIR_DECRYPT:
            RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] =
                ((RIU[(AESDMA_BASE_ADDR + (0x51 << 1))]) | (AESDMA_CTRL_CIPHER_DECRYPT));
            break;
        default:
            return DRV_AESDMA_FAIL;
    }
    return DRV_AESDMA_SUCCESS;
}

u16 hal_skcipher_set_alg_type(drv_skcipher_alg_type alg_type)
{
    switch (alg_type)
    {
        case DRV_SKCIPHER_ALG_TYPE_AES:
            RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] = ((RIU[(AESDMA_BASE_ADDR + (0x51 << 1))]) | AESDMA_CTRL_AES_EN);
            break;
        case DRV_SKCIPHER_ALG_TYPE_DES:
            RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] = ((RIU[(AESDMA_BASE_ADDR + (0x51 << 1))]) | AESDMA_CTRL_DES_EN);
            break;
        case DRV_SKCIPHER_ALG_TYPE_TDES:
            RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] = ((RIU[(AESDMA_BASE_ADDR + (0x51 << 1))]) | AESDMA_CTRL_TDES_EN);
            break;
        case DRV_SKCIPHER_ALG_TYPE_SM4:
            RIU[(AESDMA_BASE_ADDR + (0x5d << 1))] = ((RIU[(AESDMA_BASE_ADDR + (0x5d << 1))]) | AESDMA_CTRL_SM4_EN);
            break;
        default:
            return DRV_AESDMA_FAIL;
    }
    return DRV_AESDMA_SUCCESS;
}

void hal_skcipher_file_out_enable(u8 u8FileOutEnable)
{
    // AESDMA fout_en
    if (u8FileOutEnable == 1)
    {
        RIU[(AESDMA_BASE_ADDR + (0x50 << 1))] = ((RIU[(AESDMA_BASE_ADDR + (0x50 << 1))]) | AESDMA_CTRL_FOUT_EN);
        /*MCM*/
        // RIU[(AESDMA_BASE_ADDR+(0x50<<1))]= ((RIU[(AESDMA_BASE_ADDR+(0x50<<1))]) | 0x1000);
        // RIU[(AESDMA_BASE_ADDR+(0x77<<1))]= ((RIU[(AESDMA_BASE_ADDR+(0x77<<1))]) | 0x003F);
    }
    else
    {
        RIU[(AESDMA_BASE_ADDR + (0x50 << 1))] = ((RIU[(AESDMA_BASE_ADDR + (0x50 << 1))]) & (~AESDMA_CTRL_FOUT_EN));
    }
}

void hal_skcipher_set_filein_addr(u64 u32addr)
{
    unsigned int value;
    value = (RIU[(AESDMA_BASE_ADDR + (0x5A << 1))]) & 0xFFF0;
    // u32addr = u32addr & (~0xF0000000); //mask bit to avoid MIU/IMI wrap

    // SHA_SetLength:5c~5d(sha_message_length)
    RIU[(AESDMA_BASE_ADDR + (0x52 << 1))] = (u16)((0x0000ffff) & (u32addr));
    RIU[(AESDMA_BASE_ADDR + (0x53 << 1))] = (u16)(((0xffff0000) & (u32addr)) >> 16);
    RIU[(AESDMA_BASE_ADDR + (0x5A << 1))] = value | (((u32addr) >> 32) & 0xf);
}

void hal_skcipher_set_fileout_addr(u64 u32addr, u32 u32Size)
{
    unsigned int value1, value2;

    value1 = (RIU[(AESDMA_BASE_ADDR + (0x5B << 1))]) & 0xFFF0;
    // u32addr = u32addr & (~0xF0000000); //mask bit to avoid MIU/IMI wrap

    // SHA_SetLength:5c~5d(sha_message_length)
    RIU[(AESDMA_BASE_ADDR + (0x56 << 1))] = (u16)((0x0000ffff) & (u32addr));
    RIU[(AESDMA_BASE_ADDR + (0x57 << 1))] = (u16)(((0xffff0000) & (u32addr)) >> 16);
    RIU[(AESDMA_BASE_ADDR + (0x5B << 1))] = value1 | (((u32addr) >> 32) & 0xf);

    value2                                = (RIU[(AESDMA_BASE_ADDR + (0x5B << 1))]) & 0xF0FF;
    RIU[(AESDMA_BASE_ADDR + (0x58 << 1))] = (u16)((0x0000ffff) & (u32addr + u32Size - 1));
    RIU[(AESDMA_BASE_ADDR + (0x59 << 1))] = (u16)(((0xffff0000) & (u32addr + u32Size - 1)) >> 16);
    RIU[(AESDMA_BASE_ADDR + (0x5B << 1))] = value2 | ((((u32addr) >> 32) & 0xf) << 8);
}

void hal_skcipher_set_cipher_key(u16 *pu16Key, u32 len)
{
    int i;

    CLRREG16(BASE_RIU_ADDR_AESDMA + ((OFFSET_REG_ENG3_CTRL_S) << 2), 0x800);

    for (i = 0; i < 8; i++)
    {
        RIU[(AESDMA_BASE_ADDR + ((0x67 - i) << 1))] = ((pu16Key[i] & 0x00FF) << 8) | ((pu16Key[i] & 0xFF00) >> 8);
    }

    if (len == DRV_SKCIPHER_KEY_LEN_192)
    {
        SETREG16(BASE_RIU_ADDR_AESDMA + ((OFFSET_REG_ENG3_CTRL_S) << 2), 0x800);
        for (i = 0; i < 4; i++)
        {
            RIU[(AESDMA_BASE_ADDR + ((0x67 - i) << 1))] =
                ((pu16Key[i + 8] & 0x00FF) << 8) | ((pu16Key[i + 8] & 0xFF00) >> 8);
        }
        for (i = 4; i < 8; i++)
        {
            RIU[(AESDMA_BASE_ADDR + ((0x67 - i) << 1))] = 0;
        }
    }
    else if (len == DRV_SKCIPHER_KEY_LEN_256)
    {
        SETREG16(BASE_RIU_ADDR_AESDMA + ((OFFSET_REG_ENG3_CTRL_S) << 2), 0x800);
        for (i = 0; i < 8; i++)
        {
            RIU[(AESDMA_BASE_ADDR + ((0x67 - i) << 1))] =
                ((pu16Key[i + 8] & 0x00FF) << 8) | ((pu16Key[i + 8] & 0xFF00) >> 8);
        }
    }
}

void hal_skcipher_set_iv(u16 *pu16IV)
{
    int i;

    for (i = 0; i < 8; i++)
    {
        RIU[(AESDMA_BASE_ADDR + ((0x6F - i) << 1))] = ((pu16IV[i] & 0x00FF) << 8) | ((pu16IV[i] & 0xFF00) >> 8);
    }
}

void hal_skcipher_set_chain_mode_ecb(void)
{
    RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] =
        (RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] & AESDMA_CTRL_CHAINMODE_CLEAR) | AESDMA_CTRL_CHAINMODE_ECB;
}

void hal_skcipher_set_chain_mode_ctr(void)
{
    RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] =
        (RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] & AESDMA_CTRL_CHAINMODE_CLEAR) | AESDMA_CTRL_CHAINMODE_CTR;
}

void hal_skcipher_set_chain_mode_cbc(void)
{
    RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] =
        (RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] & AESDMA_CTRL_CHAINMODE_CLEAR) | AESDMA_CTRL_CHAINMODE_CBC;
}

void hal_skcipher_reset(void)
{
    int i;

    RIU[(AESDMA_BASE_ADDR + (0x50 << 1))] = RIU[(AESDMA_BASE_ADDR + (0x50 << 1))] | (AESDMA_CTRL_SW_RST);
    hal_aesdma_dummy_read(0x50, DUMMY_CNT_RST);
    // reset done bit 7f[4], wait for aes reset done
    while ((RIU[(AESDMA_BASE_ADDR + (0x7f << 1))] & 0x10) != 0x10)
    {
        ;
    }
    RIU[(AESDMA_BASE_ADDR + (0x50 << 1))] = RIU[(AESDMA_BASE_ADDR + (0x50 << 1))] & (~AESDMA_CTRL_SW_RST);
    RIU[(AESDMA_BASE_ADDR + (0x79 << 1))] = 0;
    RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] = 0;
    RIU[(AESDMA_BASE_ADDR + (0x52 << 1))] = 0;
    RIU[(AESDMA_BASE_ADDR + (0x53 << 1))] = 0;
    RIU[(AESDMA_BASE_ADDR + (0x54 << 1))] = 0;
    RIU[(AESDMA_BASE_ADDR + (0x55 << 1))] = 0;
    RIU[(AESDMA_BASE_ADDR + (0x56 << 1))] = 0;
    RIU[(AESDMA_BASE_ADDR + (0x57 << 1))] = 0;
    RIU[(AESDMA_BASE_ADDR + (0x58 << 1))] = 0;
    RIU[(AESDMA_BASE_ADDR + (0x59 << 1))] = 0;
    RIU[(AESDMA_BASE_ADDR + (OFFSET_REG_ENG3_CTRL_S << 1))] = 0;
    RIU[(AESDMA_BASE_ADDR + (0x79 << 1))] =
        (((RIU[(AESDMA_BASE_ADDR + (0x79 << 1))]) & (~AESDMA_USE_SECRET_KEY_MASK)) | AESDMA_USE_CIPHER_KEY);
    RIU[(AESDMA_BASE_ADDR + (0x5d << 1))] = ((RIU[(AESDMA_BASE_ADDR + (0x5d << 1))]) & (~(0x1 << 5 | 0x1 << 4)));
    RIU[(AESDMA_BASE_ADDR + (0x5d << 1))] = ((RIU[(AESDMA_BASE_ADDR + (0x5d << 1))]) & (~AESDMA_CTRL_SM4_EN));
    RIU[(AESDMA_BASE_ADDR + (OFFSET_REG_ENG3_CTRL_S << 1))] =
        (((RIU[(AESDMA_BASE_ADDR + (OFFSET_REG_ENG3_CTRL_S << 1))]) & ~KEY_LEN_MASK) | KEY_LEN_AES128);
#ifdef SUPPORT_DRV_SKCIPHER_MULTIPLE_ROUND
    RIU[(AESDMA_BASE_ADDR + (0x77 << 1))] = (u16)(RIU[(AESDMA_BASE_ADDR + (0x77 << 1))] & ((~0x3) << 14));
#endif

    for (i = 0; i < 8; i++)
    {
        RIU[(AESDMA_BASE_ADDR + ((0x67 - i) << 1))] = 0;
    }
    for (i = 0; i < 8; i++)
    {
        RIU[(AESDMA_BASE_ADDR + ((0x6F - i) << 1))] = 0;
    }
    sstar_miu_module_reset("AESDMA", 0);
    sstar_miu_module_reset("AESDMA", 1);
}

void hal_skcipher_start(u8 u8AESDMAStart)
{
    int i = 0;
    // AESDMA file start
    if (u8AESDMAStart == 1)
    {
        RIU[(AESDMA_BASE_ADDR + (0x50 << 1))] = ((RIU[(AESDMA_BASE_ADDR + (0x50 << 1))]) | (AESDMA_CTRL_FILE_ST));
        RIU[(AESDMA_BASE_ADDR + (0x50 << 1))] = ((RIU[(AESDMA_BASE_ADDR + (0x50 << 1))]) & (~AESDMA_CTRL_FILE_ST));
    }
    else
    {
        RIU[(AESDMA_BASE_ADDR + (0x50 << 1))] = ((RIU[(AESDMA_BASE_ADDR + (0x50 << 1))]) & (~AESDMA_CTRL_FILE_ST));
    }
    /*
     * Phenomena: when open AESDMA MCG or miupll clk too low(200M). sm4 will failure of probability
     * rootcause: After mcg is enabled and sm4 is enabled, wait for dma_done after the internal dma clk starts
     * patch: Polling AESDMA Done and Waiting time for reading the register five times
     */
    while (hal_skcipher_done() && (i <= 25))
    {
        i++;
        hal_aesdma_dummy_read(0x50, DUMMY_CNT_COMMON);
    }
}

u16 hal_skcipher_get_status(void)
{
    return RIU[(AESDMA_BASE_ADDR + (0x7F << 1))];
}

u16 hal_skcipher_set_op_mode(drv_skcipher_op_mode op_mode)
{
    switch (op_mode)
    {
        case DRV_SKCIPHER_OP_MODE_ECB:
            RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] =
                (RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] & AESDMA_CTRL_CHAINMODE_CLEAR) | AESDMA_CTRL_CHAINMODE_ECB;
            break;
        case DRV_SKCIPHER_OP_MODE_CBC:
            RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] =
                (RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] & AESDMA_CTRL_CHAINMODE_CLEAR) | AESDMA_CTRL_CHAINMODE_CBC;
            break;
        case DRV_SKCIPHER_OP_MODE_CTR:
            RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] =
                (RIU[(AESDMA_BASE_ADDR + (0x51 << 1))] & AESDMA_CTRL_CHAINMODE_CLEAR) | AESDMA_CTRL_CHAINMODE_CTR;
            break;
        default:
            return DRV_AESDMA_FAIL;
    }
    return DRV_AESDMA_SUCCESS;
}

u16 hal_skcipher_set_key_sel(drv_skcipher_key_sel key_sel)
{
    // key_sel mapping
    u16 reg_val = 0;
    switch (key_sel)
    {
        case DRV_SKCIPHER_KEY_SEL_SW:
            reg_val = 0;
            break;
        case DRV_SKCIPHER_KEY_SEL_HW_1:
            reg_val = 1 << 5;
            break;
        case DRV_SKCIPHER_KEY_SEL_HW_2:
            reg_val = 2 << 5;
            break;
        case DRV_SKCIPHER_KEY_SEL_HW_3:
            reg_val = 3 << 5;
            break;
        case DRV_SKCIPHER_KEY_SEL_HW_4:
            reg_val = 4 << 5;
            break;
        case DRV_SKCIPHER_KEY_SEL_HW_5:
            reg_val = 5 << 5;
            break;
        case DRV_SKCIPHER_KEY_SEL_HW_6:
            reg_val = 6 << 5;
            break;
        case DRV_SKCIPHER_KEY_SEL_HW_7:
            reg_val = 7 << 5;
            break;
        case DRV_SKCIPHER_KEY_SEL_HW_8:
            reg_val = 1 << 10;
            break;
        default:
            return DRV_AESDMA_FAIL;
    }
    RIU[(AESDMA_BASE_ADDR + (0x79 << 1))] =
        (((RIU[(AESDMA_BASE_ADDR + (0x79 << 1))]) & (~(AESDMA_USE_SECRET_KEY_MASK | AESDMA_KEY_OTP_EFUSE_USE_KEY8)))
         | reg_val);

    return DRV_AESDMA_SUCCESS;
}

u16 hal_skcipher_set_key_len(drv_skcipher_key_len key_len)
{
    u16 reg_val = 0;
    switch (key_len)
    {
        case DRV_SKCIPHER_KEY_LEN_64:
        case DRV_SKCIPHER_KEY_LEN_128:
            reg_val = KEY_LEN_AES128;
            break;
        case DRV_SKCIPHER_KEY_LEN_192:
            reg_val = KEY_LEN_AES192;
            break;
        case DRV_SKCIPHER_KEY_LEN_256:
            reg_val = KEY_LEN_AES256;
            break;
        default:
            return DRV_AESDMA_FAIL;
            break;
    }
    RIU[(AESDMA_BASE_ADDR + (OFFSET_REG_ENG3_CTRL_S << 1))] =
        ((RIU[(AESDMA_BASE_ADDR + (OFFSET_REG_ENG3_CTRL_S << 1))]) & ~KEY_LEN_MASK) | reg_val;
    return DRV_AESDMA_SUCCESS;
}

u16 hal_skcipher_done(void)
{
    return (hal_skcipher_get_status() & AESDMA_CTRL_DMA_DONE) == AESDMA_CTRL_DMA_DONE;
}

void hal_skcipher_clear_int(void)
{
    // RSA interrupt clear
    RIU[(RSA_BASE_ADDR + (0x5e << 1))] = ((RIU[(RSA_BASE_ADDR + (0x5e << 1))]) | (AESDMA_INT_CLR));
    RIU[(RSA_BASE_ADDR + (0x5e << 1))] = ((RIU[(RSA_BASE_ADDR + (0x5e << 1))]) & ~(AESDMA_INT_CLR));
}

//***********************************************************************************************************
// Hash
//***********************************************************************************************************

void hal_hash_set_address(u64 u32Address)
{
    u32 value;
    /**/
    // u32Address = u32Address & (~0xF0000000); //mask bit to avoid MIU/IMI wrap

    RIU[(SHARNG_BASE_ADDR + (0x0E << 1))] = 0x80;

    value = (RIU[(SHARNG_BASE_ADDR + (0x0E << 1))]) & 0xF0FF;

    // SHA_SetLength:5c~5d(sha_message_length)
    RIU[(SHARNG_BASE_ADDR + (0x0A << 1))] = (u16)((0x0000ffff) & (u32Address));
    RIU[(SHARNG_BASE_ADDR + (0x0B << 1))] = (u16)(((0xffff0000) & (u32Address)) >> 16);
    RIU[(SHARNG_BASE_ADDR + (0x0E << 1))] = (u16)(value | ((((u32Address) >> 32) & 0xf) << 8));

    // Bypass scatter & gather address
    RIU[(SHARNG_BASE_ADDR + (0x08 << 1))] = ((RIU[(SHARNG_BASE_ADDR + (0x08 << 1))]) | (1 << 11));
}

void hal_hash_set_length(u32 u32Size)
{
    // SHA_SetLength:5c~5d(sha_message_length)
    RIU[(SHARNG_BASE_ADDR + (0x0C << 1))] = (u16)((0x0000ffff) & (u32Size));
    RIU[(SHARNG_BASE_ADDR + (0x0D << 1))] = (u16)(((0xffff0000) & (u32Size)) >> 16);
}

void hal_hash_manual_mode(u8 bManualMode)
{
    if (bManualMode == 1)
    {
        RIU[(SHARNG_BASE_ADDR + (0x08 << 1))] =
            ((RIU[(SHARNG_BASE_ADDR + (0x08 << 1))]) | (SHARNG_CTRL_WORK_MODE_MANUAL));
    }
    else
    {
        RIU[(SHARNG_BASE_ADDR + (0x08 << 1))] =
            ((RIU[(SHARNG_BASE_ADDR + (0x08 << 1))]) & (~SHARNG_CTRL_WORK_MODE_MANUAL));
    }
}

u16 hal_hash_get_status(void)
{
    return (RIU[(SHARNG_BASE_ADDR + (0x0F << 1))]);
}

void hal_hash_clear_reset(void)
{
    // clear alg_type setting
    RIU[(SHARNG_BASE_ADDR + (0x08 << 1))] = ((RIU[(SHARNG_BASE_ADDR + (0x08 << 1))]) & (~SHARNG_CTRL_SHA_SEL_SHA256));
    RIU[(SHARNG_BASE_ADDR + (0x07 << 1))] = ((RIU[(SHARNG_BASE_ADDR + (0x07 << 1))]) & (~SHARNG_CTRL_SEL_SM3));

    // Set "1" to idle state after reg_read_sha_ready = 1
    RIU[(SHARNG_BASE_ADDR + (0x08 << 1))] = ((RIU[(SHARNG_BASE_ADDR + (0x08 << 1))]) & (~SHARNG_CTRL_SHA_FIRE_ONCE));
    RIU[(SHARNG_BASE_ADDR + (0x08 << 1))] = ((RIU[(SHARNG_BASE_ADDR + (0x08 << 1))]) & (~SHARNG_CTRL_SHA_CLR));
    RIU[(SHARNG_BASE_ADDR + (0x08 << 1))] = ((RIU[(SHARNG_BASE_ADDR + (0x08 << 1))]) | (SHARNG_CTRL_SHA_CLR));

    RIU[(SHARNG_BASE_ADDR + (0x0F << 1))] = ((RIU[(SHARNG_BASE_ADDR + (0x0F << 1))]) & (~SHARNG_CTRL_SHA_BUSY));
    // SHA_Reset
    RIU[SHARNG_BASE_ADDR + (0x08 << 1)] = (RIU[SHARNG_BASE_ADDR + (0x08 << 1)] | (SHARNG_CTRL_SHA_RST));
    hal_aesdma_dummy_read(0x08, DUMMY_CNT_RST);
    RIU[SHARNG_BASE_ADDR + (0x08 << 1)] = (RIU[SHARNG_BASE_ADDR + (0x08 << 1)] & (~SHARNG_CTRL_SHA_RST));

    // Clear reg_dma4_ctrl_s
    RIU[SHARNG_BASE_ADDR + (0x5d << 1)] = (RIU[SHARNG_BASE_ADDR + (0x5d << 1)] & (~SHARNG_CTRL_SHA_SRC_IMI));

    // clear manual mode bit
    RIU[(SHARNG_BASE_ADDR + (0x08 << 1))] = ((RIU[(SHARNG_BASE_ADDR + (0x08 << 1))]) & (~SHARNG_CTRL_WORK_MODE_MANUAL));

    // clear init hash mode bit
    RIU[(SHARNG_BASE_ADDR + (0x08 << 1))] = ((RIU[(SHARNG_BASE_ADDR + (0x08 << 1))]) & (~SHARNG_CTRL_SHA_INIT_HASH));

    sstar_miu_module_reset("AESDMA", 0);
    sstar_miu_module_reset("AESDMA", 1);
}

void hal_hash_start(void)
{
    RIU[(SHARNG_BASE_ADDR + (0x08 << 1))] = ((RIU[(SHARNG_BASE_ADDR + (0x08 << 1))]) | (SHARNG_CTRL_SHA_FIRE_ONCE));
}

void hal_hash_read_out(u32 *u32Buf)
{
    u32 index;

    // SHA_Out
    for (index = 0; index < 16; index++)
    {
        *((u16 *)u32Buf + index) = RIU[(SHARNG_BASE_ADDR + (0x10 << 1) + index * 2)];
    }
}

void hal_hash_set_init_hash_mode(u8 uMode)
{
    if (uMode)
    {
        RIU[(SHARNG_BASE_ADDR + (0x08 << 1))] = ((RIU[(SHARNG_BASE_ADDR + (0x08 << 1))]) | (SHARNG_CTRL_SHA_INIT_HASH));
    }
    else
    {
        RIU[(SHARNG_BASE_ADDR + (0x08 << 1))] =
            ((RIU[(SHARNG_BASE_ADDR + (0x08 << 1))]) & (~SHARNG_CTRL_SHA_INIT_HASH));
    }
}

void hal_hash_write_init_value(u32 *u32Buf)
{
    u32 index;
#ifdef CONFIG_SRAM_DUMMY_ACCESS_SHA
    __attribute__((unused)) u16 dummy;
#endif

    // SHA_Out
    for (index = 0; index < 16; index++)
    {
        RIU[(SHARNG_BASE_ADDR + (0x10 << 1) + index * 2)] = *((u16 *)u32Buf + index);
#ifdef CONFIG_SRAM_DUMMY_ACCESS_SHA
        dummy = RIU[(SHARNG_BASE_ADDR + (0x10 << 1) + index * 2)];
#endif
    }
}

u32 hal_hash_read_word_cnt(void)
{
    return RIU[(SHARNG_BASE_ADDR + (0x2E << 1))] | (RIU[(SHARNG_BASE_ADDR + (0x2F << 1))] << 16);
}

void hal_hash_write_word_cnt(u32 u32Val)
{
    RIU[(SHARNG_BASE_ADDR + (0x2E << 1))] = (u16)(u32Val & 0xFFFF);
    RIU[(SHARNG_BASE_ADDR + (0x2F << 1))] = (u16)(u32Val >> 16);
}

u8 hal_hash_set_alg_type(drv_hash_alg_type alg_type)
{
    switch (alg_type)
    {
        case DRV_HASH_ALG_TYPE_SHA1:
            RIU[(SHARNG_BASE_ADDR + (0x08 << 1))] =
                ((RIU[(SHARNG_BASE_ADDR + (0x08 << 1))]) & (~SHARNG_CTRL_SHA_SEL_SHA256));
            break;
        case DRV_HASH_ALG_TYPE_SHA256:
            RIU[(SHARNG_BASE_ADDR + (0x08 << 1))] =
                ((RIU[(SHARNG_BASE_ADDR + (0x08 << 1))]) | (SHARNG_CTRL_SHA_SEL_SHA256));
            break;
        case DRV_HASH_ALG_TYPE_SM3:
            RIU[(SHARNG_BASE_ADDR + (0x07 << 1))] = ((RIU[(SHARNG_BASE_ADDR + (0x07 << 1))]) | (SHARNG_CTRL_SEL_SM3));
            break;
        default:
            return DRV_AESDMA_FAIL;
    }
    return DRV_AESDMA_SUCCESS;
}

u8 hal_hash_set_work_mode(drv_hash_work_mode hash_type)
{
    switch (hash_type)
    {
        case DRV_HASH_WORK_MODE_AUTO:
            RIU[(SHARNG_BASE_ADDR + (0x08 << 1))] =
                ((RIU[(SHARNG_BASE_ADDR + (0x08 << 1))]) & (~SHARNG_CTRL_WORK_MODE_MANUAL));
            break;
        case DRV_HASH_WORK_MODE_MANUAL:
            RIU[(SHARNG_BASE_ADDR + (0x08 << 1))] =
                ((RIU[(SHARNG_BASE_ADDR + (0x08 << 1))]) | (SHARNG_CTRL_WORK_MODE_MANUAL));
            break;
        default:
            return DRV_AESDMA_FAIL;
    }
    return DRV_AESDMA_SUCCESS;
}

u8 hal_hash_done(void)
{
    return (hal_hash_get_status() & SHARNG_CTRL_SHA_READY) == SHARNG_CTRL_SHA_READY;
}

void hal_hash_set_int_enable(u8 enable)
{
    if (enable)
    {
        RIU[(SHARNG_BASE_ADDR + (0x08 << 1))] = ((RIU[(SHARNG_BASE_ADDR + (0x08 << 1))]) | (1 << 8));
    }
    else
    {
        RIU[(SHARNG_BASE_ADDR + (0x08 << 1))] = ((RIU[(SHARNG_BASE_ADDR + (0x08 << 1))]) & ~(1 << 8));
    }
}

void hal_hash_clear_int(void)
{
    // RSA interrupt clear
    RIU[(RSA_BASE_ADDR + (0x8 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x8 << 1))]) & ~(SHA_INT_CLR));
    RIU[(RSA_BASE_ADDR + (0x8 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x8 << 1))]) | (SHA_INT_CLR));
}

//***********************************************************************************************************
// Akcipher
//***********************************************************************************************************

void hal_akcipher_clear_int(void)
{
    // RSA interrupt clear
    RIU[(RSA_BASE_ADDR + (0x27 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x27 << 1))]) | (RSA_INT_CLR));
    RIU[(RSA_BASE_ADDR + (0x27 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x27 << 1))]) & ~(RSA_INT_CLR));
}

void hal_akcipher_reset(void)
{
    // clear rsa key settings
    RIU[(RSA_BASE_ADDR + (0x28 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x28 << 1))]) & (~(0x7f << 8)));
    RIU[(RSA_BASE_ADDR + (0x28 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x28 << 1))]) & (~RSA_SEL_HW_KEY));
    RIU[(RSA_BASE_ADDR + (0x28 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x28 << 1))]) & (~RSA_SEL_PUBLIC_KEY));

    // RSA Rst
    RIU[(RSA_BASE_ADDR + (0x28 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x28 << 1))]) | (RSA_CTRL_RSA_RST));
    hal_aesdma_dummy_read(0x28, DUMMY_CNT_RST);
    RIU[(RSA_BASE_ADDR + (0x28 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x28 << 1))]) & (~RSA_CTRL_RSA_RST));

    // wait RSA RST Done
    while ((RIU[(RSA_BASE_ADDR + (0x29 << 1))] & 0x4) == 0x4)
    {
        ;
    }
}

void hal_akcipher_ind32_ctrl(u8 u8dirction)
{
    //[1] reg_ind32_direction 0: Read. 1: Write
    if (u8dirction == 1)
    {
        RIU[(RSA_BASE_ADDR + (0x21 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x21 << 1))]) | (RSA_IND32_CTRL_DIRECTION_WRITE));
    }
    else
    {
        RIU[(RSA_BASE_ADDR + (0x21 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x21 << 1))]) & (~RSA_IND32_CTRL_DIRECTION_WRITE));
    }
    //[2] reg_addr_auto_inc : Set 1 to enable address auto-increment after finishing read/write
    RIU[(RSA_BASE_ADDR + (0x21 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x21 << 1))]) | (RSA_IND32_CTRL_ADDR_AUTO_INC));

    //[3] Set 1 to enable access auto-start after writing Data[31:16]
    RIU[(RSA_BASE_ADDR + (0x21 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x21 << 1))]) | (RSA_IND32_CTRL_ACCESS_AUTO_START));
}

void hal_akcipher_load_sign_inverse(u32 *ptr_Sign, u16 u16Signlentgh)
{
    // RIU[(RSA_BASE_ADDR+(0x23<<1))]= (u16)(((*(ptr_E+i))>>8)&0xFF00)|(((*(ptr_E+i))>>24)&0xFF);
    // RIU[(RSA_BASE_ADDR+(0x24<<1))]= (u16)(((*(ptr_E+i))>>8)&0xFF)|(((*(ptr_E+i))<<8)&0xFF00);
    u32 i;
#ifdef CONFIG_SRAM_DUMMY_ACCESS_RSA
    __attribute__((unused)) u16 dummy;
#endif
    u16 lentgh = u16Signlentgh;

    for (i = 0; i < lentgh; i++)
    {
        // RIU[(RSA_BASE_ADDR+(0x23<<1))]= (u16)(((*(ptr_Sign+63-i))>>8)&0xFF00)|(((*(ptr_Sign+63-i))>>24)&0xFF);
        // RIU[(RSA_BASE_ADDR+(0x24<<1))]= (u16)(((*(ptr_Sign+63-i))>>8)&0xFF)|(((*(ptr_Sign+63-i))<<8)&0xFF00);

        //        RIU[(RSA_BASE_ADDR+(0x23<<1))]= (u16)(((*(ptr_Sign + i))>>8)&0xFF00)|(((*(ptr_Sign + i))>>24)&0xFF);
        //        RIU[(RSA_BASE_ADDR+(0x24<<1))]= (u16)(((*(ptr_Sign + i))>>8)&0xFF)|(((*(ptr_Sign + i))<<8)&0xFF00);

        RIU[(RSA_BASE_ADDR + (0x23 << 1))] =
            (u16)(((*(ptr_Sign + (lentgh - 1) - i)) >> 8) & 0xFF00) | (((*(ptr_Sign + (lentgh - 1) - i)) >> 24) & 0xFF);
#ifdef CONFIG_SRAM_DUMMY_ACCESS_RSA
        dummy = RIU[(RSA_BASE_ADDR + (0x23 << 1))];
#endif
        RIU[(RSA_BASE_ADDR + (0x24 << 1))] =
            (u16)(((*(ptr_Sign + (lentgh - 1) - i)) >> 8) & 0xFF) | (((*(ptr_Sign + (lentgh - 1) - i)) << 8) & 0xFF00);
#ifdef CONFIG_SRAM_DUMMY_ACCESS_RSA
        dummy = RIU[(RSA_BASE_ADDR + (0x24 << 1))];
#endif
    }
}

void hal_akcipher_load_sign_inverse_start(void)
{
    RIU[(RSA_BASE_ADDR + (0x22 << 1))] = RSA_A_BASE_ADDR;                                            // RSA A addr
    RIU[(RSA_BASE_ADDR + (0x20 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x20 << 1))]) | (RSA_IND32_START)); // RSA start
}

void hal_akcipher_load_sign_inverse_end(void)
{
    RIU[(RSA_BASE_ADDR + (0x20 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x20 << 1))]) & (~RSA_IND32_START)); // RSA stop
}

/*
void hal_akcipher_load_sign_inverse_2byte(u16 *ptr_Sign)
{

    S32 i;

    RIU[(RSA_BASE_ADDR+(0x22<<1))]= RSA_A_BASE_ADDR; //RSA A addr
    RIU[(RSA_BASE_ADDR+(0x20<<1))]= ((RIU[(RSA_BASE_ADDR+(0x20<<1))])|(RSA_IND32_START)); //RSA start

    for( i = 127; i >= 0; i -= 2 )
    {
        RIU[(RSA_BASE_ADDR+(0x23<<1))]= (u16)( ((*(ptr_Sign+i) << 8) & 0xFF00) | ((*(ptr_Sign+i) >> 8) & 0xFF) );
        RIU[(RSA_BASE_ADDR+(0x24<<1))]= (u16)( ((*(ptr_Sign+i-1) << 8) & 0xFF00) | ((*(ptr_Sign+i-1) >> 8) & 0xFF) );
    }

    RIU[(RSA_BASE_ADDR+(0x20<<1))]= ((RIU[(RSA_BASE_ADDR+(0x20<<1))])&(~RSA_IND32_START)); //RSA stop
}*/

void hal_akcipher_load_key_e(u32 *ptr_E, u16 u16Elentgh)
{
    u32 i;

    RIU[(RSA_BASE_ADDR + (0x22 << 1))] = RSA_E_BASE_ADDR;                                            // RSA E addr
    RIU[(RSA_BASE_ADDR + (0x20 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x20 << 1))]) | (RSA_IND32_START)); // RSA start

    // RIU[(POR_STATUS_BASE_ADDR+(0xA<<1))]=(u16)((0x0000ffff)&(u32)(ptr_E)); //write ptr_E addr to por_status(0x10050A)

    for (i = 0; i < u16Elentgh; i++)
    {
        RIU[(RSA_BASE_ADDR + (0x23 << 1))] = (u16)(((*(ptr_E + i)) >> 8) & 0xFF00) | (((*(ptr_E + i)) >> 24) & 0xFF);
        RIU[(RSA_BASE_ADDR + (0x24 << 1))] = (u16)(((*(ptr_E + i)) >> 8) & 0xFF) | (((*(ptr_E + i)) << 8) & 0xFF00);
    }

    RIU[(RSA_BASE_ADDR + (0x20 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x20 << 1))]) & (~RSA_IND32_START)); // RSA stop
}

void hal_akcipher_load_key_n(u32 *ptr_N, u16 u16Nlentgh)
{
    u32 i;

    RIU[(RSA_BASE_ADDR + (0x22 << 1))] = RSA_N_BASE_ADDR;                                            // RSA N addr
    RIU[(RSA_BASE_ADDR + (0x20 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x20 << 1))]) | (RSA_IND32_START)); // RSA start

    // RIU[(POR_STATUS_BASE_ADDR+(0xB<<1))]=(u16)((0x0000ffff)&(u32)(ptr_N)); //write ptr_N addr to por_status(0x10050B)

    for (i = 0; i < u16Nlentgh; i++)
    {
        RIU[(RSA_BASE_ADDR + (0x23 << 1))] = (u16)(((*(ptr_N + i)) >> 8) & 0xFF00) | (((*(ptr_N + i)) >> 24) & 0xFF);
        RIU[(RSA_BASE_ADDR + (0x24 << 1))] = (u16)(((*(ptr_N + i)) >> 8) & 0xFF) | (((*(ptr_N + i)) << 8) & 0xFF00);
    }

    RIU[(RSA_BASE_ADDR + (0x20 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x20 << 1))]) & (~RSA_IND32_START)); // RSA stop
}

void hal_akcipher_load_key_n_inverse(u32 *ptr_N, u16 u16Nlentgh)
{
    u32 i;
#ifdef CONFIG_SRAM_DUMMY_ACCESS_RSA
    __attribute__((unused)) u16 dummy;
#endif
    u16 lentgh = u16Nlentgh;

    RIU[(RSA_BASE_ADDR + (0x22 << 1))] = RSA_N_BASE_ADDR;                                            // RSA N addr
    RIU[(RSA_BASE_ADDR + (0x20 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x20 << 1))]) | (RSA_IND32_START)); // RSA start

    // RIU[(POR_STATUS_BASE_ADDR+(0xB<<1))]=(u16)((0x0000ffff)&(u32)(ptr_N)); //write ptr_N addr to por_status(0x10050B)

    for (i = 0; i < lentgh; i++)
    {
        RIU[(RSA_BASE_ADDR + (0x23 << 1))] =
            (u16)(((*(ptr_N + (lentgh - 1) - i)) >> 8) & 0xFF00) | (((*(ptr_N + (lentgh - 1) - i)) >> 24) & 0xFF);
#ifdef CONFIG_SRAM_DUMMY_ACCESS_RSA
        dummy = RIU[(RSA_BASE_ADDR + (0x23 << 1))];
#endif
        RIU[(RSA_BASE_ADDR + (0x24 << 1))] =
            (u16)(((*(ptr_N + (lentgh - 1) - i)) >> 8) & 0xFF) | (((*(ptr_N + (lentgh - 1) - i)) << 8) & 0xFF00);
#ifdef CONFIG_SRAM_DUMMY_ACCESS_RSA
        dummy = RIU[(RSA_BASE_ADDR + (0x24 << 1))];
#endif
    }
    RIU[(RSA_BASE_ADDR + (0x20 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x20 << 1))]) & (~RSA_IND32_START)); // RSA stop
}

void hal_akcipher_load_key_e_inverse(u32 *ptr_E, u16 u16Elentgh)
{
    u32 i;
#ifdef CONFIG_SRAM_DUMMY_ACCESS_RSA
    __attribute__((unused)) u16 dummy;
#endif
    u16 lentgh = u16Elentgh;

    RIU[(RSA_BASE_ADDR + (0x22 << 1))] = RSA_E_BASE_ADDR;
    RIU[(RSA_BASE_ADDR + (0x20 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x20 << 1))]) | (RSA_IND32_START)); // RSA start

    // RIU[(POR_STATUS_BASE_ADDR+(0xB<<1))]=(u16)((0x0000ffff)&(u32)(ptr_N)); //write ptr_N addr to por_status(0x10050B)

    for (i = 0; i < lentgh; i++)
    {
        RIU[(RSA_BASE_ADDR + (0x23 << 1))] =
            (u16)(((*(ptr_E + (lentgh - 1) - i)) >> 8) & 0xFF00) | (((*(ptr_E + (lentgh - 1) - i)) >> 24) & 0xFF);
#ifdef CONFIG_SRAM_DUMMY_ACCESS_RSA
        dummy = RIU[(RSA_BASE_ADDR + (0x23 << 1))];
#endif
        RIU[(RSA_BASE_ADDR + (0x24 << 1))] =
            (u16)(((*(ptr_E + (lentgh - 1) - i)) >> 8) & 0xFF) | (((*(ptr_E + (lentgh - 1) - i)) << 8) & 0xFF00);
#ifdef CONFIG_SRAM_DUMMY_ACCESS_RSA
        dummy = RIU[(RSA_BASE_ADDR + (0x24 << 1))];
#endif
    }
    RIU[(RSA_BASE_ADDR + (0x20 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x20 << 1))]) & (~RSA_IND32_START)); // RSA stop
}

void hal_ecc_load_input(u16 u16StartAddr, u32 *pu32Data, u32 u32Precision)
{
    u32 i;

    RIU[(RSA_BASE_ADDR + (0x22 << 1))] = u16StartAddr;
    RIU[(RSA_BASE_ADDR + (0x20 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x20 << 1))]) | (RSA_IND32_START));

    for (i = 0; i < u32Precision; i++)
    {
        RIU[(RSA_BASE_ADDR + (0x23 << 1))] = (u16)((*(pu32Data + i)) & 0xFFFF);
        RIU[(RSA_BASE_ADDR + (0x24 << 1))] = (u16)(((*(pu32Data + i)) >> 16) & 0xFFFF);
    }

    RIU[(RSA_BASE_ADDR + (0x20 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x20 << 1))]) & (~RSA_IND32_START));
}

void hal_akcipher_set_key_length(u16 u16keylen)
{
    //[13:8] n_len_e: key length, if hardware key set, this register is ignored and hardware internal using 7f
    RIU[(RSA_BASE_ADDR + (0x28 << 1))] = (((RIU[(RSA_BASE_ADDR + (0x28 << 1))]) & (~(0x7f << 8))) | (u16keylen << 8));
}

int hal_akcipher_set_key_sel(drv_akcipher_key_sel key_sel)
{
    switch (key_sel)
    {
        case DRV_AKCIPHER_KEY_SEL_HW:
            RIU[(RSA_BASE_ADDR + (0x28 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x28 << 1))]) | (RSA_SEL_HW_KEY));
            break;
        case DRV_AKCIPHER_KEY_SEL_SW:
            RIU[(RSA_BASE_ADDR + (0x28 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x28 << 1))]) & (~RSA_SEL_HW_KEY));
            break;
        default:
            return DRV_AESDMA_FAIL;
    }
    return DRV_AESDMA_SUCCESS;
}

int hal_akcipher_set_key_type(drv_akcipher_key_type key_type)
{
    switch (key_type)
    {
        case DRV_AKCIPHER_KEY_TYPE_PRI:
            RIU[(RSA_BASE_ADDR + (0x28 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x28 << 1))]) & (~RSA_SEL_PUBLIC_KEY));
            break;
        case DRV_AKCIPHER_KEY_TYPE_PUB:
            RIU[(RSA_BASE_ADDR + (0x28 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x28 << 1))]) | (RSA_SEL_PUBLIC_KEY));
            break;
        default:
            return DRV_AESDMA_FAIL;
    }
    return DRV_AESDMA_SUCCESS;
}

int hal_akcipher_set_alg_type(drv_akcipher_alg_type alg_type)
{
    switch (alg_type)
    {
        case DRV_AKCIPHER_ALG_TYPE_RSA:
            RIU[(SHARNG_BASE_ADDR + (0x27 << 1))] = ((RIU[(SHARNG_BASE_ADDR + (0x27 << 1))]) & (~0x70));
            break;
        case DRV_AKCIPHER_ALG_TYPE_ECC_POINT_MULT:
            RIU[(SHARNG_BASE_ADDR + (0x27 << 1))] =
                (((RIU[(SHARNG_BASE_ADDR + (0x27 << 1))]) & (~0x70)) | (u16)((ECC_MODE_POINT_MULT & 0x7) << 4));
            break;
        case DRV_AKCIPHER_ALG_TYPE_ECC_POINT_MULT_AND_ADD:
            RIU[(SHARNG_BASE_ADDR + (0x27 << 1))] =
                (((RIU[(SHARNG_BASE_ADDR + (0x27 << 1))]) & (~0x70)) | (u16)((ECC_MODE_POINT_MULT_AND_ADD & 0x7) << 4));
            break;
        case DRV_AKCIPHER_ALG_TYPE_ECC_POINT_VERIFY:
            RIU[(SHARNG_BASE_ADDR + (0x27 << 1))] =
                (((RIU[(SHARNG_BASE_ADDR + (0x27 << 1))]) & (~0x70)) | (u16)((ECC_MODE_POINT_VERIFY & 0x7) << 4));
            break;
        default:
            return DRV_AESDMA_FAIL;
    }
    return DRV_AESDMA_SUCCESS;
}

void hal_akcipher_exponetial_start(void)
{
    // RSA exp start
    RIU[(RSA_BASE_ADDR + (0x27 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x27 << 1))]) | (RSA_EXP_START));
}

u16 hal_akcipher_get_status(void)
{
    return RIU[(RSA_BASE_ADDR + (0x29 << 1))];
}

void hal_akcipher_file_out_start(void)
{
    // RSA ind32_start
    RIU[(RSA_BASE_ADDR + (0x20 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x20 << 1))]) | (RSA_IND32_START));
}

void hal_akcipher_file_out_end(void)
{
    // RSA ind32_start
    RIU[(RSA_BASE_ADDR + (0x20 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x20 << 1))]) & (~RSA_IND32_START));
}

void hal_akcipher_set_file_out_addr(u32 u32offset)
{
    // RSA ind32_addr
    RIU[(RSA_BASE_ADDR + (0x22 << 1))] = (u16)(RSA_Z_BASE_ADDR + u32offset);
}

void hal_ecc_set_file_out_addr(u16 u16Addr)
{
    // RSA ind32_addr
    RIU[(RSA_BASE_ADDR + (0x22 << 1))] = u16Addr;
}

u32 hal_akcipher_file_out(void)
{
    u32                         output;
    __attribute__((unused)) u32 dummy;
    // output = (u16)(((RIU[(RSA_BASE_ADDR+(0x26<<1))] >>8 )& 0xff )|((RIU[(RSA_BASE_ADDR+(0x26<<1))] << 8 )& 0xff00 ))
    // ; output = output | ((((RIU[(RSA_BASE_ADDR+(0x25<<1))]>>8)& 0xff)|((RIU[(RSA_BASE_ADDR+(0x25<<1))]<<8)& 0xff00))
    // << 16);
    dummy = RIU[(RSA_BASE_ADDR + (0x26 << 1))];
#ifdef CONFIG_SRAM_DUMMY_ACCESS_RSA
    dummy = RIU[(RSA_BASE_ADDR + (0x26 << 1))];
#endif
    output = (u16)(((dummy >> 8) & 0xFF) | ((dummy << 8) & 0xFF00));

    dummy = RIU[(RSA_BASE_ADDR + (0x25 << 1))];
#ifdef CONFIG_SRAM_DUMMY_ACCESS_RSA
    dummy = RIU[(RSA_BASE_ADDR + (0x25 << 1))];
#endif
    output = output | ((((dummy >> 8) & 0xFF) | ((dummy << 8) & 0xFF00)) << 16);

    return output;
}

u32 hal_ecc_file_out(void)
{
    u32 u32_output;
    u32 u32_temp;

    u32_temp   = RIU[(RSA_BASE_ADDR + (0x25 << 1))];
    u32_output = (u32_temp & 0xFFFF);

    u32_temp = RIU[(RSA_BASE_ADDR + (0x26 << 1))];
    u32_output |= ((u32_temp & 0xFFFF) << 16);

    return u32_output;
}

u32 hal_ecc_point_verify_res(void)
{
    return ((RIU[(RSA_BASE_ADDR + (0x29 << 1))] >> 4) & 0x1);
}

u8 hal_akcipher_set_key_len(drv_akcipher_key_len key_len)
{
    u16 reg_val = 0;
    switch (key_len)
    {
        // case drv_akcipher_key_len_512:reg_val=0f;break;
        // case drv_akcipher_key_len_1024:reg_val=1f;break;
        case DRV_AKCIPHER_KEY_LEN_RSA2048:
            reg_val = 0x3f;
            break;
        case DRV_AKCIPHER_KEY_LEN_RSA4096:
            reg_val = 0x7f;
            break;
        case DRV_AKCIPHER_KEY_LEN_ECC_160:
            reg_val = 0x04;
            break;
        case DRV_AKCIPHER_KEY_LEN_ECC_192:
            reg_val = 0x05;
            break;
        case DRV_AKCIPHER_KEY_LEN_ECC_224:
            reg_val = 0x06;
            break;
        case DRV_AKCIPHER_KEY_LEN_ECC_255:
            reg_val = 0x07;
            break;
        case DRV_AKCIPHER_KEY_LEN_ECC_320:
            reg_val = 0x09;
            break;
        case DRV_AKCIPHER_KEY_LEN_ECC_384:
            reg_val = 0x0b;
            break;
        case DRV_AKCIPHER_KEY_LEN_ECC_512:
            reg_val = 0x0f;
            break;
        case DRV_AKCIPHER_KEY_LEN_ECC_521:
            reg_val = 0x10;
            break;
        default:
            return DRV_AESDMA_FAIL;
    }
    RIU[(RSA_BASE_ADDR + (0x28 << 1))] = (((RIU[(RSA_BASE_ADDR + (0x28 << 1))]) & (~(0x7f << 8))) | (reg_val << 8));
    return DRV_AESDMA_SUCCESS;
}

u8 hal_akcipher_done(void)
{
    return hal_akcipher_get_status() & RSA_STATUS_RSA_DONE;
}

u8 hal_akcipher_save_result(u32 *ptr_Z, u16 u16Elentgh)
{
    u16 i = 0;

    for (i = 0; i < u16Elentgh; i += 1)
    {
        hal_akcipher_set_file_out_addr(i);
        hal_akcipher_file_out_start();
        *(ptr_Z + (u16Elentgh - 1) - i) = hal_akcipher_file_out();
    }
    return DRV_AESDMA_SUCCESS;
}

void hal_akcipher_set_int_enable(u8 enable)
{
    if (enable)
    {
        RIU[(RSA_BASE_ADDR + (0x28 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x28 << 1))]) | 0x0010);
    }
    else
    {
        RIU[(RSA_BASE_ADDR + (0x28 << 1))] = ((RIU[(RSA_BASE_ADDR + (0x28 << 1))]) & ~0x0010);
    }
}

//***********************************************************************************************************
// Rng
//***********************************************************************************************************

#ifdef SUPPORT_DRV_AESDMA_RNG_INIT
u16 hal_rng_init(unsigned char enable)
{
    if (enable)
    {
        RIU[(RNG_BASE_ADDR + (0x09 << 1))] = 0x4321;
        RIU[(RNG_BASE_ADDR + (0x0A << 1))] = 0xFF00;
        RIU[(RNG_BASE_ADDR + (0x0D << 1))] = 0xFFFF;

        // SW set clk_rc set = 12M,if clk_rng=12M. set aesdma2_0x0[15]=1
        // if clk_rng=480M. set aesdma2_0x0[15]=0
        if ((RIU[(RNG_CLK_ADDR + (0x77 << 1))] & 0x40) == 0x040)
        {
            RIU[(RNG_BASE_ADDR + (0x00 << 1))] = RIU[(RNG_BASE_ADDR + (0x00 << 1))] & (0X7FFF);
        }
        else
        {
            RIU[(RNG_BASE_ADDR + (0x00 << 1))] = RIU[(RNG_BASE_ADDR + (0x00 << 1))] | (0X8000);
        }
        hal_rng_reset();
        do
        {
            if ((RIU[(RNG_BASE_ADDR + (0x23 << 1))] & 0x8000) == 0x8000)
            {
                return DRV_AESDMA_SUCCESS;
            }
        } while (1);
    }
    else
    {
        RIU[(RNG_BASE_ADDR + (0x09 << 1))] = 0;
        RIU[(RNG_BASE_ADDR + (0x0A << 1))] = 0;
        RIU[(RNG_BASE_ADDR + (0x0D << 1))] = 0;

        hal_rng_reset();
        do
        {
            if ((RIU[(RNG_BASE_ADDR + (0x23 << 1))] & 0x8000) == 0x8000)
            {
                return DRV_AESDMA_SUCCESS;
            }
        } while (1);
    }

    return DRV_AESDMA_FAIL;
}
#endif

u16 hal_rng_ready(void)
{
    return RIU[(RNG_BASE_ADDR + (0x23 << 1))] & HAL_RNG_READY;
}

u16 hal_rng_read(void)
{
    return RIU[(RNG_BASE_ADDR + (0x22 << 1))];
}

void hal_rng_reset(void)
{
    RIU[(RNG_BASE_ADDR + (0x23 << 1))] = 0x0001; // reset rng
    hal_aesdma_dummy_read(0x23, DUMMY_CNT_RST);
    RIU[(RNG_BASE_ADDR + (0x23 << 1))] = 0x0000; // restart rng
}
