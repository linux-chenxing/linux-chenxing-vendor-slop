/*
 * drv_aesdma.c- Sigmastar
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

#include "cam_os_wrapper.h"
#include "drv_aesdma_internal.h"
#include "hal_aesdma.h"

#ifdef __KERNEL__
#include "ms_platform.h"
#endif

#define DRV_SKCIPHER_TIMEOUT_MS 5000
#define DRV_HASH_TIMEOUT_MS     5000
#define DRV_AKCIPHER_TIMEOUT_MS 50000 // 5000

//***********************************************************************************************************
// Aesdma
//***********************************************************************************************************

CamOsMutex_t skcipher_hash_lock;
CamOsMutex_t akcipher_lock;

#ifdef SUPPORT_DRV_AESDMA_RNG_INIT
__attribute__((weak)) unsigned int drv_aesdma_get_rng_init(void)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return 0;
}
__attribute__((weak)) unsigned int drv_aesdma_set_rng_init(unsigned int enable)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}
#endif

#ifdef SUPPORT_DRV_AESDMA_SCA
__attribute__((weak)) unsigned int drv_aesdma_get_sca(void)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return 0;
}
__attribute__((weak)) unsigned int drv_aesdma_set_sca(unsigned int enable)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}
#endif

#ifdef SUPPORT_DRV_AESDMA_MCG
__attribute__((weak)) unsigned int drv_aesdma_get_mcg(void)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return 0;
}
__attribute__((weak)) unsigned int drv_aesdma_set_mcg(unsigned int enable)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}
#endif

#ifdef SUPPORT_DRV_AESDMA_PA
__attribute__((weak)) unsigned int drv_aesdma_get_pa(void)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return 0;
}
__attribute__((weak)) unsigned int drv_aesdma_set_pa(unsigned int enable)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}
#endif

__attribute__((weak)) unsigned int drv_aesdma_get_irqs_num(void)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return 0;
}
__attribute__((weak)) unsigned int drv_aesdma_set_irqs_num(unsigned int num)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}
__attribute__((weak)) unsigned int drv_aesdma_get_irq_index(unsigned int index)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return 0;
}
__attribute__((weak)) unsigned int drv_aesdma_set_irq_index(unsigned int index, unsigned int irq)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}
__attribute__((weak)) unsigned int drv_aesdma_get_irq_state_index(unsigned int index)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return 0;
}
__attribute__((weak)) unsigned int drv_aesdma_set_irq_state_index(unsigned int index, unsigned int enable)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}
__attribute__((weak)) unsigned int drv_aesdma_get_clks_num(void)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return 0;
}
__attribute__((weak)) unsigned int drv_aesdma_set_clks_num(unsigned int num)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}
__attribute__((weak)) unsigned long drv_aesdma_get_clk_freq_index(unsigned int index)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return 0;
}
__attribute__((weak)) unsigned long drv_aesdma_set_clk_freq_index(unsigned int index, unsigned long freq)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}
__attribute__((weak)) unsigned int drv_aesdma_get_clk_state_index(unsigned int index)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return 0;
}
__attribute__((weak)) unsigned int drv_aesdma_set_clk_state_index(unsigned int index, unsigned int enable)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}
__attribute__((weak)) unsigned int drv_aesdma_get_log_level(void)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return 0;
}
__attribute__((weak)) unsigned int drv_aesdma_set_log_level(unsigned int num)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}
__attribute__((weak)) unsigned long long drv_aesdma_get_skcipher_count(void)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return 0;
}
__attribute__((weak)) unsigned int drv_aesdma_set_skcipher_count(unsigned long long num)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}
__attribute__((weak)) unsigned long long drv_aesdma_get_hash_count(void)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return 0;
}
__attribute__((weak)) unsigned int drv_aesdma_set_hash_count(unsigned long long num)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}
__attribute__((weak)) unsigned long long drv_aesdma_get_akcipher_count(void)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return 0;
}
__attribute__((weak)) unsigned int drv_aesdma_set_akcipher_count(unsigned long long num)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}
__attribute__((weak)) unsigned long long drv_aesdma_get_rng_count(void)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return 0;
}
__attribute__((weak)) unsigned int drv_aesdma_set_rng_count(unsigned long long num)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}

__attribute__((weak)) unsigned int drv_aesdma_add_skcipher_count_one(void)
{
    drv_aesdma_log_info("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}

__attribute__((weak)) unsigned int drv_aesdma_add_hash_count_one(void)
{
    drv_aesdma_log_info("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}

__attribute__((weak)) unsigned int drv_aesdma_add_akcipher_count_one(void)
{
    drv_aesdma_log_info("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}

__attribute__((weak)) unsigned int drv_aesdma_add_rng_count_one(void)
{
    drv_aesdma_log_info("[%s]not support!\r\n", __FUNCTION__);
    return DRV_AESDMA_FAIL;
}

__attribute__((weak)) u32 drv_skcipher_wait_done_timeout(u32 timeout)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return 0;
}
__attribute__((weak)) u32 drv_hash_wait_done_timeout(u32 timeout)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return 0;
}
__attribute__((weak)) u32 drv_akcipher_wait_done_timeout(u32 timeout)
{
    drv_aesdma_log_error("[%s]not support!\r\n", __FUNCTION__);
    return 0;
}

//***********************************************************************************************************
// Skcipher
//***********************************************************************************************************
const u8 g_skcipher_blocksize[] = {[DRV_SKCIPHER_ALG_TYPE_AES]  = 16,
                                   [DRV_SKCIPHER_ALG_TYPE_DES]  = 8,
                                   [DRV_SKCIPHER_ALG_TYPE_TDES] = 8,
                                   [DRV_SKCIPHER_ALG_TYPE_SM4]  = 16};

static u8 drv_skcipher_config_chk(drv_skcipher_config *config)
{
#if SECRET_MSG_PRINT == 1
    drv_aesdma_log_debug("[%s] config = %px\r\n", __FUNCTION__, config);
    drv_aesdma_log_debug("[%s] config->key_sel = %d\r\n", __FUNCTION__, config->key_sel);
    drv_aesdma_log_debug("[%s] config->key_len = %d\r\n", __FUNCTION__, config->key_len);
    drv_aesdma_log_debug("[%s] config->alg_type = %d\r\n", __FUNCTION__, config->alg_type);
    drv_aesdma_log_debug("[%s] config->op_mode = %d\r\n", __FUNCTION__, config->op_mode);
    drv_aesdma_log_debug("[%s] config->op_dir = %d\r\n", __FUNCTION__, config->op_dir);
    drv_aesdma_log_debug("[%s] config->mround_n = %d\r\n", __FUNCTION__, config->mround_num);
    drv_aesdma_log_debug("[%s] config->len = %d\r\n", __FUNCTION__, config->len);
    drv_aesdma_log_debug("[%s] config->async = %d\r\n", __FUNCTION__, config->async);
    drv_aesdma_log_debug("[%s] config->src_phys = 0x%llx\r\n", __FUNCTION__, config->src_phys);
    drv_aesdma_log_debug("[%s] config->src_virt = 0x%px\r\n", __FUNCTION__, config->src_virt);
    if (config->src_virt)
    {
        drv_aesdma_log_debug("[%s] config->src_virt, data = \r\n", __FUNCTION__);
        drv_aesdma_log_debug_dump_data(config->src_virt, config->len);
    }
    drv_aesdma_log_debug("[%s] config->swkey = 0x%px\r\n", __FUNCTION__, config->swkey);
    drv_aesdma_log_debug("[%s] config->swkey, data = \r\n", __FUNCTION__);
    drv_aesdma_log_debug_dump_data(config->swkey, config->key_len);
    drv_aesdma_log_debug("[%s] config->iv = 0x%px\r\n", __FUNCTION__, config->iv);
    if (config->iv)
    {
        drv_aesdma_log_debug("[%s] config->iv, data = \r\n", __FUNCTION__);
        drv_aesdma_log_debug_dump_data(config->iv, g_skcipher_blocksize[config->alg_type]);
    }
#endif
    if (config->op_mode == DRV_SKCIPHER_OP_MODE_CTR && config->op_dir == DRV_SKCIPHER_OP_DIR_DECRYPT)
    {
        config->op_dir = DRV_SKCIPHER_OP_DIR_ENCRYPT;
    }

    if (config->src_phys == 0 || config->dst_phys == 0 || config->src_virt == NULL || config->dst_virt == NULL
        || config->len == 0)
    {
        return DRV_AESDMA_FAIL;
    }

    if (config->iv == NULL
        && ((unsigned int)config->op_mode == DRV_SKCIPHER_OP_MODE_CBC
            || (unsigned int)config->op_mode == DRV_SKCIPHER_OP_MODE_CTR))
    {
        return DRV_AESDMA_FAIL;
    }

    if ((unsigned int)config->op_mode == DRV_SKCIPHER_OP_MODE_ECB)
    {
        int block_size = g_skcipher_blocksize[config->alg_type];
        if (config->len % block_size != 0)
        {
            return DRV_AESDMA_FAIL;
        }
    }

    if (config->alg_type == DRV_SKCIPHER_ALG_TYPE_DES && config->key_len != DRV_SKCIPHER_KEY_LEN_64)
    {
        return DRV_AESDMA_FAIL;
    }

    if (config->alg_type == DRV_SKCIPHER_ALG_TYPE_TDES && config->key_len != DRV_SKCIPHER_KEY_LEN_192)
    {
        return DRV_AESDMA_FAIL;
    }

    if (config->alg_type == DRV_SKCIPHER_ALG_TYPE_SM4 && config->key_len != DRV_SKCIPHER_KEY_LEN_128)
    {
        return DRV_AESDMA_FAIL;
    }

    return DRV_AESDMA_SUCCESS;
}

u32 drv_skcipher_run(drv_skcipher_config *config)
{
    CamOsTimespec_t start = {0}, end = {0};

    if (CAM_OS_UNLIKELY(drv_skcipher_config_chk(config)))
    {
        drv_aesdma_log_error("[%s] check config FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        return DRV_AESDMA_FAIL;
    }

    CamOsMutexLock(&skcipher_hash_lock);

    CamOsMiuPipeFlush();

    hal_skcipher_reset();
    hal_skcipher_set_filein_addr(CamOsMemPhysToMiu((ss_phys_addr_t)config->src_phys));
    hal_skcipher_set_xiu_length(config->len);
    hal_skcipher_set_fileout_addr(CamOsMemPhysToMiu((ss_phys_addr_t)config->dst_phys), config->len);

/*new hw feature*/
#ifdef SUPPORT_DRV_SKCIPHER_MULTIPLE_ROUND
    hal_skcipher_multi_round(config->mround_num);
