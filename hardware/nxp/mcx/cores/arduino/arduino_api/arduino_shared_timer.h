/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 *
 *  The timer that makes pulses in software on pins without PWM hardware,
 *  shared by the bundled Servo library and analogWrite(). Internal: not
 *  part of the public API, and not included from Arduino.h.
 *
 *  It counts freely, and each user has a match channel of its own with a
 *  function called from the timer's interrupt. CTIMER2 on FRDM-MCXA153,
 *  A156 and N236, CTIMER3 on FRDM-MCXN947 (where MCXEthernet uses
 *  CTIMER2), both at 12MHz, and TPM2 at 1.5MHz on FRDM-MCXC444.
 */

#ifndef R01LIB_ARDUINO_SHARED_TIMER_H
#define R01LIB_ARDUINO_SHARED_TIMER_H

#include	<stdint.h>

namespace shared_timer {

/** The match channels, and whose they are */
enum Channel { SERVO, SOFT_PWM, CHANNELS };

#if defined( CPU_MCXC444VLH )
constexpr uint32_t	COUNT_MASK	= 0xFFFFu;		// a turn takes 43.7ms
#else
constexpr uint32_t	COUNT_MASK	= 0xFFFFFFFFu;	// 357s
#endif

/** Starts the counter, the first time any channel calls it, and sets the
 *  function to call when the channel's match comes. Its interrupt stays
 *  off until enable(). */
void		begin( Channel ch, void (*callback)( void ) );

/** The count now */
uint32_t	now( void );

/** Counts in a time [us], rounded down; up to 20000us or so */
uint32_t	us_to_ticks( uint32_t us );

/** Sets the channel's next match. One already passed, or too close to set
 *  safely, comes a few microseconds from now instead of a turn later.
 *  Call it from the channel's callback or with interrupts off.
 * @return the match set
 */
uint32_t	schedule( Channel ch, uint32_t t );

/** Turns the channel's interrupt on or off. Call them from the channel's
 *  callback or with interrupts off. */
void		enable( Channel ch );
void		disable( Channel ch );

/** Whether a comes after b, on a counter that wraps */
inline bool after( uint32_t a, uint32_t b )
{
	uint32_t	d	= ( a - b ) & COUNT_MASK;

	return	d != 0 && d < COUNT_MASK / 2u + 1u;
}

}	// namespace shared_timer

#endif	// R01LIB_ARDUINO_SHARED_TIMER_H
