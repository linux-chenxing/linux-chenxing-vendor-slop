/*
 * drv_mcu.c- Sigmastar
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

#include <linux/err.h>
#include <linux/slab.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/input.h>

#include <gpio.h>
#include <ms_msys.h>
#include <ms_platform.h>
#include <drv_gpio.h>
#include <registers.h>

#define IR_MODE_RC5 0
#define IR_MODE_NEC 1

#define IR_KEY_NR     CONFIG_IR_KEY_NR
#define CEC_OPCODE_NR CONFIG_CEC_OPCODE_NR
#define GPIO_SIZE     (ALIGN(PAD_PM_NR, 8) / 8)

#define GPIO_EDGE_FALLING 0x00
#define GPIO_EDGE_RISING  0x01

#define SAR_REF_1V8 0x00
#define SAR_REF_1V  0x01

/*
 * define wakeup source
 */
enum
{
    NON_WAKEUP = 0,
    IR_WAKEUP_START,
    CEC_WAKEUP_START  = IR_WAKEUP_START + IR_KEY_NR,
    GPIO_WAKEUP_START = CEC_WAKEUP_START + CEC_OPCODE_NR,
};

struct mcu_info_t
{
    unsigned long     base;
    u8                ir_nr;
    u8                ir_enable;
    u8                ir_mode;
    u16               ir_cust[IR_KEY_NR];
    u8                ir_key[IR_KEY_NR];
    u16               ir_code[IR_KEY_NR];
    u8                cec_nr;
    u8                cec_enable;
    u8                cec_pad;
    u8                cec_opcode[CEC_OPCODE_NR];
    u8                gpio_enable[GPIO_SIZE];
    u8                gpio_edge[GPIO_SIZE];
    u16               gpio_code[PAD_PM_NR];
    u8                sar_enable[PAD_SAR_NR];
    u8                sar_ref[PAD_SAR_NR];
    u16               sar_lo_th[PAD_SAR_NR];
    u16               sar_hi_th[PAD_SAR_NR];
    char *            cmdline;
    struct input_dev *input;
#ifdef CONFIG_PM_SLEEP
    u32 suspend_count;
#endif
};

static char mcu_wakeup_source[32];

static struct mcu_info_t mcu_info;

void mcu_write_config(void)
{
    u8            i;
    u8            ir_cfg  = 0;
    u8            cec_cfg = 0;
    u8            sar_cfg = 0;
    void __iomem *base    = (void __iomem *)mcu_info.base;

    ir_cfg = (mcu_info.ir_mode << 1) | (mcu_info.ir_enable);
    writeb(ir_cfg, base++);
    if (!((unsigned long)base % 2))
    {
        base += 2;
    }
    for (i = 0; i < IR_KEY_NR; i++)
    {
        writeb(((mcu_info.ir_cust[i] >> 0) & 0xFF), base++);
        if (!((unsigned long)base % 2))
        {
            base += 2;
        }

        writeb(((mcu_info.ir_cust[i] >> 8) & 0xFF), base++);
        if (!((unsigned long)base % 2))
        {
            base += 2;
        }

        writeb(mcu_info.ir_key[i], base++);
        if (!((unsigned long)base % 2))
        {
            base += 2;
        }
    }

    cec_cfg = mcu_info.cec_enable;
    writeb(cec_cfg, base++);
    if (!((unsigned long)base % 2))
    {
        base += 2;
    }
    writeb(mcu_info.cec_pad, base++);
    if (!((unsigned long)base % 2))
    {
        base += 2;
    }
    for (i = 0; i < CEC_OPCODE_NR; i++)
    {
        writeb(mcu_info.cec_opcode[i], base++);
        if (!((unsigned long)base % 2))
        {
            base += 2;
        }
    }

    for (i = 0; i < GPIO_SIZE; i++)
    {
        writeb(mcu_info.gpio_enable[i], base++);
        if (!((unsigned long)base % 2))
        {
            base += 2;
        }
    }

    for (i = 0; i < GPIO_SIZE; i++)
    {
        writeb(mcu_info.gpio_edge[i], base++);
        if (!((unsigned long)base % 2))
        {
            base += 2;
        }
    }

    for (i = 0; i < PAD_SAR_NR; i++)
    {
        if (mcu_info.sar_enable[i])
        {
            sar_cfg |= 1 << i;
        }

        if (mcu_info.sar_ref[i])
        {
            sar_cfg |= 1 << (PAD_SAR_NR + i);
        }
    }
    writeb(sar_cfg, base++);
    if (!((unsigned long)base % 2))
    {
        base += 2;
    }

    for (i = 0; i < PAD_SAR_NR; i++)
    {
        if (mcu_info.sar_ref[i])
        {
            sar_cfg |= 1 << (PAD_SAR_NR + i);
        }
    }
    writeb(sar_cfg, base++);
    if (!((unsigned long)base % 2))
    {
        base += 2;
    }

    for (i = 0; i < PAD_SAR_NR; i++)
    {
        writeb(((mcu_info.sar_lo_th[i] >> 0) & 0xFF), base++);
        if (!((unsigned long)base % 2))
        {
            base += 2;
        }

        writeb(((mcu_info.sar_lo_th[i] >> 8) & 0xFF), base++);
        if (!((unsigned long)base % 2))
        {
            base += 2;
        }

        writeb(((mcu_info.sar_hi_th[i] >> 0) & 0xFF), base++);
        if (!((unsigned long)base % 2))
        {
            base += 2;
        }

        writeb(((mcu_info.sar_hi_th[i] >> 8) & 0xFF), base++);
        if (!((unsigned long)base % 2))
        {
            base += 2;
        }
    }
}
EXPORT_SYMBOL(mcu_write_config);

u8 mcu_get_wakeup(void)
{
    void __iomem *base = (void __iomem *)mcu_info.base;
    base += (((IR_KEY_NR * 3 + 1) + (CEC_OPCODE_NR + 2) + (GPIO_SIZE * 2) + (PAD_SAR_NR * 4 + 2)) / 2) * 4
            + (((IR_KEY_NR * 3 + 1) + (CEC_OPCODE_NR + 2) + (GPIO_SIZE * 2) + (PAD_SAR_NR * 4 + 2)) % 2);
    return readb(base);
}
EXPORT_SYMBOL(mcu_get_wakeup);

