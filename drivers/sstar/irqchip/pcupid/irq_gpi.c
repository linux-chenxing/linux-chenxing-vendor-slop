/*
 * irq_gpi.c - Sigmastar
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
#include <linux/init.h>
#include <linux/io.h>
#include <linux/irqchip/chained_irq.h>
#include <linux/irqdomain.h>
#include <linux/of.h>
#include <linux/syscore_ops.h>
#include <linux/delay.h>
#ifndef CONFIG_ARM64
#include <asm/mach/irq.h>
#endif
#include <linux/irqchip/arm-gic.h>
#include <linux/irqchip.h>
#include <linux/irqdesc.h>
#include <dt-bindings/interrupt-controller/arm-gic.h>
#include <linux/of.h>
#include <linux/of_irq.h>
#include <linux/interrupt.h>

#include "gpi-irqs.h"
#include "registers.h"
#include "ms_platform.h"
#include "ms_types.h"
#include "gpio.h"

#define CASCADE_NO_IRQ (0xFFFFFFFF)

/*
 * Because GPI_FIQ_NR and GPI_GPIC_NR may be not an integer multiple of 16,
 * we need use (GPI_FIQ_NR + 15) >> 4 and (GPI_GPIC_NR + 15) >> 4 to make
 * sure that there are enough space to store the information of GPI_FIQ and
 * GPI_GPIC.
 */
struct sstar_gpi_intc_priv
{
    u16                gpi_mask[(GPI_FIQ_NR + 15) >> 4];
    u16                gpi_polarity[(GPI_FIQ_NR + 15) >> 4];
    u16                gpi_edge[(GPI_FIQ_NR + 15) >> 4];
    u16                gpic_mask[(GPI_GPIC_NR + 15) >> 4];
    u16                gpic_polarity[(GPI_GPIC_NR + 15) >> 4];
    u32                parent_gpi_hwirq;
    u32                parent_gpi_virq;
    struct irq_domain *domain;
#ifdef CONFIG_SSTAR_RISCV
    unsigned long *bitmap;
    spinlock_t     bitmap_lock;
#endif
};

static struct sstar_gpi_intc_priv sstar_gpi_intc_priv_data;
static DEFINE_SPINLOCK(sstar_gpi_intc_lock);

#ifdef CONFIG_SSTAR_RISCV
#define HWSEMAPH_TIMEOUT (1 * 1000 * 1000) // microsecond

// FIXME: using hardcoded reg_sema_0
static inline int sstar_gpi_hwsemaph_lock(void)
{
    int timeout = HWSEMAPH_TIMEOUT;
    int ret     = 0;

    while (1)
    {
        OUTREG16(GET_REG_ADDR(BASE_REG_SEMAPH_PA, 0x0), 0x1);
        if (INREG16(GET_REG_ADDR(BASE_REG_SEMAPH_PA, 0x0)) == 0x1)
            break;

        if (timeout <= 0)
        {
            ret = -1;
            break;
        }

        udelay(1000);
        timeout -= 1000;
    }

    return ret;
}

static inline void sstar_gpi_hwsemaph_unlock(void)
{
    OUTREG16(GET_REG_ADDR(BASE_REG_SEMAPH_PA, 0x0), 0x0);
}

static inline int sstar_gpi_intc_test_bitmap(irq_hw_number_t hwirq)
{
    unsigned long flags;
    int           ret;

    spin_lock_irqsave(&sstar_gpi_intc_priv_data.bitmap_lock, flags);
    ret = test_bit(hwirq, sstar_gpi_intc_priv_data.bitmap);
    spin_unlock_irqrestore(&sstar_gpi_intc_priv_data.bitmap_lock, flags);

    return ret;
}

static inline void sstar_gpi_intc_set_bitmap(irq_hw_number_t hwirq, unsigned n)
{
    unsigned long flags;

    spin_lock_irqsave(&sstar_gpi_intc_priv_data.bitmap_lock, flags);
    bitmap_set(sstar_gpi_intc_priv_data.bitmap, hwirq, n);
    spin_unlock_irqrestore(&sstar_gpi_intc_priv_data.bitmap_lock, flags);
}

