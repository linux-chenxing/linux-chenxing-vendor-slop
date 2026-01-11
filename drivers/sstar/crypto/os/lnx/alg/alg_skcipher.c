/*
 * alg_skcipher.c- Sigmastar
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

#include <linux/platform_device.h>
#include <linux/device.h>
#include <linux/mutex.h>
#include <crypto/scatterwalk.h>
#include <crypto/algapi.h>
#include <crypto/aes.h>
#include <crypto/des.h>
#include <crypto/sm4.h>
#include <crypto/internal/cipher.h>
#include <crypto/internal/skcipher.h>
#include "drv_aesdma_internal.h"
#include "hal_aesdma.h"
#include "drv_aesdma.h"

//***********************************************************************************************************
// COMMON
//***********************************************************************************************************

#define SKCIPHER_BUF_SIZE 4096
DEFINE_MUTEX(skcipher_buf_lock);
static unsigned char __attribute__((aligned(4096))) drv_skcipher_buf[SKCIPHER_BUF_SIZE] = {0};
extern struct platform_device *g_drv_aesdma_pdev;

typedef struct
{
    drv_skcipher_tfm        config;
    struct platform_device *pdev;
} __attribute__((aligned(16))) drv_skcipher_ctx;

static void skcipher_name_to_type(const char *driver_name, drv_skcipher_alg_type *alg_type,
                                  drv_skcipher_op_mode *op_mode)
{
    if (driver_name != NULL && alg_type != NULL)
    {
        if (strstr(driver_name, "-aes") != NULL)
        {
            *alg_type = DRV_SKCIPHER_ALG_TYPE_AES;
        }
        else if (strstr(driver_name, "-des3_ede") != NULL)
        {
            *alg_type = DRV_SKCIPHER_ALG_TYPE_TDES;
        }
        else if (strstr(driver_name, "-des") != NULL)
        {
            *alg_type = DRV_SKCIPHER_ALG_TYPE_DES;
        }
        else if (strstr(driver_name, "-sm4") != NULL)
        {
            *alg_type = DRV_SKCIPHER_ALG_TYPE_SM4;
        }
        else
        {
            *alg_type = DRV_SKCIPHER_ALG_TYPE_AES;
        }
    }

    if (driver_name != NULL && op_mode != NULL)
    {
        if (strstr(driver_name, "ecb") != NULL)
        {
            *op_mode = DRV_SKCIPHER_OP_MODE_ECB;
        }
        else if (strstr(driver_name, "cbc") != NULL)
        {
            *op_mode = DRV_SKCIPHER_OP_MODE_CBC;
        }
        else if (strstr(driver_name, "ctr") != NULL)
        {
            *op_mode = DRV_SKCIPHER_OP_MODE_CTR;
        }
        else
        {
            *op_mode = DRV_SKCIPHER_OP_MODE_ECB;
        }
    }
}

static int drv_cra_init(struct crypto_tfm *tfm)
{
    drv_skcipher_ctx *ctx        = crypto_tfm_ctx(tfm);
    const char *      drver_name = crypto_tfm_alg_driver_name(tfm);
    skcipher_name_to_type(drver_name, &ctx->config.alg_type, &ctx->config.op_mode);

    drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA, DRV_AESDMA_ENABLE);
#ifdef SUPPORT_DRV_AESDMA_SCA
    drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_RNG, DRV_AESDMA_ENABLE);
#endif
    return 0;
}

static void drv_cra_exit(struct crypto_tfm *tfm)
{
    drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA, DRV_AESDMA_DISABLE);
#ifdef SUPPORT_DRV_AESDMA_SCA
    drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_RNG, DRV_AESDMA_DISABLE);
#endif
}

static drv_skcipher_key_sel skcipher_key_parse(const char *key, drv_skcipher_key_len key_len)
{
    char key_sel = key[6];
    if (strncmp(key, "SStarU", 6))
    {
        return DRV_SKCIPHER_KEY_SEL_SW;
    }

    if (strlen(key) == 7 && (key_len == DRV_SKCIPHER_KEY_LEN_64 || key_len == DRV_SKCIPHER_KEY_LEN_128))
    {
        switch (key_sel)
        {
            case 1:
                return DRV_SKCIPHER_KEY_SEL_HW_1;
            case 2:
                return DRV_SKCIPHER_KEY_SEL_HW_2;
            case 3:
                return DRV_SKCIPHER_KEY_SEL_HW_3;
            case 4:
                return DRV_SKCIPHER_KEY_SEL_HW_4;
            case 5:
                return DRV_SKCIPHER_KEY_SEL_HW_5;
            case 6:
                return DRV_SKCIPHER_KEY_SEL_HW_6;
            case 7:
                return DRV_SKCIPHER_KEY_SEL_HW_7;
            case 8:
                return DRV_SKCIPHER_KEY_SEL_HW_8;
            default:
                drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
                return DRV_SKCIPHER_KEY_SEL_SW;
        }
    }

    if (strlen(key) == 7 && (key_len == DRV_SKCIPHER_KEY_LEN_192 || key_len == DRV_SKCIPHER_KEY_LEN_256))
    {
        switch (key_sel)
        {
            case 1:
                return DRV_SKCIPHER_KEY_SEL_HW_1;
            case 2:
                return DRV_SKCIPHER_KEY_SEL_HW_3;
            case 3:
                return DRV_SKCIPHER_KEY_SEL_HW_5;
            case 4:
                return DRV_SKCIPHER_KEY_SEL_HW_7;
            default:
                drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
                return DRV_SKCIPHER_KEY_SEL_SW;
        }
    }
    drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    return DRV_SKCIPHER_KEY_SEL_SW;
}

static int drv_crypto_setkey(struct crypto_tfm *tfm, const u8 *key, unsigned int len)
{
    drv_skcipher_ctx *ctx = crypto_tfm_ctx(tfm);
    int               ret;
    ret = 0;

    drv_aesdma_log_debug("[%s] ,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);

    if (len <= HAL_SKCIPHER_KEY_LEN_MAX)
    {
        ctx->config.key_len = len;
        memcpy(ctx->config.swkey, key, len);
        return DRV_AESDMA_SUCCESS;
    }
    return DRV_AESDMA_FAIL;
}

static int drv_crypto_crypt(struct crypto_tfm *tfm, u8 *out, const u8 *in, drv_skcipher_config *config)
{
    drv_skcipher_ctx *ctx        = crypto_tfm_ctx(tfm);
    u16               block_size = crypto_tfm_alg_blocksize(tfm);

    config->key_sel    = skcipher_key_parse(ctx->config.swkey, ctx->config.key_len);
    config->key_len    = ctx->config.key_len;
    config->op_mode    = DRV_SKCIPHER_OP_MODE_ECB;
    config->mround_num = DRV_SKCIPHER_MROUND_NUM_4;
    config->src_phys   = virt_to_phys(drv_skcipher_buf);
    config->dst_phys   = virt_to_phys(drv_skcipher_buf);
    config->src_virt   = drv_skcipher_buf;
    config->dst_virt   = drv_skcipher_buf;
    config->len        = block_size;
    config->async      = crypto_tfm_get_flags(tfm) & CRYPTO_ALG_ASYNC;
    memcpy(config->swkey, ctx->config.swkey, DRV_SKCIPHER_KEY_LEN_256);

    if (config->async && !drv_aesdma_get_irq_state_index(HAL_AESDMA_IRQ_INDEX_WADR_ERR))
    {
        drv_aesdma_log_error("[%s] FAIL,irq do not enable(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        return DRV_AESDMA_FAIL;
    }

    mutex_lock(&skcipher_buf_lock);
    memcpy(drv_skcipher_buf, in, block_size);

    if (!drv_skcipher_run(config))
    {
        drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        return DRV_AESDMA_FAIL;
    }
    memcpy(out, drv_skcipher_buf, config->len);
    mutex_unlock(&skcipher_buf_lock);
    return DRV_AESDMA_SUCCESS;
}

static int drv_skcipher_setkey(struct crypto_skcipher *tfm, const u8 *key, unsigned int len)
{
    drv_skcipher_ctx *ctx = crypto_tfm_ctx(&tfm->base);
    int               ret;
    ret = 0;

    drv_aesdma_log_debug("[%s] ,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    if (len <= HAL_SKCIPHER_KEY_LEN_MAX)
    {
        ctx->config.key_len = len;
        memcpy(ctx->config.swkey, key, len);
        drv_aesdma_log_debug("[%s] SUCCESS,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_FAIL;
}

static int drv_skcipher_crypt(struct skcipher_request *req, drv_skcipher_config *config)
{
    int                     ret = 0, i = 0;
    unsigned long           err         = 0;
    unsigned int            nbytes      = 0;
    struct skcipher_walk    walk        = {0};
    struct crypto_skcipher *skcipher    = crypto_skcipher_reqtfm(req);
    drv_skcipher_ctx *      ctx         = crypto_tfm_ctx(&skcipher->base);
    unsigned char           iv_temp[16] = {0};
    u16                     block_size  = crypto_skcipher_chunksize(skcipher);
    config->key_sel                     = skcipher_key_parse(ctx->config.swkey, ctx->config.key_len);
    config->key_len                     = ctx->config.key_len;
    err                                 = skcipher_walk_virt(&walk, req, false);
    memcpy(config->swkey, ctx->config.swkey, DRV_SKCIPHER_KEY_LEN_256);

    while ((nbytes = walk.nbytes))
    {
        config->iv = walk.iv;

        if (nbytes < block_size)
        {
            if (likely(walk.total < block_size))
            {
                // last block which is not block_size aligned
                config->len = nbytes;
            }
            else
            {
                // should not go here, because CBC chunksize=block_size
                drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
                goto fail;
            }
        }
        else
        {
            config->len = (nbytes - nbytes % block_size);
            if (config->op_mode == DRV_SKCIPHER_OP_MODE_CBC && config->op_dir == DRV_SKCIPHER_OP_DIR_DECRYPT)
            {
                memcpy(iv_temp, walk.src.virt.addr + (config->len) - block_size, block_size);
            }
        }
        config->mround_num = DRV_SKCIPHER_MROUND_NUM_4;
        config->src_phys   = virt_to_phys(drv_skcipher_buf);
        config->dst_phys   = virt_to_phys(drv_skcipher_buf);
        config->src_virt   = drv_skcipher_buf;
        config->dst_virt   = drv_skcipher_buf;
        if (drv_aesdma_get_irq_state_index(HAL_AESDMA_IRQ_INDEX_WADR_ERR))
        {
            config->async = 1;
        }
        mutex_lock(&skcipher_buf_lock);
        memcpy(drv_skcipher_buf, walk.src.virt.addr, config->len);
        if (!(ret = drv_skcipher_run(config)))
        {
            mutex_unlock(&skcipher_buf_lock);
            drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            goto fail;
        }
        memcpy(walk.dst.virt.addr, drv_skcipher_buf, config->len);
        mutex_unlock(&skcipher_buf_lock);
        nbytes -= ret;

        // update iv
        if (walk.nbytes > 0)
        {
            if (config->op_mode == DRV_SKCIPHER_OP_MODE_CBC && config->op_dir == DRV_SKCIPHER_OP_DIR_ENCRYPT)
            {
                memcpy(config->iv, walk.dst.virt.addr + (config->len) - block_size, block_size);
            }
            else if (config->op_mode == DRV_SKCIPHER_OP_MODE_CBC && config->op_dir == DRV_SKCIPHER_OP_DIR_DECRYPT)
            {
                memcpy(config->iv, iv_temp, block_size);
            }
            else if (config->op_mode == DRV_SKCIPHER_OP_MODE_CTR)
            {
                int count = CAM_OS_ALIGN_UP(config->len, block_size) / block_size;
                for (i = 0; i < count; i++)
                {
                    crypto_inc((unsigned char *)config->iv, block_size);
                }
            }
        }

        // walk done
        if (skcipher_walk_done(&walk, nbytes))
        {
            drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            goto fail;
        }
    }
    return DRV_AESDMA_SUCCESS;

fail:
    return DRV_AESDMA_FAIL;
}

static void drv_crypto_encrypt(struct crypto_tfm *tfm, u8 *out, const u8 *in)
{
    drv_skcipher_config config = {0};
    drv_skcipher_ctx *  ctx    = crypto_tfm_ctx(tfm);

    config.alg_type = ctx->config.alg_type;
    config.op_mode  = ctx->config.op_mode;
    config.op_dir   = DRV_SKCIPHER_OP_DIR_ENCRYPT;

    drv_crypto_crypt(tfm, out, in, &config);
}

static void drv_crypto_decrypt(struct crypto_tfm *tfm, u8 *out, const u8 *in)
{
    drv_skcipher_config config = {0};
    drv_skcipher_ctx *  ctx    = crypto_tfm_ctx(tfm);

    config.alg_type = ctx->config.alg_type;
    config.op_mode  = ctx->config.op_mode;
    config.op_dir   = DRV_SKCIPHER_OP_DIR_DECRYPT;

    drv_crypto_crypt(tfm, out, in, &config);
}

static int drv_skcipher_enc(struct skcipher_request *req)
{
    drv_skcipher_config     config   = {0};
    struct crypto_skcipher *skcipher = crypto_skcipher_reqtfm(req);
    drv_skcipher_ctx *      ctx      = crypto_tfm_ctx(&skcipher->base);

    config.alg_type = ctx->config.alg_type;
    config.op_mode  = ctx->config.op_mode;
    config.op_dir   = DRV_SKCIPHER_OP_DIR_ENCRYPT;

    if (drv_skcipher_crypt(req, &config))
    {
        return DRV_AESDMA_FAIL;
    }
    return DRV_AESDMA_SUCCESS;
}

static int drv_skcipher_dec(struct skcipher_request *req)
{
    drv_skcipher_config     config   = {0};
    struct crypto_skcipher *skcipher = crypto_skcipher_reqtfm(req);
    drv_skcipher_ctx *      ctx      = crypto_tfm_ctx(&skcipher->base);

    config.alg_type = ctx->config.alg_type;
    config.op_mode  = ctx->config.op_mode;
    config.op_dir   = DRV_SKCIPHER_OP_DIR_DECRYPT;

    if (drv_skcipher_crypt(req, &config))
    {
        return DRV_AESDMA_FAIL;
    }
    return DRV_AESDMA_SUCCESS;
}

//***********************************************************************************************************
// AES
//***********************************************************************************************************

static struct crypto_alg drv_skcipher_aes_alg = {.cra_name        = "aes",
                                                 .cra_driver_name = "sstar-aes",
                                                 .cra_priority    = 1,
                                                 .cra_alignmask   = 1,
                                                 .cra_flags       = CRYPTO_ALG_TYPE_CIPHER | CRYPTO_ALG_NEED_FALLBACK
                                                              | CRYPTO_ALG_KERN_DRIVER_ONLY | CRYPTO_ALG_ASYNC,
                                                 .cra_init      = drv_cra_init,
                                                 .cra_exit      = drv_cra_exit,
                                                 .cra_blocksize = AES_BLOCK_SIZE,
                                                 .cra_ctxsize   = sizeof(drv_skcipher_ctx),
                                                 .cra_module    = THIS_MODULE,
                                                 .cra_u         = {.cipher = {.cia_min_keysize = AES_MIN_KEY_SIZE,
                                                                      .cia_max_keysize = AES_MAX_KEY_SIZE,
                                                                      .cia_setkey      = drv_crypto_setkey,
                                                                      .cia_encrypt     = drv_crypto_encrypt,
                                                                      .cia_decrypt     = drv_crypto_decrypt}}};

static struct skcipher_alg drv_skcipher_ecb_aes_alg = {
    .base.cra_name        = "ecb(aes)",
    .base.cra_driver_name = "ecb-aes-sstar",
    .base.cra_priority    = 400,
    .base.cra_blocksize   = AES_BLOCK_SIZE,
    .base.cra_ctxsize     = sizeof(drv_skcipher_ctx),
    .base.cra_module      = THIS_MODULE,
    .base.cra_alignmask   = 0,
    .base.cra_flags =
        CRYPTO_ALG_TYPE_SKCIPHER | CRYPTO_ALG_NEED_FALLBACK | CRYPTO_ALG_KERN_DRIVER_ONLY | CRYPTO_ALG_ASYNC,
    .base.cra_init = drv_cra_init,
    .base.cra_exit = drv_cra_exit,
    .base.cra_u    = {.cipher = {.cia_min_keysize = AES_MIN_KEY_SIZE,
                              .cia_max_keysize = AES_MAX_KEY_SIZE,
                              .cia_setkey      = drv_crypto_setkey,
                              .cia_encrypt     = drv_crypto_encrypt,
                              .cia_decrypt     = drv_crypto_decrypt}},
    .min_keysize   = AES_MIN_KEY_SIZE,
    .max_keysize   = AES_MAX_KEY_SIZE,
    .setkey        = drv_skcipher_setkey,
    .encrypt       = drv_skcipher_enc,
    .decrypt       = drv_skcipher_dec,
    .chunksize     = AES_BLOCK_SIZE,
};

static struct skcipher_alg drv_skcipher_cbc_aes_alg = {
    .base.cra_name        = "cbc(aes)",
    .base.cra_driver_name = "cbc-aes-sstar",
    .base.cra_priority    = 400,
    .base.cra_blocksize   = AES_BLOCK_SIZE,
    .base.cra_ctxsize     = sizeof(drv_skcipher_ctx),
    .base.cra_module      = THIS_MODULE,
    .base.cra_alignmask   = 0,
    .base.cra_flags =
        CRYPTO_ALG_TYPE_SKCIPHER | CRYPTO_ALG_NEED_FALLBACK | CRYPTO_ALG_KERN_DRIVER_ONLY | CRYPTO_ALG_ASYNC,
    .base.cra_init = drv_cra_init,
    .base.cra_exit = drv_cra_exit,
    .base.cra_u    = {.cipher = {.cia_min_keysize = AES_MIN_KEY_SIZE,
                              .cia_max_keysize = AES_MAX_KEY_SIZE,
                              .cia_setkey      = drv_crypto_setkey,
                              .cia_encrypt     = drv_crypto_encrypt,
                              .cia_decrypt     = drv_crypto_decrypt}},
    .min_keysize   = AES_MIN_KEY_SIZE,
    .max_keysize   = AES_MAX_KEY_SIZE,
    .ivsize        = AES_BLOCK_SIZE,
    .setkey        = drv_skcipher_setkey,
    .encrypt       = drv_skcipher_enc,
    .decrypt       = drv_skcipher_dec,
    .chunksize     = AES_BLOCK_SIZE,
};

static struct skcipher_alg drv_skcipher_ctr_aes_alg = {
    .base.cra_name        = "ctr(aes)",
    .base.cra_driver_name = "ctr-aes-sstar",
    .base.cra_priority    = 400,
    .base.cra_blocksize   = 1,
    .base.cra_ctxsize     = sizeof(drv_skcipher_ctx),
    .base.cra_module      = THIS_MODULE,
    .base.cra_alignmask   = 0,
    .base.cra_flags =
        CRYPTO_ALG_TYPE_SKCIPHER | CRYPTO_ALG_NEED_FALLBACK | CRYPTO_ALG_KERN_DRIVER_ONLY | CRYPTO_ALG_ASYNC,
    .base.cra_init = drv_cra_init,
    .base.cra_exit = drv_cra_exit,
    .base.cra_u    = {.cipher = {.cia_min_keysize = AES_MIN_KEY_SIZE,
                              .cia_max_keysize = AES_MAX_KEY_SIZE,
                              .cia_setkey      = drv_crypto_setkey,
                              .cia_encrypt     = drv_crypto_encrypt,
                              .cia_decrypt     = drv_crypto_decrypt}},
    .min_keysize   = AES_MIN_KEY_SIZE,
    .max_keysize   = AES_MAX_KEY_SIZE,
    .ivsize        = AES_BLOCK_SIZE,
    .setkey        = drv_skcipher_setkey,
    .encrypt       = drv_skcipher_enc,
    .decrypt       = drv_skcipher_enc,
    .chunksize     = AES_BLOCK_SIZE,
};

//***********************************************************************************************************
// DES
//***********************************************************************************************************

static struct crypto_alg drv_skcipher_des_alg = {.cra_name        = "des",
                                                 .cra_driver_name = "sstar-des",
                                                 .cra_priority    = 1,
                                                 .cra_alignmask   = 1,
                                                 .cra_flags       = CRYPTO_ALG_TYPE_CIPHER | CRYPTO_ALG_NEED_FALLBACK
                                                              | CRYPTO_ALG_KERN_DRIVER_ONLY | CRYPTO_ALG_ASYNC,
                                                 .cra_init      = drv_cra_init,
                                                 .cra_exit      = drv_cra_exit,
                                                 .cra_blocksize = DES_BLOCK_SIZE,
                                                 .cra_ctxsize   = sizeof(drv_skcipher_ctx),
                                                 .cra_module    = THIS_MODULE,
                                                 .cra_u         = {.cipher = {.cia_min_keysize = DES_KEY_SIZE,
                                                                      .cia_max_keysize = DES_KEY_SIZE,
                                                                      .cia_setkey      = drv_crypto_setkey,
                                                                      .cia_encrypt     = drv_crypto_encrypt,
                                                                      .cia_decrypt     = drv_crypto_decrypt}}};

static struct skcipher_alg drv_skcipher_ecb_des_alg = {
    .base.cra_name        = "ecb(des)",
    .base.cra_driver_name = "ecb-des-sstar",
    .base.cra_priority    = 400,
    .base.cra_blocksize   = DES_BLOCK_SIZE,
    .base.cra_ctxsize     = sizeof(drv_skcipher_ctx),
    .base.cra_module      = THIS_MODULE,
    .base.cra_alignmask   = 0,
    .base.cra_flags =
        CRYPTO_ALG_TYPE_SKCIPHER | CRYPTO_ALG_NEED_FALLBACK | CRYPTO_ALG_KERN_DRIVER_ONLY | CRYPTO_ALG_ASYNC,
    .base.cra_init = drv_cra_init,
    .base.cra_exit = drv_cra_exit,
    .base.cra_u    = {.cipher = {.cia_min_keysize = DES_KEY_SIZE,
                              .cia_max_keysize = DES_KEY_SIZE,
                              .cia_setkey      = drv_crypto_setkey,
                              .cia_encrypt     = drv_crypto_encrypt,
                              .cia_decrypt     = drv_crypto_decrypt}},
    .min_keysize   = DES_KEY_SIZE,
    .max_keysize   = DES_KEY_SIZE,
    .setkey        = drv_skcipher_setkey,
    .encrypt       = drv_skcipher_enc,
    .decrypt       = drv_skcipher_dec,
    .chunksize     = DES_BLOCK_SIZE,
};

static struct skcipher_alg drv_skcipher_cbc_des_alg = {
    .base.cra_name        = "cbc(des)",
    .base.cra_driver_name = "cbc-des-sstar",
    .base.cra_priority    = 400,
    .base.cra_blocksize   = DES_BLOCK_SIZE,
    .base.cra_ctxsize     = sizeof(drv_skcipher_ctx),
    .base.cra_module      = THIS_MODULE,
    .base.cra_alignmask   = 0,
    .base.cra_flags =
        CRYPTO_ALG_TYPE_SKCIPHER | CRYPTO_ALG_NEED_FALLBACK | CRYPTO_ALG_KERN_DRIVER_ONLY | CRYPTO_ALG_ASYNC,
    .base.cra_init = drv_cra_init,
    .base.cra_exit = drv_cra_exit,
    .base.cra_u    = {.cipher = {.cia_min_keysize = DES_KEY_SIZE,
                              .cia_max_keysize = DES_KEY_SIZE,
                              .cia_setkey      = drv_crypto_setkey,
                              .cia_encrypt     = drv_crypto_encrypt,
                              .cia_decrypt     = drv_crypto_decrypt}},
    .min_keysize   = DES_KEY_SIZE,
    .max_keysize   = DES_KEY_SIZE,
    .ivsize        = DES_BLOCK_SIZE,
    .setkey        = drv_skcipher_setkey,
    .encrypt       = drv_skcipher_enc,
    .decrypt       = drv_skcipher_dec,
    .chunksize     = DES_BLOCK_SIZE,
};

static struct skcipher_alg drv_skcipher_ctr_des_alg = {
    .base.cra_name        = "ctr(des)",
    .base.cra_driver_name = "ctr-des-sstar",
    .base.cra_priority    = 400,
    .base.cra_blocksize   = 1,
    .base.cra_ctxsize     = sizeof(drv_skcipher_ctx),
    .base.cra_module      = THIS_MODULE,
    .base.cra_alignmask   = 0,
    .base.cra_flags =
        CRYPTO_ALG_TYPE_SKCIPHER | CRYPTO_ALG_NEED_FALLBACK | CRYPTO_ALG_KERN_DRIVER_ONLY | CRYPTO_ALG_ASYNC,
    .base.cra_init = drv_cra_init,
    .base.cra_exit = drv_cra_exit,
    .base.cra_u    = {.cipher = {.cia_min_keysize = DES_KEY_SIZE,
                              .cia_max_keysize = DES_KEY_SIZE,
                              .cia_setkey      = drv_crypto_setkey,
                              .cia_encrypt     = drv_crypto_encrypt,
                              .cia_decrypt     = drv_crypto_decrypt}},
    .min_keysize   = DES_KEY_SIZE,
    .max_keysize   = DES_KEY_SIZE,
    .ivsize        = DES_BLOCK_SIZE,
    .setkey        = drv_skcipher_setkey,
    .encrypt       = drv_skcipher_enc,
    .decrypt       = drv_skcipher_enc,
    .chunksize     = DES_BLOCK_SIZE,
};

//***********************************************************************************************************
// TDES
//***********************************************************************************************************
#define BLKSIZE_EDE_DES3 DES3_EDE_BLOCK_SIZE
#define KEYSIZE_EDE_DES3 DES3_EDE_KEY_SIZE

static struct crypto_alg drv_skcipher_des3_ede_alg = {
    .cra_init      = drv_cra_init,
    .cra_exit      = drv_cra_exit,
    .cra_priority  = (1),
    .cra_alignmask = (1),
    .cra_blocksize = BLKSIZE_EDE_DES3,
    .cra_ctxsize   = sizeof(drv_skcipher_ctx),
    .cra_module    = THIS_MODULE,
    .cra_flags     = CRYPTO_ALG_TYPE_CIPHER | CRYPTO_ALG_NEED_FALLBACK | CRYPTO_ALG_KERN_DRIVER_ONLY | CRYPTO_ALG_ASYNC,
    .cra_u         = {.cipher = {.cia_min_keysize = KEYSIZE_EDE_DES3,
                         .cia_max_keysize = KEYSIZE_EDE_DES3,
                         .cia_setkey      = drv_crypto_setkey,
                         .cia_encrypt     = drv_crypto_encrypt,
                         .cia_decrypt     = drv_crypto_decrypt}},
    .cra_name      = "des3_ede",
    .cra_driver_name = "sstar-des3_ede",
};

static struct skcipher_alg drv_skcipher_ecb_des3_ede_alg = {
    .base.cra_init      = drv_cra_init,
    .base.cra_exit      = drv_cra_exit,
    .base.cra_priority  = (400),
    .base.cra_blocksize = BLKSIZE_EDE_DES3,
    .base.cra_ctxsize   = sizeof(drv_skcipher_ctx),
    .base.cra_module    = THIS_MODULE,
    .base.cra_alignmask = (0),
    .base.cra_u         = {.cipher = {.cia_min_keysize = KEYSIZE_EDE_DES3,
                              .cia_max_keysize = KEYSIZE_EDE_DES3,
                              .cia_setkey      = drv_crypto_setkey,
                              .cia_encrypt     = drv_crypto_encrypt,
                              .cia_decrypt     = drv_crypto_decrypt}},
    .base.cra_flags =
        CRYPTO_ALG_TYPE_SKCIPHER | CRYPTO_ALG_NEED_FALLBACK | CRYPTO_ALG_KERN_DRIVER_ONLY | CRYPTO_ALG_ASYNC,
    .min_keysize          = KEYSIZE_EDE_DES3,
    .max_keysize          = KEYSIZE_EDE_DES3,
    .setkey               = drv_skcipher_setkey,
    .encrypt              = drv_skcipher_enc,
    .decrypt              = drv_skcipher_dec,
    .chunksize            = BLKSIZE_EDE_DES3,
    .base.cra_name        = "ecb(des3_ede)",
    .base.cra_driver_name = "ecb-des3_ede-sstar",
};

static struct skcipher_alg drv_skcipher_cbc_des3_ede_alg = {
    .base.cra_init      = drv_cra_init,
    .base.cra_exit      = drv_cra_exit,
    .base.cra_priority  = (400),
    .base.cra_blocksize = BLKSIZE_EDE_DES3,
    .base.cra_ctxsize   = sizeof(drv_skcipher_ctx),
    .base.cra_module    = THIS_MODULE,
    .base.cra_alignmask = (0),
    .base.cra_flags =
        CRYPTO_ALG_TYPE_SKCIPHER | CRYPTO_ALG_NEED_FALLBACK | CRYPTO_ALG_KERN_DRIVER_ONLY | CRYPTO_ALG_ASYNC,
    .base.cra_u           = {.cipher = {.cia_min_keysize = KEYSIZE_EDE_DES3,
                              .cia_max_keysize = KEYSIZE_EDE_DES3,
                              .cia_setkey      = drv_crypto_setkey,
                              .cia_encrypt     = drv_crypto_encrypt,
                              .cia_decrypt     = drv_crypto_decrypt}},
    .min_keysize          = KEYSIZE_EDE_DES3,
    .max_keysize          = KEYSIZE_EDE_DES3,
    .ivsize               = BLKSIZE_EDE_DES3,
    .setkey               = drv_skcipher_setkey,
    .encrypt              = drv_skcipher_enc,
    .decrypt              = drv_skcipher_dec,
    .chunksize            = BLKSIZE_EDE_DES3,
    .base.cra_name        = "cbc(des3_ede)",
    .base.cra_driver_name = "cbc-des3_ede-sstar",
};

static struct skcipher_alg drv_skcipher_ctr_des3_ede_alg = {
    .base.cra_init      = drv_cra_init,
    .base.cra_exit      = drv_cra_exit,
    .base.cra_priority  = (400),
    .base.cra_blocksize = (1),
    .base.cra_ctxsize   = sizeof(drv_skcipher_ctx),
    .base.cra_module    = THIS_MODULE,
    .base.cra_alignmask = 0,
    .base.cra_flags =
        CRYPTO_ALG_TYPE_SKCIPHER | CRYPTO_ALG_NEED_FALLBACK | CRYPTO_ALG_KERN_DRIVER_ONLY | CRYPTO_ALG_ASYNC,
    .base.cra_u           = {.cipher = {.cia_min_keysize = KEYSIZE_EDE_DES3,
                              .cia_max_keysize = KEYSIZE_EDE_DES3,
                              .cia_setkey      = drv_crypto_setkey,
                              .cia_encrypt     = drv_crypto_encrypt,
                              .cia_decrypt     = drv_crypto_decrypt}},
    .min_keysize          = KEYSIZE_EDE_DES3,
    .max_keysize          = KEYSIZE_EDE_DES3,
    .ivsize               = BLKSIZE_EDE_DES3,
    .setkey               = drv_skcipher_setkey,
    .encrypt              = drv_skcipher_enc,
    .decrypt              = drv_skcipher_enc,
    .chunksize            = BLKSIZE_EDE_DES3,
    .base.cra_name        = "ctr(des3_ede)",
    .base.cra_driver_name = "ctr-des3_ede-sstar",
};

//***********************************************************************************************************
// SM4
//***********************************************************************************************************

#ifdef SUPPORT_DRV_AESDMA_SM

static struct crypto_alg drv_skcipher_sm4_alg = {.cra_name        = "sm4",
                                                 .cra_driver_name = "sstar-sm4",
                                                 .cra_priority    = 1,
                                                 .cra_alignmask   = 1,
                                                 .cra_flags       = CRYPTO_ALG_TYPE_CIPHER | CRYPTO_ALG_NEED_FALLBACK
                                                              | CRYPTO_ALG_KERN_DRIVER_ONLY | CRYPTO_ALG_ASYNC,
                                                 .cra_init      = drv_cra_init,
                                                 .cra_exit      = drv_cra_exit,
                                                 .cra_blocksize = SM4_BLOCK_SIZE,
                                                 .cra_ctxsize   = sizeof(drv_skcipher_ctx),
                                                 .cra_module    = THIS_MODULE,
                                                 .cra_u         = {.cipher = {.cia_min_keysize = SM4_KEY_SIZE,
                                                                      .cia_max_keysize = SM4_KEY_SIZE,
                                                                      .cia_setkey      = drv_crypto_setkey,
                                                                      .cia_encrypt     = drv_crypto_encrypt,
                                                                      .cia_decrypt     = drv_crypto_decrypt}}};

static struct skcipher_alg drv_skcipher_ecb_sm4_alg = {
    .base.cra_name        = "ecb(sm4)",
    .base.cra_driver_name = "ecb-sm4-sstar",
    .base.cra_priority    = 400,
    .base.cra_blocksize   = SM4_BLOCK_SIZE,
    .base.cra_ctxsize     = sizeof(drv_skcipher_ctx),
    .base.cra_module      = THIS_MODULE,
    .base.cra_alignmask   = 0,
    .base.cra_flags =
        CRYPTO_ALG_TYPE_SKCIPHER | CRYPTO_ALG_NEED_FALLBACK | CRYPTO_ALG_KERN_DRIVER_ONLY | CRYPTO_ALG_ASYNC,
    .base.cra_init = drv_cra_init,
    .base.cra_exit = drv_cra_exit,
    .base.cra_u    = {.cipher = {.cia_min_keysize = SM4_KEY_SIZE,
                              .cia_max_keysize = SM4_KEY_SIZE,
                              .cia_setkey      = drv_crypto_setkey,
                              .cia_encrypt     = drv_crypto_encrypt,
                              .cia_decrypt     = drv_crypto_decrypt}},
    .min_keysize   = SM4_KEY_SIZE,
    .max_keysize   = SM4_KEY_SIZE,
    .setkey        = drv_skcipher_setkey,
    .encrypt       = drv_skcipher_enc,
    .decrypt       = drv_skcipher_dec,
    .chunksize     = SM4_BLOCK_SIZE,
};

static struct skcipher_alg drv_skcipher_cbc_sm4_alg = {
    .base.cra_name        = "cbc(sm4)",
    .base.cra_driver_name = "cbc-sm4-sstar",
    .base.cra_priority    = 400,
    .base.cra_blocksize   = SM4_BLOCK_SIZE,
    .base.cra_ctxsize     = sizeof(drv_skcipher_ctx),
    .base.cra_module      = THIS_MODULE,
    .base.cra_alignmask   = 0,
    .base.cra_flags =
        CRYPTO_ALG_TYPE_SKCIPHER | CRYPTO_ALG_NEED_FALLBACK | CRYPTO_ALG_KERN_DRIVER_ONLY | CRYPTO_ALG_ASYNC,
    .base.cra_init = drv_cra_init,
    .base.cra_exit = drv_cra_exit,
    .base.cra_u    = {.cipher = {.cia_min_keysize = SM4_KEY_SIZE,
                              .cia_max_keysize = SM4_KEY_SIZE,
                              .cia_setkey      = drv_crypto_setkey,
                              .cia_encrypt     = drv_crypto_encrypt,
                              .cia_decrypt     = drv_crypto_decrypt}},
    .min_keysize   = SM4_KEY_SIZE,
    .max_keysize   = SM4_KEY_SIZE,
    .ivsize        = SM4_BLOCK_SIZE,
    .setkey        = drv_skcipher_setkey,
    .encrypt       = drv_skcipher_enc,
    .decrypt       = drv_skcipher_dec,
    .chunksize     = SM4_BLOCK_SIZE,
};

static struct skcipher_alg drv_skcipher_ctr_sm4_alg = {
    .base.cra_name        = "ctr(sm4)",
    .base.cra_driver_name = "ctr-sm4-sstar",
    .base.cra_priority    = 400,
    .base.cra_blocksize   = 1,
    .base.cra_ctxsize     = sizeof(drv_skcipher_ctx),
    .base.cra_module      = THIS_MODULE,
    .base.cra_alignmask   = 0,
    .base.cra_flags =
        CRYPTO_ALG_TYPE_SKCIPHER | CRYPTO_ALG_NEED_FALLBACK | CRYPTO_ALG_KERN_DRIVER_ONLY | CRYPTO_ALG_ASYNC,
    .base.cra_init = drv_cra_init,
    .base.cra_exit = drv_cra_exit,
    .base.cra_u    = {.cipher = {.cia_min_keysize = SM4_KEY_SIZE,
                              .cia_max_keysize = SM4_KEY_SIZE,
                              .cia_setkey      = drv_crypto_setkey,
                              .cia_encrypt     = drv_crypto_encrypt,
                              .cia_decrypt     = drv_crypto_decrypt}},
    .min_keysize   = SM4_KEY_SIZE,
    .max_keysize   = SM4_KEY_SIZE,
    .ivsize        = SM4_BLOCK_SIZE,
    .setkey        = drv_skcipher_setkey,
    .encrypt       = drv_skcipher_enc,
    .decrypt       = drv_skcipher_enc,
    .chunksize     = SM4_BLOCK_SIZE,
};
#endif

//***********************************************************************************************************
// REGISTER
//***********************************************************************************************************

int drv_skcipher_alg_register(void)
{
    if (crypto_register_alg(&drv_skcipher_aes_alg))
    {
        goto fail0;
    }
    if (crypto_register_skcipher(&drv_skcipher_ecb_aes_alg))
    {
        goto fail1;
    }
    if (crypto_register_skcipher(&drv_skcipher_cbc_aes_alg))
    {
        goto fail2;
    }
    if (crypto_register_skcipher(&drv_skcipher_ctr_aes_alg))
    {
        goto fail3;
    }

    if (crypto_register_alg(&drv_skcipher_des_alg))
    {
        goto fail4;
    }
    if (crypto_register_skcipher(&drv_skcipher_ecb_des_alg))
    {
        goto fail5;
    }
    if (crypto_register_skcipher(&drv_skcipher_cbc_des_alg))
    {
        goto fail6;
    }
    if (crypto_register_skcipher(&drv_skcipher_ctr_des_alg))
    {
        goto fail7;
    }

    if (crypto_register_alg(&drv_skcipher_des3_ede_alg))
    {
        goto fail8;
    }
    if (crypto_register_skcipher(&drv_skcipher_ecb_des3_ede_alg))
    {
        goto fail9;
    }
    if (crypto_register_skcipher(&drv_skcipher_cbc_des3_ede_alg))
    {
        goto fail10;
    }
    if (crypto_register_skcipher(&drv_skcipher_ctr_des3_ede_alg))
    {
        goto fail11;
    }

#ifdef SUPPORT_DRV_AESDMA_SM
    if (crypto_register_alg(&drv_skcipher_sm4_alg))
    {
        goto fail12;
    }
    if (crypto_register_skcipher(&drv_skcipher_ecb_sm4_alg))
    {
        goto fail13;
    }
    if (crypto_register_skcipher(&drv_skcipher_cbc_sm4_alg))
    {
        goto fail14;
    }
    if (crypto_register_skcipher(&drv_skcipher_ctr_sm4_alg))
    {
        goto fail15;
    }
#endif
    return DRV_AESDMA_SUCCESS;
#ifdef SUPPORT_DRV_AESDMA_SM
    crypto_unregister_skcipher(&drv_skcipher_ctr_sm4_alg);
fail15:
    crypto_unregister_skcipher(&drv_skcipher_cbc_sm4_alg);
fail14:
    crypto_unregister_skcipher(&drv_skcipher_ecb_sm4_alg);
fail13:
    crypto_unregister_alg(&drv_skcipher_sm4_alg);
fail12:
#endif
    crypto_unregister_skcipher(&drv_skcipher_ctr_des3_ede_alg);
fail11:
    crypto_unregister_skcipher(&drv_skcipher_cbc_des3_ede_alg);
fail10:
    crypto_unregister_skcipher(&drv_skcipher_ecb_des3_ede_alg);
fail9:
    crypto_unregister_alg(&drv_skcipher_des3_ede_alg);
fail8:
    crypto_unregister_skcipher(&drv_skcipher_ctr_des_alg);
fail7:
    crypto_unregister_skcipher(&drv_skcipher_cbc_des_alg);
fail6:
    crypto_unregister_skcipher(&drv_skcipher_ecb_des_alg);
fail5:
    crypto_unregister_alg(&drv_skcipher_des_alg);
fail4:
    crypto_unregister_skcipher(&drv_skcipher_ctr_aes_alg);
fail3:
    crypto_unregister_skcipher(&drv_skcipher_cbc_aes_alg);
fail2:
    crypto_unregister_skcipher(&drv_skcipher_ecb_aes_alg);
fail1:
    crypto_unregister_alg(&drv_skcipher_aes_alg);
fail0:
    return DRV_AESDMA_FAIL;
}

void drv_skcipher_alg_unregister(void)
{
    crypto_unregister_alg(&drv_skcipher_aes_alg);
    crypto_unregister_skcipher(&drv_skcipher_ecb_aes_alg);
    crypto_unregister_skcipher(&drv_skcipher_cbc_aes_alg);
    crypto_unregister_skcipher(&drv_skcipher_ctr_aes_alg);
    crypto_unregister_alg(&drv_skcipher_des_alg);
    crypto_unregister_skcipher(&drv_skcipher_ecb_des_alg);
    crypto_unregister_skcipher(&drv_skcipher_cbc_des_alg);
    crypto_unregister_skcipher(&drv_skcipher_ctr_des_alg);
    crypto_unregister_alg(&drv_skcipher_des3_ede_alg);
    crypto_unregister_skcipher(&drv_skcipher_ecb_des3_ede_alg);
    crypto_unregister_skcipher(&drv_skcipher_cbc_des3_ede_alg);
    crypto_unregister_skcipher(&drv_skcipher_ctr_des3_ede_alg);
#ifdef SUPPORT_DRV_AESDMA_SM
    crypto_unregister_alg(&drv_skcipher_sm4_alg);
    crypto_unregister_skcipher(&drv_skcipher_ecb_sm4_alg);
    crypto_unregister_skcipher(&drv_skcipher_cbc_sm4_alg);
    crypto_unregister_skcipher(&drv_skcipher_ctr_sm4_alg);
#endif
}
