/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

#include	"Arduino.h"
#include	"arduino_usb_hooks.h"

void		(*usb_start_hook)( void )						= nullptr;
uint8_t		*(*usb_configuration_hook)( const uint8_t *serial, bool high_speed )	= nullptr;
const void	*(*usb_driver_hook)( uint8_t *count )					= nullptr;

#if defined( SERIAL_PORT_USBVIRTUAL )

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wvolatile"	// in TinyUSB's osal_none.h
#include	"tusb.h"
#include	"device/usbd_pvt.h"
#pragma GCC diagnostic pop

namespace
{
UsbFunction		*first;
usbd_class_driver_t	*drivers;
uint8_t			*configuration;
uint8_t			count;

uint32_t total_length( const uint8_t *desc )	{ return desc[ 2 ] | desc[ 3 ] << 8; }

void start( void )
{
	size_t	length	= TUD_CONFIG_DESC_LEN + TUD_CDC_DESC_LEN;	// SerialUSB's

	for ( UsbFunction *f = first; f; f = f->next )
	{
		count++;
		length	+= f->length;
	}

	drivers		= (usbd_class_driver_t *)malloc( count * sizeof( usbd_class_driver_t ) );
	configuration	= (uint8_t *)malloc( length );
	if ( !drivers || !configuration )
		panic( "USB: no memory for the descriptors\r\n" );

	usbd_class_driver_t	*d	= drivers;
	for ( UsbFunction *f = first; f; f = f->next )
	{
		*d++	= *(const usbd_class_driver_t *)f->driver;
		f->descriptors( configuration, 0, false );	// no malloc() from the interrupt
	}

	SerialUSB.begin();
}

//	SerialUSB's configuration with the functions' interfaces after it
uint8_t *configure( const uint8_t *serial, bool high_speed )
{
	size_t	length	= total_length( serial );

	memcpy( configuration, serial, length );

	for ( UsbFunction *f = first; f; f = f->next )
	{
		f->descriptors( configuration + length, configuration[ 4 ], high_speed );
		length			+= f->length;
		configuration[ 4 ]	+= f->interfaces;	// bNumInterfaces
	}
	configuration[ 2 ]	= length;	// wTotalLength
	configuration[ 3 ]	= length >> 8;
	return configuration;
}

const void *get_drivers( uint8_t *n )
{
	*n	= count;
	return drivers;
}
}

void usb_add_function( UsbFunction *function )
{
	UsbFunction	**p	= &first;

	//	In a fixed order, whichever constructor runs first
	while ( *p && ( *p )->order < function->order )
		p	= &( *p )->next;
	function->next	= *p;
	*p		= function;

	usb_start_hook		= start;
	usb_configuration_hook	= configure;
	usb_driver_hook		= get_drivers;
}

#endif
