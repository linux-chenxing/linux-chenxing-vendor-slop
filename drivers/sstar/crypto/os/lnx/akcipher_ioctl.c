/*
 * akcipher_ioctl.c- Sigmastar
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

#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/miscdevice.h>
#include <linux/ioctl.h>
#include <linux/vmalloc.h>
#include "ms_platform.h"

#include "akcipher_ioctl.h"
#include "drv_aesdma_internal.h"
#include "hal_aesdma.h"
#include "drv_aesdma.h"

//***********************************************************************************************************
// rsa miscdev
//***********************************************************************************************************

#define DRV_RSA_SECTION_LEN 512

extern struct platform_device *g_drv_aesdma_pdev;

void rsa_config2drv_akcipher_config(drv_akcipher_config *config, struct rsa_config *rsa_config)
{
    config->key_sel       = DRV_AKCIPHER_KEY_SEL_SW;
    config->rsa.key_type  = rsa_config->u8RSA_pub_ekey == 1 ? DRV_AKCIPHER_KEY_TYPE_PUB : DRV_AKCIPHER_KEY_TYPE_PRI;
    config->key_n_len     = rsa_config->u32RSA_KeyNLen;
    config->rsa.key_e_len = rsa_config->u32RSA_KeyELen;
    config->rsa.data_len  = rsa_config->u32RSA_SigLen;
    config->rsa.key_n     = (void *)rsa_config->pu32RSA_KeyN;
    config->rsa.key_e     = (void *)rsa_config->pu32RSA_KeyE;
    config->rsa.src_virt  = (void *)rsa_config->pu32RSA_Sig;
    config->rsa.dst_virt  = (void *)rsa_config->pu32RSA_Output;
}

void drv_akcipher_config2rsa_config(struct rsa_config *rsa_config, drv_akcipher_config *config)
{
    rsa_config->pu32RSA_Sig    = (unsigned int *)config->rsa.src_virt;
    rsa_config->pu32RSA_KeyN   = (unsigned int *)config->rsa.key_n;
    rsa_config->pu32RSA_KeyE   = (unsigned int *)config->rsa.key_e;
    rsa_config->pu32RSA_Output = (unsigned int *)config->rsa.dst_virt;
    rsa_config->u32RSA_KeyNLen = config->key_n_len;
    rsa_config->u32RSA_KeyELen = config->rsa.key_e_len;
    rsa_config->u32RSA_SigLen  = config->rsa.data_len;
    rsa_config->u8RSA_pub_ekey = config->rsa.key_type == DRV_AKCIPHER_KEY_TYPE_PUB ? 1 : 0;
}

static long drv_rsa_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
    struct rsa_config   user_config   = {0};
    drv_akcipher_config kernel_config = {0};
    int                 retval        = 0;

    switch (cmd)
    {
        case MDrv_RSA_Calculate:
        {
            // config copy
            if (copy_from_user(&user_config, (int __user *)arg, sizeof(struct rsa_config)))
            {
                retval = -EFAULT;
                drv_aesdma_log_error("[%s]Cannot copy form userspace(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
                return retval;
            }

            rsa_config2drv_akcipher_config(&kernel_config, &user_config);
            kernel_config.rsa.key_n    = filp->private_data;
            kernel_config.rsa.key_e    = filp->private_data + DRV_RSA_SECTION_LEN;
            kernel_config.rsa.src_virt = filp->private_data + 2 * DRV_RSA_SECTION_LEN;
            kernel_config.rsa.dst_virt = filp->private_data + 3 * DRV_RSA_SECTION_LEN;
            if (drv_aesdma_get_irq_state_index(HAL_AESDMA_IRQ_INDEX_PS))
            {
                kernel_config.async = 1;
            }

            // data copy
            if (unlikely(copy_from_user(kernel_config.rsa.key_n, user_config.pu32RSA_KeyN, user_config.u32RSA_KeyNLen)))
            {
                retval = -EFAULT;
                drv_aesdma_log_error("[%s]Cannot copy form userspace(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
                return retval;
            }
            if (unlikely(copy_from_user(kernel_config.rsa.key_e, user_config.pu32RSA_KeyE, user_config.u32RSA_KeyELen)))
            {
                retval = -EFAULT;
                drv_aesdma_log_error("[%s]Cannot copy form userspace(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
                return retval;
            }
            if (unlikely(
                    copy_from_user(kernel_config.rsa.src_virt, user_config.pu32RSA_Sig, user_config.u32RSA_SigLen)))
            {
                retval = -EFAULT;
                drv_aesdma_log_error("[%s]Cannot copy form userspace(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
                return retval;
            }
            if (drv_aesdma_get_irq_state_index(HAL_AESDMA_IRQ_INDEX_PS))
            {
                kernel_config.async = 1;
            }
            drv_akcipher_run(&kernel_config);

            if (unlikely(copy_to_user((void *)user_config.pu32RSA_Output, kernel_config.rsa.dst_virt,
                                      kernel_config.key_n_len)))
            {
                retval = -EFAULT;
                drv_aesdma_log_error("[%s]Cannot copy form userspace(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
                return retval;
            }
            break;
        }
        default:
            retval = -ENOTTY;
    }
    return retval;
}

static int drv_rsa_ioctl_close(struct inode *inode, struct file *filp)
{
    if (filp->private_data)
    {
        kfree(filp->private_data);
    }
    drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA, DRV_AESDMA_DISABLE);
    return 0;
}

static int drv_rsa_ioctl_open(struct inode *inode, struct file *filp)
{
    u8 *buf = NULL;

    buf = kzalloc(4 * DRV_RSA_SECTION_LEN, GFP_KERNEL);
    if (!buf)
    {
        return -ENOMEM;
    }
    filp->private_data = buf;
    drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA, DRV_AESDMA_ENABLE);
    return 0;
}

static struct file_operations drv_rsa_fops = {
    .owner          = THIS_MODULE,
    .open           = drv_rsa_ioctl_open,
    .release        = drv_rsa_ioctl_close,
    .unlocked_ioctl = drv_rsa_ioctl,
};

static struct miscdevice drv_rsa_dev = {
    .minor = MISC_DYNAMIC_MINOR,
    .name  = "rsa",
    .fops  = &drv_rsa_fops,
    .mode  = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH,
};

//***********************************************************************************************************
// sm2 miscdev
//***********************************************************************************************************

#ifdef SUPPORT_DRV_AESDMA_SM

void drv_sm2_config_t2drv_sm2_config(drv_sm2_config_t *in_config, drv_sm2_config *out_config)
{
    switch (in_config->bDecrypt)
    {
        case 0:
            out_config->mode = DRV_SM2_MODE_ENC;
            break;
        default:
            out_config->mode   = DRV_SM2_MODE_DEC;
            out_config->prikey = (u32 *)in_config->pu8PrivKey;
    }
    out_config->in  = in_config->pu8Input;
    out_config->out = in_config->pu8Output;
    out_config->len = in_config->u32InputLen;
}

u8 drv_sm2_config2drv_sm2_config_t(drv_sm2_config *in_config, drv_sm2_config_t *out_config)
{
    drv_sm2_curve *curve = drv_get_curve(in_config->curve);

    switch (in_config->mode)
    {
        case DRV_SM2_MODE_ENC:
            out_config->bDecrypt = 0;
            break;
        case DRV_SM2_MODE_DEC:
            out_config->bDecrypt = 1;
            break;
        default:
            drv_aesdma_log_error("[%s] in_config->mode not support (%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            return DRV_AESDMA_FAIL;
    }
    out_config->pu8PrivKey  = (u8 *)in_config->prikey;
    out_config->pu8PubKeyX  = (u8 *)in_config->pubkey->X;
    out_config->pu8PubKeyY  = (u8 *)in_config->pubkey->Y;
    out_config->u32KeyLen   = 4 * curve->precision;
    out_config->pu8Input    = in_config->in;
    out_config->u32InputLen = in_config->len;
    out_config->pu8Output   = in_config->out;
    return DRV_AESDMA_SUCCESS;
}

static int do_sm2_ioctl(unsigned long arg)
{
    drv_sm2_curve_e  default_curve = E_DRV_SM2_CURVE_DEFAULT;
    drv_sm2_curve *  curve         = drv_get_curve(default_curve);
    u32              precision     = curve->precision;
    drv_sm2_config_t user_config;
    drv_sm2_config   kernel_config;
    u8               plain_text[SM2_CRYPT_MAX_LEN]                                                     = {0};
    u8               cipher_text[SM2_MAX_PRECISION * 8 + DRV_HASH_DIGEST_SIZE_SM3 + SM2_CRYPT_MAX_LEN] = {0};

    drv_sm2_point pubkey_origin;
    u8            prikey_origin[SM2_MAX_PRECISION * 4];

    drv_sm2_point pubkey;
    u8            prikey[SM2_MAX_PRECISION * 4];

    if (SM2_COPY_FROM_USER(&user_config, arg, sizeof(drv_sm2_config_t)))
    {
        return -EFAULT;
    }
    drv_sm2_config_t2drv_sm2_config(&user_config, &kernel_config);
    kernel_config.curve = default_curve;

    if (user_config.u32KeyLen != precision * 4)
    {
        printk("SM2_IOCTL_CRYPT error: u32KeyLen must be %d\r\n", precision * 4);
        return -EFAULT;
    }

    if (kernel_config.mode == DRV_SM2_MODE_ENC && (kernel_config.len == 0 || kernel_config.len > SM2_CRYPT_MAX_LEN))
    {
        printk("SM2_IOCTL_CRYPT error: encrypt u32InputLen must be in [1, %d]\r\n", SM2_CRYPT_MAX_LEN);
        return -EFAULT;
    }

    if (kernel_config.mode == DRV_SM2_MODE_DEC
        && (kernel_config.len == 0
            || kernel_config.len > SM2_MAX_PRECISION * 8 + DRV_HASH_DIGEST_SIZE_SM3 + SM2_CRYPT_MAX_LEN))
    {
        printk("SM2_IOCTL_CRYPT error: decrypt u32InputLen must be in [1, %d]\r\n",
               SM2_MAX_PRECISION * 8 + DRV_HASH_DIGEST_SIZE_SM3 + SM2_CRYPT_MAX_LEN);
        return -EFAULT;
    }

    switch (kernel_config.mode)
    {
        case DRV_SM2_MODE_ENC:
            kernel_config.pubkey = &pubkey;
            kernel_config.in     = plain_text;
            kernel_config.out    = cipher_text;
            if (SM2_COPY_FROM_USER(pubkey_origin.X, user_config.pu8PubKeyX, user_config.u32KeyLen))
            {
                return -EFAULT;
            }
            bytes_to_bignum((u8 *)pubkey_origin.X, kernel_config.pubkey->X, precision);
            if (SM2_COPY_FROM_USER(pubkey_origin.Y, user_config.pu8PubKeyY, user_config.u32KeyLen))
            {
                return -EFAULT;
            }
            bytes_to_bignum((u8 *)pubkey_origin.Y, kernel_config.pubkey->Y, precision);
            break;
        case DRV_SM2_MODE_DEC:
            kernel_config.prikey = (u32 *)prikey;
            kernel_config.in     = cipher_text;
            kernel_config.out    = plain_text;
            if (SM2_COPY_FROM_USER(prikey_origin, user_config.pu8PrivKey, user_config.u32KeyLen))
            {
                return -EFAULT;
            }
            bytes_to_bignum(prikey_origin, kernel_config.prikey, precision);
            break;
        default:
            drv_aesdma_log_error("[%s] kernel_config.mode not support (%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            return -EFAULT;
    }

    if (SM2_COPY_FROM_USER(kernel_config.in, user_config.pu8Input, kernel_config.len))
    {
        return -EFAULT;
    }

    switch (kernel_config.mode)
    {
        case DRV_SM2_MODE_ENC:
            if (drv_sm2_encrypt(&kernel_config))
            {
                return -EFAULT;
            }
            if (SM2_COPY_TO_USER(user_config.pu8Output, kernel_config.out,
                                 curve->precision * 8 + DRV_HASH_DIGEST_SIZE_SM3 + kernel_config.len))
            {
                return -EFAULT;
            }
            break;
        case DRV_SM2_MODE_DEC:
            if (drv_sm2_decrypt(&kernel_config))
            {
                return -EFAULT;
            }
            if (SM2_COPY_TO_USER(user_config.pu8Output, kernel_config.out,
                                 kernel_config.len - DRV_HASH_DIGEST_SIZE_SM3 - curve->precision * 8))
            {
                return -EFAULT;
            }
            break;
        default:
            drv_aesdma_log_error("[%s] kernel_config.mode not support (%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            return -EFAULT;
    }

    return 0;
}

static long drv_sm2_ioctl(struct file *pstFilp, unsigned int u32Cmd, unsigned long arg)
{
    int s32_ret = 0;

    switch (u32Cmd)
    {
        case SM2_IOCTL_CRYPT:
        {
            s32_ret = do_sm2_ioctl(arg);
            break;
        }
        default:
        {
            s32_ret = -ENOTTY;
        }
    }

    return s32_ret;
}

static int drv_sm2_ioctl_close(struct inode *pstNode, struct file *pstFilp)
{
    drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_RNG, DRV_AESDMA_DISABLE);
    drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA, DRV_AESDMA_DISABLE);
    return 0;
}

static int drv_sm2_ioctl_open(struct inode *pstNode, struct file *pstFilp)
{
    drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA, DRV_AESDMA_ENABLE);
    drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_RNG, DRV_AESDMA_ENABLE);
    return 0;
}

static struct file_operations drv_sm2_fops = {
    .owner          = THIS_MODULE,
    .open           = drv_sm2_ioctl_open,
    .release        = drv_sm2_ioctl_close,
    .unlocked_ioctl = drv_sm2_ioctl,
};

struct miscdevice drv_sm2_dev = {
    .minor = MISC_DYNAMIC_MINOR,
    .name  = "sm2",
    .fops  = &drv_sm2_fops,
    .mode  = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH,
};

#endif /* SUPPORT_DRV_AESDMA_SM */

//***********************************************************************************************************
// miscdev register and deregister
//***********************************************************************************************************

int drv_akcipher_misc_register(void)
{
    if (misc_register(&drv_rsa_dev))
    {
        goto fail0;
    }
#ifdef SUPPORT_DRV_AESDMA_SM
    if (misc_register(&drv_sm2_dev))
    {
        goto fail1;
    }
#endif /* SUPPORT_DRV_AESDMA_SM */
    return DRV_AESDMA_SUCCESS;
#ifdef SUPPORT_DRV_AESDMA_SM
fail1:
    misc_deregister(&drv_rsa_dev);
#endif /* SUPPORT_DRV_AESDMA_SM */
fail0:
    return DRV_AESDMA_FAIL;
}

void drv_akcipher_misc_deregister(void)
{
#ifdef SUPPORT_DRV_AESDMA_SM
    misc_deregister(&drv_sm2_dev);
#endif /* SUPPORT_DRV_AESDMA_SM */
    misc_deregister(&drv_rsa_dev);
}
