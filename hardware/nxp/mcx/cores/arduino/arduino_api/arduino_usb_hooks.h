/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/** @file arduino_usb_hooks.h
 *  How a bundled library (HID, MIDIUSB) adds its function to the core's USB,
 *  next to SerialUSB. Not part of the Arduino API.
 *
 *  The hooks are null until a library calls usb_add_function(), so a sketch
 *  without one links nothing of this.
 */

#ifndef R01LIB_ARDUINO_USB_HOOKS_H
#define R01LIB_ARDUINO_USB_HOOKS_H

#include	<stddef.h>
#include	<stdint.h>

/** One library's USB function */
struct UsbFunction
{
	uint8_t		order;		///< the lower, the earlier in the descriptor: HID 1, MIDI 2
	uint8_t		interfaces;	///< how many it has
	uint16_t	length;		///< of its descriptors
	const void	*driver;	///< TinyUSB's usbd_class_driver_t
	/** Writes them, from this interface number on. Called once before setup()
	 *  with the result unused, to allocate what it needs, then from the USB
	 *  interrupt */
	void		(*descriptors)( uint8_t *desc, uint8_t interface, bool high_speed );
	UsbFunction	*next;
};

/** Before setup(), from the constructor of a global object. USB is then
 *  started before setup() */
void	usb_add_function( UsbFunction *function );

extern void		(*usb_start_hook)( void );
extern uint8_t		*(*usb_configuration_hook)( const uint8_t *serial, bool high_speed );
extern const void	*(*usb_driver_hook)( uint8_t *count );

#endif	// !R01LIB_ARDUINO_USB_HOOKS_H
