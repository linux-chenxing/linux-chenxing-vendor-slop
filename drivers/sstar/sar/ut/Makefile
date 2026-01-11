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

export CC LD CFLAGS
GCC = $(CROSS_COMPILE)gcc -O2 -Wall -g
EXTRA_CFLAGS += -I../../sar
EXTRA_CFLAGS += -I../../include

SOURCES :=
ifeq ($(ut), ut_adclp)
	SOURCES += ut_adclp.c
endif
ifeq ($(ut), ut_adcmp)
	SOURCES += ut_adcmp.c
endif

$(ut): $(SOURCES)
	$(GCC) -o $@ $< $(EXTRA_CFLAGS)

clean:
	-rm $(ut)

.PHONY: all clean


