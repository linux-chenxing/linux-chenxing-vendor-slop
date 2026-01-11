/*
 * bdma_stress.c - Sigmastar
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

#define BDMA_UT_THREAD_MAX 20

static ulong bdma_test_cnt_l = 0;
static ulong bdma_test_cnt_h = 0;

static bool  smoke     = 0;
static ulong test_size = (4 * 1024);

static CamOsThread        sstar_bdma_ut_task[BDMA_UT_THREAD_MAX]  = {};
static CamOsThreadAttrb_t sstar_bdma_ut_attrb[BDMA_UT_THREAD_MAX] = {};
int                       thread_param_list[BDMA_UT_THREAD_MAX]   = {};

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

static int sstar_bdma_ut_memcpy(u8 u8DmaCh, dma_addr_t src, dma_addr_t dst, u32 size)
{
    hal_bdma_param tBdmaParam;
    CamOsTsem_t    tBdmaDoneSem;

    hal_bdma_initialize(u8DmaCh);
    memset(&tBdmaDoneSem, 0, sizeof(CamOsTsem_t));
    CamOsTsemInit(&tBdmaDoneSem, 0);
    memset(&tBdmaParam, 0, sizeof(hal_bdma_param));
    tBdmaParam.ePathSel     = HAL_BDMA_MIU0_TO_MIU0;
    tBdmaParam.pSrcAddr     = CamOsMemPhysToMiu((ss_phys_addr_t)src);
    tBdmaParam.pDstAddr     = CamOsMemPhysToMiu((ss_phys_addr_t)dst);
    tBdmaParam.bIntMode     = 1;
    tBdmaParam.eDstAddrMode = HAL_BDMA_ADDR_INC;
    tBdmaParam.u32TxCount   = size;
    tBdmaParam.pfTxCbFunc   = sstar_bdma_ut_callback;
    tBdmaParam.pTxCbParm    = (void *)&tBdmaDoneSem;
    tBdmaParam.u32Pattern   = 0;

    CamOsMiuPipeFlush();

    if (HAL_BDMA_PROC_DONE != hal_bdma_transfer(u8DmaCh, &tBdmaParam))
    {
        return 1;
    }

    CamOsTsemDown(&tBdmaDoneSem);
    CamOsTsemDeinit(&tBdmaDoneSem);

    return 0; // success
}

static void *sstar_bdma_ut_thread(void *user_data)
{
    u32            i;
    u32            thread_id = *(int *)user_data;
    char           str[100];
    MSYS_DMEM_INFO bdma_ut_src_dmem;
    MSYS_DMEM_INFO bdma_ut_dst_dmem;
    void *         bdma_ut_src = NULL;
    void *         bdma_ut_dst = NULL;
    dma_addr_t     bdma_ut_src_addr;
    dma_addr_t     bdma_ut_dst_addr;

    printk("[BDMA] bdma_stress thread id: %d\n", thread_id);

    memset(str, 0, sizeof(str));
    snprintf(str, sizeof(str), "bdma_ut_test_src_%d", thread_id);
    if (!(bdma_ut_src = alloc_dmem(str, BDMA_UT_TEST_SIZE, &bdma_ut_src_dmem, &bdma_ut_src_addr)))
    {
        printk("BDMA[all] alloc bdma_ut_test_src fail!!!\n");
        return 0;
    }

    memset(str, 0, sizeof(str));
    snprintf(str, sizeof(str), "bdma_ut_test_dst_%d", thread_id);
    if (!(bdma_ut_dst = alloc_dmem(str, BDMA_UT_TEST_SIZE, &bdma_ut_dst_dmem, &bdma_ut_dst_addr)))
    {
        printk("BDMA[all] alloc bdma_ut_test_dst fail!!!\n");
        return 0;
    }

    do
    {
        if (CAM_OS_OK == CamOsThreadShouldStop())
        {
            break;
        }

        for (i = 0; i < sizeof(bdma_test_chs) / sizeof(bdma_test_chs[0]); i++)
        {
            u8 u8DmaCh = bdma_test_chs[i];
            for (i = 0; i < BDMA_UT_TEST_SIZE; i++)
                ((u8 *)bdma_ut_src)[i] = i;

            memset(bdma_ut_dst, 0, BDMA_UT_TEST_SIZE);

            if (sstar_bdma_ut_memcpy(u8DmaCh, bdma_ut_src_addr, bdma_ut_dst_addr, BDMA_UT_TEST_SIZE))
                panic("sstar_bdma_ut_memcpy fail\n");

            CamOsMemInvalidate((void *)bdma_ut_dst, BDMA_UT_TEST_SIZE);
            if (memcmp(bdma_ut_src, bdma_ut_dst, BDMA_UT_TEST_SIZE))
            {
                printk("BDMA[%d] memcpy test fail!!!\n", u8DmaCh);
                printk("bdma_ut_src buf:\n");
                CamOsHexdump(bdma_ut_src, BDMA_UT_TEST_SIZE);
                printk("bdma_ut_dst buf:\n");
                CamOsHexdump(bdma_ut_dst, BDMA_UT_TEST_SIZE);
                panic("data verify fail\n");
            }
        }

        bdma_test_cnt_l++;

        if (bdma_test_cnt_l == 0)
        {
            bdma_test_cnt_h++;
        }
    } while (smoke);

    free_dmem(&bdma_ut_src_dmem);
    free_dmem(&bdma_ut_dst_dmem);

    return NULL;
}

static int __init sstar_bdma_ut_init(void)
{
    int i;
    printk("------ bdma ut init -----\n");

    for (i = 0; i < BDMA_UT_THREAD_MAX; i++)
    {
        char str[100] = {0};
        memset(str, 0, sizeof(str));
        snprintf(str, sizeof(str), "bdma_ut_%d", i);
        sstar_bdma_ut_attrb[i].szName     = str;
        sstar_bdma_ut_attrb[i].nPriority  = 71;
        sstar_bdma_ut_attrb[i].nStackSize = 0;
        thread_param_list[i]              = i;
        CamOsThreadCreate(&sstar_bdma_ut_task[i], &sstar_bdma_ut_attrb[i], sstar_bdma_ut_thread,
                          (void *)&thread_param_list[i]);
    }

    printk("------ bdma ut init done -----\n");
    return 0;
}

static void __exit sstar_bdma_ut_exit(void)
{
    printk("------ bdma ut exit -----\n");
    if (smoke)
        CamOsThreadStop(sstar_bdma_ut_task);

    printk("------ bdma ut exit done -----\n");
}

module_init(sstar_bdma_ut_init);
module_exit(sstar_bdma_ut_exit);

MODULE_AUTHOR("SSTAR");
MODULE_DESCRIPTION("Sigmastar Bdma Driver UT");
MODULE_LICENSE("GPL");
MODULE_ALIAS("sstar-bdma-ut");
