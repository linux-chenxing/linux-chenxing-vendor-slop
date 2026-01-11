/*
 * drv_aesdma_test.c- Sigmastar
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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cam_os_wrapper.h"
#include "hal_aesdma.h"
#include "drv_aesdma.h"
#include "drv_aesdma_test.h"

#include "sys_sys_isw_cli.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

static void Dump_data(void *addr, int size)
{
    char *out_buf = (char *)addr;
    int   i;
    for (i = 0; i < size; i++)
    {
        if (i % 16 == 0)
            CamOsPrintf("%p: ", &out_buf[i]);

        CamOsPrintf("%02x ", out_buf[i]);
        if (i % 16 == 15)
            CamOsPrintf("\n");
    }
    CamOsPrintf("\n");
}

void test_aes_cbc(void)
{
    // aes cbc encrypt
    drv_skcipher_config config            = {0};
    char *              aes_plaintext_raw = CamOsMemAlloc(sizeof(aes_cbc_plaintext));
    char *              aes_plaintext     = CamOsMemAlloc(sizeof(aes_cbc_plaintext));
    char *              aes_result        = CamOsMemAlloc(sizeof(aes_cbc_result));
    char *              aes_key           = CamOsMemAlloc(sizeof(aes_cbc_key));
    char *              aes_iv            = CamOsMemAlloc(sizeof(aes_cbc_iv));

    CamOsMemcpy(aes_plaintext_raw, aes_cbc_plaintext, sizeof(aes_cbc_plaintext));
    CamOsMemcpy(aes_plaintext, aes_cbc_plaintext, sizeof(aes_cbc_plaintext));
    CamOsMemcpy(aes_result, aes_cbc_result, sizeof(aes_cbc_result));
    CamOsMemcpy(aes_key, aes_cbc_key, sizeof(aes_cbc_key));
    CamOsMemcpy(aes_iv, aes_cbc_iv, sizeof(aes_cbc_iv));

    config.key_sel    = DRV_SKCIPHER_KEY_SEL_SW; // sw key
    config.key_len    = DRV_SKCIPHER_KEY_LEN_128;
    config.alg_type   = DRV_SKCIPHER_ALG_TYPE_AES;
    config.op_mode    = DRV_SKCIPHER_OP_MODE_CBC;
    config.op_dir     = DRV_SKCIPHER_OP_DIR_ENCRYPT;
    config.mround_num = DRV_SKCIPHER_MROUND_NUM_4;
    config.src_phys   = CamOsMemVirtToPhys((void *)aes_plaintext);
    config.dst_phys   = CamOsMemVirtToPhys((void *)aes_plaintext);
    config.src_virt   = (void *)aes_plaintext;
    config.dst_virt   = (void *)aes_plaintext;
    config.len        = sizeof(aes_cbc_plaintext);
    config.iv         = (void *)aes_iv;

    if (config.key_sel == DRV_SKCIPHER_KEY_SEL_SW)
    {
        CamOsMemcpy(config.swkey, aes_key, config.key_len);
    }
    drv_skcipher_run(&config);

    if (CamOsMemcmp((char *)aes_plaintext, (char *)aes_result, config.len))
    {
        CamOsPrintf("[AES-CBC-TEST] Encrypt failed!\n");
        CamOsPrintf("aes_plaintext:\n");
        Dump_data(aes_plaintext, config.len);
        CamOsPrintf("aes_result:\n");
        Dump_data(aes_result, config.len);
    }
    else
    {
        CamOsPrintf("[AES-CBC-TEST] Encrypt passed!!\n");
    }

    // aes cbc decrypt
    CamOsMemset(&config, 0, sizeof(drv_skcipher_config));
    config.key_sel    = DRV_SKCIPHER_KEY_SEL_SW; // sw key
    config.key_len    = DRV_SKCIPHER_KEY_LEN_128;
    config.alg_type   = DRV_SKCIPHER_ALG_TYPE_AES;
    config.op_mode    = DRV_SKCIPHER_OP_MODE_CBC;
    config.op_dir     = DRV_SKCIPHER_OP_DIR_DECRYPT;
    config.mround_num = DRV_SKCIPHER_MROUND_NUM_4;
    config.src_phys   = CamOsMemVirtToPhys((void *)aes_result);
    config.dst_phys   = CamOsMemVirtToPhys((void *)aes_result);
    config.src_virt   = (void *)aes_result;
    config.dst_virt   = (void *)aes_result;
    config.len        = sizeof(aes_cbc_result);
    config.iv         = (void *)aes_iv;

    if (config.key_sel == DRV_SKCIPHER_KEY_SEL_SW)
    {
        CamOsMemcpy(config.swkey, aes_key, config.key_len);
    }
    drv_skcipher_run(&config);

    if (CamOsMemcmp((char *)aes_result, (char *)aes_plaintext_raw, config.len))
    {
        CamOsPrintf("[AES-CBC-TEST] Decrypt failed!\n");
        CamOsPrintf("aes_result:\n");
        Dump_data(aes_result, config.len);
        CamOsPrintf("aes_plaintext_raw:\n");
        Dump_data(aes_plaintext_raw, config.len);
    }
    else
    {
        CamOsPrintf("[AES-CBC-TEST] Decrypt passed!!\n");
    }
    CamOsMemRelease(aes_plaintext_raw);
    CamOsMemRelease(aes_plaintext);
    CamOsMemRelease(aes_result);
    CamOsMemRelease(aes_key);
    CamOsMemRelease(aes_iv);
}

void test_sha256(void)
{
    drv_hash_config hash_config                                          = {0};
    u8 __attribute__((aligned(16))) sha_out[DRV_HASH_DIGEST_SIZE_SHA256] = {0};
    char *sha_plaintext                                                  = CamOsMemAlloc(sizeof(g_sha_plaintext));

    CamOsMemcpy(sha_plaintext, g_sha_plaintext, sizeof(g_sha_plaintext));
    CamOsMemset(&sha_out, 0xff, sizeof(sha_out));

    hash_config.alg_type  = DRV_HASH_ALG_TYPE_SHA256;
    hash_config.work_mode = DRV_HASH_WORK_MODE_AUTO;
    hash_config.src_phys  = CamOsMemVirtToPhys((void *)sha_plaintext); // phy
    hash_config.src_virt  = (void *)sha_plaintext;
    hash_config.digest    = (void *)sha_out;
    hash_config.len       = g_sha_psize;
    drv_hash_run(&hash_config);

    if (CamOsMemcmp((char *)sha_out, (char *)g_sha_digest, DRV_HASH_DIGEST_SIZE_SHA256))
    {
        CamOsPrintf("[SHA256-TEST] sha256 failed!\n");
        CamOsPrintf("sha_out:\n");
        Dump_data(sha_out, DRV_HASH_DIGEST_SIZE_SHA256);
        CamOsPrintf("g_sha_digest:\n");
        Dump_data(g_sha_digest, DRV_HASH_DIGEST_SIZE_SHA256);
    }
    else
    {
        CamOsPrintf("[SHA256-TEST] sha256 passed!!\n");
    }
    CamOsMemRelease(sha_plaintext);
}

u8 run_auth_test(u32 pu8addr, u32 u32size)
{
    int i = 0;

    if (TRUE == run_authenticate((u64)pu8addr, u32size, (u32 *)RSA_KEYN))
    {
        CamOsPrintf("[AESDMA-TEST] Auth Success!\n");
    }
    else
    {
        CamOsPrintf("[AESDMA-TEST] Auth failed!\n");
        return FALSE;
    }

    run_decrypt(pu8addr, u32size, DRV_SKCIPHER_KEY_SEL_SW, (u16 *)AES_KEY, 16);

    for (i = 0; i < u32size; i++)
    {
        if (PLAIN_AND_SIG[i] != PLAIN_DECRYPT[i])
        {
            CamOsPrintf("[AESDMA-TEST] Decrypt failed! PLAIN_AND_SIG[%d]=0x%x  PLAIN_DECRYPT[%d]=0x%x\n", i,
                        PLAIN_AND_SIG[i], i, PLAIN_DECRYPT[i]);
            return FALSE;
        }
    }
    CamOsPrintf("[AESDMA-TEST] Decrypt Success!\n");

    return TRUE;
}

void test_rsa2048(void)
{
    char __attribute__((aligned(4))) rsa_encrypt_out[256];
    char __attribute__((aligned(4))) rsa_decrypt_out[256];

    CamOsMemset(rsa_encrypt_out, 0, sizeof(rsa_encrypt_out));
    CamOsMemset(rsa_decrypt_out, 0, sizeof(rsa_decrypt_out));

    {
        drv_akcipher_config config = {0};
        config.key_sel             = DRV_AKCIPHER_KEY_SEL_SW;
        config.rsa.key_type        = DRV_AKCIPHER_KEY_TYPE_PUB;
        config.alg_type            = DRV_AKCIPHER_ALG_TYPE_RSA;
        config.rsa.key_n           = (void *)RSA_KEYN;
        config.rsa.dst_virt        = (void *)rsa_encrypt_out;
        config.key_n_len           = DRV_AKCIPHER_KEY_LEN_RSA2048;
        config.rsa.key_e           = (void *)RSA_KEY_PublicE;
        config.rsa.key_e_len       = DRV_AKCIPHER_KEY_LEN_RSA2048;
        config.rsa.src_virt        = (void *)RSA_plaintext;
        config.rsa.data_len        = DRV_AKCIPHER_KEY_LEN_RSA2048;
        drv_akcipher_run(&config);
    }
    if (CamOsMemcmp((char *)RSA_encrypt, (char *)rsa_encrypt_out, DRV_AKCIPHER_KEY_LEN_RSA2048))
    {
        CamOsPrintf("[RSA2048-TEST] rsa2048 encrypt failed\n");
        CamOsPrintf("RSA_encrypt:\n");
        Dump_data(RSA_encrypt, DRV_AKCIPHER_KEY_LEN_RSA2048);
        CamOsPrintf("rsa_encrypt_out:\n");
        Dump_data(rsa_encrypt_out, DRV_AKCIPHER_KEY_LEN_RSA2048);
    }
    else
    {
        CamOsPrintf("[RSA2048-TEST] rsa2048 encrypt passed!!\n");
    }

    {
        drv_akcipher_config config = {0};
        config.key_sel             = DRV_AKCIPHER_KEY_SEL_SW;
        config.rsa.key_type        = DRV_AKCIPHER_KEY_TYPE_PRI;
        config.alg_type            = DRV_AKCIPHER_ALG_TYPE_RSA;
        config.rsa.key_n           = (void *)RSA_KEYN;
        config.rsa.dst_virt        = (void *)rsa_decrypt_out;
        config.key_n_len           = DRV_AKCIPHER_KEY_LEN_RSA2048;
        config.rsa.key_e           = (void *)RSA_KEY_PrivateE;
        config.rsa.key_e_len       = DRV_AKCIPHER_KEY_LEN_RSA2048;
        config.rsa.src_virt        = (void *)rsa_encrypt_out;
        config.rsa.data_len        = DRV_AKCIPHER_KEY_LEN_RSA2048;
        drv_akcipher_run(&config);
    }

    if (CamOsMemcmp((char *)RSA_plaintext, (char *)rsa_decrypt_out, DRV_AKCIPHER_KEY_LEN_RSA2048))
    {
        CamOsPrintf("[RSA2048-TEST] rsa2048 decrypt failed!!\n");
        CamOsPrintf("RSA_plaintext:\n");
        Dump_data(RSA_plaintext, DRV_AKCIPHER_KEY_LEN_RSA2048);
        CamOsPrintf("rsa_decrypt_out:\n");
        Dump_data(rsa_decrypt_out, DRV_AKCIPHER_KEY_LEN_RSA2048);
    }
    else
    {
        CamOsPrintf("[RSA2048-TEST] rsa2048 decrypt passed!!\n");
    }
}

int check_repeat(int *arr, int len)
{
    int i      = 0;
    int j      = 0;
    int repeat = 0;

    for (i = 0; i < len - 1; i++)
    {
        for (j = i + 1; j < len; j++)
        {
            if (arr[i] == arr[j])
                repeat++;
        }
    }
    if (repeat >= 2)
        return 1;
    return 0;
}

#define RAND_NUM 5
void test_rng(void)
{
    int          i = 0;
    unsigned int rand[RAND_NUM];
    for (i = 0; i < RAND_NUM; i++)
    {
        rand[i] = drv_rng_read();
        CamOsPrintf("Random Value: %x\n", rand[i]);
    }
    if (check_repeat(rand, RAND_NUM))
    {
        CamOsPrintf("[RNG-TEST] rng Fail!\n");
    }
    else
    {
        CamOsPrintf("[RNG-TEST] rng Success!\n");
    }
}

void test_run_decrypt(void)
{
    char __attribute__((aligned(64))) aes_plain_text[256];
    char __attribute__((aligned(16))) aes_key[16];

    CamOsMemcpy(aes_plain_text, PLAIN_TEXT, sizeof(aes_plain_text));
    CamOsMemcpy(aes_key, AES_KEY, sizeof(aes_key));

    run_decrypt((u64)aes_plain_text, sizeof(aes_plain_text), DRV_SKCIPHER_KEY_SEL_SW, (u16 *)aes_key, 16);

    if (CamOsMemcmp((char *)aes_plain_text, (char *)PLAIN_DECRYPT, sizeof(PLAIN_DECRYPT)))
    {
        CamOsPrintf("[run_decrypt-TEST] run_decrypt failed!\n");
        CamOsPrintf("aes_plain_text:\n");
        Dump_data(aes_plain_text, sizeof(PLAIN_DECRYPT));
        CamOsPrintf("PLAIN_DECRYPT:\n");
        Dump_data(PLAIN_DECRYPT, sizeof(PLAIN_DECRYPT));
    }
    else
    {
        CamOsPrintf("[run_decrypt-TEST] run_decrypt passed!!\n");
    }
}

void test_run_auth(void)
{
    u32 u32size = sizeof(PLAIN_AND_SIG) - SIGNATURE_SIZE;

    char *plain_and_sig   = CamOsMemAlloc(sizeof(PLAIN_AND_SIG));
    char *rsa_keyn_verify = CamOsMemAlloc(sizeof(RSA_KEYN_VERIFY));

    CamOsMemcpy(plain_and_sig, PLAIN_AND_SIG, sizeof(PLAIN_AND_SIG));
    CamOsMemcpy(rsa_keyn_verify, RSA_KEYN_VERIFY, sizeof(RSA_KEYN_VERIFY));

    if (TRUE == run_authenticate((u64)plain_and_sig, u32size, (u32 *)rsa_keyn_verify))
    {
        CamOsPrintf("[AESDMA-TEST] Auth Success!\n");
    }
    else
    {
        CamOsPrintf("[AESDMA-TEST] Auth failed!\n");
    }

    CamOsMemRelease(plain_and_sig);
    CamOsMemRelease(rsa_keyn_verify);
}

int AESDMA_Verify(CLI_t *pCli, char *p)
{
    int j = 0;

    CamOsPrintf("[AESDMA-TEST] Verify Start >>...\n");

    for (j = 0; j < 256; j++)
    {
        PLAIN_AND_SIG[j] = PLAIN_AND_SIG_Bck[j];
    }
    test_aes_cbc();
    test_sha256();
    test_rng();
    test_run_decrypt();
    test_run_auth();
    return eCLI_PARSE_OK;
}

SS_RTOS_CLI_CMD(aesdma_test, "Verify AES/SHA/RSA", "  e.g. aesdma_test", AESDMA_Verify);