const char *mcu_get_wakeup_name(void)
{
    const u8 *name;
    u8        index = mcu_get_wakeup();

    if (index < IR_WAKEUP_START)
    {
        snprintf(mcu_wakeup_source, sizeof(mcu_wakeup_source), "null");
    }
    else if (index < CEC_WAKEUP_START)
    {
        snprintf(mcu_wakeup_source, sizeof(mcu_wakeup_source), "ir key %d", index - IR_WAKEUP_START);
    }
    else if (index < GPIO_WAKEUP_START)
    {
        snprintf(mcu_wakeup_source, sizeof(mcu_wakeup_source), "cec opcode %d", index - CEC_WAKEUP_START);
    }
    else
    {
        sstar_gpio_num_to_name(index - GPIO_WAKEUP_START + PAD_PM_START, &name);

        if ((index - GPIO_WAKEUP_START) < (PAD_SAR_START - PAD_PM_START))
        {
            snprintf(mcu_wakeup_source, sizeof(mcu_wakeup_source), "gpio %s", name);
        }
        else
        {
            if (mcu_info.sar_enable[index - GPIO_WAKEUP_START + PAD_PM_START - PAD_SAR_START])
            {
                snprintf(mcu_wakeup_source, sizeof(mcu_wakeup_source), "sar %s", name);
            }
            else
            {
                snprintf(mcu_wakeup_source, sizeof(mcu_wakeup_source), "gpio %s", name);
            }
        }
    }
    return mcu_wakeup_source;
}

struct ir_mode_t
{
    u8   mode;
    char name[32];
};

static const struct ir_mode_t ir_mode[] = {{IR_MODE_RC5, "rc5"}, {IR_MODE_NEC, "nec"}};

static u8 parse_mcu_ir_mode(const char *mode)
{
    u8 i;

    for (i = 0; i < (sizeof(ir_mode) / sizeof(struct ir_mode_t)); i++)
    {
        if (!strcmp(mode, ir_mode[i].name))
        {
            return ir_mode[i].mode;
        }
    }

    return U8_MAX;
}

static const char *mcu_ir_mode(u8 mode)
{
    u8 i;

    for (i = 0; i < (sizeof(ir_mode) / sizeof(struct ir_mode_t)); i++)
    {
        if (ir_mode[i].mode == mode)
        {
            return ir_mode[i].name;
        }
    }

    return NULL;
}

#define PRINT_ALIGN 3

static ssize_t enable_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    u8        i;
    const u8 *name;
    char *    str = buf;
    char *    end = buf + PAGE_SIZE;

    if (!strcmp(dev_name(dev), "ir"))
    {
        str += scnprintf(str, end - str, "%d\n", mcu_info.ir_enable);
    }
    else if (!strcmp(dev_name(dev), "cec"))
    {
        str += scnprintf(str, end - str, "%d\n", mcu_info.cec_enable);
    }
    else if (!strcmp(dev_name(dev), "gpio"))
    {
        for (i = 0; i < PAD_PM_NR; i++)
        {
            sstar_gpio_num_to_name(PAD_PM_START + i, &name);
            if ((i % PRINT_ALIGN) == (PRINT_ALIGN - 1))
            {
                str += scnprintf(str, end - str, " %-16s[%d]\n", name,
                                 (mcu_info.gpio_enable[i / 8] & (1 << (i % 8))) ? 1 : 0);
            }
            else
            {
                if (i == (PAD_PM_NR - 1))
                {
                    str += scnprintf(str, end - str, " %-16s[%d]\n", name,
                                     (mcu_info.gpio_enable[i / 8] & (1 << (i % 8))) ? 1 : 0);
                }
                else
                {
                    str += scnprintf(str, end - str, " %-16s[%d] ", name,
                                     (mcu_info.gpio_enable[i / 8] & (1 << (i % 8))) ? 1 : 0);
                }
            }
        }
    }
    else if (!strcmp(dev_name(dev), "sar"))
    {
        for (i = 0; i < PAD_SAR_NR; i++)
        {
            if ((i % PRINT_ALIGN) == (PRINT_ALIGN - 1))
            {
                str += scnprintf(str, end - str, " SAR%d [%d]\n", i, mcu_info.sar_enable[i] ? 1 : 0);
            }
            else
            {
                if (i == (PAD_SAR_NR - 1))
                {
                    str += scnprintf(str, end - str, " SAR%d [%d]\n", i, mcu_info.sar_enable[i] ? 1 : 0);
                }
                else
                {
                    str += scnprintf(str, end - str, " SAR%d [%d] ", i, mcu_info.sar_enable[i] ? 1 : 0);
                }
            }
        }
    }

    return (str - buf);
}

static ssize_t enable_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    char name[32];
    u8   enable;
    u8   index;

    if (!strcmp(dev_name(dev), "ir"))
    {
        if (sscanf(buf, "%hhd", &enable) == 1)
        {
            mcu_info.ir_enable = enable ? 1 : 0;
        }
    }
    else if (!strcmp(dev_name(dev), "cec"))
    {
        if (sscanf(buf, "%hhd", &enable) == 1)
        {
            mcu_info.cec_enable = enable ? 1 : 0;
        }
    }
    else if (!strcmp(dev_name(dev), "gpio"))
    {
        if (sscanf(buf, "%hhd %hhd", &index, &enable) == 2)
        {
            if ((index >= PAD_PM_START) && (index <= PAD_PM_END))
            {
                if (enable)
                {
                    mcu_info.gpio_enable[(index - PAD_PM_START) / 8] |= (1 << ((index - PAD_PM_START) % 8));
                }
                else
                {
                    mcu_info.gpio_enable[(index - PAD_PM_START) / 8] &= ~(1 << ((index - PAD_PM_START) % 8));
                }
            }
        }
        else if (sscanf(buf, "%s %hhd", name, &enable) == 2)
        {
            if (!sstar_gpio_name_to_num(name, &index))
            {
                if ((index >= PAD_PM_START) && (index <= PAD_PM_END))
                {
                    if (enable)
                    {
                        mcu_info.gpio_enable[(index - PAD_PM_START) / 8] |= (1 << ((index - PAD_PM_START) % 8));
                    }
                    else
                    {
                        mcu_info.gpio_enable[(index - PAD_PM_START) / 8] &= ~(1 << ((index - PAD_PM_START) % 8));
                    }
                }
            }
        }
    }
    else if (!strcmp(dev_name(dev), "sar"))
    {
        if (sscanf(buf, "%hhd %hhd", &index, &enable) == 2)
        {
            if (index < PAD_SAR_NR)
            {
                mcu_info.sar_enable[index] = enable ? 1 : 0;
            }
        }
    }

    return count;
}
static DEVICE_ATTR_RW(enable);

