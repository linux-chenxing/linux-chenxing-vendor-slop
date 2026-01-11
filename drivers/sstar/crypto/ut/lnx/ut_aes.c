/*
 * ut_aes.c- Sigmastar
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

//==============================================================================
//
//                              INCLUDE FILES
//
//==============================================================================

#include <linux/pfn.h>
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/kthread.h>
#include <linux/mm.h>
#include <linux/slab.h>
#include <linux/delay.h>
#include <linux/time.h>
#include <linux/module.h>
#include <asm/uaccess.h>
#include <linux/fs.h>
#include <asm/io.h>
#include <asm/string.h>
#include <linux/platform_device.h>
#include <linux/poll.h>
#include <linux/file.h>
#include <ms_msys.h>
#include <cam_os_wrapper.h>
#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/miscdevice.h>
#include <crypto/sm3.h>
#include "ut_aes.h"
#include "drv_aesdma.h"

char strRreportBuf[128];

int g_Debug     = 1;
int g_RSA_MSG   = 0;
int stress_halt = 0;

// KERN_DEBUG KERN_ALERT KERN_WARNING
#define UT_CIPHER_DBG(fmt, arg...)                       \
    (                                                    \
        {                                                \
            if (g_Debug == 1)                            \
                printk(KERN_CONT KERN_ALERT fmt, ##arg); \
        })

#define UT_RSA_CIPHER_DBG(fmt, arg...)                   \
    (                                                    \
        {                                                \
            if (g_RSA_MSG == 1)                          \
                printk(KERN_CONT KERN_ALERT fmt, ##arg); \
        })

static u64 TimespecDiffNs(CamOsTimespec_t *pstStart, CamOsTimespec_t *pstStop)
{
    return (u64)(pstStop->nSec - pstStart->nSec) * 1000000000 + pstStop->nNanoSec - pstStart->nNanoSec;
}

void Dump_data(void *addr, int size)
{
    char *out_buf = (char *)addr;
    int   i;

    for (i = 0; i < size; i++)
    {
        UT_CIPHER_DBG("%02x ", out_buf[i]);
        if (i % 16 == 15)
            UT_CIPHER_DBG("\n");
    }

    UT_CIPHER_DBG("\n");
}

void ut_stress_fail_halt(void)
{
    if (stress_halt)
    {
        printk("stress test fail. halt\n");
        while (1)
            ;
    }
    return;
}

struct file *OpenFile(char *path, int flag, int mode)
{
    struct file *filp = NULL;

    filp = filp_open(path, flag, mode);
    if (IS_ERR(filp))
    {
        return NULL;
    }
    return filp;
}

int ReadFile(struct file *fp, char *buf, int readlen)
{
    int ret = 0;
    ret     = kernel_read(fp, buf, readlen, &fp->f_pos);
    return ret;
}

int Get_FileSize(struct file *fp)
{
    int          len;
    struct file *filp = NULL;

    len = fp->f_inode->i_size;

    return len;
}

int WriteFile(struct file *fp, char *buf, int writelen)
{
    int ret;

    ret = kernel_write(fp, buf, writelen, &fp->f_pos);
    return 0;
}

int CloseFile(struct file *fp)
{
    filp_close(fp, NULL);
    return 0;
}

static void *alloc_dmem(const char *name, unsigned int size, unsigned long long *addr)
{
    MSYS_DMEM_INFO dmem;

    memcpy(dmem.name, name, strlen(name) + 1);
    dmem.length = size;
    if (0 != msys_request_dmem(&dmem))
    {
        return NULL;
    }
    *addr = dmem.phys;
    return (void *)((uintptr_t)dmem.kvirt);
}

static void free_dmem(const char *name, unsigned int size, void *virt, unsigned long long addr)
{
    MSYS_DMEM_INFO dmem;

    memcpy(dmem.name, name, strlen(name) + 1);
    dmem.length = size;
    dmem.kvirt  = (void *)(unsigned long)((uintptr_t)virt);
    dmem.phys   = (unsigned long long)((uintptr_t)addr);
    msys_release_dmem(&dmem);
}

static void Aes_EncDec_Algo(aes_cipher_t *aes_cipher)
{
    drv_skcipher_config aes             = {0};
    u8                  m_aes_hwkey[16] = {'S', 'S', 't', 'a', 'r', 'U'};
    u8                  ctr_iv[16]      = {0};
    // do encrypt
    aes.alg_type   = DRV_SKCIPHER_ALG_TYPE_AES;
    aes.key_sel    = DRV_SKCIPHER_KEY_SEL_SW;
    aes.src_virt   = (u8 *)aes_cipher->p_inbuf_va;
    aes.dst_virt   = (u8 *)aes_cipher->p_outbuf_va;
    aes.src_phys   = aes_cipher->inbuf_pa;
    aes.dst_phys   = aes_cipher->outbuf_pa;
    aes.mround_num = DRV_SKCIPHER_MROUND_NUM_4;
    if (aes_cipher->file_Virt == NULL)
        aes.len = AEC_ALGO_DATA_SZ - aes_cipher->cut_len;
    else
        aes.len = aes_cipher->filelen;

    aes.op_mode = aes_cipher->E_ALGO_MODE;

    if (aes_cipher->keylen == 16)
        memcpy(aes.swkey, m_aes_key, aes_cipher->keylen); // AES-128
    else if (aes_cipher->keylen == 24)
        memcpy(aes.swkey, m_aes_key_24, aes_cipher->keylen); // AES-192
    else if (aes_cipher->keylen == 32)
        memcpy(aes.swkey, m_aes_key_32, aes_cipher->keylen); // AES-256

    if (aes_cipher->aeskey_flag != 0)
    {
        memcpy(aes.swkey, aes_cipher->aeskey, aes_cipher->keylen); // AES-128
    }

    if (aes_cipher->hwkey_flag != 0)
    {
        if (aes_cipher->b_decrypt != 0)
        {
            m_aes_hwkey[7] = 0xff;
        }
        m_aes_hwkey[6] = aes_cipher->hwkey;
        memcpy(aes.swkey, m_aes_hwkey, aes_cipher->keylen); // AES-128
    }

    aes.key_len = aes_cipher->keylen;
    if (DRV_SKCIPHER_OP_MODE_CBC == aes_cipher->E_ALGO_MODE)
        aes.iv = (u8 *)m_aes_iv;
    if (DRV_SKCIPHER_OP_MODE_CTR == aes_cipher->E_ALGO_MODE)
        aes.iv = (u8 *)ctr_iv;
    if (aes_cipher->b_decrypt == 0)
    {
        aes.op_dir = DRV_SKCIPHER_OP_DIR_ENCRYPT;
        drv_skcipher_run(&aes);
    }
    else
    {
        aes.op_dir = DRV_SKCIPHER_OP_DIR_DECRYPT;
        drv_skcipher_run(&aes);
    }
}

#define KMALLOC_USE 0

static int TestAES_Algo(char *name, aes_cipher_t *aes_cipher)
{
    unsigned long long p_inbuf_pa; // unsigned long long
    void *             p_buf_va     = NULL;
    int                def_file_len = AEC_ALGO_DATA_SZ - aes_cipher->cut_len;
    int                i_cnt;
    u64                time = 0;
    CamOsTimespec_t    stTimer, endTimer;

    if (aes_cipher->file_Virt != NULL)
        def_file_len = aes_cipher->filelen;

    aes_cipher->b_decrypt = 0;
    memset(&stTimer, 0, sizeof(stTimer));
    memset(&endTimer, 0, sizeof(endTimer));

#if KMALLOC_USE
    p_buf_va = kmalloc(def_file_len * 2, GFP_KERNEL);
    if (p_buf_va == NULL)
    {
        printk("kmalloc faill . size (%x)\n", def_file_len * 2);
    }
    p_inbuf_pa = __pa(p_buf_va);
#else
    p_buf_va = alloc_dmem(name, (def_file_len * 2 + 1), &p_inbuf_pa);
#endif

    CamOsGetMonotonicTime(&stTimer);

    // for PZ1 EFFI & MCM and test encryption and decryption Frame rate in Asic
    // Aes encryption and decryption in a loop to ensure that there is enough data for test
    //
    for (i_cnt = 0; i_cnt <= aes_cipher->EFFI; i_cnt++)
    {
        // allocate input buffer, to test not align addr
        aes_cipher->p_inbuf_va  = p_buf_va + 1;
        aes_cipher->p_outbuf_va = p_buf_va + def_file_len + 1;
        aes_cipher->inbuf_pa    = p_inbuf_pa + 1;
        aes_cipher->outbuf_pa   = p_inbuf_pa + def_file_len + 1;

        if (aes_cipher->file_Virt == NULL)
        {
            memset(AesGoldenData, 0xa5, def_file_len);
            memcpy(aes_cipher->p_inbuf_va, AesGoldenData, def_file_len);
        }
        else
        {
            memcpy(aes_cipher->p_inbuf_va, aes_cipher->file_Virt, def_file_len);
        }
        memset(aes_cipher->p_outbuf_va, 0, def_file_len);

        UT_CIPHER_DBG("[%s ENC] InPA  [x%llX] InVA  [x%X]\r\n", name, aes_cipher->inbuf_pa,
                      (u32)(unsigned long)aes_cipher->p_inbuf_va);

        UT_CIPHER_DBG("[%s ENC] OutPA  [x%llX] OutVA  [x%X]\r\n", name, aes_cipher->outbuf_pa,
                      (u32)(unsigned long)aes_cipher->p_outbuf_va);
        aes_cipher->b_decrypt = 0;

        Aes_EncDec_Algo(aes_cipher); // AES ECB encrypt UT
        if (aes_cipher->file_Virt != NULL || aes_cipher->cut_len != 0)
        {
            printk("[result]:\n");
            UT_CIPHER_DBG("-encrypt(16byte) :\n");
            Dump_data((void *)(aes_cipher->p_inbuf_va + def_file_len), 32);
        }
        memset(aes_cipher->p_inbuf_va, 0, def_file_len);
        aes_cipher->b_decrypt = 1;

        aes_cipher->p_inbuf_va  = (void *)(p_buf_va + def_file_len + 1);
        aes_cipher->p_outbuf_va = p_buf_va + 1;
        aes_cipher->inbuf_pa    = p_inbuf_pa + def_file_len + 1;
        aes_cipher->outbuf_pa   = p_inbuf_pa + 1;

        UT_CIPHER_DBG("[%s DEC]InPA  [x%llX] InVA  [x%X]\r\n", name, aes_cipher->inbuf_pa,
                      (u32)(unsigned long)aes_cipher->p_inbuf_va);

        UT_CIPHER_DBG("[%s DEC] OutPA  [x%llX] OutVA  [x%X]\r\n", name, aes_cipher->outbuf_pa,
                      (u32)(unsigned long)aes_cipher->p_outbuf_va);

        Aes_EncDec_Algo(aes_cipher); // AES ECB decrypt UT
    }

    CamOsGetMonotonicTime(&endTimer);
    time = TimespecDiffNs(&stTimer, &endTimer);

    printk("ALL time: %lld ns\n", time);

    if (aes_cipher->cut_len != 0)
    {
        UT_CIPHER_DBG("-decrypt(16byte) :\n");
        Dump_data((void *)(aes_cipher->p_outbuf_va), 32);
    }

    if (aes_cipher->file_Virt == NULL)
    {
        if (memcmp(AesGoldenData, aes_cipher->p_outbuf_va, def_file_len))
        {
            sprintf(strRreportBuf, "[result] %s - FAIL\n", name);
            printk(RED_FONT "%s" WHITE_FONT, strRreportBuf);
            ut_stress_fail_halt();
        }
        else
        {
            sprintf(strRreportBuf, "[result] %s - PASS\n", name);
            printk(GREEN_FONT "%s" WHITE_FONT, strRreportBuf);
        }
    }
    else
    {
        UT_CIPHER_DBG("-decrypt(16byte) :\n");
        Dump_data((void *)(aes_cipher->p_outbuf_va), 16);

        if (memcmp(aes_cipher->file_Virt, aes_cipher->p_inbuf_va, def_file_len))
        {
            sprintf(strRreportBuf, "[result] %s - FAIL\n", name);
            printk(RED_FONT "%s" WHITE_FONT, strRreportBuf);
            ut_stress_fail_halt();
        }
        else
        {
            sprintf(strRreportBuf, "[result] %s - PASS\n", name);
            printk(GREEN_FONT "%s" WHITE_FONT, strRreportBuf);
        }
    }

#if KMALLOC_USE
    kfree(p_buf_va);
#else
    free_dmem(name, def_file_len * 2, p_buf_va, p_inbuf_pa);
#endif

    return 1;
}

#ifdef SUPPORT_SM
static drv_sm2_curve_e _UtSm2GetCurveEnum(char *pu8CurveName)
{
    int i;

    for (i = 0; i < sizeof(g_stSm2CurveInfos) / sizeof(Ut_Sm2CurveInfo_t); i++)
    {
        if (strcasecmp(pu8CurveName, g_stSm2CurveInfos[i].pu8CurveName) == 0)
        {
            return g_stSm2CurveInfos[i].ecurve;
        }
    }

    printk("Warning: unknown curve(%s), return curve=%d instead\n", pu8CurveName, g_stSm2CurveInfos[0].ecurve);
    return g_stSm2CurveInfos[0].ecurve;
}

static int _UtTestSm2SignAndVerify(drv_sm2_config *pstSm2Handle, char *pu8Buf, int s32Size)
{
    char *pu8TestStr  = "!!! SM2 SignAndVerify Test !!! !!! SM2 SignAndVerify Test !!! !!! SM2 SignAndVerify Test !!!";
    void *pOutBufVirt = NULL;
    dma_addr_t u64OutBufPhy;
    u32        u32OutBufSize;
    u8         u8VerifyRes;
    u8         u8FixedCase  = false;
    u32        u32Precision = g_stSm2CurveInfos[pstSm2Handle->curve].u32Precision;

    if (pu8Buf == NULL || s32Size == 0)
    {
        pu8Buf      = pu8TestStr;
        s32Size     = strlen(pu8TestStr);
        u8FixedCase = true;
    }

    u32OutBufSize = u32Precision * 4 * 2; // r || s
    pOutBufVirt   = alloc_dmem("SM2_SIGN", u32OutBufSize, (u64 *)&u64OutBufPhy);
    if (pOutBufVirt == NULL)
    {
        printk("alloc SM2_SIGN failed\n");
        return -1;
    }

    pstSm2Handle->pubkey = &g_stSm2CurveInfos[pstSm2Handle->curve].pubkey;
    pstSm2Handle->prikey = (u32 *)g_stSm2CurveInfos[pstSm2Handle->curve].prikey;
    pstSm2Handle->in     = pu8Buf;
    pstSm2Handle->len    = s32Size;
    pstSm2Handle->out    = pOutBufVirt;
    pstSm2Handle->mode   = DRV_SM2_MODE_SIGN;
    drv_sm2_sign(pstSm2Handle);

    if (!u8FixedCase)
    {
        int           i;
        u32           u32Offset    = 0;
        unsigned char u8Temp[2048] = {0};
        for (i = 0; i < u32OutBufSize; i++)
        {
            snprintf(u8Temp + u32Offset, 2048, "%02X", ((u8 *)pOutBufVirt)[i]);
            u32Offset += 2;
            if ((i + 1) % 4 == 0)
            {
                snprintf(u8Temp + u32Offset, 2048, " ");
                u32Offset += 1;
            }
        }
        printk("sign:\n%s\n", u8Temp);
    }

    pstSm2Handle->out  = NULL;
    pstSm2Handle->in   = pu8Buf;
    pstSm2Handle->sign = pOutBufVirt;
    pstSm2Handle->mode = DRV_SM2_MODE_VERIFY;
    u8VerifyRes        = drv_sm2_verify(pstSm2Handle);

    if (!u8FixedCase)
    {
        printk("Sm2 Verify result: %s", !u8VerifyRes ? "PASS" : "FAIL");
        ut_stress_fail_halt();
    }
    else
    {
        if (!u8VerifyRes)
        {
            printk(GREEN_FONT "%s" WHITE_FONT, "[result] SM2_SignAndVerify - PASS\n");
        }
        else
        {
            printk(RED_FONT "%s" WHITE_FONT, "[result] SM2_SignAndVerify - FAIL\n");
            ut_stress_fail_halt();
        }
    }

    if (pOutBufVirt != NULL)
    {
        free_dmem("SM2_SIGN", u32OutBufSize, pOutBufVirt, u64OutBufPhy);
    }

    return 0;
}

static int _UtTestSm2Crypt(drv_sm2_config *pstSm2Handle, char *pu8Buf, int s32Size)
{
    void *     pOutBufVirt = NULL;
    dma_addr_t u64OutBufPhy;
    u32        u32OutBufSize;

    void *     pDecryptOutBufVirt = NULL;
    dma_addr_t u64DecryptOutBufPhy;
    u32        u32DecryptOutBufSize;

    char *pu8Str      = "!!!sm2 encryption test!!! !!!sm2 encryption test!!! !!!sm2 encryption test!!!";
    u8    u8FixedCase = 0;

    u32 u32Precision = g_stSm2CurveInfos[pstSm2Handle->curve].u32Precision;

    if (pu8Buf == NULL || s32Size == 0)
    {
        pu8Buf      = pu8Str;
        s32Size     = strlen(pu8Buf);
        u8FixedCase = 1;
    }

    pstSm2Handle->pubkey = &g_stSm2CurveInfos[pstSm2Handle->curve].pubkey;
    pstSm2Handle->in     = pu8Buf;
    pstSm2Handle->len    = s32Size;

    u32OutBufSize = pstSm2Handle->len + u32Precision * 4 * 2 + SM3_DIGEST_SIZE;
    pOutBufVirt   = alloc_dmem("SM2_RES", u32OutBufSize, (u64 *)&u64OutBufPhy);
    if (pOutBufVirt == NULL)
    {
        printk("alloc SM2_RES failed\n");
        return -1;
    }

    pstSm2Handle->out  = pOutBufVirt;
    pstSm2Handle->mode = DRV_SM2_MODE_ENC;
    drv_sm2_encrypt(pstSm2Handle);

    if (!u8FixedCase)
    {
        int           i;
        u32           u32Offset    = 0;
        unsigned char u8Temp[2048] = {0};
        for (i = 0; i < u32OutBufSize; i++)
        {
            snprintf(u8Temp + u32Offset, 2048, "%02X", ((u8 *)pOutBufVirt)[i]);
            u32Offset += 2;
            if ((i + 1) % 4 == 0)
            {
                snprintf(u8Temp + u32Offset, 2048, " ");
                u32Offset += 1;
            }
        }
        printk("encrypt result:\n%s\n", u8Temp);
    }

    u32DecryptOutBufSize = s32Size + 1;
    pDecryptOutBufVirt   = alloc_dmem("SM2_RES_D", u32DecryptOutBufSize, (u64 *)&u64DecryptOutBufPhy);
    if (pDecryptOutBufVirt == NULL)
    {
        printk("alloc SM2_RES_D failed\n");
        return -1;
    }
    memset(pDecryptOutBufVirt, 0, u32DecryptOutBufSize);

    pstSm2Handle->prikey = g_stSm2CurveInfos[pstSm2Handle->curve].prikey;
    pstSm2Handle->in     = pOutBufVirt;
    pstSm2Handle->len    = u32OutBufSize;
    pstSm2Handle->out    = pDecryptOutBufVirt;
    pstSm2Handle->mode   = DRV_SM2_MODE_DEC;
    drv_sm2_decrypt(pstSm2Handle);

    if (!u8FixedCase)
    {
        printk("decrypt result:\n%s\n", (u8 *)pDecryptOutBufVirt);
    }
    else
    {
        if (memcmp(pDecryptOutBufVirt, pu8Buf, s32Size) != 0)
        {
            printk(RED_FONT "[result] SM2_Crypt - FAIL\n" WHITE_FONT);
            ut_stress_fail_halt();
        }
        else
        {
            printk(GREEN_FONT "[result] SM2_Crypt - PASS\n" WHITE_FONT);
        }
    }

    if (pOutBufVirt != NULL)
    {
        free_dmem("SM2_RES", u32OutBufSize, pOutBufVirt, u64OutBufPhy);
    }
    if (pDecryptOutBufVirt != NULL)
    {
        free_dmem("SM2_RES_D", u32DecryptOutBufSize, pDecryptOutBufVirt, u64DecryptOutBufPhy);
    }

    return 0;
}

static void _UtSm4Crypto(UT_Sm4Cipher_t *pstCipher)
{
    drv_skcipher_config stHandle       = {0};
    u8                  u8Sm4HwKey[16] = {'S', 'S', 't', 'a', 'r', 'U'};

    // do encrypt
    stHandle.alg_type = DRV_SKCIPHER_ALG_TYPE_AES;
    stHandle.key_sel  = DRV_SKCIPHER_KEY_SEL_SW;
    stHandle.src_virt = (u8 *)pstCipher->pInBufVirtAddr;
    stHandle.dst_virt = (u8 *)pstCipher->pOutBufVirtAddr;
    stHandle.src_phys = pstCipher->u64InBufPhyAddr;
    stHandle.dst_phys = pstCipher->u64OutBufPhyAddr;
    ;
    stHandle.mround_num = DRV_SKCIPHER_MROUND_NUM_4;
    stHandle.len        = pstCipher->s32FileLen;
    stHandle.key_len    = 32;
    memcpy(stHandle.swkey, g_u8Sm4KeyDefault, 16);

    if (pstCipher->s32UserkeyFlag != 0)
    {
        memcpy(stHandle.swkey, pstCipher->u8UserKey, 16);
    }

    if (pstCipher->s32HwKeyFlag != 0)
    {
        if (pstCipher->s32Decrypt != 0)
        {
            u8Sm4HwKey[7] = 0xff;
        }
        u8Sm4HwKey[6] = pstCipher->s32HwKey;
        memcpy(stHandle.swkey, u8Sm4HwKey, 16);
    }

    if (DRV_SKCIPHER_OP_MODE_CBC == pstCipher->eMode || DRV_SKCIPHER_OP_MODE_CTR == pstCipher->eMode)
        stHandle.iv = (u8 *)g_u8Sm4IvDefault;

    if (DRV_SKCIPHER_OP_MODE_CBC == pstCipher->eMode || DRV_SKCIPHER_OP_MODE_CTR == pstCipher->eMode)
        stHandle.iv = (u8 *)g_u8Sm4IvDefault;
    if (pstCipher->s32Decrypt == 0)
    {
        stHandle.op_dir = DRV_SKCIPHER_OP_DIR_ENCRYPT;
        drv_skcipher_run(&stHandle);
    }
    else
    {
        stHandle.op_dir = DRV_SKCIPHER_OP_DIR_DECRYPT;
        drv_skcipher_run(&stHandle);
    }
}

static int _UtTestSm4(char *pu8BufName, UT_Sm4Cipher_t *pstCipher)
{
    unsigned long long u64InBufPhyAddr; // unsigned long long
    void *             pBufVirtAddr = NULL;
    int                s32FileLen   = 0;
    int                s32Loop;
    u64                u64TimeCost = 0;
    CamOsTimespec_t    stStartTime, stEndTime;

    if (pstCipher->pFileVirtAddr != NULL)
    {
        s32FileLen = pstCipher->s32FileLen;
    }
    else
    {
        pstCipher->s32FileLen = SM4_TEST_FIXED_STR_LEN;
        s32FileLen            = SM4_TEST_FIXED_STR_LEN;
    }

    memset(&stStartTime, 0, sizeof(stStartTime));
    memset(&stEndTime, 0, sizeof(stEndTime));

#if KMALLOC_USE
    pBufVirtAddr = kmalloc((s32FileLen * 3 + 1), GFP_KERNEL);
    if (pBufVirtAddr == NULL)
    {
        printk("kmalloc faill . size (%x)\n", (s32FileLen * 3 + 1));
    }
    u64InBufPhyAddr = __pa(pBufVirtAddr);
#else
    pBufVirtAddr = alloc_dmem(pu8BufName, (s32FileLen * 3 + 1), &u64InBufPhyAddr);
#endif

    CamOsGetMonotonicTime(&stStartTime);

    // for PZ1 EFFI & MCM and test encryption and decryption Frame rate in Asic
    // SM4 encryption and decryption in a loop to ensure that there is enough data for test
    for (s32Loop = 0; s32Loop <= pstCipher->s32Effi; s32Loop++)
    {
        // allocate input buffer, to test not align addr
        pstCipher->pInBufVirtAddr   = pBufVirtAddr + 1;
        pstCipher->pOutBufVirtAddr  = pBufVirtAddr + s32FileLen + 1;
        pstCipher->u64InBufPhyAddr  = u64InBufPhyAddr + 1;
        pstCipher->u64OutBufPhyAddr = u64InBufPhyAddr + s32FileLen + 1;

        if (pstCipher->pFileVirtAddr == NULL)
        {
            int i;
            for (i = 0; i < s32FileLen; i++)
            {
                ((char *)pstCipher->pInBufVirtAddr)[i] = i % 256;
            }
        }
        else
        {
            memcpy(pstCipher->pInBufVirtAddr, pstCipher->pFileVirtAddr, s32FileLen);
        }
        memset(pstCipher->pOutBufVirtAddr, 0, s32FileLen);

        pstCipher->s32Decrypt = 0;

        _UtSm4Crypto(pstCipher);
        if (pstCipher->pFileVirtAddr != NULL)
        {
            printk("[result]:\n");
            UT_CIPHER_DBG("-encrypt:\n");
            Dump_data((void *)(pstCipher->pOutBufVirtAddr), s32FileLen);
        }
        else
        {
            if (memcmp(pstCipher->pOutBufVirtAddr, pstCipher->pInBufVirtAddr, s32FileLen) == 0)
            {
                printk(RED_FONT "[result] %s - FAIL: encrypted data is same with input\n" WHITE_FONT, pu8BufName);
            }
        }

        pstCipher->s32Decrypt       = 1;
        pstCipher->pInBufVirtAddr   = pBufVirtAddr + s32FileLen + 1;
        pstCipher->pOutBufVirtAddr  = pBufVirtAddr + s32FileLen * 2 + 1;
        pstCipher->u64InBufPhyAddr  = u64InBufPhyAddr + s32FileLen + 1;
        pstCipher->u64OutBufPhyAddr = u64InBufPhyAddr + s32FileLen * 2 + 1;

        _UtSm4Crypto(pstCipher);
        if (pstCipher->pFileVirtAddr != NULL)
        {
            printk("[result]:\n");
            UT_CIPHER_DBG("-decrypt:\n");
            Dump_data((void *)(pstCipher->pOutBufVirtAddr), s32FileLen);
        }
        else
        {
            if (memcmp(pstCipher->pOutBufVirtAddr, pBufVirtAddr + 1, s32FileLen) != 0)
            {
                printk(RED_FONT "[result] %s - FAIL\n" WHITE_FONT, pu8BufName);
                ut_stress_fail_halt();
            }
            else
            {
                printk(GREEN_FONT "[result] %s - PASS\n" WHITE_FONT, pu8BufName);
            }
        }
    }

    CamOsGetMonotonicTime(&stEndTime);
    u64TimeCost = TimespecDiffNs(&stStartTime, &stEndTime);

    printk("ALL time: %lld ns\n", u64TimeCost);

#if KMALLOC_USE
    kfree(pBufVirtAddr);
#else
    free_dmem(pu8BufName, (s32FileLen * 3 + 1), pBufVirtAddr, u64InBufPhyAddr);
#endif

    return 1;
}
#endif

static void Sha_Hash(drv_hash_alg_type alg_type, drv_hash_work_mode work_mode, drv_hash_config *sha, char *buf,
                     int size, u32 *digest)
{
    u32                input_size = SHA_DATA_SZ;
    u32                in_bufsz;
    void *             p_inbuf_va = NULL;
    unsigned long long p_inbuf_pa;
    u32                i;
    drv_hash_state     ctx = {0};

    if (size == 0 || buf == NULL)
    {
        // allocate input buffer, must be multiple of 64-byte + 64
        in_bufsz   = (((input_size + 63) >> 6) << 6) + 64;
        p_inbuf_va = alloc_dmem("SHA", in_bufsz, &p_inbuf_pa);
        memset(p_inbuf_va, 0, 6);
        input_size                = 6;
        *((char *)p_inbuf_va + 0) = '1';
        *((char *)p_inbuf_va + 1) = '2';
        *((char *)p_inbuf_va + 2) = '3';
        *((char *)p_inbuf_va + 3) = '4';
        *((char *)p_inbuf_va + 4) = '5';
        *((char *)p_inbuf_va + 5) = '6';
    }
    else
    {
        // allocate input buffer, must be multiple of 64-byte + 64
        in_bufsz   = (((size + 63) >> 6) << 6) + 64;
        p_inbuf_va = alloc_dmem("SHA", in_bufsz, &p_inbuf_pa);
        memset(p_inbuf_va, 0, in_bufsz);
        memcpy(p_inbuf_va, buf, size);
        input_size = size;
    }

    if (alg_type == DRV_HASH_ALG_TYPE_SHA256)
    {
        UT_CIPHER_DBG("[SHA256] PA [x%llX] VA [x%X] \r\n", p_inbuf_pa, (u32)(unsigned long)p_inbuf_va);
    }
    else if (alg_type == DRV_HASH_ALG_TYPE_SHA1)
    {
        UT_CIPHER_DBG("[SHA1] PA [x%llX]  VA [x%X]\r\n", p_inbuf_pa, (u32)(unsigned long)p_inbuf_va);
    }
    // Dump_data((char *)(p_inbuf_va), 8);
    // Dump_data((char *)(p_inbuf_va+size-8), 8);

    // do hash
    // giving mode at initial stage, ctx will be initialized
    memset(sha, 0, sizeof(drv_hash_config));
    sha->alg_type  = alg_type;
    sha->work_mode = work_mode;
    sha->ctx       = &ctx;
    sha->src_phys  = p_inbuf_pa;
    sha->src_virt  = p_inbuf_va;
    sha->digest    = (u8 *)digest;
    sha->async     = 0;

    if (sha->work_mode == DRV_HASH_WORK_MODE_MANUAL)
        drv_hash_manual_init(&ctx);

    {
        u32 bytes = 0;
        u32 left  = input_size;
        u8 *msg;
        u64 total_bits = 0;

        while (left >= AES_SEGMENT_UNIT)
        {
            sha->src_phys = (p_inbuf_pa + bytes); // giving physical addr
            sha->len      = AES_SEGMENT_UNIT;     // must be multiple of 64-byte
            drv_hash_run(sha);
            bytes += AES_SEGMENT_UNIT; // here is just an example unit
            left -= AES_SEGMENT_UNIT;
        }
        if (left >= 64) // do sha_update with length in multiple of 64-byte
        {
            u32 len = left & ~(0x3F);

            sha->src_phys = (p_inbuf_pa + bytes);
            sha->len      = len;
            drv_hash_run(sha);
            bytes += len;
            left -= len;
        }
        // Padding the last block with total length of message
        i   = left;
        msg = (u8 *)p_inbuf_va + bytes;

        if (left < 56)
        {
            msg[i++] = 0x80;
            while (i < 56)
            {
                msg[i++] = 0x00;
            }
        }
        else
        {
            msg[i++] = 0x80;
            while (i < 64)
            {
                msg[i++] = 0x00;
            }
            sha->src_phys = (p_inbuf_pa + bytes);
            sha->len      = 64;
            drv_hash_run(sha);
            msg += 64;
            bytes += 64;
            memset(msg, 0, 56);
        }

        // Append to the padding the total message's length in bits.
        total_bits    = (input_size << 3);
        msg[63]       = total_bits;
        msg[62]       = total_bits >> 8;
        msg[61]       = total_bits >> 16;
        msg[60]       = total_bits >> 24;
        msg[59]       = total_bits >> 32;
        msg[58]       = total_bits >> 40;
        msg[57]       = total_bits >> 48;
        msg[56]       = total_bits >> 56;
        sha->src_phys = (p_inbuf_pa + bytes);
        sha->src_virt = (p_inbuf_va + bytes);
        sha->len      = 64;
        drv_hash_run(sha);
    }

    if (sha->work_mode == DRV_HASH_WORK_MODE_MANUAL)
        drv_hash_manual_final(sha);

    free_dmem("SHA", in_bufsz, p_inbuf_va, p_inbuf_pa);
    if (size == 0 || buf == NULL)
    {
        if (alg_type == DRV_HASH_ALG_TYPE_SHA256)
        {
            if (cpu_to_be32(digest[0]) != 0x8D969EEF || cpu_to_be32(digest[1]) != 0x6ECAD3C2
                || cpu_to_be32(digest[2]) != 0x9A3A6292 || cpu_to_be32(digest[3]) != 0x80E686CF
                || cpu_to_be32(digest[4]) != 0x0C3F5D5A || cpu_to_be32(digest[5]) != 0x86AFF3CA
                || cpu_to_be32(digest[6]) != 0x12020C92 || cpu_to_be32(digest[7]) != 0x3ADC6C92)
            {
                sprintf(strRreportBuf, "[result] Sha256_Hash - FAIL\n");
                printk(RED_FONT "%s" WHITE_FONT, strRreportBuf);
                ut_stress_fail_halt();
            }
            else
            {
                sprintf(strRreportBuf, "[result] Sha256_Hash - PASS\n");
                printk(GREEN_FONT "%s" WHITE_FONT, strRreportBuf);
            }
        }
        else if (alg_type == DRV_HASH_ALG_TYPE_SHA1)
        {
            /*input:'123456' sha-1: 7c4a8d09ca3762af61e59520943dc26494f8941b*/
            if (cpu_to_be32(digest[0]) != 0x7C4A8D09 || cpu_to_be32(digest[1]) != 0xCA3762AF
                || cpu_to_be32(digest[2]) != 0x61E59520 || cpu_to_be32(digest[3]) != 0x943DC264
                || cpu_to_be32(digest[4]) != 0x94F8941B)
            {
                sprintf(strRreportBuf, "[result] Sha1_Hash - FAIL\n");
                printk(RED_FONT "%s" WHITE_FONT, strRreportBuf);
                ut_stress_fail_halt();
            }
            else
            {
                sprintf(strRreportBuf, "[result] Sha1_Hash - PASS\n");
                printk(GREEN_FONT "%s" WHITE_FONT, strRreportBuf);
            }
        }
    }
}

