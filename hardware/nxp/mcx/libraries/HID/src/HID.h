/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/** @file HID.h
 *  What Arduino's Keyboard and Mouse libraries build on, with the API of the
 *  AVR and SAMD cores' HID library. A sketch normally includes Keyboard.h or
 *  Mouse.h, not this.
 *
 *  A sketch with this library has the MCU's own USB started before setup(),
 *  as a keyboard, mouse or the like and as SerialUSB. SerialUSB.end() takes
 *  both off the bus, SerialUSB.begin() brings both back.
 */

#ifndef MCX_HID_H
#define MCX_HID_H

#include	<Arduino.h>

/** Keyboard.h and Mouse.h look for this */
#define	_USING_HID

/** One library's part of the HID report descriptor */
class HIDSubDescriptor
{
public:
	/** @param d the descriptor, kept by address @param l its length in bytes */
	HIDSubDescriptor( const void *d, const uint16_t l ) : data( d ), length( l ) {}

	HIDSubDescriptor	*next	= nullptr;
	const void		*data;
	const uint16_t		length;
};

/** The reports to the PC, and what describes them. Used as HID() */
class HID_
{
public:
	/** Nothing to do: USB is started before setup() */
	int	begin( void )	{ return 0; }

	/** Send a report to the PC, once the one before has gone.
	 *  Gives up after 100ms, so a sketch isn't stopped by the PC, and at once
	 *  with no PC connected or the PC asleep.
	 *  @param id report ID @param data the report, without the ID
	 *  @param len its length, up to 63
	 *  @return bytes sent, with the ID, or -1
	 */
	int	SendReport( uint8_t id, const void *data, int len );

	/** Add to the report descriptor. Only before setup(): from the
	 *  constructor of a global object, as Keyboard and Mouse do */
	void	AppendDescriptor( HIDSubDescriptor *node );
};

/** @return the one HID_ object */
HID_	&HID( void );

#endif	// !MCX_HID_H