static ssize_t mode_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    if (mcu_ir_mode(mcu_info.ir_mode))
    {
        str += scnprintf(str, end - str, "%s\n", mcu_ir_mode(mcu_info.ir_mode));
    }

    return (str - buf);
}

static ssize_t mode_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    int  ret;
    char mode[32];

    if (sscanf(buf, "%s", mode) == 1)
    {
        ret = parse_mcu_ir_mode(mode);
        if (ret != U8_MAX)
        {
            mcu_info.ir_mode = ret;
        }
    }

    return count;
}
static DEVICE_ATTR_RW(mode);

static ssize_t table_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    u8    i;
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    if (!strcmp(dev_name(dev), "ir"))
    {
        if (mcu_info.ir_nr)
        {
            str += scnprintf(str, end - str, " customer code   key value   report code\n");
            str += scnprintf(str, end - str, " ----------------------------------------\n");
        }

        for (i = 0; i < mcu_info.ir_nr; i++)
        {
            str += scnprintf(str, end - str, "   0x%04x          0x%02x        0x%04x\n", mcu_info.ir_cust[i],
                             mcu_info.ir_key[i], mcu_info.ir_code[i]);
        }
    }
    else if (!strcmp(dev_name(dev), "cec"))
    {
        if (mcu_info.cec_nr)
        {
            for (i = 0; i < mcu_info.cec_nr; i++)
            {
                str += scnprintf(str, end - str, "0x%02x ", mcu_info.cec_opcode[i]);
            }
            str += scnprintf(str, end - str, "\n");
        }
    }

    return (str - buf);
}

static ssize_t table_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    u8  index;
    u16 cust;
    u8  key;
    u16 code;
    u8  opcode;

    if (!strcmp(dev_name(dev), "ir"))
    {
        if (sscanf(buf, "%hhd 0x%hx 0x%hhx 0x%hx", &index, &cust, &key, &code) == 4)
        {
            if ((index < IR_KEY_NR) && (index <= mcu_info.ir_nr))
            {
                mcu_info.ir_cust[index] = cust;
                mcu_info.ir_key[index]  = key;
                mcu_info.ir_code[index] = code;
                if (mcu_info.ir_code[index])
                {
                    input_set_capability(mcu_info.input, EV_KEY, mcu_info.ir_code[index]);
                }
                if (index == mcu_info.ir_nr)
                {
                    mcu_info.ir_nr++;
                }
            }
        }
    }
    else if (!strcmp(dev_name(dev), "cec"))
    {
        if (sscanf(buf, "%hhd 0x%hhx", &index, &opcode) == 2)
        {
            if ((index < CEC_OPCODE_NR) && (index <= mcu_info.cec_nr))
            {
                mcu_info.cec_opcode[index] = opcode;
                if (index == mcu_info.cec_nr)
                {
                    mcu_info.cec_nr++;
                }
            }
        }
    }

    return count;
}

static DEVICE_ATTR_RW(table);

static ssize_t pad_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    const u8 *name;
    char *    str = buf;
    char *    end = buf + PAGE_SIZE;

    if (!sstar_gpio_num_to_name(mcu_info.cec_pad + PAD_PM_START, &name))
    {
        str += scnprintf(str, end - str, "%s\n", name);
    }

    return (str - buf);
}

static ssize_t pad_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    u8   gpio;
    char name[32];

    if (sscanf(buf, "%hhd", &gpio) == 1)
    {
        if ((gpio >= PAD_PM_START) && (gpio <= PAD_PM_END))
        {
            mcu_info.cec_pad = gpio - PAD_PM_START;
        }
    }
    else if (sscanf(buf, "%s", name) == 1)
    {
        if (!sstar_gpio_name_to_num(name, &gpio))
        {
            if ((gpio >= PAD_PM_START) && (gpio <= PAD_PM_END))
            {
                mcu_info.cec_pad = gpio - PAD_PM_START;
            }
        }
    }

    return count;
}

static DEVICE_ATTR_RW(pad);

static ssize_t edge_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    u8        i;
    const u8 *name;
    char *    str = buf;
    char *    end = buf + PAGE_SIZE;

    for (i = 0; i < PAD_PM_NR; i++)
    {
        sstar_gpio_num_to_name(PAD_PM_START + i, &name);
        if ((i % PRINT_ALIGN) == (PRINT_ALIGN - 1))
        {
            str += scnprintf(str, end - str, " %-16s[%s]\n", name,
                             (mcu_info.gpio_edge[i / 8] & (1 << (i % 8))) ? "R" : "F");
        }
        else
        {
            if (i == (PAD_PM_NR - 1))
            {
                str += scnprintf(str, end - str, " %-16s[%s]\n", name,
                                 (mcu_info.gpio_edge[i / 8] & (1 << (i % 8))) ? "R" : "F");
            }
            else
            {
                str += scnprintf(str, end - str, " %-16s[%s] ", name,
                                 (mcu_info.gpio_edge[i / 8] & (1 << (i % 8))) ? "R" : "F");
            }
        }
    }

    return (str - buf);
}

static ssize_t edge_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    u8    index;
    char  edge[32];
    char *cmd;
    char *token;
    char *string;

    if (sscanf(buf, "%hhd %s", &index, edge) == 2)
    {
        if ((index >= PAD_PM_START) && (index <= PAD_PM_END))
        {
            if (!strcmp(edge, "rising"))
            {
                mcu_info.gpio_edge[(index - PAD_PM_START) / 8] |= (1 << ((index - PAD_PM_START) % 8));
            }
            else if (!strcmp(edge, "falling"))
            {
                mcu_info.gpio_edge[(index - PAD_PM_START) / 8] &= ~(1 << ((index - PAD_PM_START) % 8));
            }
        }
    }
    else
    {
        cmd = kmalloc(count, GFP_KERNEL);
        strcpy(cmd, buf);
        cmd[count - 1] = 0;

        string = cmd;
        token  = strsep(&string, " ");
        if (!sstar_gpio_name_to_num(token, &index))
        {
            if ((index >= PAD_PM_START) && (index <= PAD_PM_END))
            {
                if (!strcmp(string, "rising"))
                {
                    mcu_info.gpio_edge[(index - PAD_PM_START) / 8] |= (1 << ((index - PAD_PM_START) % 8));
                }
                else if (!strcmp(string, "falling"))
                {
                    mcu_info.gpio_edge[(index - PAD_PM_START) / 8] &= ~(1 << ((index - PAD_PM_START) % 8));
                }
            }
        }

        kfree(cmd);
    }

    return count;
}

static DEVICE_ATTR_RW(edge);