static inline void sstar_gpi_intc_clr_bitmap(irq_hw_number_t hwirq, unsigned n)
{
    unsigned long flags;

    spin_lock_irqsave(&sstar_gpi_intc_priv_data.bitmap_lock, flags);
    bitmap_clear(sstar_gpi_intc_priv_data.bitmap, hwirq, n);
    spin_unlock_irqrestore(&sstar_gpi_intc_priv_data.bitmap_lock, flags);
}

void sstar_gpi_intc_mask_arm(void)
{
    unsigned long   flags;
    irq_hw_number_t hwirq;

    spin_lock_irqsave(&sstar_gpi_intc_priv_data.bitmap_lock, flags);
    for (hwirq = GPI_FIQ_START; hwirq < GPI_FIQ_END; hwirq++)
    {
        if (test_bit(hwirq, sstar_gpi_intc_priv_data.bitmap))
        {
            SETREG16_BIT_OP((BASE_REG_GPI_INT_PA + REG_ID_00 + (hwirq / 16) * 4), (1 << (hwirq % 16)));
            INREG16(BASE_REG_MAILBOX_PA); // read a register to ensure the previous write command was compeleted
        }
    }
    spin_unlock_irqrestore(&sstar_gpi_intc_priv_data.bitmap_lock, flags);
}

void sstar_gpi_intc_mask_riscv(void)
{
    unsigned long   flags;
    irq_hw_number_t hwirq;

    spin_lock_irqsave(&sstar_gpi_intc_priv_data.bitmap_lock, flags);
    for (hwirq = GPI_FIQ_START; hwirq < GPI_FIQ_END; hwirq++)
    {
        if (!test_bit(hwirq, sstar_gpi_intc_priv_data.bitmap))
        {
            SETREG16_BIT_OP((BASE_REG_GPI_INT_PA + REG_ID_00 + (hwirq / 16) * 4), (1 << (hwirq % 16)));
            INREG16(BASE_REG_MAILBOX_PA); // read a register to ensure the previous write command was compeleted
        }
    }
    spin_unlock_irqrestore(&sstar_gpi_intc_priv_data.bitmap_lock, flags);
}
#else
static inline int sstar_gpi_hwsemaph_lock(void)
{
    return 0;
}
static inline void sstar_gpi_hwsemaph_unlock(void) {}
static inline int  sstar_gpi_intc_test_bitmap(irq_hw_number_t hwirq)
{
    return 1;
}
static inline void sstar_gpi_intc_set_bitmap(irq_hw_number_t hwirq, unsigned n) {}
static inline void sstar_gpi_intc_clr_bitmap(irq_hw_number_t hwirq, unsigned n) {}

inline void sstar_gpi_intc_mask_arm(void) {}
inline void sstar_gpi_intc_mask_riscv(void) {}
#endif

static void sstar_gpi_intc_ack(struct irq_data *data)
{
    u16 sstar_gpi_fiq;

    sstar_gpi_fiq = data->hwirq;

    pr_debug("[%s] hw:%d\n", __FUNCTION__, sstar_gpi_fiq);

    if (sstar_gpi_fiq >= 0 && sstar_gpi_fiq < GPI_GPIC_END)
    {
        if (sstar_gpi_fiq < GPI_FIQ_END)
        {
            SETREG16_BIT_OP((BASE_REG_GPI_INT_PA + REG_ID_20 + (sstar_gpi_fiq / 16) * 4), (1 << (sstar_gpi_fiq % 16)));
            INREG16(BASE_REG_MAILBOX_PA); // read a register to ensure the previous write command was compeleted
        }
        else
        {
            SETREG16_BIT_OP((BASE_REG_GPI_INT2_PA + REG_ID_7A + ((sstar_gpi_fiq - GPI_GPIC_START) / 16) * 4),
                            (1 << ((sstar_gpi_fiq - GPI_GPIC_START) % 16)));
            INREG16(BASE_REG_MAILBOX_PA); // read a register to ensure the previous write command was compeleted
        }
    }
    else
    {
        pr_err("[%s] Unknown hwirq %lu\n", __FUNCTION__, data->hwirq);
        return;
    }
}

