/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

#include	"SoftwareSerial.h"

SoftwareSerial	*SoftwareSerial::active	= nullptr;

namespace {

struct InterruptLock
{
	uint32_t	primask	= DisableGlobalIRQ();
	~InterruptLock()	{ EnableGlobalIRQ( primask ); }
};

//	Of the one that listens
volatile uint8_t	buffer[ _SS_MAX_RX_BUFF ];
volatile uint32_t	head;		// the next to come
volatile uint32_t	tail;		// the next to read
volatile bool		overflowed;

//	The byte that is coming in
volatile bool		receiving;
uint32_t			start;		// micros() at its start bit
uint32_t			bits;		// how many are known, with the start bit
uint32_t			data;		// them, the start bit first
bool				line;		// since the last change: true is a 1

constexpr uint32_t	FRAME	= 10;	// bits: start, 8 of data, stop

#if defined( FRDM_MCXN947 ) || defined( FRDM_MCXN236 )
constexpr IRQn_Type	USB_IRQ	= USB1_HS_IRQn;
#elif defined( FRDM_MCXA153 ) || defined( FRDM_MCXA156 ) || defined( FRDM_MCXC444 )
constexpr IRQn_Type	USB_IRQ	= USB0_IRQn;
#else
#error "SoftwareSerial.cpp: unsupported board"
#endif

//	The line has been as it is up to bit n
void fill( uint32_t n )
{
	for ( ; bits < n && bits < FRAME; bits++ )
		data	|= (uint32_t)line << bits;
}

void store( void )
{
	uint32_t	next	= ( head + 1 ) % _SS_MAX_RX_BUFF;

	fill( FRAME );
	receiving	= false;

	if ( next == tail )
	{
		overflowed	= true;
		return;
	}
	buffer[ head ]	= data >> 1;
	head			= next;
}

}	// namespace

SoftwareSerial::SoftwareSerial( int receivePin, int transmitPin, bool inverse_logic )
	: rx_pin( receivePin ), tx_pin( transmitPin ), inverse( inverse_logic ), baud( 0 ), bit_q4( 0 ),
	  rx_in( nullptr ), rx_mask( 0 ), tx_port( nullptr ), tx_mask( 0 )
{
}

SoftwareSerial::~SoftwareSerial()
{
	end();
}

void SoftwareSerial::begin( long speed )
{
	stopListening();
	baud	= speed > 0 ? speed : 9600;
	bit_q4	= 16000000u / baud;

	pinMode( rx_pin, inverse ? INPUT : INPUT_PULLUP );

	//	An input first, so that the line doesn't move before its level is set
	pinMode( tx_pin, inverse ? INPUT : INPUT_PULLUP );
	tx_mask	= digitalPinToBitMask( tx_pin );
	tx_port	= digitalPinToPort( tx_pin );
	digitalWrite( tx_pin, !inverse );
	pinMode( tx_pin, OUTPUT );
	digitalWrite( tx_pin, !inverse );

	//	Here, not above: the pins may be one, when it hears itself
	rx_mask	= digitalPinToBitMask( rx_pin );
	rx_in	= portInputRegister( digitalPinToPort( rx_pin ) );

	listen();
}

void SoftwareSerial::end( void )
{
	stopListening();
}

bool SoftwareSerial::listen( void )
{
	if ( active == this || !baud )
		return false;
	if ( active )
		active->stopListening();

	head		= 0;
	tail		= 0;
	overflowed	= false;
	receiving	= false;
	line		= true;
	active		= this;
	attachInterrupt( digitalPinToInterrupt( rx_pin ), on_change, CHANGE );
	return true;
}

bool SoftwareSerial::stopListening( void )
{
	if ( active != this )
		return false;
	detachInterrupt( digitalPinToInterrupt( rx_pin ) );
	active	= nullptr;
	return true;
}

bool SoftwareSerial::overflow( void )
{
	if ( active != this )
		return false;

	bool	was	= overflowed;

	overflowed	= false;
	return was;
}

void SoftwareSerial::on_change( void )
{
	if ( active )
		active->change( ( ( *active->rx_in & active->rx_mask ) != 0 ) != active->inverse );
}

void SoftwareSerial::change( bool one )
{
	uint32_t	now	= micros();

	if ( receiving )
	{
		//	Up to 10 bits here, or the product wouldn't fit at every speed
		uint32_t	n	= ( now - start ) < 11000000u / baud ? ( ( now - start ) * baud + 500000u ) / 1000000u : FRAME;

		//	A start bit where the stop bit should begin is the next byte's
		if ( n < FRAME - ( one ? 0u : 1u ) )
		{
			fill( n );

			//	The interrupt may come late, but never early. When this change
			//	is ahead of its time, it was the start's that was late
			uint32_t	early	= ( n * bit_q4 ) >> 4;

			if ( now - start < early )
				start	= now - early;
		}
		else
			store();
	}
	line	= one;

	if ( !receiving && !one )
	{
		receiving	= true;
		start		= now;
		bits		= 0;
		data		= 0;
	}
}

//	The last byte ends without a change, unless another one follows
void SoftwareSerial::settle( void )
{
	if ( receiving )
	{
		InterruptLock	lock;

		if ( receiving && micros() - start >= 9500000u / baud )
			store();
	}
}

int SoftwareSerial::available( void )
{
	if ( active != this )
		return 0;
	settle();
	return ( head + _SS_MAX_RX_BUFF - tail ) % _SS_MAX_RX_BUFF;
}

int SoftwareSerial::peek( void )
{
	return available() ? buffer[ tail ] : -1;
}

int SoftwareSerial::read( void )
{
	int	c	= peek();

	if ( c >= 0 )
		tail	= ( tail + 1 ) % _SS_MAX_RX_BUFF;
	return c;
}

//	Each edge has its own time from the start of the byte, so an interrupt that
//	delays one doesn't move the others. USB's takes longer than a bit, and
//	waits for the end of the byte, which the PC doesn't notice
size_t SoftwareSerial::write( uint8_t c )
{
	if ( !baud || !tx_port )
		return 0;

	uint32_t	frame	= ( c | 0x100u ) << 1;	// start, data, stop
	uint32_t	load	= SysTick->LOAD + 1u;	// cycles in a millisecond
	uint32_t	bit		= load * 1000u / baud;
	uint32_t	elapsed	= 0;
	uint32_t	due		= 0;
	bool		usb		= NVIC_GetEnableIRQ( USB_IRQ );

	if ( inverse )
		frame	= ~frame;

	//	Again where the interrupt came just then: TinyUSB turns it on in it
	while ( NVIC_GetEnableIRQ( USB_IRQ ) )
		NVIC_DisableIRQ( USB_IRQ );

	uint32_t	prev	= SysTick->VAL;

	for ( uint32_t i = 0; i < FRAME; i++ )
	{
		if ( frame & ( 1u << i ) )
			tx_port->PSOR	= tx_mask;
		else
			tx_port->PCOR	= tx_mask;

		due	+= bit;
		while ( elapsed < due )
		{
			uint32_t	now	= SysTick->VAL;

			elapsed	+= prev >= now ? prev - now : prev + load - now;
			prev	= now;
		}
	}
	if ( usb )
		NVIC_EnableIRQ( USB_IRQ );
	return 1;
}