static ssize_t code_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    u8        i;
    const u8 *name;
    char *    str = buf;
    char *    end = buf + PAGE_SIZE;

    for (i = 0; i < PAD_PM_NR; i++)
    {
        sstar_gpio_num_to_name(PAD_PM_START + i, &name);
        if ((i % PRINT_ALIGN) == (PRINT_ALIGN - 1))
        {
            str += scnprintf(str, end - str, " %-16s[%04X]\n", name, mcu_info.gpio_code[i]);
        }
        else
        {
            if (i == (PAD_PM_NR - 1))
            {
                str += scnprintf(str, end - str, " %-16s[%04X]\n", name, mcu_info.gpio_code[i]);
            }
            else
            {
                str += scnprintf(str, end - str, " %-16s[%04X] ", name, mcu_info.gpio_code[i]);
            }
        }
    }

    return (str - buf);
}

static ssize_t code_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    u8   index;
    u16  code;
    char name[32];

    if (sscanf(buf, "%hhd 0x%hx", &index, &code) == 2)
    {
        if ((index >= PAD_PM_START) && (index <= PAD_PM_END))
        {
            mcu_info.gpio_code[index - PAD_PM_START] = code;
            if (mcu_info.gpio_code[index - PAD_PM_START])
            {
                input_set_capability(mcu_info.input, EV_KEY, mcu_info.gpio_code[index - PAD_PM_START]);
            }
        }
    }
    else if (sscanf(buf, "%s 0x%hx", name, &code) == 2)
    {
        if (!sstar_gpio_name_to_num(name, &index))
        {
            if ((index >= PAD_PM_START) && (index <= PAD_PM_END))
            {
                mcu_info.gpio_code[index - PAD_PM_START] = code;
                if (mcu_info.gpio_code[index - PAD_PM_START])
                {
                    input_set_capability(mcu_info.input, EV_KEY, mcu_info.gpio_code[index - PAD_PM_START]);
                }
            }
        }
    }

    return count;
}

static DEVICE_ATTR_RW(code);

struct sar_ref_t
{
    u8  ref;
    u16 mv;
};

static const struct sar_ref_t sar_ref[] = {{SAR_REF_1V8, 1800}, {SAR_REF_1V, 1000}};

static ssize_t ref_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    u8    i;
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    for (i = 0; i < PAD_SAR_NR; i++)
    {
        if ((i % PRINT_ALIGN) == (PRINT_ALIGN - 1))
        {
            str += scnprintf(str, end - str, " SAR%d [%d]\n", i, sar_ref[mcu_info.sar_ref[i]].mv);
        }
        else
        {
            if (i == (PAD_SAR_NR - 1))
            {
                str += scnprintf(str, end - str, " SAR%d [%d]\n", i, sar_ref[mcu_info.sar_ref[i]].mv);
            }
            else
            {
                str += scnprintf(str, end - str, " SAR%d [%d] ", i, sar_ref[mcu_info.sar_ref[i]].mv);
            }
        }
    }

    return (str - buf);
}

static ssize_t ref_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    u8  i;
    u8  index;
    u16 ref;

    if (sscanf(buf, "%hhd %hd", &index, &ref) == 2)
    {
        if (index < PAD_SAR_NR)
        {
            for (i = 0; i < (sizeof(sar_ref) / sizeof(struct sar_ref_t)); i++)
            {
                if (ref == sar_ref[i].mv)
                {
                    mcu_info.sar_ref[index] = sar_ref[i].ref;
                }
            }
        }
    }

    return count;
}

static DEVICE_ATTR_RW(ref);

static ssize_t threshold_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    u8    i;
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    for (i = 0; i < PAD_SAR_NR; i++)
    {
        if ((i % PRINT_ALIGN) == (PRINT_ALIGN - 1))
        {
            str += scnprintf(str, end - str, " SAR%d [%d-%d]\n", i, mcu_info.sar_lo_th[i], mcu_info.sar_hi_th[i]);
        }
        else
        {
            if (i == (PAD_SAR_NR - 1))
            {
                str += scnprintf(str, end - str, " SAR%d [%d-%d]\n", i, mcu_info.sar_lo_th[i], mcu_info.sar_hi_th[i]);
            }
            else
            {
                str += scnprintf(str, end - str, " SAR%d [%d-%d] ", i, mcu_info.sar_lo_th[i], mcu_info.sar_hi_th[i]);
            }
        }
    }

    return (str - buf);
}

static ssize_t threshold_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    u8  index;
    u16 low;
    u16 high;

    if (sscanf(buf, "%hhd %hd %hd", &index, &low, &high) == 3)
    {
        if (index < PAD_SAR_NR)
        {
            if (high && (high >= low))
            {
                mcu_info.sar_lo_th[index] = low;
                mcu_info.sar_hi_th[index] = high;
            }
        }
    }

    return count;
}

static DEVICE_ATTR_RW(threshold);

static ssize_t wakeup_event_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    const char *src;
    char *      str = buf;
    char *      end = buf + PAGE_SIZE;

    src = mcu_get_wakeup_name();

    str += scnprintf(str, end - str, "wakeup event: %s\n", src);
    return (str - buf);
}
static DEVICE_ATTR_RO(wakeup_event);

static void attrs_dev_release(struct device *dev)
{
    kfree(dev);
}

