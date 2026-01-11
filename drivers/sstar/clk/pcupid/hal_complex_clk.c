/*
 * hal_complex_clk.c- Sigmastar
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
#include <linux/clkdev.h>
#include <linux/clk-provider.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/module.h>
#include <ms_platform.h>
#include <registers.h>
#include <reg_clks.h>
#include <hal_complex_clk.h>
#ifdef CONFIG_PM_SLEEP
#include <linux/syscore_ops.h>
#endif
#include <cpufreq_cfg.h>

#ifdef CONFIG_PM_SLEEP
static u8 _is_syscore_register = 0;

static LIST_HEAD(hal_pll_init_list);
#endif

static long hal_clk_cpuclk_round_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long *parent_rate)
{
    clk_dbg("hal_clk_cpuclk_round_rate = %lu\n", rate);

    if (sstar_cpufreq_cpupll_round(rate))
    {
        return -EINVAL;
    }

    if (rate < 200000000)
    {
        return 200000000;
    }
    else if (rate > 1800000000)
    {
        return 1800000000;
    }
    else
    {
        return rate;
    }
}

static unsigned long hal_clk_cpuclk_recalc_rate(struct clk_hw *clk_hw, unsigned long parent_rate)
{
    unsigned long rate;
    U32           lpf_value;
    U32           post_div;

    /*
     * get LPF high
     */
    lpf_value = INREG16(BASE_REG_CPUPLL_PA + REG_ID_52) + (INREG16(BASE_REG_CPUPLL_PA + REG_ID_53) << 16);
    post_div  = INREG16(BASE_REG_CPUPLL_PA + REG_ID_19) + 1;

    /*
     * special handling for 1st time aquire after system boot
     */
    if (lpf_value == 0)
    {
        lpf_value = (INREG8(BASE_REG_CPUPLL_PA + REG_ID_61) << 16) + INREG16(BASE_REG_CPUPLL_PA + REG_ID_60);
        clk_dbg("lpf_value = %u, post_div=%u\n", lpf_value, post_div);
    }

    /*
     * Calculate LPF value for DFS
     * LPF_value(5.19) = (432MHz / Ref_clk) * 2^19  =>  it's for post_div=2
     * Ref_clk = CPU_CLK * 2 / 32
     */
    rate = (div64_u64(432000000llu * 524288, lpf_value) * 2 / post_div * 32 / 2);
    rate = (rate / 100000000) * 100000000;

    clk_dbg("hal_clk_cpuclk_recalc_rate = %lu, prate=%lu\n", rate, parent_rate);

    return rate;
}

void hal_clk_cpu_dvfs(U32 target_lpf, U32 target_post_div)
{
    U32 current_post_div = 0;
    U32 temp_post_div    = 0;
    U32 current_lpf      = 0;

    current_post_div = INREGMSK16(BASE_REG_CPUPLL_PA + REG_ID_19, 0x000F) + 1;

    if (target_post_div > current_post_div)
    {
        temp_post_div = current_post_div;
        while (temp_post_div != target_post_div)
        {
            temp_post_div = temp_post_div << 1;
            OUTREGMSK16(BASE_REG_CPUPLL_PA + REG_ID_19, temp_post_div - 1, 0x000F);
        }
    }

    current_lpf = INREG16(BASE_REG_CPUPLL_PA + REG_ID_50) + (INREG16(BASE_REG_CPUPLL_PA + REG_ID_51) << 16);
    if (current_lpf == 0)
    {
        current_lpf = (INREG8(BASE_REG_CPUPLL_PA + REG_ID_61) << 16) + INREG16(BASE_REG_CPUPLL_PA + REG_ID_60);
        /*
         * store freq to LPF low
         */
        OUTREG16(BASE_REG_CPUPLL_PA + REG_ID_50, current_lpf & 0xFFFF);
        OUTREG16(BASE_REG_CPUPLL_PA + REG_ID_51, (current_lpf >> 16) & 0xFFFF);
    }

    /*
     * REG_ID_54: reg_lpf_enable = 0
     * REG_ID_57: reg_lpf_update_cnt = 32
     * REG_ID_52: set target freq to LPF high
     * REG_ID_53: set target freq to LPF high
     * REG_ID_58: switch to LPF control
     * REG_ID_59: from low to high
     * REG_ID_54: reg_lpf_enable = 1
     */
    OUTREG16(BASE_REG_CPUPLL_PA + REG_ID_54, 0x0000);
    OUTREG16(BASE_REG_CPUPLL_PA + REG_ID_57, 0x000F);
    OUTREG16(BASE_REG_CPUPLL_PA + REG_ID_52, target_lpf & 0xFFFF);
    OUTREG16(BASE_REG_CPUPLL_PA + REG_ID_53, (target_lpf >> 16) & 0xFFFF);
    OUTREG16(BASE_REG_CPUPLL_PA + REG_ID_58, 0x0001);
    SETREG16(BASE_REG_CPUPLL_PA + REG_ID_59, BIT12);
    OUTREG16(BASE_REG_CPUPLL_PA + REG_ID_54, 0x0001);

    /*
     * polling
     */
    while (!(INREG16(BASE_REG_CPUPLL_PA + REG_ID_5D) & BIT0))
        ;
    /*
     * store freq to LPF low
     */
    OUTREG16(BASE_REG_CPUPLL_PA + REG_ID_50, target_lpf & 0xFFFF);
    OUTREG16(BASE_REG_CPUPLL_PA + REG_ID_51, (target_lpf >> 16) & 0xFFFF);

    if (target_post_div < current_post_div)
    {
        temp_post_div = current_post_div;
        while (temp_post_div != target_post_div)
        {
            temp_post_div = temp_post_div >> 1;
            OUTREGMSK16(BASE_REG_CPUPLL_PA + REG_ID_19, temp_post_div - 1, 0x000F);
        }
    }
}

static int hal_clk_cpuclk_set_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long parent_rate)
{
    int ret = 0;

    unsigned int        lpf_value;
    unsigned int        post_div      = 2;
    static unsigned int last_post_div = 0;

    clk_dbg("hal_clk_cpuclk_set_rate = %lu\n", rate);

    /*
     * The default of post_div is 2, choose appropriate post_div by CPU clock.
     */
    if (rate >= 800000000)
        post_div = 2;
    else if (rate >= 400000000)
        post_div = 4;
    else if (rate >= 200000000)
        post_div = 8;
    else
        post_div = 16;

    /*
     * Calculate LPF value for DFS
     * LPF_value(5.19) = (432MHz / Ref_clk) * 2^19  =>  it's for post_div=2
     * Ref_clk = CPU_CLK * 2 / 32
     */
    lpf_value = (U32)(div64_u64(432000000llu * 524288, (rate * 2 / 32) * post_div / 2));

    if (post_div != last_post_div)
    {
        // switch cpu clock to mpll 216MHz
        OUTREG8(BASE_REG_CLKGEN_PA + REG_ID_21, 0x04);
        OUTREG16(BASE_REG_HEMCU_PA + REG_ID_68, 0x00);
        OUTREG16(BASE_REG_HEMCU_PA + REG_ID_7E, 0x01);
        OUTREG16(BASE_REG_HEMCU_PA + REG_ID_7D, 0x01);
        OUTREG16(BASE_REG_HEMCU_PA + REG_ID_7C, 0x00);
    }

    hal_clk_cpu_dvfs(lpf_value, post_div);

    if (post_div != last_post_div)
    {
        udelay(200);
        // switch cpu clock to cpupll
        OUTREG16(BASE_REG_HEMCU_PA + REG_ID_7C, 0x01);
        OUTREG8(BASE_REG_CLKGEN_PA + REG_ID_21, 0x01);
    }

    last_post_div = post_div;

    return ret;
}

int hal_clk_cpuclk_init(struct clk_hw *clk_hw)
{
    return 0;
}

void hal_clk_cpuclk_dvfs_disable(void)
{
    return;
}
EXPORT_SYMBOL(hal_clk_cpuclk_dvfs_disable);

struct clk_ops sstar_cpuclk_ops = {
    .round_rate  = hal_clk_cpuclk_round_rate,
    .recalc_rate = hal_clk_cpuclk_recalc_rate,
    .set_rate    = hal_clk_cpuclk_set_rate,
    .init        = hal_clk_cpuclk_init,
};

static int hal_clk_fuart_synth_init(struct clk_hw *hw)
{
    /*
     * disable reset
     */
    SETREG16(BASE_REG_CLKGEN_PA + REG_ID_34, BIT9);

    /*
     * set rate to 192M
     */
    OUTREG16(BASE_REG_CLKGEN_PA + REG_ID_35, 0x1200);

    return 0;
}

static int hal_clk_fuart_synth_out_enable(struct clk_hw *hw)
{
    SETREG16(BASE_REG_CLKGEN_PA + REG_ID_34, BIT8);
    return 0;
}

static void hal_clk_fuart_synth_out_disable(struct clk_hw *hw)
{
    CLRREG16(BASE_REG_CLKGEN_PA + REG_ID_34, BIT8);
}

static int hal_clk_fuart_synth_out_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_CLKGEN_PA + REG_ID_34) & (0x300)) == 0x0300);
}

static unsigned long hal_clk_fuart_synth_out_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    unsigned long rate;
    switch (parent_rate)
    {
        case 432000000:
            rate = 192000000;
            break;
        case 216000000:
            rate = 96000000;
            break;
        default:
            rate = 192000000;
    }
    return rate;
}

static long hal_clk_fuart_synth_out_round_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long *parent_rate)
{
    U16 i;
    for (i = 0; i < sizeof(fuart_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
    {
        if (rate <= fuart_synth_out_tbl[i].frequency)
        {
            return fuart_synth_out_tbl[i].frequency;
        }
    }
    return 216000000;
}

static int hal_clk_fuart_synth_out_set_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long parent_rate)
{
    U16 i;

    /*
     * synth clk should be (50MHz ~ 133.33MHz), and output clk = synth_clk * 24 / div(default 4),
     * so if not change div, out clk range is 300MHz ~ 800MHz
     */
    if ((rate == 216000000) || (rate == 203294000) || (rate == 192000000) || (rate == 181895000) || (rate == 172800000)
        || (rate == 164571000))
    {
        for (i = 0; i < sizeof(fuart_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
        {
            if (fuart_synth_out_tbl[i].frequency == rate)
            {
                OUTREG16(BASE_REG_CLKGEN_PA + REG_ID_35, fuart_synth_out_tbl[i].val);
            }
        }
    }
    else
    {
        clk_err("\nunsupported fuart rate %lu\n\n", rate);
        return -1;
    }
    return 0;
}

struct clk_ops sstar_fuart_synth_out_ops = {
    .init        = hal_clk_fuart_synth_init,
    .enable      = hal_clk_fuart_synth_out_enable,
    .disable     = hal_clk_fuart_synth_out_disable,
    .is_enabled  = hal_clk_fuart_synth_out_is_enabled,
    .recalc_rate = hal_clk_fuart_synth_out_recalc_rate,
    .round_rate  = hal_clk_fuart_synth_out_round_rate,
    .set_rate    = hal_clk_fuart_synth_out_set_rate,
};

static int hal_clk_fuart0_synth_init(struct clk_hw *hw)
{
    /*
     * disable reset
     */
    SETREG16(BASE_REG_CLKGEN_PA + REG_ID_2D, BIT9);

    /*
     * set rate to 192M
     */
    OUTREG16(BASE_REG_CLKGEN_PA + REG_ID_2E, 0x1200);

    return 0;
}

static int hal_clk_fuart0_synth_out_enable(struct clk_hw *hw)
{
    SETREG16(BASE_REG_CLKGEN_PA + REG_ID_2D, BIT8);
    return 0;
}

static void hal_clk_fuart0_synth_out_disable(struct clk_hw *hw)
{
    CLRREG16(BASE_REG_CLKGEN_PA + REG_ID_2D, BIT8);
}

static int hal_clk_fuart0_synth_out_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_CLKGEN_PA + REG_ID_2D) & (0x300)) == 0x0300);
}

static unsigned long hal_clk_fuart0_synth_out_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    unsigned long rate;
    switch (parent_rate)
    {
        case 432000000:
            rate = 192000000;
            break;
        case 216000000:
            rate = 96000000;
            break;
        default:
            rate = 192000000;
    }
    return rate;
}

static long hal_clk_fuart0_synth_out_round_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long *parent_rate)
{
    U16 i;
    for (i = 0; i < sizeof(fuart0_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
    {
        if (rate <= fuart0_synth_out_tbl[i].frequency)
        {
            return fuart0_synth_out_tbl[i].frequency;
        }
    }
    return 216000000;
}

static int hal_clk_fuart0_synth_out_set_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long parent_rate)
{
    U16 i;

    /*
     * synth clk should be (50MHz ~ 133.33MHz), and output clk = synth_clk * 24 / div(default 4),
     * so if not change div, out clk range is 300MHz ~ 800MHz
     */
    if ((rate == 216000000) || (rate == 203294000) || (rate == 192000000) || (rate == 181895000) || (rate == 172800000)
        || (rate == 164571000))
    {
        for (i = 0; i < sizeof(fuart0_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
        {
            if (fuart0_synth_out_tbl[i].frequency == rate)
            {
                OUTREG16(BASE_REG_CLKGEN_PA + REG_ID_2E, fuart0_synth_out_tbl[i].val);
            }
        }
    }
    else
    {
        clk_err("\nunsupported fuart0 rate %lu\n\n", rate);
        return -1;
    }
    return 0;
}

struct clk_ops sstar_fuart0_synth_out_ops = {
    .init        = hal_clk_fuart0_synth_init,
    .enable      = hal_clk_fuart0_synth_out_enable,
    .disable     = hal_clk_fuart0_synth_out_disable,
    .is_enabled  = hal_clk_fuart0_synth_out_is_enabled,
    .recalc_rate = hal_clk_fuart0_synth_out_recalc_rate,
    .round_rate  = hal_clk_fuart0_synth_out_round_rate,
    .set_rate    = hal_clk_fuart0_synth_out_set_rate,
};

static int hal_clk_fuart1_synth_init(struct clk_hw *hw)
{
    /*
     * disable reset
     */
    SETREG16(BASE_REG_CLKGEN_PA + REG_ID_3A, BIT9);

    /*
     * set rate to 192M
     */
    OUTREG16(BASE_REG_CLKGEN_PA + REG_ID_3B, 0x1200);

    return 0;
}

static int hal_clk_fuart1_synth_out_enable(struct clk_hw *hw)
{
    SETREG16(BASE_REG_CLKGEN_PA + REG_ID_3A, BIT8);
    return 0;
}

static void hal_clk_fuart1_synth_out_disable(struct clk_hw *hw)
{
    CLRREG16(BASE_REG_CLKGEN_PA + REG_ID_3A, BIT8);
}

static int hal_clk_fuart1_synth_out_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_CLKGEN_PA + REG_ID_3A) & (0x300)) == 0x0300);
}

