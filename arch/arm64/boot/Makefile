#
# arch/arm64/boot/Makefile
#
# This file is included by the global makefile so that you can add your own
# architecture-specific flags and dependencies.
#
# This file is subject to the terms and conditions of the GNU General Public
# License.  See the file "COPYING" in the main directory of this archive
# for more details.
#
# Copyright (C) 2012, ARM Ltd.
# Author: Will Deacon <will.deacon@arm.com>
#
# Based on the ia64 boot/Makefile.
#

OBJCOPYFLAGS_Image :=-O binary -R .note -R .note.gnu.build-id -R .comment -S

ifeq ($(CONFIG_ARCH_SSTAR),)
targets := Image Image.bz2 Image.gz Image.lz4 Image.lzma Image.lzo Image.zst

$(obj)/Image: vmlinux FORCE
	$(call if_changed,objcopy)
else
targets := Image Image.bz2 Image.gz Image.lz4 Image.lzma Image.lzo Image.zst Image.xz uImage uImage.xz

MKIMAGE_BIN = $(srctree)/scripts/mkimage
LOADADDR = $(shell /bin/bash -c 'printf "0x%08x" $$[$(CONFIG_UIMAGE_LOAD_ADDR)]')
ENTRYADDR = $(shell /bin/bash -c 'printf "0x%08x" $$[$(CONFIG_UIMAGE_LOAD_ADDR)]')
SSTAR_DTB_NAME = arch/arm64/boot/dts/sstar/${CONFIG_SSTAR_DTB_NAME}.dtb
CHIP_NAME := $(subst ",,$(CONFIG_SSTAR_CHIP_NAME))

$(obj)/Image: vmlinux
	$(call if_changed,objcopy)

ifeq ($(CONFIG_SSTAR_BUILTIN_DTB), y)
	#update builtin DTB
	@if [ -e ${SSTAR_DTB_NAME} ]; then \
		echo "  IMAGE $(obj)/Image"; \
		echo "  BNDTB ${SSTAR_DTB_NAME}"; \
		python $(srctree)/scripts/sstar/builtin_dtb_update.py $(obj)/Image ${SSTAR_DTB_NAME}; \
		echo; \
	else \
		echo -e "\033[41;33m No dtb file available!!!\033[0m"; \
	fi;
endif

ifneq ($(wildcard $(srctree)/scripts/sstar/padmux_check.py),)
ifneq ($(wildcard $(srctree)/drivers/sstar/gpio/$(CHIP_NAME)/hal_pinmux.c),)
	$(CC) $(srctree)/drivers/sstar/gpio/$(CHIP_NAME)/hal_pinmux.c -E -o $(srctree)/pinmux.i -I$(srctree)/drivers/sstar/gpio/ut/io_check/ -I$(srctree)/drivers/sstar/include/$(CHIP_NAME) -I$(srctree)/drivers/sstar/gpio/$(CHIP_NAME) -I$(srctree)/drivers/sstar/include
	python3 $(srctree)/scripts/sstar/get_dts_padmux.py -m dtb -d ${SSTAR_DTB_NAME} -n $(CHIP_NAME)
	python3 $(srctree)/scripts/sstar/padmux_check.py -i $(srctree)/pinmux.i -t $(srctree)/padmux_from_dts.txt
endif
endif

ifneq ($(wildcard $(srctree)/scripts/sstar/puse_check.py),)
	@python scripts/sstar/puse_check.py drivers/sstar/include/$(CHIP_NAME)/drv_puse.h
endif

	#update image size into Image
	@python $(srctree)/scripts/sstar/bin_option_update_int.py $(obj)/Image '#IMG_SZ#' $$(stat -c %s $(obj)/Image)

$(obj)/Image.xz: $(obj)/Image
#	$(call if_changed,xzmisc)
	@echo "  XZ   $@"
	@xz -z -k -f $(obj)/Image;

$(obj)/uImage: $(obj)/Image
#	$(call if_changed,uimage)
	@echo "  UIMAGE   $@"
	@IMGNAME=$(shell /usr/bin/strings -a -T binary $(obj)/Image | grep 'MVX' | grep 'LX'  | \
	sed 's/\\*MVX/MVX/g' | cut -c 1-32 ); \
	if [ -e ${MKIMAGE_BIN} ]; then \
		${MKIMAGE_BIN} -A $(CONFIG_UIMAGE_ARCH) -O linux -T kernel -C none -a ${LOADADDR} \
		-e ${ENTRYADDR} -n $${IMGNAME} -d $< $@; \
		echo '$(IMGNAME)'; \
	else \
		echo ">> Can't find $${MKIMAGE_BIN}. <<"; \
	fi;

$(obj)/uImage.xz: $(obj)/Image.xz
#	$(call if_changed,uimage)
	@echo "  UIMAGE   $@"
	@IMGNAME=$(shell /usr/bin/strings -a -T binary $(obj)/Image | grep 'MVX' | grep 'LX'  | \
	sed 's/\\*MVX/MVX/g' | cut -c 1-32 ); \
	if [ -e ${MKIMAGE_BIN} ]; then \
		${MKIMAGE_BIN} -A $(CONFIG_UIMAGE_ARCH) -O linux -T kernel -C lzma -a ${LOADADDR} \
		-e ${ENTRYADDR} -n $${IMGNAME} -d $< $@; \
		echo '$(IMGNAME)'; \
	else \
		echo ">> Can't find $${MKIMAGE_BIN}. <<"; \
	fi;
endif

$(obj)/Image.bz2: $(obj)/Image FORCE
	$(call if_changed,bzip2)

$(obj)/Image.gz: $(obj)/Image FORCE
	$(call if_changed,gzip)

$(obj)/Image.lz4: $(obj)/Image FORCE
	$(call if_changed,lz4)

$(obj)/Image.lzma: $(obj)/Image FORCE
	$(call if_changed,lzma)

$(obj)/Image.lzo: $(obj)/Image FORCE
	$(call if_changed,lzo)

$(obj)/Image.zst: $(obj)/Image FORCE
	$(call if_changed,zstd)

EFI_ZBOOT_PAYLOAD	:= Image
EFI_ZBOOT_BFD_TARGET	:= elf64-littleaarch64
EFI_ZBOOT_MACH_TYPE	:= ARM64

include $(srctree)/drivers/firmware/efi/libstub/Makefile.zboot
