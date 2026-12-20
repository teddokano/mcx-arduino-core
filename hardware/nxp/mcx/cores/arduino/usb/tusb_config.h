/*
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/*
 *  TinyUSB's settings for this core's SerialUSB (arduino_usb_serial.*).
 *  TinyUSB itself, in tinyusb/, is version 0.21.0's src/, the parts this
 *  core doesn't use left out, and one line changed, marked in dcd_ci_fs.c.
 */

#ifndef TUSB_CONFIG_H
#define TUSB_CONFIG_H

#if defined( CPU_MCXA153VLH ) || defined( CPU_MCXA156VLL )
#define	CFG_TUSB_MCU			OPT_MCU_MCXA15
#define	CFG_TUD_ENABLED			1
#elif defined( CPU_MCXC444VLH )
#define	CFG_TUSB_MCU			OPT_MCU_KINETIS_KL
#define	CFG_TUD_ENABLED			1
#elif defined( CPU_MCXN947VDF ) || defined( CPU_MCXN236VDF )
#define	CFG_TUSB_MCU			OPT_MCU_MCXN9
#define	CFG_TUD_ENABLED			1
#define	CFG_TUD_MAX_SPEED		OPT_MODE_HIGH_SPEED
#else
#error "tusb_config.h: unsupported board"
#endif

#define	CFG_TUSB_OS			OPT_OS_NONE
#define	CFG_TUSB_DEBUG			0
#ifndef CFG_TUD_MAX_SPEED
#define	CFG_TUD_MAX_SPEED		OPT_MODE_FULL_SPEED
#endif
#define	CFG_TUD_ENDPOINT0_SIZE		64

#define	CFG_TUD_CDC			1
// One packet each: SerialUSB has its own buffers, which cost less per byte
#define	CFG_TUD_CDC_RX_BUFSIZE		( ( CFG_TUD_MAX_SPEED == OPT_MODE_HIGH_SPEED ) ? 512 : 64 )
#define	CFG_TUD_CDC_TX_BUFSIZE		CFG_TUD_CDC_RX_BUFSIZE

#endif	// !TUSB_CONFIG_H
