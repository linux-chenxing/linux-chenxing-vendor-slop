/*
 * threshold.h- Sigmastar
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
/* Return the number of bytes after which the
 * kernel operation is more efficient to use.
 * If return value is -1, then kernel operation
 * cannot, or shouldn't be used, because it is always
 * slower.
 *
 * Running time ~= 1.2 seconds per call.
 */
int get_sha1_threshold();
int get_aes_sha1_threshold();