static unsigned long hal_clk_fuart1_synth_out_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    unsigned long rate;
    switch (parent_rate)
    {
        case 432000000:
            rate = 192000000;
            break;
        case 216000000:
            rate = 96000000;
            break;
        default:
            rate = 192000000;
    }
    return rate;
}

static long hal_clk_fuart1_synth_out_round_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long *parent_rate)
{
    U16 i;
    for (i = 0; i < sizeof(fuart1_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
    {
        if (rate <= fuart1_synth_out_tbl[i].frequency)
        {
            return fuart1_synth_out_tbl[i].frequency;
        }
    }
    return 216000000;
}

static int hal_clk_fuart1_synth_out_set_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long parent_rate)
{
    U16 i;

    /*
     * synth clk should be (50MHz ~ 133.33MHz), and output clk = synth_clk * 24 / div(default 4),
     * so if not change div, out clk range is 300MHz ~ 800MHz
     */
    if ((rate == 216000000) || (rate == 203294000) || (rate == 192000000) || (rate == 181895000) || (rate == 172800000)
        || (rate == 164571000))
    {
        for (i = 0; i < sizeof(fuart1_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
        {
            if (fuart1_synth_out_tbl[i].frequency == rate)
            {
                OUTREG16(BASE_REG_CLKGEN_PA + REG_ID_3B, fuart1_synth_out_tbl[i].val);
            }
        }
    }
    else
    {
        clk_err("\nunsupported fuart1 rate %lu\n\n", rate);
        return -1;
    }
    return 0;
}

struct clk_ops sstar_fuart1_synth_out_ops = {
    .init        = hal_clk_fuart1_synth_init,
    .enable      = hal_clk_fuart1_synth_out_enable,
    .disable     = hal_clk_fuart1_synth_out_disable,
    .is_enabled  = hal_clk_fuart1_synth_out_is_enabled,
    .recalc_rate = hal_clk_fuart1_synth_out_recalc_rate,
    .round_rate  = hal_clk_fuart1_synth_out_round_rate,
    .set_rate    = hal_clk_fuart1_synth_out_set_rate,
};

static int hal_clk_fuart2_synth_init(struct clk_hw *hw)
{
    /*
     * disable reset
     */
    SETREG16(BASE_REG_CLKGEN_PA + REG_ID_3D, BIT9);

    /*
     * set rate to 192M
     */
    OUTREG16(BASE_REG_CLKGEN_PA + REG_ID_3E, 0x1200);

    return 0;
}

static int hal_clk_fuart2_synth_out_enable(struct clk_hw *hw)
{
    SETREG16(BASE_REG_CLKGEN_PA + REG_ID_3D, BIT8);
    return 0;
}

static void hal_clk_fuart2_synth_out_disable(struct clk_hw *hw)
{
    CLRREG16(BASE_REG_CLKGEN_PA + REG_ID_3D, BIT8);
}

static int hal_clk_fuart2_synth_out_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_CLKGEN_PA + REG_ID_3D) & (0x300)) == 0x0300);
}

static unsigned long hal_clk_fuart2_synth_out_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    unsigned long rate;
    switch (parent_rate)
    {
        case 432000000:
            rate = 192000000;
            break;
        case 216000000:
            rate = 96000000;
            break;
        default:
            rate = 192000000;
    }
    return rate;
}

static long hal_clk_fuart2_synth_out_round_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long *parent_rate)
{
    U16 i;
    for (i = 0; i < sizeof(fuart2_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
    {
        if (rate <= fuart2_synth_out_tbl[i].frequency)
        {
            return fuart2_synth_out_tbl[i].frequency;
        }
    }
    return 216000000;
}

static int hal_clk_fuart2_synth_out_set_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long parent_rate)
{
    U16 i;

    /*
     * synth clk should be (50MHz ~ 133.33MHz), and output clk = synth_clk * 24 / div(default 4),
     * so if not change div, out clk range is 300MHz ~ 800MHz
     */
    if ((rate == 216000000) || (rate == 203294000) || (rate == 192000000) || (rate == 181895000) || (rate == 172800000)
        || (rate == 164571000))
    {
        for (i = 0; i < sizeof(fuart2_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
        {
            if (fuart2_synth_out_tbl[i].frequency == rate)
            {
                OUTREG16(BASE_REG_CLKGEN_PA + REG_ID_3E, fuart2_synth_out_tbl[i].val);
            }
        }
    }
    else
    {
        clk_err("\nunsupported fuart2 rate %lu\n\n", rate);
        return -1;
    }
    return 0;
}

struct clk_ops sstar_fuart2_synth_out_ops = {
    .init        = hal_clk_fuart2_synth_init,
    .enable      = hal_clk_fuart2_synth_out_enable,
    .disable     = hal_clk_fuart2_synth_out_disable,
    .is_enabled  = hal_clk_fuart2_synth_out_is_enabled,
    .recalc_rate = hal_clk_fuart2_synth_out_recalc_rate,
    .round_rate  = hal_clk_fuart2_synth_out_round_rate,
    .set_rate    = hal_clk_fuart2_synth_out_set_rate,
};

static int hal_clk_fuart3_synth_init(struct clk_hw *hw)
{
    /*
     * disable reset
     */
    SETREG16(BASE_REG_CLKGEN_PA + REG_ID_24, BIT9);

    /*
     * set rate to 192M
     */
    OUTREG16(BASE_REG_CLKGEN_PA + REG_ID_25, 0x1200);

    return 0;
}

static int hal_clk_fuart3_synth_out_enable(struct clk_hw *hw)
{
    SETREG16(BASE_REG_CLKGEN_PA + REG_ID_24, BIT8);
    return 0;
}

static void hal_clk_fuart3_synth_out_disable(struct clk_hw *hw)
{
    CLRREG16(BASE_REG_CLKGEN_PA + REG_ID_24, BIT8);
}

static int hal_clk_fuart3_synth_out_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_CLKGEN_PA + REG_ID_24) & (0x300)) == 0x0300);
}

static unsigned long hal_clk_fuart3_synth_out_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    unsigned long rate;
    switch (parent_rate)
    {
        case 432000000:
            rate = 192000000;
            break;
        case 216000000:
            rate = 96000000;
            break;
        default:
            rate = 192000000;
    }
    return rate;
}

static long hal_clk_fuart3_synth_out_round_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long *parent_rate)
{
    U16 i;
    for (i = 0; i < sizeof(fuart3_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
    {
        if (rate <= fuart3_synth_out_tbl[i].frequency)
        {
            return fuart3_synth_out_tbl[i].frequency;
        }
    }
    return 216000000;
}

static int hal_clk_fuart3_synth_out_set_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long parent_rate)
{
    U16 i;

    /*
     * synth clk should be (50MHz ~ 133.33MHz), and output clk = synth_clk * 24 / div(default 4),
     * so if not change div, out clk range is 300MHz ~ 800MHz
     */
    if ((rate == 216000000) || (rate == 203294000) || (rate == 192000000) || (rate == 181895000) || (rate == 172800000)
        || (rate == 164571000))
    {
        for (i = 0; i < sizeof(fuart3_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
        {
            if (fuart3_synth_out_tbl[i].frequency == rate)
            {
                OUTREG16(BASE_REG_CLKGEN_PA + REG_ID_25, fuart3_synth_out_tbl[i].val);
            }
        }
    }
    else
    {
        clk_err("\nunsupported fuart3 rate %lu\n\n", rate);
        return -1;
    }
    return 0;
}

struct clk_ops sstar_fuart3_synth_out_ops = {
    .init        = hal_clk_fuart3_synth_init,
    .enable      = hal_clk_fuart3_synth_out_enable,
    .disable     = hal_clk_fuart3_synth_out_disable,
    .is_enabled  = hal_clk_fuart3_synth_out_is_enabled,
    .recalc_rate = hal_clk_fuart3_synth_out_recalc_rate,
    .round_rate  = hal_clk_fuart3_synth_out_round_rate,
    .set_rate    = hal_clk_fuart3_synth_out_set_rate,
};

static int hal_clk_fuart4_synth_init(struct clk_hw *hw)
{
    /*
     * disable reset
     */
    SETREG16(BASE_REG_CLKGEN_PA + REG_ID_27, BIT9);

    /*
     * set rate to 192M
     */
    OUTREG16(BASE_REG_CLKGEN_PA + REG_ID_28, 0x1200);

    return 0;
}

static int hal_clk_fuart4_synth_out_enable(struct clk_hw *hw)
{
    SETREG16(BASE_REG_CLKGEN_PA + REG_ID_27, BIT8);
    return 0;
}

static void hal_clk_fuart4_synth_out_disable(struct clk_hw *hw)
{
    CLRREG16(BASE_REG_CLKGEN_PA + REG_ID_27, BIT8);
}

static int hal_clk_fuart4_synth_out_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_CLKGEN_PA + REG_ID_27) & (0x300)) == 0x0300);
}

static unsigned long hal_clk_fuart4_synth_out_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    unsigned long rate;
    switch (parent_rate)
    {
        case 432000000:
            rate = 192000000;
            break;
        case 216000000:
            rate = 96000000;
            break;
        default:
            rate = 192000000;
    }
    return rate;
}

static long hal_clk_fuart4_synth_out_round_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long *parent_rate)
{
    U16 i;
    for (i = 0; i < sizeof(fuart4_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
    {
        if (rate <= fuart4_synth_out_tbl[i].frequency)
        {
            return fuart4_synth_out_tbl[i].frequency;
        }
    }
    return 216000000;
}

static int hal_clk_fuart4_synth_out_set_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long parent_rate)
{
    U16 i;

    /*
     * synth clk should be (50MHz ~ 133.33MHz), and output clk = synth_clk * 24 / div(default 4),
     * so if not change div, out clk range is 300MHz ~ 800MHz
     */
    if ((rate == 216000000) || (rate == 203294000) || (rate == 192000000) || (rate == 181895000) || (rate == 172800000)
        || (rate == 164571000))
    {
        for (i = 0; i < sizeof(fuart4_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
        {
            if (fuart4_synth_out_tbl[i].frequency == rate)
            {
                OUTREG16(BASE_REG_CLKGEN_PA + REG_ID_28, fuart4_synth_out_tbl[i].val);
            }
        }
    }
    else
    {
        clk_err("\nunsupported fuart4 rate %lu\n\n", rate);
        return -1;
    }
    return 0;
}

struct clk_ops sstar_fuart4_synth_out_ops = {
    .init        = hal_clk_fuart4_synth_init,
    .enable      = hal_clk_fuart4_synth_out_enable,
    .disable     = hal_clk_fuart4_synth_out_disable,
    .is_enabled  = hal_clk_fuart4_synth_out_is_enabled,
    .recalc_rate = hal_clk_fuart4_synth_out_recalc_rate,
    .round_rate  = hal_clk_fuart4_synth_out_round_rate,
    .set_rate    = hal_clk_fuart4_synth_out_set_rate,
};

static int hal_clk_fuart5_synth_init(struct clk_hw *hw)
{
    /*
     * disable reset
     */
    SETREG16(BASE_REG_CLKGEN_PA + REG_ID_2A, BIT9);

    /*
     * set rate to 192M
     */
    OUTREG16(BASE_REG_CLKGEN_PA + REG_ID_2B, 0x1200);

    return 0;
}

static int hal_clk_fuart5_synth_out_enable(struct clk_hw *hw)
{
    SETREG16(BASE_REG_CLKGEN_PA + REG_ID_2A, BIT8);
    return 0;
}

static void hal_clk_fuart5_synth_out_disable(struct clk_hw *hw)
{
    CLRREG16(BASE_REG_CLKGEN_PA + REG_ID_2A, BIT8);
}

static int hal_clk_fuart5_synth_out_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_CLKGEN_PA + REG_ID_2A) & (0x300)) == 0x0300);
}

static unsigned long hal_clk_fuart5_synth_out_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    unsigned long rate;
    switch (parent_rate)
    {
        case 432000000:
            rate = 192000000;
            break;
        case 216000000:
            rate = 96000000;
            break;
        default:
            rate = 192000000;
    }
    return rate;
}