#endif

    if (CAM_OS_UNLIKELY(hal_skcipher_set_key_sel(config->key_sel)))
    {
        drv_aesdma_log_error("[%s] set key FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail;
    }

    if (config->alg_type == DRV_SKCIPHER_ALG_TYPE_AES && CAM_OS_UNLIKELY(hal_skcipher_set_key_len(config->key_len)))
    {
        drv_aesdma_log_error("[%s] set keylen FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail;
    }

    if (config->key_sel == DRV_SKCIPHER_KEY_SEL_SW)
    {
        hal_skcipher_set_cipher_key((u16 *)config->swkey, config->key_len);
    }

    if (config->iv)
    {
        hal_skcipher_set_iv((u16 *)config->iv);
    }

    if (CAM_OS_UNLIKELY(hal_skcipher_set_op_mode(config->op_mode)))
    {
        drv_aesdma_log_error("[%s] set opmode FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail;
    }

    if (CAM_OS_UNLIKELY(hal_skcipher_set_op_dir(config->op_dir)))
    {
        drv_aesdma_log_error("[%s] set opdir FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail;
    }

    if (CAM_OS_UNLIKELY(hal_skcipher_set_alg_type(config->alg_type)))
    {
        drv_aesdma_log_error("[%s] set algtype FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail;
    }

    hal_skcipher_file_out_enable(1);
    if (config->async)
    {
        hal_skcipher_set_int_enable(1);
    }
    else
    {
        hal_skcipher_set_int_enable(0);
    }

    if (CAM_OS_UNLIKELY(drv_aesdma_add_skcipher_count_one()))
    {
        drv_aesdma_log_info("[%s] count overflow,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    }
    CamOsGetMonotonicTime(&start);

    // flush src & invalid dst
    CamOsMemFlush((void *)CAM_OS_ALIGN_DOWN((unsigned long)config->src_virt, 64), CAM_OS_ALIGN_UP(config->len, 64));
    CamOsMemFlush((void *)CAM_OS_ALIGN_DOWN((unsigned long)config->dst_virt, 64), CAM_OS_ALIGN_UP(config->len, 64));

    hal_skcipher_start(1);

    if (config->async)
    {
        if (!drv_skcipher_wait_done_timeout(DRV_SKCIPHER_TIMEOUT_MS))
        {
            drv_aesdma_log_error("[%s] timeout,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            goto fail;
        }
    }
    else
    {
        while (!hal_skcipher_done())
        {
            CamOsGetMonotonicTime(&end);
            if (CAM_OS_UNLIKELY(CamOsTimeDiff(&start, &end, CAM_OS_TIME_DIFF_MS) > DRV_SKCIPHER_TIMEOUT_MS))
            {
                drv_aesdma_log_error("[%s] timeout,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
                goto fail;
            }
        }
    }

    CamOsMiuPipeFlush();
    CamOsMutexUnlock(&skcipher_hash_lock);

#if SECRET_MSG_PRINT == 1
    drv_aesdma_log_debug("[%s] config->dst_phys = 0x%llx\r\n", __FUNCTION__, config->dst_phys);
    drv_aesdma_log_debug("[%s] config->dst_virt = 0x%px\r\n", __FUNCTION__, config->dst_virt);
    if (config->dst_virt)
    {
        drv_aesdma_log_debug("[%s] config->dst_virt, data = \r\n", __FUNCTION__);
        drv_aesdma_log_debug_dump_data(config->dst_virt, config->len);
    }
#endif

    return config->len;

fail:
    drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    hal_skcipher_reset();
    CamOsMutexUnlock(&skcipher_hash_lock);

    return 0;
}

//***********************************************************************************************************
// Hash
//***********************************************************************************************************
const u8 g_hash_digestsize[] = {[DRV_HASH_ALG_TYPE_SHA1]   = DRV_HASH_DIGEST_SIZE_SHA1,
                                [DRV_HASH_ALG_TYPE_SHA256] = DRV_HASH_DIGEST_SIZE_SHA256,
                                [DRV_HASH_ALG_TYPE_SM3]    = DRV_HASH_DIGEST_SIZE_SM3};

static u8 drv_hash_config_chk(drv_hash_config *config)
{
    drv_aesdma_log_debug("[%s] config = %px\r\n", __FUNCTION__, config);
    drv_aesdma_log_debug("[%s] config->alg_type = %d\r\n", __FUNCTION__, config->alg_type);
    drv_aesdma_log_debug("[%s] config->work_mode = %d\r\n", __FUNCTION__, config->work_mode);
    drv_aesdma_log_debug("[%s] config->len = %d\r\n", __FUNCTION__, config->len);
    drv_aesdma_log_debug("[%s] config->async = %d\r\n", __FUNCTION__, config->async);
    drv_aesdma_log_debug("[%s] config->ctx = %px\r\n", __FUNCTION__, config->ctx);
    if (config->ctx)
    {
        drv_aesdma_log_debug("[%s] config->ctx->hw_count = %d\r\n", __FUNCTION__, config->ctx->hw_count);
    }
    drv_aesdma_log_debug("[%s] config->src_phys = 0x%llx\r\n", __FUNCTION__, config->src_phys);
    drv_aesdma_log_debug("[%s] config->src_virt = %px\r\n", __FUNCTION__, config->src_virt);
    if (config->src_virt)
    {
        drv_aesdma_log_debug("[%s] config->src_virt, data = \r\n", __FUNCTION__);
        drv_aesdma_log_debug_dump_data(config->src_virt, config->len);
    }

    if (config->ctx == NULL && (unsigned int)config->work_mode == DRV_HASH_WORK_MODE_MANUAL)
    {
        return DRV_AESDMA_FAIL;
    }
    if (config->src_phys == 0 || config->src_virt == NULL)
    {
        return DRV_AESDMA_FAIL;
    }

    return DRV_AESDMA_SUCCESS;
}

u32 drv_hash_manual_init(drv_hash_state *ctx)
{
    if (ctx)
    {
        CamOsMemset(ctx, 0, sizeof(drv_hash_state));
    }
    else
    {
        drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        return DRV_AESDMA_FAIL;
    }
    return DRV_AESDMA_SUCCESS;
}

// auto mode:get result from config->digest directly
// manuel mode:need call drv_hash_manual_final soon,then get result from config->digest
u32 drv_hash_run(drv_hash_config *config)
{
    CamOsTimespec_t start = {0}, end = {0};
    if (CAM_OS_UNLIKELY(drv_hash_config_chk(config)))
    {
        drv_aesdma_log_error("[%s] check config FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        return DRV_AESDMA_FAIL;
    }

    CamOsMutexLock(&skcipher_hash_lock);
    hal_hash_clear_reset();
    if (hal_hash_set_alg_type((u32)config->alg_type))
    {
        drv_aesdma_log_error("[%s] set algtype FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        return DRV_AESDMA_FAIL;
    }

    if (config->ctx && config->ctx->hw_count)
    {
        hal_hash_write_init_value((u32 *)config->ctx->state);
        hal_hash_write_word_cnt(config->ctx->hw_count >> 2); // in unit of 4-bytes
        hal_hash_set_init_hash_mode(1);
    }
    else
    {
        hal_hash_set_init_hash_mode(0);
    }
    CamOsMiuPipeFlush();

    hal_hash_set_address(CamOsMemPhysToMiu((ss_phys_addr_t)config->src_phys));
    hal_hash_set_length(config->len);

    if (CAM_OS_UNLIKELY(hal_hash_set_work_mode((u16)config->work_mode)))
    {
        drv_aesdma_log_error("[%s] set workmode FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail;
    }
    if (CAM_OS_UNLIKELY(drv_aesdma_add_hash_count_one()))
    {
        drv_aesdma_log_info("[%s] count overflow,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    }

    if (config->async)
    {
        hal_hash_set_int_enable(1);
    }
    else
    {
        hal_hash_set_int_enable(0);
    }

    CamOsGetMonotonicTime(&start);
    CamOsMemFlush((void *)CAM_OS_ALIGN_DOWN((unsigned long)config->src_virt, 64), CAM_OS_ALIGN_UP(config->len, 64));
    hal_hash_start();

    if (config->async)
    {
        if (!drv_hash_wait_done_timeout(DRV_HASH_TIMEOUT_MS))
        {
            drv_aesdma_log_error("[%s] timeout,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            goto fail;
        }
    }
    else
    {
        while (!hal_hash_done())
        {
            CamOsGetMonotonicTime(&end);
            if (CAM_OS_UNLIKELY(CamOsTimeDiff(&start, &end, CAM_OS_TIME_DIFF_MS) > DRV_HASH_TIMEOUT_MS))
            {
                drv_aesdma_log_error("[%s] timeout,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
                goto fail;
            }
        }
    }

    if (config->work_mode == DRV_HASH_WORK_MODE_AUTO)
    {
        u8 *data                      = NULL;
        u8  temp[DRV_HASH_STATE_SIZE] = {0};
        int i                         = 0;
        int digest_size               = 0;

        if (config->async)
        {
            data = drv_aesdma_get_async_buf();
        }
        else
        {
            data = temp;
            hal_hash_read_out((u32 *)data);
        }
        digest_size = g_hash_digestsize[config->alg_type];

        for (i = 0; i < digest_size; i++)
        {
            config->digest[i] = data[DRV_HASH_STATE_SIZE - 1 - i];
        }
    }
    else if (config->work_mode == DRV_HASH_WORK_MODE_MANUAL)
    {
        if (config->async)
        {
            CamOsMemcpy((void *)config->ctx->state, drv_aesdma_get_async_buf(), DRV_HASH_STATE_SIZE);
        }
        else
        {
            hal_hash_read_out((u32 *)config->ctx->state);
        }
    }
    else
    {
        drv_aesdma_log_error("[%s] work_mode not support,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail;
    }

    CamOsMutexUnlock(&skcipher_hash_lock);
    if (config->ctx)
    {
        config->ctx->hw_count += config->len;
    }

    if (config->ctx && config->ctx->hw_count)
    {
        drv_aesdma_log_debug("[%s] config->ctx->hw_count_new = %d\r\n", __FUNCTION__, config->ctx->hw_count);
        drv_aesdma_log_debug("[%s] config->ctx = %px\r\n", __FUNCTION__, config->ctx);
        drv_aesdma_log_debug("[%s] config->ctx->state, data = \r\n", __FUNCTION__);
        drv_aesdma_log_debug_dump_data((void *)config->ctx->state, g_hash_digestsize[config->alg_type]);
    }

    if (config->digest)
    {
        drv_aesdma_log_debug("[%s] config->digest = %px\r\n", __FUNCTION__, config->digest);
        drv_aesdma_log_debug("[%s] config->digest, data = \r\n", __FUNCTION__);
        drv_aesdma_log_debug_dump_data(config->digest, g_hash_digestsize[config->alg_type]);
    }

    return DRV_AESDMA_SUCCESS;
fail:
    CamOsMutexUnlock(&skcipher_hash_lock);
    return DRV_AESDMA_FAIL;
}

// only manuel mode use
u32 drv_hash_manual_final(drv_hash_config *config)
{
    u8 i = 0, count = 0;

    drv_aesdma_log_debug("[%s] config = %px\r\n", __FUNCTION__, config);
    drv_aesdma_log_debug("[%s] config->alg_type = %d\r\n", __FUNCTION__, config->alg_type);
    drv_aesdma_log_debug("[%s] config->work_mode = %d\r\n", __FUNCTION__, config->work_mode);
    drv_aesdma_log_debug("[%s] config->ctx = %px\r\n", __FUNCTION__, config->ctx);
    if (config->ctx)
    {
        drv_aesdma_log_debug("[%s] config->ctx->state, data = \r\n", __FUNCTION__);
        drv_aesdma_log_debug_dump_data((void *)config->ctx->state, 32);
    }
    else
    {
        drv_aesdma_log_error("[%s] config->ctx is null.\r\n", __FUNCTION__);
        return DRV_AESDMA_FAIL;
    }
    drv_aesdma_log_debug("[%s] config->ctx->hw_count = %d\r\n", __FUNCTION__, config->ctx->hw_count);

    count = g_hash_digestsize[config->alg_type];

    for (i = 0; i < count; i++)
    {
        config->digest[i] = config->ctx->state[DRV_HASH_STATE_SIZE - 1 - i];
    }

    drv_aesdma_log_debug("[%s] config->digest = %px\r\n", __FUNCTION__, config->digest);
    if (config->digest)
    {
        drv_aesdma_log_debug("[%s] config->digest, data = \r\n", __FUNCTION__);
        drv_aesdma_log_debug_dump_data(config->digest, g_hash_digestsize[config->alg_type]);
    }

    return DRV_AESDMA_SUCCESS;
}

//***********************************************************************************************************
// Akcipher
//***********************************************************************************************************

static u8 drv_akcipher_config_chk(drv_akcipher_config *config)
{
#if SECRET_MSG_PRINT == 1
    drv_aesdma_log_debug("[%s] config = %px\r\n", __FUNCTION__, config);
    drv_aesdma_log_debug("[%s] config->key_sel = %d\r\n", __FUNCTION__, config->key_sel);
    drv_aesdma_log_debug("[%s] config->alg_type = %d\r\n", __FUNCTION__, config->alg_type);
    drv_aesdma_log_debug("[%s] config->key_n_len = %d\r\n", __FUNCTION__, config->key_n_len);
    drv_aesdma_log_debug("[%s] config->async = %d\r\n", __FUNCTION__, config->async);
    switch (config->alg_type)
    {
        case DRV_AKCIPHER_ALG_TYPE_RSA:
            drv_aesdma_log_debug("[%s] config->rsa.key_type = %d\r\n", __FUNCTION__, config->rsa.key_type);
            drv_aesdma_log_debug("[%s] config->rsa.key_e_len = %d\r\n", __FUNCTION__, config->rsa.key_e_len);
            drv_aesdma_log_debug("[%s] config->rsa.data_len = %d\r\n", __FUNCTION__, config->rsa.data_len);
            drv_aesdma_log_debug("[%s] config->rsa.key_n = %px\r\n", __FUNCTION__, config->rsa.key_n);
            if (config->rsa.key_n)
            {
                drv_aesdma_log_debug("[%s] config->rsa.key_n, data = \r\n", __FUNCTION__);
                drv_aesdma_log_debug_dump_data(config->rsa.key_n, config->key_n_len);
            }
            drv_aesdma_log_debug("[%s] config->rsa.key_e = %px\r\n", __FUNCTION__, config->rsa.key_e);
            if (config->rsa.key_e)
            {
                drv_aesdma_log_debug("[%s] config->rsa.key_e, data = \r\n", __FUNCTION__);
                drv_aesdma_log_debug_dump_data(config->rsa.key_e, config->rsa.key_e_len);
            }
            drv_aesdma_log_debug("[%s] config->rsa.src_virt = %px\r\n", __FUNCTION__, config->rsa.src_virt);
            if (config->rsa.src_virt)
            {
                drv_aesdma_log_debug("[%s] config->rsa.src_virt, data = \r\n", __FUNCTION__);
                drv_aesdma_log_debug_dump_data(config->rsa.src_virt, config->rsa.data_len);
            }
            break;
        case DRV_AKCIPHER_ALG_TYPE_ECC_POINT_MULT:
        case DRV_AKCIPHER_ALG_TYPE_ECC_POINT_MULT_AND_ADD:
        case DRV_AKCIPHER_ALG_TYPE_ECC_POINT_VERIFY:
            drv_aesdma_log_debug("[%s] config->ecc.curve = %px\r\n", __FUNCTION__, config->ecc.curve);
            drv_aesdma_log_debug("[%s] config->ecc.point_g = %px\r\n", __FUNCTION__, config->ecc.point_g);
            if (config->ecc.point_g && config->ecc.curve)
            {
                PRINT_BIG_NUM("point g X", config->ecc.point_g->X, config->ecc.curve->precision);
                PRINT_BIG_NUM("point g Y", config->ecc.point_g->Y, config->ecc.curve->precision);
            }
            drv_aesdma_log_debug("[%s] config->ecc.point_p = %px\r\n", __FUNCTION__, config->ecc.point_p);
            if (config->ecc.point_p && config->ecc.curve)
            {
                PRINT_BIG_NUM("point p X", config->ecc.point_p->X, config->ecc.curve->precision);
                PRINT_BIG_NUM("point p Y", config->ecc.point_p->Y, config->ecc.curve->precision);
            }
            drv_aesdma_log_debug("[%s] config->ecc.K = %px\r\n", __FUNCTION__, config->ecc.K);
            if (config->ecc.K && config->ecc.curve)
            {
                PRINT_BIG_NUM("K", config->ecc.K, config->ecc.curve->precision);
            }
            drv_aesdma_log_debug("[%s] config->ecc.S = %px\r\n", __FUNCTION__, config->ecc.S);
            if (config->ecc.S && config->ecc.curve)
            {
                PRINT_BIG_NUM("S", config->ecc.S, config->ecc.curve->precision);
            }
            drv_aesdma_log_debug("[%s] config->ecc.T = %px\r\n", __FUNCTION__, config->ecc.T);
            if (config->ecc.T && config->ecc.curve)
            {
                PRINT_BIG_NUM("T", config->ecc.T, config->ecc.curve->precision);
            }
            drv_aesdma_log_debug("[%s] config->ecc.in_curve = %px\r\n", __FUNCTION__, config->ecc.in_curve);
            if (config->ecc.in_curve && config->ecc.curve)
            {
                drv_aesdma_log_debug("[%s] config->ecc.in_curve = %d\r\n", __FUNCTION__, *config->ecc.in_curve);
            }
            break;
        default:
            drv_aesdma_log_error("[%s] alg type not support\r\n", __FUNCTION__);
    }
#endif
    if ((u16)config->key_n_len == 0)
    {
        return DRV_AESDMA_FAIL;
    }

    if (config->alg_type == DRV_AKCIPHER_ALG_TYPE_RSA)
    {
        if (config->rsa.key_n == NULL || config->rsa.key_e == NULL || config->rsa.src_virt == NULL
            || config->rsa.dst_virt == NULL)
        {
            return DRV_AESDMA_FAIL;
        }
    }
    else if (config->alg_type == DRV_AKCIPHER_ALG_TYPE_ECC_POINT_MULT)
    {
        if (config->ecc.curve == NULL || config->ecc.point_out == NULL || config->ecc.point_g == NULL
            || config->ecc.K == NULL)
        {
            return DRV_AESDMA_FAIL;
        }
    }
    else if (config->alg_type == DRV_AKCIPHER_ALG_TYPE_ECC_POINT_MULT_AND_ADD)
    {
        if (config->ecc.curve == NULL || config->ecc.point_out == NULL || config->ecc.point_g == NULL
            || config->ecc.S == NULL || config->ecc.T == NULL)
        {
            return DRV_AESDMA_FAIL;
        }
    }
    else if (config->alg_type == DRV_AKCIPHER_ALG_TYPE_ECC_POINT_VERIFY)
    {
        if (config)
        {
            if (config->ecc.curve == NULL || config->ecc.in_curve == NULL || config->ecc.point_g == NULL)
            {
                return DRV_AESDMA_FAIL;
            }
        }
    }

    return DRV_AESDMA_SUCCESS;
}

u32 drv_akcipher_run(drv_akcipher_config *config)
{
    CamOsTimespec_t start = {0}, end = {0};
    u16             i = 0;
    i                 = 0; // to avoid unused variable check

    if (CAM_OS_UNLIKELY(drv_akcipher_config_chk(config)))
    {
        drv_aesdma_log_error("[%s] check config FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        return DRV_AESDMA_FAIL;
    }

    CamOsMutexLock(&akcipher_lock);
    if (CAM_OS_UNLIKELY(hal_akcipher_set_key_len((u16)config->key_n_len)))
    {
        drv_aesdma_log_error("[%s] set keylen or precision FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail;
    }

    if (CAM_OS_UNLIKELY(hal_akcipher_set_key_sel((u16)config->key_sel)))
    {
        drv_aesdma_log_error("[%s] set keysel FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail;
    }

    if (CAM_OS_UNLIKELY(hal_akcipher_set_alg_type((u16)config->alg_type)))
    {
        drv_aesdma_log_error("[%s] set algtype FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail;
    }

    hal_akcipher_reset();
    hal_akcipher_ind32_ctrl(1); // write

    switch (config->alg_type)
    {
        case DRV_AKCIPHER_ALG_TYPE_RSA:
            if (CAM_OS_UNLIKELY(hal_akcipher_set_key_type((u16)config->rsa.key_type)))
            {
                drv_aesdma_log_error("[%s] set keytype FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
                goto fail;
            }
            // if key_n_len,key_e_len is not 4*n,align it
            hal_akcipher_load_key_n_inverse((u32 *)config->rsa.key_n,
                                            CAM_OS_ALIGN_UP(config->key_n_len, 4)
                                                / 4); // Process 4 bytes at a time in HAL level.
            hal_akcipher_load_key_e_inverse((u32 *)config->rsa.key_e,
                                            CAM_OS_ALIGN_UP(config->rsa.key_e_len, 4)
                                                / 4); // Process 4 bytes at a time in HAL level.
            hal_akcipher_load_sign_inverse_start();
            hal_akcipher_load_sign_inverse((u32 *)config->rsa.src_virt,
                                           CAM_OS_ALIGN_UP(config->rsa.data_len, 4)
                                               / 4); // Process 4 bytes at a time in HAL level.
            hal_akcipher_load_sign_inverse_end();
            break;
#ifdef SUPPORT_DRV_AESDMA_SM
        case DRV_AKCIPHER_ALG_TYPE_ECC_POINT_MULT:
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_GX * config->ecc.curve->precision,
                               config->ecc.point_g->X, config->ecc.curve->precision);
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_GY * config->ecc.curve->precision,
                               config->ecc.point_g->Y, config->ecc.curve->precision);
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_K * config->ecc.curve->precision, config->ecc.K,
                               config->ecc.curve->precision);
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_A * config->ecc.curve->precision,
                               config->ecc.curve->A, config->ecc.curve->precision);
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_R_SQR * config->ecc.curve->precision,
                               config->ecc.curve->RSqr, config->ecc.curve->precision);
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_N * config->ecc.curve->precision,
                               config->ecc.curve->P, config->ecc.curve->precision);
            break;
        case DRV_AKCIPHER_ALG_TYPE_ECC_POINT_MULT_AND_ADD:
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_GX * config->ecc.curve->precision,
                               config->ecc.point_g->X, config->ecc.curve->precision);
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_GY * config->ecc.curve->precision,
                               config->ecc.point_g->Y, config->ecc.curve->precision);
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_S * config->ecc.curve->precision, config->ecc.S,
                               config->ecc.curve->precision);
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_PX * config->ecc.curve->precision,
                               config->ecc.point_p->X, config->ecc.curve->precision);
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_PY * config->ecc.curve->precision,
                               config->ecc.point_p->Y, config->ecc.curve->precision);
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_T * config->ecc.curve->precision, config->ecc.T,
                               config->ecc.curve->precision);
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_A * config->ecc.curve->precision,
                               config->ecc.curve->A, config->ecc.curve->precision);
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_R_SQR * config->ecc.curve->precision,
                               config->ecc.curve->RSqr, config->ecc.curve->precision);
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_N * config->ecc.curve->precision,
                               config->ecc.curve->P, config->ecc.curve->precision);
            break;
        case DRV_AKCIPHER_ALG_TYPE_ECC_POINT_VERIFY:
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_GX * config->ecc.curve->precision,
                               config->ecc.point_g->X, config->ecc.curve->precision);
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_GY * config->ecc.curve->precision,
                               config->ecc.point_g->Y, config->ecc.curve->precision);
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_A * config->ecc.curve->precision,
                               config->ecc.curve->A, config->ecc.curve->precision);
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_B * config->ecc.curve->precision,
                               config->ecc.curve->B, config->ecc.curve->precision);
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_R_SQR * config->ecc.curve->precision,
                               config->ecc.curve->RSqr, config->ecc.curve->precision);
            hal_ecc_load_input(ECC_A_BASE_ADDR + AESDMA_ECC_START_BASE_N * config->ecc.curve->precision,
                               config->ecc.curve->P, config->ecc.curve->precision);
            break;
#endif
        default:
            drv_aesdma_log_error("[%s] alg_type not support,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    }

    if (config->async)
    {
        hal_akcipher_set_int_enable(1);
    }
    else
    {
        hal_akcipher_set_int_enable(0);
    }

    if (CAM_OS_UNLIKELY(drv_aesdma_add_akcipher_count_one()))
    {
        drv_aesdma_log_info("[%s] count overflow,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    }
    CamOsGetMonotonicTime(&start);
    // rsa_run
    hal_akcipher_exponetial_start();

    if (config->async)
    {
        if (!drv_akcipher_wait_done_timeout(DRV_AKCIPHER_TIMEOUT_MS))
        {
            drv_aesdma_log_error("[%s] timeout,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            goto fail;
        }
    }
    else
    {
        while (!hal_akcipher_done())
        {
            CamOsGetMonotonicTime(&end);
            if (CAM_OS_UNLIKELY(CamOsTimeDiff(&start, &end, CAM_OS_TIME_DIFF_MS) > DRV_AKCIPHER_TIMEOUT_MS))
            {
                drv_aesdma_log_error("[%s] timeout,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
                goto fail;
            }
        }
    }

    hal_akcipher_ind32_ctrl(0); // read

    switch (config->alg_type)
    {
        case DRV_AKCIPHER_ALG_TYPE_RSA:
            if (CAM_OS_UNLIKELY(hal_akcipher_save_result((u32 *)config->rsa.dst_virt, config->key_n_len / 4)))
            {
                drv_aesdma_log_error("[%s] save result FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
                goto fail;
            }
            break;
#ifdef SUPPORT_DRV_AESDMA_SM
        case DRV_AKCIPHER_ALG_TYPE_ECC_POINT_MULT:
            for (i = 0; i < config->ecc.curve->precision; i++)
            {
                hal_ecc_set_file_out_addr(ECC_D_BASE_ADDR + AESDMA_ECC_START_BASE_OX * config->ecc.curve->precision
                                          + i);
                hal_akcipher_file_out_start();
                config->ecc.point_out->X[i] = hal_ecc_file_out();
            }
            for (i = 0; i < config->ecc.curve->precision; i++)
            {
                hal_ecc_set_file_out_addr(ECC_D_BASE_ADDR + AESDMA_ECC_START_BASE_OY * config->ecc.curve->precision
                                          + i);
                hal_akcipher_file_out_start();
                config->ecc.point_out->Y[i] = hal_ecc_file_out();
            }
            break;
        case DRV_AKCIPHER_ALG_TYPE_ECC_POINT_MULT_AND_ADD:
            for (i = 0; i < config->ecc.curve->precision; i++)
            {
                hal_ecc_set_file_out_addr(ECC_D_BASE_ADDR + AESDMA_ECC_START_BASE_OX * config->ecc.curve->precision
                                          + i);
                hal_akcipher_file_out_start();
                config->ecc.point_out->X[i] = hal_ecc_file_out();
            }
            for (i = 0; i < config->ecc.curve->precision; i++)
            {
                hal_ecc_set_file_out_addr(ECC_D_BASE_ADDR + AESDMA_ECC_START_BASE_OY * config->ecc.curve->precision
                                          + i);
                hal_akcipher_file_out_start();
                config->ecc.point_out->Y[i] = hal_ecc_file_out();
            }
            break;
        case DRV_AKCIPHER_ALG_TYPE_ECC_POINT_VERIFY:
            *config->ecc.in_curve = hal_ecc_point_verify_res();
            break;
#endif
        default:
            drv_aesdma_log_error("[%s] alg_type not support,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    }

    hal_akcipher_file_out_end();
    hal_akcipher_reset();
    CamOsMutexUnlock(&akcipher_lock);

#if SECRET_MSG_PRINT == 1
    switch (config->alg_type)
    {
        case DRV_AKCIPHER_ALG_TYPE_RSA:
            if (config->rsa.dst_virt)
            {
                drv_aesdma_log_debug("[%s] config->rsa.dst_virt = %px\r\n", __FUNCTION__, config->rsa.dst_virt);
                drv_aesdma_log_debug("[%s] config->rsa.dst_virt, data = \r\n", __FUNCTION__);
                drv_aesdma_log_debug_dump_data(config->rsa.dst_virt, config->key_n_len);
            }
            break;
        case DRV_AKCIPHER_ALG_TYPE_ECC_POINT_MULT:
        case DRV_AKCIPHER_ALG_TYPE_ECC_POINT_MULT_AND_ADD:
        case DRV_AKCIPHER_ALG_TYPE_ECC_POINT_VERIFY:
            drv_aesdma_log_debug("[%s] config->ecc.point_out = %px\r\n", __FUNCTION__, config->ecc.point_out);
            if (config->ecc.point_out && config->ecc.curve)
            {
                PRINT_BIG_NUM("point out X", config->ecc.point_out->X, config->ecc.curve->precision);
                PRINT_BIG_NUM("point out Y", config->ecc.point_out->Y, config->ecc.curve->precision);
            }
            break;
        default:
            drv_aesdma_log_error("[%s] alg_type not support,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    }
#endif

    return DRV_AESDMA_SUCCESS;
fail:
    hal_akcipher_reset();
    CamOsMutexUnlock(&akcipher_lock);

    return DRV_AESDMA_FAIL;
}

//***********************************************************************************************************
// Rng
//***********************************************************************************************************

u16 drv_rng_read(void)
{
    if (CAM_OS_LIKELY(hal_rng_ready()))
    {
        if (CAM_OS_UNLIKELY(drv_aesdma_add_rng_count_one()))
        {
            drv_aesdma_log_info("[%s] count overflow,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        }
        return hal_rng_read();
    }
    drv_aesdma_log_error("[%s] hwrng is not ready,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    return 0;
}

#ifdef __KERNEL__
EXPORT_SYMBOL(drv_skcipher_run);
EXPORT_SYMBOL(drv_hash_manual_init);
EXPORT_SYMBOL(drv_hash_run);
EXPORT_SYMBOL(drv_hash_manual_final);
EXPORT_SYMBOL(drv_akcipher_run);
EXPORT_SYMBOL(drv_rng_read);
#endif /* __KERNEL__ */