static int mcu_create_sysfs(struct device *dev)
{
    int            ret;
    dev_t          devt;
    char *         ir_prop[2];
    char *         cec_prop[2];
    char *         gpio_prop[2];
    char *         sar_prop[2];
    struct device *ir_dev;
    struct device *cec_dev;
    struct device *gpio_dev;
    struct device *sar_dev;
    struct device *mcu_dev;

    struct attribute *ir_attrs[] = {
        &dev_attr_enable.attr,
        &dev_attr_mode.attr,
        &dev_attr_table.attr,
        NULL,
    };

    struct attribute_group ir_attrs_group = {
        .attrs = ir_attrs,
    };

    struct attribute_group *ir_attrs_groups[] = {
        &ir_attrs_group,
        NULL,
    };

    struct attribute *cec_attrs[] = {
        &dev_attr_enable.attr,
        &dev_attr_pad.attr,
        &dev_attr_table.attr,
        NULL,
    };

    struct attribute_group cec_attrs_group = {
        .attrs = cec_attrs,
    };

    struct attribute_group *cec_attrs_groups[] = {
        &cec_attrs_group,
        NULL,
    };

    struct attribute *gpio_attrs[] = {
        &dev_attr_enable.attr,
        &dev_attr_edge.attr,
        &dev_attr_code.attr,
        NULL,
    };

    struct attribute_group gpio_attrs_group = {
        .attrs = gpio_attrs,
    };

    struct attribute_group *gpio_attrs_groups[] = {
        &gpio_attrs_group,
        NULL,
    };

    struct attribute *sar_attrs[] = {
        &dev_attr_enable.attr,
        &dev_attr_ref.attr,
        &dev_attr_threshold.attr,
        NULL,
    };

    struct attribute_group sar_attrs_group = {
        .attrs = sar_attrs,
    };

    struct attribute_group *sar_attrs_groups[] = {
        &sar_attrs_group,
        NULL,
    };

    if (0 != (ret = alloc_chrdev_region(&devt, 0, 1, "mcu")))
        return ret;

    mcu_dev = device_create(msys_get_sysfs_class(), NULL, devt, NULL, "mcu");
    if (IS_ERR(mcu_dev))
        return -ENODEV;

    device_create_file(mcu_dev, &dev_attr_wakeup_event);

    ir_dev = (struct device *)devm_kzalloc(dev, sizeof(struct device), GFP_KERNEL);
    if (!ir_dev)
    {
        pr_err("ir device can not be allocated memory\n");
        return -ENOMEM;
    }

    ir_dev->release = attrs_dev_release;
    ir_dev->parent  = mcu_dev;
    ir_dev->devt    = MKDEV(0, 0);
    ir_dev->groups  = (const struct attribute_group **)ir_attrs_groups;
    dev_set_name(ir_dev, "ir");

    ret = device_register(ir_dev);
    if (ret)
    {
        pr_err("ir device can not register\n");
        put_device(ir_dev);
        return ret;
    }
    ir_prop[0] = kasprintf(GFP_KERNEL, "EXPORT=ir");
    ir_prop[1] = NULL;
    kobject_uevent_env(&mcu_dev->kobj, KOBJ_CHANGE, ir_prop);
    kfree(ir_prop[0]);

    cec_dev = (struct device *)devm_kzalloc(dev, sizeof(struct device), GFP_KERNEL);
    if (!cec_dev)
    {
        pr_err("cec device can not be allocated memory\n");
        return -ENOMEM;
    }

    cec_dev->release = attrs_dev_release;
    cec_dev->parent  = mcu_dev;
    cec_dev->devt    = MKDEV(0, 0);
    cec_dev->groups  = (const struct attribute_group **)cec_attrs_groups;
    dev_set_name(cec_dev, "cec");

    ret = device_register(cec_dev);
    if (ret)
    {
        pr_err("ir device can not register\n");
        put_device(cec_dev);
        return ret;
    }
    cec_prop[0] = kasprintf(GFP_KERNEL, "EXPORT=cec");
    cec_prop[1] = NULL;
    kobject_uevent_env(&mcu_dev->kobj, KOBJ_CHANGE, cec_prop);
    kfree(cec_prop[0]);

    gpio_dev = (struct device *)devm_kzalloc(dev, sizeof(struct device), GFP_KERNEL);
    if (!gpio_dev)
    {
        pr_err("gpio device can not be allocated memory\n");
        return -ENOMEM;
    }

    gpio_dev->release = attrs_dev_release;
    gpio_dev->parent  = mcu_dev;
    gpio_dev->devt    = MKDEV(0, 0);
    gpio_dev->groups  = (const struct attribute_group **)gpio_attrs_groups;
    dev_set_name(gpio_dev, "gpio");

    ret = device_register(gpio_dev);
    if (ret)
    {
        pr_err("gpio device can not register\n");
        put_device(gpio_dev);
        return ret;
    }
    gpio_prop[0] = kasprintf(GFP_KERNEL, "EXPORT=gpio");
    gpio_prop[1] = NULL;
    kobject_uevent_env(&mcu_dev->kobj, KOBJ_CHANGE, gpio_prop);
    kfree(gpio_prop[0]);

    sar_dev = (struct device *)devm_kzalloc(dev, sizeof(struct device), GFP_KERNEL);
    if (!sar_dev)
    {
        pr_err("sar device can not be allocated memory\n");
        return -ENOMEM;
    }

    sar_dev->release = attrs_dev_release;
    sar_dev->parent  = mcu_dev;
    sar_dev->devt    = MKDEV(0, 0);
    sar_dev->groups  = (const struct attribute_group **)sar_attrs_groups;
    dev_set_name(sar_dev, "sar");

    ret = device_register(sar_dev);
    if (ret)
    {
        pr_err("sar device can not register\n");
        put_device(sar_dev);
        return ret;
    }
    sar_prop[0] = kasprintf(GFP_KERNEL, "EXPORT=sar");
    sar_prop[1] = NULL;
    kobject_uevent_env(&mcu_dev->kobj, KOBJ_CHANGE, sar_prop);
    kfree(sar_prop[0]);

    return 0;
}

static int __init sstar_mcu_setup(char *str)
{
    mcu_info.cmdline = str;
    return 0;
}
__setup("mcu=", sstar_mcu_setup);

#define CMDLINE_BUF_SIZE 32

