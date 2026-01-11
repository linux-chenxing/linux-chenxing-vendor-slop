/*
 * drv_aesdma_debug.c- Sigmastar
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

#include <linux/device.h>
#include "drv_aesdma_internal.h"
#include "drv_aesdma.h"
#include "hal_aesdma.h"

extern int drv_aesdma_log_level;

#ifdef SUPPORT_DRV_AESDMA_RNG_INIT
static ssize_t aesdma_rng_init_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "rng_init : %s\n", drv_aesdma_get_rng_init() ? "ENABLE" : "DISABLE");
}

static ssize_t aesdma_rng_init_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    unsigned int num = 0;

    sscanf(buf, "%u", &num);
    if (drv_aesdma_set_rng_init(num))
    {
        drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    }
    return count;
}

static DEVICE_ATTR(rng, S_IRUSR | S_IWUSR, aesdma_rng_init_show, aesdma_rng_init_store);
#endif

#ifdef SUPPORT_DRV_AESDMA_SCA
static ssize_t aesdma_sca_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "sca : %s\n", drv_aesdma_get_sca() ? "ENABLE" : "DISABLE");
}

static ssize_t aesdma_sca_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    unsigned int num = 0;

    sscanf(buf, "%u", &num);
    if (drv_aesdma_set_sca(num))
    {
        drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    }

    return count;
}

static DEVICE_ATTR(sca, S_IRUSR | S_IWUSR, aesdma_sca_show, aesdma_sca_store);
#endif

#ifdef SUPPORT_DRV_AESDMA_MCG
static ssize_t aesdma_mcg_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "mcg : %s\n", drv_aesdma_get_mcg() ? "ENABLE" : "DISABLE");
}

static ssize_t aesdma_mcg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    unsigned int num = 0;

    sscanf(buf, "%u", &num);
    if (drv_aesdma_set_mcg(num))
    {
        drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    }

    return count;
}

static DEVICE_ATTR(mcg, S_IRUSR | S_IWUSR, aesdma_mcg_show, aesdma_mcg_store);
#endif

#ifdef SUPPORT_DRV_AESDMA_PA
static ssize_t aesdma_pa_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "pa : %s\n", drv_aesdma_get_pa() ? "ENABLE" : "DISABLE");
}

static ssize_t aesdma_pa_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    unsigned int num = 0;

    sscanf(buf, "%u", &num);

    if (drv_aesdma_set_pa(num))
    {
        drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    }

    return count;
}

static DEVICE_ATTR(pa, S_IRUSR | S_IWUSR, aesdma_pa_show, aesdma_pa_store);
#endif

static ssize_t aesdma_wadr_err_irq_state_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "wadr_err_irq_state : %s\n",
                   drv_aesdma_get_irq_state_index(HAL_AESDMA_IRQ_INDEX_WADR_ERR) ? "ENABLE" : "DISABLE");
}

static ssize_t aesdma_wadr_err_irq_state_store(struct device *dev, struct device_attribute *attr, const char *buf,
                                               size_t count)
{
    unsigned int num = 0;
    sscanf(buf, "%u", &num);
    if (drv_aesdma_set_irq_state_index(HAL_AESDMA_IRQ_INDEX_WADR_ERR, num))
    {
        drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    }
    return count;
}

static DEVICE_ATTR(wadr_err_irq_state, S_IRUSR | S_IWUSR, aesdma_wadr_err_irq_state_show,
                   aesdma_wadr_err_irq_state_store);

static ssize_t aesdma_ps_irq_state_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "ps_irq_state : %s\n",
                   drv_aesdma_get_irq_state_index(HAL_AESDMA_IRQ_INDEX_PS) ? "ENABLE" : "DISABLE");
}

static ssize_t aesdma_ps_irq_state_store(struct device *dev, struct device_attribute *attr, const char *buf,
                                         size_t count)
{
    unsigned int num = 0;
    sscanf(buf, "%u", &num);
    if (drv_aesdma_set_irq_state_index(HAL_AESDMA_IRQ_INDEX_PS, num))
    {
        drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    }
    return count;
}

static DEVICE_ATTR(ps_irq_state, S_IRUSR | S_IWUSR, aesdma_ps_irq_state_show, aesdma_ps_irq_state_store);

static ssize_t aesdma_clk_aesdma_state_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "aesdma_clk_state : %s\n",
                   drv_aesdma_get_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA) ? "ENABLE" : "DISABLE");
}

static ssize_t aesdma_clk_aesdma_state_store(struct device *dev, struct device_attribute *attr, const char *buf,
                                             size_t count)
{
    unsigned int num = 0;
    sscanf(buf, "%u", &num);
    if (drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA, num))
    {
        drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    }
    return count;
}

static DEVICE_ATTR(aesdma_clk_state, S_IRUSR | S_IWUSR, aesdma_clk_aesdma_state_show, aesdma_clk_aesdma_state_store);

static ssize_t aesdma_clk_aesdma_freq_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "aesdma_clk_freq : %lu\n", drv_aesdma_get_clk_freq_index(HAL_AESDMA_CLK_INDEX_AESDMA));
}

static ssize_t aesdma_clk_aesdma_freq_store(struct device *dev, struct device_attribute *attr, const char *buf,
                                            size_t count)
{
    unsigned long num = 0;
    sscanf(buf, "%lu", &num);
    if (drv_aesdma_set_clk_freq_index(HAL_AESDMA_CLK_INDEX_AESDMA, num))
    {
        drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    }
    return count;
}

static DEVICE_ATTR(aesdma_clk_freq, S_IRUSR | S_IWUSR, aesdma_clk_aesdma_freq_show, aesdma_clk_aesdma_freq_store);

static ssize_t aesdma_clk_rng_state_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "rng_clk_state : %s\n",
                   drv_aesdma_get_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA) ? "ENABLE" : "DISABLE");
}

static ssize_t aesdma_clk_rng_state_store(struct device *dev, struct device_attribute *attr, const char *buf,
                                          size_t count)
{
    unsigned int num = 0;
    sscanf(buf, "%u", &num);
    if (drv_aesdma_set_clk_state_index(HAL_AESDMA_CLK_INDEX_RNG, num))
    {
        drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    }
    return count;
}

static DEVICE_ATTR(rng_clk_state, S_IRUSR | S_IWUSR, aesdma_clk_rng_state_show, aesdma_clk_rng_state_store);

static ssize_t aesdma_rng_clk_freq_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "rng_clk_freq : %lu\n", drv_aesdma_get_clk_freq_index(HAL_AESDMA_CLK_INDEX_AESDMA));
}

static ssize_t aesdma_rng_clk_freq_store(struct device *dev, struct device_attribute *attr, const char *buf,
                                         size_t count)
{
    unsigned long num = 0;
    sscanf(buf, "%lu", &num);
    if (drv_aesdma_set_clk_freq_index(HAL_AESDMA_CLK_INDEX_RNG, num))
    {
        drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    }
    return count;
}

static DEVICE_ATTR(rng_clk_freq, S_IRUSR | S_IWUSR, aesdma_rng_clk_freq_show, aesdma_rng_clk_freq_store);

static ssize_t aesdma_log_level_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "log_level : %d\n", drv_aesdma_get_log_level());
}

static ssize_t aesdma_log_level_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    unsigned int num = 0;
    sscanf(buf, "%u", &num);
    if (drv_aesdma_set_log_level(num))
    {
        drv_aesdma_log_error("[%s] FAIL,(%s:%d)\r\n", __FUNCTION__, __FILE__, __LINE__);
    }
    return count;
}

static DEVICE_ATTR(log_level, S_IRUSR | S_IWUSR, aesdma_log_level_show, aesdma_log_level_store);

static ssize_t aesdma_count_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    str += sprintf(str, "skcipher_count : %lld\n", drv_aesdma_get_skcipher_count());
    str += sprintf(str, "hash_count : %lld\n", drv_aesdma_get_hash_count());
    str += sprintf(str, "akcipher_count : %lld\n", drv_aesdma_get_akcipher_count());
    str += sprintf(str, "rng_count : %lld\n", drv_aesdma_get_rng_count());
    return str - buf;
}

static DEVICE_ATTR(count, S_IRUSR | S_IWUSR, aesdma_count_show, NULL);

static ssize_t aesdma_all_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;

    str += sprintf(str, "============================= AESDMA IP ATTR ===============================\n");
#ifdef SUPPORT_DRV_AESDMA_RNG_INIT
    str += sprintf(str, "rng_init : %s\n", drv_aesdma_get_rng_init() ? "ENABLE" : "DISABLE");
#endif
#ifdef SUPPORT_DRV_AESDMA_SCA
    str += sprintf(str, "sca : %s\n", drv_aesdma_get_sca() ? "ENABLE" : "DISABLE");
#endif
#ifdef SUPPORT_DRV_AESDMA_MCG
    str += sprintf(str, "mcg : %s\n", drv_aesdma_get_mcg() ? "ENABLE" : "DISABLE");
#endif
#ifdef SUPPORT_DRV_AESDMA_PA
    str += sprintf(str, "pa : %s\n", drv_aesdma_get_pa() ? "ENABLE" : "DISABLE");
#endif
    str += sprintf(str, "============================= AESDMA IRQS ==================================\n");
    str += sprintf(str, "aesdma_irqs_num : %d\n", drv_aesdma_get_irqs_num());
    str += sprintf(str, "wadr_err_irq state : %s,interrupt number : %u\n",
                   drv_aesdma_get_irq_state_index(HAL_AESDMA_IRQ_INDEX_WADR_ERR) ? "ENABLE" : "DISABLE",
                   drv_aesdma_get_irq_index(HAL_AESDMA_IRQ_INDEX_WADR_ERR));
    str += sprintf(str, "ps_irq       state : %s,interrupt number : %u\n",
                   drv_aesdma_get_irq_state_index(HAL_AESDMA_IRQ_INDEX_PS) ? "ENABLE" : "DISABLE",
                   drv_aesdma_get_irq_index(HAL_AESDMA_IRQ_INDEX_PS));
    str += sprintf(str, "============================= AESDMA CLKS ==================================\n");
    str += sprintf(str, "aesdma_clks_num : %d\n", drv_aesdma_get_clks_num());
    str += sprintf(str, "aesdma_clk   state : %s,freq : %lu\n",
                   drv_aesdma_get_clk_state_index(HAL_AESDMA_CLK_INDEX_AESDMA) ? "ENABLE" : "DISABLE",
                   drv_aesdma_get_clk_freq_index(HAL_AESDMA_CLK_INDEX_AESDMA));
    str += sprintf(str, "rng_clk      state : %s,freq : %lu\n",
                   drv_aesdma_get_clk_state_index(HAL_AESDMA_CLK_INDEX_RNG) ? "ENABLE" : "DISABLE",
                   drv_aesdma_get_clk_freq_index(HAL_AESDMA_CLK_INDEX_RNG));
    str += sprintf(str, "============================= CALCULATE COUNT ===============================\n");
    str += sprintf(str, "skcipher_count : %lld\n", drv_aesdma_get_skcipher_count());
    str += sprintf(str, "hash_count : %lld\n", drv_aesdma_get_hash_count());
    str += sprintf(str, "akcipher_count : %lld\n", drv_aesdma_get_akcipher_count());
    str += sprintf(str, "rng_count : %lld\n", drv_aesdma_get_rng_count());
    str += sprintf(str, "============================= OTHER ========================================\n");
    str += sprintf(str, "log_level : %d\n", drv_aesdma_get_log_level());

    return str - buf;
}

static DEVICE_ATTR(all, S_IRUSR | S_IWUSR, aesdma_all_show, NULL);

static struct attribute *drv_aesdma_attr[] = {
#ifdef SUPPORT_DRV_AESDMA_RNG_INIT
    &dev_attr_rng.attr,
#endif
#ifdef SUPPORT_DRV_AESDMA_SCA
    &dev_attr_sca.attr,
#endif
#ifdef SUPPORT_DRV_AESDMA_MCG
    &dev_attr_mcg.attr,
#endif
#ifdef SUPPORT_DRV_AESDMA_PA
    &dev_attr_pa.attr,
#endif
    &dev_attr_wadr_err_irq_state.attr,
    &dev_attr_ps_irq_state.attr,
    &dev_attr_aesdma_clk_state.attr,
    &dev_attr_aesdma_clk_freq.attr,
    &dev_attr_rng_clk_state.attr,
    &dev_attr_rng_clk_freq.attr,
    &dev_attr_log_level.attr,
    &dev_attr_count.attr,
    &dev_attr_all.attr,
    NULL,
};

struct attribute_group drv_aesdma_debug_attr_grp = {
    .attrs = drv_aesdma_attr,
};