static void sstar_gpi_intc_eoi(struct irq_data *data)
{
    u16 sstar_gpi_fiq;

    sstar_gpi_fiq = data->hwirq;

    pr_debug("[%s] hw:%d\n", __FUNCTION__, sstar_gpi_fiq);

    if (sstar_gpi_fiq >= 0 && sstar_gpi_fiq < GPI_GPIC_END)
    {
        if (sstar_gpi_fiq < GPI_FIQ_END)
        {
            SETREG16_BIT_OP((BASE_REG_GPI_INT_PA + REG_ID_20 + (sstar_gpi_fiq / 16) * 4), (1 << (sstar_gpi_fiq % 16)));
            INREG16(BASE_REG_MAILBOX_PA); // read a register to ensure the previous write command was compeleted
        }
        else
        {
            SETREG16_BIT_OP((BASE_REG_GPI_INT2_PA + REG_ID_7A + ((sstar_gpi_fiq - GPI_GPIC_START) / 16) * 4),
                            (1 << ((sstar_gpi_fiq - GPI_GPIC_START) % 16)));
            INREG16(BASE_REG_MAILBOX_PA); // read a register to ensure the previous write command was compeleted
        }
    }
    else
    {
        pr_err("[%s] Unknown hwirq %lu\n", __FUNCTION__, data->hwirq);
        return;
    }
}

static void sstar_gpi_intc_mask(struct irq_data *data)
{
    u16 sstar_gpi_fiq;
    int ret;

    sstar_gpi_fiq = data->hwirq;

    pr_debug("[%s] hw:%d \n", __FUNCTION__, sstar_gpi_fiq);

    ret = sstar_gpi_hwsemaph_lock();
    if (ret < 0)
        panic("[%s] error %d \n", __FUNCTION__, ret);

    if (sstar_gpi_fiq >= 0 && sstar_gpi_fiq < GPI_GPIC_END)
    {
        if (sstar_gpi_fiq < GPI_FIQ_END)
        {
            SETREG16_BIT_OP((BASE_REG_GPI_INT_PA + REG_ID_00 + (sstar_gpi_fiq / 16) * 4), (1 << (sstar_gpi_fiq % 16)));
            INREG16(BASE_REG_MAILBOX_PA); // read a register to ensure the previous write command was compeleted
        }
        else
        {
            SETREG16_BIT_OP((BASE_REG_GPI_INT2_PA + REG_ID_78 + ((sstar_gpi_fiq - GPI_GPIC_START) / 16) * 4),
                            (1 << ((sstar_gpi_fiq - GPI_GPIC_START) % 16)));
            INREG16(BASE_REG_MAILBOX_PA); // read a register to ensure the previous write command was compeleted
        }
    }
    else
    {
        sstar_gpi_hwsemaph_unlock();
        pr_err("[%s] Unknown hwirq %lu\n", __FUNCTION__, data->hwirq);
        return;
    }
    sstar_gpi_hwsemaph_unlock();
}

static void sstar_gpi_intc_unmask(struct irq_data *data)
{
    u16 sstar_gpi_fiq;
    int ret;

    sstar_gpi_fiq = data->hwirq;

    pr_debug("[%s] hw:%d \n", __FUNCTION__, sstar_gpi_fiq);

    ret = sstar_gpi_hwsemaph_lock();
    if (ret < 0)
        panic("[%s] error %d \n", __FUNCTION__, ret);

    sstar_gpi_intc_ack(data);

    if (sstar_gpi_fiq >= 0 && sstar_gpi_fiq < GPI_GPIC_END)
    {
        if (sstar_gpi_fiq < GPI_FIQ_END)
        {
            CLRREG16_BIT_OP((BASE_REG_GPI_INT_PA + REG_ID_00 + (sstar_gpi_fiq / 16) * 4), (1 << (sstar_gpi_fiq % 16)));
            INREG16(BASE_REG_MAILBOX_PA); // read a register to ensure the previous write command was compeleted
        }
        else
        {
            CLRREG16_BIT_OP((BASE_REG_GPI_INT2_PA + REG_ID_78 + ((sstar_gpi_fiq - GPI_GPIC_START) / 16) * 4),
                            (1 << ((sstar_gpi_fiq - GPI_GPIC_START) % 16)));
            INREG16(BASE_REG_MAILBOX_PA); // read a register to ensure the previous write command was compeleted
        }
    }
    else
    {
        sstar_gpi_hwsemaph_unlock();
        pr_err("[%s] Unknown hwirq %lu\n", __FUNCTION__, data->hwirq);
        return;
    }
    sstar_gpi_hwsemaph_unlock();
}

