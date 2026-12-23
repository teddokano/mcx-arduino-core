/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

#ifndef R01LIB_ARDUINO_ANALOG_H
#define R01LIB_ARDUINO_ANALOG_H

#include	<stdint.h>

/** Read an analog input pin. Lazily creates the pin's AnalogIn instance on
 *  first use. Calls panic() if pin_num isn't one of this board's
 *  analog-capable pins, except A3 on FRDM-MCXN236 (the blue LED's pin),
 *  which returns -1 instead. As on AVR, 0..5 mean A0..A5, so
 *  analogRead( 0 ) reads A0.
 * @param pin_num analog pin (A0..A5, board-dependent which are wired, or 0..5 for them)
 * @return raw ADC reading, scaled to analogReadResolution() bits (10 by default)
 */
int		analogRead( int pin_num );

/** Set a PWM output pin's duty cycle. Lazily creates the pin's PwmOut
 *  instance on first use, with the default 1kHz period -- or, if the other
 *  pin of its FlexPWM submodule is already running, at that pin's period.
 *  After pinMode() has made the pin GPIO, this puts it back on FlexPWM.
 *  On any other digital pin a timer interrupt makes the PWM, at 1kHz
 *  (since 1.1.0; before, the pin only went HIGH or LOW). Other interrupts
 *  can make its pulses a few microseconds longer or shorter.
 *  digitalWrite(), pinMode() and tone() on such a pin end its PWM.
 * @param pin_num any digital pin; PWM hardware is on PWM0..PWM5, and also D3/D5/D6/D9 on
 *  FRDM-MCXA156 and FRDM-MCXN236 (on FRDM-MCXC444, on D3/D5/D6/D9/D10 only)
 * @param value duty cycle, scaled to analogWriteResolution() bits (8 by default, so 0..255).
 *  It is set to the nearest tick of the PWM's counter: every value is a
 *  step of its own while one period has at least as many ticks as the
 *  resolution has values (8 bits up to 375kHz on FRDM-MCXA153/A156, about
 *  586kHz on FRDM-MCXN947/N236 and 187.5kHz on FRDM-MCXC444).
 */
void	analogWrite( int pin_num, int value );

/*
 *  analogWriteFrequency() is not part of the official Arduino API --
 *  it's a de facto extension some vendor cores provide (e.g. Teensy's
 *  analogWriteFrequency(pin, freq)), included here for the same reason:
 *  official Arduino never standardized PWM frequency control since AVR's
 *  timers can't do it cleanly.
 *
 *  Sets the given pin's PWM period to 1/frequency, to the nearest tick
 *  of the PWM's clock, preserving its current pulse width (same
 *  semantics as PwmOut::
 *  period()/period_us() -- the duty cycle *ratio* is not preserved
 *  across a frequency change, only the absolute pulse width, clamped to
 *  the new period if it no longer fits).
 *
 *  Caveat: PWM0-5 pair up two-to-a-FlexPWM-submodule (PWM0/PWM1,
 *  PWM2/PWM3, PWM4/PWM5; on FRDM-MCXA156 also D6/D9), and a submodule's
 *  period register is shared by both channels -- changing one pin's
 *  frequency changes its paired pin's frequency too, and the paired pin
 *  keeps its pulse width as above. analogWrite() on
 *  either pin afterwards sets its duty at the shared frequency. See this
 *  board's PIN_MAPPING_*.md.
 *
 *  A pin whose PWM a timer interrupt makes (see analogWrite()) stays at
 *  1kHz: this stops the sketch with panic() there.
 *
 * @param pin_num PWM pin (PWM0..PWM5, and D3/D5/D6/D9 on FRDM-MCXA156 and FRDM-MCXN236)
 * @param frequency new PWM frequency in Hz; call this before analogWrite() to set duty at the new rate
 */
void	analogWriteFrequency( int pin_num, uint32_t frequency );

/*
 *  analogReference() is a no-op on this board: the LPADC's reference
 *  voltage source is fixed in hardware (VDDA, see AnalogIn.cpp) and isn't
 *  switchable, unlike AVR-family boards. Declared for sketch compatibility
 *  only -- calling it does nothing.
 *
 * @param mode ignored
 */
void	analogReference( uint8_t mode );

/** @name analogReference() mode names
 *  Accepted and ignored (see above), so sketches that pass them compile.
 *  DEFAULT/INTERNAL/EXTERNAL take ArduinoCore-avr's values; AR_DEFAULT/
 *  AR_INTERNAL/AR_EXTERNAL are the names the UNO R4 and other 32-bit cores
 *  use instead.
 */
///@{
#define	DEFAULT		1
#define	INTERNAL	3
#define	EXTERNAL	0
#define	AR_DEFAULT	DEFAULT
#define	AR_INTERNAL	INTERNAL
#define	AR_EXTERNAL	EXTERNAL
///@}

/** Change analogRead()'s return value scaling.
 * @param bits result resolution, clamped to 1..16
 */
void	analogReadResolution( int bits );

/** Change analogWrite()'s duty-cycle value scaling.
 * @param bits duty resolution, clamped to 1..16 (so max duty value is (1<<bits)-1)
 */
void	analogWriteResolution( int bits );

class PwmOut;
/** Not part of the Arduino API: for the libraries bundled with this core
 *  (Servo), which set a PWM pin's pulse width in microseconds instead of
 *  through analogWrite()'s duty scaling. Gives the PwmOut that analogWrite()
 *  uses for the pin, made on first use, and takes the pin back from
 *  pinMode() as analogWrite() does. Its period is shared with the other pin
 *  of its FlexPWM submodule, as with analogWriteFrequency().
 * @param pin_num PWM pin (PWM0..PWM5, and D3/D5/D6/D9 on FRDM-MCXA156 and FRDM-MCXN236)
 * @return the pin's PwmOut, or nullptr if the pin has no PWM
 */
PwmOut	*analog_pwm_out( int pin_num );

#endif // !R01LIB_ARDUINO_ANALOG_H
