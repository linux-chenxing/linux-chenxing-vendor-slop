/*
 * main.c- Sigmastar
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
/*
 * Demo on how to use /dev/crypto device for ciphering.
 *
 * Placed under public domain.
 *
 */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <crypto/cryptodev.h>
#include "threshold.h"

int main()
{
    int ret;

    ret = get_sha1_threshold();
    if (ret > 0)
        printf("SHA1 in kernel outperforms user-space after %d input bytes\n", ret);

    ret = get_aes_sha1_threshold();
    if (ret > 0)
        printf("AES-SHA1 in kernel outperforms user-space after %d input bytes\n", ret);

    return 0;
}
