/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 *
 *  Original implementation of the official Servo library's interface on
 *  FlexPWM/TPM, and on a timer interrupt for the pins without PWM; none of
 *  its source (LGPL 2.1) is copied.
 */

#include "Servo.h"
#include "arduino_shared_timer.h"

//	arduino_io.cpp: the raw pin value for an Arduino pin number, -1 for none
int	arduino_pin_raw( int pin_num );

static uint8_t	servo_count	= 0;

//	The pins without PWM: one timer interrupt raises each attached pin in
//	turn, by index, and lowers it after its pulse width, then waits for the
//	rest of the 20ms. The timer counts freely and each interrupt sets the
//	next match from the last one, not from when it ran, so a late
//	interrupt shifts both ends of a pulse alike. The timer is the core's,
//	shared with analogWrite() (arduino_shared_timer.h).
namespace {

struct Channel
{
	volatile uint32_t	*set_reg	= nullptr;	// the pin's GPIO PSOR
	volatile uint32_t	*clear_reg	= nullptr;	// and PCOR
	uint32_t			mask		= 0;
	volatile uint32_t	ticks		= 0;		// pulse width
	volatile bool		active		= false;
};

Channel		channels[ MAX_SERVOS ];
int			current		= -1;		// the channel whose pulse is on, -1 between frames
uint32_t	next_at		= 0;		// the match set last
uint32_t	frame_start	= 0;
bool		ready		= false;
bool		running		= false;
uint32_t	margin_ticks	= 0;	// 10us: the least gap between frames
uint32_t	refresh_ticks	= 0;	// 20ms

void service( void )
{
	uint32_t	t	= next_at;

	if ( current >= 0 && channels[ current ].clear_reg )
		*channels[ current ].clear_reg	= channels[ current ].mask;

	while ( ++current < MAX_SERVOS && !channels[ current ].active )
		;

	if ( current < MAX_SERVOS )
	{
		Channel	&c	= channels[ current ];

		*c.set_reg	= c.mask;
		t			+= c.ticks;
	}
	else
	{
		current	= -1;

		bool	any	= false;

		for ( const Channel &c : channels )
			any	= any || c.active;

		if ( !any )
		{
			shared_timer::disable( shared_timer::SERVO );
			running	= false;
			return;
		}

		//	The next frame 20ms after this one began, or at once if the
		//	pulses took longer
		uint32_t	frame_end	= frame_start + refresh_ticks;
		uint32_t	soonest		= t + margin_ticks;

		t			= shared_timer::after( frame_end, soonest ) ? frame_end : soonest;
		frame_start	= t;
	}

	next_at	= shared_timer::schedule( shared_timer::SERVO, t );
}

void start( void )
{
	if ( running )
		return;

	current	= -1;
	next_at		= shared_timer::schedule( shared_timer::SERVO, shared_timer::now() + margin_ticks );
	frame_start	= next_at;

	shared_timer::enable( shared_timer::SERVO );
	running	= true;
}

uint32_t irq_save( void )
{
	uint32_t	primask	= __get_PRIMASK();

	__disable_irq();
	return	primask;
}

void irq_restore( uint32_t primask )
{
	__set_PRIMASK( primask );
}

}	// namespace

Servo::Servo()
{
	index	= servo_count < MAX_SERVOS ? servo_count++ : INVALID_SERVO;
}

uint8_t Servo::attach( int pin )
{
	return	attach( pin, MIN_PULSE_WIDTH, MAX_PULSE_WIDTH );
}

uint8_t Servo::attach( int pin, int min, int max )
{
	if ( index == INVALID_SERVO )
		return	INVALID_SERVO;

	//	The official library takes any pin, so sketches don't check what
	//	attach() returns: failing quietly here would leave the servo still
	//	with no hint why. Stop and say so, as analogWriteFrequency() does.
	if ( arduino_pin_raw( pin ) < 0 )
		panic( "Servo: no such pin" );

	PwmOut	*p	= analog_pwm_out( pin );

	if ( attached() && !( p && p == pwm ) )
		detach();	// moving to another pin: stop the old one's pulses

	this->pin	= pin;
	min_us		= min;
	max_us		= max;

	if ( p )
	{
		pwm	= p;
		pwm->period_us( REFRESH_INTERVAL );
		writeMicroseconds( pulse_us );	// clamps a width written before to the new range

		return	index;
	}

	pinMode( pin, OUTPUT );
	digitalWrite( pin, LOW );

	GPIO_Type	*port	= digitalPinToPort( pin );

	if ( port == nullptr )
		panic( "Servo: no such pin" );

	if ( !ready )
	{
		//	The conversions done once, so that the interrupt doesn't divide
		//	(in software on the Cortex-M0+)
		shared_timer::begin( shared_timer::SERVO, service );
		margin_ticks	= shared_timer::us_to_ticks( 10u );
		refresh_ticks	= shared_timer::us_to_ticks( REFRESH_INTERVAL );
		ready			= true;
	}

	Channel		&c			= channels[ index ];
	uint32_t	primask		= irq_save();

	c.set_reg	= &port->PSOR;
	c.clear_reg	= &port->PCOR;
	c.mask		= digitalPinToBitMask( pin );
	irq_restore( primask );

	on_timer	= true;
	writeMicroseconds( pulse_us );

	primask		= irq_save();
	c.active	= true;
	start();
	irq_restore( primask );

	return	index;
}

void Servo::detach()
{
	if ( pwm )
		pwm->pulsewidth_us( 0 );

	if ( on_timer )
	{
		Channel		&c			= channels[ index ];
		uint32_t	primask		= irq_save();

		c.active		= false;
		*c.clear_reg	= c.mask;	// cuts a pulse that is on; the timer stops after the frame if none is left
		irq_restore( primask );
	}

	pwm			= nullptr;
	on_timer	= false;
	pin			= -1;
}

void Servo::write( int value )
{
	if ( value < MIN_PULSE_WIDTH )
	{
		value	= constrain( value, 0, 180 );
		value	= map( value, 0, 180, min_us, max_us );
	}

	writeMicroseconds( value );
}

void Servo::writeMicroseconds( int value )
{
	if ( index == INVALID_SERVO )
		return;

	pulse_us	= constrain( value, min_us, max_us );
	send();
}

void Servo::send()
{
	if ( pwm )
		pwm->pulsewidth_us( pulse_us );
	else if ( on_timer )
		channels[ index ].ticks	= shared_timer::us_to_ticks( (uint32_t)constrain( pulse_us, 0, REFRESH_INTERVAL ) );	// takes effect from the next pulse
}

int Servo::read()
{
	// The +1 makes a width written from an angle read back as that angle:
	// map() rounds down both ways
	return	map( readMicroseconds() + 1, min_us, max_us, 0, 180 );
}

int Servo::readMicroseconds()
{
	return	index == INVALID_SERVO ? 0 : pulse_us;
}

bool Servo::attached()
{
	return	pwm != nullptr || on_timer;
}