static long hal_clk_fuart5_synth_out_round_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long *parent_rate)
{
    U16 i;
    for (i = 0; i < sizeof(fuart5_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
    {
        if (rate <= fuart5_synth_out_tbl[i].frequency)
        {
            return fuart5_synth_out_tbl[i].frequency;
        }
    }
    return 216000000;
}

static int hal_clk_fuart5_synth_out_set_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long parent_rate)
{
    U16 i;

    /*
     * synth clk should be (50MHz ~ 133.33MHz), and output clk = synth_clk * 24 / div(default 4),
     * so if not change div, out clk range is 300MHz ~ 800MHz
     */
    if ((rate == 216000000) || (rate == 203294000) || (rate == 192000000) || (rate == 181895000) || (rate == 172800000)
        || (rate == 164571000))
    {
        for (i = 0; i < sizeof(fuart5_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
        {
            if (fuart5_synth_out_tbl[i].frequency == rate)
            {
                OUTREG16(BASE_REG_CLKGEN_PA + REG_ID_2B, fuart5_synth_out_tbl[i].val);
            }
        }
    }
    else
    {
        clk_err("\nunsupported fuart5 rate %lu\n\n", rate);
        return -1;
    }
    return 0;
}

struct clk_ops sstar_fuart5_synth_out_ops = {
    .init        = hal_clk_fuart5_synth_init,
    .enable      = hal_clk_fuart5_synth_out_enable,
    .disable     = hal_clk_fuart5_synth_out_disable,
    .is_enabled  = hal_clk_fuart5_synth_out_is_enabled,
    .recalc_rate = hal_clk_fuart5_synth_out_recalc_rate,
    .round_rate  = hal_clk_fuart5_synth_out_round_rate,
    .set_rate    = hal_clk_fuart5_synth_out_set_rate,
};

static int hal_clk_fuart6_synth_init(struct clk_hw *hw)
{
    /*
     * disable reset
     */
    SETREG16(BASE_REG_CLKGEN2_PA + REG_ID_00, BIT9);

    /*
     * set rate to 192M
     */
    OUTREG16(BASE_REG_CLKGEN2_PA + REG_ID_01, 0x1200);

    return 0;
}

static int hal_clk_fuart6_synth_out_enable(struct clk_hw *hw)
{
    SETREG16(BASE_REG_CLKGEN2_PA + REG_ID_00, BIT8);
    return 0;
}

static void hal_clk_fuart6_synth_out_disable(struct clk_hw *hw)
{
    CLRREG16(BASE_REG_CLKGEN2_PA + REG_ID_00, BIT8);
}

static int hal_clk_fuart6_synth_out_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_CLKGEN2_PA + REG_ID_00) & (0x300)) == 0x0300);
}

static unsigned long hal_clk_fuart6_synth_out_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    unsigned long rate;
    switch (parent_rate)
    {
        case 432000000:
            rate = 192000000;
            break;
        case 216000000:
            rate = 96000000;
            break;
        default:
            rate = 192000000;
    }
    return rate;
}

static long hal_clk_fuart6_synth_out_round_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long *parent_rate)
{
    U16 i;
    for (i = 0; i < sizeof(fuart6_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
    {
        if (rate <= fuart6_synth_out_tbl[i].frequency)
        {
            return fuart6_synth_out_tbl[i].frequency;
        }
    }
    return 216000000;
}

static int hal_clk_fuart6_synth_out_set_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long parent_rate)
{
    U16 i;

    /*
     * synth clk should be (50MHz ~ 133.33MHz), and output clk = synth_clk * 24 / div(default 4),
     * so if not change div, out clk range is 300MHz ~ 800MHz
     */
    if ((rate == 216000000) || (rate == 203294000) || (rate == 192000000) || (rate == 181895000) || (rate == 172800000)
        || (rate == 164571000))
    {
        for (i = 0; i < sizeof(fuart6_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
        {
            if (fuart6_synth_out_tbl[i].frequency == rate)
            {
                OUTREG16(BASE_REG_CLKGEN2_PA + REG_ID_01, fuart6_synth_out_tbl[i].val);
            }
        }
    }
    else
    {
        clk_err("\nunsupported fuart6 rate %lu\n\n", rate);
        return -1;
    }
    return 0;
}

struct clk_ops sstar_fuart6_synth_out_ops = {
    .init        = hal_clk_fuart6_synth_init,
    .enable      = hal_clk_fuart6_synth_out_enable,
    .disable     = hal_clk_fuart6_synth_out_disable,
    .is_enabled  = hal_clk_fuart6_synth_out_is_enabled,
    .recalc_rate = hal_clk_fuart6_synth_out_recalc_rate,
    .round_rate  = hal_clk_fuart6_synth_out_round_rate,
    .set_rate    = hal_clk_fuart6_synth_out_set_rate,
};

static int hal_clk_fuart7_synth_init(struct clk_hw *hw)
{
    /*
     * disable reset
     */
    SETREG16(BASE_REG_CLKGEN2_PA + REG_ID_03, BIT9);

    /*
     * set rate to 192M
     */
    OUTREG16(BASE_REG_CLKGEN2_PA + REG_ID_04, 0x1200);

    return 0;
}

static int hal_clk_fuart7_synth_out_enable(struct clk_hw *hw)
{
    SETREG16(BASE_REG_CLKGEN2_PA + REG_ID_03, BIT8);
    return 0;
}

static void hal_clk_fuart7_synth_out_disable(struct clk_hw *hw)
{
    CLRREG16(BASE_REG_CLKGEN2_PA + REG_ID_03, BIT8);
}

static int hal_clk_fuart7_synth_out_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_CLKGEN2_PA + REG_ID_03) & (0x300)) == 0x0300);
}

static unsigned long hal_clk_fuart7_synth_out_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    unsigned long rate;
    switch (parent_rate)
    {
        case 432000000:
            rate = 192000000;
            break;
        case 216000000:
            rate = 96000000;
            break;
        default:
            rate = 192000000;
    }
    return rate;
}

static long hal_clk_fuart7_synth_out_round_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long *parent_rate)
{
    U16 i;
    for (i = 0; i < sizeof(fuart7_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
    {
        if (rate <= fuart7_synth_out_tbl[i].frequency)
        {
            return fuart7_synth_out_tbl[i].frequency;
        }
    }
    return 216000000;
}

static int hal_clk_fuart7_synth_out_set_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long parent_rate)
{
    U16 i;

    /*
     * synth clk should be (50MHz ~ 133.33MHz), and output clk = synth_clk * 24 / div(default 4),
     * so if not change div, out clk range is 300MHz ~ 800MHz
     */
    if ((rate == 216000000) || (rate == 203294000) || (rate == 192000000) || (rate == 181895000) || (rate == 172800000)
        || (rate == 164571000))
    {
        for (i = 0; i < sizeof(fuart7_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
        {
            if (fuart7_synth_out_tbl[i].frequency == rate)
            {
                OUTREG16(BASE_REG_CLKGEN2_PA + REG_ID_04, fuart7_synth_out_tbl[i].val);
            }
        }
    }
    else
    {
        clk_err("\nunsupported fuart7 rate %lu\n\n", rate);
        return -1;
    }
    return 0;
}

struct clk_ops sstar_fuart7_synth_out_ops = {
    .init        = hal_clk_fuart7_synth_init,
    .enable      = hal_clk_fuart7_synth_out_enable,
    .disable     = hal_clk_fuart7_synth_out_disable,
    .is_enabled  = hal_clk_fuart7_synth_out_is_enabled,
    .recalc_rate = hal_clk_fuart7_synth_out_recalc_rate,
    .round_rate  = hal_clk_fuart7_synth_out_round_rate,
    .set_rate    = hal_clk_fuart7_synth_out_set_rate,
};

static int hal_clk_fuart8_synth_init(struct clk_hw *hw)
{
    /*
     * disable reset
     */
    SETREG16(BASE_REG_CLKGEN2_PA + REG_ID_06, BIT9);

    /*
     * set rate to 192M
     */
    OUTREG16(BASE_REG_CLKGEN2_PA + REG_ID_07, 0x1200);

    return 0;
}

static int hal_clk_fuart8_synth_out_enable(struct clk_hw *hw)
{
    SETREG16(BASE_REG_CLKGEN2_PA + REG_ID_06, BIT8);
    return 0;
}

static void hal_clk_fuart8_synth_out_disable(struct clk_hw *hw)
{
    CLRREG16(BASE_REG_CLKGEN2_PA + REG_ID_06, BIT8);
}

static int hal_clk_fuart8_synth_out_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_CLKGEN2_PA + REG_ID_06) & (0x300)) == 0x0300);
}

static unsigned long hal_clk_fuart8_synth_out_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    unsigned long rate;
    switch (parent_rate)
    {
        case 432000000:
            rate = 192000000;
            break;
        case 216000000:
            rate = 96000000;
            break;
        default:
            rate = 192000000;
    }
    return rate;
}

static long hal_clk_fuart8_synth_out_round_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long *parent_rate)
{
    U16 i;
    for (i = 0; i < sizeof(fuart8_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
    {
        if (rate <= fuart8_synth_out_tbl[i].frequency)
        {
            return fuart8_synth_out_tbl[i].frequency;
        }
    }
    return 216000000;
}

static int hal_clk_fuart8_synth_out_set_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long parent_rate)
{
    U16 i;

    /*
     * synth clk should be (50MHz ~ 133.33MHz), and output clk = synth_clk * 24 / div(default 4),
     * so if not change div, out clk range is 300MHz ~ 800MHz
     */
    if ((rate == 216000000) || (rate == 203294000) || (rate == 192000000) || (rate == 181895000) || (rate == 172800000)
        || (rate == 164571000))
    {
        for (i = 0; i < sizeof(fuart8_synth_out_tbl) / sizeof(hal_clk_fuart_tbl); i++)
        {
            if (fuart8_synth_out_tbl[i].frequency == rate)
            {
                OUTREG16(BASE_REG_CLKGEN2_PA + REG_ID_07, fuart8_synth_out_tbl[i].val);
            }
        }
    }
    else
    {
        clk_err("\nunsupported fuart8 rate %lu\n\n", rate);
        return -1;
    }
    return 0;
}

struct clk_ops sstar_fuart8_synth_out_ops = {
    .init        = hal_clk_fuart8_synth_init,
    .enable      = hal_clk_fuart8_synth_out_enable,
    .disable     = hal_clk_fuart8_synth_out_disable,
    .is_enabled  = hal_clk_fuart8_synth_out_is_enabled,
    .recalc_rate = hal_clk_fuart8_synth_out_recalc_rate,
    .round_rate  = hal_clk_fuart8_synth_out_round_rate,
    .set_rate    = hal_clk_fuart8_synth_out_set_rate,
};

static int hal_clk_upll_960m_enable(struct clk_hw *hw)
{
    CLRREG8(BASE_REG_UPLL0_PA + REG_ID_00, BIT1);
    return 0;
}

static void hal_clk_upll_960m_disable(struct clk_hw *hw)
{
    SETREG8(BASE_REG_UPLL0_PA + REG_ID_00, BIT1);
}

static int hal_clk_upll_960m_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_UPLL0_PA + REG_ID_00) & (BIT1)) == 0x0000);
}

static unsigned long hal_clk_upll_960m_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    int ret = 0;

    ret = 960000000;

    return ret;
}

struct clk_ops sstar_upll_960m_ops = {
    .enable      = hal_clk_upll_960m_enable,
    .disable     = hal_clk_upll_960m_disable,
    .is_enabled  = hal_clk_upll_960m_is_enabled,
    .recalc_rate = hal_clk_upll_960m_recalc_rate,
};

static int hal_clk_upll_480m_enable(struct clk_hw *hw)
{
    SETREG8(BASE_REG_UPLL0_PA + REG_ID_07, BIT4);
    return 0;
}

static void hal_clk_upll_480m_disable(struct clk_hw *hw)
{
    CLRREG8(BASE_REG_UPLL0_PA + REG_ID_07, BIT4);
}

static int hal_clk_upll_480m_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_UPLL0_PA + REG_ID_07) & (BIT4)) == 0x0010);
}

static unsigned long hal_clk_upll_480m_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    int ret = 0;

    ret = 480000000;

    return ret;
}

struct clk_ops sstar_upll_480m_ops = {
    .enable      = hal_clk_upll_480m_enable,
    .disable     = hal_clk_upll_480m_disable,
    .is_enabled  = hal_clk_upll_480m_is_enabled,
    .recalc_rate = hal_clk_upll_480m_recalc_rate,
};

static int hal_clk_upll_384m_enable(struct clk_hw *hw)
{
    SETREG8(BASE_REG_UPLL0_PA + REG_ID_07, BIT0);
    return 0;
}

static void hal_clk_upll_384m_disable(struct clk_hw *hw)
{
    CLRREG8(BASE_REG_UPLL0_PA + REG_ID_07, BIT0);
}

static int hal_clk_upll_384m_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_UPLL0_PA + REG_ID_07) & (BIT0)) == 0x0001);
}

static unsigned long hal_clk_upll_384m_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    int ret = 0;

    ret = 384000000;

    return ret;
}

struct clk_ops sstar_upll_384m_ops = {
    .enable      = hal_clk_upll_384m_enable,
    .disable     = hal_clk_upll_384m_disable,
    .is_enabled  = hal_clk_upll_384m_is_enabled,
    .recalc_rate = hal_clk_upll_384m_recalc_rate,
};

static int hal_clk_upll_320m_enable(struct clk_hw *hw)
{
    CLRREG8(BASE_REG_UPLL0_PA + REG_ID_00, BIT5);
    return 0;
}

static void hal_clk_upll_320m_disable(struct clk_hw *hw)
{
    SETREG8(BASE_REG_UPLL0_PA + REG_ID_00, BIT5);
}

static int hal_clk_upll_320m_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_UPLL0_PA + REG_ID_00) & (BIT5)) == 0x0000);
}

static unsigned long hal_clk_upll_320m_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    int ret = 0;
    ret     = 320000000;
    return ret;
}

struct clk_ops sstar_upll_320m_ops = {
    .enable      = hal_clk_upll_320m_enable,
    .disable     = hal_clk_upll_320m_disable,
    .is_enabled  = hal_clk_upll_320m_is_enabled,
    .recalc_rate = hal_clk_upll_320m_recalc_rate,
};

static int hal_clk_ipupll_init(struct clk_hw *hw)
{
    u16 regval;
    regval = INREG16(BASE_REG_IPUPLL_PA + REG_ID_11) & (BIT8);
    if (!regval)
    {
        // dualos case, ipu may be enable before linux bringup
        clk_err("[%s] ipupll already init, skip\n", __func__);
        return 0;
    }

    /*
     * set ipupll to 750M
     */
    OUTREG16(BASE_REG_IPUPLL_PA + REG_ID_60, 0xdd2d);
    OUTREG8(BASE_REG_IPUPLL_PA + REG_ID_61, 0x24);

    OUTREG16(BASE_REG_IPUPLL_PA + REG_ID_62, 0x0001);

    OUTREG16(BASE_REG_IPUPLL_PA + REG_ID_11, 0x0080);
    OUTREG16(BASE_REG_IPUPLL_PA + REG_ID_14, 0x0000);
    OUTREG16(BASE_REG_IPUPLL_PA + REG_ID_12, 0x1050);

    return 0;
}

static int hal_clk_ipupll_enable(struct clk_hw *hw)
{
    CLRREG16(BASE_REG_IPUPLL_PA + REG_ID_11, BIT8);

    return 0;
}