#ifdef SUPPORT_SM
static void _UtSm3Hash(drv_hash_config *pstSm3Handle, char *pu8Buf, int s32Size)
{
    u32                u32InputSize = 0;
    u32                u32InBufSize;
    void *             pInBufVirtAddr = NULL;
    unsigned long long u64InBufPhyAddr;
    u32                u32Left;
    u32                u32BufOffset  = 0;
    u64                u64TotalBits  = 0;
    u8                 u8FixedCase   = 0;
    u8                 sm3digest[32] = {0};
    drv_hash_state     ctx           = {0};
    pstSm3Handle->ctx                = &ctx;
    pstSm3Handle->async              = 0;
    pstSm3Handle->digest             = sm3digest;

    if (pu8Buf == NULL || s32Size == 0)
    {
        int i;

        pu8Buf  = (char *)vmalloc(SM3_TEST_FIXED_STR_LEN);
        s32Size = SM3_TEST_FIXED_STR_LEN;
        for (i = 0; i < SM3_TEST_FIXED_STR_LEN; i++)
        {
            pu8Buf[i] = (i % 256);
        }

        u8FixedCase = 1;
    }

    u64TotalBits = (s32Size << 3);

    if (s32Size <= SM3_DATA_SIZE_MAX)
    {
        pstSm3Handle->alg_type  = DRV_HASH_ALG_TYPE_SM3;
        pstSm3Handle->work_mode = DRV_HASH_WORK_MODE_AUTO;
        u32InBufSize            = s32Size;
        pInBufVirtAddr          = alloc_dmem("SM3", u32InBufSize, &u64InBufPhyAddr);
        memcpy(pInBufVirtAddr, pu8Buf, s32Size);
        u32InputSize = s32Size;

        pstSm3Handle->src_phys = u64InBufPhyAddr;
        pstSm3Handle->src_virt = pInBufVirtAddr;
        pstSm3Handle->len      = u32InputSize;
        drv_hash_run(pstSm3Handle);
    }
    else
    {
        u32 u32WriteSize = 0;
        u32Left          = s32Size;
        u32InBufSize     = SM3_DATA_SIZE_MAX + SM3_BLOCK_SIZE;
        pInBufVirtAddr   = alloc_dmem("SM3", u32InBufSize, &u64InBufPhyAddr);

        pstSm3Handle->alg_type  = DRV_HASH_ALG_TYPE_SM3;
        pstSm3Handle->work_mode = DRV_HASH_WORK_MODE_MANUAL;
        drv_hash_manual_init(&ctx);

        while (u32Left >= SM3_DATA_SIZE_MAX)
        {
            memcpy(pInBufVirtAddr, pu8Buf + u32BufOffset, SM3_DATA_SIZE_MAX);

            pstSm3Handle->src_phys = u64InBufPhyAddr;
            pstSm3Handle->src_virt = pInBufVirtAddr;
            pstSm3Handle->len      = SM3_DATA_SIZE_MAX;
            drv_hash_run(pstSm3Handle);

            u32Left -= SM3_DATA_SIZE_MAX;
            u32BufOffset += SM3_DATA_SIZE_MAX;
        }

        memset(pInBufVirtAddr, 0, u32InBufSize);

        if (u32Left > 0)
        {
            memcpy(pInBufVirtAddr, pu8Buf + u32BufOffset, u32Left);
            u32WriteSize += u32Left;
        }

        if ((u32Left % SM3_BLOCK_SIZE) < SM3_BLOCK_SIZE - 8)
        {
            *((u8 *)pInBufVirtAddr + u32WriteSize) = 0x80;
            u32WriteSize += (SM3_BLOCK_SIZE - (u32Left % SM3_BLOCK_SIZE));
        }
        else
        {
            *((u8 *)pInBufVirtAddr + u32WriteSize) = 0x80;
            u32WriteSize += (u32Left / SM3_BLOCK_SIZE + 1) * SM3_BLOCK_SIZE + SM3_BLOCK_SIZE;
        }
        *((u8 *)pInBufVirtAddr + u32WriteSize - 1) = (u64TotalBits >> 0) & 0xFF;
        *((u8 *)pInBufVirtAddr + u32WriteSize - 2) = (u64TotalBits >> 8) & 0xFF;
        *((u8 *)pInBufVirtAddr + u32WriteSize - 3) = (u64TotalBits >> 16) & 0xFF;
        *((u8 *)pInBufVirtAddr + u32WriteSize - 4) = (u64TotalBits >> 24) & 0xFF;
        *((u8 *)pInBufVirtAddr + u32WriteSize - 5) = (u64TotalBits >> 32) & 0xFF;
        *((u8 *)pInBufVirtAddr + u32WriteSize - 6) = (u64TotalBits >> 40) & 0xFF;
        *((u8 *)pInBufVirtAddr + u32WriteSize - 7) = (u64TotalBits >> 48) & 0xFF;
        *((u8 *)pInBufVirtAddr + u32WriteSize - 8) = (u64TotalBits >> 56) & 0xFF;

        pstSm3Handle->src_phys = u64InBufPhyAddr;
        pstSm3Handle->src_virt = pInBufVirtAddr;
        pstSm3Handle->len      = u32WriteSize;
        drv_hash_run(pstSm3Handle);
        drv_hash_manual_final(pstSm3Handle);
    }

    free_dmem("SM3", u32InBufSize, pInBufVirtAddr, u64InBufPhyAddr);

    if (u8FixedCase)
    {
        vfree(pu8Buf);
        if (memcmp(pstSm3Handle->digest, g_u8Sm3FixedCaseHash, SM3_DIGEST_SIZE) != 0)
        {
            printk(RED_FONT "%s" WHITE_FONT, "[result] SM3_Hash - FAIL\n");
            ut_stress_fail_halt();
        }
        else
        {
            printk(GREEN_FONT "%s" WHITE_FONT, "[result] SM3_Hash - PASS\n");
        }
    }
}
#endif

