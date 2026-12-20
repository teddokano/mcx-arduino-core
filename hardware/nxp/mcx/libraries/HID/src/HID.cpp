/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

//	TinyUSB's HID class is in this library, not in the core, so the core is
//	built without it and only a sketch with this library has it.
#define	CFG_TUD_HID	1

#include	"HID.h"
#include	"arduino_usb_hooks.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wvolatile"	// TinyUSB's, in osal_none.h
#include	"tusb.h"
#include	"device/usbd_pvt.h"
#pragma GCC diagnostic pop

namespace
{
constexpr uint8_t	ENDPOINT	= 0x84;		// SerialUSB has 0x81, 0x02 and 0x83
constexpr uint32_t	GIVE_UP		= 100;		// ms

HIDSubDescriptor	*first	= nullptr;
uint16_t		total	= 0;
uint8_t			*report	= nullptr;	// all the parts, end to end, from the first time it is asked for
uint8_t			packet	= 64;		// the endpoint's packet size

constinit HID_		hid;

struct InterruptLock
{
	uint32_t	primask	= DisableGlobalIRQ();
	~InterruptLock()	{ EnableGlobalIRQ( primask ); }
};

/*	The smallest packet the longest report the board sends fits in: 16 bytes
 *	for Keyboard and Mouse. The PC sets aside the bus time for a full packet
 *	each time, and refuses the endpoint when there is none left.
 */
uint8_t packet_size( const uint8_t *d, size_t length )
{
	uint32_t	size	= 0;
	uint32_t	count	= 0;
	uint32_t	bits	= 0;
	uint32_t	longest	= 0;

	for ( size_t i = 0; i < length; )
	{
		uint8_t		item	= d[ i++ ];
		size_t		n	= ( item & 3 ) == 3 ? 4 : item & 3;
		uint32_t	value	= 0;

		if ( item == 0xFE || i + n > length )	// a long item: not followed
			return 64;

		for ( size_t k = 0; k < n; k++ )
			value	|= (uint32_t)d[ i++ ] << ( 8 * k );

		switch ( item & 0xFC )
		{
			case 0x74:	size	= value;	break;	// Report Size
			case 0x94:	count	= value;	break;	// Report Count
			case 0x84:	bits	= 8;		break;	// Report ID, itself a byte
			case 0xA4:	return 64;			// Push: not followed
			case 0x80:					// Input
				bits	+= size * count;
				if ( longest < bits )
					longest	= bits;
				break;
		}
	}

	uint8_t	p	= 8;
	while ( p < 64 && p * 8u < longest )
		p	*= 2;
	return p;
}

void make_report( void )
{
	report	= (uint8_t *)malloc( total );
	if ( !report )
		panic( "HID: no memory for the report descriptor\r\n" );

	uint8_t	*p	= report;
	for ( HIDSubDescriptor *n = first; n; n = n->next )
	{
		memcpy( p, n->data, n->length );
		p	+= n->length;
	}
	packet	= packet_size( report, total );
}

void descriptors( uint8_t *desc, uint8_t interface, bool high_speed )
{
	if ( !report )
		make_report();

	//	Every 4ms: 125 characters a second, a press and a release each
	const uint8_t	d[]	= {
		TUD_HID_DESCRIPTOR( interface, 0, HID_ITF_PROTOCOL_NONE, total, ENDPOINT, packet, (uint8_t)( high_speed ? 6 : 4 ) ),
	};
	memcpy( desc, d, sizeof( d ) );
}

const usbd_class_driver_t	driver	= {
	.name			= "HID",
	.init			= hidd_init,
	.deinit			= hidd_deinit,
	.reset			= hidd_reset,
	.open			= hidd_open,
	.control_xfer_cb	= hidd_control_xfer_cb,
	.xfer_cb		= hidd_xfer_cb,
	.xfer_isr		= NULL,
	.sof			= NULL,
};

UsbFunction	function	= { 1, 1, TUD_HID_DESC_LEN, &driver, descriptors, nullptr };
}

HID_ &HID( void )
{
	return hid;
}

void HID_::AppendDescriptor( HIDSubDescriptor *node )
{
	HIDSubDescriptor	**p	= &first;

	if ( !first )
		usb_add_function( &function );

	while ( *p )
	{
		if ( *p == node )
			return;
		p	= &( *p )->next;
	}
	*p	 = node;
	total	+= node->length;
}

int HID_::SendReport( uint8_t id, const void *data, int len )
{
	//	With interrupts off, or in one, neither USB nor millis() may move
	bool		can_wait	= !__get_PRIMASK() && !__get_IPSR();
	uint32_t	start		= millis();

	do
	{
		InterruptLock	lock;

		if ( !tud_ready() )
			return -1;

		if ( tud_hid_ready() )
			return tud_hid_report( id, data, len ) ? len + 1 : -1;
	} while ( can_wait && millis() - start < GIVE_UP );

	return -1;
}

extern "C"
{
uint8_t const *tud_hid_descriptor_report_cb( uint8_t instance )
{
	return report;
}

uint16_t tud_hid_get_report_cb( uint8_t instance, uint8_t id, hid_report_type_t type, uint8_t *buffer, uint16_t len )
{
	return 0;
}

//	The keyboard's lights, for one
void tud_hid_set_report_cb( uint8_t instance, uint8_t id, hid_report_type_t type, uint8_t const *buffer, uint16_t len )
{
}
}
