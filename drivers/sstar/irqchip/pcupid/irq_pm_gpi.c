/*
 * irq_pm_gpi.c - Sigmastar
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

#define PM_GPIO_FIQ_MASK         BIT4
#define PM_GPIO_FIQ_FORCE        BIT5
#define PM_GPIO_FIQ_CLEAR        BIT6
#define PM_GPIO_FIQ_POLARITY     BIT7
#define PM_GPIO_FIQ_FINAL_STATUS BIT8

struct sstar_pm_gpi_intc_priv
{
    u16                fiq_flags[PM_GPI_FIQ_NR];
    u32                parent_gpi_hwirq;
    struct irq_domain *domain;
};

static struct sstar_pm_gpi_intc_priv sstar_pm_gpi_intc_priv_data;
static DEFINE_SPINLOCK(sstar_pm_gpi_intc_lock);

static void sstar_pm_gpi_intc_ack(struct irq_data *data)
{
    u16 sstar_gpi_fiq;

    sstar_gpi_fiq = data->hwirq;

    if (sstar_gpi_fiq < PM_GPI_FIQ_END)
    {
        SETREG16_BIT_OP(BASE_REG_PM_GPIO_PA + ((sstar_gpi_fiq - PM_GPI_FIQ_START) << 2), PM_GPIO_FIQ_CLEAR);
        INREG16(BASE_REG_MAILBOX_PA); // read a register to ensure the previous write command was compeleted
    }
    else
    {
        pr_err("[%s] Unknown hwirq %lu\n", __FUNCTION__, data->hwirq);
        return;
    }
}

static void sstar_pm_gpi_intc_eoi(struct irq_data *data)
{
    u16 sstar_gpi_fiq;

    sstar_gpi_fiq = data->hwirq;

    if (sstar_gpi_fiq < PM_GPI_FIQ_END)
    {
        SETREG16_BIT_OP(BASE_REG_PM_GPIO_PA + ((sstar_gpi_fiq - PM_GPI_FIQ_START) << 2), PM_GPIO_FIQ_CLEAR);
        INREG16(BASE_REG_MAILBOX_PA); // read a register to ensure the previous write command was compeleted
    }
    else
    {
        pr_err("[%s] Unknown hwirq %lu\n", __FUNCTION__, data->hwirq);
        return;
    }

    irq_chip_eoi_parent(data);
}

static void sstar_pm_gpi_intc_mask(struct irq_data *data)
{
    u16 sstar_gpi_fiq;

    sstar_gpi_fiq = data->hwirq;

    if (sstar_gpi_fiq < PM_GPI_FIQ_END)
    {
        SETREG16_BIT_OP(BASE_REG_PM_GPIO_PA + ((sstar_gpi_fiq - PM_GPI_FIQ_START) << 2), PM_GPIO_FIQ_MASK);
        INREG16(BASE_REG_MAILBOX_PA); // read a register to ensure the previous write command was compeleted
    }
    else
    {
        pr_err("[%s] Unknown hwirq %lu\n", __FUNCTION__, data->hwirq);
        return;
    }
}

static void sstar_pm_gpi_intc_unmask(struct irq_data *data)
{
    u16 sstar_gpi_fiq;

    sstar_gpi_fiq = data->hwirq;

    sstar_pm_gpi_intc_ack(data);

    if (sstar_gpi_fiq < PM_GPI_FIQ_END)
    {
        CLRREG16_BIT_OP(BASE_REG_PM_GPIO_PA + ((sstar_gpi_fiq - PM_GPI_FIQ_START) << 2), PM_GPIO_FIQ_MASK);
        INREG16(BASE_REG_MAILBOX_PA); // read a register to ensure the previous write command was compeleted
    }
    else
    {
        pr_err("[%s] Unknown hwirq %lu\n", __FUNCTION__, data->hwirq);
        return;
    }

    irq_chip_unmask_parent(data);
}

static int sstar_pm_gpi_intc_set_type(struct irq_data *data, unsigned int type)
{
    u16 sstar_gpi_fiq;

    sstar_gpi_fiq = data->hwirq;

    if (sstar_gpi_fiq < PM_GPI_FIQ_END)
    {
        switch (type)
        {
            case IRQ_TYPE_EDGE_FALLING:
                SETREG16_BIT_OP(BASE_REG_PM_GPIO_PA + ((sstar_gpi_fiq - PM_GPI_FIQ_START) << 2), PM_GPIO_FIQ_POLARITY);
                CLRREG16_BIT_OP((BASE_REG_PM_GPIO_PA + REG_ID_74 + ((sstar_gpi_fiq - PM_GPI_FIQ_START) / 16) * 4),
                                (1 << ((sstar_gpi_fiq - PM_GPI_FIQ_START) % 16)));
                CLRREG16_BIT_OP((BASE_REG_PM_GPIO_PA + REG_ID_70 + ((sstar_gpi_fiq - PM_GPI_FIQ_START) / 16) * 4),
                                (1 << ((sstar_gpi_fiq - PM_GPI_FIQ_START) % 16)));
                break;
            case IRQ_TYPE_EDGE_RISING:
                CLRREG16_BIT_OP(BASE_REG_PM_GPIO_PA + ((sstar_gpi_fiq - PM_GPI_FIQ_START) << 2), PM_GPIO_FIQ_POLARITY);
                CLRREG16_BIT_OP((BASE_REG_PM_GPIO_PA + REG_ID_74 + ((sstar_gpi_fiq - PM_GPI_FIQ_START) / 16) * 4),
                                (1 << ((sstar_gpi_fiq - PM_GPI_FIQ_START) % 16)));
                CLRREG16_BIT_OP((BASE_REG_PM_GPIO_PA + REG_ID_70 + ((sstar_gpi_fiq - PM_GPI_FIQ_START) / 16) * 4),
                                (1 << ((sstar_gpi_fiq - PM_GPI_FIQ_START) % 16)));
                break;
            case IRQ_TYPE_EDGE_BOTH:
                SETREG16_BIT_OP((BASE_REG_PM_GPIO_PA + REG_ID_74 + ((sstar_gpi_fiq - PM_GPI_FIQ_START) / 16) * 4),
                                (1 << ((sstar_gpi_fiq - PM_GPI_FIQ_START) % 16)));
                CLRREG16_BIT_OP((BASE_REG_PM_GPIO_PA + REG_ID_70 + ((sstar_gpi_fiq - PM_GPI_FIQ_START) / 16) * 4),
                                (1 << ((sstar_gpi_fiq - PM_GPI_FIQ_START) % 16)));
                break;
            case IRQ_TYPE_LEVEL_LOW:
                SETREG16_BIT_OP(BASE_REG_PM_GPIO_PA + ((sstar_gpi_fiq - PM_GPI_FIQ_START) << 2), PM_GPIO_FIQ_POLARITY);
                SETREG16_BIT_OP((BASE_REG_PM_GPIO_PA + REG_ID_70 + ((sstar_gpi_fiq - PM_GPI_FIQ_START) / 16) * 4),
                                (1 << ((sstar_gpi_fiq - PM_GPI_FIQ_START) % 16)));
                break;
            case IRQ_TYPE_LEVEL_HIGH:
                CLRREG16_BIT_OP(BASE_REG_PM_GPIO_PA + ((sstar_gpi_fiq - PM_GPI_FIQ_START) << 2), PM_GPIO_FIQ_POLARITY);
                SETREG16_BIT_OP((BASE_REG_PM_GPIO_PA + REG_ID_70 + ((sstar_gpi_fiq - PM_GPI_FIQ_START) / 16) * 4),
                                (1 << ((sstar_gpi_fiq - PM_GPI_FIQ_START) % 16)));
                break;
            default:
                return -EINVAL;
        }
    }
    else
    {
        pr_err("[%s] Unknown hwirq %lu\n", __FUNCTION__, data->hwirq);
        return -EINVAL;
    }

    return 0;
}

static int sstar_pm_gpi_intc_irq_set_wake(struct irq_data *data, unsigned int enable)
{
    u16 sstar_gpi_fiq;

    sstar_gpi_fiq = data->hwirq;
    pr_err("[%s] hw:%d enable? %d \n", __FUNCTION__, sstar_gpi_fiq, enable);

    if (enable)
    {
        sstar_pm_gpi_intc_unmask(data);
    }
    else
    {
        sstar_pm_gpi_intc_mask(data);
    }

    return 0;
}

struct irq_chip sstar_pm_gpi_intc_chip = {
    .name         = "SSTAR_PM_GPI_INTC",
    .irq_ack      = sstar_pm_gpi_intc_ack,
    .irq_eoi      = sstar_pm_gpi_intc_eoi,
    .irq_mask     = sstar_pm_gpi_intc_mask,
    .irq_unmask   = sstar_pm_gpi_intc_unmask,
    .irq_set_type = sstar_pm_gpi_intc_set_type,
    .irq_set_wake = sstar_pm_gpi_intc_irq_set_wake,
};

static void sstar_pm_gpi_intc_handle_irq(struct irq_desc *desc)
{
    unsigned int     i;
    unsigned int     cascade_irq = 0xFFFFFFFF;
    unsigned int     virq        = desc->irq_data.irq;
    unsigned int     final_status;
    struct irq_data *data        = NULL;
    struct irq_data *parent_data = NULL;

    data        = irq_domain_get_irq_data(sstar_pm_gpi_intc_priv_data.domain, virq);
    parent_data = data->parent_data;

    spin_lock(&sstar_pm_gpi_intc_lock);
    for (i = PM_GPI_FIQ_START; i < PM_GPI_FIQ_END; i++)
    {
        final_status = INREG16(BASE_REG_PM_GPIO_PA + (i << 2));
        if (final_status & PM_GPIO_FIQ_FINAL_STATUS)
        {
            cascade_irq = i;
            break;
        }
    }
    spin_unlock(&sstar_pm_gpi_intc_lock);

    if (0xFFFFFFFF == cascade_irq)
    {
        pr_err("[%s:%d] error final_status:%d 0x%04X virq:%d\n", __FUNCTION__, __LINE__, cascade_irq, final_status,
               virq);
        panic("[%s:%d] invalid cascade_irq:%d\n", __FUNCTION__, __LINE__, cascade_irq);
    }

    virq = irq_find_mapping(sstar_pm_gpi_intc_priv_data.domain, cascade_irq);
    if (!virq)
        panic("[%s:%d] irq_find_mapping fail!!! cascade_irq:%d\n", __FUNCTION__, __LINE__, cascade_irq);

    pr_debug("[%s:%d] final_status:%d 0x%04X virq:%d\n", __FUNCTION__, __LINE__, cascade_irq, final_status, virq);

    handle_fasteoi_irq(irq_to_desc(virq));
}

static int sstar_pm_gpi_intc_domain_translate(struct irq_domain *domain, struct irq_fwspec *fwspec,
                                              unsigned long *hwirq, unsigned int *type)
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

static int sstar_pm_gpi_intc_domain_alloc(struct irq_domain *domain, unsigned int virq, unsigned int nr_irqs,
                                          void *data)
{
    unsigned int       i;
    int                ret = 0;
    irq_hw_number_t    hwirq;
    struct irq_fwspec *fwspec = data;
    struct irq_fwspec  parent_fwspec;

    if (fwspec->param_count != 1)
        return -EINVAL;

    parent_fwspec             = *fwspec;
    parent_fwspec.fwnode      = domain->parent->fwnode;
    parent_fwspec.param_count = 3;
    parent_fwspec.param[0]    = GIC_SPI;
    parent_fwspec.param[1]    = sstar_pm_gpi_intc_priv_data.parent_gpi_hwirq;
    parent_fwspec.param[2]    = IRQ_TYPE_EDGE_BOTH;

    ret = irq_domain_alloc_irqs_parent(domain, virq, nr_irqs, &parent_fwspec);

    if (ret)
    {
        pr_err("[%s:%d] irq_domain_alloc_irqs_parent fail:%d\n", __FUNCTION__, __LINE__, ret);
        return ret;
    }

    hwirq = fwspec->param[0];

    for (i = 0; i < nr_irqs; i++)
    {
        irq_domain_set_info(domain, virq + i, hwirq + i, &sstar_pm_gpi_intc_chip, NULL, sstar_pm_gpi_intc_handle_irq,
                            NULL, NULL);
        pr_debug("[%s] hw:%d -> v:%d\n", __FUNCTION__, (unsigned int)hwirq + i, virq + i);
    }

    return 0;
}

static void sstar_pm_gpi_intc_domain_free(struct irq_domain *domain, unsigned int virq, unsigned int nr_irqs)
{
    unsigned int i;

    for (i = 0; i < nr_irqs; i++)
    {
        struct irq_data *data = irq_domain_get_irq_data(domain, virq + i);
        irq_domain_reset_irq_data(data);
    }
}

struct irq_domain_ops sstar_pm_gpi_intc_domain_ops = {
    .translate = sstar_pm_gpi_intc_domain_translate,
    .alloc     = sstar_pm_gpi_intc_domain_alloc,
    .free      = sstar_pm_gpi_intc_domain_free,
};

#ifdef CONFIG_PM_SLEEP
static int sstar_pm_gpi_intc_suspend(void)
{
    unsigned int i;

    for (i = 0; i < PM_GPI_FIQ_NR; i++)
    {
        sstar_pm_gpi_intc_priv_data.fiq_flags[i] = INREG16(BASE_REG_PM_GPIO_PA + (i << 2));
        sstar_pm_gpi_intc_priv_data.fiq_flags[i] |=
            PM_GPIO_FIQ_MASK; // always set mask here, unmask will be set by irq/pm.c
    }

    pr_debug("sstar_pm_gpi_intc_suspend\n\n");

    return 0;
}

static void sstar_pm_gpi_intc_resume(void)
{
    unsigned int i;

    for (i = 0; i < PM_GPI_FIQ_NR; i++)
    {
        OUTREG16(BASE_REG_PM_GPIO_PA + (i << 2), sstar_pm_gpi_intc_priv_data.fiq_flags[i]);
    }

    pr_debug("sstar_pm_gpi_intc_resume\n\n");
}

struct syscore_ops sstar_pm_gpi_intc_syscore_ops = {
    .suspend = sstar_pm_gpi_intc_suspend,
    .resume  = sstar_pm_gpi_intc_resume,
};
#endif

static int __init sstar_pm_gpi_intc_init(struct device_node *np, struct device_node *interrupt_parent)
{
    struct irq_domain *    parent_domain;
    struct of_phandle_args oirq;

    if (!interrupt_parent)
    {
        pr_err("%s: %s no parent\n", __FUNCTION__, np->name);
        return -ENODEV;
    }

    pr_err("%s: np->name=%s, parent=%s\n", __FUNCTION__, np->name, interrupt_parent->name);

    parent_domain = irq_find_host(interrupt_parent);
    if (!parent_domain)
    {
        pr_err("%s: %s unable to obtain parent domain\n", __FUNCTION__, np->name);
        return -ENXIO;
    }

    sstar_pm_gpi_intc_priv_data.domain =
        irq_domain_add_hierarchy(parent_domain, 0, PM_GPI_FIQ_NR, np, &sstar_pm_gpi_intc_domain_ops, NULL);

    if (!sstar_pm_gpi_intc_priv_data.domain)
    {
        pr_err("%s: %s allocate domain fail\n", __FUNCTION__, np->name);
        return -ENOMEM;
    }

    if (of_irq_parse_one(np, 0, &oirq))
    {
        pr_err("%s: %s of_irq_parse_one fail\n", __FUNCTION__, np->name);
        return -EINVAL;
    }
    sstar_pm_gpi_intc_priv_data.parent_gpi_hwirq = oirq.args[1];

#ifdef CONFIG_PM_SLEEP
    register_syscore_ops(&sstar_pm_gpi_intc_syscore_ops);
#endif

    return 0;
}

IRQCHIP_DECLARE(sstar_pm_gpi_intc, "sstar,pm-gpi-intc", sstar_pm_gpi_intc_init);