static int sstar_gpi_intc_set_type(struct irq_data *data, unsigned int type)
{
    u16 sstar_gpi_fiq;
    int ret;

    pr_debug("[%s:%d] type:0x%08x\n", __FUNCTION__, __LINE__, type);

    sstar_gpi_fiq = data->hwirq;

    ret = sstar_gpi_hwsemaph_lock();
    if (ret < 0)
        panic("[%s] error %d \n", __FUNCTION__, ret);

    if (sstar_gpi_fiq >= 0 && sstar_gpi_fiq < GPI_GPIC_END)
    {
        switch (type)
        {
            case IRQ_TYPE_EDGE_FALLING:
                if (sstar_gpi_fiq < GPI_FIQ_END)
                {
                    SETREG16_BIT_OP((BASE_REG_GPI_INT_PA + REG_ID_30 + (sstar_gpi_fiq / 16) * 4),
                                    (1 << (sstar_gpi_fiq % 16)));
                    CLRREG16_BIT_OP((BASE_REG_GPI_INT_PA + REG_ID_40 + (sstar_gpi_fiq / 16) * 4),
                                    (1 << (sstar_gpi_fiq % 16)));
                    CLRREG16_BIT_OP((BASE_REG_GPI_INT2_PA + REG_ID_20 + (sstar_gpi_fiq / 16) * 4),
                                    (1 << (sstar_gpi_fiq % 16)));
                }
                else
                {
                    SETREG16_BIT_OP((BASE_REG_GPI_INT2_PA + REG_ID_7B + ((sstar_gpi_fiq - GPI_GPIC_START) / 16) * 4),
                                    (1 << ((sstar_gpi_fiq - GPI_GPIC_START) % 16)));
                }
                break;
            case IRQ_TYPE_EDGE_RISING:
                if (sstar_gpi_fiq < GPI_FIQ_END)
                {
                    CLRREG16_BIT_OP((BASE_REG_GPI_INT_PA + REG_ID_30 + (sstar_gpi_fiq / 16) * 4),
                                    (1 << (sstar_gpi_fiq % 16)));
                    CLRREG16_BIT_OP((BASE_REG_GPI_INT_PA + REG_ID_40 + (sstar_gpi_fiq / 16) * 4),
                                    (1 << (sstar_gpi_fiq % 16)));
                    CLRREG16_BIT_OP((BASE_REG_GPI_INT2_PA + REG_ID_20 + (sstar_gpi_fiq / 16) * 4),
                                    (1 << (sstar_gpi_fiq % 16)));
                }
                else
                {
                    CLRREG16_BIT_OP((BASE_REG_GPI_INT2_PA + REG_ID_7B + ((sstar_gpi_fiq - GPI_GPIC_START) / 16) * 4),
                                    (1 << ((sstar_gpi_fiq - GPI_GPIC_START) % 16)));
                }
                break;
            case IRQ_TYPE_EDGE_BOTH:
                if (sstar_gpi_fiq < GPI_FIQ_END)
                {
                    SETREG16_BIT_OP((BASE_REG_GPI_INT_PA + REG_ID_40 + (sstar_gpi_fiq / 16) * 4),
                                    (1 << (sstar_gpi_fiq % 16)));
                    CLRREG16_BIT_OP((BASE_REG_GPI_INT2_PA + REG_ID_20 + (sstar_gpi_fiq / 16) * 4),
                                    (1 << (sstar_gpi_fiq % 16)));
                }
                else
                {
                    goto error;
                }
                break;
            case IRQ_TYPE_LEVEL_LOW:
                if (sstar_gpi_fiq < GPI_FIQ_END)
                {
                    SETREG16_BIT_OP((BASE_REG_GPI_INT_PA + REG_ID_30 + (sstar_gpi_fiq / 16) * 4),
                                    (1 << (sstar_gpi_fiq % 16)));
                    SETREG16_BIT_OP((BASE_REG_GPI_INT2_PA + REG_ID_20 + (sstar_gpi_fiq / 16) * 4),
                                    (1 << (sstar_gpi_fiq % 16)));
                }
                else
                {
                    goto error;
                }
                break;
            case IRQ_TYPE_LEVEL_HIGH:
                if (sstar_gpi_fiq < GPI_FIQ_END)
                {
                    CLRREG16_BIT_OP((BASE_REG_GPI_INT_PA + REG_ID_30 + (sstar_gpi_fiq / 16) * 4),
                                    (1 << (sstar_gpi_fiq % 16)));
                    SETREG16_BIT_OP((BASE_REG_GPI_INT2_PA + REG_ID_20 + (sstar_gpi_fiq / 16) * 4),
                                    (1 << (sstar_gpi_fiq % 16)));
                }
                else
                {
                    goto error;
                }
                break;
            default:
                goto error;
        }
    }
    else
    {
        pr_err("[%s] Unknown hwirq %lu\n", __FUNCTION__, data->hwirq);
        goto error;
    }

    sstar_gpi_hwsemaph_unlock();
    return 0;

error:
    sstar_gpi_hwsemaph_unlock();
    return -EINVAL;
}