static int mcu_parse_cmdline(char *cmdline)
{
    u8    count;
    char *token;
    char *colon;
    char *equal;
    char *minus;
    char *open_bracket;
    char *close_bracket;
    char  ip[CMDLINE_BUF_SIZE]      = {0};
    char  cmd[CMDLINE_BUF_SIZE]     = {0};
    char  content[CMDLINE_BUF_SIZE] = {0};
    char  first[CMDLINE_BUF_SIZE]   = {0};
    char  second[CMDLINE_BUF_SIZE]  = {0};

    u8  i;
    u8  index;
    u16 cust;
    u8  key;
    u16 code;
    u8  opcode;
    u8  gpio;
    u16 ref;
    u16 low;
    u16 high;

    while ((token = strsep(&cmdline, ",")))
    {
        if ((colon = strchr(token, ':')))
        {
            count = colon - token;
            if (count > CMDLINE_BUF_SIZE)
                count = CMDLINE_BUF_SIZE;
            strncpy(ip, token, count);
            ip[count] = '\0';
            if ((equal = strchr(token, '=')))
            {
                count = equal - (colon + 1);
                if (count > CMDLINE_BUF_SIZE)
                    count = CMDLINE_BUF_SIZE;
                strncpy(cmd, colon + 1, count);
                cmd[count] = '\0';
                count      = strlen(equal) - 1;
                if (count > CMDLINE_BUF_SIZE)
                    count = CMDLINE_BUF_SIZE;
                strncpy(content, equal + 1, count);
                content[count] = '\0';
            }
        }
        else if ((equal = strchr(token, '=')))
        {
            count = equal - token;
            if (count > CMDLINE_BUF_SIZE)
                count = CMDLINE_BUF_SIZE;
            strncpy(cmd, token, count);
            cmd[count] = '\0';
            count      = strlen(equal) - 1;
            if (count > CMDLINE_BUF_SIZE)
                count = CMDLINE_BUF_SIZE;
            strncpy(content, equal + 1, count);
            content[count] = '\0';
        }
        else
        {
            strcpy(content, token);
        }

        if (!strcmp(ip, "ir"))
        {
            if (!strcmp(cmd, "enable"))
            {
                if (!strcmp(content, "on"))
                {
                    mcu_info.ir_enable = true;
                }
                else if (!strcmp(content, "off"))
                {
                    mcu_info.ir_enable = false;
                }
            }
            else if (!strcmp(cmd, "mode"))
            {
                if (U8_MAX != parse_mcu_ir_mode(content))
                {
                    mcu_info.ir_mode = parse_mcu_ir_mode(content);
                }
            }
            else if (!strcmp(cmd, "table"))
            {
                if (sscanf(content, "<%hhd-0x%hx-0x%hhx-0x%hx>", &index, &cust, &key, &code) == 4)
                {
                    if ((index < IR_KEY_NR) && (index <= mcu_info.ir_nr))
                    {
                        mcu_info.ir_cust[index] = cust;
                        mcu_info.ir_key[index]  = key;
                        mcu_info.ir_code[index] = code;
                        if (index == mcu_info.ir_nr)
                        {
                            mcu_info.ir_nr++;
                        }
                    }
                }
            }
        }
        else if (!strcmp(ip, "cec"))
        {
            if (!strcmp(cmd, "enable"))
            {
                if (!strcmp(content, "on"))
                {
                    mcu_info.cec_enable = true;
                }
                else if (!strcmp(content, "off"))
                {
                    mcu_info.cec_enable = false;
                }
            }
            else if (!strcmp(cmd, "pad"))
            {
                if (sscanf(content, "%hhd", &gpio) == 1)
                {
                    if ((gpio >= PAD_PM_START) && (gpio <= PAD_PM_END))
                    {
                        mcu_info.cec_pad = gpio - PAD_PM_START;
                    }
                }
                else if (!sstar_gpio_name_to_num(content, &gpio))
                {
                    if ((gpio >= PAD_PM_START) && (gpio <= PAD_PM_END))
                    {
                        mcu_info.cec_pad = gpio - PAD_PM_START;
                    }
                }
            }
            else if (!strcmp(cmd, "table"))
            {
                if (sscanf(content, "<%hhd-0x%hhx>", &index, &opcode) == 2)
                {
                    if ((index < CEC_OPCODE_NR) && (index <= mcu_info.cec_nr))
                    {
                        mcu_info.cec_opcode[index] = opcode;
                        if (index == mcu_info.cec_nr)
                        {
                            mcu_info.cec_nr++;
                        }
                    }
                }
            }
        }
        else if (!strcmp(ip, "gpio"))
        {
            if (!strcmp(cmd, "edge"))
            {
                if ((open_bracket = strchr(content, '<')) && (close_bracket = strchr(content, '>'))
                    && (minus = strchr(content, '-')))
                {
                    count = minus - (open_bracket + 1);
                    strncpy(first, open_bracket + 1, count);
                    first[count] = '\0';

                    count = close_bracket - (minus + 1);
                    strncpy(second, minus + 1, count);
                    second[count] = '\0';

                    if ((sscanf(first, "%hhd", &index) == 1) || !sstar_gpio_name_to_num(first, &index))
                    {
                        if ((index >= PAD_PM_START) && (index <= PAD_PM_END))
                        {
                            if (!strcmp(second, "rising"))
                            {
                                mcu_info.gpio_edge[(index - PAD_PM_START) / 8] |= (1 << ((index - PAD_PM_START) % 8));
                            }
                            else if (!strcmp(second, "falling"))
                            {
                                mcu_info.gpio_edge[(index - PAD_PM_START) / 8] &= ~(1 << ((index - PAD_PM_START) % 8));
                            }
                        }
                    }
                }
            }
            else if (!strcmp(cmd, "enable"))
            {
                if ((open_bracket = strchr(content, '<')) && (close_bracket = strchr(content, '>'))
                    && (minus = strchr(content, '-')))
                {
                    count = minus - (open_bracket + 1);
                    strncpy(first, open_bracket + 1, count);
                    first[count] = '\0';

                    count = close_bracket - (minus + 1);
                    strncpy(second, minus + 1, count);
                    second[count] = '\0';

                    if ((sscanf(first, "%hhd", &index) == 1) || !sstar_gpio_name_to_num(first, &index))
                    {
                        if ((index >= PAD_PM_START) && (index <= PAD_PM_END))
                        {
                            if (!strcmp(second, "on"))
                            {
                                mcu_info.gpio_enable[(index - PAD_PM_START) / 8] |= (1 << ((index - PAD_PM_START) % 8));
                            }
                            else if (!strcmp(second, "off"))
                            {
                                mcu_info.gpio_enable[(index - PAD_PM_START) / 8] &=
                                    ~(1 << ((index - PAD_PM_START) % 8));
                            }
                        }
                    }
                }
            }
            else if (!strcmp(cmd, "code"))
            {
                if ((open_bracket = strchr(content, '<')) && (close_bracket = strchr(content, '>'))
                    && (minus = strchr(content, '-')))
                {
                    count = minus - (open_bracket + 1);
                    strncpy(first, open_bracket + 1, count);
                    first[count] = '\0';

                    count = close_bracket - (minus + 1);
                    strncpy(second, minus + 1, count);
                    second[count] = '\0';

                    if ((sscanf(first, "%hhd", &index) == 1) || !sstar_gpio_name_to_num(first, &index))
                    {
                        if ((index >= PAD_PM_START) && (index <= PAD_PM_END))
                        {
                            if (sscanf(second, "0x%hx", &code) == 1)
                            {
                                mcu_info.gpio_code[index - PAD_PM_START] = code;
                            }
                        }
                    }
                }
            }
        }
        else if (!strcmp(ip, "sar"))
        {
            if (!strcmp(cmd, "enable"))
            {
                if ((open_bracket = strchr(content, '<')) && (close_bracket = strchr(content, '>'))
                    && (minus = strchr(content, '-')))
                {
                    count = minus - (open_bracket + 1);
                    strncpy(first, open_bracket + 1, count);
                    first[count] = '\0';

                    count = close_bracket - (minus + 1);
                    strncpy(second, minus + 1, count);
                    second[count] = '\0';

                    if (sscanf(first, "%hhd", &index) == 1)
                    {
                        if (index < PAD_SAR_NR)
                        {
                            if (!strcmp(second, "on"))
                            {
                                mcu_info.sar_enable[index] = true;
                            }
                            else if (!strcmp(second, "off"))
                            {
                                mcu_info.sar_enable[index] = false;
                            }
                        }
                    }
                }
            }
            else if (!strcmp(cmd, "ref"))
            {
                if (sscanf(content, "<%hhd-%hd>", &index, &ref) == 2)
                {
                    if (index < PAD_SAR_NR)
                    {
                        for (i = 0; i < (sizeof(sar_ref) / sizeof(struct sar_ref_t)); i++)
                        {
                            if (ref == sar_ref[i].mv)
                            {
                                mcu_info.sar_ref[index] = sar_ref[i].ref;
                            }
                        }
                    }
                }
            }
            else if (!strcmp(cmd, "threshold"))
            {
                if (sscanf(content, "<%hhd-%hd-%hd>", &index, &low, &high) == 3)
                {
                    if (index < PAD_SAR_NR)
                    {
                        if (high && (high >= low))
                        {
                            mcu_info.sar_lo_th[index] = low;
                            mcu_info.sar_hi_th[index] = high;
                        }
                    }
                }
            }
        }
    }

    return 0;
}

