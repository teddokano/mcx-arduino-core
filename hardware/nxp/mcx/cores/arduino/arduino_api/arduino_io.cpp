/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

#include        "r01lib.h"
#include        "Arduino.h"

#define MAX_DIGITAL_PINS    128

static DigitalInOut*    digital_pins[ MAX_DIGITAL_PINS ]    = {};
static InterruptIn*     interrupt_pins[ MAX_DIGITAL_PINS ]  = {};
static uint8_t          pin_modes[ MAX_DIGITAL_PINS ]       = {};  // the last pinMode() mode, valid where digital_pins[] is set

// arduino_analog.cpp: a PwmOut on the pin stops owning it
void analog_pin_to_gpio( int raw_pin );

// arduino_soft_pwm.cpp sets this at the first PWM in software: takes a pin
// away from it, if it is there. A pointer, so that a sketch without
// analogWrite() doesn't link the PWM and its interrupt.
void (*soft_pwm_release_hook)( int raw_pin ) = nullptr;

// Called by analogWrite() when it puts a pin on FlexPWM: the pinMode() GPIO
// object made for the pin would otherwise still claim it. Returns whether
// there was one.
bool digital_pin_drop( int raw_pin )
{
		if ( raw_pin < 0 || raw_pin >= MAX_DIGITAL_PINS || digital_pins[ raw_pin ] == nullptr )
				return false;

		delete digital_pins[ raw_pin ];
		digital_pins[ raw_pin ] = nullptr;
		return true;
}

static void set_pin_mode( int pin_num, int mode )
{
		analog_pin_to_gpio( pin_num );

		pin_modes[ pin_num ]    = (uint8_t)mode;

		int     dir       = (mode == OUTPUT || mode == OUTPUT_OPENDRAIN) ? DigitalInOut::OUTPUT : DigitalInOut::INPUT;
		int     pin_mode  = DigitalInOut::PullNone;

		if ( mode == INPUT_PULLUP )
				pin_mode = DigitalInOut::PullUp;
		else if ( mode == INPUT_PULLDOWN )
				pin_mode = DigitalInOut::PullDown;
		else if ( mode == OUTPUT_OPENDRAIN )
				pin_mode = DigitalInOut::OpenDrain;

		if ( digital_pins[ pin_num ] != nullptr )
		{
				if ( dir == OUTPUT )
						digital_pins[ pin_num ]->output();
				else
						digital_pins[ pin_num ]->input();

				digital_pins[ pin_num ]->mode( pin_mode );
				digital_pins[ pin_num ]->pin_mux( kPORT_MuxAsGpio );   // reclaim as plain GPIO (ALT0 on MCX, ALT1 on FRDM-MCXC444), regardless of any peripheral mode a prior begin() (I2C/I3C/SPI/PWM) left the pin in
		}
		else
		{
				digital_pins[ pin_num ] = new DigitalInOut( pin_num, dir, 0, pin_mode );

				if ( digital_pins[ pin_num ] == nullptr )
						panic( "error @ new, in pinMode()" );

				digital_pins[ pin_num ]->pin_mux( kPORT_MuxAsGpio );   // some pins (e.g. MB_RX/MB_TX = I3C_SDA/I3C_SCL) boot up muxed to a non-GPIO peripheral function instead of the usual GPIO default
		}
}

void pinMode( int pin_num, int mode )
{
#ifdef  ARDUINO_PIN_RENUMBERING
		pin_num = arduino_pin_by_number[ pin_num ];
#endif

		if ( pin_num < 0 || pin_num >= MAX_DIGITAL_PINS )
				return;

		if ( soft_pwm_release_hook )
				soft_pwm_release_hook( pin_num );

		set_pin_mode( pin_num, mode );
}

// For TwoWire::setPins(): arduino_i2c.cpp speaks r01lib's raw pin values
// only, and sketches give it Arduino pin numbers. -1 for no such pin
int arduino_pin_raw( int pin_num )
{
#ifdef  ARDUINO_PIN_RENUMBERING
		constexpr int   count   = (int)( sizeof( arduino_pin_by_number ) / sizeof( arduino_pin_by_number[0] ) );

		return ( 0 <= pin_num && pin_num < count ) ? arduino_pin_by_number[ pin_num ] : -1;
#else
		return pin_num;
#endif
}

void digitalWrite( int pin_num, bool state )
{
#ifdef  ARDUINO_PIN_RENUMBERING
		pin_num = arduino_pin_by_number[ pin_num ];
#endif

		if ( pin_num < 0 || pin_num >= MAX_DIGITAL_PINS )
				return;

		// As on AVR, digitalWrite() ends the pin's analogWrite()
		if ( soft_pwm_release_hook )
				soft_pwm_release_hook( pin_num );

		if ( digital_pins[ pin_num ] != nullptr )
				*(digital_pins[ pin_num ]) = state;
}

bool digitalRead( int pin_num )
{
#ifdef  ARDUINO_PIN_RENUMBERING
		pin_num = arduino_pin_by_number[ pin_num ];
#endif

		if ( pin_num < 0 || pin_num >= MAX_DIGITAL_PINS )
				return false;

		if ( digital_pins[ pin_num ] != nullptr )
				return *(digital_pins[ pin_num ]);

		return false;
}