static void hal_clk_ipupll_disable(struct clk_hw *hw)
{
    SETREG16(BASE_REG_IPUPLL_PA + REG_ID_11, BIT8);
}

static int hal_clk_ipupll_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_IPUPLL_PA + REG_ID_11) & (BIT8)) == 0x0000);
}

void hal_ipu_scaling_freq(IPU_FreqTable_t *pFreqTable)
{
    OUTREG8(BASE_REG_IPUPLL_PA + REG_ID_12, 0x88);

    // IPU PLL VCO output divider, 0 means "CLKO_CPU=VCO/2", 1 means "CLKO_CPU=VCO/4", DO NOT change it arbitrarily.
    // reg_mipspll_en_post=0x0, It's default setting.
    // reg[103525]#4
    OUTREG16(BASE_REG_IPUPLL_PA + REG_ID_12, (pFreqTable->outDiv << 8) | 0x88);

    // post divider, 1 means div2, 3 means div4, 7 means div8, f means div16
    OUTREG8(BASE_REG_IPUPLL_PA + REG_ID_18, pFreqTable->postDiv);

    // IPU frequency synthesizer N.f setting
    // Format: N.f
    // How to setting?
    // According to default IPU PLL loop divider setting, PLL output = 32 x PLL input.
    // The input of IPU frequency synthesizer is 432MHz. (Default).
    // For 1200MHz PLL output, the input of PLL should be (2400/32) 75MHz.
    // The N.f setting is 432/75 x 2^19, the rounding
    OUTREG8(BASE_REG_IPUPLL_PA + REG_ID_61, pFreqTable->high);
    OUTREG16(BASE_REG_IPUPLL_PA + REG_ID_60, pFreqTable->low | (pFreqTable->mid << 8));
    // Update IPU frequency synthesizer N.f setting
    OUTREG16(BASE_REG_IPUPLL_PA + REG_ID_62, 0x0001);
}

static long hal_clk_ipupll_round_rate(struct clk_hw *hw, unsigned long rate, unsigned long *parent_rate)
{
    int           index      = 0;
    unsigned long round_rate = 0;

    for (index = 0; index < sizeof(stIpuFreqTable) / sizeof(stIpuFreqTable[0]); index++)
    {
        if (rate == stIpuFreqTable[index].freq)
        {
            round_rate = stIpuFreqTable[index].freq;
            break;
        }

        // initial value
        if (round_rate == 0)
        {
            round_rate = stIpuFreqTable[index].freq;
            continue;
        }

        if (rate < stIpuFreqTable[index].freq)
        {
            // found the nearest round up clock
            if (round_rate < rate)
            {
                round_rate = stIpuFreqTable[index].freq;
            }
            else if (round_rate > stIpuFreqTable[index].freq)
            {
                round_rate = stIpuFreqTable[index].freq;
            }
        }
        else
        {
            // found the nearest round down clock
            if (round_rate > rate)
            {
                continue;
            }
            else if (round_rate < stIpuFreqTable[index].freq)
            {
                round_rate = stIpuFreqTable[index].freq;
            }
        }
    }
    clk_dbg("round rate:%lu\n", round_rate);

    return round_rate;
}

static int hal_clk_ipupll_set_rate(struct clk_hw *hw, unsigned long rate, unsigned long parent_rate)
{
    int ret = 0, index = 0;

    for (index = 0; index < sizeof(stIpuFreqTable) / sizeof(stIpuFreqTable[0]); index++)
    {
        if (rate == stIpuFreqTable[index].freq)
        {
            hal_ipu_scaling_freq(&stIpuFreqTable[index]);
            break;
        }
    }

    return ret;
}

static unsigned long hal_clk_ipupll_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    int           recalc_rate = 0;
    unsigned long clk = 0, vco = 0;
    U32           synth_set = 0, value = 0;
    u8            select_xtal = 0, post_div = 0, output_div = 0, loop_div = 0;

    // out_clk  = vco / post_div / output_div
    // vco      = clk * loop_div
    // clk      = if (select_xtal==1) 24M; else 524288 * 432 / synth_set
    //
    // loop_div   :
    //    if 12[7-6] == 0:
    //        2 * 12[5:0]
    //    else:
    //        2^12[7:6] * 12[5:0]
    //
    // output_div :
    //     (12[12] + 1)
    //
    // post_div   :
    //     18[3:0] + 1
    //
    // synth_set:
    //     60[23:0]

    synth_set   = INREG16(BASE_REG_IPUPLL_PA + REG_ID_60) + (INREG16(BASE_REG_IPUPLL_PA + REG_ID_61) << 16);
    select_xtal = INREG8(BASE_REG_IPUPLL_PA + REG_ID_11) & 0x1;
    output_div  = ((INREG16(BASE_REG_IPUPLL_PA + REG_ID_12) >> 12) + 1);
    post_div    = (INREG8(BASE_REG_IPUPLL_PA + REG_ID_18) & 0xf) + 1;

    value = INREG16(BASE_REG_IPUPLL_PA + REG_ID_12) & 0xFF;
    if ((value >> 6) == 0)
        loop_div = 2 * (value & 0x3F);
    else
        loop_div = (1 << (value >> 6)) * (value & 0x3F);

    if (select_xtal == 1)
        clk = 24000000;
    else
        clk = div64_u64(432000000llu * 524288, synth_set);

    vco         = clk * loop_div;
    recalc_rate = vco / post_div / output_div;

    clk_dbg("[%s]recalc_rate %lu \r\n", __func__, (int)recalc_rate);

    return recalc_rate;
}

struct clk_ops sstar_ipupll_ops = {
    .init        = hal_clk_ipupll_init,
    .enable      = hal_clk_ipupll_enable,
    .disable     = hal_clk_ipupll_disable,
    .is_enabled  = hal_clk_ipupll_is_enabled,
    .set_rate    = hal_clk_ipupll_set_rate,
    .round_rate  = hal_clk_ipupll_round_rate,
    .recalc_rate = hal_clk_ipupll_recalc_rate,
};

static int hal_clk_bachpll_384m_init(struct clk_hw *hw)
{
    /*
     * enable 384MHz clock
     */
    OUTREG16(BASE_REG_BACHPLL_PA + REG_ID_00, 0x1080);
    OUTREG16(BASE_REG_BACHPLL_PA + REG_ID_01, 0x0688);
    OUTREG16(BASE_REG_BACHPLL_PA + REG_ID_07, 0x0011);
    OUTREG16(BASE_REG_BACHPLL_PA + REG_ID_08, 0x00c1);
    OUTREG16(BASE_REG_BACHPLL_PA + REG_ID_0B, 0x5e00);
    OUTREG16(BASE_REG_BACHPLL_PA + REG_ID_0C, 0x001a);
    OUTREG16(BASE_REG_BACHPLL_PA + REG_ID_07, 0x0001);

    /*
     * wait around 100us for PLL to be stable
     */
    udelay(100);

    return 0;
}

static int hal_clk_bachpll_384m_enable(struct clk_hw *hw)
{
    CLRREG8(BASE_REG_BACHPLL_PA + REG_ID_00, BIT1);
    return 0;
}

static void hal_clk_bachpll_384m_disable(struct clk_hw *hw)
{
    SETREG8(BASE_REG_BACHPLL_PA + REG_ID_00, BIT1);
}

static int hal_clk_bachpll_384m_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_BACHPLL_PA + REG_ID_00) & (BIT1)) == 0x0000);
}

static int hal_clk_bachpll_384m_set_rate(struct clk_hw *hw, unsigned long rate, unsigned long parent_rate)
{
    int ret          = 0;
    int post_div1    = 0;
    int post_div2    = 0;
    int syn_reg_code = 0;
    int loop_div     = 0;

    switch (rate)
    {
        case 147456000:
            post_div1    = 2;
            post_div2    = 2;
            syn_reg_code = 0x232800;
            loop_div     = 6;
            break;
        case 180633600:
            post_div1    = 2;
            post_div2    = 2;
            syn_reg_code = 0x1CB2F0;
            loop_div     = 6;
            break;
        case 196608000:
            post_div1    = 2;
            post_div2    = 2;
            syn_reg_code = 0x1A5E00;
            loop_div     = 6;
            break;
        case 22579200:
            post_div1    = 16;
            post_div2    = 2;
            syn_reg_code = 0x1CB2F0;
            loop_div     = 6;
            break;
        case 32768000:
            post_div1    = 12;
            post_div2    = 2;
            syn_reg_code = 0x1A5E00;
            loop_div     = 6;
            break;
        case 36864000:
            post_div1    = 12;
            post_div2    = 2;
            syn_reg_code = 0x177000;
            loop_div     = 6;
            break;
        case 49152000:
            post_div1    = 8;
            post_div2    = 2;
            syn_reg_code = 0x1A5E00;
            loop_div     = 6;
            break;
        case 76800000:
            post_div1    = 6;
            post_div2    = 2;
            syn_reg_code = 0x168000;
            loop_div     = 6;
            break;
        case 307200000:
            post_div1    = 1;
            post_div2    = 2;
            syn_reg_code = 0x21C000;
            loop_div     = 6;
            break;
        case 384000000:
            post_div1    = 1;
            post_div2    = 2;
            syn_reg_code = 0x1B0000;
            loop_div     = 6;
            break;
        default:
            post_div1    = 0;
            post_div2    = 0;
            syn_reg_code = 0;
            loop_div     = 0;
            break;
    }

    /*
     * init set
     */
    OUTREGMSK16(BASE_REG_BACHPLL_PA + REG_ID_00, BIT12, BIT12 | BIT13 | BIT14);
    OUTREGMSK16(BASE_REG_BACHPLL_PA + REG_ID_00, 0, BIT7);
    OUTREGMSK16(BASE_REG_BACHPLL_PA + REG_ID_01, BIT3, BIT1 | BIT2 | BIT3);
    OUTREGMSK16(BASE_REG_BACHPLL_PA + REG_ID_01, BIT7, BIT7);
    OUTREGMSK16(BASE_REG_BACHPLL_PA + REG_ID_01, BIT9 | BIT10, 0xFF00);
    OUTREGMSK16(BASE_REG_BACHPLL_PA + REG_ID_01, 0, BIT4 | BIT5);

    /*
     * loop_div_set
     */
    OUTREGMSK16(BASE_REG_BACHPLL_PA + REG_ID_01, loop_div << 8, 0xFF << 8);

    /*
     * post_div1
     */
    OUTREGMSK16(BASE_REG_BACHPLL_PA + REG_ID_08, post_div1 << 0, 0x3F << 0);

    /*
     * post_div2
     */
    OUTREGMSK16(BASE_REG_BACHPLL_PA + REG_ID_08, post_div2 << 6, BIT6 | BIT7);

    /*
     * synth set
     */
    OUTREGMSK16(BASE_REG_BACHPLL_PA + REG_ID_0B, syn_reg_code & 0xFFFF, 0xFFFF);
    OUTREGMSK16(BASE_REG_BACHPLL_PA + REG_ID_0C, (syn_reg_code >> 16) & 0xFF & 0xFFFF, 0xFF);

    /*
     * open power
     */
    CLRREG8(BASE_REG_BACHPLL_PA + REG_ID_00, BIT1);

    return ret;
}

static long hal_clk_bachpll_384m_round_rate(struct clk_hw *hw, unsigned long rate, unsigned long *parent_rate)
{
    return rate;
}

static unsigned long hal_clk_bachpll_384m_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    unsigned long recalc_rate = 0;
    U32           regdat      = 0;

    regdat = INREG16(BASE_REG_BACHPLL_PA + REG_ID_0B);
    regdat |= (INREG16(BASE_REG_BACHPLL_PA + REG_ID_0C) << 16);

    switch (regdat)
    {
        case 0x1CB2F0:
            recalc_rate = 22579200;
            break;
        case 0x1A5E00:
            regdat = INREG16(BASE_REG_BACHPLL_PA + REG_ID_08);
            regdat &= 0x3F;
            if (regdat == 12)
                recalc_rate = 32768000;
            else if (regdat == 8)
                recalc_rate = 49152000;

            break;
        case 0x177000:
            recalc_rate = 36864000;
            break;
        case 0x168000:
            recalc_rate = 76800000;
            break;
        case 0x21C000:
            recalc_rate = 307200000;
            break;
        case 0x1B0000:
            recalc_rate = 384000000;
            break;
        default:
            recalc_rate = 0;
            break;
    }

    return recalc_rate;
}

struct clk_ops sstar_bachpll_384m_ops = {
    .init        = hal_clk_bachpll_384m_init,
    .enable      = hal_clk_bachpll_384m_enable,
    .disable     = hal_clk_bachpll_384m_disable,
    .is_enabled  = hal_clk_bachpll_384m_is_enabled,
    .set_rate    = hal_clk_bachpll_384m_set_rate,
    .round_rate  = hal_clk_bachpll_384m_round_rate,
    .recalc_rate = hal_clk_bachpll_384m_recalc_rate,
};

/*---------------------------------mmc pll clk---------------------------------*/
/*
 * |------------------------32bit arg------------------------|
 * |--16bit clk rata--|--8bit bus timing--|--8bit bus width--|
 */
#define RATE_GET_BUS_WIDTH(a)   (a & 0xF)
#define RATE_GET_BUS_TIMING(a)  ((a >> 4) & 0xF)
#define RATE_GET_CLK_SETTING(a) ((a >> 8) & 0xFF)
#define MPLL_CLK                432
#define CLK_VCO_MAX             532
#define CLK_VCO_MIN             192

/*
 * The calculation formula for the mmcpll clock output is as follows:
 * Post_DIV = (EMMCPLL_PDIV == 0 ? 1 : EMMCPLL_PDIV) * 2 > 10 ? 16 : (EMMCPLL_PDIV == 0 ? 1 : EMMCPLL_PDIV) * 2;
 * Loop_DIV = (EMMCPLL_LOOP_DIV_SECOND == 0 ? 1 : EMMCPLL_LOOP_DIV_SECOND) * (1 << EMMCPLL_LOOP_DIV_FIRST);
 * Input_DIV = 1 << EMMCPLL_INPUT_DIV_FIRST;
 * CLK = (524288 * MPLL_CLK) / SYNTH_CLK;(524288 = 2^19: meaning 19 decimal places provide a minimum resolution of about
 * 2^-19) VCO_CLK = CLK / Input_DIV * Loop_DIV; CLK_RESULT = VCO / Post_DIV / Output_DIV;
 */