/*
 * For Linux 5.10, GPI_INTC don't support hardware retrigger method. We need implement
 * the irq_retrigger interface and return failure to the caller to trigger software
 * retrigger method.
 */
static int sstar_gpi_intc_retrigger(struct irq_data *data)
{
    // for irq_retrigger, 0:fail, 1:success
    return 0;
}

static int sstar_gpi_intc_irq_set_wake(struct irq_data *data, unsigned int enable)
{
    u16 sstar_gpi_fiq;

    sstar_gpi_fiq = data->hwirq;
    pr_err("[%s] hw:%d enable? %d \n", __FUNCTION__, sstar_gpi_fiq, enable);

    if (enable)
    {
        sstar_gpi_intc_unmask(data);
    }
    else
    {
        sstar_gpi_intc_mask(data);
    }

    return 0;
}

struct irq_chip sstar_gpi_intc_chip = {
    .name          = "SSTAR_GPI_INTC",
    .irq_ack       = sstar_gpi_intc_ack,
    .irq_eoi       = sstar_gpi_intc_eoi,
    .irq_mask      = sstar_gpi_intc_mask,
    .irq_unmask    = sstar_gpi_intc_unmask,
    .irq_set_type  = sstar_gpi_intc_set_type,
    .irq_retrigger = sstar_gpi_intc_retrigger,
    .irq_set_wake  = sstar_gpi_intc_irq_set_wake,
};

static void sstar_gpi_intc_handle_irq(struct irq_desc *desc)
{
    unsigned int     i, j;
    unsigned int     cascade_irq = CASCADE_NO_IRQ;
    struct irq_chip *chip        = irq_desc_get_chip(desc);
    unsigned int     virq        = desc->irq_data.irq;
    unsigned int     final_status;

    spin_lock(&sstar_gpi_intc_lock);
    for (i = GPI_FIQ_START; i < GPI_FIQ_END; i += 16)
    {
        final_status = INREG16(BASE_REG_GPI_INT_PA + REG_ID_50 + (i / 16) * 4);
        if (final_status)
        {
            j = 0;
            while (!((final_status >> j) & 0x1))
            {
                j++;
            }
            j += i;

            if (sstar_gpi_intc_test_bitmap(j))
            {
                cascade_irq = j;
                spin_unlock(&sstar_gpi_intc_lock);
                goto handle_int;
            }
        }
    }

    final_status = INREG16(BASE_REG_GPI_INT2_PA + REG_ID_7C) & 0x3;
    if (final_status)
    {
        cascade_irq = 0;
        while (!((final_status >> cascade_irq) & 0x1))
        {
            cascade_irq++;
        }
        cascade_irq += GPI_GPIC_START;
        spin_unlock(&sstar_gpi_intc_lock);
        goto handle_int;
    }
    spin_unlock(&sstar_gpi_intc_lock);

    if (CASCADE_NO_IRQ == cascade_irq)
    {
#ifdef CONFIG_SSTAR_RISCV
        goto err;
#else
        pr_err("[%s:%d] error final_status:%d 0x%04X virq:%d\n", __FUNCTION__, __LINE__, cascade_irq, final_status,
               virq);
        dump_stack();
        goto err;
#endif
    }

handle_int:
    virq = irq_find_mapping(sstar_gpi_intc_priv_data.domain, cascade_irq);
    if (!virq)
    {
        pr_err("[%s] err %d cascade_irq:%d\n", __FUNCTION__, __LINE__, cascade_irq);
        dump_stack();
        goto err;
    }

    pr_debug("[%s:%d] final_status:%d 0x%04X virq:%d\n", __FUNCTION__, __LINE__, cascade_irq, final_status, virq);

    chained_irq_enter(chip, desc);
    generic_handle_irq(virq);
    chained_irq_exit(chip, desc);
    return;

err:
    chained_irq_enter(chip, desc);
    chained_irq_exit(chip, desc);
    return;
}

