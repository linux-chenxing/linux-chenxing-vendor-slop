/*
 * ut_capture.c- Sigmastar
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

#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <drv_capture.h>

static u32 int_count    = 0;
static u32 target_count = 0;

void capture_warn(int num)
{
    int_count++;
    if (int_count == target_count)
    {
        printf("capture pulse exceeding the threshold, count[%u]\n", int_count);
    }
}

int main(int argc, char **argv)
{
    u8                    id;
    char                  cmd;
    int                   flags;
    int                   fd   = -1;
    u32                   time = 0;
    char                  path_name[24];
    struct capture_info   info;
    struct capture_config cap_cfg;

    if ((argc != 5) && (argc != 6))
    {
        printf("format: ut_capture [channel] [cap_edge] [pul_edge] [enable]\n");
        printf("format: ut_capture [channel] [cap_edge] [pul_edge] [enable] [count]\n");
        return -1;
    }

    info.channel        = atoi(argv[1]);
    cap_cfg.channel     = atoi(argv[1]);
    cap_cfg.cap_edge    = atoi(argv[2]);
    cap_cfg.pul_edge    = atoi(argv[3]);
    cap_cfg.cap_enable  = atoi(argv[4]);
    cap_cfg.pul_enable  = atoi(argv[4]);
    cap_cfg.quad_pul_up = 20000;
    cap_cfg.quad_pul_dn = 20000;
    cap_cfg.timeout     = 10000000000; // 10s

    if (cap_cfg.channel >= 0 && cap_cfg.channel <= 1)
    {
        id = 0;
    }
    else if (cap_cfg.channel >= 2 && cap_cfg.channel <= 3)
    {
        id = 1;
    }
    else if (cap_cfg.channel >= 4 && cap_cfg.channel <= 5)
    {
        id = 2;
    }
    else if (cap_cfg.channel >= 6 && cap_cfg.channel <= 7)
    {
        id = 3;
    }
    else if (cap_cfg.channel == 8)
    {
        id = 4;
    }
    else if (cap_cfg.channel == 9)
    {
        id = 5;
    }
    else if (cap_cfg.channel == 10)
    {
        id = 6;
    }
    else if (cap_cfg.channel == 11)
    {
        id = 7;
    }
    else
    {
        printf("unsupport channel\n");
        return -1;
    }

    snprintf(path_name, sizeof(path_name), "/dev/capture%hhu", id);
    fd = open((const char *)(char *)path_name, O_RDWR);
    if (fd < 0)
    {
        printf("open /dev/capture%hhu fail errno:[%d]\n", id, fd);
        return -1;
    }

    if (ioctl(fd, IOCTL_CAPTURE_SET_CONFIG, &cap_cfg))
    {
        printf("capture[%hhu] config fail\n", cap_cfg.channel);
        close(fd);
        return -1;
    }

    signal(SIGIO, capture_warn);

    fcntl(fd, F_SETOWN, getpid());
    flags = fcntl(fd, F_GETFL);
    fcntl(fd, F_SETFL, flags | FASYNC);

    if (ioctl(fd, IOCTL_CAPTURE_RD_PERIOD, &info))
    {
        printf("capture[%hhu] read period fail\n", info.channel);
        close(fd);
        return -1;
    }
    printf("capture period [%llu]ns , duty [%llu.%02llu]%% \n", info.period, info.duty_i, info.duty_d);

    if (ioctl(fd, IOCTL_CAPTURE_RD_PULSE, &info))
    {
        printf("capture[%hhu] read pulse fail\n", info.channel);
    }
    else
    {
        printf("capture pulse [%u] dir[%hhu]\n", info.pulse, info.dir);
    }

    if (argc == 6)
    {
        target_count = atoi(argv[5]);
        while (int_count != target_count)
        {
            time++;
            sleep(1);
            if (time > (20 * target_count))
            {
                printf("capture[%hhu] failed to exceed the threshold\n", info.channel);
                close(fd);
                return -1;
            }
        }

        close(fd);
        return 0;
    }
    else
    {
        while (1)
        {
            cmd = getchar();
            if (cmd == 'q' || cmd == 'Q')
            {
                break;
            }

            if (ioctl(fd, IOCTL_CAPTURE_RD_PERIOD, &info))
            {
                printf("capture[%hhu] read period fail\n", info.channel);
                close(fd);
                return -1;
            }
            printf("capture period [%llu]ns , duty [%llu.%02llu]%% \n", info.period, info.duty_i, info.duty_d);

            if (ioctl(fd, IOCTL_CAPTURE_RD_PULSE, &info))
            {
                printf("capture[%hhu] read pulse fail\n", info.channel);
            }
            else
            {
                printf("capture pulse [%u] dir[%hhu]\n", info.pulse, info.dir);
            }
        }
    }

    close(fd);

    return 0;
}