static int hal_mmcpll_set_clk(unsigned long mmcpll, U16 rate)
{
    U16           reg_pdiv, reg_idiv, reg_ldiv_first, reg_ldiv_second;
    unsigned long vco_clk, clk;
    unsigned long pdiv, odiv, idiv, ldiv, reg_set;

    reg_idiv        = (INREG16(mmcpll + REG_ID_06) >> 1) & 0x03; // 06 EMMCPLL_INPUT_DIV_FIRST[2:1]
    reg_ldiv_first  = (INREG16(mmcpll + REG_ID_04) >> 0) & 0x03; // 04 EMMCPLL_LOOP_DIV_FIRST[1:0]
    reg_ldiv_second = (INREG16(mmcpll + REG_ID_04) >> 8) & 0x03; // 04 EMMCPLL_LOOP_DIV_SECOND[11:8]

    odiv = 1;
    for (reg_pdiv = 0; reg_pdiv <= 0x7; reg_pdiv++)
    {
        pdiv = (reg_pdiv == 0 ? 1 : reg_pdiv) * 2 > 10 ? 16 : (reg_pdiv == 0 ? 1 : reg_pdiv) * 2;

        vco_clk = rate * pdiv * odiv;
        if (vco_clk < CLK_VCO_MIN || vco_clk > CLK_VCO_MAX)
        {
            continue; // VCO clk range is CLK_VCO_MIN MHz~CLK_VCO_MAX MHz
        }

        idiv = 1 << reg_idiv;

        ldiv    = (reg_ldiv_second == 0 ? 1 : reg_ldiv_second) * (1 << reg_ldiv_first);
        reg_set = (524288 * MPLL_CLK * ldiv) / (vco_clk * idiv);

        if (reg_set > 0xFFFFFF)
        {
            continue; // 24bit
        }

        clk = 524288 * MPLL_CLK / reg_set; // 524288 = 2^19
        if (clk < (CLK_VCO_MIN * idiv / ldiv) || clk > (CLK_VCO_MAX * idiv / ldiv))
        {
            continue;
        }

        OUTREG16(mmcpll + REG_ID_18, reg_set & 0xFFFF);
        OUTREG16(mmcpll + REG_ID_19, (reg_set >> 16) & 0xFFFF);
        OUTREG16(mmcpll + REG_ID_05, (INREG16(mmcpll + REG_ID_05) & ~(0x7 << 0)) | (reg_pdiv << 0));
        return 0;
    }

    printk("sdmmc set pll clk fail!\n");
    return -1;
}

static unsigned long hal_mmcpll_get_clk(unsigned long mmcpll)
{
    U16           reg_pdiv, reg_idiv, reg_ldiv_first, reg_ldiv_second;
    unsigned long clk_result, clk_reg;
    unsigned long pdiv, odiv, idiv, ldiv;

    reg_pdiv        = (INREG16(mmcpll + REG_ID_05) >> 0) & 0x07; // 05 EMMCPLL_PDIV[2:0]
    reg_idiv        = (INREG16(mmcpll + REG_ID_06) >> 1) & 0x03; // 06 EMMCPLL_INPUT_DIV_FIRST[2:1]
    reg_ldiv_first  = (INREG16(mmcpll + REG_ID_04) >> 0) & 0x03; // 04 EMMCPLL_LOOP_DIV_FIRST[1:0]
    reg_ldiv_second = (INREG16(mmcpll + REG_ID_04) >> 8) & 0x0F; // 04 EMMCPLL_LOOP_DIV_SECOND[11:8]

    clk_reg    = (INREG16(mmcpll + REG_ID_18) & 0xFFFF) | (INREG16(mmcpll + REG_ID_19) << 16);
    odiv       = 1;
    pdiv       = (reg_pdiv == 0 ? 1 : reg_pdiv) * 2 > 10 ? 16 : (reg_pdiv == 0 ? 1 : reg_pdiv) * 2;
    ldiv       = (reg_ldiv_second == 0 ? 1 : reg_ldiv_second) * (1 << reg_ldiv_first);
    idiv       = 1 << reg_idiv;
    clk_result = (524288 * MPLL_CLK * ldiv) / (clk_reg * idiv * pdiv * odiv);

    clk_result = clk_result * 1000 * 1000;

    return clk_result;
}
static int hal_clk_fcie_1x_p_init(struct clk_hw *hw)
{
    SETREG8(BASE_REG_EMMCPLL_PA + REG_ID_06, BIT0);
    CLRREG8(BASE_REG_EMMCPLL_PA + REG_ID_06, BIT0);

    return 0;
}

static int hal_clk_fcie_1x_p_enable(struct clk_hw *hw)
{
    CLRREG8(BASE_REG_EMMCPLL_PA + REG_ID_04, BIT5);

    return 0;
}

static void hal_clk_fcie_1x_p_disable(struct clk_hw *hw)
{
    /*
     * do not disable for stability reasons
     */
    // SETREG8(GET_REG_ADDR8(BASE_REG_RIU_PA, 0x00141A08), BIT(5));
}

static int hal_clk_fcie_1x_p_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_EMMCPLL_PA + REG_ID_04) & (BIT5)) == 0x0000);
}

static int hal_clk_fcie_1x_p_set_rate(struct clk_hw *hw, unsigned long rate, unsigned long parent_rate)
{
    if (rate == 0)
    {
        /*
         * rate is 0 means emmc is not used, do nothing
         */
        return 0;
    }

    /*
     * SDR
     */
    if (RATE_GET_BUS_TIMING(rate) == 2)
    {
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_1C, 0x0000);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_1D, 0x0000);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_20, 0x0000);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_69, 0x0000);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_6B, 0x0000);
        SETREG16(BASE_REG_EMMCPLL_PA + REG_ID_6C, BIT1);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_70, 0x00FF);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_71, 0xFFFF);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_73, 0xFFFF);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_74, 0x80FF);
    }
    /*
     * DDR52
     */
    else if (RATE_GET_BUS_TIMING(rate) == 3)
    {
        if (RATE_GET_BUS_WIDTH(rate) == 4)
        {
            OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_6A, (INREG16(BASE_REG_EMMCPLL_PA + REG_ID_6A) & ~0x3) | 0x1);
            OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_6B, 0x0213);
        }
        else if (RATE_GET_BUS_WIDTH(rate) == 8)
        {
            OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_6B, 0x0113);
        }

        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_03, 0x0000);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_05, 0x0000);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_22, 0x0000);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_1C, 0x0200);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_6D, 0x0001);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_70, 0x0000);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_71, 0xFFFF);
        hal_mmcpll_set_clk(BASE_REG_EMMCPLL_PA, RATE_GET_CLK_SETTING(rate) * 4);
    }
    /*
     * if bus_timing = HS200
     */
    else if (RATE_GET_BUS_TIMING(rate) == 9)
    {
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_05, 0x0000);
        hal_mmcpll_set_clk(BASE_REG_EMMCPLL_PA, RATE_GET_CLK_SETTING(rate));
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_07, 0x0000);
        udelay(100);

        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_22, 0x0003);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_03, 0x0000);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_1C, 0x0300);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_1D, 0x0100);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_1D, 0x2100);
        SETREG8(BASE_REG_EMMCPLL_PA + REG_ID_1D, BIT1);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_1F, 0x8000);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_20, 0x0600);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_69, 0x0040);
        /*
         * 4 bit
         */
        if (RATE_GET_BUS_WIDTH(rate) == 4)
        {
            OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_6A, (INREG16(BASE_REG_EMMCPLL_PA + REG_ID_6A) & ~0x3) | 0x1);
            OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_6B, 0x0413);
        }
        /*
         * 8 bit
         */
        else if (RATE_GET_BUS_WIDTH(rate) == 8)
        {
            OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_6B, 0x0213);
        }
        SETREG16(BASE_REG_EMMCPLL_PA + REG_ID_6C, BIT1);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_70, 0x0103);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_71, 0x0000);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_73, 0xFD00);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_74, 0x0000);
    }

    return 0;
}

static long hal_clk_fcie_1x_p_round_rate(struct clk_hw *hw, unsigned long rate, unsigned long *parent_rate)
{
    unsigned long round_rate = 0;

    round_rate = rate;

    return round_rate;
}

static unsigned long hal_clk_fcie_1x_p_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    return hal_mmcpll_get_clk(BASE_REG_EMMCPLL_PA);
}

struct clk_ops sstar_fcie_1x_p_ops = {
    .init        = hal_clk_fcie_1x_p_init,
    .enable      = hal_clk_fcie_1x_p_enable,
    .disable     = hal_clk_fcie_1x_p_disable,
    .is_enabled  = hal_clk_fcie_1x_p_is_enabled,
    .set_rate    = hal_clk_fcie_1x_p_set_rate,
    .round_rate  = hal_clk_fcie_1x_p_round_rate,
    .recalc_rate = hal_clk_fcie_1x_p_recalc_rate,
};

static int hal_clk_fcie_2x_p_init(struct clk_hw *hw)
{
    SETREG8(BASE_REG_EMMCPLL_PA + REG_ID_06, BIT0);
    CLRREG8(BASE_REG_EMMCPLL_PA + REG_ID_06, BIT0);

    return 0;
}

static int hal_clk_fcie_2x_p_enable(struct clk_hw *hw)
{
    CLRREG8(BASE_REG_EMMCPLL_PA + REG_ID_04, BIT5);

    return 0;
}

static void hal_clk_fcie_2x_p_disable(struct clk_hw *hw)
{
    // SETREG8(GET_REG_ADDR8(BASE_REG_RIU_PA, 0x00141A08), BIT(5));
}

static int hal_clk_fcie_2x_p_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_EMMCPLL_PA + REG_ID_04) & (BIT5)) == 0x0000);
}

static int hal_clk_fcie_2x_p_set_rate(struct clk_hw *hw, unsigned long rate, unsigned long parent_rate)
{
    U16 reg_val = 0;

    if (RATE_GET_BUS_TIMING(rate) != 10)
    {
        /*
         * Non-HS400 mode, do nothing
         */
        return 0;
    }

    /*
     * if bus_timing = HS400
     * set_rate
     */
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_05, 0x0000);
    hal_mmcpll_set_clk(BASE_REG_EMMCPLL_PA, RATE_GET_CLK_SETTING(rate));

    SETREG8(BASE_REG_EMMCPLL_PA + REG_ID_03, BIT6);
    SETREG16(BASE_REG_EMMCPLL_PA + REG_ID_1C, BIT8 | BIT9);
    SETREG16(BASE_REG_EMMCPLL_PA + REG_ID_1D, BIT9);
    SETREG16(BASE_REG_EMMCPLL_PA + REG_ID_20, BIT10);
    SETREG8(BASE_REG_EMMCPLL_PA + REG_ID_63, BIT0);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_1D, 0x2200);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_1F, 0x8000);
    CLRREG8(BASE_REG_EMMCPLL_PA + REG_ID_69, 0xF0);
    SETREG8(BASE_REG_EMMCPLL_PA + REG_ID_69, BIT5 | BIT6);
    if (RATE_GET_BUS_WIDTH(rate) == 4)
    {
        SETREG8(BASE_REG_EMMCPLL_PA + REG_ID_6A, BIT0);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_6B, 0x0213);
    }
    else if (RATE_GET_BUS_WIDTH(rate) == 8)
    {
        SETREG8(BASE_REG_EMMCPLL_PA + REG_ID_6A, BIT1);
        OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_6B, 0x0110);
    }
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_70, 0x0103);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_71, 0x0000);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_73, 0xFD00);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_74, 0x0000);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_6F, 0x0000);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_6F, 0x0003);

    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_30, 0x0006);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_30, 0x0002);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_30, 0x0302);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_33, 0x8000);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_02, 0x8000);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_01, 0x2004);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_09, 0x0012);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_30, 0x13F0);

    /*
     * delay 80us
     */
    udelay(80);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_30, 0x13F2);

    /*
     * delay 1us
     */
    udelay(1);
    reg_val = INREG16(BASE_REG_EMMCPLL_PA + REG_ID_33);
    reg_val &= 0x03FF;
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_34, (reg_val - 1) / 2);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_09, 0x0001);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_30, 0x00f0);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_02, 0x0000);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_09, 0x0013);
    CLRREG16(BASE_REG_EMMCPLL_PA + REG_ID_30, 0xFF00);
    OUTREG16(BASE_REG_EMMCPLL_PA + REG_ID_02, 0x0000);

    return 0;
}

static long hal_clk_fcie_2x_p_round_rate(struct clk_hw *hw, unsigned long rate, unsigned long *parent_rate)
{
    unsigned long round_rate = 0;

    round_rate = rate;

    return round_rate;
}

static unsigned long hal_clk_fcie_2x_p_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    return hal_mmcpll_get_clk(BASE_REG_EMMCPLL_PA);
}

struct clk_ops sstar_fcie_2x_p_ops = {
    .init        = hal_clk_fcie_2x_p_init,
    .enable      = hal_clk_fcie_2x_p_enable,
    .disable     = hal_clk_fcie_2x_p_disable,
    .is_enabled  = hal_clk_fcie_2x_p_is_enabled,
    .set_rate    = hal_clk_fcie_2x_p_set_rate,
    .round_rate  = hal_clk_fcie_2x_p_round_rate,
    .recalc_rate = hal_clk_fcie_2x_p_recalc_rate,
};

static int hal_clk_aupll_384m_init(struct clk_hw *hw)
{
    /*
     * enable audio clock
     */
    OUTREG16(BASE_REG_AUPLL_PA + REG_ID_00, 0x11f0);
    OUTREG16(BASE_REG_AUPLL_PA + REG_ID_00, 0x11b0);
    OUTREG16(BASE_REG_AUPLL_PA + REG_ID_00, 0x1100);
    OUTREG16(BASE_REG_AUPLL_PA + REG_ID_01, 0x0398);
    OUTREG8(BASE_REG_AUPLL_PA + REG_ID_07, 0x11);

    SETREG8(BASE_REG_AUPLL_PA + REG_ID_00, BIT1);

    OUTREG16(BASE_REG_AUPLL_PA + REG_ID_0B, 0x999a);
    OUTREG8(BASE_REG_AUPLL_PA + REG_ID_0C, 0x15);

    return 0;
}