static int sstar_mcu_probe(struct platform_device *pdev)
{
    u8  i;
    int ret;

    u32               pad;
    u32               sar_low;
    u32               sar_high;
    const char *      mode;
    struct input_dev *input;
    struct resource * resource;
    u8                sar_name[32]          = {0};
    u32               key[IR_KEY_NR * 3]    = {0};
    u32               gpio[PAD_PM_NR * 3]   = {0};
    u32               opcode[CEC_OPCODE_NR] = {0};

    resource = platform_get_resource(pdev, IORESOURCE_MEM, 0);
    if (!resource)
    {
        return -ENOENT;
    }
    mcu_info.base = (unsigned long)(IO_ADDRESS(resource->start));

    ret = of_property_read_string(pdev->dev.of_node, "ir-mode", &mode);
    if (!ret)
    {
        ret = parse_mcu_ir_mode(mode);
        if (ret == U8_MAX)
        {
            mcu_info.ir_mode = 0;
        }
        else
        {
            mcu_info.ir_mode = ret;
        }
    }
    else
    {
        mcu_info.ir_mode = 0;
    }

    ret = of_property_count_elems_of_size(pdev->dev.of_node, "ir-key-table", sizeof(u32));
    if (ret > 3)
    {
        mcu_info.ir_enable = true;

        if (ret > (IR_KEY_NR * 3))
        {
            pr_err("number of ir key is greater than max number parse %d only\n", IR_KEY_NR);
            ret = IR_KEY_NR * 3;
        }

        mcu_info.ir_nr = ret / 3;

        if (!of_property_read_u32_array(pdev->dev.of_node, "ir-key-table", key, ret))
        {
            for (i = 0; i < (ret / 3); i++)
            {
                if (key[i * 3] <= U16_MAX)
                {
                    mcu_info.ir_cust[i] = (u16)key[i * 3];
                }
                else
                {
                    pr_err("abandon illegal ir customer code %d\n", key[i * 3]);
                }

                if (key[i * 3 + 1] <= U8_MAX)
                {
                    mcu_info.ir_key[i] = (u8)key[i * 3 + 1];
                }
                else
                {
                    pr_err("abandon illegal ir key %d\n", key[i * 3 + 1]);
                }

                if (key[i * 3 + 2] <= U16_MAX)
                {
                    mcu_info.ir_code[i] = (u16)key[i * 3 + 2];
                }
                else
                {
                    pr_err("abandon illegal ir code %d", key[i * 3 + 2]);
                }
            }
        }
    }

    ret = of_property_read_u32(pdev->dev.of_node, "cec-pad", &pad);
    if (!ret)
    {
        if (pad >= PAD_PM_START && pad <= PAD_PM_END)
        {
            mcu_info.cec_pad    = (u8)(pad - PAD_PM_START);
            mcu_info.cec_enable = true;
        }
        else
        {
            mcu_info.cec_pad = U8_MAX;
            pr_err("abandon illegal gpio index %d\n", pad);
        }
    }
    else
    {
        mcu_info.cec_pad = U8_MAX;
    }

    ret = of_property_count_elems_of_size(pdev->dev.of_node, "cec-opcode-table", sizeof(u32));
    if (ret > 0)
    {
        if (ret > CEC_OPCODE_NR)
        {
            pr_err("number of cec opcode is greater than max number parse %d only\n", CEC_OPCODE_NR);
            ret = CEC_OPCODE_NR;
        }

        mcu_info.cec_nr = ret;

        if (!of_property_read_u32_array(pdev->dev.of_node, "cec-opcode-table", opcode, ret))
        {
            for (i = 0; i < ret; i++)
            {
                if (opcode[i] <= U8_MAX)
                {
                    mcu_info.cec_opcode[i] = (u8)opcode[i];
                }
                else
                {
                    pr_err("abandon illegal cec opcode %02x\n", opcode[i]);
                }
            }
        }
    }

    ret = of_property_count_elems_of_size(pdev->dev.of_node, "gpio-table", sizeof(u32));
    if (ret > 0)
    {
        if (ret > (PAD_PM_NR * 3))
        {
            pr_err("number of gpio is greater than max number parse %d only\n", PAD_PM_NR);
            ret = PAD_PM_NR * 3;
        }

        if (!of_property_read_u32_array(pdev->dev.of_node, "gpio-table", gpio, ret))
        {
            for (i = 0; i < (ret / 3); i++)
            {
                if (gpio[i * 3] >= PAD_PM_START && gpio[i * 3] <= PAD_PM_END)
                {
                    mcu_info.gpio_enable[(gpio[i * 3] - PAD_PM_START) / 8] |= (1 << ((gpio[i * 3] - PAD_PM_START) % 8));
                }
                else
                {
                    pr_err("abandon illegal gpio index %d\n", gpio[i * 3]);
                }

                if (gpio[i * 3 + 1])
                {
                    mcu_info.gpio_edge[(gpio[i * 3] - PAD_PM_START) / 8] |= (1 << ((gpio[i * 3] - PAD_PM_START) % 8));
                }
                else
                {
                    mcu_info.gpio_edge[(gpio[i * 3] - PAD_PM_START) / 8] &= ~(1 << ((gpio[i * 3] - PAD_PM_START) % 8));
                }

                if (gpio[i * 3 + 2] <= U16_MAX)
                {
                    mcu_info.gpio_code[gpio[i * 3] - PAD_PM_START] = gpio[i * 3 + 2];
                }
                else
                {
                    pr_err("abandon illegal gpio code %d\n", gpio[i * 3 + 2]);
                }
            }
        }
    }

    for (i = 0; i < PAD_SAR_NR; i++)
    {
        snprintf(sar_name, sizeof(sar_name), "sar%d-ref-1v", i);
        if (of_property_read_bool(pdev->dev.of_node, sar_name))
        {
            mcu_info.sar_ref[i] = SAR_REF_1V;
        }
    }

    for (i = 0; i < PAD_SAR_NR; i++)
    {
        snprintf(sar_name, sizeof(sar_name), "sar%d-low-threshold", i);
        if (of_property_read_u32(pdev->dev.of_node, sar_name, &sar_low))
        {
            sar_low = 0;
        }
        else
        {
            if (sar_low > U16_MAX)
            {
                sar_low = U16_MAX;
            }
        }

        snprintf(sar_name, sizeof(sar_name), "sar%d-high-threshold", i);
        if (of_property_read_u32(pdev->dev.of_node, sar_name, &sar_high))
        {
            sar_high = 0;
        }
        else
        {
            if (sar_high > U16_MAX)
            {
                sar_high = U16_MAX;
            }
        }

        if (sar_high >= sar_low)
        {
            mcu_info.sar_lo_th[i] = sar_low;
            mcu_info.sar_hi_th[i] = sar_high;
        }

        if (mcu_info.sar_hi_th[i])
        {
            mcu_info.sar_enable[i] = true;
        }
    }

    ret = mcu_parse_cmdline(mcu_info.cmdline);
    if (ret)
    {
        return ret;
    }

    ret = mcu_create_sysfs(&pdev->dev);
    if (ret)
    {
        return ret;
    }

    input = devm_input_allocate_device(&pdev->dev);
    if (!input)
    {
        pr_err("no memory for mcu input device\n");
        return -ENOMEM;
    }

    input_set_drvdata(input, &mcu_info);

    input->name = "mcu";
    input->phys = "mcu/input0";

    input->id.bustype = BUS_HOST;
    input->id.vendor  = 0x0001;
    input->id.product = 0x0001;
    input->id.version = 0x0100;

    mcu_info.input = input;

    __set_bit(EV_KEY, input->evbit);

    for (i = 0; i < mcu_info.ir_nr; i++)
    {
        if (mcu_info.ir_code[i])
        {
            input_set_capability(input, EV_KEY, mcu_info.ir_code[i]);
        }
    }

    for (i = 0; i < PAD_PM_NR; i++)
    {
        if (mcu_info.gpio_enable[i / 8] & (1 << (i % 8)))
        {
            if (mcu_info.gpio_code[i])
            {
                input_set_capability(input, EV_KEY, mcu_info.gpio_code[i]);
            }
        }
    }

    ret = input_register_device(input);
    if (ret)
    {
        pr_err("mcu unable to register input device, err=%d\n", ret);
        return ret;
    }

    return 0;
}

