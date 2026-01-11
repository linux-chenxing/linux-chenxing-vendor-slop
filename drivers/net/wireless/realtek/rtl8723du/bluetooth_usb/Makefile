ARCH ?= arm
CROSS_COMPILE ?= arm-sigmastar-linux-uclibcgnueabihf-12.4.0-

ifneq ($(KERNELRELEASE),)
	obj-m := rtk_btusb.o
	rtk_btusb-y = rtk_coex.o rtk_misc.o rtk_bt.o
else
	PWD := $(shell pwd)
	KDIR := /home/tangbin/linyn/ssd2351/source/kernel

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	rm -rf *.o *.mod.c *.mod.o *.ko *.symvers *.order *.a

endif

