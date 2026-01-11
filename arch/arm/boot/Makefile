#
# arch/arm/boot/Makefile
#
# This file is included by the global makefile so that you can add your own
# architecture-specific flags and dependencies.
#
# This file is subject to the terms and conditions of the GNU General Public
# License.  See the file "COPYING" in the main directory of this archive
# for more details.
#
# Copyright (C) 1995-2002 Russell King
#
OBJCOPYFLAGS	:=-O binary -R .comment -S

#   ZRELADDR == virt_to_phys(PAGE_OFFSET + TEXT_OFFSET)
ifdef CONFIG_PHYS_OFFSET
add_hex = $(shell printf 0x%x $$(( $(1) + $(2) )) )
ZRELADDR    := $(call add_hex, $(CONFIG_PHYS_OFFSET), $(TEXT_OFFSET))
endif

PHYS_OFFSET := $(CONFIG_PHYS_OFFSET)
export ZRELADDR PARAMS_PHYS PHYS_OFFSET

ifeq ($(CONFIG_ARCH_SSTAR),y)
MKIMAGE_BIN = $(srctree)/scripts/mkimage
MZ_BIN = $(srctree)/scripts/mz

BUILTIN_DTB_NAME=$(strip $(shell echo ${CONFIG_SSTAR_DTB_NAME}))
ifneq ($(BUILTIN_DTB_NAME),)
ifneq ($(wildcard $(srctree)/arch/arm/boot/dts/$(BUILTIN_DTB_NAME).dts),)
BUILTIN_DTB=arch/arm/boot/dts/$(BUILTIN_DTB_NAME).dtb
endif
endif