unsigned char PKCS_verify(unsigned char *digest, unsigned char *signature, u32 siglen)
{
    unsigned char count;
    signature += siglen - 31;
    for (count = 0; count != 32 && *(digest + count) == *(signature + count); count++) // compare 256 bits
        ;

    if (count != 32)
    {
        return 0;
    }

    return 1;
}

static void Rsa_EncDecrypt(drv_akcipher_config *rsa, char *date, unsigned int datelen, char *Ndate, char *Edate,
                           unsigned int len, char *out)
{
    rsa->key_sel       = DRV_AKCIPHER_KEY_SEL_SW;
    rsa->alg_type      = DRV_AKCIPHER_ALG_TYPE_RSA;
    rsa->rsa.key_n     = Ndate;
    rsa->rsa.dst_virt  = out;
    rsa->key_n_len     = len;
    rsa->rsa.key_e     = Edate;
    rsa->rsa.key_e_len = len;
    rsa->rsa.src_virt  = date;
    rsa->rsa.data_len  = datelen;
#ifndef SUPPORT_PKA
    if (rsa->rsa.key_e[0] == 0)
        rsa->rsa.key_type = DRV_AKCIPHER_KEY_TYPE_PUB;
    else
        rsa->rsa.key_type = DRV_AKCIPHER_KEY_TYPE_PRI;
#endif
    drv_akcipher_run(rsa);
}

void rsa2048_Crypto(void)
{
    drv_akcipher_config rsa_en   = {0};
    char                out[256] = {0};
    memset(&rsa_en, 0, sizeof(rsa_en));
    Rsa_EncDecrypt(&rsa_en, g_date, sizeof(g_date), N_2048, E_2048, 256, out);
    memset(&rsa_en, 0, sizeof(rsa_en));
    Rsa_EncDecrypt(&rsa_en, out, 256, N_2048, Pexponent_2048, 256, out);

    if (!memcmp(&out[256 - (sizeof(g_date))], g_date, sizeof(g_date)))
    {
        sprintf(strRreportBuf, "[result] %s - PASS\n", __FUNCTION__);
        printk(GREEN_FONT "%s" WHITE_FONT, strRreportBuf);
    }
    else
    {
        printk("decrypt:\n");
        Dump_data(&out[256 - (sizeof(g_date))], sizeof(g_date));

        printk("date:\n");
        Dump_data(&g_date[0], sizeof(g_date));

        sprintf(strRreportBuf, "[result] %s - FAIL\n", __FUNCTION__);
        printk(RED_FONT "%s" WHITE_FONT, strRreportBuf);
        ut_stress_fail_halt();
    }
}

void rsa_pendingdate(char *data, int size, char *sha)
{
    int i, nsize;

    memcpy(&data[size - 32], sha, 32);
    memcpy(&data[size - 32 - sizeof(pendingdate)], pendingdate, sizeof(pendingdate));

    nsize = size - 32 - sizeof(pendingdate);

    for (i = 0; i < nsize; i++)
    {
        if (i <= 1)
            *(data + i) = i;
        else
            *(data + i) = 0xff;
    }
}

