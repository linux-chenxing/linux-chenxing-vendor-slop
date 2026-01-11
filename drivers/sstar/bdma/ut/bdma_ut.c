/*
 * bdma_ut.c - Sigmastar
 *
 * Copyright (c) [2019~2022] SigmaStar Technology.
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

#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/vmalloc.h>
#include <linux/slab.h>
#include <linux/sched.h>
#include <linux/delay.h>
#include <cam_os_wrapper.h>
#include <mdrv_msys_io_st.h>
#include <ms_msys.h>
#include <hal_bdma.h>

static MSYS_DMEM_INFO bdma_ut_src_dmem;
static MSYS_DMEM_INFO bdma_ut_dst_dmem;
static void *         bdma_ut_src = NULL;
static void *         bdma_ut_dst = NULL;
static dma_addr_t     bdma_ut_src_addr;
static dma_addr_t     bdma_ut_dst_addr;
static ulong          bdma_test_cnt_l = 0;
static ulong          bdma_test_cnt_h = 0;

static bool  smoke     = 0;
static ulong test_size = (4 * 1024);

static CamOsThread        sstar_bdma_ut_task;
static CamOsThreadAttrb_t sstar_bdma_ut_attrb;

static u8 bdma_test_chs[] = {HAL_BDMA_CH0,  HAL_BDMA_CH1,  HAL_BDMA_CH2,  HAL_BDMA_CH3,
                             HAL_BDMA2_CH0, HAL_BDMA2_CH1, HAL_BDMA2_CH2, HAL_BDMA2_CH3};

module_param(bdma_test_cnt_l, ulong, 0444);
module_param(bdma_test_cnt_h, ulong, 0444);

module_param(smoke, bool, 0444);
module_param(test_size, ulong, 0444);

#define BDMA_UT_TEST_SIZE (test_size)

static void *alloc_dmem(const char *name, unsigned int size, MSYS_DMEM_INFO *dmem, dma_addr_t *addr)
{
    memcpy(dmem->name, name, strlen(name) + 1);
    dmem->length = size;
    if (0 != msys_request_dmem(dmem))
    {
        return NULL;
    }
    *addr = dmem->phys;
    return (void *)((uintptr_t)dmem->kvirt);
}

static void free_dmem(MSYS_DMEM_INFO *dmem)
{
    msys_release_dmem(dmem);
}

static void sstar_bdma_ut_callback(void *pdata)
{
    CamOsTsem_t *ptBdmaDoneSem = (CamOsTsem_t *)pdata;
    CamOsTsemUp(ptBdmaDoneSem);
}

static int sstar_bdma_ut_memcpy(u8 u8DmaCh)
{
    hal_bdma_param tBdmaParam;
    CamOsTsem_t    tBdmaDoneSem;
    u32            i;

    for (i = 0; i < BDMA_UT_TEST_SIZE; i++)
        ((u8 *)bdma_ut_src)[i] = i;

    memset(bdma_ut_dst, 0, BDMA_UT_TEST_SIZE);

    hal_bdma_initialize(u8DmaCh);
    memset(&tBdmaDoneSem, 0, sizeof(CamOsTsem_t));
    CamOsTsemInit(&tBdmaDoneSem, 0);
    memset(&tBdmaParam, 0, sizeof(hal_bdma_param));
    tBdmaParam.ePathSel     = HAL_BDMA_MIU0_TO_MIU0;
    tBdmaParam.pSrcAddr     = CamOsMemPhysToMiu(bdma_ut_src_addr);
    tBdmaParam.pDstAddr     = CamOsMemPhysToMiu(bdma_ut_dst_addr);
    tBdmaParam.bIntMode     = 1;
    tBdmaParam.eDstAddrMode = HAL_BDMA_ADDR_INC;
    tBdmaParam.u32TxCount   = BDMA_UT_TEST_SIZE;
    tBdmaParam.pfTxCbFunc   = sstar_bdma_ut_callback;
    tBdmaParam.pTxCbParm    = (void *)&tBdmaDoneSem;
    tBdmaParam.u32Pattern   = 0;

    CamOsMiuPipeFlush();

    if (HAL_BDMA_PROC_DONE != hal_bdma_transfer(u8DmaCh, &tBdmaParam))
    {
        return 1;
    }

    CamOsMemInvalidate(bdma_ut_dst, BDMA_UT_TEST_SIZE);

    CamOsTsemDown(&tBdmaDoneSem);
    CamOsTsemDeinit(&tBdmaDoneSem);

    if (memcmp(bdma_ut_src, bdma_ut_dst, BDMA_UT_TEST_SIZE))
    {
        printk("BDMA[%d] memcpy test fail!!!\n", u8DmaCh);
        printk("bdma_ut_src buf:\n");
        CamOsHexdump(bdma_ut_src, BDMA_UT_TEST_SIZE);
        printk("bdma_ut_dst buf:\n");
        CamOsHexdump(bdma_ut_dst, BDMA_UT_TEST_SIZE);
        return 1; // fail
    }

    return 0; // success
}

static int sstar_bdma_ut_memcpy_lineoffset(u8 u8DmaCh)
{
    hal_bdma_param       tBdmaParam;
    hal_bdma_line_offset tBdmaLineOfst;
    CamOsTsem_t          tBdmaDoneSem;
    u32                  i;

    for (i = 0; i < (BDMA_UT_TEST_SIZE / 4); i++)
        if ((i & 0xF) < 12)
            ((u32 *)bdma_ut_src)[i] = 0x1234abcd;
        else
            ((u32 *)bdma_ut_src)[i] = 0x0;

    memset(bdma_ut_dst, 0, BDMA_UT_TEST_SIZE);

    hal_bdma_initialize(u8DmaCh);
    memset(&tBdmaDoneSem, 0, sizeof(CamOsTsem_t));
    CamOsTsemInit(&tBdmaDoneSem, 0);
    memset(&tBdmaParam, 0, sizeof(hal_bdma_param));
    tBdmaParam.ePathSel                  = HAL_BDMA_MIU0_TO_MIU0;
    tBdmaParam.pSrcAddr                  = CamOsMemPhysToMiu(bdma_ut_src_addr);
    tBdmaParam.pDstAddr                  = CamOsMemPhysToMiu(bdma_ut_dst_addr);
    tBdmaParam.bIntMode                  = 1;
    tBdmaParam.eDstAddrMode              = HAL_BDMA_ADDR_INC;
    tBdmaParam.u32TxCount                = BDMA_UT_TEST_SIZE;
    tBdmaParam.pfTxCbFunc                = sstar_bdma_ut_callback;
    tBdmaParam.pTxCbParm                 = (void *)&tBdmaDoneSem;
    tBdmaParam.u32Pattern                = 0;
    tBdmaParam.pstLineOfst               = &tBdmaLineOfst;
    tBdmaParam.pstLineOfst->u32SrcWidth  = 48;
    tBdmaParam.pstLineOfst->u32SrcOffset = 64;
    tBdmaParam.pstLineOfst->u32DstWidth  = 48;
    tBdmaParam.pstLineOfst->u32DstOffset = 64;
    tBdmaParam.bEnLineOfst               = 1;

    CamOsMiuPipeFlush();

    if (HAL_BDMA_PROC_DONE != hal_bdma_transfer(u8DmaCh, &tBdmaParam))
    {
        printk("BDMA[%d] hal_bdma_transfer fail, memcpy_lineoffset test fail!!!\n", u8DmaCh);
        return 1;
    }

    CamOsTsemDown(&tBdmaDoneSem);
    CamOsTsemDeinit(&tBdmaDoneSem);

    if (memcmp(bdma_ut_src, bdma_ut_dst, BDMA_UT_TEST_SIZE))
    {
        printk("BDMA[%d] memcpy_lineoffset test fail!!!\n", u8DmaCh);
        printk("bdma_ut_src buf:\n");
        CamOsHexdump(bdma_ut_src, BDMA_UT_TEST_SIZE);
        printk("bdma_ut_dst buf:\n");
        CamOsHexdump(bdma_ut_dst, BDMA_UT_TEST_SIZE);
        return 1; // fail
    }

    return 0; // success
}

static int sstar_bdma_ut_pattern_fill(u8 u8DmaCh)
{
    hal_bdma_param tBdmaParam;
    CamOsTsem_t    tBdmaDoneSem;
    u32            i;

    for (i = 0; i < (BDMA_UT_TEST_SIZE / 4); i++)
        ((u32 *)bdma_ut_src)[i] = 0x1234abcd;

    memset(bdma_ut_dst, 0, BDMA_UT_TEST_SIZE);

    hal_bdma_initialize(u8DmaCh);
    memset(&tBdmaDoneSem, 0, sizeof(CamOsTsem_t));
    CamOsTsemInit(&tBdmaDoneSem, 0);
    memset(&tBdmaParam, 0, sizeof(hal_bdma_param));
    tBdmaParam.ePathSel     = HAL_BDMA_MEM_TO_MIU0;
    tBdmaParam.pSrcAddr     = 0;
    tBdmaParam.pDstAddr     = CamOsMemPhysToMiu(bdma_ut_dst_addr);
    tBdmaParam.bIntMode     = 1;
    tBdmaParam.eDstAddrMode = HAL_BDMA_ADDR_INC;
    tBdmaParam.u32TxCount   = BDMA_UT_TEST_SIZE;
    tBdmaParam.pfTxCbFunc   = sstar_bdma_ut_callback;
    tBdmaParam.pTxCbParm    = (void *)&tBdmaDoneSem;
    tBdmaParam.u32Pattern   = 0x1234abcd;

    CamOsMiuPipeFlush();

    if (HAL_BDMA_PROC_DONE != hal_bdma_transfer(u8DmaCh, &tBdmaParam))
    {
        printk("BDMA[%d] hal_bdma_transfer fail, pattern_fill test fail!!!\n", u8DmaCh);
        return 1;
    }

    CamOsTsemDown(&tBdmaDoneSem);
    CamOsTsemDeinit(&tBdmaDoneSem);

    if (memcmp(bdma_ut_src, bdma_ut_dst, BDMA_UT_TEST_SIZE))
    {
        printk("BDMA[%d] pattern_fill test fail!!!\n", u8DmaCh);
        printk("bdma_ut_src buf:\n");
        CamOsHexdump(bdma_ut_src, BDMA_UT_TEST_SIZE);
        printk("bdma_ut_dst buf:\n");
        CamOsHexdump(bdma_ut_dst, BDMA_UT_TEST_SIZE);
        return 1; // fail
    }

    return 0; // success
}

static int sstar_bdma_ut_pattern_fill_lineoffset(u8 u8DmaCh)
{
    hal_bdma_param       tBdmaParam;
    hal_bdma_line_offset tBdmaLineOfst;
    CamOsTsem_t          tBdmaDoneSem;
    u32                  i;

    for (i = 0; i < (BDMA_UT_TEST_SIZE / 4); i++)
        if ((i & 0xF) < 12)
            ((u32 *)bdma_ut_src)[i] = 0x1234abcd;
        else
            ((u32 *)bdma_ut_src)[i] = 0x0;

    memset(bdma_ut_dst, 0, BDMA_UT_TEST_SIZE);

    hal_bdma_initialize(u8DmaCh);
    memset(&tBdmaDoneSem, 0, sizeof(CamOsTsem_t));
    CamOsTsemInit(&tBdmaDoneSem, 0);
    memset(&tBdmaParam, 0, sizeof(hal_bdma_param));
    tBdmaParam.ePathSel                  = HAL_BDMA_MEM_TO_MIU0;
    tBdmaParam.pSrcAddr                  = 0;
    tBdmaParam.pDstAddr                  = CamOsMemPhysToMiu(bdma_ut_dst_addr);
    tBdmaParam.bIntMode                  = 1;
    tBdmaParam.eDstAddrMode              = HAL_BDMA_ADDR_INC;
    tBdmaParam.u32TxCount                = BDMA_UT_TEST_SIZE;
    tBdmaParam.pfTxCbFunc                = sstar_bdma_ut_callback;
    tBdmaParam.pTxCbParm                 = (void *)&tBdmaDoneSem;
    tBdmaParam.u32Pattern                = 0x1234abcd;
    tBdmaParam.pstLineOfst               = &tBdmaLineOfst;
    tBdmaParam.pstLineOfst->u32SrcWidth  = 48;
    tBdmaParam.pstLineOfst->u32SrcOffset = 64;
    tBdmaParam.pstLineOfst->u32DstWidth  = 48;
    tBdmaParam.pstLineOfst->u32DstOffset = 64;
    tBdmaParam.bEnLineOfst               = 1;

    CamOsMiuPipeFlush();

    if (HAL_BDMA_PROC_DONE != hal_bdma_transfer(u8DmaCh, &tBdmaParam))
    {
        printk("BDMA[%d] hal_bdma_transfer fail, pattern_fill_lineoffset test fail!!!\n", u8DmaCh);
        return 1;
    }

    CamOsTsemDown(&tBdmaDoneSem);
    CamOsTsemDeinit(&tBdmaDoneSem);

    if (memcmp(bdma_ut_src, bdma_ut_dst, BDMA_UT_TEST_SIZE))
    {
        printk("BDMA[%d] pattern_fill_lineoffset test fail!!!\n", u8DmaCh);
        printk("bdma_ut_src buf:\n");
        CamOsHexdump(bdma_ut_src, BDMA_UT_TEST_SIZE);
        printk("bdma_ut_dst buf:\n");
        CamOsHexdump(bdma_ut_dst, BDMA_UT_TEST_SIZE);
        return 1; // fail
    }

    return 0; // success
}

static u8 sstar_bdma_ut_bit_change(u8 data)
{
    data = (data << 4) | (data >> 4);
    data = ((data << 2) & 0xcc) | ((data >> 2) & 0x33);
    data = ((data << 2) & 0xaa) | ((data >> 2) & 0x55);

    return data;
}

static u32 sstar_bdma_ut_sw_crc32(u8 flag, u32 crc, u32 poly, u8 *buf, u32 size)
{
    u8  data;
    u32 crc_out;
    u32 crc_poly;
    u32 i, j;

    crc_out  = crc;
    crc_poly = poly;
    for (j = 0; j < size; j = j + 1)
    {
        data = buf[j];
        data = flag ? sstar_bdma_ut_bit_change(data) : data;
        for (i = 0; i <= 7; i = i + 1)
        {
            if (((crc_out >> 31) ^ ((data >> i) & 0x1)) & 0x1)
            {
                crc_out = ((crc_out << 1) >> 1) ^ (crc_poly >> 1);
                crc_out = (crc_out << 1) | 0x1;
            }
            else
            {
                crc_out = (crc_out << 1);
            }
        }
    }

    return crc_out;
}

static int sstar_bdma_ut_crc32(u8 u8DmaCh)
{
    hal_bdma_param tBdmaParam;
    hal_bdma_crc   tBdmaCrc32;
    CamOsTsem_t    tBdmaDoneSem;
    u32            i;

    for (i = 0; i < (BDMA_UT_TEST_SIZE / 4); i++)
        if ((i & 0xF) < 12)
            ((u32 *)bdma_ut_src)[i] = 0x1234abcd;
        else
            ((u32 *)bdma_ut_src)[i] = 0x0;

    memset(bdma_ut_dst, 0, BDMA_UT_TEST_SIZE);

    hal_bdma_initialize(u8DmaCh);
    memset(&tBdmaDoneSem, 0, sizeof(CamOsTsem_t));
    CamOsTsemInit(&tBdmaDoneSem, 0);
    memset(&tBdmaParam, 0, sizeof(hal_bdma_param));
    tBdmaParam.ePathSel             = HAL_BDMA_MIU0_TO_CRC;
    tBdmaParam.pSrcAddr             = CamOsMemPhysToMiu(bdma_ut_src_addr);
    tBdmaParam.pDstAddr             = 0;
    tBdmaParam.bIntMode             = 1;
    tBdmaParam.eDstAddrMode         = HAL_BDMA_ADDR_INC;
    tBdmaParam.u32TxCount           = BDMA_UT_TEST_SIZE;
    tBdmaParam.pfTxCbFunc           = sstar_bdma_ut_callback;
    tBdmaParam.pTxCbParm            = (void *)&tBdmaDoneSem;
    tBdmaParam.pstCrcst             = &tBdmaCrc32;
    tBdmaParam.pstCrcst->polynomial = 0xedb88320;
    tBdmaParam.pstCrcst->crc32      = -1;
    tBdmaParam.pstCrcst->reflection = 1;

    CamOsMiuPipeFlush();

    if (HAL_BDMA_PROC_DONE != hal_bdma_transfer(u8DmaCh, &tBdmaParam))
    {
        printk("BDMA[%d] hal_bdma_transfer fail, pattern_fill_lineoffset test fail!!!\n", u8DmaCh);
        return 1;
    }

    CamOsTsemDown(&tBdmaDoneSem);
    CamOsTsemDeinit(&tBdmaDoneSem);

    if (tBdmaParam.pstCrcst->seedvalue
        != sstar_bdma_ut_sw_crc32(0, -1, 0xedb88320, (void *)bdma_ut_src, BDMA_UT_TEST_SIZE))
    {
        printk("BDMA[%d] sstar_bdma_ut_crc32 test fail!!!\n", u8DmaCh);
        printk("bdma_ut_src sw crc is 0x%x\n",
               sstar_bdma_ut_sw_crc32(0, -1, 0xedb88320, (void *)bdma_ut_src, BDMA_UT_TEST_SIZE));
        printk("bdma_ut_dst hw crc is 0x%x\n", tBdmaParam.pstCrcst->seedvalue);
        return 1; // fail
    }

    return 0; // success
}

static int sstar_bdma_ut_search(u8 u8DmaCh)
{
    hal_bdma_param  tBdmaParam;
    hal_bdma_search tBdmaSearch;
    CamOsTsem_t     tBdmaDoneSem;
    u32             i;

    for (i = 0; i < (BDMA_UT_TEST_SIZE / 4); i++)
        if ((i & 0xF) < 12)
            ((u32 *)bdma_ut_src)[i] = 0x1234abcd + i;
        else
            ((u32 *)bdma_ut_src)[i] = 0x0;

    memset(bdma_ut_dst, 0, BDMA_UT_TEST_SIZE);

    hal_bdma_initialize(u8DmaCh);
    memset(&tBdmaDoneSem, 0, sizeof(CamOsTsem_t));
    CamOsTsemInit(&tBdmaDoneSem, 0);
    memset(&tBdmaParam, 0, sizeof(hal_bdma_param));
    tBdmaParam.ePathSel                 = HAL_BDMA_MIU0_SEARCH;
    tBdmaParam.pSrcAddr                 = CamOsMemPhysToMiu(bdma_ut_src_addr);
    tBdmaParam.pDstAddr                 = 0;
    tBdmaParam.bIntMode                 = 1;
    tBdmaParam.eDstAddrMode             = HAL_BDMA_ADDR_INC;
    tBdmaParam.u32TxCount               = BDMA_UT_TEST_SIZE;
    tBdmaParam.pfTxCbFunc               = sstar_bdma_ut_callback;
    tBdmaParam.u32Pattern               = 0x1234abcd + 0x1;
    tBdmaParam.pTxCbParm                = (void *)&tBdmaDoneSem;
    tBdmaParam.pstSearchst              = &tBdmaSearch;
    tBdmaParam.pstSearchst->antimatch   = 0;
    tBdmaParam.pstSearchst->mobf        = 0;
    tBdmaParam.pstSearchst->patternmask = 0;
    tBdmaParam.pstSearchst->mobfkey     = 0;

    CamOsMiuPipeFlush();

    if (HAL_BDMA_PROC_DONE != hal_bdma_transfer(u8DmaCh, &tBdmaParam))
    {
        printk("BDMA[%d] hal_bdma_transfer fail, pattern_fill_lineoffset test fail!!!\n", u8DmaCh);
        return 1;
    }

    CamOsTsemDown(&tBdmaDoneSem);
    CamOsTsemDeinit(&tBdmaDoneSem);

    if (tBdmaParam.pstSearchst->patternaddr != 0x5)
    {
        printk("BDMA[%d] sstar_bdma_ut_search test fail!!! patternaddr 0x%x\n", u8DmaCh,
               tBdmaParam.pstSearchst->patternaddr);
        return 1; // fail
    }

    return 0; // success
}

static void *sstar_bdma_ut_thread(void *user_data)
{
    u32 i;

    do
    {
        if (CAM_OS_OK == CamOsThreadShouldStop())
        {
            break;
        }

        for (i = 0; i < sizeof(bdma_test_chs) / sizeof(bdma_test_chs[0]); i++)
        {
            u8 u8DmaCh = bdma_test_chs[i];
            if (sstar_bdma_ut_memcpy(u8DmaCh))
                panic("sstar_bdma_ut_memcpy fail\n");
            if (sstar_bdma_ut_memcpy_lineoffset(u8DmaCh))
                panic("sstar_bdma_ut_memcpy_lineoffset fail\n");
            if (sstar_bdma_ut_pattern_fill(u8DmaCh))
                panic("sstar_bdma_ut_pattern_fill fail\n");
            if (sstar_bdma_ut_pattern_fill_lineoffset(u8DmaCh))
                panic("sstar_bdma_ut_pattern_fill_lineoffset fail\n");
            if (sstar_bdma_ut_crc32(u8DmaCh))
                panic("sstar_bdma_ut_crc32 fail\n");
            if (sstar_bdma_ut_search(u8DmaCh))
                panic("sstar_bdma_ut_search fail\n");
        }

        bdma_test_cnt_l++;

        if (bdma_test_cnt_l == 0)
        {
            bdma_test_cnt_h++;
        }
    } while (smoke);

    return NULL;
}

static int __init sstar_bdma_ut_init(void)
{
    printk("------ bdma ut init -----\n");
    if (!(bdma_ut_src = alloc_dmem("bdma_ut_test_src", BDMA_UT_TEST_SIZE, &bdma_ut_src_dmem, &bdma_ut_src_addr)))
    {
        printk("BDMA[all] alloc bdma_ut_test_src fail!!!\n");
        return 0;
    }

    if (!(bdma_ut_dst = alloc_dmem("bdma_ut_test_dst", BDMA_UT_TEST_SIZE, &bdma_ut_dst_dmem, &bdma_ut_dst_addr)))
    {
        printk("BDMA[all] alloc bdma_ut_test_dst fail!!!\n");
        return 0;
    }

    sstar_bdma_ut_attrb.szName     = "sstar_bdma_ut";
    sstar_bdma_ut_attrb.nPriority  = 71;
    sstar_bdma_ut_attrb.nStackSize = 0;
    CamOsThreadCreate(&sstar_bdma_ut_task, &sstar_bdma_ut_attrb, (void *)sstar_bdma_ut_thread, NULL);
    printk("------ bdma ut init done -----\n");
    return 0;
}

static void __exit sstar_bdma_ut_exit(void)
{
    printk("------ bdma ut exit -----\n");
    if (smoke)
        CamOsThreadStop(sstar_bdma_ut_task);

    free_dmem(&bdma_ut_src_dmem);
    free_dmem(&bdma_ut_dst_dmem);
    printk("------ bdma ut exit done -----\n");
}

module_init(sstar_bdma_ut_init);
module_exit(sstar_bdma_ut_exit);

MODULE_AUTHOR("SSTAR");
MODULE_DESCRIPTION("Sigmastar Bdma Driver UT");
MODULE_LICENSE("GPL");
MODULE_ALIAS("sstar-bdma-ut");
