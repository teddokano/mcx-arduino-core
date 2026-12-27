/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/** @file arduino_c.h
 *  What Arduino.h gives a C file (a sketch's or a library's .c, such as a
 *  font table or a C protocol library that includes it for its types).
 *
 *  Arduino.h itself is C++: classes, overloads, templates. AVR's and UNO
 *  R4's can be included from C too, and get the part that is C there: the
 *  types, the constants, the macros and the plain functions. This is that
 *  part. Serial, String, Wire, SPI and tone() are for C++ only, there and
 *  here.
 *
 *  The functions are the same ones C++ calls, not copies: they have C++
 *  linkage, so each is declared with the name the C++ compiler gives it.
 *  If one's parameters change in C++, its name here has to change too, or
 *  a C file calling it fails to link (test_Arduino_h_from_C calls each).
 */

#ifndef MCX_ARDUINO_C_H
#define MCX_ARDUINO_C_H

#include	<stdint.h>
#include	<inttypes.h>
#include	<stddef.h>
#include	<stdbool.h>
#include	<stdlib.h>
#include	<string.h>
#include	<ctype.h>
#include	<math.h>

#include	"mcx_arduino_core_version.h"
#include	"avr/pgmspace.h"
#include	"binary.h"
#include	"arduino_c_pins.h"

typedef	bool		boolean;
typedef	uint8_t		byte;
typedef	uint16_t	word;

#define	F( string_literal )	( string_literal )

#define	INPUT				0
#define	OUTPUT				1
#define	INPUT_PULLUP		0x10
#define	INPUT_PULLDOWN		0x20
#define	OUTPUT_OPENDRAIN	0x30

#define	LOW					0
#define	HIGH				1

#define	CHANGE				1
#define	FALLING				2
#define	RISING				3
#define	NOT_AN_INTERRUPT	( -1 )

#define	LSBFIRST			0
#define	MSBFIRST			1

enum {
#define	MCX_C_PIN( name, number )	name = number,
	MCX_C_PINS
#undef	MCX_C_PIN
};
#define	LED_BUILTIN			LEDG

#define	PI					3.1415926535897932384626433832795
#define	HALF_PI				1.5707963267948966192313216916398
#define	TWO_PI				6.283185307179586476925286766559
#define	DEG_TO_RAD			0.017453292519943295769236907684886
#define	RAD_TO_DEG			57.295779513082320876798154814105

#define	radians( deg )		( (deg) * DEG_TO_RAD )
#define	degrees( rad )		( (rad) * RAD_TO_DEG )
#define	sq( x )				( (x) * (x) )
#define	constrain( amt, low, high )	( (amt) < (low) ? (low) : ( (amt) > (high) ? (high) : (amt) ) )
#ifndef min
#define	min( a, b )			( (a) < (b) ? (a) : (b) )
#endif
#ifndef max
#define	max( a, b )			( (a) > (b) ? (a) : (b) )
#endif

#define	lowByte( w )		( (uint8_t)( (w) & 0xff ) )
#define	highByte( w )		( (uint8_t)( (w) >> 8 ) )
#define	bitRead( value, bit )	( ( (value) >> (bit) ) & 0x01 )
#define	bitSet( value, bit )	( (value) |= ( 1UL << (bit) ) )
#define	bitClear( value, bit )	( (value) &= ~( 1UL << (bit) ) )
#define	bitToggle( value, bit )	( (value) ^= ( 1UL << (bit) ) )
#define	bitWrite( value, bit, bitvalue )	( (bitvalue) ? bitSet( (value), (bit) ) : bitClear( (value), (bit) ) )
#define	bit( b )			( 1UL << (b) )
#define	_BV( b )			( 1UL << (b) )

#define	clockCyclesPerMicrosecond()		( F_CPU / 1000000UL )
#define	clockCyclesToMicroseconds( a )	( (a) / clockCyclesPerMicrosecond() )
#define	microsecondsToClockCycles( a )	( (a) * clockCyclesPerMicrosecond() )

#define	interrupts()		__asm volatile ( "cpsie i" ::: "memory" )
#define	noInterrupts()		__asm volatile ( "cpsid i" ::: "memory" )

void	pinMode( int pin_num, int mode )	__asm__( "_Z7pinModeii" );
void	digitalWrite( int pin_num, bool state )	__asm__( "_Z12digitalWriteib" );
bool	digitalRead( int pin_num )	__asm__( "_Z11digitalReadi" );
int	analogRead( int pin_num )	__asm__( "_Z10analogReadi" );
void	analogWrite( int pin_num, int value )	__asm__( "_Z11analogWriteii" );
void	delay( unsigned long ms )	__asm__( "_Z5delaym" );
void	delayMicroseconds( unsigned int us )	__asm__( "_Z17delayMicrosecondsj" );
unsigned long	millis( void )	__asm__( "_Z6millisv" );
unsigned long	micros( void )	__asm__( "_Z6microsv" );
void	attachInterrupt( int int_num, void (*callback)( void ), int mode )	__asm__( "_Z15attachInterruptiPFvvEi" );
void	detachInterrupt( int int_num )	__asm__( "_Z15detachInterrupti" );
int	digitalPinToInterrupt( int pin_num )	__asm__( "_Z21digitalPinToInterrupti" );
void	shiftOut( int dataPin, int clockPin, int bitOrder, uint8_t val )	__asm__( "_Z8shiftOutiiih" );
uint8_t	shiftIn( int dataPin, int clockPin, int bitOrder )	__asm__( "_Z7shiftIniii" );

static inline void	yield( void )	{}

static inline long	map( long x, long in_min, long in_max, long out_min, long out_max )
{
	return	(x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

char	*itoa( int value, char *str, int base );
char	*utoa( unsigned value, char *str, int base );
char	*ltoa( long value, char *str, int base );
char	*ultoa( unsigned long value, char *str, int base );
char	*dtostrf( double val, signed char width, unsigned char prec, char *str );

#endif // !MCX_ARDUINO_C_H