//签章
void rsa2048_test_signature(void)
{
    drv_akcipher_config rsa_en          = {0};
    drv_hash_config     sha             = {0};
    char                sha_result[256] = {0};
    char                rsa_out[256]    = {0};
    u32                 digest[8]       = {0};
    memset(&rsa_en, 0, sizeof(rsa_en));

    Sha_Hash(DRV_HASH_ALG_TYPE_SHA256, DRV_HASH_WORK_MODE_MANUAL, &sha, g_date, sizeof(g_date), digest);
    rsa_pendingdate(sha_result, 256, (char *)digest);

    Rsa_EncDecrypt(&rsa_en, sha_result, 256, N_2048, Pexponent_2048, 256, rsa_out);

    if (!memcmp(&sign_2048[0], &rsa_out[0], sizeof(sign_2048)))
    {
        sprintf(strRreportBuf, "[result] %s - PASS\n", __FUNCTION__);
        printk(GREEN_FONT "%s" WHITE_FONT, strRreportBuf);
    }
    else
    {
        printk("sign_2048:\n");
        Dump_data(&sign_2048[0], 256);

        printk("rsa out:\n");
        Dump_data(&rsa_out[0], 256);

        sprintf(strRreportBuf, "[result] %s - FAIL\n", __FUNCTION__);
        printk(RED_FONT "%s" WHITE_FONT, strRreportBuf);
        ut_stress_fail_halt();
    }
}

//验签
void rsa2048_sigauth(void)
{
    int                 size;
    int                 ret;
    drv_akcipher_config rsa          = {0};
    drv_hash_config     sha          = {0};
    char                rsa_out[256] = {0};
    u32                 digest[8]    = {0};

    memset(&rsa, 0, sizeof(rsa));
    memset(&sha, 0, sizeof(sha));
    size = sizeof(g_date) / sizeof(g_date[0]);

    Sha_Hash(DRV_HASH_ALG_TYPE_SHA256, DRV_HASH_WORK_MODE_MANUAL, &sha, g_date, size, digest);
    Rsa_EncDecrypt(&rsa, sign_2048, sizeof(sign_2048), N_2048, E_2048, 256, rsa_out);

    ret = PKCS_verify((u8 *)digest, (u8 *)rsa_out, (256 - 1));
    if (ret && digest[0] != 0)
    {
        sprintf(strRreportBuf, "[result] %s - PASS\n", __FUNCTION__);
        printk(GREEN_FONT "%s" WHITE_FONT, strRreportBuf);
    }
    else
    {
        printk("SHA256 out:\n");
        Dump_data(digest, 32);
        printk("\n");

        printk("RSA out:\n");
        Dump_data(rsa_out, 64 * 4);

        printk("\n");
        sprintf(strRreportBuf, "[result] %s - FAIL\n", __FUNCTION__);
        printk(RED_FONT "%s" WHITE_FONT, strRreportBuf);
        ut_stress_fail_halt();
    }
}

#ifdef SUPPORT_RSA4096

void rsa4096_Crypto(void)
{
    int                 i;
    drv_akcipher_config rsa_en       = {0};
    char                rsa_out[512] = {0};

    memset(&rsa_en, 0, sizeof(rsa_en));

    Rsa_EncDecrypt(&rsa_en, g_date, sizeof(g_date), N_4096, E_4096, 512, rsa_out);
    memset(&rsa_en, 0, sizeof(rsa_en));
    Rsa_EncDecrypt(&rsa_en, (char *)rsa_out, 512, N_4096, Pexponent_4096, 512, rsa_out);

    if (!memcmp(&rsa_out[512 - (sizeof(g_date))], g_date, sizeof(g_date)))
    {
        sprintf(strRreportBuf, "[result] %s - PASS\n", __FUNCTION__);
        printk(GREEN_FONT "%s" WHITE_FONT, strRreportBuf);
    }
    else
    {
        printk("decrypt:\n");
        Dump_data(&rsa_out[512 - (sizeof(g_date))], sizeof(g_date) / 4);

        printk("date:\n");
        Dump_data(&g_date[0], sizeof(g_date));

        sprintf(strRreportBuf, "[result] %s - FAIL\n", __FUNCTION__);
        printk(RED_FONT "%s" WHITE_FONT, strRreportBuf);
        ut_stress_fail_halt();
    }
}

void rsa4096_sigauth(void)
{
    int size;

    int                 ret, i;
    drv_akcipher_config rsa          = {0};
    drv_hash_config     sha          = {0};
    char                rsa_out[512] = {0};
    u32                 digest[8]    = {0};

    memset(&rsa, 0, sizeof(rsa));
    memset(&sha, 0, sizeof(sha));
    size = sizeof(g_date) / sizeof(g_date[0]);

    Sha_Hash(DRV_HASH_ALG_TYPE_SHA256, DRV_HASH_WORK_MODE_MANUAL, &sha, g_date, size, digest);
    Rsa_EncDecrypt(&rsa, sign_4096, sizeof(sign_4096), N_4096, E_4096, 512, rsa_out);

    ret = PKCS_verify((u8 *)digest, (u8 *)rsa_out, (512 - 1));
    if (ret)
    {
        sprintf(strRreportBuf, "[result] %s - PASS\n", __FUNCTION__);
        printk(GREEN_FONT "%s" WHITE_FONT, strRreportBuf);
    }
    else
    {
        sprintf(strRreportBuf, "[result] %s - Fail\n", __FUNCTION__);
        printk(RED_FONT "%s" WHITE_FONT, strRreportBuf);

        printk("SHA256 out:\n");
        for (i = 0; i < 8; i++)
        {
            printk("%X\n", digest[i]);
        }
        printk("\n");
        printk("RSA out:\n");
        for (i = 0; i < 32; i++)
        {
            printk("%X", rsa_out[i]);
        }
    }
}

#ifdef SUPPORT_PKA
void pka_ecc512_test(void)
{
    int           i;
    unsigned long result_Qx[16];
    unsigned long result_Qy[16];

    /* setp1 get result */
    ECC2_REG32(PKA_BANK_MAIN_CTL) = 0x04; // D_ram selection
    for (i = 0; i <= 0xF; i++)
    {
        ECC0_REG32(i) = ecc_512_0[i];
    }

    ECC2_REG32(PKA_BANK_MAIN_CTL)    = 0x00;       // Control Register selection
    ECC0_REG32(PKA_BANK_FLAGS)       = 0x00;       // Write flags
    ECC0_REG32(PKA_BANK_ENTRY_PIONT) = 0x11;       // Entry Point Set to calc_r_inv = 11
    ECC0_REG32(PKA_BANK_PROBABILITY) = 0x00;       // Setup Dial-a-DTA for 0%
    ECC0_REG32(PKA_BANK_IRQ_EN)      = 0x40000000; // Setup interrupt enable register
    ECC0_REG32(PKA_BANK_MAIN_CTL)    = 0x80000300; // Start CLUE operation for 512-bits

    // Wait until r^(-1) precomputation is done
    while ((ECC0_REG32(PKA_BANK_STACK_PIONT) & 0x00000001) != 0x00000000)
        ; // Check stack point is 0
    while ((ECC0_REG32(PKA_BANK_ISR_STATUS) & 0x40ff0000) != 0x40000000)
        ;

    ECC0_REG32(PKA_BANK_STAT) = 0x40000000;
    while ((ECC0_REG32(PKA_BANK_STAT) & 0xf0ff0000) != 0x00000000)
        ; // Check cleared status

    // step2
    ECC2_REG32(PKA_BANK_MAIN_CTL) = 0x00; // Control Register selection
    ECC0_REG32(PKA_BANK_FLAGS)    = 0x00; // Write flags

    ECC0_REG32(PKA_BANK_ENTRY_PIONT) = 0x10;
    ECC0_REG32(PKA_BANK_PROBABILITY) = 0x00;

    ECC0_REG32(PKA_BANK_IRQ_EN)   = 0x40000000;
    ECC0_REG32(PKA_BANK_MAIN_CTL) = 0x80000300;

    while ((ECC0_REG32(PKA_BANK_STACK_PIONT) & 0x0F) != 0x00000000)
        ; // Check stack point is 0
    while ((ECC0_REG32(PKA_BANK_STAT) & 0x40000000) != 0x40000000)
        ; // Check expected status
    while ((ECC0_REG32(PKA_BANK_ISR_STATUS) & 0x50ff0000) != 0x50000000)
        ; // Check expected status: stop reason

    ECC0_REG32(PKA_BANK_STAT) = 0x40000000; // Clear Status
    while ((ECC0_REG32(PKA_BANK_STAT) & 0xffffffff) != 0x0)
        ; // Check cleared status

    //  step 3
    ECC2_REG32(PKA_BANK_MAIN_CTL) = 0x00; // Control Register selection
    ECC0_REG32(PKA_BANK_FLAGS)    = 0x00; // Write flags

    ECC0_REG32(PKA_BANK_ENTRY_PIONT) = 0x12;
    ECC0_REG32(PKA_BANK_PROBABILITY) = 0x00;
    ECC0_REG32(PKA_BANK_IRQ_EN)      = 0x40000000;
    ECC0_REG32(PKA_BANK_MAIN_CTL)    = 0x80000300;
    while ((ECC0_REG32(PKA_BANK_STACK_PIONT) & 0x0F) != 0x00000000)
        ; // Check stack point is 0
    while ((ECC0_REG32(PKA_BANK_STAT) & 0x40FF0000) != 0x40000000)
        ; // Check expected status

    ECC0_REG32(PKA_BANK_STAT) = 0x40000000; // Clear Status
    while ((ECC0_REG32(PKA_BANK_STAT) & 0xf0ff0000) != 0x0)
        ; // Check cleared status

    // step4
    ECC2_REG32(PKA_BANK_MAIN_CTL) = 0x00000001; // A RAM

    for (i = 0; i <= 0xF; i++)
    {
        ECC0_REG32(0x20 + i) = ecc_512_1[i];
    }

    ECC2_REG32(PKA_BANK_MAIN_CTL) = 0x00000002; // A RAM
    for (i = 0; i <= 0xF; i++)
    {
        ECC0_REG32(0x20 + i) = ecc_512_2[i];
    }

    ECC2_REG32(PKA_BANK_MAIN_CTL) = 0x00000001; // A RAM
    for (i = 0; i <= 0xF; i++)
    {
        ECC0_REG32(0x60 + i) = ecc_512_3[i];
    }

    ECC2_REG32(PKA_BANK_MAIN_CTL) = 0x00000004; // A RAM

    ECC0_REG32(0x70) = 0x11034401;
    for (i = 0; i < 0xF; i++)
    {
        ECC0_REG32(0x71 + i) = 0x0000;
    }

    ECC2_REG32(PKA_BANK_MAIN_CTL) = 0x00000000; // A RAM
    ECC0_REG32(0xf)               = 0x00000000;
    ECC0_REG32(0x9)               = 0x00000000;

    ECC0_REG32(0x01) = 0x19;
    ECC0_REG32(0x11) = 0x00;
    ECC0_REG32(0x10) = 0x40000000;
    ECC0_REG32(0x00) = 0x80000300;

    while ((ECC0_REG32(0x04) & 0xf) != 0x0)
        ; // Check stack point is 0
    while ((ECC0_REG32(0x02) & 0x40ff0000) != 0x40000000)
        ; // Check expected status: stop reason should be 0 (Normal)

    ECC0_REG32(0x08) = 0x40000000; // Clear Status
    while ((ECC0_REG32(0x08) & 0xf0ff0000) != 0x00000000)
        ; // Check cleared status

    ECC2_REG32(PKA_BANK_MAIN_CTL) = 0x01;

    for (i = 0x0; i <= 0xf; i++) // Read result value of c from register A0
    {
        result_Qx[i] = ECC0_REG32(0x20 + i);
    }

    ECC2_REG32(PKA_BANK_MAIN_CTL) = 0x02;

    for (i = 0x0; i <= 0xf; i++) // Read result value of c from register A0
    {
        result_Qy[i] = ECC0_REG32(0x20 + i);
    }
    if (!memcmp(result_Qx, ecc_512_Qx, sizeof(ecc_512_Qx)) && !memcmp(result_Qy, ecc_512_Qy, sizeof(ecc_512_Qy)))
    {
        sprintf(strRreportBuf, "[result] %s - PASS\n", __FUNCTION__);
        printk(GREEN_FONT "%s" WHITE_FONT, strRreportBuf);
    }
    else
    {
        printk("result Qx:\n");
        Dump_data(result_Qx, sizeof(result_Qx));

        printk("right Qx:\n");
        Dump_data(ecc_512_Qx, sizeof(ecc_512_Qx));

        printk("result Qy:\n");
        Dump_data(result_Qy, sizeof(result_Qy));

        printk("right Qy:\n");
        Dump_data(ecc_512_Qy, sizeof(ecc_512_Qy));

        sprintf(strRreportBuf, "[result] %s - FAIL\n", __FUNCTION__);
        printk(GREEN_FONT "%s" WHITE_FONT, strRreportBuf);
        ut_stress_fail_halt();
    }
}
#endif
#endif

int base64_decode(char *base64, unsigned char *bindata)
{
    int           i = 0, j = 0;
    unsigned int  k       = 0;
    unsigned int  temp[4] = {0};
    unsigned char jump    = 0;

    for (i = 0, j = 0; base64[i] != '\0'; i += 4)
    {
        memset(temp, 0xFF, sizeof(temp));
        jump = 0;

        for (k = 0; k < 3; k++)
        {
            if (base64[i + k] == 0x0a)
            {
                if (k == 0)
                    i++;
                else
                    jump = 1;
            }
        }

        for (k = 0; k < 64; k++)
        {
            if (g_base64_char[k] == base64[i])
                temp[0] = k;
        }
        for (k = 0; k < 64; k++)
        {
            if (g_base64_char[k] == base64[i + 1 + jump])
                temp[1] = k;
        }
        for (k = 0; k < 64; k++)
        {
            if (g_base64_char[k] == base64[i + 2 + jump])
                temp[2] = k;
        }
        for (k = 0; k < 64; k++)
        {
            if (g_base64_char[k] == base64[i + 3 + jump])
                temp[3] = k;
        }

        bindata[j++] = ((unsigned char)(((unsigned char)(temp[0] << 2)) & 0xFC))
                       | ((unsigned char)((unsigned char)(temp[1] >> 4) & 0x03));
        if (base64[i + 2 + jump] == '=')
        {
            break;
        }

        bindata[j++] = ((unsigned char)(((unsigned char)(temp[1] << 4)) & 0xF0))
                       | ((unsigned char)((unsigned char)(temp[2] >> 2) & 0x0F));
        if (base64[i + 3 + jump] == '=')
        {
            break;
        }

        bindata[j++] = ((unsigned char)(((unsigned char)(temp[2] << 6)) & 0xF0)) | ((unsigned char)(temp[3] & 0x3F));
        if (jump != 0)
            i++;
    }

    return j;
}

