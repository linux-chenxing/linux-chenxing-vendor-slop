/*
 * benchmark.h- Sigmastar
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
#include <sys/time.h>
#include <time.h>
#include <sys/time.h>
#include <signal.h>

typedef void (*sighandler_t)(int);

struct benchmark_st
{
    struct timeval start;
    sighandler_t   old_handler;
};

extern int benchmark_must_finish;

int start_benchmark(struct benchmark_st* st);
int stop_benchmark(struct benchmark_st* st, unsigned long* elapsed);
