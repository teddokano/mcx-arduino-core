/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/** @file arduino_usb_serial.h
 *  SerialUSB: a serial port on the MCU's own USB connector, as on Arduino
 *  Zero. Serial stays the MCU-Link's.
 *
 *  Full speed on FRDM-MCXA153, FRDM-MCXA156 and FRDM-MCXC444, high speed on
 *  FRDM-MCXN947 and FRDM-MCXN236. A sketch that doesn't use SerialUSB links
 *  none of it.
 */

#ifndef R01LIB_ARDUINO_USB_SERIAL_H
#define R01LIB_ARDUINO_USB_SERIAL_H

#if defined( CPU_MCXA153VLH ) || defined( CPU_MCXA156VLL ) || defined( CPU_MCXC444VLH ) || defined( CPU_MCXN947VDF ) || defined( CPU_MCXN236VDF )

#include	"Stream.h"

/** What the board tells the PC it is, on the MCU's own USB */
struct UsbIdentity
{
	uint16_t	vid;			///< USB vendor ID
	uint16_t	pid;			///< USB product ID
	const char	*manufacturer;	///< ASCII, up to 63 characters
	const char	*product;		///< ASCII, up to 63 characters
};

/** The core's own, unless the sketch gives another with USB_IDENTITY() */
extern const UsbIdentity	usb_identity;

/** For a product of your own: its USB vendor and product ID and names, at the
 *  top of the sketch, outside any function. The IDs have to be yours to use.
 *
 *      USB_IDENTITY( 0x1234, 0x5678, "Example Inc.", "Example Keypad" );
 *
 *  Names are plain ASCII, up to 63 characters. A sketch without it has the
 *  core's IDs and the board's name.
 */
#define	USB_IDENTITY( vid, pid, manufacturer, product )	\
	extern const UsbIdentity	usb_identity	= { vid, pid, manufacturer, product }

/** Serial over the MCU's own USB (CDC ACM) */
class USBSerialClass : public Stream
{
public:
	/** Connect to the PC. @param baud ignored: USB has no baud rate */
	void	begin( unsigned long baud = 0 );

	/** Drop off the bus. The PC sees the cable pulled; begin() comes back */
	void	end( void );

	/** True while a program on the PC has the port open (DTR).
	 *  `while ( !SerialUSB ) ;` waits for it. */
	operator	bool( void );

	int	available( void ) override;
	int	read( void ) override;
	int	peek( void ) override;
	int	availableForWrite( void ) override;

	/** Wait for what was written to be sent, while the port is open */
	void	flush( void ) override;

	using	Print::write;
	size_t	write( uint8_t c ) override	{ return write( &c, 1 ); }

	/** Print::write() override: send a buffer.
	 *  With the port closed on the PC nothing is sent and 0 is returned. With
	 *  it open but not read, gives up after 100ms with no progress, so a
	 *  sketch isn't stopped by the PC.
	 *  @param buffer bytes to send @param size buffer length @return bytes taken
	 */
	size_t	write( const uint8_t *buffer, size_t size ) override;

	size_t	write( int n )			{ return write( (uint8_t)n ); }
	size_t	write( unsigned int n )		{ return write( (uint8_t)n ); }
	size_t	write( long n )			{ return write( (uint8_t)n ); }
	size_t	write( unsigned long n )	{ return write( (uint8_t)n ); }
};

/** The serial port on the MCU's own USB connector */
extern USBSerialClass	SerialUSB;

/** SAMD's name for the port on the MCU's own USB (see SERIAL_PORT_MONITOR) */
#define	SERIAL_PORT_USBVIRTUAL		SerialUSB

#endif

#endif	// !R01LIB_ARDUINO_USB_SERIAL_H