char pem_GetChar(parseinfo_t *stparse)
{
    char c = 0x0;

    if (stparse->buf_left_bytes != 0)
    {
        c = *stparse->buf_offset++;
    }

    if (stparse->buf_left_bytes == 0)
        stparse->buf_left_bytes = 0;
    else
        stparse->buf_left_bytes--;

    return (c);
}

void pem_Movepoint(parseinfo_t *stparse, int num)
{
    if (stparse->buf_left_bytes >= num)
    {
        stparse->buf_offset += num;
        stparse->buf_left_bytes -= num;
    }
}

char pem_GetnextChar(parseinfo_t *stparse, int num)
{
    char c = 0x0;

    if ((stparse->buf_left_bytes - num) != 0)
    {
        c = *(stparse->buf_offset + num);
    }

    return (c);
}

char pem_GetMarker(parseinfo_t *stparse, int value)
{
    char c;
    do
    {
        c = pem_GetChar(stparse);

        if (stparse->buf_left_bytes == 0)
            break;

    } while (c != value);

    return pem_GetChar(stparse);
}

int pem_Parse(parseinfo_t *stparse)
{
    unsigned char c, c1, c2;
    unsigned char Nowchar;
    int           b_private = 0;

    c = pem_GetMarker(stparse, 0x30);
    if (c == E_KEY)
    {
        c1 = pem_GetChar(stparse);
        c2 = pem_GetChar(stparse);
        if (c1 == 0x04 && c2 == 0xa4)
        {
            stparse->rsa_size = 256;
            UT_CIPHER_DBG("rsa2048\n");
        }
        else if (c1 == 0x09 && c2 == 0x28)
        {
            stparse->rsa_size = 512;
            UT_CIPHER_DBG("rsa4096\n");
        }
    }

    for (;;)
    {
        c = pem_GetMarker(stparse, 0x02);
        if (c == E_KEY)
        {
            c1 = pem_GetChar(stparse);
            c2 = pem_GetChar(stparse);

            if (stparse->rsa_size == 512)
            {
                if (c1 == (0x02) && (c2 == 0x01) && b_private == 0)
                {
                    UT_RSA_CIPHER_DBG("--public key\n");
                    Nowchar = pem_GetnextChar(stparse, 0);
                    if (Nowchar == 0x00)
                    {
                        stparse->publickey = stparse->buf_offset + 1;
                        if (g_RSA_MSG)
                        {
                            Dump_data(stparse->buf_offset + 1, stparse->rsa_size);
                        }
                    }
                    else
                    {
                        stparse->publickey = stparse->buf_offset;
                        if (g_RSA_MSG)
                        {
                            Dump_data(stparse->buf_offset, stparse->rsa_size);
                        }
                    }
                    pem_Movepoint(stparse, stparse->rsa_size);
                    b_private = 1;
                }
                else if (c1 == (0x02) && (c2 == 0x01) && b_private == 1)
                {
                    Nowchar = pem_GetnextChar(stparse, 0);
                    UT_RSA_CIPHER_DBG("--private E key\n");
                    if (Nowchar == 0x00)
                    {
                        stparse->private_Ekey = stparse->buf_offset + 1;
                        if (g_RSA_MSG)
                            Dump_data(stparse->buf_offset + 1, stparse->rsa_size);
                    }
                    else
                    {
                        stparse->private_Ekey = stparse->buf_offset;
                        if (g_RSA_MSG)
                            Dump_data(stparse->buf_offset, stparse->rsa_size);
                    }
                    pem_Movepoint(stparse, stparse->rsa_size);
                }
            }
            else if (stparse->rsa_size == 256)
            {
                if (c1 == (0x01) && (c2 == 0x01))
                {
                    UT_RSA_CIPHER_DBG("--public key\n");
                    Nowchar = pem_GetnextChar(stparse, 0);
                    if (Nowchar == 0x00)
                    {
                        stparse->publickey = stparse->buf_offset + 1;
                        if (g_RSA_MSG)
                            Dump_data(stparse->buf_offset + 1, stparse->rsa_size);
                    }
                    else
                    {
                        stparse->publickey = stparse->buf_offset;
                        if (g_RSA_MSG)
                            Dump_data(stparse->buf_offset, stparse->rsa_size);
                    }
                    pem_Movepoint(stparse, stparse->rsa_size);
                }
                if (c1 == (0x01) && (c2 == 0x00))
                {
                    Nowchar = pem_GetnextChar(stparse, 0);
                    UT_RSA_CIPHER_DBG("--private E key\n");
                    if (Nowchar == 0x00)
                    {
                        stparse->private_Ekey = stparse->buf_offset + 1;
                        if (g_RSA_MSG)
                            Dump_data(stparse->buf_offset + 1, stparse->rsa_size);
                    }
                    else
                    {
                        stparse->private_Ekey = stparse->buf_offset;
                        if (g_RSA_MSG)
                            Dump_data(stparse->buf_offset, stparse->rsa_size);
                    }
                    pem_Movepoint(stparse, stparse->rsa_size);
                }
            }
        }
        /*
        if(c == E_PUBLIC_E)
        {
            UT_CIPHER_DBG("public E key\n");
            stparse->public_Ekey = stparse->buf_offset;
            Dump_data(stparse->buf_offset, 3);
        }
        */

        if (c == 0)
            break;
        if (stparse->buf_left_bytes == 0)
            break;
    }
    return 0;
}

static ssize_t aesdma_rsa(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    char        filename[32] = {0};
    UT_RSA_MODE run_op       = E_RSA_NULL_OP;
    parseinfo_t st_parse;

    int write = 0, out_binary = 0, out_pem = 0;
    int header_size = 0, pem_size = 0, binary_size = 0;

    void *             p_binary_va     = NULL;
    void *             p_pem_va        = NULL;
    void *             p_pem_decode_va = NULL;
    unsigned long long p_binary_pa;
    unsigned long long p_pem_pa;
    unsigned long long p_pem_decode_pa;

    if (NULL != buf)
    {
        char *pBuf  = (char *)buf;
        char *p_val = NULL;
        char *pName = NULL;
        while (1)
        {
            pName = strsep(&pBuf, "=");

            if (pName != NULL && strncmp(pName, "crypto", 6) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto rsa_usage;
                if (CamOsStrtol(p_val, NULL, 10) == 1)
                {
                    run_op = E_RSA_TEST_ENCRYPT_DECRYPT;
                }
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "test_sig", 8) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto rsa_usage;
                if (CamOsStrtol(p_val, NULL, 10) == 1)
                {
                    run_op = E_RSA_TEST_SIGN_VERIFY;
                }
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "all", 3) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto rsa_usage;
                if (CamOsStrtol(p_val, NULL, 10) == 1)
                {
                    run_op = E_RSA_TEST_ALL;
                }
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "header", 6) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto rsa_usage;
                header_size = CamOsStrtol(p_val, NULL, 10);

                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "sign", 4) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto rsa_usage;
                run_op = E_RSA_OUTBINARY_SIGN;

                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "verify", 6) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto rsa_usage;
                run_op = E_RSA_OUTBINARY_VERIFY;

                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "write", 5) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto rsa_usage;
                write = CamOsStrtol(p_val, NULL, 10);

                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "binary", 6) == 0)
            {
                struct file *fp_binary = NULL;
                p_val                  = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto rsa_usage;

                memset(filename, 0, sizeof(filename));
                memcpy(filename, p_val, (strlen(p_val)));
                if (filename[strlen(p_val) - 1] == '\n')
                    filename[strlen(p_val) - 1] = '\0';

                fp_binary = OpenFile(filename, O_RDWR, 0644); //| O_CREAT
                if (fp_binary)
                {
                    printk("Open  %s success:\n", filename);
                }
                else
                {
                    printk("Open  %s NG:\n", filename);
                    return n;
                }
                binary_size = Get_FileSize(fp_binary);

                p_binary_va = alloc_dmem(INPUT_FILE_RSA_BINARY, binary_size, &p_binary_pa);

                ReadFile(fp_binary, p_binary_va, binary_size);
                CloseFile(fp_binary);
                out_binary = 1;
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "pem", 3) == 0)
            {
                char         pem_name[32] = {0};
                struct file *fp_pem       = NULL;
                p_val                     = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto rsa_usage;

                memcpy(pem_name, p_val, (strlen(p_val)));
                if (pem_name[strlen(p_val) - 1] == '\n')
                    pem_name[strlen(p_val) - 1] = '\0';

                fp_pem = OpenFile(pem_name, O_RDONLY, 0666); //| O_CREAT O_RDONLY
                if (fp_pem)
                {
                    printk("Open  %s success:\n", pem_name);
                }
                else
                {
                    printk("Open  %s NG:\n", pem_name);
                    return n;
                }
                pem_size = Get_FileSize(fp_pem);

                p_pem_va        = alloc_dmem(INPUT_FILE_RSA_PEM, pem_size * 2, &p_pem_pa);
                p_pem_decode_va = p_pem_va + pem_size;
                p_pem_decode_pa = p_pem_pa + pem_size;
                memset(p_pem_decode_va, 0, pem_size);
                ReadFile(fp_pem, p_pem_va, pem_size);
                CloseFile(fp_pem);

                st_parse.buf_left_bytes = base64_decode((void *)p_pem_va, (void *)p_pem_decode_va);
                st_parse.buf_offset     = p_pem_decode_va;

                if (g_RSA_MSG)
                {
                    UT_CIPHER_DBG("base64 decrypt date:\n");
                    Dump_data(p_pem_decode_va, st_parse.buf_left_bytes);
                }

                pem_Parse(&st_parse);

                out_pem = 1;
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "help", 4) == 0)
            {
                goto rsa_usage;
            }

            if (pName == NULL)
            {
                break;
            }
        }
    }
    else
        goto rsa_usage;

    if (run_op == E_RSA_TEST_ENCRYPT_DECRYPT)
    {
        rsa2048_Crypto();
    }
    else if (run_op == E_RSA_TEST_SIGN_VERIFY)
    {
        rsa2048_test_signature();
        rsa2048_sigauth();
    }
    else if (run_op == E_RSA_TEST_ALL)
    {
        rsa2048_Crypto();
        rsa2048_test_signature();
        rsa2048_sigauth();
#ifdef SUPPORT_RSA4096
        rsa4096_sigauth();
        rsa4096_Crypto();
#ifdef SUPPORT_PKA
        pka_ecc512_test();
#endif
#endif
    }
    else if (run_op == E_RSA_OUTBINARY_SIGN)
    {
        if (out_binary == 1 && out_pem == 1)
        {
            drv_akcipher_config rsa_en          = {0};
            drv_hash_config     sha             = {0};
            char                sha_result[512] = {0};
            char                rsa_out[512]    = {0};
            u32                 digest[8]       = {0};
            Sha_Hash(DRV_HASH_ALG_TYPE_SHA256, DRV_HASH_WORK_MODE_MANUAL, &sha, (char *)(p_binary_va + header_size),
                     (binary_size - header_size), digest);
            rsa_pendingdate(sha_result, st_parse.rsa_size, (char *)digest);
            UT_CIPHER_DBG("sha out: \n");
            Dump_data(sha_result, st_parse.rsa_size);

            Rsa_EncDecrypt(&rsa_en, sha_result, st_parse.rsa_size, st_parse.publickey, st_parse.private_Ekey,
                           st_parse.rsa_size, rsa_out);
            UT_CIPHER_DBG("rsa out: \n");
            Dump_data(rsa_out, st_parse.rsa_size);
            if (write == 1)
            {
                char         writename[16] = {0};
                struct file *fp_wfile      = NULL;

                sprintf(writename, "%s.sig", filename);
                fp_wfile = OpenFile(writename, O_RDWR | O_CREAT, 666);
                WriteFile(fp_wfile, p_binary_va, binary_size);
                WriteFile(fp_wfile, (char *)rsa_out, st_parse.rsa_size);
                printk("write data to %s success\n", writename);
                CloseFile(fp_wfile);
            }
        }
    }
    else if (run_op == E_RSA_OUTBINARY_VERIFY)
    {
        if (out_binary == 1 && out_pem == 1)
        {
            drv_akcipher_config rsa_en          = {0};
            drv_hash_config     sha             = {0};
            char                sha_result[512] = {0};
            char                rsa_out[512]    = {0};
            u32                 digest[8]       = {0};

            Sha_Hash(DRV_HASH_ALG_TYPE_SHA256, DRV_HASH_WORK_MODE_MANUAL, &sha, (char *)(p_binary_va + header_size),
                     (binary_size - st_parse.rsa_size), digest);
            rsa_pendingdate(sha_result, st_parse.rsa_size, (char *)digest);
            if (st_parse.rsa_size == 512)
                Rsa_EncDecrypt(&rsa_en, (char *)(p_binary_va + binary_size - st_parse.rsa_size), st_parse.rsa_size,
                               st_parse.publickey, E_4096, st_parse.rsa_size, rsa_out);
            if (st_parse.rsa_size == 256)
                Rsa_EncDecrypt(&rsa_en, (char *)(p_binary_va + binary_size - st_parse.rsa_size), st_parse.rsa_size,
                               st_parse.publickey, E_2048, st_parse.rsa_size, rsa_out);

            if (!memcmp(rsa_out, sha_result, st_parse.rsa_size))
            {
                sprintf(strRreportBuf, "[result] Verify RSA - PASS\n");
                printk(GREEN_FONT "%s" WHITE_FONT, strRreportBuf);
            }
            else
            {
                UT_CIPHER_DBG("rsa out: \n");
                Dump_data(rsa_out, st_parse.rsa_size);
                UT_CIPHER_DBG("sha out: \n");
                Dump_data(sha_result, st_parse.rsa_size);
                sprintf(strRreportBuf, "[result] %s - FAIL\n", __FUNCTION__);
                printk(RED_FONT "%s" WHITE_FONT, strRreportBuf);
                ut_stress_fail_halt();
            }
        }
    }

    if (p_pem_va != NULL)
        free_dmem(INPUT_FILE_RSA_PEM, pem_size, p_pem_va, p_pem_pa);

    if (p_binary_va != NULL)
        free_dmem(INPUT_FILE_RSA_BINARY, binary_size * 2, p_binary_va, p_binary_pa);

    return n;
