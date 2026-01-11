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

CC=${CROSS_COMPILE}gcc

subdir-ccflags-y := -DSSTAR_CODING_STYLE_SANITIZER
LDFLAGS +=  -static -I. -I../  -I../..

target := aes-sstar-unique aes sha sha-copy test_aes_cbc_split test_cbc_iv des des3-ede sha1\
sm3 sm4 sm3_1 sm4_1\
# sm2

check: $(target)
	mkdir -p output
	mv $(target) output
	make -C cipher
	mv cipher/install output
clean:
	rm -rf *.o *~ $(target) output/
	make clean -C cipher
