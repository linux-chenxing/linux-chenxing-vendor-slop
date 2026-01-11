/*
 * testhelper.h- Sigmastar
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
 * Some helper stuff shared between the sample programs.
 */
#ifndef __TESTHELPER_H
#define __TESTHELPER_H

#define buf_align(buf, align) (void *)(((unsigned long)(buf) + (align)) & ~(align))

#endif /* __TESTHELPER_H */