rsa_usage:
    printk("rsa auto usage:\n");
    printk("   echo crypto=1   > sys/class/sstar_ut/aesdma/rsa   <begin to rsa  encrypt/decrypt  defalut>\n");
    printk("   echo test_sig=1 > sys/class/sstar_ut/aesdma/rsa   <begin to rsa signature/sigauth defalut>\n");
    printk(
        "   echo all=1      > sys/class/sstar_ut/aesdma/rsa   <begin to rsa encrypt/decrypt signature/sigauth "
        "defalut>\n");
    printk(
        "   echo pem=private.pem binary=image.sig.bin verify=1> sys/class/sstar_ut/aesdma/rsa    <verify "
        "image.sig.bin> "
        "\n");
    printk(
        "   echo pem=private.pem binary=image.bin sign=1 write=1 > sys/class/sstar_ut/aesdma/rsa <sign image.bin,and "
        "write result>\n");
    return n;
}
DEVICE_ATTR(rsa, 0200, NULL, aesdma_rsa);

static ssize_t aesdma_sha(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    char            filename[32] = {0};
    drv_hash_config sha          = {0};
    int             run_tset = 0, out_binary = 0, write = 0;
    int             header_size = 0, tailsize = 0, filesize = 0;

    void *             p_inbuf_va = NULL;
    unsigned long long p_inbuf_pa;

    u32 digest[8] = {0};
    if (NULL != buf)
    {
        char *pBuf  = (char *)buf;
        char *p_val = NULL;
        char *pName = NULL;
        while (1)
        {
            pName = strsep(&pBuf, "=");

            if (pName != NULL && strncmp(pName, "sha1", 4) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto sha_usage;
                if (CamOsStrtol(p_val, NULL, 10) == 1)
                {
                    Sha_Hash(DRV_HASH_ALG_TYPE_SHA1, DRV_HASH_WORK_MODE_MANUAL, &sha, NULL, 0, digest);
                }
                run_tset = 1;
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "sha256", 6) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto sha_usage;
                if (CamOsStrtol(p_val, NULL, 10) == 1)
                {
                    Sha_Hash(DRV_HASH_ALG_TYPE_SHA256, DRV_HASH_WORK_MODE_MANUAL, &sha, NULL, 0, digest);
                }
                run_tset = 0;
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "all", 3) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto sha_usage;
                if (CamOsStrtol(p_val, NULL, 10) == 1)
                {
                    Sha_Hash(DRV_HASH_ALG_TYPE_SHA1, DRV_HASH_WORK_MODE_MANUAL, &sha, NULL, 0, digest);
                    Sha_Hash(DRV_HASH_ALG_TYPE_SHA256, DRV_HASH_WORK_MODE_MANUAL, &sha, NULL, 0, digest);
                }
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "header", 6) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto sha_usage;
                header_size = CamOsStrtol(p_val, NULL, 10);

                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "tail", 4) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto sha_usage;
                tailsize = CamOsStrtol(p_val, NULL, 10);

                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "write", 5) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto sha_usage;
                write = CamOsStrtol(p_val, NULL, 10);

                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "binary", 6) == 0)
            {
                struct file *fp_file = NULL;
                p_val                = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto sha_usage;

                memcpy(filename, p_val, (strlen(p_val)));
                if (filename[strlen(p_val) - 1] == '\n')
                    filename[strlen(p_val) - 1] = '\0';

                fp_file = OpenFile(filename, O_RDWR, 0644); //| O_CREAT
                if (fp_file)
                {
                    UT_CIPHER_DBG("Open  %s success:\n", filename);
                }
                else
                {
                    printk("Open  %s NG:\n", filename);
                    return n;
                }
                filesize = Get_FileSize(fp_file);

                p_inbuf_va = alloc_dmem(INPUT_FILE_SHA, filesize, &p_inbuf_pa);

                ReadFile(fp_file, p_inbuf_va, filesize);
                CloseFile(fp_file);
                out_binary = 1;
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "help", 4) == 0)
            {
                goto sha_usage;
            }
            if (pName == NULL)
            {
                break;
            }
        }
    }
    else
        goto sha_usage;

    if (run_tset == 0 && out_binary == 1)
    {
        Sha_Hash(DRV_HASH_ALG_TYPE_SHA256, DRV_HASH_WORK_MODE_MANUAL, &sha, (char *)(p_inbuf_va + header_size),
                 (filesize - header_size - tailsize), digest);
        printk("<Jump Header(0x%x) tail(0x%x). sha256 calc date len(0x%x).> \n", header_size, tailsize,
               (filesize - header_size - tailsize));
        UT_CIPHER_DBG("SHA256 result:\n");
        Dump_data(digest, 32);
        if (write == 1)
        {
            char         writename[16] = {0};
            struct file *fp_wfile      = NULL;

            sprintf(writename, "%s.sha256.bin", filename);
            fp_wfile = OpenFile(writename, O_RDWR | O_CREAT, 666);
            WriteFile(fp_wfile, (char *)digest, 32);
            printk("write data to %s success\n", writename);
            CloseFile(fp_wfile);
        }
        free_dmem(INPUT_FILE_SHA, filesize, p_inbuf_va, p_inbuf_pa);
    }
    else if (run_tset == 1 && out_binary == 1)
    {
        Sha_Hash(DRV_HASH_ALG_TYPE_SHA1, DRV_HASH_WORK_MODE_MANUAL, &sha, ((char *)(p_inbuf_va + header_size)),
                 (filesize - header_size - tailsize), digest);
        printk("<Jump Header(0x%x) tail(0x%x). sha1 calc date len(0x%x).> \n", header_size, tailsize,
               (filesize - header_size - tailsize));
        printk("SHA1 result:\n");
        Dump_data(digest, 20);
        if (write == 1)
        {
            char         writename[16] = {0};
            struct file *fp_wfile      = NULL;

            sprintf(writename, "%s.sha1.bin", filename);
            fp_wfile = OpenFile(writename, O_RDWR | O_CREAT, 666);
            WriteFile(fp_wfile, (char *)digest, 20);
            printk("write data to %s success\n", writename);
            CloseFile(fp_wfile);
        }
        free_dmem(INPUT_FILE_SHA, filesize, p_inbuf_va, p_inbuf_pa);
    }

    return n;

sha_usage:
    printk("sha auto usage:\n");
    printk("   echo sha1=1   > /sys/class/sstar_ut/aesdma/sha              <start   sha1      defalut test>\n");
    printk("   echo sha256=1 > /sys/class/sstar_ut/aesdma/sha              <start   sha256    defalut test>\n");
    printk("   echo all=1    > /sys/class/sstar_ut/aesdma/sha              <start sha1/sha256 defalut test>\n");
    printk("   echo sha1=2   binary=xx > /sys/class/sstar_ut/aesdma/sha    <input binary to calc sha1>\n");
    printk("   echo sha256=2 binary=xx > /sys/class/sstar_ut/aesdma/sha    <input binary to calc sha256>\n");

    printk("   add < write=1 >              can write sha1/sha256 result file\n");
    printk("   add < header=xx tail=xx >    can jump binary header or tail\n");
    printk("\n");
    return n;
}
DEVICE_ATTR(sha, 0200, NULL, aesdma_sha);

static ssize_t aesdma_aes(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    int  keylen   = 0;
    int  run_tset = 0;
    char tmp[16]  = {0};
    char name[16] = {0};

    int  header_size = 0, filesize = 0, keysize;
    char filename[32] = {0};

    unsigned long long p_inbuf_pa;
    void *             p_inbuf_va = NULL;

    aes_cipher_t st_aes_cipher = {0};

    if (NULL != buf)
    {
        char *pBuf  = (char *)buf;
        char *p_val = NULL;
        char *pName = NULL;
        while (1)
        {
            pName = strsep(&pBuf, "=");

            if (pName != NULL && strncmp(pName, "keylen", 6) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto aes_usage;
                keylen = CamOsStrtol(p_val, NULL, 10);
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "ecb", 3) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto aes_usage;
                if (CamOsStrtol(p_val, NULL, 10) == 1)
                {
                    st_aes_cipher.E_ALGO_MODE = DRV_SKCIPHER_OP_MODE_ECB;
                    sprintf(tmp, "AES_ECB");
                    run_tset = 1;
                }
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "cbc", 3) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto aes_usage;
                if (CamOsStrtol(p_val, NULL, 10) == 1)
                {
                    st_aes_cipher.E_ALGO_MODE = DRV_SKCIPHER_OP_MODE_CBC;
                    sprintf(tmp, "AES_CBC");
                    run_tset = 1;
                }
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "ctr", 3) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto aes_usage;
                if (CamOsStrtol(p_val, NULL, 10) == 1)
                {
                    st_aes_cipher.E_ALGO_MODE = DRV_SKCIPHER_OP_MODE_CTR;
                    sprintf(tmp, "AES_CTR");
                    run_tset = 1;
                }
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "all", 3) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto aes_usage;
                if (CamOsStrtol(p_val, NULL, 10) == 1)
                {
                    run_tset = 2;
                }
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "header", 6) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto aes_usage;
                header_size = CamOsStrtol(p_val, NULL, 10);

                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "hwkey", 5) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto aes_usage;
                st_aes_cipher.hwkey      = CamOsStrtol(p_val, NULL, 10);
                st_aes_cipher.hwkey_flag = 1;
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "t_align", 7) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto aes_usage;
                st_aes_cipher.t_align = CamOsStrtol(p_val, NULL, 10);
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "EFFI", 4) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto aes_usage;

                st_aes_cipher.EFFI = CamOsStrtol(p_val, NULL, 10);
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "binary", 6) == 0)
            {
                struct file *fp_file = NULL;
                p_val                = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto aes_usage;

                memcpy(filename, p_val, (strlen(p_val)));
                if (filename[strlen(p_val) - 1] == '\n')
                    filename[strlen(p_val) - 1] = '\0';

                fp_file = OpenFile(filename, O_RDWR, 0644); //| O_CREAT
                if (fp_file)
                {
                    UT_CIPHER_DBG("Open  %s success:\n", filename);
                }
                else
                {
                    printk("Open  %s NG:\n", filename);
                    return n;
                }
                filesize = Get_FileSize(fp_file);

                p_inbuf_va = alloc_dmem(INPUT_FILE_AES, filesize, &p_inbuf_pa);

                ReadFile(fp_file, p_inbuf_va, filesize);
                CloseFile(fp_file);
                run_tset = 1;
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "aeskey", 6) == 0)
            {
                char         key_filename[32] = {0};
                struct file *fp_file          = NULL;
                p_val                         = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto aes_usage;

                memcpy(key_filename, p_val, (strlen(p_val)));
                if (key_filename[strlen(p_val) - 1] == '\n')
                    key_filename[strlen(p_val) - 1] = '\0';

                fp_file = OpenFile(key_filename, O_RDWR, 0644); //| O_CREAT
                if (fp_file)
                {
                    UT_CIPHER_DBG("Open  %s success:\n", key_filename);
                }
                else
                {
                    printk("Open  %s NG:\n", key_filename);
                    return n;
                }
                keysize = Get_FileSize(fp_file);
                if (keysize > 32)
                {
                    printk("aeskey len(%d) error :\n", keysize);
                    return n;
                }
                ReadFile(fp_file, st_aes_cipher.aeskey, keysize);
                CloseFile(fp_file);
                st_aes_cipher.aeskey_flag = 1;

                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "help", 4) == 0)
            {
                goto aes_usage;
            }
            if (pName == NULL)
            {
                break;
            }
        }
    }
    else
        goto aes_usage;

    if (keylen == 0)
        keylen = 128; // default test aes128

    st_aes_cipher.file_Virt = p_inbuf_va;
    st_aes_cipher.filelen   = filesize;

    if (run_tset == 1)
    {
        if (st_aes_cipher.hwkey_flag != 0)
        {
            keylen = 128;
            sprintf(name, "%s_HWKEY%d", tmp, st_aes_cipher.hwkey);
        }
        else
        {
            sprintf(name, "%s_%d", tmp, keylen);
        }
        if (st_aes_cipher.aeskey_flag == 1)
        {
            st_aes_cipher.keylen = keysize;
            printk("input key len %d\n", keysize);
        }
        st_aes_cipher.keylen = keylen / 8;
        TestAES_Algo(name, &st_aes_cipher);
    }
    if (run_tset == 2)
    {
        int i;
        for (i = 0; i < 3; i++)
        {
            int j, round;
            st_aes_cipher.keylen  = (128 + i * 64) / 8;
            st_aes_cipher.cut_len = 0;

            round = (st_aes_cipher.t_align) ? (3) : (0);
            for (j = 0; j <= round; j++)
            {
                if (st_aes_cipher.t_align == 1)
                {
                    st_aes_cipher.cut_len = (AEC_ALGO_DATA_SZ - 16) - j;
                }

                st_aes_cipher.E_ALGO_MODE = DRV_SKCIPHER_OP_MODE_ECB;
                sprintf(name, "AES_ECB_%d", st_aes_cipher.keylen * 8);
                TestAES_Algo(name, &st_aes_cipher);

                sprintf(name, "AES_CBC_%d", st_aes_cipher.keylen * 8);
                st_aes_cipher.E_ALGO_MODE = DRV_SKCIPHER_OP_MODE_CBC;
                TestAES_Algo(name, &st_aes_cipher);

                sprintf(name, "AES_CTR_%d", st_aes_cipher.keylen * 8);
                st_aes_cipher.E_ALGO_MODE = DRV_SKCIPHER_OP_MODE_CTR;
                TestAES_Algo(name, &st_aes_cipher);
            }
        }
    }

    if (p_inbuf_va != NULL)
    {
        free_dmem(INPUT_FILE_AES, filesize, p_inbuf_va, p_inbuf_pa);
    }
    return n;

aes_usage:
    printk("aes auto usage:\n");
    printk("   echo all=1 > /sys/class/sstar_ut/aesdma/aes\n");
    printk("   echo keylen=xx ecb/cbc/ctr=1 > /sys/class/sstar_ut/aesdma/aes\n");
    printk("   echo ecb/cbc/ctr=1 binary=xx hwkey=xx > /sys/class/sstar_ut/aesdma/aes\n");
    printk("   ECB/CBC/CTR=1 is necessiarily\n");
    printk("   hwkey range <1~maxkey>\n");
    printk("\n");

    return n;
}
DEVICE_ATTR(aes, 0200, NULL, aesdma_aes);