static int hal_clk_aupll_384m_enable(struct clk_hw *hw)
{
    CLRREG8(BASE_REG_AUPLL_PA + REG_ID_00, BIT1);

    return 0;
}

static void hal_clk_aupll_384m_disable(struct clk_hw *hw)
{
    SETREG8(BASE_REG_AUPLL_PA + REG_ID_00, BIT1);
}

static int hal_clk_aupll_384m_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_AUPLL_PA + REG_ID_00) & (BIT1)) == 0x0000);
}

static int hal_clk_aupll_384m_set_rate(struct clk_hw *hw, unsigned long rate, unsigned long parent_rate)
{
    int ret      = 0;
    int div_low  = 0;
    int div_high = 0;

    switch (rate)
    {
        case 48000000:
            div_high = 0x15;
            div_low  = 0x999a;
            break;
        case 47999000:
            div_high = 0x15;
            div_low  = 0x99B7;
            break;
        case 48001000:
            div_high = 0x15;
            div_low  = 0x997c;
            break;
        case 0:
            div_high = 0;
            div_low  = 0;
            break;
        default:
            clk_err("no support to set rate(%ld)\n", rate);
            return -1;
            break;
    }

    OUTREG16(BASE_REG_AUPLL_PA + REG_ID_0B, div_low);
    OUTREG8(BASE_REG_AUPLL_PA + REG_ID_0C, div_high);

    return ret;
}

static long hal_clk_aupll_384m_round_rate(struct clk_hw *hw, unsigned long rate, unsigned long *parent_rate)
{
    unsigned long round_rate = 0;

    round_rate = rate;

    return round_rate;
}

static unsigned long hal_clk_aupll_384m_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    unsigned long rate = 0;
    int           div  = INREG16(GET_REG_ADDR8(BASE_REG_RIU_PA, 0x00141d16));

    switch (div)
    {
        case 0x999a:
            rate = 48000000;
            break;
        case 0x99B7:
            rate = 47999000;
            break;
        case 0x997c:
            rate = 48001000;
            break;
        case 0:
            rate = 0;
            break;
        default:
            clk_err("no support to recalc rate,current div is %d\n", div);
            break;
    }

    return rate;
}

struct clk_ops sstar_aupll_384m_ops = {
    .init        = hal_clk_aupll_384m_init,
    .enable      = hal_clk_aupll_384m_enable,
    .disable     = hal_clk_aupll_384m_disable,
    .is_enabled  = hal_clk_aupll_384m_is_enabled,
    .set_rate    = hal_clk_aupll_384m_set_rate,
    .round_rate  = hal_clk_aupll_384m_round_rate,
    .recalc_rate = hal_clk_aupll_384m_recalc_rate,
};

static u16 hal_clk_disp_oplf_get_pnl_lpll_gain(u16 idx)
{
    u16 *p_tbl = NULL;

    p_tbl = lpll_loop_gain;

    return (idx < HAL_CLK_DISP_PNL_SUPPORTED_LPLL_MAX) ? p_tbl[idx] : 1;
}

static u16 hal_clk_disp_oplf_get_pnl_lpll_div(u16 idx)
{
    u16 *p_tbl = NULL;

    p_tbl = lpll_loop_div;

    return (idx < HAL_CLK_DISP_PNL_SUPPORTED_LPLL_MAX) ? p_tbl[idx] : 1;
}

static void hal_clk_disp_lpll_dump_setting(u16 idx, u8 b_lpll_1)
{
    u16 start_idx;
    u16 end_idx;
    u16 reg_idx;

    start_idx = 0;
    end_idx   = start_idx + HAL_CLK_DISP_PNL_LPLL_REG_NUM;

    clk_dbg("%s %d, Idx:%d, Num(%d %d), b_lpll_1:%d\n", __FUNCTION__, __LINE__, idx, start_idx, end_idx, b_lpll_1);

    if (idx < HAL_CLK_DISP_PNL_SUPPORTED_LPLL_MAX)
    {
        for (reg_idx = start_idx; reg_idx < end_idx; reg_idx++)
        {
            if (lpll_setting_tbl[idx][reg_idx].address == 0xFFFFFFF)
            {
                // DrvSclOsDelayTask(lpll_setting_tbl[idx][reg_idx].value);
                continue;
            }
            if (b_lpll_1)
            {
                // unsupport disppll1, only support disppll0
            }
            else
            {
                // don't change enable state
                clk_dbg("%lx %x\n", HAL_CLK_REG_DISP_LPLL_0_40_L, lpll_setting_tbl[idx][reg_idx].address);
                if (HAL_CLK_REG_DISP_LPLL_0_40_L == lpll_setting_tbl[idx][reg_idx].address)
                {
                    u16 value = (INREG16(BASE_REG_DISPPLL_PA + REG_ID_40) & (BIT15));
                    value     = (lpll_setting_tbl[idx][reg_idx].value & 0x7fff) | value;
                    clk_dbg("%x \n", value);

                    OUTREG16(BASE_REG_RIU_PA + ((lpll_setting_tbl[idx][reg_idx].address) << 1), value);
                }
                else
                {
                    OUTREG16(BASE_REG_RIU_PA + ((lpll_setting_tbl[idx][reg_idx].address) << 1),
                             lpll_setting_tbl[idx][reg_idx].value);
                }
            }
        }
    }
}

static void hal_clk_disp_lpll_set_lpll_set(u32 lpll_set, u8 b_lpll_1)
{
    u16 lpll_set_lo, lpll_set_hi;

    lpll_set_lo = (u16)(lpll_set & 0x0000FFFF);
    lpll_set_hi = (u16)((lpll_set & 0x00FF0000) >> 16);

    if (b_lpll_1)
    {
        // unsupport disppll1, only support disppll0
    }
    else
    {
        OUTREG16(BASE_REG_DISPPLL_PA + REG_ID_48, lpll_set_lo);
        OUTREG16(BASE_REG_DISPPLL_PA + REG_ID_49, lpll_set_hi);
    }
}

static int hal_clk_disp_pll_set_rate(unsigned long rate, u16 disp_path)
{
    u8  ret = 1;
    U16 idx, loop_gain, loop_div;
    u32 dividen, divisor, lpll_set;

    if (IS_DATA_LANE_LESS_9M(rate))
    {
        idx = HAL_CLK_DISP_PNL_SUPPORTED_LPLL_MAX;
        ret = 0;
    }
    else if (IS_DATA_LANE_BPS_9M_TO_9_5M(rate))
        idx = HAL_CLK_DISP_PNL_SUPPORTED_LPLL_MAX;
    else if (IS_DATA_LANE_BPS_12_5M_TO_25M(rate))
        idx = HAL_CLK_DISP_PNL_SUPPORTED_LPLL_HS_LVDS_CH_12D5TO25MHZ;
    else if (IS_DATA_LANE_BPS_25M_TO_50M(rate))
        idx = HAL_CLK_DISP_PNL_SUPPORTED_LPLL_HS_LVDS_CH_25TO50MHZ;
    else if (IS_DATA_LANE_BPS_50M_TO_100M(rate))
        idx = HAL_CLK_DISP_PNL_SUPPORTED_LPLL_HS_LVDS_CH_50TO100MHZ;
    else if (IS_DATA_LANE_BPS_100M_TO_312_5M(rate))
        idx = HAL_CLK_DISP_PNL_SUPPORTED_LPLL_HS_LVDS_CH_100TO312D5MHZ;
    else
    {
        idx = HAL_CLK_DISP_PNL_SUPPORTED_LPLL_MAX;
        ret = 0;
    }

    if (ret == 0)
    {
        clk_err("%s %d, DCLK out of range: %ld\n", __FUNCTION__, __LINE__, rate);
        return -1;
    }

    if (idx != HAL_CLK_DISP_PNL_SUPPORTED_LPLL_MAX)
    {
        loop_div  = hal_clk_disp_oplf_get_pnl_lpll_div(idx);
        loop_gain = hal_clk_disp_oplf_get_pnl_lpll_gain(idx);

        dividen  = ((u32)432 * (u32)524288 * (u32)loop_gain);
        divisor  = rate * (u32)loop_div / 1000000;
        lpll_set = dividen / divisor;

        clk_dbg("%s %d, Idx:%d, LoopGain:%d, LoopDiv:%d, dclk=%ld, Divden:0x%x, Divisor:0x%x, LpllSe:0x%x\n",
                __FUNCTION__, __LINE__, idx, loop_gain, loop_div, rate, dividen, divisor, lpll_set);

        hal_clk_disp_lpll_dump_setting(idx, disp_path);
        hal_clk_disp_lpll_set_lpll_set(lpll_set, disp_path);
    }
    else
        return -1;

    return 0;
}

static int hal_clk_disppll_init(struct clk_hw *hw)
{
    U16 u16regval;
    u16regval = INREG16(BASE_REG_DISPPLL_PA + REG_ID_40);
    if (!(u16regval & 0x8000))
    {
        clk_dbg("[%s] disppll already init, skip\n", __func__);
        return 0;
    }

    /*
     * set disppll to 312p5M
     */
    OUTREG16(BASE_REG_DISPPLL_PA + REG_ID_48, 0x1e50);
    OUTREG8(BASE_REG_DISPPLL_PA + REG_ID_49, 0x16);

    OUTREG16(BASE_REG_DISPPLL_PA + REG_ID_40, 0x8A81);
    OUTREG16(BASE_REG_DISPPLL_PA + REG_ID_41, 0x0420);
    OUTREG16(BASE_REG_DISPPLL_PA + REG_ID_42, 0x0013);

    return 0;
}

static int hal_clk_disppll_enable(struct clk_hw *hw)
{
    CLRREG16(BASE_REG_DISPPLL_PA + REG_ID_40, BIT15);
    return 0;
}

static void hal_clk_disppll_disable(struct clk_hw *hw)
{
    SETREG16(BASE_REG_DISPPLL_PA + REG_ID_40, BIT15);
}

static int hal_clk_disppll_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_DISPPLL_PA + REG_ID_40) & (BIT15)) == 0x0000);
}

static int hal_clk_disppll_set_rate(struct clk_hw *hw, unsigned long rate, unsigned long parent_rate)
{
    return hal_clk_disp_pll_set_rate(rate, 0);
}

static long hal_clk_disppll_round_rate(struct clk_hw *hw, unsigned long rate, unsigned long *parent_rate)
{
    unsigned long round_rate = 0;
    round_rate               = rate;
    return round_rate;
}

static unsigned long hal_clk_disppll_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    unsigned long recalc_rate = 0, vco = 0;
    U16           input_div1, loop_div1, loop_div2, scalar_div1, scalar_div2;
    u32           val, lpllset, lpllset_lo, lpllset_hi;

    // vco  = 432 * 524288 / lpllset / (1 << input_div1) * (1 << loop_div1) * loop_div2
    // freq = vco / (1 << scalar_div1) / scalar_div2
    //
    // lpllset     :  [0x1037, 0x48] + [0x1037, 0x49] << 16
    // input_div1  :  [0x1037, 0x41, ( 1, 0)]
    // loop_div1   :  [0x1037, 0x41, ( 5, 4)]
    // loop_div2   :  [0x1037, 0x41, (11, 8)]
    // scalar_div1 :  [0x1037, 0x42, ( 1, 0)]
    // scalar_div2 :  [0x1037, 0x42, ( 7, 4)]

    lpllset_lo = INREG16(BASE_REG_DISPPLL_PA + REG_ID_48);
    lpllset_hi = INREG8(BASE_REG_DISPPLL_PA + REG_ID_49);
    lpllset    = lpllset_lo + (lpllset_hi << 16);

    val        = INREG16(BASE_REG_DISPPLL_PA + REG_ID_41);
    input_div1 = (val & 0x00f);
    loop_div1  = (val & 0x0f0) >> 4;
    loop_div2  = (val & 0xf00) >> 8;

    val         = INREG16(BASE_REG_DISPPLL_PA + REG_ID_42);
    scalar_div1 = (val & 0x0f);
    scalar_div2 = (val & 0xf0) >> 4;

    vco         = div64_u64(432000000llu * 524288, lpllset) / (1 << input_div1) * loop_div2 * (1 << loop_div1);
    recalc_rate = vco / (1 << scalar_div1) / scalar_div2;
    clk_dbg("lpllset:0x%x, input_div1:0x%x, loop_div1:0x%x, loop_div2:0x%x scalar_div1:0x%x scalar_div2:0x%x vco:%ld\n",
            lpllset, input_div1, loop_div1, loop_div2, scalar_div1, scalar_div2, vco);
    return recalc_rate;
}

struct clk_ops sstar_disppll_ops = {
    .init        = hal_clk_disppll_init,
    .enable      = hal_clk_disppll_enable,
    .disable     = hal_clk_disppll_disable,
    .is_enabled  = hal_clk_disppll_is_enabled,
    .set_rate    = hal_clk_disppll_set_rate,
    .round_rate  = hal_clk_disppll_round_rate,
    .recalc_rate = hal_clk_disppll_recalc_rate,
};

static int hal_clk_miupll_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_MIUPLL_PA + REG_ID_01) & (BIT8)) == 0x0000);
}

