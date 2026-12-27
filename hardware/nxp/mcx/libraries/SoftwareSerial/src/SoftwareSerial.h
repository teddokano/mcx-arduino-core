/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 *
 *  SoftwareSerial's interface: a serial port on any two digital pins.
 *  Written from scratch to the interface of the AVR core's library (none of
 *  its source, LGPL 2.1 or later, is copied), so sketches written for it build
 *  unchanged.
 *
 *  It receives by the pin's interrupt: each change is timed, and the bits
 *  follow from the times. It sends by counting SysTick. So it takes no timer
 *  and no UART, and works the same on every board.
 *
 *  As on AVR: 8 data bits, no parity and 1 stop bit; only one object receives
 *  at a time, the last one that begin() or listen() was called for; write()
 *  returns when the byte has gone. Unlike AVR, interrupts stay on while it
 *  sends, so millis() keeps time, and it can receive meanwhile. Only the MCU's
 *  own USB waits for the end of each byte.
 *
 *  An interrupt function that runs for long, or noInterrupts(), makes it lose
 *  or garble bytes.
 */

#ifndef MCX_SOFTWARESERIAL_H
#define MCX_SOFTWARESERIAL_H

#include	<Arduino.h>

#ifndef _SS_MAX_RX_BUFF
#define _SS_MAX_RX_BUFF	64	// the receive buffer, as on AVR
#endif

/** A serial port on any two digital pins, with the API of the AVR core's
 *  library. Dependable up to 19200 baud. One object receives at a time */
class SoftwareSerial : public Stream
{
public:
	/** @param receivePin a pin with an interrupt
	 * @param transmitPin any digital pin
	 * @param inverse_logic true: the line is low between bytes
	 */
	SoftwareSerial( int receivePin, int transmitPin, bool inverse_logic = false );
	~SoftwareSerial();

	/** Sets the pins up, and listens
	 * @param speed in bits per second
	 */
	void	begin( long speed );
	/** Stops receiving on this object */
	void	end( void );

	/** Receives on this object from now on, and no more on the one before,
	 *  whose bytes not read yet are lost
	 * @return false if it was listening already
	 */
	bool	listen( void );
	/** @return whether this object is the one that receives */
	bool	isListening( void )	{ return active == this; }
	/** @return false if it wasn't listening */
	bool	stopListening( void );

	/** @return whether bytes were lost to a full buffer since the last call */
	bool	overflow( void );

	int		available( void ) override;
	int		read( void ) override;
	int		peek( void ) override;
	size_t	write( uint8_t c ) override;
	using Print::write;

	/** Nothing to do: write() returns when the byte has gone */
	void	flush( void ) override {}
	/** @return true always, as on AVR */
	operator bool()		{ return true; }

private:
	static SoftwareSerial	*active;

	static void	on_change( void );
	void		change( bool one );
	void		settle( void );

	int		rx_pin, tx_pin;
	bool	inverse;
	uint32_t	baud;
	uint32_t	bit_q4;		// microseconds, times 16

	volatile uint32_t	*rx_in;
	uint32_t			rx_mask;
	GPIO_Type			*tx_port;
	uint32_t			tx_mask;
};

#endif	// MCX_SOFTWARESERIAL_H