static int sstar_gpi_intc_domain_translate(struct irq_domain *domain, struct irq_fwspec *fwspec, unsigned long *hwirq,
                                           unsigned int *type)
{
    if (is_of_node(fwspec->fwnode))
    {
        if (fwspec->param_count != 1)
            return -EINVAL;

        *hwirq = fwspec->param[0];
        return 0;
    }

    return -EINVAL;
}

static int sstar_gpi_intc_domain_alloc(struct irq_domain *domain, unsigned int virq, unsigned int nr_irqs, void *data)
{
    unsigned int       i;
    irq_hw_number_t    hwirq;
    struct irq_fwspec *fwspec = data;

    if (fwspec->param_count != 1)
        return -EINVAL;

    hwirq = fwspec->param[0];

    sstar_gpi_intc_set_bitmap(hwirq, nr_irqs);
    for (i = 0; i < nr_irqs; i++)
    {
        irq_domain_set_info(domain, virq + i, hwirq + i, &sstar_gpi_intc_chip, NULL, handle_edge_irq, NULL, NULL);
        pr_debug("[%s] hw:%d -> v:%d\n", __FUNCTION__, (unsigned int)hwirq + i, virq + i);
        /*
         * GPIOs don't have an equivalent interrupt in the parent
         * controller (sstar_main_intc), so its interrupt hierarchy
         * stops at the gpi level
         */
        if (domain->parent)
            irq_domain_disconnect_hierarchy(domain->parent, virq + i);
    }

    return 0;
}

static void sstar_gpi_intc_domain_free(struct irq_domain *domain, unsigned int virq, unsigned int nr_irqs)
{
    unsigned int i;

    for (i = 0; i < nr_irqs; i++)
    {
        struct irq_data *data = irq_domain_get_irq_data(domain, virq + i);
        irq_domain_reset_irq_data(data);
        sstar_gpi_intc_clr_bitmap(data->hwirq, 1);
    }
}

struct irq_domain_ops sstar_gpi_intc_domain_ops = {
    .translate = sstar_gpi_intc_domain_translate,
    .alloc     = sstar_gpi_intc_domain_alloc,
    .free      = sstar_gpi_intc_domain_free,
};

#ifdef CONFIG_PM_SLEEP
static int sstar_gpi_intc_suspend(void)
{
    unsigned int i, num;

    num = (GPI_FIQ_NR + 15) >> 4;
    for (i = 0; i < num; i++)
    {
        sstar_gpi_intc_priv_data.gpi_mask[i]     = INREG16(BASE_REG_GPI_INT_PA + REG_ID_00 + (i << 2));
        sstar_gpi_intc_priv_data.gpi_polarity[i] = INREG16(BASE_REG_GPI_INT_PA + REG_ID_30 + (i << 2));
        sstar_gpi_intc_priv_data.gpi_edge[i]     = INREG16(BASE_REG_GPI_INT_PA + REG_ID_40 + (i << 2));
    }

    num = (GPI_GPIC_NR + 15) >> 4;
    for (i = 0; i < num; i++)
    {
        sstar_gpi_intc_priv_data.gpic_mask[i]     = INREG16(BASE_REG_GPI_INT2_PA + REG_ID_78 + (i << 2));
        sstar_gpi_intc_priv_data.gpic_polarity[i] = INREG16(BASE_REG_GPI_INT2_PA + REG_ID_7B + (i << 2));
    }

    pr_debug("sstar_gpi_intc_suspend\n\n");

    return 0;
}