static unsigned long hal_clk_miupll_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    int recalc_rate = 0;
    U32 val         = 0;
    u8  input_div = 0, loop_div1 = 0, output_div = 0, loop_div2 = 0;

    // vco = 24 / input_div * (1 << loop_div1) * output_div / (loop_div2 + 2)
    //
    // input_div  : [1031, 0x02, ( 5: 4)]
    //     00,01: 1
    //     01,11: 2
    // loop_div1  : [1031, 0x02, ( 9: 8)]
    // output_div : [1031, 0x03, ( 7: 0)]
    // loop_div2  : [1031, 0x03, (10: 8)]

    val       = INREG16(BASE_REG_MIUPLL_PA + REG_ID_02);
    input_div = (((val & (BIT4 | BIT5)) >> 4) & 0x01) == 0 ? 1 : 2;
    loop_div1 = ((val & (BIT8 | BIT9)) >> 8);

    val        = INREG16(BASE_REG_MIUPLL_PA + REG_ID_03);
    output_div = (val & 0xff);
    loop_div2  = (val >> 8);

    recalc_rate = ((24000000 / input_div * (1 << loop_div1) * output_div / (loop_div2 + 2)));
    clk_dbg("[%s]recalc_rate %d \r\n", __func__, (int)recalc_rate);

    return recalc_rate;
}

struct clk_ops sstar_miupll_ops = {
    .is_enabled  = hal_clk_miupll_is_enabled,
    .recalc_rate = hal_clk_miupll_recalc_rate,
};

static int hal_clk_spipll_init(struct clk_hw *hw)
{
    OUTREG16(BASE_REG_SPIPLL_PA + REG_ID_00, 0x7617);
    OUTREG16(BASE_REG_SPIPLL_PA + REG_ID_01, 0x0042);
    OUTREG16(BASE_REG_SPIPLL_PA + REG_ID_36, 0x0000);
    OUTREG16(BASE_REG_SPIPLL_PA + REG_ID_32, 0x0001);
    OUTREG16(BASE_REG_SPIPLL_PA + REG_ID_33, 0x0000);
    OUTREG16(BASE_REG_SPIPLL_PA + REG_ID_34, 0x0000);
    OUTREG16(BASE_REG_SPIPLL_PA + REG_ID_35, 0x0004);
    OUTREG16(BASE_REG_SPIPLL_PA + REG_ID_37, 0x0000);

    return 0;
}

static int hal_clk_spipll_enable(struct clk_hw *hw)
{
    CLRREG16(BASE_REG_SPIPLL_PA + REG_ID_36, BIT0);
    return 0;
}

static void hal_clk_spipll_disable(struct clk_hw *hw)
{
    SETREG16(BASE_REG_SPIPLL_PA + REG_ID_36, BIT0);
}

static int hal_clk_spipll_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_SPIPLL_PA + REG_ID_36) & (BIT0)) == 0x0000);
}

static unsigned long hal_clk_spipll_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    int recalc_rate     = 0;
    u32 synth_set       = 0;
    u8  input_div_first = 0;
    u8  input_div       = 0;
    u8  loop_div_first  = 0;
    u8  loop_div_second = 0;
    u8  loop_div        = 0;
    u8  post_div_reg    = 0;
    u8  post_div        = 0;

    synth_set       = INREG16(BASE_REG_SPIPLL_PA + REG_ID_00) + (INREG16(BASE_REG_SPIPLL_PA + REG_ID_01) << 16);
    input_div_first = INREG8(BASE_REG_SPIPLL_PA + REG_ID_33);
    input_div       = 1 << input_div_first;
    loop_div_first  = INREG8(BASE_REG_SPIPLL_PA + REG_ID_34);
    loop_div_second = INREG8(BASE_REG_SPIPLL_PA + REG_ID_35);
    loop_div        = ((loop_div_second % 16 == 0) ? 1 : loop_div_second % 16) * (1 << loop_div_first);
    post_div_reg    = INREG8(BASE_REG_SPIPLL_PA + REG_ID_37);
    post_div        = (post_div_reg < 6) ? ((post_div_reg < 2) ? 2 : (post_div_reg * 2)) : 16;

    recalc_rate = (div64_u64(432000000llu * 524288, synth_set) / input_div * loop_div) / post_div;

    clk_dbg("[%s]recalc_rate %lu \r\n", __func__, (int)recalc_rate);

    return recalc_rate;
}

static long hal_clk_spipll_round_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long *parent_rate)
{
    U16 index;
    for (index = 0; index < sizeof(spipll_synth_tbl) / sizeof(hal_spipll_table); index++)
    {
        if (rate <= spipll_synth_tbl[index].frequency)
        {
            return spipll_synth_tbl[index].frequency;
        }
    }
    return 216000000;
}

static int hal_clk_spipll_set_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long parent_rate)
{
    U16 index;

    if ((rate == 104000000) || (rate == 160000000) || (rate == 172000000) || (rate == 208000000) || (rate == 216000000))
    {
        for (index = 0; index < sizeof(spipll_synth_tbl) / sizeof(hal_spipll_table); index++)
        {
            if (spipll_synth_tbl[index].frequency == rate)
            {
                OUTREG16(BASE_REG_SPIPLL_PA + REG_ID_00, spipll_synth_tbl[index].synthesizer & 0xFFFF);
                OUTREG16(BASE_REG_SPIPLL_PA + REG_ID_01, (spipll_synth_tbl[index].synthesizer >> 16) & 0xFF);
                OUTREG16(BASE_REG_SPIPLL_PA + REG_ID_33, spipll_synth_tbl[index].input_div_first & 0x3);
                OUTREG16(BASE_REG_SPIPLL_PA + REG_ID_34, spipll_synth_tbl[index].loop_div_first & 0x3);
                OUTREG16(BASE_REG_SPIPLL_PA + REG_ID_35, spipll_synth_tbl[index].loop_div_second & 0xFF);
                OUTREG16(BASE_REG_SPIPLL_PA + REG_ID_37, spipll_synth_tbl[index].post_div);
                OUTREG16(BASE_REG_SPIPLL_PA + REG_ID_31, 0x0001);
            }
        }
    }
    else
    {
        clk_err("\nunsupported spipll rate %lu\n\n", rate);
        return -1;
    }
    return 0;
}

struct clk_ops sstar_spipll_ops = {
    .init        = hal_clk_spipll_init,
    .enable      = hal_clk_spipll_enable,
    .disable     = hal_clk_spipll_disable,
    .is_enabled  = hal_clk_spipll_is_enabled,
    .recalc_rate = hal_clk_spipll_recalc_rate,
    .round_rate  = hal_clk_spipll_round_rate,
    .set_rate    = hal_clk_spipll_set_rate,
};

static int hal_clk_qspipll_init(struct clk_hw *hw)
{
    /*
     * set qspipll to 208M
     */
    OUTREG16(BASE_REG_QSPIPLL_PA + REG_ID_00, 0x3aef);
    OUTREG16(BASE_REG_QSPIPLL_PA + REG_ID_01, 0x0021);
    OUTREG16(BASE_REG_QSPIPLL_PA + REG_ID_36, 0x0000);
    OUTREG16(BASE_REG_QSPIPLL_PA + REG_ID_32, 0x0001);
    OUTREG16(BASE_REG_QSPIPLL_PA + REG_ID_33, 0x0000);
    OUTREG16(BASE_REG_QSPIPLL_PA + REG_ID_34, 0x0000);
    OUTREG16(BASE_REG_QSPIPLL_PA + REG_ID_35, 0x0004);
    OUTREG16(BASE_REG_QSPIPLL_PA + REG_ID_37, 0x0000);

    return 0;
}

static int hal_clk_qspipll_enable(struct clk_hw *hw)
{
    CLRREG16(BASE_REG_QSPIPLL_PA + REG_ID_36, BIT0);
    return 0;
}

static void hal_clk_qspipll_disable(struct clk_hw *hw)
{
    SETREG16(BASE_REG_QSPIPLL_PA + REG_ID_36, BIT0);
}

static int hal_clk_qspipll_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_QSPIPLL_PA + REG_ID_36) & (BIT0)) == 0x0000);
}

static unsigned long hal_clk_qspipll_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
    int recalc_rate = 0;
    u32 synth_set;
    u8  input_div;
    u8  output_div      = 0;
    u8  output_div_reg  = 0;
    u8  loop_div_first  = 0;
    u8  loop_div_second = 0;

    synth_set      = INREG16(BASE_REG_QSPIPLL_PA + REG_ID_00) + (INREG16(BASE_REG_QSPIPLL_PA + REG_ID_01) << 16);
    input_div      = 1 << (INREG8(BASE_REG_QSPIPLL_PA + REG_ID_33) & (0x0003));
    loop_div_first = 1 << (INREG8(BASE_REG_QSPIPLL_PA + REG_ID_34) & (0x0003));
    // loop_div_second: 0~2 dont use; 16~255 not support
    loop_div_second = INREG8(BASE_REG_QSPIPLL_PA + REG_ID_35);
    output_div_reg  = INREG8(BASE_REG_QSPIPLL_PA + REG_ID_37);
    output_div      = (output_div_reg < 6) ? ((output_div_reg < 2) ? 2 : (output_div_reg * 2)) : 16;
    recalc_rate =
        div64_u64(432000000llu * 524288, synth_set) * loop_div_first * loop_div_second / output_div / input_div;

    clk_dbg("[%s]recalc_rate %lu \r\n", __func__, (int)recalc_rate);

    return recalc_rate;
}

static long hal_clk_qspipll_round_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long *parent_rate)
{
    U16 index;
    for (index = 0; index < sizeof(qspipll_synth_tbl) / sizeof(hal_spipll_table); index++)
    {
        if (rate <= qspipll_synth_tbl[index].frequency)
        {
            return qspipll_synth_tbl[index].frequency;
        }
    }
    return 208000000;
}

static int hal_clk_qspipll_set_rate(struct clk_hw *clk_hw, unsigned long rate, unsigned long parent_rate)
{
    U16 index;

    if ((rate == 108000000) || (rate == 208000000))
    {
        for (index = 0; index < sizeof(qspipll_synth_tbl) / sizeof(hal_spipll_table); index++)
        {
            if (qspipll_synth_tbl[index].frequency == rate)
            {
                OUTREG16(BASE_REG_QSPIPLL_PA + REG_ID_00, qspipll_synth_tbl[index].synthesizer & 0xFFFF);
                OUTREG16(BASE_REG_QSPIPLL_PA + REG_ID_01, (qspipll_synth_tbl[index].synthesizer >> 16) & 0xFF);
                OUTREG16(BASE_REG_QSPIPLL_PA + REG_ID_33, qspipll_synth_tbl[index].input_div_first & 0x3);
                OUTREG16(BASE_REG_QSPIPLL_PA + REG_ID_34, qspipll_synth_tbl[index].loop_div_first & 0x3);
                OUTREG16(BASE_REG_QSPIPLL_PA + REG_ID_35, qspipll_synth_tbl[index].loop_div_second & 0xFF);
            }
        }
    }
    else
    {
        clk_err("\nunsupported qspipll rate %lu\n\n", rate);
        return -1;
    }
    return 0;
}

struct clk_ops sstar_qspipll_ops = {
    .init        = hal_clk_qspipll_init,
    .enable      = hal_clk_qspipll_enable,
    .disable     = hal_clk_qspipll_disable,
    .is_enabled  = hal_clk_qspipll_is_enabled,
    .recalc_rate = hal_clk_qspipll_recalc_rate,
    .round_rate  = hal_clk_qspipll_round_rate,
    .set_rate    = hal_clk_qspipll_set_rate,
};

static int hal_clk_pm_timer4_enable(struct clk_hw *hw)
{
    SETREG8(BASE_REG_PM_SLEEP_PA + REG_ID_33, BIT0);

    return 0;
}

static void hal_clk_pm_timer4_disable(struct clk_hw *hw)
{
    CLRREG8(BASE_REG_PM_SLEEP_PA + REG_ID_33, BIT0);
}

static int hal_clk_pm_timer4_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_PM_SLEEP_PA + REG_ID_33) & (BIT0)) == BIT0);
}

struct clk_ops sstar_pm_timer4_ops = {
    .enable     = hal_clk_pm_timer4_enable,
    .disable    = hal_clk_pm_timer4_disable,
    .is_enabled = hal_clk_pm_timer4_is_enabled,
};

static int hal_clk_pm_timer5_enable(struct clk_hw *hw)
{
    SETREG8(BASE_REG_PM_SLEEP_PA + REG_ID_33, BIT1);

    return 0;
}

static void hal_clk_pm_timer5_disable(struct clk_hw *hw)
{
    CLRREG8(BASE_REG_PM_SLEEP_PA + REG_ID_33, BIT1);
}

static int hal_clk_pm_timer5_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_PM_SLEEP_PA + REG_ID_33) & (BIT1)) == BIT1);
}

struct clk_ops sstar_pm_timer5_ops = {
    .enable     = hal_clk_pm_timer5_enable,
    .disable    = hal_clk_pm_timer5_disable,
    .is_enabled = hal_clk_pm_timer5_is_enabled,
};

static int hal_clk_pm_timer6_enable(struct clk_hw *hw)
{
    SETREG8(BASE_REG_PM_SLEEP_PA + REG_ID_33, BIT2);

    return 0;
}

static void hal_clk_pm_timer6_disable(struct clk_hw *hw)
{
    CLRREG8(BASE_REG_PM_SLEEP_PA + REG_ID_33, BIT2);
}

static int hal_clk_pm_timer6_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_PM_SLEEP_PA + REG_ID_33) & (BIT2)) == BIT2);
}

struct clk_ops sstar_pm_timer6_ops = {
    .enable     = hal_clk_pm_timer6_enable,
    .disable    = hal_clk_pm_timer6_disable,
    .is_enabled = hal_clk_pm_timer6_is_enabled,
};

static int hal_clk_pm_timer7_enable(struct clk_hw *hw)
{
    SETREG8(BASE_REG_PM_SLEEP_PA + REG_ID_33, BIT3);

    return 0;
}

static void hal_clk_pm_timer7_disable(struct clk_hw *hw)
{
    CLRREG8(BASE_REG_PM_SLEEP_PA + REG_ID_33, BIT3);
}

static int hal_clk_pm_timer7_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_PM_SLEEP_PA + REG_ID_33) & (BIT3)) == BIT3);
}

struct clk_ops sstar_pm_timer7_ops = {
    .enable     = hal_clk_pm_timer7_enable,
    .disable    = hal_clk_pm_timer7_disable,
    .is_enabled = hal_clk_pm_timer7_is_enabled,
};

int hal_clk_nullclk_init(struct clk_hw *clk_hw)
{
    printk(KERN_DEBUG "%s ops not implemented\r\n", clk_hw_get_name(clk_hw));
    return 0;
}