static int sstar_mcu_remove(struct platform_device *pdev)
{
    return 0;
}

#ifdef CONFIG_PM_SLEEP
static int sstar_mcu_suspend(struct device *dev)
{
    mcu_info.suspend_count = sstar_suspend_count();
    return 0;
}

static int sstar_mcu_resume(struct device *dev)
{
    u8 wakeup;

    if (mcu_info.suspend_count == sstar_suspend_count())
    {
        return 0;
    }

    wakeup = mcu_get_wakeup();
    if ((wakeup >= IR_WAKEUP_START) && (wakeup < (IR_WAKEUP_START + IR_KEY_NR)))
    {
        if (mcu_info.ir_code[wakeup - IR_WAKEUP_START])
        {
            input_event(mcu_info.input, EV_KEY, mcu_info.ir_code[wakeup - IR_WAKEUP_START], 1);
            input_sync(mcu_info.input);

            input_event(mcu_info.input, EV_KEY, mcu_info.ir_code[wakeup - IR_WAKEUP_START], 0);
            input_sync(mcu_info.input);
        }
    }
    else if ((wakeup >= CEC_WAKEUP_START) && (wakeup < (CEC_WAKEUP_START + CEC_OPCODE_NR)))
    {
        input_event(mcu_info.input, EV_KEY, KEY_WAKEUP, 1);
        input_sync(mcu_info.input);

        input_event(mcu_info.input, EV_KEY, KEY_WAKEUP, 0);
        input_sync(mcu_info.input);
    }
    else if ((wakeup >= GPIO_WAKEUP_START) && (wakeup < (GPIO_WAKEUP_START + PAD_PM_NR)))
    {
        if (mcu_info.gpio_code[wakeup - GPIO_WAKEUP_START])
        {
            input_event(mcu_info.input, EV_KEY, mcu_info.gpio_code[wakeup - GPIO_WAKEUP_START], 1);
            input_sync(mcu_info.input);

            input_event(mcu_info.input, EV_KEY, mcu_info.gpio_code[wakeup - GPIO_WAKEUP_START], 0);
            input_sync(mcu_info.input);
        }
    }

    return 0;
}
#endif /* CONFIG_PM_SLEEP */

static const struct of_device_id sstar_mcu_match[] = {{
                                                          .compatible = "sstar,mcu",
                                                      },
                                                      {}};
MODULE_DEVICE_TABLE(of, sstar_mcu_match);

#ifdef CONFIG_PM_SLEEP
static const struct dev_pm_ops sstar_mcu_pm_ops = {
    .suspend = sstar_mcu_suspend,
    .resume  = sstar_mcu_resume,
};
#endif /* CONFIG_PM_SLEEP */

static struct platform_driver sstar_mcu_driver = {
    .driver =
        {
            .name           = "mcu",
            .owner          = THIS_MODULE,
            .of_match_table = sstar_mcu_match,
#ifdef CONFIG_PM_SLEEP
            .pm = &sstar_mcu_pm_ops,
#endif /* CONFIG_PM_SLEEP */
        },
    .probe  = sstar_mcu_probe,
    .remove = sstar_mcu_remove,
};
module_platform_driver(sstar_mcu_driver);

MODULE_DESCRIPTION("MCU configure driver for SigmaStar");
MODULE_LICENSE("GPL v2");
