/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

//	TinyUSB's MIDI class is in this library, not in the core, so the core is
//	built without it and only a sketch with this library has it.
#include	"midi_config.h"

#include	"MIDIUSB.h"
#include	"arduino_usb_hooks.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wvolatile"	// TinyUSB's, in osal_none.h
#include	"tusb.h"
#include	"device/usbd_pvt.h"
#pragma GCC diagnostic pop

namespace
{
constexpr uint8_t	ENDPOINT_OUT	= 0x05;		// SerialUSB has 0x81, 0x02 and 0x83, HID 0x84
constexpr uint8_t	ENDPOINT_IN	= 0x85;
constexpr uint32_t	GIVE_UP		= 100;		// ms

bool			not_reading	= false;	// the PC, since a message was dropped

struct InterruptLock
{
	uint32_t	primask	= DisableGlobalIRQ();
	~InterruptLock()	{ EnableGlobalIRQ( primask ); }
};

void descriptors( uint8_t *desc, uint8_t interface, bool high_speed )
{
	//	TinyUSB's has no association, which Windows needs next to SerialUSB
	const uint8_t	d[]	= {
		sizeof( tusb_desc_interface_assoc_t ), TUSB_DESC_INTERFACE_ASSOCIATION, interface, 2, TUSB_CLASS_AUDIO, AUDIO_SUBCLASS_CONTROL, AUDIO_FUNC_PROTOCOL_CODE_UNDEF, 0,
		TUD_MIDI_DESCRIPTOR( interface, 0, ENDPOINT_OUT, ENDPOINT_IN, high_speed ? 512 : 64 ),
	};
	memcpy( desc, d, sizeof( d ) );
}

const usbd_class_driver_t	driver	= {
	.name			= "MIDI",
	.init			= midid_init,
	.deinit			= midid_deinit,
	.reset			= midid_reset,
	.open			= midid_open,
	.control_xfer_cb	= midid_control_xfer_cb,
	.xfer_cb		= midid_xfer_cb,
	.xfer_isr		= NULL,
	.sof			= NULL,
};

UsbFunction	function	= { 2, 2, sizeof( tusb_desc_interface_assoc_t ) + TUD_MIDI_DESC_LEN, &driver, descriptors, nullptr };
}

MIDI_	MidiUSB;

MIDI_::MIDI_( void )
{
	usb_add_function( &function );
}

uint32_t MIDI_::available( void )
{
	InterruptLock	lock;

	return tud_midi_available() / 4;
}

midiEventPacket_t MIDI_::read( void )
{
	midiEventPacket_t	event	= {};
	InterruptLock		lock;

	if ( !tud_midi_packet_read( (uint8_t *)&event ) )
		event	= {};
	return event;
}

void MIDI_::sendMIDI( midiEventPacket_t event )
{
	write( (const uint8_t *)&event, sizeof( event ) );
}

size_t MIDI_::write( const uint8_t *buffer, size_t size )
{
	//	With interrupts off, or in one, neither USB nor millis() may move
	bool		can_wait	= !__get_PRIMASK() && !__get_IPSR();
	uint32_t	start		= millis();
	size_t		done		= 0;

	while ( size - done >= 4 )
	{
		{
			InterruptLock	lock;

			if ( !tud_ready() || !tud_midi_mounted() )
				break;

			if ( tud_midi_packet_write( buffer + done ) )
			{
				done		+= 4;
				not_reading	 = false;
				start		 = millis();
				continue;
			}
		}

		if ( !can_wait || not_reading )
			break;

		if ( millis() - start >= GIVE_UP )
			not_reading	= true;
	}
	return done;
}

MIDI_::operator bool()
{
	return tud_ready() && tud_midi_mounted();
}
