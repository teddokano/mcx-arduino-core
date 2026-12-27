/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/** @file MIDIUSB.h
 *  USB MIDI on the MCU's own USB connector, with the API of Arduino's
 *  MIDIUSB library. The board is one MIDI input and one MIDI output to the PC.
 *
 *  A sketch with this library has the MCU's own USB started before setup(),
 *  as MIDI and as SerialUSB. SerialUSB.end() takes both off the bus,
 *  SerialUSB.begin() brings both back.
 */

#ifndef MCX_MIDIUSB_H
#define MCX_MIDIUSB_H

#include	<Arduino.h>

/** One MIDI message, as USB carries it */
typedef struct
{
	uint8_t	header;		///< cable number (0) << 4 | the first 4 bits of byte1, for a channel message
	uint8_t	byte1;		///< status and channel, such as 0x90 | channel for a note on
	uint8_t	byte2;		///< first data byte, such as the note
	uint8_t	byte3;		///< second data byte, such as the velocity
} midiEventPacket_t;

/** The MIDI port to the PC. Used as MidiUSB */
class MIDI_
{
public:
	MIDI_( void );

	/** @return messages from the PC waiting to be read */
	uint32_t	available( void );

	/** @return the next message from the PC, its header 0 when there is none */
	midiEventPacket_t	read( void );

	/** Nothing to do: each message goes out at once */
	void	flush( void )	{}

	/** Send one message. Waits for room up to 100ms, then drops it, so a
	 *  sketch isn't stopped by the PC. Dropped at once with no PC connected or
	 *  the PC asleep, and while the PC still isn't reading after such a wait. */
	void	sendMIDI( midiEventPacket_t event );

	/** Send messages, 4 bytes each
	 *  @return bytes taken, a multiple of 4 */
	size_t	write( const uint8_t *buffer, size_t size );

	/** @return true with a PC connected and awake */
	operator bool();
};

/** The one MIDI_ object */
extern MIDI_	MidiUSB;

#endif	// !MCX_MIDIUSB_H
