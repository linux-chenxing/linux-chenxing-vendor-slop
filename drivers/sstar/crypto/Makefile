#
# Copyright (c) [2019~2022] SigmaStar Technology.
#
#
# This software is licensed under the terms of the GNU General Public
# License version 2, as published by the Free Software Foundation, and
# may be copied, distributed, and modified under those terms.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License version 2 for more details.
#

subdir-ccflags-y := -DSSTAR_CODING_STYLE_SANITIZE_MODULE
CONFIG_SSTAR_CHIP_NAME := $(subst ",,$(CONFIG_SSTAR_CHIP_NAME))

obj-$(CONFIG_SSTAR_CRYPTO) += drv_crypto.o

ifeq ($(CONFIG_SSTAR_CHIP_NAME), mercury6p)
    EXTRA_CFLAGS += -DSUPPORT_PKA_RSA4096
endif

EXTRA_CFLAGS      +=  -I$(srctree)/drivers/sstar/include
EXTRA_CFLAGS      +=  -I$(srctree)/drivers/sstar/include/$(CONFIG_SSTAR_CHIP_NAME)
EXTRA_CFLAGS      +=  -I$(srctree)/drivers/sstar/crypto/drv
EXTRA_CFLAGS      +=  -I$(srctree)/drivers/sstar/crypto/os/lnx/alg
EXTRA_CFLAGS      +=  -I$(srctree)/drivers/sstar/crypto/os/lnx
EXTRA_CFLAGS      +=  -I$(srctree)/drivers/sstar/crypto/hal/$(CONFIG_SSTAR_CHIP_NAME)/inc

drv_crypto-objs := \
drv/drv_aesdma.o \
drv/drv_security.o \
os/lnx/drv_aesdma_lnx.o \
os/lnx/akcipher_ioctl.o \
os/lnx/alg/alg_skcipher.o \
os/lnx/alg/alg_hash.o \
os/lnx/alg/alg_rng.o \
/drv/drv_aesdma_bignum.o \
/drv/drv_sm2_curve.o \
hal/$(CONFIG_SSTAR_CHIP_NAME)/src/hal_aesdma.o

ifdef CONFIG_SSTAR_AESDMA_DEBUG
drv_crypto-objs += os/lnx/debug/drv_aesdma_debug.o
endif