struct clk_ops sstar_nullclk_ops = {
    .init = hal_clk_nullclk_init,
};

static struct
{
    u16 offset;
    u16 value;
} isp_miu_arb[] = {
    // for read clients
    {0x10, 0}, // hpmask
    {0x14, 0}, // req mask
    {0x16, 0}, // flowctrl settings: 0x16 ~ 0x1A
    {0x17, 0},
    {0x18, 0},
    {0x19, 0},
    {0x1A, 0},
    {0x20, 0}, // burst settings: 0x20 ~ 0x23
    {0x21, 0},
    {0x22, 0},
    {0x23, 0},
    {0x28, 0}, // limit mask
    {0x2D, 0}, // priority type: 0x2D ~ 0x2E
    {0x2E, 0},
    // for write clients
    {0x40, 0}, // hpmask
    {0x44, 0}, // req mask
    {0x46, 0}, // flowctrl settings: 0x46 ~ 0x4A
    {0x47, 0},
    {0x48, 0},
    {0x49, 0},
    {0x4A, 0},
    {0x50, 0}, // burst settings: 0x50 ~ 0x53
    {0x51, 0},
    {0x52, 0},
    {0x53, 0},
    {0x58, 0}, // limit mask
    {0x68, 0}, // priority type: 0x68 ~ 0x69
    {0x69, 0},
    {0x7F, 0},
};

static u8 isp_miu_arb_dirty = 0;
static u8 isp_mtcmos_flag   = 0;

static int hal_clk_mtcmos_isp_enable(struct clk_hw *hw)
{
    int i;

    if (INREG16(BASE_REG_CHIPTOP_PA + REG_ID_6C) & (BIT9))
    {
        printk("[%s] clk_mtcmos_isp already enabled!\n", __FUNCTION__);
        return 0;
    }

    printk(KERN_DEBUG "%s\n", __FUNCTION__);

    // [5] reg_isp0_power_off = 0
    CLRREG16(BASE_REG_CHIPTOP_PA + REG_ID_6C, BIT5);
    // [1] reg_isp0_iso_en = 0
    CLRREG16(BASE_REG_CHIPTOP_PA + REG_ID_6C, BIT1);
    // [14] reg_sw_rstz_isp0 = 1
    SETREG16(BASE_REG_CHIPTOP_PA + REG_ID_1F, BIT14);
    // sram pg shut down, bit 7/8/9/12 = 0
    CLRREG16(BASE_REG_DIG_GP_CTRL + REG_ID_12, BIT7 | BIT8 | BIT9 | BIT12);
    // sram shut down, bit 7/8/9/12 = 0
    CLRREG16(BASE_REG_DIG_GP_CTRL + REG_ID_10, BIT7 | BIT8 | BIT9 | BIT12);

    // wait power up
    udelay(2);

    if (isp_miu_arb_dirty)
    {
        // restore miu settings
        for (i = 0; i < ARRAY_SIZE(isp_miu_arb); i++)
        {
            OUTREG16(BASE_REG_MIU_GRP_ISP0 + BK_REG(isp_miu_arb[i].offset), isp_miu_arb[i].value);
        }
    }

    isp_mtcmos_flag = 1;

    // toggle
    OUTREG16(BASE_REG_MIU_GRP_ISP0 + REG_ID_13, 0x0017);
    OUTREG16(BASE_REG_MIU_GRP_ISP0 + REG_ID_43, 0x0017);
    SETREG16(BASE_REG_MIU_GRP_ISP0 + REG_ID_6B, BIT9);

    return 0;
}

static void hal_clk_mtcmos_isp_disable(struct clk_hw *hw)
{
    int i;

    if ((INREG16(BASE_REG_CHIPTOP_PA + REG_ID_6C) & (BIT9)) == 0)
    {
        printk("[%s] clk_mtcmos_isp already disabled!\n", __FUNCTION__);
        return;
    }

    printk(KERN_DEBUG "%s\n", __FUNCTION__);

    if (isp_mtcmos_flag)
    {
        // save miu settings
        for (i = 0; i < ARRAY_SIZE(isp_miu_arb); i++)
        {
            isp_miu_arb[i].value = INREG16(BASE_REG_MIU_GRP_ISP0 + BK_REG(isp_miu_arb[i].offset));
        }
        // miu settings must be saved after enable, otherwise isp_miu_arb restore the default value
        isp_mtcmos_flag = 0;
    }
    isp_miu_arb_dirty = 1;
    // sram shut down, bit 7/8/9/12 = 1
    SETREG16(BASE_REG_DIG_GP_CTRL + REG_ID_10, BIT7 | BIT8 | BIT9 | BIT12);
    // sram pg shut down, bit 7/8/9/12 = 1
    SETREG16(BASE_REG_DIG_GP_CTRL + REG_ID_12, BIT7 | BIT8 | BIT9 | BIT12);
    // [14] reg_sw_rstz_isp0 = 0
    CLRREG16(BASE_REG_CHIPTOP_PA + REG_ID_1F, BIT14);
    // [1] reg_isp0_iso_en = 1
    SETREG16(BASE_REG_CHIPTOP_PA + REG_ID_6C, BIT1);
    // [5] reg_isp0_power_off = 1
    SETREG16(BASE_REG_CHIPTOP_PA + REG_ID_6C, BIT5);
}

static int hal_clk_mtcmos_isp_is_enabled(struct clk_hw *hw)
{
    return ((INREG16(BASE_REG_CHIPTOP_PA + REG_ID_6C) & (BIT9)) == BIT9);
}

struct clk_ops sstar_mtcmos_isp_ops = {
    .enable     = hal_clk_mtcmos_isp_enable,
    .disable    = hal_clk_mtcmos_isp_disable,
    .is_enabled = hal_clk_mtcmos_isp_is_enabled,
};

static const struct of_device_id hal_clk_complex_clk_match[] = {
    {
        .name = "CLK_cpupll_clk",
        .data = &sstar_cpuclk_ops,
    },
    {
        .name = "CLK_fuart_synth_out",
        .data = &sstar_fuart_synth_out_ops,
    },
    {
        .name = "CLK_fuart0_synth_out",
        .data = &sstar_fuart0_synth_out_ops,
    },
    {
        .name = "CLK_fuart1_synth_out",
        .data = &sstar_fuart1_synth_out_ops,
    },
    {
        .name = "CLK_fuart2_synth_out",
        .data = &sstar_fuart2_synth_out_ops,
    },
    {
        .name = "CLK_fuart3_synth_out",
        .data = &sstar_fuart3_synth_out_ops,
    },
    {
        .name = "CLK_fuart4_synth_out",
        .data = &sstar_fuart4_synth_out_ops,
    },
    {
        .name = "CLK_fuart5_synth_out",
        .data = &sstar_fuart5_synth_out_ops,
    },
    {
        .name = "CLK_fuart6_synth_out",
        .data = &sstar_fuart6_synth_out_ops,
    },
    {
        .name = "CLK_fuart7_synth_out",
        .data = &sstar_fuart7_synth_out_ops,
    },
    {
        .name = "CLK_fuart8_synth_out",
        .data = &sstar_fuart8_synth_out_ops,
    },
    {
        .name = "CLK_upll_960m",
        .data = &sstar_upll_960m_ops,
    },
    {
        .name = "CLK_upll_480m",
        .data = &sstar_upll_480m_ops,
    },
    {
        .name = "CLK_upll_384m",
        .data = &sstar_upll_384m_ops,
    },
    {
        .name = "CLK_upll_320m",
        .data = &sstar_upll_320m_ops,
    },
    {
        .name = "CLK_ipupll_clk",
        .data = &sstar_ipupll_ops,
    },
    {
        .name = "CLK_bachpll_384m",
        .data = &sstar_bachpll_384m_ops,
    },
    {
        .name = "CLK_fcie_1x_p",
        .data = &sstar_fcie_1x_p_ops,
    },
    {
        .name = "CLK_fcie_2x_p",
        .data = &sstar_fcie_2x_p_ops,
    },
    {
        .name = "CLK_aupll_384m",
        .data = &sstar_aupll_384m_ops,
    },
    {
        .name = "CLK_disppll_clk",
        .data = &sstar_disppll_ops,
    },
    {
        .name = "CLK_miupll_clk",
        .data = &sstar_miupll_ops,
    },
    {
        .name = "CLK_spi_synth_pll",
        .data = &sstar_spipll_ops,
    },
    {
        .name = "CLK_qspi_synth_pll",
        .data = &sstar_qspipll_ops,
    },
    {
        .name = "CLK_pm_timer4",
        .data = &sstar_pm_timer4_ops,
    },
    {
        .name = "CLK_pm_timer5",
        .data = &sstar_pm_timer5_ops,
    },
    {
        .name = "CLK_pm_timer6",
        .data = &sstar_pm_timer6_ops,
    },
    {
        .name = "CLK_pm_timer7",
        .data = &sstar_pm_timer7_ops,
    },
    {
        .name = "CLK_mtcmos_isp",
        .data = &sstar_mtcmos_isp_ops,
    },
    {},
};
MODULE_DEVICE_TABLE(of, hal_clk_complex_clk_match);

#ifdef CONFIG_PM_SLEEP
static int hal_complex_clk_suspend(void)
{
    struct hal_clk_pll_info *ss_clk;

    list_for_each_entry(ss_clk, &hal_pll_init_list, list)
    {
        if (ss_clk->pll_ops->is_enabled)
        {
            ss_clk->enable = ss_clk->pll_ops->is_enabled(NULL);
        }
        if (ss_clk->pll_ops->set_rate)
        {
            ss_clk->rate_save = ss_clk->pll_ops->recalc_rate(NULL, 0);
        }
    }

    clk_dbg("hal_complex_clk_suspend\n");

    return 0;
}

static void hal_complex_clk_resume(void)
{
    struct hal_clk_pll_info *ss_clk;
    unsigned long            round_rate = 0;

    list_for_each_entry(ss_clk, &hal_pll_init_list, list)
    {
        // ss_clk->pll_ops->init(NULL);
        if (ss_clk->pll_ops->enable && ss_clk->enable)
        {
            ss_clk->pll_ops->enable(NULL);
        }
        if (ss_clk->pll_ops->disable && !ss_clk->enable)
        {
            ss_clk->pll_ops->disable(NULL);
        }
        if (ss_clk->pll_ops->set_rate)
        {
            if (ss_clk->pll_ops->round_rate)
            {
                round_rate = ss_clk->pll_ops->round_rate(NULL, ss_clk->rate_save, 0);
            }
            else
            {
                round_rate = ss_clk->rate_save;
            }
            ss_clk->pll_ops->set_rate(NULL, round_rate, 0);
        }
    }

    clk_dbg("hal_complex_clk_resume\n");
}

struct syscore_ops hal_complex_clk_syscore_ops = {
    .suspend = hal_complex_clk_suspend,
    .resume  = hal_complex_clk_resume,
};
#endif

static void __init hal_clk_clk_complex_init(struct device_node *node)
{
    struct clk *               clk;
    struct clk_hw *            clk_hw       = NULL;
    struct clk_init_data       init         = {};
    const char **              parent_names = NULL;
    u32                        i;
    const struct of_device_id *match;
    u32                        ignore = 0;
#ifdef CONFIG_PM_SLEEP
    struct hal_clk_pll_info *complex_clk = NULL;
#endif

    clk_dbg(" @ %s ,node_name:%s \r\n", __func__, node->name);

    match  = of_match_node(hal_clk_complex_clk_match, node);
    clk_hw = kzalloc(sizeof(struct clk_hw), GFP_KERNEL);
#ifdef CONFIG_PM_SLEEP
    complex_clk = kzalloc(sizeof(struct hal_clk_pll_info), GFP_KERNEL);
#endif

    if (!clk_hw)
        goto fail;

    if (!of_property_read_u32(node, "ignore", &ignore))
    {
        if (ignore)
        {
            pr_debug("<%s> ignore gate clock\n", node->name);
            init.flags = CLK_IGNORE_UNUSED;
        }
    }

    clk_hw->init = &init;
    init.name    = node->name;

    if (match && match->data)
        init.ops = match->data;
    else
        init.ops = &sstar_nullclk_ops;

    if (init.ops == &sstar_cpuclk_ops)
        init.flags = CLK_GET_RATE_NOCACHE;

    init.num_parents = of_clk_get_parent_count(node);
    if (init.num_parents < 1)
    {
        clk_err("[%s] %s have no parent\n", __func__, node->name);
        goto fail;
    }
    else
    {
        parent_names = kzalloc(sizeof(char *) * init.num_parents, GFP_KERNEL);
        clk_dbg(" @parent_names 0x%lx \r\n", (long unsigned int)parent_names);
        if (!parent_names)
            goto fail;

        for (i = 0; i < init.num_parents; i++)
        {
            parent_names[i] = of_clk_get_parent_name(node, i);
        }

        init.parent_names = parent_names;
    }
    clk = clk_register(NULL, clk_hw);
    if (IS_ERR(clk))
    {
        clk_err("[%s] Fail to register %s\n", __func__, node->name);
        goto fail;
    }
    else
    {
        clk_dbg("[%s] %s register success\n", __func__, node->name);
    }
    of_clk_add_provider(node, of_clk_src_simple_get, clk);
    clk_register_clkdev(clk, node->name, NULL);

#ifdef CONFIG_PM_SLEEP
    if (!of_property_read_bool(node, "str-ignore"))
    {
        complex_clk->name    = node->name;
        complex_clk->pll_ops = init.ops;
        list_add_tail(&complex_clk->list, &hal_pll_init_list);
    }
    else
    {
        kfree(complex_clk);
        complex_clk = NULL;
    }
    if (!_is_syscore_register)
    {
        register_syscore_ops(&hal_complex_clk_syscore_ops);
        _is_syscore_register = 1;
    }
#endif

    kfree(parent_names);
    return;

fail:
#ifdef CONFIG_PM_SLEEP
    kfree(complex_clk);
#endif
    kfree(parent_names);
    kfree(clk_hw);
}

CLK_OF_DECLARE(hal_clk_clk_complex, "sstar,complex-clock", hal_clk_clk_complex_init);
