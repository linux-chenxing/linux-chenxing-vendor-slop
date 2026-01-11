/*
 * drv_riscv_virtio.h- Sigmastar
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

int sstar_riscv_virtio_shm_init(void);
int sstar_riscv_virtio_wait_alive(u32 msec);
int sstar_riscv_register_virtio(struct platform_device *pdev);

int sstar_riscv_unregister_virtio(void);
int sstar_riscv_unregister_virtio_early(void);
int sstar_riscv_unregister_virtio_late(void);