CHIP_NAME := $(subst ",,$(CONFIG_SSTAR_CHIP_NAME))

ifeq ($(findstring fpga, $(BUILTIN_DTB)), fpga)
BUILTIN_FPGA_DTB = $(BUILTIN_DTB)
else
BUILTIN_FPGA_DTB = arch/arm/boot/dts/$(CHIP_NAME)-fpga.dtb
endif
endif

targets := Image zImage xipImage bootpImage uImage

ifeq ($(CONFIG_XIP_KERNEL),y)

cmd_deflate_xip_data = $(CONFIG_SHELL) -c \
	'$(srctree)/$(src)/deflate_xip_data.sh $< $@'

ifeq ($(CONFIG_XIP_DEFLATED_DATA),y)
quiet_cmd_mkxip = XIPZ    $@
cmd_mkxip = $(cmd_objcopy) && $(cmd_deflate_xip_data)
else
quiet_cmd_mkxip = $(quiet_cmd_objcopy)
cmd_mkxip = $(cmd_objcopy)
endif

$(obj)/xipImage: vmlinux FORCE
	$(call if_changed,mkxip)
	@$(kecho) '  Physical Address of xipImage: $(CONFIG_XIP_PHYS_ADDR)'

$(obj)/Image $(obj)/zImage: FORCE
	@echo 'Kernel configured for XIP (CONFIG_XIP_KERNEL=y)'
	@echo 'Only the xipImage target is available in this case'
	@false

else

$(obj)/xipImage: FORCE
	@echo 'Kernel not configured for XIP (CONFIG_XIP_KERNEL!=y)'
	@false

$(obj)/Image: vmlinux FORCE
	$(call if_changed,objcopy)

$(obj)/compressed/vmlinux: $(obj)/Image FORCE
	$(Q)$(MAKE) $(build)=$(obj)/compressed $@

$(obj)/zImage:	$(obj)/compressed/vmlinux FORCE
	$(call if_changed,objcopy)

endif

ifneq ($(LOADADDR),)
  UIMAGE_LOADADDR=$(LOADADDR)
else
  ifeq ($(CONFIG_ZBOOT_ROM),y)
    UIMAGE_LOADADDR=$(CONFIG_ZBOOT_ROM_TEXT)
  else
    UIMAGE_LOADADDR=$(ZRELADDR)
  endif
endif

check_for_multiple_loadaddr = \
if [ $(words $(UIMAGE_LOADADDR)) -ne 1 ]; then \
	echo 'multiple (or no) load addresses: $(UIMAGE_LOADADDR)'; \
	echo 'This is incompatible with uImages'; \
	echo 'Specify LOADADDR on the commandline to build an uImage'; \
	false; \
fi

ifneq ($(CONFIG_ARCH_SSTAR),y)

$(obj)/uImage:	$(obj)/zImage FORCE
	@$(check_for_multiple_loadaddr)
	$(call if_changed,uimage)

else

clean-files += uImage.xz uImage.mz Image.xz Image.mz Image-fpga

$(obj)/uImage:	$(obj)/Image $(BUILTIN_DTB) $(BUILTIN_FPGA_DTB) FORCE
ifeq ($(CONFIG_SSTAR_BUILTIN_DTB), y)
	#update builtin DTB
	@test "${BUILTIN_DTB}" = "" || \
	if [ -e ${BUILTIN_DTB} ]; then \
		echo "  IMAGE   $(obj)/Image"; \
		echo "  BNDTB   ${BUILTIN_DTB}"; \
		python $(srctree)/scripts/sstar/builtin_dtb_update.py $(obj)/Image ${BUILTIN_DTB}; \
		echo; \
	fi;
	#update Image-fpga DTB
	@if [ -e ${BUILTIN_FPGA_DTB} ]; then \
		echo "  IMAGE   $(obj)/Image-fpga"; \
		cp -f $(obj)/Image $(obj)/Image-fpga; \
		echo "  BNDTB   ${BUILTIN_FPGA_DTB}"; \
		python $(srctree)/scripts/sstar/builtin_dtb_update.py $(obj)/Image-fpga ${BUILTIN_FPGA_DTB}; \
		echo; \
	fi;
endif

ifeq ($(CONFIG_SSTAR_BUILTIN_UNFDT), y)
	#update builtin UNFDT
	@test "${BUILTIN_DTB}" = "" || \
	if [ -e ${BUILTIN_DTB} ]; then \
		echo "  BNDTB   ${BUILTIN_DTB}"; \
		chmod 755 scripts/dtc/dtb2unfdt/dtb2unfdt; \
		scripts/dtc/dtb2unfdt/dtb2unfdt ${BUILTIN_DTB}  $(obj)/unfdt.bin; \
		python $(srctree)/scripts/sstar/builtin_unfdt_update.py $(obj)/Image $(obj)/unfdt.bin; \
		echo; \
	fi;
endif

ifneq ($(wildcard $(srctree)/scripts/sstar/padmux_check.py),)
ifneq ($(wildcard $(srctree)/drivers/sstar/gpio/$(CHIP_NAME)/hal_pinmux.c),)
	$(CC) $(srctree)/drivers/sstar/gpio/$(CHIP_NAME)/hal_pinmux.c -E -o $(srctree)/pinmux.i -I$(srctree)/drivers/sstar/gpio/ut/io_check/ -I$(srctree)/drivers/sstar/include/$(CHIP_NAME) -I$(srctree)/drivers/sstar/gpio/$(CHIP_NAME) -I$(srctree)/drivers/sstar/include
	python3 $(srctree)/scripts/sstar/get_dts_padmux.py -m dtb -d ${BUILTIN_DTB} -n $(CHIP_NAME)
	python3 $(srctree)/scripts/sstar/padmux_check.py -i $(srctree)/pinmux.i -t $(srctree)/padmux_from_dts.txt
endif
endif

ifneq ($(wildcard $(srctree)/scripts/sstar/puse_check.py),)
	@python scripts/sstar/puse_check.py drivers/sstar/include/$(CHIP_NAME)/drv_puse.h
endif

	#update the image size into Image
	@python $(srctree)/scripts/sstar/bin_option_update_int.py  $(obj)/Image '#IMG_SZ#' $$(stat -c %s $(obj)/Image)
	#build uImage
	@IMGNAME=$(shell /usr/bin/strings -a -T binary $(obj)/Image | grep 'MVX' | grep 'LX'  | sed 's/\\*MVX/MVX/g' | cut -c 1-32 ); \
	if [ -e ${MKIMAGE_BIN} ]; then \
		${MKIMAGE_BIN} -A arm -O linux -T kernel -C none -a ${UIMAGE_LOADADDR} -e ${UIMAGE_LOADADDR} -n $${IMGNAME} -d $(obj)/Image $(obj)/uImage; \
		echo '$(IMGNAME)'; \
		echo 'Compress Kernel Image'; \
		xz -z -k -f $(obj)/Image; \
		${MKIMAGE_BIN} -A arm -O linux -C lzma -a ${UIMAGE_LOADADDR} -e ${UIMAGE_LOADADDR} -n $${IMGNAME} -d $(obj)/Image.xz $(obj)/uImage.xz; \
		${MZ_BIN} c  $(obj)/Image  $(obj)/Image.mz ; \
		echo; \
		${MKIMAGE_BIN} -A arm -O linux -C mz -a ${UIMAGE_LOADADDR} -e ${UIMAGE_LOADADDR} -n $${IMGNAME} -d $(obj)/Image.mz $(obj)/uImage.mz; \
		echo; \
		lz4 -9 -f -q $(obj)/Image $(obj)/Image.lz4; \
		${MKIMAGE_BIN} -A arm -O linux -C lz4 -a ${UIMAGE_LOADADDR} -e ${UIMAGE_LOADADDR} -n $${IMGNAME} -d $(obj)/Image.lz4 $(obj)/uImage.lz4; \
	else \
		echo ">> Can't find $${MKIMAGE_BIN}. <<"; \
	fi;
	@echo

endif

$(obj)/bootp/bootp: $(obj)/zImage FORCE
	$(Q)$(MAKE) $(build)=$(obj)/bootp $@

$(obj)/bootpImage: $(obj)/bootp/bootp FORCE
	$(call if_changed,objcopy)

subdir-	    := bootp compressed dts
