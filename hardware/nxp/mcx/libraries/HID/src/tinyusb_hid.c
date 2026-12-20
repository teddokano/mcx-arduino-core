/*
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

//	class/hid/ is TinyUSB 0.21.0's, unchanged. hid_device.c is empty when the
//	IDE builds it by itself, as the core's tusb_config.h has no HID
#define	CFG_TUD_HID	1
#include	"class/hid/hid_device.c"