#ifdef SUPPORT_SM
static ssize_t _UtSm3DevAttrSet(struct device *pstDevice, struct device_attribute *pstAttr, const char *pu8Buf,
                                size_t n)
{
    char            u8FileName[32] = {0};
    drv_hash_config stSm3Handle    = {0};
    u8              bOutBinary = 0, bWrite = 0;
    int             s32HeaderSize = 0, s32TailSize = 0, s32FileSize = 0;

    void *             pInBufVirtAddr = NULL;
    unsigned long long u64InBufPhyAddr;

    if (NULL != pu8Buf)
    {
        char *pu8Temp = (char *)pu8Buf;
        char *pu8Val  = NULL;
        char *pu8Name = NULL;
        while (1)
        {
            pu8Name = strsep(&pu8Temp, "=");

            if (pu8Name != NULL && strncmp(pu8Name, "header", 6) == 0)
            {
                pu8Val = strsep(&pu8Temp, " ");
                if (NULL == pu8Val)
                    goto sm3_usage;
                s32HeaderSize = CamOsStrtol(pu8Val, NULL, 10);

                if (NULL == pu8Temp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "tail", 4) == 0)
            {
                pu8Val = strsep(&pu8Temp, " ");
                if (NULL == pu8Val)
                    goto sm3_usage;
                s32TailSize = CamOsStrtol(pu8Val, NULL, 10);

                if (NULL == pu8Temp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "write", 5) == 0)
            {
                pu8Val = strsep(&pu8Temp, " ");
                if (NULL == pu8Val)
                    goto sm3_usage;
                bWrite = CamOsStrtol(pu8Val, NULL, 10);

                if (NULL == pu8Temp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "binary", 6) == 0)
            {
                struct file *pstFile = NULL;
                pu8Val               = strsep(&pu8Temp, " ");
                if (NULL == pu8Val)
                    goto sm3_usage;

                memcpy(u8FileName, pu8Val, (strlen(pu8Val)));
                if (u8FileName[strlen(pu8Val) - 1] == '\n')
                    u8FileName[strlen(pu8Val) - 1] = '\0';

                pstFile = OpenFile(u8FileName, O_RDWR, 0644); //| O_CREAT
                if (pstFile)
                {
                    UT_CIPHER_DBG("Open %s success:\n", u8FileName);
                }
                else
                {
                    printk("Open %s NG:\n", u8FileName);
                    return n;
                }
                s32FileSize = Get_FileSize(pstFile);

                pInBufVirtAddr = alloc_dmem(INPUT_FILE_SM3, s32FileSize, &u64InBufPhyAddr);

                ReadFile(pstFile, pInBufVirtAddr, s32FileSize);
                CloseFile(pstFile);
                bOutBinary = 1;
                if (NULL == pu8Temp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "all", 3) == 0)
            {
                pu8Val = strsep(&pu8Temp, " ");
                if (NULL == pu8Val)
                    goto sm3_usage;
                if (CamOsStrtol(pu8Val, NULL, 10) == 1)
                {
                    bOutBinary = 0;
                }
                if (NULL == pu8Temp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "help", 4) == 0)
            {
                goto sm3_usage;
            }
            if (pu8Name == NULL)
            {
                break;
            }
        }
    }
    else
        goto sm3_usage;

    if (bOutBinary == 1)
    {
        u8 digest[32]      = {0};
        stSm3Handle.digest = digest;
        _UtSm3Hash(&stSm3Handle, (char *)(pInBufVirtAddr + s32HeaderSize), (s32FileSize - s32HeaderSize - s32TailSize));
        printk("<Jump Header(0x%x) tail(0x%x). SM3 calc date len(0x%x).> \n", s32HeaderSize, s32TailSize,
               (s32FileSize - s32HeaderSize - s32TailSize));
        UT_CIPHER_DBG("SM3 result:\n");
        Dump_data(stSm3Handle.digest, 32);
        if (bWrite == 1)
        {
            char         u8WriteName[16] = {0};
            struct file *fp_wfile        = NULL;

            sprintf(u8WriteName, "%s.sm3.bin", u8FileName);
            fp_wfile = OpenFile(u8WriteName, O_RDWR | O_CREAT, 666);
            WriteFile(fp_wfile, (char *)&stSm3Handle.digest, 32);
            printk("write data to %s success\n", u8WriteName);
            CloseFile(fp_wfile);
        }
        free_dmem(INPUT_FILE_SM3, s32FileSize, pInBufVirtAddr, u64InBufPhyAddr);
    }
    else
    {
        _UtSm3Hash(&stSm3Handle, NULL, 0);
    }

    return n;

sm3_usage:
    printk("sm3 auto usage:\n");
    printk("   echo all=1 > /sys/class/sstar_ut/aesdma/sm3\n");
    printk("   echo binary=xx > /sys/class/sstar_ut/aesdma/sm3    <input binary to calc sm3 hash>\n");
    printk("   add < write=1 >              can write sha1/sha256 result file\n");
    printk("   add < header=xx tail=xx >    can jump binary header or tail\n");
    printk("\n");
    return n;
}
DEVICE_ATTR(sm3, 0200, NULL, _UtSm3DevAttrSet);

static ssize_t _UtSm2DevAttrSet(struct device *pstDevice, struct device_attribute *pstAttr, const char *pu8Buf,
                                size_t n)
{
    char           u8FileName[32]  = {0};
    char           u8CurveName[32] = {0};
    drv_sm2_config stSm2Handle     = {0};
    u8             bOutBinary = 0, bWrite = 0, bSignTest = 0, bTestAllCurve = 0;
    int            s32HeaderSize = 0, s32TailSize = 0, s32FileSize = 0;

    void *             pInBufVirtAddr = NULL;
    unsigned long long u64InBufPhyAddr;

    stSm2Handle.curve = E_DRV_SM2_CURVE_DEFAULT;

    if (NULL != pu8Buf)
    {
        char *pu8Temp = (char *)pu8Buf;
        char *pu8Val  = NULL;
        char *pu8Name = NULL;
        while (1)
        {
            pu8Name = strsep(&pu8Temp, "=");

            if (pu8Name != NULL && strncmp(pu8Name, "header", 6) == 0)
            {
                pu8Val = strsep(&pu8Temp, " ");
                if (NULL == pu8Val)
                    goto sm2_usage;
                s32HeaderSize = CamOsStrtol(pu8Val, NULL, 10);

                if (NULL == pu8Temp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "tail", 4) == 0)
            {
                pu8Val = strsep(&pu8Temp, " ");
                if (NULL == pu8Val)
                    goto sm2_usage;
                s32TailSize = CamOsStrtol(pu8Val, NULL, 10);

                if (NULL == pu8Temp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "sign", 4) == 0)
            {
                pu8Val = strsep(&pu8Temp, " ");
                if (NULL == pu8Val)
                    goto sm2_usage;
                bSignTest = CamOsStrtol(pu8Val, NULL, 10);

                if (NULL == pu8Temp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "binary", 6) == 0)
            {
                struct file *pstFile = NULL;
                pu8Val               = strsep(&pu8Temp, " ");
                if (NULL == pu8Val)
                    goto sm2_usage;

                memcpy(u8FileName, pu8Val, (strlen(pu8Val)));
                if (u8FileName[strlen(pu8Val) - 1] == '\n')
                    u8FileName[strlen(pu8Val) - 1] = '\0';

                pstFile = OpenFile(u8FileName, O_RDWR, 0644); //| O_CREAT
                if (pstFile)
                {
                    UT_CIPHER_DBG("Open %s success:\n", u8FileName);
                }
                else
                {
                    printk("Open %s NG:\n", u8FileName);
                    return n;
                }
                s32FileSize = Get_FileSize(pstFile);

                pInBufVirtAddr = alloc_dmem(INPUT_FILE_SM2, s32FileSize, &u64InBufPhyAddr);

                ReadFile(pstFile, pInBufVirtAddr, s32FileSize);
                CloseFile(pstFile);
                bOutBinary = 1;
                if (NULL == pu8Temp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "all_curve", 9) == 0)
            {
                pu8Val = strsep(&pu8Temp, " ");
                if (NULL == pu8Val)
                    goto sm2_usage;
                if (CamOsStrtol(pu8Val, NULL, 10) == 1)
                {
                    bTestAllCurve = 1;
                }
                if (NULL == pu8Temp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "all", 3) == 0)
            {
                pu8Val = strsep(&pu8Temp, " ");
                if (NULL == pu8Val)
                    goto sm2_usage;
                if (CamOsStrtol(pu8Val, NULL, 10) == 1)
                {
                    bOutBinary = 0;
                }
                if (NULL == pu8Temp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "curve", 5) == 0)
            {
                pu8Val = strsep(&pu8Temp, " ");
                if (NULL == pu8Val)
                    goto sm2_usage;

                memcpy(u8CurveName, pu8Val, (strlen(pu8Val)));
                if (u8CurveName[strlen(pu8Val) - 1] == '\n')
                    u8CurveName[strlen(pu8Val) - 1] = '\0';

                stSm2Handle.curve = _UtSm2GetCurveEnum(u8CurveName);

                if (NULL == pu8Temp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "help", 4) == 0)
            {
                goto sm2_usage;
            }
            if (pu8Name == NULL)
            {
                break;
            }
        }
    }
    else
        goto sm2_usage;

    if (bOutBinary == 1)
    {
        printk("use curve: %d\n", stSm2Handle.curve);
        if (bSignTest)
        {
            _UtTestSm2SignAndVerify(&stSm2Handle, (char *)(pInBufVirtAddr + s32HeaderSize),
                                    (s32FileSize - s32HeaderSize - s32TailSize));
        }
        else
        {
            _UtTestSm2Crypt(&stSm2Handle, (char *)(pInBufVirtAddr + s32HeaderSize),
                            (s32FileSize - s32HeaderSize - s32TailSize));
        }
        free_dmem(INPUT_FILE_SM2, s32FileSize, pInBufVirtAddr, u64InBufPhyAddr);
    }
    else
    {
        int i;
        int s32EndCurve = (bTestAllCurve ? E_DRV_SM2_CURVE_MAX - 1 : E_DRV_SM2_CURVE_DEFAULT);

        for (i = E_DRV_SM2_CURVE_DEFAULT; i <= s32EndCurve; i++)
        {
            printk("use curve: %d\n", i);
            stSm2Handle.curve = i;
            _UtTestSm2Crypt(&stSm2Handle, NULL, 0);

            memset(&stSm2Handle, 0, sizeof(drv_sm2_config));
            stSm2Handle.curve = i;
            _UtTestSm2SignAndVerify(&stSm2Handle, NULL, 0);
        }
    }

    return n;

sm2_usage:
    printk("sm2 auto usage:\n");
    printk("   echo all=1 > /sys/class/sstar_ut/aesdma/sm2\n");
    printk("   echo all=1 all_curve=1 > /sys/class/sstar_ut/aesdma/sm2  > test all supported curve\n");
    printk("   echo binary=xx > /sys/class/sstar_ut/aesdma/sm2    <input binary to do sm2 encryp/decrypt>\n");
    printk("   add < header=xx tail=xx >    can jump binary header or tail\n");
    printk("   add < curve=xx >        >    can use specific curve, like sm2 brainpoolP160r1 etc.\n");
    printk("   echo sign=1 binary=xx > /sys/class/sstar_ut/aesdma/sm2  > for sm2 sign/verify test\n");
    printk("\n");
    return n;
}
DEVICE_ATTR(sm2, 0200, NULL, _UtSm2DevAttrSet);