void attachInterrupt( int pin_num, void (*callback)(void), int mode )
{
#ifdef  ARDUINO_PIN_RENUMBERING
		pin_num = arduino_pin_by_number[ pin_num ];
#endif

		if ( pin_num < 0 || pin_num >= MAX_DIGITAL_PINS )
				return;

		InterruptIn* int_pin    = interrupt_pins[ pin_num ];

		if ( int_pin == nullptr )
		{
				int_pin    = new InterruptIn( pin_num );

				if ( int_pin == nullptr )
						panic( "error @ new, in attachInterrupt()" );

				interrupt_pins[ pin_num ]    = int_pin;

				// The InterruptIn's own DigitalInOut constructor has just set
				// the pin up afresh: input, no pull. Arduino's attachInterrupt()
				// leaves the pin as pinMode() set it -- pinMode(INPUT_PULLUP)
				// then attachInterrupt() is the usual way to wire a button or
				// an open-drain INT line -- so put that back. An
				// analogWrite() by timer interrupt goes on.
				if ( digital_pins[ pin_num ] != nullptr )
						set_pin_mode( pin_num, pin_modes[ pin_num ] );
		}

		switch ( mode )
		{
				case    RISING:
						int_pin->rise( callback );
						break;

				case    FALLING:
						int_pin->fall( callback );
						break;

				case    CHANGE:
						int_pin->change( callback );
						break;

				case    LOW:
						int_pin->low( callback );
						break;

				default:
						panic( "error @ attachInterrupt(), unknown mode" );
						break;
		}
}

void detachInterrupt( int pin_num )
{
#ifdef  ARDUINO_PIN_RENUMBERING
		pin_num = arduino_pin_by_number[ pin_num ];
#endif

		if ( pin_num < 0 || pin_num >= MAX_DIGITAL_PINS )
				return;

		if ( interrupt_pins[ pin_num ] != nullptr )
				interrupt_pins[ pin_num ]->disable();
}

int digitalPinToInterrupt( int pin_num )
{
		return  pin_num;
}

GPIO_Type* digitalPinToPort( int pin_num )
{
#ifdef  ARDUINO_PIN_RENUMBERING
		pin_num = arduino_pin_by_number[ pin_num ];
#endif

		if ( pin_num < 0 || pin_num >= MAX_DIGITAL_PINS || digital_pins[ pin_num ] == nullptr )
				return  nullptr;

		return  digital_pins[ pin_num ]->gpio_base();
}

uint32_t digitalPinToBitMask( int pin_num )
{
#ifdef  ARDUINO_PIN_RENUMBERING
		pin_num = arduino_pin_by_number[ pin_num ];
#endif

		if ( pin_num < 0 || pin_num >= MAX_DIGITAL_PINS || digital_pins[ pin_num ] == nullptr )
				return  0;

		return  1UL << digital_pins[ pin_num ]->gpio_bit();
}

volatile uint32_t* portOutputRegister( GPIO_Type *port )
{
		return  port ? &port->PDOR : nullptr;
}

volatile uint32_t* portInputRegister( GPIO_Type *port )
{
		return  port ? &port->PDIR : nullptr;
}

volatile uint32_t* portModeRegister( GPIO_Type *port )
{
		return  port ? &port->PDDR : nullptr;
}

void shiftOut( int dataPin, int clockPin, int bitOrder, uint8_t val )
{
		for ( int i = 0; i < 8; i++ )
		{
				if ( bitOrder == LSBFIRST )
						digitalWrite( dataPin, !!(val & (1 << i)) );
				else
						digitalWrite( dataPin, !!(val & (1 << (7 - i))) );

				digitalWrite( clockPin, HIGH );
				digitalWrite( clockPin, LOW );
		}
}

uint8_t shiftIn( int dataPin, int clockPin, int bitOrder )
{
		uint8_t	value	= 0;

		for ( int i = 0; i < 8; i++ )
		{
				digitalWrite( clockPin, HIGH );

				if ( bitOrder == LSBFIRST )
						value |= digitalRead( dataPin ) << i;
				else
						value |= digitalRead( dataPin ) << (7 - i);

				digitalWrite( clockPin, LOW );
		}

		return	value;
}

unsigned long pulseIn( int pin_num, bool state, unsigned long timeout )
{
		unsigned long	start_wait	= micros();

		while ( digitalRead( pin_num ) == state )
				if ( (micros() - start_wait) > timeout )
						return	0;

		while ( digitalRead( pin_num ) != state )
				if ( (micros() - start_wait) > timeout )
						return	0;

		unsigned long	start_pulse	= micros();

		while ( digitalRead( pin_num ) == state )
				if ( (micros() - start_pulse) > timeout )
						return	0;

		return	micros() - start_pulse;
}

unsigned long pulseInLong( int pin_num, bool state, unsigned long timeout )
{
		return	pulseIn( pin_num, state, timeout );
}

// The pin numbers a C file gets from Arduino.h (arduino_c_pins.h) are these
#include	"arduino_c_pins.h"
#define	MCX_C_PIN( name, number )	static_assert( name == number );
MCX_C_PINS
#undef	MCX_C_PIN
