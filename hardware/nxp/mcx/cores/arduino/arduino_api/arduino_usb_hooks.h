/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/** @file arduino_usb_hooks.h
 *  How the HID library gets into the core's USB. Both are the library's, and
 *  null in a sketch without it. Not part of the Arduino API.
 */

#ifndef R01LIB_ARDUINO_USB_HOOKS_H
#define R01LIB_ARDUINO_USB_HOOKS_H

#include	<stddef.h>
#include	<stdint.h>

/** Called before setup(), to start USB */
void	usb_start_hook( void ) __attribute__((weak));

/** Adds one interface, number 2, to the configuration descriptor, after
 *  SerialUSB's two. @return its length, 0 for none */
size_t	usb_configuration_hook( uint8_t *desc, size_t room, bool high_speed ) __attribute__((weak));

#define	USB_CONFIGURATION_HOOK_ROOM	32

#endif	// !R01LIB_ARDUINO_USB_HOOKS_H