static void sstar_gpi_intc_resume(void)
{
    unsigned int i, num;

    num = (GPI_FIQ_NR + 15) >> 4;
    for (i = 0; i < num; i++)
    {
        OUTREG16(BASE_REG_GPI_INT_PA + REG_ID_20 + (i << 2), 0xFFFF);
        OUTREG16(BASE_REG_GPI_INT_PA + REG_ID_00 + (i << 2), sstar_gpi_intc_priv_data.gpi_mask[i]);
        OUTREG16(BASE_REG_GPI_INT_PA + REG_ID_30 + (i << 2), sstar_gpi_intc_priv_data.gpi_polarity[i]);
        OUTREG16(BASE_REG_GPI_INT_PA + REG_ID_40 + (i << 2), sstar_gpi_intc_priv_data.gpi_edge[i]);
    }

    num = (GPI_GPIC_NR + 15) >> 4;
    for (i = 0; i < num; i++)
    {
        OUTREG16(BASE_REG_GPI_INT2_PA + REG_ID_7A + (i << 2), 0xFFFF);
        OUTREG16(BASE_REG_GPI_INT2_PA + REG_ID_78 + (i << 2), sstar_gpi_intc_priv_data.gpic_mask[i]);
        OUTREG16(BASE_REG_GPI_INT2_PA + REG_ID_7B + (i << 2), sstar_gpi_intc_priv_data.gpic_polarity[i]);
    }

    pr_debug("sstar_gpi_intc_resume\n\n");
}

struct syscore_ops sstar_gpi_intc_syscore_ops = {
    .suspend = sstar_gpi_intc_suspend,
    .resume  = sstar_gpi_intc_resume,
};
#endif

static int __init sstar_gpi_intc_init(struct device_node *np, struct device_node *interrupt_parent)
{
    int                    parent_gpi_virtirq = 0;
    struct irq_domain *    parent_domain;
    struct of_phandle_args irq_handle = {0};

    if (!interrupt_parent)
    {
        pr_err("%s: %s no parent\n", __FUNCTION__, np->name);
        return -ENODEV;
    }

    pr_err("%s: np->name=%s, parent=%s\n", __FUNCTION__, np->name, interrupt_parent->name);

#ifdef CONFIG_SSTAR_RISCV
    sstar_gpi_intc_priv_data.bitmap = kzalloc(BITS_TO_LONGS(GPIO_NR) * sizeof(long), GFP_KERNEL);
    if (!sstar_gpi_intc_priv_data.bitmap)
    {
        pr_err("%s: %s failed to allocate mem for bitmap\n", __FUNCTION__, np->name);
        return -ENOMEM;
    }
    spin_lock_init(&sstar_gpi_intc_priv_data.bitmap_lock);
#endif

    parent_domain = irq_find_host(interrupt_parent);
    if (!parent_domain)
    {
        pr_err("%s: %s unable to obtain parent domain\n", __FUNCTION__, np->name);
        return -ENXIO;
    }

    sstar_gpi_intc_priv_data.domain =
        irq_domain_add_hierarchy(parent_domain, 0, GPI_GPIC_END, np, &sstar_gpi_intc_domain_ops, NULL);

    if (!sstar_gpi_intc_priv_data.domain)
    {
        pr_err("%s: %s allocate domain fail\n", __FUNCTION__, np->name);
        return -ENOMEM;
    }

    if (of_irq_parse_one(np, 0, &irq_handle))
    {
        pr_err("%s: %s of_irq_parse_one fail\n", __func__, np->name);
        return -EINVAL;
    }
    sstar_gpi_intc_priv_data.parent_gpi_hwirq = irq_handle.args[1];

    parent_gpi_virtirq = irq_create_of_mapping(&irq_handle);

    if (!parent_gpi_virtirq)
    {
        pr_err("Get irq err from DTS\n");
        return -EPROBE_DEFER;
    }
    sstar_gpi_intc_priv_data.parent_gpi_virq = parent_gpi_virtirq;

    irq_set_chained_handler_and_data(parent_gpi_virtirq, sstar_gpi_intc_handle_irq, sstar_gpi_intc_priv_data.domain);

#ifdef CONFIG_PM_SLEEP
    register_syscore_ops(&sstar_gpi_intc_syscore_ops);
#endif

    return 0;
}

IRQCHIP_DECLARE(sstar_gpi_intc, "sstar,gpi-intc", sstar_gpi_intc_init);
