/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 *
 *  analogWrite() on the pins without PWM hardware. Internal: not part of
 *  the public API, and not included from Arduino.h.
 */

#ifndef R01LIB_ARDUINO_SOFT_PWM_H
#define R01LIB_ARDUINO_SOFT_PWM_H

#include	<stdint.h>

/** Sends PWM on a pin from a timer interrupt, at 1kHz, until the pin is
 *  released (see below).
 * @param pin_num the sketch's pin number
 * @param raw_pin the same pin as r01lib's raw value
 * @param num,den the duty, num / den
 * @return false if the pin can't: no such pin, or a duty nearest to 0 or 1
 */
bool	soft_pwm_write( int pin_num, int raw_pin, uint32_t num, uint32_t den );

/** Ends the PWM on a pin, if it has any, leaving the pin's level as it is.
 *  nullptr until the first soft_pwm_write() (arduino_io.cpp).
 */
extern void	(*soft_pwm_release_hook)( int raw_pin );

#endif	// R01LIB_ARDUINO_SOFT_PWM_H
