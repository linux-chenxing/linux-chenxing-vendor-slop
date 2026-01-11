/*
 * hal_aesdma.h- Sigmastar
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

#ifndef _HAL_AESDMA_H
#define _HAL_AESDMA_H

#include "drv_aesdma_types.h"

//***********************************************************************************************************
// Aesdma
//***********************************************************************************************************

// irq index of dtsi
#define HAL_AESDMA_IRQS_NUM_MAX       2
#define HAL_AESDMA_IRQ_INDEX_WADR_ERR 0
#define HAL_AESDMA_IRQ_INDEX_PS       1

// clk index of dtsi
#define HAL_AESDMA_CLKS_NUM_MAX     2
#define HAL_AESDMA_CLK_INDEX_AESDMA 0
#define HAL_AESDMA_CLK_INDEX_RNG    1

//#define SUPPORT_DRV_AESDMA_SCA
//#define SUPPORT_DRV_SKCIPHER_MULTIPLE_ROUND
#define SUPPORT_DRV_AESDMA_RNG_INIT
#define SUPPORT_DRV_AESDMA_MCG
//#define SUPPORT_DRV_AESDMA_PA
#define SUPPORT_DRV_AESDMA_SM

#ifdef SUPPORT_DRV_AESDMA_MCG
void hal_aesdma_mcg_init(int enable);
#endif
#ifdef SUPPORT_DRV_AESDMA_PA
void hal_aesdma_pa_init(int enable);
#endif
#ifdef SUPPORT_DRV_AESDMA_SCA
void hal_aesdma_sca_init(int enable);
#endif
u16 hal_aesdma_dummy_read(u16 u16Index, u8 dummy);

//***********************************************************************************************************
// Skcipher
//***********************************************************************************************************

#define HAL_SKCIPHER_KEY_LEN_MAX DRV_SKCIPHER_KEY_LEN_256
#ifdef SUPPORT_DRV_SKCIPHER_MULTIPLE_ROUND
void hal_skcipher_multi_round(u8 u8multiple_num);
#endif
void hal_skcipher_set_int_enable(u8 enable);
void hal_skcipher_set_xiu_length(u64 u32Size);
void hal_skcipher_use_aes_key(u16 u32KeySel);
void hal_skcipher_use_hw_key(u16 u32KeySel);
void hal_skcipher_use_efuse_key(void);
void hal_skcipher_use_cipher_key(void);
void hal_skcipher_cipher_encrypt(void);
void hal_skcipher_cipher_decrypt(void);
u16  hal_skcipher_set_op_dir(drv_skcipher_op_dir op_dir);
u16  hal_skcipher_set_alg_type(drv_skcipher_alg_type alg_type);
void hal_skcipher_file_out_enable(u8 u8FileOutEnable);
void hal_skcipher_set_filein_addr(u64 u32addr);
void hal_skcipher_set_fileout_addr(u64 u32addr, u32 u32Size);
void hal_skcipher_set_cipher_key(u16 *pu16Key, u32 len);
void hal_skcipher_set_iv(u16 *pu16IV);
void hal_skcipher_set_chain_mode_ecb(void);
void hal_skcipher_set_chain_mode_ctr(void);
void hal_skcipher_set_chain_mode_cbc(void);
void hal_skcipher_reset(void);
void hal_skcipher_start(u8 u8AESDMAStart);
u16  hal_skcipher_get_status(void);
u16  hal_skcipher_set_op_mode(drv_skcipher_op_mode op_mode);
u16  hal_skcipher_set_key_sel(drv_skcipher_key_sel key_sel);
u16  hal_skcipher_set_key_len(drv_skcipher_key_len key_len);
u16  hal_skcipher_done(void);
void hal_skcipher_clear_int(void);

//***********************************************************************************************************
// Hash
//***********************************************************************************************************

void hal_hash_set_address(u64 u32Address);
void hal_hash_set_length(u32 u32Size);
void hal_hash_sel_mode(u8 u8sha256);
void hal_hash_manual_mode(u8 bManualMode);
u16  hal_hash_get_status(void);
void hal_hash_clear_reset(void);
void hal_hash_start(void);
void hal_hash_read_out(u32 *u32Buf);
void hal_hash_set_init_hash_mode(u8 uMode);
void hal_hash_write_init_value(u32 *u32Buf);
u32  hal_hash_read_word_cnt(void);
void hal_hash_write_word_cnt(u32 u32Val);
u8   hal_hash_set_alg_type(drv_hash_alg_type alg_type);
u8   hal_hash_set_work_mode(drv_hash_work_mode hash_type);
u8   hal_hash_done(void);
void hal_hash_set_int_enable(u8 enable);
void hal_hash_clear_int(void);

//***********************************************************************************************************
// Akcipher
//***********************************************************************************************************

// ECC START BASE
#define ECC_A_BASE_ADDR             (0x00)
#define ECC_D_BASE_ADDR             (0x180)
#define AESDMA_ECC_START_BASE_GX    (0)
#define AESDMA_ECC_START_BASE_GY    (1)
#define AESDMA_ECC_START_BASE_K     (2)
#define AESDMA_ECC_START_BASE_S     (2)
#define AESDMA_ECC_START_BASE_PX    (3)
#define AESDMA_ECC_START_BASE_PY    (4)
#define AESDMA_ECC_START_BASE_T     (5)
#define AESDMA_ECC_START_BASE_A     (6)
#define AESDMA_ECC_START_BASE_B     (7)
#define AESDMA_ECC_START_BASE_R_SQR (8)
#define AESDMA_ECC_START_BASE_N     (9)
#define AESDMA_ECC_START_BASE_OX    (0)
#define AESDMA_ECC_START_BASE_OY    (1)

void hal_akcipher_clear_int(void);
void hal_akcipher_reset(void);
void hal_akcipher_ind32_ctrl(u8 u8dirction);
void hal_akcipher_load_sign_inverse(u32 *ptr_Sign, u16 u16Signlentgh);
void hal_akcipher_load_sign_inverse_start(void);
void hal_akcipher_load_sign_inverse_end(void);
void hal_akcipher_load_key_e(u32 *ptr_E, u16 u16Elentgh);
void hal_akcipher_load_key_n(u32 *ptr_N, u16 u16Nlentgh);
void hal_akcipher_load_key_n_inverse(u32 *ptr_N, u16 u16Nlentgh);
void hal_akcipher_load_key_e_inverse(u32 *ptr_E, u16 u16Elentgh);
void hal_akcipher_set_key_length(u16 u16keylen);
int  hal_akcipher_set_key_sel(drv_akcipher_key_sel key_sel);
int  hal_akcipher_set_key_type(drv_akcipher_key_type key_type);
int  hal_akcipher_set_alg_type(drv_akcipher_alg_type alg_type);
void hal_akcipher_exponetial_start(void);
u16  hal_akcipher_get_status(void);
void hal_akcipher_file_out_start(void);
void hal_akcipher_file_out_end(void);
void hal_akcipher_set_file_out_addr(u32 u32offset);
u32  hal_akcipher_file_out(void);
u8   hal_akcipher_set_key_len(drv_akcipher_key_len key_len);
u8   hal_akcipher_done(void);
u8   hal_akcipher_save_result(u32 *ptr_Z, u16 u16Elentgh);
void hal_akcipher_set_int_enable(u8 enable);

// ECC
void hal_ecc_load_input(u16 u16StartAddr, u32 *pu32Data, u32 u32Precision);
void hal_ecc_set_file_out_addr(u16 u16Addr);
u32  hal_ecc_file_out(void);
u32  hal_ecc_point_verify_res(void);
//***********************************************************************************************************
// Rng
//***********************************************************************************************************
#ifdef SUPPORT_DRV_AESDMA_RNG_INIT
u16 hal_rng_init(unsigned char enable);
#endif
u16  hal_rng_ready(void);
u16  hal_rng_read(void);
void hal_rng_reset(void);

#endif
