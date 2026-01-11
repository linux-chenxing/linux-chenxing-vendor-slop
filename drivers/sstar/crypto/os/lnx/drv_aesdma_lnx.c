/*
 * drv_aesdma_lnx.c- Sigmastar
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
#include <linux/module.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/platform_device.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/of_device.h>
#include <linux/of_irq.h>

#include <ms_msys.h>
#include "ms_platform.h"

#include "drv_aesdma_internal.h"
#include "hal_aesdma.h"
#include "akcipher_ioctl.h"

#define DRV_AESDMA_DONES_NUM           3
#define DRV_AESDMA_DONE_INDEX_SKCIPHER 0
#define DRV_AESDMA_DONE_INDEX_HASH     1
#define DRV_AESDMA_DONE_INDEX_AKCIPHER 2

struct platform_device *      g_drv_aesdma_pdev;
extern struct attribute_group drv_aesdma_debug_attr_grp;
extern CamOsMutex_t           skcipher_hash_lock;
extern CamOsMutex_t           akcipher_lock;
extern CamOsMutex_t           sm3_buf_lock;

//***********************************************************************************************************
// Common Setting
//***********************************************************************************************************
typedef struct
{
    // aesdma attr
    unsigned char rng_init;
    unsigned char sca;
    unsigned char mcg;
    unsigned char pa;
    // common attr(get from dts)
    unsigned char      irqs_num;
    unsigned int       irqs[HAL_AESDMA_IRQS_NUM_MAX];       // 0:WADR_ERR(SKCIPHER),1:PS(HASH&AKCIPHER)
    unsigned int       irq_states[HAL_AESDMA_IRQS_NUM_MAX]; // 0:WADR_ERR(SKCIPHER),1:PS(HASH&AKCIPHER)
    struct completion  irq_dones[DRV_AESDMA_DONES_NUM];
    unsigned char      clks_num;
    struct clk *       clks[HAL_AESDMA_CLKS_NUM_MAX];           // 0:aesdma,1:rng
    unsigned int       clk_init_freqs[HAL_AESDMA_CLKS_NUM_MAX]; // 0:aesdma,1:rng, only for init
    unsigned long long skcipher_count;
    unsigned long long hash_count;
    unsigned long long akcipher_count;
    unsigned long long rng_count;
    unsigned char      hash_async_buf[DRV_HASH_STATE_SIZE];
} __attribute__((aligned(16))) drv_aesdma_config;

//***********************************************************************************************************
// AESDMA_LOG Setting
//***********************************************************************************************************

int drv_aesdma_log_level = DRV_AESDMA_LOG_LEVEL_ERROR;

void drv_aesdma_log_debug_dump_data(void *addr, int size)
{
    unsigned char *out_buf = (unsigned char *)addr;
    int            i;
    if (DRV_AESDMA_LOG_LEVEL_DEBUG > drv_aesdma_log_level)
    {
        return;
    }
    for (i = 0; i < size; i++)
    {
        drv_aesdma_log_debug(KERN_CONT "%02x ", out_buf[i]);
        if (i % 16 == 15)
        {
            drv_aesdma_log_debug(KERN_CONT "\r\n");
        }
    }
    drv_aesdma_log_debug(KERN_CONT "\r\n");
}

void drv_aesdma_log_error_dump_data(void *addr, int size)
{
    unsigned char *out_buf = (unsigned char *)addr;
    int            i;
    if (DRV_AESDMA_LOG_LEVEL_ERROR > drv_aesdma_log_level)
    {
        return;
    }
    for (i = 0; i < size; i++)
    {
        drv_aesdma_log_error(KERN_CONT "%02x ", out_buf[i]);
        if (i % 16 == 15)
        {
            drv_aesdma_log_error(KERN_CONT "\r\n");
        }
    }
    drv_aesdma_log_error(KERN_CONT "\r\n");
}

//***********************************************************************************************************
// AESDMA IRQS
//***********************************************************************************************************

typedef struct
{
    char name[30];
    irqreturn_t (*handle)(int, void *);
} drv_aesdma_irq;

static irqreturn_t wadr_err_irq_handle(int irq, void *argu);
static irqreturn_t ps_irq_handle(int irq, void *argu);

static drv_aesdma_irq drv_aesdma_irqs_tbl[HAL_AESDMA_IRQS_NUM_MAX] = {
    {
        .name   = "wadr_err interrupt",
        .handle = wadr_err_irq_handle,
    },
    {.name = "ps interrupt", .handle = ps_irq_handle}};

static irqreturn_t wadr_err_irq_handle(int irq, void *argu)
{
    struct device *    dev    = argu;
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(dev);

    if (hal_skcipher_done())
    {
        hal_skcipher_clear_int();
        complete(&config->irq_dones[DRV_AESDMA_DONE_INDEX_SKCIPHER]);
    }

    return IRQ_HANDLED;
}

static irqreturn_t ps_irq_handle(int irq, void *argu)
{
    struct device *    dev    = argu;
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(dev);

    // judge the source of irq
    if (hal_hash_done())
    {
        hal_hash_read_out((u32 *)config->hash_async_buf);
        hal_hash_clear_int();
        complete(&config->irq_dones[DRV_AESDMA_DONE_INDEX_HASH]);
    }
    else if (hal_akcipher_done())
    {
        hal_akcipher_clear_int();
        complete(&config->irq_dones[DRV_AESDMA_DONE_INDEX_AKCIPHER]);
    }

    return IRQ_HANDLED;
}

unsigned int drv_skcipher_wait_done_timeout(unsigned int timeout)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    return wait_for_completion_timeout(&config->irq_dones[DRV_AESDMA_DONE_INDEX_SKCIPHER], msecs_to_jiffies(timeout));
}

unsigned int drv_hash_wait_done_timeout(unsigned int timeout)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    return wait_for_completion_timeout(&config->irq_dones[DRV_AESDMA_DONE_INDEX_HASH], msecs_to_jiffies(timeout));
}

unsigned int drv_akcipher_wait_done_timeout(unsigned int timeout)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    return wait_for_completion_timeout(&config->irq_dones[DRV_AESDMA_DONE_INDEX_AKCIPHER], msecs_to_jiffies(timeout));
}

//***********************************************************************************************************
// AESDMA INIT FUNC
//***********************************************************************************************************

#ifdef SUPPORT_DRV_AESDMA_RNG_INIT
unsigned int drv_aesdma_get_rng_init(void)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    return config->rng_init;
}

unsigned int drv_aesdma_set_rng_init(unsigned int enable)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);

    unsigned int recover_clk_state = drv_aesdma_get_clk_state_index(HAL_AESDMA_CLK_INDEX_RNG);

    if (config->rng_init != enable)
    {
        if (drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_RNG, 1))
        {
            drv_aesdma_log_error("%s FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            return DRV_AESDMA_FAIL;
        }

        if (hal_rng_init(enable))
        {
            drv_aesdma_log_error("%s FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            return DRV_AESDMA_FAIL;
        }
        config->rng_init = enable;

        if (drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_RNG, recover_clk_state))
        {
            drv_aesdma_log_error("%s FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            return DRV_AESDMA_FAIL;
        }
        drv_aesdma_log_debug("%s SUCCESS,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_SUCCESS;
}
#endif

#ifdef SUPPORT_DRV_AESDMA_SCA
unsigned int drv_aesdma_get_sca(void)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);

    return config->sca;
}

unsigned int drv_aesdma_set_sca(unsigned int enable)
{
    drv_aesdma_config *config            = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    unsigned int       recover_clk_state = drv_aesdma_get_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA);

    if (config->sca != enable)
    {
        if (drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA, 1))
        {
            drv_aesdma_log_error("%s FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            return DRV_AESDMA_FAIL;
        }
        hal_aesdma_sca_init(enable);
        config->sca = enable;
        if (drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA, recover_clk_state))
        {
            drv_aesdma_log_error("%s FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            return DRV_AESDMA_FAIL;
        }
        drv_aesdma_log_debug("%s SUCCESS,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_SUCCESS;
}
#endif

#ifdef SUPPORT_DRV_AESDMA_MCG
unsigned int drv_aesdma_get_mcg(void)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    return config->mcg;
}

unsigned int drv_aesdma_set_mcg(unsigned int enable)
{
    drv_aesdma_config *config            = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    unsigned int       recover_clk_state = drv_aesdma_get_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA);

    if (config->mcg != enable)
    {
        if (drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA, 1))
        {
            drv_aesdma_log_error("%s FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            return DRV_AESDMA_FAIL;
        }
        hal_aesdma_mcg_init(enable);
        config->mcg = enable;
        if (drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA, recover_clk_state))
        {
            drv_aesdma_log_error("%s FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            return DRV_AESDMA_FAIL;
        }
        drv_aesdma_log_debug("%s SUCCESS,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_SUCCESS;
}
#endif

#ifdef SUPPORT_DRV_AESDMA_PA
unsigned int drv_aesdma_get_pa(void)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    return config->pa;
}

unsigned int drv_aesdma_set_pa(unsigned int enable)
{
    drv_aesdma_config *config            = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    unsigned int       recover_clk_state = drv_aesdma_get_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA);

    if (config->pa != enable)
    {
        if (drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA, 1))
        {
            drv_aesdma_log_error("%s FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            return DRV_AESDMA_FAIL;
        }
        hal_aesdma_pa_init(enable);
        if (drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA, recover_clk_state))
        {
            drv_aesdma_log_error("%s FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            return DRV_AESDMA_FAIL;
        }
        config->pa = enable;
        drv_aesdma_log_debug("%s SUCCESS,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_SUCCESS;
}
#endif

unsigned int drv_aesdma_get_irqs_num(void)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    return config->irqs_num;
}

unsigned int drv_aesdma_set_irqs_num(unsigned int num)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);

    if (num <= HAL_AESDMA_IRQS_NUM_MAX)
    {
        config->irqs_num = num;
        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_FAIL;
}

unsigned int drv_aesdma_get_irq_index(unsigned int index)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    return config->irqs[index];
}

unsigned int drv_aesdma_set_irq_index(unsigned int index, unsigned int irq)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);

    config->irqs[index] = irq;
    return DRV_AESDMA_SUCCESS;
}

unsigned int drv_aesdma_get_irq_state_index(unsigned int index)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    return config->irq_states[index];
}

unsigned int drv_aesdma_set_irq_state_index(unsigned int index, unsigned int enable)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);

    if (config->irq_states[index] != enable)
    {
        if (enable)
        {
            if (request_irq(config->irqs[index], drv_aesdma_irqs_tbl[index].handle, 0, drv_aesdma_irqs_tbl[index].name,
                            &g_drv_aesdma_pdev->dev))
            {
                drv_aesdma_log_error("%s %d FAIL,(%s:%d)\r\n", __FUNCTION__, index, __FILE__, __LINE__);
                return DRV_AESDMA_FAIL;
            }
        }
        else
        {
            free_irq(config->irqs[index], &g_drv_aesdma_pdev->dev);
        }
        config->irq_states[index] = enable;
        drv_aesdma_log_debug("%s %d %s SUCCESS,(%s:%d)\r\n", __FUNCTION__, index, enable ? "ENABLE" : "DISABLE",
                             __FILE__, __LINE__);
        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_SUCCESS;
}

unsigned int drv_aesdma_get_clks_num(void)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    return config->clks_num;
}

unsigned int drv_aesdma_set_clks_num(unsigned int num)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);

    if (num <= HAL_AESDMA_CLKS_NUM_MAX)
    {
        config->clks_num = num;
        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_FAIL;
}

struct clk *drv_aesdma_get_clk_index(unsigned int index)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    return config->clks[index];
}

unsigned int drv_aesdma_set_clk_index(unsigned int index, struct clk *clk)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);

    if (config->clks[index] != clk)
    {
        config->clks[index] = clk;
        drv_aesdma_log_debug("%s %d SUCCESS,(%s:%d)\r\n", __FUNCTION__, index, __FILE__, __LINE__);
        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_SUCCESS;
}

unsigned long drv_aesdma_get_clk_freq_index(unsigned int index)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    return clk_get_rate(config->clks[index]);
}

unsigned long drv_aesdma_set_clk_freq_index(unsigned int index, unsigned long freq)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);

    if (!config->clks[index])
    {
        drv_aesdma_log_error("%s %d FAIL,(%s:%d)\r\n", __FUNCTION__, index, __FILE__, __LINE__);
        return DRV_AESDMA_FAIL;
    }

    if (clk_get_rate(config->clks[index]) != freq)
    {
        if (clk_set_rate(config->clks[index], freq))
        {
            drv_aesdma_log_error("%s %d FAIL,(%s:%d)\r\n", __FUNCTION__, index, __FILE__, __LINE__);
            return DRV_AESDMA_FAIL;
        }

        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_SUCCESS;
}

unsigned int drv_aesdma_get_clk_state_index(unsigned int index)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    return __clk_get_enable_count(config->clks[index]);
}

unsigned int drv_aesdma_set_clk_state_index(unsigned int index, unsigned int enable)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);

    if (!config->clks[index])
    {
        drv_aesdma_log_error("%s %d FAIL,(%s:%d)\r\n", __FUNCTION__, index, __FILE__, __LINE__);
        return DRV_AESDMA_FAIL;
    }

    if (enable)
    {
        if (clk_prepare_enable(config->clks[index]))
        {
            drv_aesdma_log_error("%s %d FAIL,(%s:%d)\r\n", __FUNCTION__, index, __FILE__, __LINE__);
            return DRV_AESDMA_FAIL;
        }
    }
    else
    {
        clk_disable_unprepare(config->clks[index]);
    }

    drv_aesdma_log_debug("%s %d %s SUCCESS,(%s:%d)\r\n", __FUNCTION__, index, enable ? "ENABLE" : "DISABLE", __FILE__,
                         __LINE__);
    return DRV_AESDMA_SUCCESS;
}

unsigned int drv_aesdma_get_log_level(void)
{
    return drv_aesdma_log_level;
}

unsigned int drv_aesdma_set_log_level(unsigned int num)
{
    if (num >= DRV_AESDMA_LOG_LEVEL_EMERG && num <= DRV_AESDMA_LOG_LEVEL_DEBUG)
    {
        drv_aesdma_log_level = num;
        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_FAIL;
}

unsigned long long drv_aesdma_get_skcipher_count(void)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    return config->skcipher_count;
}

unsigned int drv_aesdma_set_skcipher_count(unsigned long long num)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);

    if (num != ULLONG_MAX)
    {
        config->skcipher_count = num;
        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_FAIL;
}

unsigned int drv_aesdma_add_skcipher_count_one(void)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);

    if (config->skcipher_count != ULLONG_MAX)
    {
        config->skcipher_count += 1;
        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_FAIL;
}

unsigned long long drv_aesdma_get_hash_count(void)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    return config->hash_count;
}

unsigned int drv_aesdma_set_hash_count(unsigned long long num)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);

    if (num != ULLONG_MAX)
    {
        config->hash_count = num;
        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_FAIL;
}

unsigned int drv_aesdma_add_hash_count_one(void)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);

    if (config->hash_count != ULLONG_MAX)
    {
        config->hash_count += 1;
        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_FAIL;
}

unsigned long long drv_aesdma_get_akcipher_count(void)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    return config->akcipher_count;
}

unsigned int drv_aesdma_set_akcipher_count(unsigned long long num)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);

    if (num != ULLONG_MAX)
    {
        config->akcipher_count = num;
        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_FAIL;
}

unsigned int drv_aesdma_add_akcipher_count_one(void)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);

    if (config->akcipher_count != ULLONG_MAX)
    {
        config->akcipher_count += 1;
        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_FAIL;
}

unsigned long long drv_aesdma_get_rng_count(void)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    return config->rng_count;
}

unsigned int drv_aesdma_set_rng_count(unsigned long long num)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);

    if (num != ULLONG_MAX)
    {
        config->rng_count = num;
        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_FAIL;
}

unsigned int drv_aesdma_add_rng_count_one(void)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);

    if (config->rng_count != ULLONG_MAX)
    {
        config->rng_count += 1;
        return DRV_AESDMA_SUCCESS;
    }

    return DRV_AESDMA_FAIL;
}

unsigned char *drv_aesdma_get_async_buf(void)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);
    return (unsigned char *)config->hash_async_buf;
}

//***********************************************************************************************************
// Platform Setting
//***********************************************************************************************************

static int drv_aesdma_get_data_from_dts(struct platform_device *pdev, drv_aesdma_config *dts_config)
{
    int i                = 0;
    dts_config->irqs_num = of_irq_count(pdev->dev.of_node);
    dts_config->clks_num = of_clk_get_parent_count(pdev->dev.of_node);
    drv_aesdma_log_debug("%s irqs_num = %d,(%s:%d)\r\n", __FUNCTION__, dts_config->irqs_num, __FILE__, __LINE__);
    drv_aesdma_log_debug("%s clks_num = %d,(%s:%d)\r\n", __FUNCTION__, dts_config->clks_num, __FILE__, __LINE__);

    if (unlikely(dts_config->irqs_num > HAL_AESDMA_IRQS_NUM_MAX))
    {
        drv_aesdma_log_error("%s FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        return DRV_AESDMA_FAIL;
    }

    if (unlikely(dts_config->clks_num > HAL_AESDMA_CLKS_NUM_MAX))
    {
        drv_aesdma_log_error("%s FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        return DRV_AESDMA_FAIL;
    }
    // irqs
    for (i = 0; i < dts_config->irqs_num; i++)
    {
        dts_config->irqs[i] = irq_of_parse_and_map(pdev->dev.of_node, i);
    }
    // clks
    for (i = 0; i < dts_config->clks_num; i++)
    {
        dts_config->clks[i] = of_clk_get(pdev->dev.of_node, i);
        if (of_property_read_u32_index(pdev->dev.of_node, "clock_freqs", i, &dts_config->clk_init_freqs[i]))
        {
            drv_aesdma_log_error("%s FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            return DRV_AESDMA_FAIL;
        }
    }
    return DRV_AESDMA_SUCCESS;
}

static int drv_aesdma_probe(struct platform_device *pdev)
{
    int                i          = 0;
    drv_aesdma_config  dts_config = {0};
    drv_aesdma_config *config     = (drv_aesdma_config *)kzalloc(sizeof(drv_aesdma_config), GFP_KERNEL);
    g_drv_aesdma_pdev             = pdev;

    drv_aesdma_log_debug("%s,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);

    dev_set_drvdata(&pdev->dev, config);
    init_completion(&config->irq_dones[DRV_AESDMA_DONE_INDEX_SKCIPHER]);
    init_completion(&config->irq_dones[DRV_AESDMA_DONE_INDEX_HASH]);
    init_completion(&config->irq_dones[DRV_AESDMA_DONE_INDEX_AKCIPHER]);
    /******** get data from dtsi ********/
    if (drv_aesdma_get_data_from_dts(pdev, &dts_config))
    {
        drv_aesdma_log_error("%s get data from dts FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail0;
    }

    /************* aesdma init **********/
    if (unlikely(drv_aesdma_set_irqs_num(dts_config.irqs_num)))
    {
        drv_aesdma_log_error("%s set irqs num FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail1;
    }
    for (i = 0; i < config->irqs_num; i++)
    {
        if (unlikely(drv_aesdma_set_irq_index(i, dts_config.irqs[i])))
        {
            drv_aesdma_log_error("%s set irq index FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            goto fail1;
        }
        if (unlikely(drv_aesdma_set_irq_state_index(i, DRV_AESDMA_ENABLE)))
        {
            drv_aesdma_log_error("%s FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            goto fail1;
        }
    }
    if (unlikely(drv_aesdma_set_clks_num(dts_config.clks_num)))
    {
        drv_aesdma_log_error("%s set clks numFAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail1;
    }
    for (i = 0; i < config->clks_num; i++)
    {
        if (unlikely(drv_aesdma_set_clk_index(i, dts_config.clks[i])))
        {
            drv_aesdma_log_error("%s set clk index FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            goto fail1;
        }
        if (unlikely(drv_aesdma_set_clk_freq_index(i, dts_config.clk_init_freqs[i])))
        {
            drv_aesdma_log_error("%s set clk freq FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
            goto fail1;
        }
    }

#ifdef SUPPORT_DRV_AESDMA_RNG_INIT
    if (unlikely(drv_aesdma_set_rng_init(DRV_AESDMA_ENABLE)))
    {
        drv_aesdma_log_error("%s set rng init FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail1;
    }
#endif
#ifdef SUPPORT_DRV_AESDMA_SCA
    if (unlikely(drv_aesdma_set_sca(DRV_AESDMA_ENABLE)))
    {
        drv_aesdma_log_error("%s set sca FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail1;
    }
#endif
#ifdef SUPPORT_DRV_AESDMA_MCG
    if (unlikely(drv_aesdma_set_mcg(DRV_AESDMA_ENABLE)))
    {
        drv_aesdma_log_error("%s set mcg FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail1;
    }
#endif
#ifdef SUPPORT_DRV_AESDMA_PA
    if (unlikely(drv_aesdma_set_pa(DRV_AESDMA_DISABLE)))
    {
        drv_aesdma_log_error("%s set pa FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail1;
    }
#endif
#ifdef CONFIG_SSTAR_AESDMA_DEBUG
    if (unlikely(sysfs_create_group(&pdev->dev.kobj, &drv_aesdma_debug_attr_grp)))
    {
        drv_aesdma_log_error("%s debug node create FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail1;
    }
#endif
    if (unlikely(CamOsMutexInit(&skcipher_hash_lock)))
    {
        drv_aesdma_log_error("%s skcipher_hash_lock init FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail2;
    }
    if (unlikely(CamOsMutexInit(&akcipher_lock)))
    {
        drv_aesdma_log_error("%s akcipher_lock init FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail3;
    }
#ifdef SUPPORT_DRV_AESDMA_SM
    if (unlikely(CamOsMutexInit(&sm3_buf_lock)))
    {
        drv_aesdma_log_error("%s sm3_buf_lock init FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail4;
    }
#endif
    /************* register alg **********/
    if (unlikely(drv_skcipher_alg_register()))
    {
        drv_aesdma_log_error("%s skcipher alg register FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail5;
    }

    if (unlikely(drv_hash_alg_register()))
    {
        drv_aesdma_log_error("%s hash alg register FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail6;
    }

    if (unlikely(drv_akcipher_misc_register())) // inital RSA part
    {
        drv_aesdma_log_error("%s akcipher misc register FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail7;
    }
#ifdef CONFIG_SSTAR_RNG
    if (unlikely(drv_rng_alg_register()))
    {
        drv_aesdma_log_error("%s hwrng register FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail8;
    }
#endif
    drv_aesdma_log_debug("%s SUCCESS,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    return DRV_AESDMA_SUCCESS;

    /*********** release resource when probe fail ***********/
#ifdef CONFIG_SSTAR_RNG
    drv_rng_alg_unregister();
fail8:
#endif
    drv_akcipher_misc_deregister();
fail7:
    drv_hash_alg_unregister();
fail6:
    drv_skcipher_alg_unregister();
fail5:
#ifdef SUPPORT_DRV_AESDMA_SM
    CamOsMutexDestroy(&sm3_buf_lock);
fail4:
#endif
    CamOsMutexDestroy(&akcipher_lock);
fail3:
    CamOsMutexDestroy(&skcipher_hash_lock);
fail2:
#ifdef CONFIG_SSTAR_AESDMA_DEBUG
    sysfs_remove_group(&pdev->dev.kobj, &drv_aesdma_debug_attr_grp);
#endif
fail1:
#ifdef SUPPORT_DRV_AESDMA_RNG_INIT
    drv_aesdma_set_rng_init(DRV_AESDMA_DISABLE);
#endif
#ifdef SUPPORT_DRV_AESDMA_SCA
    drv_aesdma_set_sca(DRV_AESDMA_DISABLE);
#endif
#ifdef SUPPORT_DRV_AESDMA_MCG
    drv_aesdma_set_mcg(DRV_AESDMA_DISABLE);
#endif
#ifdef SUPPORT_DRV_AESDMA_PA
    drv_aesdma_set_pa(DRV_AESDMA_DISABLE);
#endif
    for (i = 0; i < config->irqs_num; i++)
    {
        drv_aesdma_set_irq_state_index(i, DRV_AESDMA_DISABLE);
    }

fail0:
    for (i = 0; i < config->clks_num; i++)
    {
        if (dts_config.clks[i])
        {
            clk_put(dts_config.clks[i]);
        }
    }
    kfree(config);
    drv_aesdma_log_error("%s FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    return DRV_AESDMA_FAIL;
}

static int drv_aesdma_remove(struct platform_device *pdev)
{
    int                i      = 0;
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&pdev->dev);

    drv_aesdma_log_debug("%s,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);

    CamOsMutexDestroy(&akcipher_lock);
    CamOsMutexDestroy(&skcipher_hash_lock);
#ifdef CONFIG_SSTAR_AESDMA_DEBUG
    sysfs_remove_group(&pdev->dev.kobj, &drv_aesdma_debug_attr_grp);
#endif
#ifdef CONFIG_SSTAR_RNG
    drv_rng_alg_unregister();
#endif
    drv_akcipher_misc_deregister();
    drv_hash_alg_unregister();
    drv_skcipher_alg_unregister();

#ifdef SUPPORT_DRV_AESDMA_RNG_INIT
    drv_aesdma_set_rng_init(DRV_AESDMA_DISABLE);
#endif
#ifdef SUPPORT_DRV_AESDMA_SCA
    drv_aesdma_set_sca(DRV_AESDMA_DISABLE);
#endif
#ifdef SUPPORT_DRV_AESDMA_MCG
    drv_aesdma_set_mcg(DRV_AESDMA_DISABLE);
#endif
#ifdef SUPPORT_DRV_AESDMA_PA
    drv_aesdma_set_pa(DRV_AESDMA_DISABLE);
#endif
    for (i = 0; i < config->irqs_num; i++)
    {
        drv_aesdma_set_irq_state_index(i, DRV_AESDMA_DISABLE);
    }

    for (i = 0; i < config->clks_num; i++)
    {
        clk_put(config->clks[i]);
    }
    kfree(config);
    return 0;
}

#ifdef CONFIG_PM_SLEEP
drv_aesdma_config recover_config = {0};

static int drv_aesdma_suspend(struct platform_device *pdev, pm_message_t state)
{
    drv_aesdma_config *config = (drv_aesdma_config *)dev_get_drvdata(&g_drv_aesdma_pdev->dev);

    memcpy(&recover_config, config, sizeof(drv_aesdma_config));
#ifdef SUPPORT_DRV_AESDMA_RNG_INIT
    drv_aesdma_set_rng_init(DRV_AESDMA_DISABLE);
#endif
#ifdef SUPPORT_DRV_AESDMA_SCA
    drv_aesdma_set_sca(DRV_AESDMA_DISABLE);
#endif
#ifdef SUPPORT_DRV_AESDMA_MCG
    drv_aesdma_set_mcg(DRV_AESDMA_DISABLE);
#endif
#ifdef SUPPORT_DRV_AESDMA_PA
    drv_aesdma_set_pa(DRV_AESDMA_DISABLE);
#endif
    return DRV_AESDMA_SUCCESS;
}

static int drv_aesdma_resume(struct platform_device *pdev)
{
#ifdef SUPPORT_DRV_AESDMA_RNG_INIT
    if (unlikely(drv_aesdma_set_rng_init(recover_config.rng_init)))
    {
        drv_aesdma_log_error("%s FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail1;
    }
#endif
#ifdef SUPPORT_DRV_AESDMA_SCA
    if (unlikely(drv_aesdma_set_sca(recover_config.sca)))
    {
        drv_aesdma_log_error("%s FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail1;
    }
#endif
#ifdef SUPPORT_DRV_AESDMA_MCG
    if (unlikely(drv_aesdma_set_mcg(recover_config.mcg)))
    {
        drv_aesdma_log_error("%s FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail1;
    }
#endif
#ifdef SUPPORT_DRV_AESDMA_PA
    if (unlikely(drv_aesdma_set_pa(recover_config.pa)))
    {
        drv_aesdma_log_error("%s FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
        goto fail1;
    }
#endif
    return DRV_AESDMA_SUCCESS;

fail1:
#ifdef SUPPORT_DRV_AESDMA_RNG_INIT
    drv_aesdma_set_rng_init(DRV_AESDMA_DISABLE);
#endif
#ifdef SUPPORT_DRV_AESDMA_SCA
    drv_aesdma_set_sca(DRV_AESDMA_DISABLE);
#endif
#ifdef SUPPORT_DRV_AESDMA_MCG
    drv_aesdma_set_mcg(DRV_AESDMA_DISABLE);
#endif
#ifdef SUPPORT_DRV_AESDMA_PA
    drv_aesdma_set_pa(DRV_AESDMA_DISABLE);
#endif
    return DRV_AESDMA_FAIL;
}
#endif

static const struct of_device_id drv_aesdma_dt_ids[] = {{.compatible = "sstar,aesdma"}, {}};
MODULE_DEVICE_TABLE(of, drv_aesdma_dt_ids);

static struct platform_driver drv_aesdma_driver = {
    .probe  = drv_aesdma_probe,
    .remove = drv_aesdma_remove,
#ifdef CONFIG_PM_SLEEP
    .suspend = drv_aesdma_suspend,
    .resume  = drv_aesdma_resume,
#endif
    .driver =
        {
            .name           = "drv_aesdma",
            .owner          = THIS_MODULE,
            .of_match_table = of_match_ptr(drv_aesdma_dt_ids),
        },
};

module_platform_driver(drv_aesdma_driver);

MODULE_DESCRIPTION("sstar AES hw acceleration support.");
MODULE_LICENSE("GPL");
MODULE_AUTHOR("SSTAR");
