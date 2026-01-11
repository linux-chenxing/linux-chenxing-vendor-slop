/*
 * ut_adcmp.c- Sigmastar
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

#include <fcntl.h>
#include <stdio.h>
#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <drv_adcmp.h>
#include <sys/sysmacros.h>

void sample_warn(int num)
{
    printf("adcmp data exceeding the threshold\n");
}

int main(int argc, char **argv)
{
    int                 i;
    int                 fd;
    int                 ret;
    char                cmd;
    int                 flags;
    u8                  group;
    u32                 count;
    int                 dev_t;
    int                 sysfd;
    u8                  channel;
    u16 *               iio_data;
    u8                  regu_mod;
    u8                  inje_mod;
    char                buffer[64];
    char                path[128];
    struct adcmp_info   info;
    struct adcmp_bound  adcmp_bd;
    struct adcmp_config adcmp_cfg;

    if (argc != 6)
    {
        printf("format: ut_adcmp <once> [group] [channel]   [regu_mode] [inje_mode]\n");
        printf("format: ut_adcmp <scan> [group] [regu_mode] [inje_mode] [chan_count]\n");
        printf("format: ut_adcmp <dma>  [group] [regu_mode] [inje_mode] [dma_count]\n");
        printf("format: ut_adcmp <iio>  [group] [regu_mode] [inje_mode] [count]\n");
        return -1;
    }

    if (!strcmp(argv[1], "once"))
    {
        if (argc != 6)
        {
            printf("format: ut_adcmp <once> [group] [channel] [regu_mode] [inje_mode]\n");
            return -1;
        }

        group    = atoi(argv[2]);
        channel  = atoi(argv[3]);
        regu_mod = atoi(argv[4]);
        inje_mod = atoi(argv[5]);
        snprintf(path, sizeof(path), "/dev/adcmp%hhu", group);
        fd = open((const char *)(char *)path, O_RDWR);
        if (fd < 0)
        {
            printf("open device fail\n");
            return -1;
        }

        signal(SIGIO, sample_warn);
        fcntl(fd, F_SETOWN, getpid());
        flags = fcntl(fd, F_GETFL);
        fcntl(fd, F_SETFL, flags | FASYNC);

        adcmp_bd.channel  = channel;
        adcmp_bd.bound_en = 1;
        adcmp_bd.upper_bd = 2000;
        adcmp_bd.lower_bd = 1000;

        ret = ioctl(fd, IOCTL_ADCMP_SET_BOUND, &adcmp_bd);
        if (ret)
        {
            printf("adcmp set bound fail\n");
            return ret;
        }

        adcmp_cfg.inje_mod = inje_mod;
        adcmp_cfg.p_delay  = 1000;
        adcmp_cfg.n_delay  = 1000;
        if (inje_mod == 0xFF)
            adcmp_cfg.inje_en = 0;
        else
            adcmp_cfg.inje_en = 1;

        adcmp_cfg.regu_mod    = regu_mod;
        adcmp_cfg.avg_cnt     = 3;
        adcmp_cfg.sample_time = 15;
        if (regu_mod == 0xFF)
            adcmp_cfg.regu_en = 0;
        else
            adcmp_cfg.regu_en = 1;

        ret = ioctl(fd, IOCTL_ADCMP_SET_CONFIG, &adcmp_cfg);
        if (ret)
        {
            printf("adcmp set config fail\n");
            return ret;
        }

        info.channel = channel;
        while (1)
        {
            cmd = getchar();
            if (cmd == 'q' || cmd == 'Q')
            {
                break;
            }

            ret = ioctl(fd, IOCTL_ADCMP_CHANNEL_READ, &info);
            if (ret)
            {
                printf("adcmp channel read fail\n");
                return ret;
            }
            printf("adcmp%hhu channel[%hhu] data[%hu]\n", group, info.channel, info.ch_data);
        }
    }
    else if (!strcmp(argv[1], "scan"))
    {
        if (argc != 6)
        {
            printf("format: ut_adcmp <scan> [group] [regu_mode] [inje_mode] [chan_count]\n");
            return -1;
        }

        group    = atoi(argv[2]);
        regu_mod = atoi(argv[3]);
        inje_mod = atoi(argv[4]);
        count    = atoi(argv[5]);
        snprintf(path, sizeof(path), "/dev/adcmp%hhu", group);
        fd = open((const char *)(char *)path, O_RDWR);
        if (fd < 0)
        {
            printf("open device fail\n");
            return -1;
        }

        adcmp_cfg.inje_mod = inje_mod;
        adcmp_cfg.p_delay  = 0;
        adcmp_cfg.n_delay  = 0;
        if (inje_mod == 0xFF)
            adcmp_cfg.inje_en = 0;
        else
            adcmp_cfg.inje_en = 1;

        adcmp_cfg.regu_mod    = regu_mod;
        adcmp_cfg.avg_cnt     = 0;
        adcmp_cfg.sample_time = 0;
        if (regu_mod == 0xFF)
            adcmp_cfg.regu_en = 0;
        else
            adcmp_cfg.regu_en = 1;

        ret = ioctl(fd, IOCTL_ADCMP_SET_CONFIG, &adcmp_cfg);
        if (ret)
        {
            printf("adcmp set config fail\n");
            return ret;
        }

        info.seq_data = (unsigned short *)malloc(count * sizeof(unsigned short));
        while (1)
        {
            cmd = getchar();
            if (cmd == 'q' || cmd == 'Q')
            {
                free(info.seq_data);
                break;
            }

            ret = ioctl(fd, IOCTL_ADCMP_SEQUENCE_READ, &info);
            if (ret)
            {
                printf("adcmp scan read fail\n");
                return ret;
            }

            for (i = 0; i < count; i++)
            {
                printf("adcmp%hhu sequence data[%hu]\n", group, info.seq_data[i]);
            }
        }
    }
    else if (!strcmp(argv[1], "dma"))
    {
        if (argc != 6)
        {
            printf("format: ut_adcmp <scan> [group] [regu_mode] [inje_mode] [dma_count]\n");
            return -1;
        }

        group    = atoi(argv[2]);
        regu_mod = atoi(argv[3]);
        inje_mod = atoi(argv[4]);
        count    = atoi(argv[5]);
        snprintf(path, sizeof(path), "/dev/adcmp%hhu", group);
        fd = open((const char *)(char *)path, O_RDWR);
        if (fd < 0)
        {
            printf("open device fail\n");
            return -1;
        }

        adcmp_cfg.inje_mod = inje_mod;
        adcmp_cfg.p_delay  = 0;
        adcmp_cfg.n_delay  = 0;
        if (inje_mod == 0xFF)
            adcmp_cfg.inje_en = 0;
        else
            adcmp_cfg.inje_en = 1;

        adcmp_cfg.regu_mod    = regu_mod;
        adcmp_cfg.avg_cnt     = 0;
        adcmp_cfg.sample_time = 0;
        if (regu_mod == 0xFF)
            adcmp_cfg.regu_en = 0;
        else
            adcmp_cfg.regu_en = 1;

        ret = ioctl(fd, IOCTL_ADCMP_SET_CONFIG, &adcmp_cfg);
        if (ret)
        {
            printf("adcmp set config fail\n");
            return ret;
        }

        info.dma_data = (unsigned short *)malloc(count * sizeof(unsigned short));
        ret           = ioctl(fd, IOCTL_ADCMP_DMA_READ, &info);
        if (ret)
        {
            printf("adcmp dma read fail\n");
            return ret;
        }

        for (i = 0; i < count; i++)
        {
            printf("index:%u value:%hu\n", i, info.dma_data[i]);
        }

        free(info.dma_data);
    }
    else if (!strcmp(argv[1], "iio"))
    {
        if (argc != 6)
        {
            printf("format: ut_adcmp <iio>  [group] [regu_mode] [inje_mode] [count]\n");
            return -1;
        }

        group    = atoi(argv[2]);
        regu_mod = atoi(argv[3]);
        inje_mod = atoi(argv[4]);
        count    = atoi(argv[5]);

        /*iio device number */
        snprintf(path, sizeof(path), "/sys/bus/iio/devices/iio:adcmp%hhu/dev", group);
        sysfd = open((const char *)(char *)path, O_RDONLY);
        if (sysfd < 0)
        {
            printf("open iio sysfs dev fail\n");
            return -1;
        }
        ret = read(sysfd, buffer, 3);
        if (ret != 3)
        {
            printf("read iio sysfs dev fail\n");
            return -1;
        }
        dev_t = atoi(buffer);
        close(sysfd);

        snprintf(path, sizeof(path), "/dev/iio:adcmp%hhu", group);
        fd = open((const char *)(char *)path, O_RDWR);
        if (fd < 0)
        {
            ret = mknod(path, S_IFCHR | 0644, makedev(dev_t, group));
            if (ret < 0)
            {
                printf("open iio char device fail\n");
                return -1;
            }
            else
            {
                fd = open((const char *)(char *)path, O_RDWR);
            }
        }

        /*iio config */
        snprintf(path, sizeof(path), "/sys/bus/iio/devices/trigger%hhu/name", group);
        sysfd = open((const char *)(char *)path, O_RDONLY);
        if (sysfd < 0)
        {
            printf("open trigger name fail\n");
            return -1;
        }
        ret = read(sysfd, buffer, 10);
        if (ret != 10)
        {
            printf("read trigger name fail\n");
            return -1;
        }
        close(sysfd);
        snprintf(path, sizeof(path), "/sys/bus/iio/devices/iio:adcmp%hhu/trigger/current_trigger", group);
        sysfd = open((const char *)(char *)path, O_WRONLY);
        if (sysfd < 0)
        {
            printf("open trigger current_trigger fail\n");
            return -1;
        }
        ret = write(sysfd, buffer, 10);
        if (ret != 10)
        {
            printf("write trigger current_trigger fail\n");
            return -1;
        }
        close(sysfd);

        for (i = 0; i < count; i++)
        {
            snprintf(path, sizeof(path), "/sys/bus/iio/devices/iio:adcmp%hhu/scan_elements/in_voltage%d_en", group, i);
            sysfd = open((const char *)(char *)path, O_WRONLY);
            if (sysfd < 0)
            {
                // printf("open iio dev scan_elements voltage%d fail\n", i);
                continue;
            }
            buffer[0] = '1';
            ret       = write(sysfd, &buffer, 1);
            if (ret != 1)
            {
                printf("write iio dev scan_elements voltage%d fail\n", i);
                return -1;
            }
            close(sysfd);
        }

        snprintf(path, sizeof(path), "/sys/bus/iio/devices/iio:adcmp%hhu/buffer/length", group);
        sysfd = open((const char *)(char *)path, O_WRONLY);
        if (sysfd < 0)
        {
            printf("open iio dev buffer lenth fail\n");
            return -1;
        }
        snprintf(buffer, sizeof(buffer), "%u", count);
        ret = write(sysfd, buffer, 10);
        if (ret == -1)
        {
            printf("write iio dev buffer lenth fail\n");
            return -1;
        }
        close(sysfd);

        snprintf(path, sizeof(path), "/sys/bus/iio/devices/iio:adcmp%hhu/buffer/enable", group);
        sysfd = open((const char *)(char *)path, O_WRONLY);
        if (sysfd < 0)
        {
            printf("open iio dev buffer enable fail\n");
            return -1;
        }
        buffer[0] = '1';
        ret       = write(sysfd, buffer, 1);
        if (ret != 1)
        {
            printf("write iio dev buffer enable fail\n");
            return -1;
        }
        close(sysfd);

        if (regu_mod != 255)
        {
            snprintf(path, sizeof(path), "/sys/bus/iio/devices/trigger%hhu/regular_trigger", group);
            sysfd = open((const char *)(char *)path, O_WRONLY);
            if (sysfd < 0)
            {
                printf("open trigger regular_trigger fail\n");
                return -1;
            }
            snprintf(buffer, sizeof(buffer), "%hhu 1", regu_mod);
            ret = write(sysfd, buffer, 10);
            if (ret == -1)
            {
                printf("write trigger regular_trigger fail\n");
                return -1;
            }
            close(sysfd);
        }
        if (inje_mod != 255)
        {
            snprintf(path, sizeof(path), "/sys/bus/iio/devices/trigger%hhu/inject_trigger", group);
            sysfd = open((const char *)(char *)path, O_WRONLY);
            if (sysfd < 0)
            {
                printf("open trigger inject_trigger fail\n");
                return -1;
            }
            snprintf(buffer, sizeof(buffer), "%hhu 1", inje_mod);
            ret = write(sysfd, buffer, 10);
            if (ret == -1)
            {
                printf("write trigger inject_trigger fail\n");
                return -1;
            }
            close(sysfd);
        }

        /*iio trigger and read */
        snprintf(path, sizeof(path), "/sys/bus/iio/devices/trigger%hhu/trigger_now", group);
        sysfd = open((const char *)(char *)path, O_WRONLY);
        if (sysfd < 0)
        {
            printf("open trigger fail\n");
            return -1;
        }
        buffer[0] = '1';
        ret       = write(sysfd, buffer, 1);
        if (ret != 1)
        {
            printf("write trigger_now fail\n");
            return -1;
        }
        close(sysfd);
        iio_data = (unsigned short *)malloc(count * sizeof(unsigned short));
        ret      = read(fd, iio_data, count * 2);
        if (ret == -1)
        {
            printf("iio read data fail\n");
            // return -1;
        }
        for (i = 0; i < count; i++)
        {
            printf("index:%u value:%hu\n", i, iio_data[i]);
        }
        free(iio_data);

        /*iio release */
        snprintf(path, sizeof(path), "/sys/bus/iio/devices/iio:adcmp%hhu/buffer/enable", group);
        sysfd = open((const char *)(char *)path, O_WRONLY);
        if (sysfd < 0)
        {
            printf("open iio dev buffer enable fail\n");
            return -1;
        }
        buffer[0] = '0';
        ret       = write(sysfd, buffer, 1);
        if (ret != 1)
        {
            printf("write iio dev buffer enable fail\n");
            return -1;
        }
        close(sysfd);
        for (i = 0; i < count; i++)
        {
            snprintf(path, sizeof(path), "/sys/bus/iio/devices/iio:adcmp%hhu/scan_elements/in_voltage%d_en", group, i);
            sysfd = open((const char *)(char *)path, O_WRONLY);
            if (sysfd < 0)
            {
                // printf("open iio dev scan_elements voltage%d fail\n", i);
                continue;
            }
            buffer[0] = '0';
            ret       = write(sysfd, &buffer, 1);
            if (ret != 1)
            {
                printf("write iio dev scan_elements voltage%d fail\n", i);
                return -1;
            }
            close(sysfd);
        }
        snprintf(path, sizeof(path), "/sys/bus/iio/devices/iio:adcmp%hhu/trigger/current_trigger", group);
        sysfd = open((const char *)(char *)path, O_WRONLY);
        if (sysfd < 0)
        {
            printf("open trigger current_trigger fail\n");
            return -1;
        }
        buffer[0] = ' ';
        ret       = write(sysfd, buffer, 1);
        if (ret != 1)
        {
            printf("write trigger current_trigger fail\n");
            return -1;
        }
        close(sysfd);
    }
    else
    {
        printf("format: ut_adcmp <once>\n");
        printf("format: ut_adcmp <scan>\n");
        printf("format: ut_adcmp <dma>\n");
        return -1;
    }

    close(fd);

    return 0;
}