static ssize_t _UtSm4DevAttrSet(struct device *pstDev, struct device_attribute *pstAttr, const char *pu8Buf, size_t n)
{
    int  s32RunTest    = 0;
    char u8TempStr[16] = {0};
    char u8BufName[16] = {0};

    int  s32HeaderSize = 0, s32FileSize = 0, s32KeySize = 0;
    char u8FileName[32] = {0};

    unsigned long long u64InBufPhyAddr;
    void *             pInBufVirtAddr = NULL;

    UT_Sm4Cipher_t stSm4Cipher = {0};

    if (NULL != pu8Buf)
    {
        char *pBufTemp = (char *)pu8Buf;
        char *pu8Val   = NULL;
        char *pu8Name  = NULL;
        while (1)
        {
            pu8Name = strsep(&pBufTemp, "=");

            if (pu8Name != NULL && strncmp(pu8Name, "ecb", 3) == 0)
            {
                pu8Val = strsep(&pBufTemp, " ");
                if (NULL == pu8Val)
                    goto sm4_usage;
                if (CamOsStrtol(pu8Val, NULL, 10) == 1)
                {
                    stSm4Cipher.eMode = DRV_SKCIPHER_OP_MODE_ECB;
                    sprintf(u8TempStr, "SM4_ECB");
                    s32RunTest = 1;
                }
                if (NULL == pBufTemp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "cbc", 3) == 0)
            {
                pu8Val = strsep(&pBufTemp, " ");
                if (NULL == pu8Val)
                    goto sm4_usage;
                if (CamOsStrtol(pu8Val, NULL, 10) == 1)
                {
                    stSm4Cipher.eMode = DRV_SKCIPHER_OP_MODE_CBC;
                    sprintf(u8TempStr, "SM4_CBC");
                    s32RunTest = 1;
                }
                if (NULL == pBufTemp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "ctr", 3) == 0)
            {
                pu8Val = strsep(&pBufTemp, " ");
                if (NULL == pu8Val)
                    goto sm4_usage;
                if (CamOsStrtol(pu8Val, NULL, 10) == 1)
                {
                    stSm4Cipher.eMode = DRV_SKCIPHER_OP_MODE_CTR;
                    sprintf(u8TempStr, "SM4_CTR");
                    s32RunTest = 1;
                }
                if (NULL == pBufTemp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "all", 3) == 0)
            {
                pu8Val = strsep(&pBufTemp, " ");
                if (NULL == pu8Val)
                    goto sm4_usage;
                if (CamOsStrtol(pu8Val, NULL, 10) == 1)
                {
                    s32RunTest = 2;
                }
                if (NULL == pBufTemp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "hwkey", 5) == 0)
            {
                pu8Val = strsep(&pBufTemp, " ");
                if (NULL == pu8Val)
                    goto sm4_usage;
                stSm4Cipher.s32HwKey     = CamOsStrtol(pu8Val, NULL, 10);
                stSm4Cipher.s32HwKeyFlag = 1;
                if (NULL == pBufTemp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "EFFI", 4) == 0)
            {
                pu8Val = strsep(&pBufTemp, " ");
                if (NULL == pu8Val)
                    goto sm4_usage;

                stSm4Cipher.s32Effi = CamOsStrtol(pu8Val, NULL, 10);
                if (NULL == pBufTemp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "binary", 6) == 0)
            {
                struct file *fp_file = NULL;
                pu8Val               = strsep(&pBufTemp, " ");
                if (NULL == pu8Val)
                    goto sm4_usage;

                memcpy(u8FileName, pu8Val, (strlen(pu8Val)));
                if (u8FileName[strlen(pu8Val) - 1] == '\n')
                    u8FileName[strlen(pu8Val) - 1] = '\0';

                fp_file = OpenFile(u8FileName, O_RDWR, 0644); //| O_CREAT
                if (fp_file)
                {
                    UT_CIPHER_DBG("Open  %s success:\n", u8FileName);
                }
                else
                {
                    printk("Open  %s NG:\n", u8FileName);
                    return n;
                }
                s32FileSize = Get_FileSize(fp_file);

                pInBufVirtAddr = alloc_dmem(INPUT_FILE_SM4, s32FileSize, &u64InBufPhyAddr);

                ReadFile(fp_file, pInBufVirtAddr, s32FileSize);
                CloseFile(fp_file);
                s32RunTest = 1;
                if (NULL == pBufTemp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "userkey", 6) == 0)
            {
                char         u8KeyFileName[32] = {0};
                struct file *fp_file           = NULL;
                pu8Val                         = strsep(&pBufTemp, " ");
                if (NULL == pu8Val)
                    goto sm4_usage;

                memcpy(u8KeyFileName, pu8Val, (strlen(pu8Val)));
                if (u8KeyFileName[strlen(pu8Val) - 1] == '\n')
                    u8KeyFileName[strlen(pu8Val) - 1] = '\0';

                fp_file = OpenFile(u8KeyFileName, O_RDWR, 0644); //| O_CREAT
                if (fp_file)
                {
                    UT_CIPHER_DBG("Open  %s success:\n", u8KeyFileName);
                }
                else
                {
                    printk("Open  %s NG:\n", u8KeyFileName);
                    return n;
                }
                s32KeySize = Get_FileSize(fp_file);
                if (s32KeySize > 16)
                {
                    printk("aeskey len(%d) error :\n", s32KeySize);
                    return n;
                }
                ReadFile(fp_file, stSm4Cipher.u8UserKey, s32KeySize);
                CloseFile(fp_file);
                stSm4Cipher.s32UserkeyFlag = 1;

                if (NULL == pBufTemp)
                {
                    break;
                }
            }
            if (pu8Name != NULL && strncmp(pu8Name, "help", 4) == 0)
            {
                goto sm4_usage;
            }
            if (pu8Name == NULL)
            {
                break;
            }
        }
    }
    else
        goto sm4_usage;

    stSm4Cipher.pFileVirtAddr = pInBufVirtAddr;
    stSm4Cipher.s32FileLen    = s32FileSize;

    if (s32RunTest == 1)
    {
        if (stSm4Cipher.s32HwKeyFlag != 0)
        {
            sprintf(u8BufName, "%s_HWKEY%d", u8TempStr, stSm4Cipher.s32HwKey);
        }
        else
        {
            sprintf(u8BufName, "%s", u8TempStr);
        }
        if (stSm4Cipher.s32UserkeyFlag == 1)
        {
            printk("input key len %d\n", s32KeySize);
        }
        _UtTestSm4(u8BufName, &stSm4Cipher);
    }
    else if (s32RunTest == 2)
    {
        stSm4Cipher.eMode = DRV_SKCIPHER_OP_MODE_ECB;
        _UtTestSm4("SM4_ECB", &stSm4Cipher);
        stSm4Cipher.eMode = DRV_SKCIPHER_OP_MODE_CBC;
        _UtTestSm4("SM4_CBC", &stSm4Cipher);
        stSm4Cipher.eMode = DRV_SKCIPHER_OP_MODE_CTR;
        _UtTestSm4("SM4_CTR", &stSm4Cipher);
    }

    if (pInBufVirtAddr != NULL)
    {
        free_dmem(INPUT_FILE_SM4, s32FileSize, pInBufVirtAddr, u64InBufPhyAddr);
    }
    return n;

sm4_usage:
    printk("sm4 auto usage:\n");
    printk("   echo all=1 > /sys/class/sstar_ut/aesdma/sm4\n");
    printk("   echo ecb/cbc/ctr=1 binary=xx hwkey=xx > /sys/class/sstar_ut/aesdma/sm4\n");
    printk("   ECB/CBC/CTR=1 is necessiarily\n");
    printk("   hwkey range <1~maxkey>\n");
    printk("   echo ecb/cbc/ctr=1 binary=xx userkey=xx > /sys/class/sstar_ut/aesdma/sm4\n");
    printk("\n");

    return n;
}
DEVICE_ATTR(sm4, 0200, NULL, _UtSm4DevAttrSet);
#endif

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

void Random_Num_Generator(void)
{
    int          i;
    unsigned int u16rand[5];
    for (i = 0; i < sizeof(u16rand) / sizeof(u16rand[0]); i++)
    {
        u16rand[i] = drv_rng_read();
        printk("Random Value: %x\n", u16rand[i]);
    }

    if (check_repeat(u16rand, sizeof(u16rand) / sizeof(u16rand[0])))
    {
        sprintf(strRreportBuf, "[result] %s - FAIL\n", __FUNCTION__);
        printk(RED_FONT "%s" WHITE_FONT, strRreportBuf);
        ut_stress_fail_halt();
    }
    else
    {
        sprintf(strRreportBuf, "[result] %s - PASS\n", __FUNCTION__);
        printk(GREEN_FONT "%s" WHITE_FONT, strRreportBuf);
    }
}

static ssize_t ut_rng_test(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    int          rng = 0, binary = 0;
    int          cnt          = 0;
    char         filename[32] = {0};
    struct file *fp_file      = NULL;

    unsigned long long p_inbuf_pa;
    void *             p_inbuf_va = NULL;

    if (NULL != buf)
    {
        char *pBuf  = (char *)buf;
        char *p_val = NULL;
        char *pName = NULL;
        while (1)
        {
            pName = strsep(&pBuf, "=");

            if (pName != NULL && strncmp(pName, "rng", 3) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto rng_usage;
                rng = CamOsStrtol(p_val, NULL, 10);
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "savebin", 7) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto rng_usage;

                memcpy(filename, p_val, (strlen(p_val)));
                if (filename[strlen(p_val) - 1] == '\n')
                    filename[strlen(p_val) - 1] = '\0';

                binary = 1;
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "size", 4) == 0)
            {
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto rng_usage;
                cnt = CamOsStrtol(p_val, NULL, 10);
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName != NULL && strncmp(pName, "help", 4) == 0)
            {
                goto rng_usage;
            }
            if (pName == NULL)
            {
                break;
            }
        }
    }
    else
        goto rng_usage;

    if (binary == 1)
    {
        int          i;
        int          filesize = 0x100; // default
        unsigned int random;
        fp_file = OpenFile(filename, O_RDWR | O_CREAT, 0644); //| O_CREAT

        if (fp_file)
        {
            UT_CIPHER_DBG("Open  %s success:\n", filename);
        }
        else
        {
            printk("Open  %s NG:\n", filename);
            return n;
        }
        if (cnt != 0)
            filesize = cnt / 2;

        p_inbuf_va = alloc_dmem(OUT_FILE_RNG, filesize, &p_inbuf_pa);

        for (i = 0; i < filesize; i++)
        {
            random = drv_rng_read();
            WriteFile(fp_file, (char *)&random, 2);
        }
        printk("write data to %s success\n", filename);
        CloseFile(fp_file);
        free_dmem(OUT_FILE_RNG, filesize, p_inbuf_va, p_inbuf_pa);
    }
    else if (rng == 1)
    {
        Random_Num_Generator();
    }
    return n;

rng_usage:
    printk("rng auto usage:\n");
    printk("   echo rng=1 > /sys/class/sstar_ut/aesdma/rng\n");
    printk("   echo savebin=random.bin size=262144 > /sys/class/sstar_ut/aesdma/rng\n");
    printk("\n");

    return n;
}

DEVICE_ATTR(rng, 0200, NULL, ut_rng_test);

static ssize_t aesdma_test_all(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    int run_flag  = 0;
    u32 digest[8] = {0};
    if (NULL != buf)
    {
        char *pBuf  = (char *)buf;
        char *p_val = NULL;
        char *pName = NULL;
        while (1)
        {
            pName = strsep(&pBuf, "=");

            if (pName != NULL && strncmp(pName, "all", 3) == 0)
            {
                int value;
                p_val = strsep(&pBuf, " ");
                if (NULL == p_val)
                    goto test_all_usage;
                value = CamOsStrtol(p_val, NULL, 10);
                if (value)
                {
                    run_flag = 1;
                }
                if (NULL == pBuf)
                {
                    break;
                }
            }
            if (pName == NULL)
            {
                break;
            }
        }
    }
    else
        goto test_all_usage;

    if (run_flag == 1)
    {
        char            name[16]      = {0};
        int             i             = 0;
        drv_hash_config sha           = {0};
        aes_cipher_t    st_aes_cipher = {0};
#ifdef SUPPORT_SM
        drv_hash_config stSm3Handle = {0};
        UT_Sm4Cipher_t  stSm4Cipher = {0};
        drv_sm2_config  stSm2Handle = {0};
#endif
        st_aes_cipher.file_Virt = NULL;
        for (i = 0; i < 3; i++)
        {
            st_aes_cipher.keylen      = (128 + i * 64) / 8;
            st_aes_cipher.E_ALGO_MODE = DRV_SKCIPHER_OP_MODE_ECB;
            sprintf(name, "AES_ECB_%d", st_aes_cipher.keylen * 8);
            TestAES_Algo(name, &st_aes_cipher);

            sprintf(name, "AES_CBC_%d", st_aes_cipher.keylen * 8);
            st_aes_cipher.E_ALGO_MODE = DRV_SKCIPHER_OP_MODE_CBC;
            TestAES_Algo(name, &st_aes_cipher);

            sprintf(name, "AES_CTR_%d", st_aes_cipher.keylen * 8);
            st_aes_cipher.E_ALGO_MODE = DRV_SKCIPHER_OP_MODE_CTR;
            TestAES_Algo(name, &st_aes_cipher);
        }

        Sha_Hash(DRV_HASH_ALG_TYPE_SHA1, DRV_HASH_WORK_MODE_MANUAL, &sha, NULL, 0, digest);
        Sha_Hash(DRV_HASH_ALG_TYPE_SHA256, DRV_HASH_WORK_MODE_MANUAL, &sha, NULL, 0, digest);
        rsa2048_Crypto();

        rsa2048_test_signature();
        rsa2048_sigauth();
#ifdef SUPPORT_RSA4096
        rsa4096_sigauth();
        rsa4096_Crypto();
#ifdef SUPPORT_PKA
        pka_ecc512_test();
#endif
#endif
#ifdef SUPPORT_SM
        _UtSm3Hash(&stSm3Handle, NULL, 0);

        stSm4Cipher.eMode = DRV_SKCIPHER_OP_MODE_ECB;
        _UtTestSm4("SM4_ECB", &stSm4Cipher);
        stSm4Cipher.eMode = DRV_SKCIPHER_OP_MODE_CBC;
        _UtTestSm4("SM4_CBC", &stSm4Cipher);
        stSm4Cipher.eMode = DRV_SKCIPHER_OP_MODE_CTR;
        _UtTestSm4("SM4_CTR", &stSm4Cipher);

        stSm2Handle.curve = E_DRV_SM2_CURVE_DEFAULT;
        _UtTestSm2Crypt(&stSm2Handle, NULL, 0);
        memset(&stSm2Handle, 0, sizeof(drv_sm2_config));
        stSm2Handle.curve = E_DRV_SM2_CURVE_DEFAULT;
        _UtTestSm2SignAndVerify(&stSm2Handle, NULL, 0);
#endif
    }
    Random_Num_Generator();

    return n;
test_all_usage:
    printk("usage:\n");
    printk("   echo all=1 > /sys/class/sstar_ut/aesdma/test_all");
    printk("\n");
    return n;
}

DEVICE_ATTR(test_all, 0200, NULL, aesdma_test_all);

static ssize_t ut_stress_value(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        sscanf(buf, "%d", &stress_halt);
    }
    printk("%s halt for stress test \n", (stress_halt != 0) ? "Enable" : "Disable");
    return n;
}

DEVICE_ATTR(stress, 0200, NULL, ut_stress_value);

static ssize_t ut_debug_lev(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        sscanf(buf, "%d %d", &g_Debug, &g_RSA_MSG);
    }
    printk("debug level : %d %d \n", g_Debug, g_RSA_MSG);
    return n;
}

DEVICE_ATTR(dbg_lev, 0200, NULL, ut_debug_lev);

static struct miscdevice aesdma_dev = {
    .name = "aes_auto",
    .mode = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH,
};

dev_t Dev_auto;

static int __init aes_init(void)
{
    Dev_auto = MKDEV(128, 0);

    aesdma_dev.this_device = device_create(msys_get_sysfs_ut_class(), NULL, Dev_auto, NULL, AESDMA_ATUONODE_NANE);
    device_create_file(aesdma_dev.this_device, &dev_attr_rsa);
    device_create_file(aesdma_dev.this_device, &dev_attr_aes);
    device_create_file(aesdma_dev.this_device, &dev_attr_sha);
#ifdef SUPPORT_SM
    device_create_file(aesdma_dev.this_device, &dev_attr_sm2);
    device_create_file(aesdma_dev.this_device, &dev_attr_sm3);
    device_create_file(aesdma_dev.this_device, &dev_attr_sm4);
#endif
    device_create_file(aesdma_dev.this_device, &dev_attr_rng);
    device_create_file(aesdma_dev.this_device, &dev_attr_test_all);
    device_create_file(aesdma_dev.this_device, &dev_attr_dbg_lev);
    device_create_file(aesdma_dev.this_device, &dev_attr_stress);

    printk("\n");
    printk("< pls run this cmd to test aesdma base func >\n");
    printk("    echo all=1 > /sys/class/sstar_ut/aesdma/test_all");
    printk("\n");

    return 0;
}

static void __exit aes_exit(void)
{
    device_remove_file(aesdma_dev.this_device, &dev_attr_rsa);
    device_remove_file(aesdma_dev.this_device, &dev_attr_aes);
    device_remove_file(aesdma_dev.this_device, &dev_attr_sha);
#ifdef SUPPORT_SM
    device_remove_file(aesdma_dev.this_device, &dev_attr_sm2);
    device_remove_file(aesdma_dev.this_device, &dev_attr_sm3);
    device_remove_file(aesdma_dev.this_device, &dev_attr_sm4);
#endif
    device_remove_file(aesdma_dev.this_device, &dev_attr_rng);
    device_remove_file(aesdma_dev.this_device, &dev_attr_test_all);
    device_remove_file(aesdma_dev.this_device, &dev_attr_dbg_lev);
    device_remove_file(aesdma_dev.this_device, &dev_attr_stress);

    device_destroy(msys_get_sysfs_ut_class(), Dev_auto);
    return;
}

module_init(aes_init);
module_exit(aes_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("SIGMASTAR");
MODULE_DESCRIPTION("AES UT");
MODULE_IMPORT_NS(VFS_internal_I_am_really_a_filesystem_and_am_NOT_a_driver);
