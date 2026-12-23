/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 *
 *  PWM on any digital pin, from the timer it shares with Servo
 *  (arduino_shared_timer.h). Every 1ms the interrupt raises all the pins
 *  together, then lowers each at the end of its pulse; pins with the same
 *  duty share an interrupt. An interrupt starts a little early and waits
 *  for the exact count, so that how long it takes to begin doesn't show in
 *  the pulses, and stays for the next edge if that is only a few
 *  microseconds away.
 */

#include	"r01lib.h"
#include	"pin_registry.h"
#include	"Arduino.h"
#include	"arduino_shared_timer.h"
#include	"arduino_soft_pwm.h"

using shared_timer::after;
using shared_timer::SOFT_PWM;

namespace {

struct Pin
{
	Pin					*next;
	int					raw;
	volatile uint32_t	*set_reg;	// the pin's GPIO PSOR
	volatile uint32_t	*clear_reg;	// and PCOR
	uint32_t			mask;
	volatile uint32_t	ticks;		// pulse width, 0 for a pin not in use
	uint32_t			fall;		// when this period's pulse ends
	bool				high;		// the pulse is on
};

Pin			*pins			= nullptr;	// never freed: a pin used once is likely to be used again
bool		running			= false;
bool		pulses_on		= false;	// some pin is high: next_edge is a fall, not the next period
uint32_t	next_edge		= 0;
uint32_t	period_start	= 0;
uint32_t	period_ticks	= 0;		// 1ms
uint32_t	lead_ticks		= 0;		// how early the interrupt is set
uint32_t	stay_ticks		= 0;		// an edge closer than this is waited for, not scheduled

uint32_t irq_save( void )
{
	uint32_t	primask	= __get_PRIMASK();

	__disable_irq();
	return	primask;
}

Pin *find( int raw_pin )
{
	Pin	*p	= pins;

	while ( p && p->raw != raw_pin )
		p	= p->next;

	return	p;
}

//	Raises the pins, and gives the first fall. The pulses are timed from
//	when the pins do go up, which is late if another interrupt was running
bool raise( void )
{
	uint32_t	start	= shared_timer::now();
	uint32_t	first	= period_ticks;
	bool		any		= false;

	for ( Pin *p = pins; p; p = p->next )
	{
		uint32_t	ticks	= p->ticks;

		if ( ticks == 0 )
			continue;

		*p->set_reg	= p->mask;
		p->high		= true;
		p->fall		= start + ticks;
		any			= true;

		if ( ticks < first )
			first	= ticks;
	}

	//	The periods follow each other from the count they were due at, so
	//	being late once doesn't move the rest. Over a period late (a
	//	debugger, or interrupts off for long): start again from here
	if ( after( start, period_start + period_ticks ) )
		period_start	= start;

	pulses_on	= any;
	next_edge	= start + first;

	return	any;
}

//	Lowers the pins whose pulse has ended, and finds the next edge
void lower( void )
{
	uint32_t	t		= shared_timer::now();
	bool		any		= false;

	for ( Pin *p = pins; p; p = p->next )
	{
		if ( !p->high )
			continue;

		if ( !after( p->fall, t ) )
		{
			*p->clear_reg	= p->mask;
			p->high			= false;
		}
		else
		{
			if ( !any || after( next_edge, p->fall ) )
				next_edge	= p->fall;

			any	= true;
		}
	}

	pulses_on	= any;

	if ( !any )
	{
		period_start	+= period_ticks;
		next_edge		= period_start;
	}
}

void service( void )
{
	while ( !after( next_edge, shared_timer::now() + stay_ticks ) )
	{
		while ( after( next_edge, shared_timer::now() ) )
			;

		if ( pulses_on )
		{
			lower();
		}
		else if ( !raise() )
		{
			shared_timer::disable( SOFT_PWM );
			running	= false;
			return;
		}
	}

	shared_timer::schedule( SOFT_PWM, next_edge - lead_ticks );
}

//	With interrupts off
void start( void )
{
	if ( running )
		return;

	pulses_on		= false;
	period_start	= shared_timer::now() + stay_ticks + lead_ticks;
	next_edge		= period_start;

	shared_timer::schedule( SOFT_PWM, period_start - lead_ticks );
	shared_timer::enable( SOFT_PWM );
	running	= true;
}

void release( int raw_pin )
{
	Pin	*p	= find( raw_pin );

	if ( p == nullptr || p->ticks == 0 )
		return;

	//	The interrupt stops by itself at the next period if no pin is left
	uint32_t	primask	= irq_save();

	p->ticks	= 0;
	p->high		= false;
	__set_PRIMASK( primask );
}

}	// namespace

bool soft_pwm_write( int pin_num, int raw_pin, uint32_t num, uint32_t den )
{
	if ( raw_pin < 0 )
		return	false;

	if ( soft_pwm_release_hook == nullptr )
	{
		shared_timer::begin( SOFT_PWM, service );
		period_ticks	= shared_timer::us_to_ticks( 1000u );
		lead_ticks		= shared_timer::us_to_ticks( 3u );
		stay_ticks		= shared_timer::us_to_ticks( 7u );

		soft_pwm_release_hook	= release;
	}

	uint32_t	ticks	= ( num * period_ticks + den / 2u ) / den;	// at most 65535 * 12000

	if ( ticks == 0 || ticks >= period_ticks )
	{
		//	Finer than the timer: the shortest pulse or gap it has, as the
		//	duty is neither 0 nor 1
		ticks	= ticks ? period_ticks - 1u : 1u;
	}

	Pin	*p	= find( raw_pin );

	//	Already running, and still GPIO (SPI.begin(), say, takes its pins):
	//	the new width counts from the next period
	if ( p && p->ticks && pin_registry_read_pcr( (uint8_t)raw_pin ).mux == kPORT_MuxAsGpio )
	{
		p->ticks	= ticks;
		return	true;
	}

	pinMode( pin_num, OUTPUT );

	GPIO_Type	*port	= digitalPinToPort( pin_num );

	if ( port == nullptr )
		return	false;

	bool	made	= p == nullptr;

	if ( made )
	{
		p	= new Pin;

		if ( p == nullptr )
			panic( "error @ new, in analogWrite()" );

		p->raw			= raw_pin;
		p->set_reg		= &port->PSOR;
		p->clear_reg	= &port->PCOR;
		p->mask			= digitalPinToBitMask( pin_num );
		p->high			= false;
	}

	uint32_t	primask	= irq_save();

	p->ticks	= ticks;

	if ( made )
	{
		p->next	= pins;
		pins	= p;
	}

	start();
	__set_PRIMASK( primask );

	return	true;
}
