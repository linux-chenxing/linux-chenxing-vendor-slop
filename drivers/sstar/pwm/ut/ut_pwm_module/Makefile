#
# Copyright (c) [2019~2020] SigmaStar Technology.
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

MODULE_NAME := ut_pwm_module
KDIR ?= ../../../../../../kernel

ifneq ($(KERNELRELEASE),)
    obj-m += $(MODULE_NAME).o
	ccflags-y += -I./drivers/sstar/pwm/
	ccflags-y += -I./drivers/sstar/include/
else

default:
	$(MAKE) -C $(KDIR) M=$$PWD modules
endif

clean:
	rm -rf *.o *.ko *.mod.* *.symvers *.order *.a *.mod .*.cmd
