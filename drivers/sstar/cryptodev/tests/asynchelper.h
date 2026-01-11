/*
 * asynchelper.h- Sigmastar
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
#ifndef __ASYNCHELPER_H
#define __ASYNCHELPER_H

/* poll until POLLOUT, then call CIOCASYNCCRYPT */
inline int do_async_crypt(int cfd, struct crypt_op *cryp)
{
    struct pollfd pfd;

    pfd.fd     = cfd;
    pfd.events = POLLOUT;

    if (poll(&pfd, 1, -1) < 1)
    {
        perror("poll()");
        return 1;
    }

    if (ioctl(cfd, CIOCASYNCCRYPT, cryp))
    {
        perror("ioctl(CIOCCRYPT)");
        return 1;
    }
    return 0;
}

/* poll until POLLIN, then call CIOCASYNCFETCH */
inline int do_async_fetch(int cfd, struct crypt_op *cryp)
{
    struct pollfd pfd;

    pfd.fd     = cfd;
    pfd.events = POLLIN;

    if (poll(&pfd, 1, -1) < 1)
    {
        perror("poll()");
        return 1;
    }

    if (ioctl(cfd, CIOCASYNCFETCH, cryp))
    {
        perror("ioctl(CIOCCRYPT)");
        return 1;
    }
    return 0;
}

/* Check return value of stmt for identity with goodval. If they
 * don't match, call return with the value of stmt. */
#define DO_OR_DIE(stmt, goodval)                         \
    {                                                    \
        int __rc_val;                                    \
        if ((__rc_val = stmt) != goodval)                \
        {                                                \
            perror("DO_OR_DIE(" #stmt "," #goodval ")"); \
            return __rc_val;                             \
        }                                                \
    }

#endif /* __ASYNCHELPER_H */
