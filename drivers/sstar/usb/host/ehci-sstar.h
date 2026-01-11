/*
 * ehci-sstar.h- Sigmastar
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

#ifndef _EHCI_SSTAR_H_
#define _EHCI_SSTAR_H_

#include "registers.h"

#define USB_MIU_SEL0 ((u8)0x70U)
#define USB_MIU_SEL1 ((u8)0xe8U)
#define USB_MIU_SEL2 ((u8)0xefU)
#define USB_MIU_SEL3 ((u8)0xefU)

// Don't close RUN bit when device disconnect
#define ENABLE_UHC_RUN_BIT_ALWAYS_ON_ECO

// QH blocking in MDATA condition, split zero-size data
#define _USB_SPLIT_MDATA_BLOCKING_PATCH

// sstar host only supports "Throttle Mode" in split translation
#define _USB_TURN_ON_TT_THROTTLE_MODE_PATCH

// friendly customer patch
#define _USB_FRIENDLY_CUSTOMER_PATCH

//------ Reduce EOF1 to 12us for performance imporvement -------------
/* Enlarge EOP1 from 12us to 16us for babble prvention under hub case.
 * However, we keep the "old config name". 20130121
 */
#define ENABLE_12US_EOF1

#endif /* _EHCI_SSTAR_H_ */
