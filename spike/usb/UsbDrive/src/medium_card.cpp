/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/*
 *  The medium on FRDM-MCXA153, which has too little flash: an SD card on SPI.
 *
 *  The USB interrupt and the sketch only ask for a block. The card is talked
 *  to in the SysTick interrupt, the lowest priority, a little each
 *  millisecond: 128 bytes at a time, and a few bytes while the card is busy.
 *  So no tick is lost, and SerialUSB goes on. Blocks are read as a stream, so
 *  one after another needs no command each, until another is asked for, or
 *  none for 2ms. The next block is read meanwhile, and the PC has it at once.
 *
 *  Meanwhile the sketch must not use SPI itself: the card's chip select stays
 *  low from one tick to the next.
 */

#include	<Arduino.h>
#include	"drive.h"

#if defined( CPU_MCXA153VLH ) && !USBDRIVE_WORKER

#include	<SPI.h>
#include	"msc_config.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wvolatile"	// TinyUSB's, in osal_none.h
#include	"tusb.h"
#pragma GCC diagnostic pop

namespace drive
{
namespace
{
constexpr uint32_t	STEPS	= 650;	// us: no further step in the same tick after this. One takes up to 250us at 8MHz
constexpr uint32_t	PIECE	= 128;	// bytes moved in one step
constexpr uint32_t	POLLS	= 16;	// bytes read in one step, waiting for the card
constexpr uint32_t	READ_MS	= 200, WRITE_MS = 600;
constexpr uint32_t	STREAM_MS	= 2;	// with nothing asked for, the stream of blocks is stopped

enum Op { NOTHING, READ, WRITE };

struct Request
{
	volatile Op	op;
	uint32_t	block;
	uint8_t		*data;
	volatile bool	ok;
};

Request		from_usb, from_sketch;
//	The blocks after the last one read, for the PC to have at once. The USB
//	interrupt takes from the first, the ticker fills the one after the last
constexpr uint32_t	AHEAD	= 4;
Request		from_ahead;
uint8_t		ahead[ AHEAD ][ BLOCK ];
volatile uint32_t	ahead_first;	// its block
volatile uint32_t	ahead_head;	// where it is
volatile uint32_t	ahead_count;	// read so far

//	@return true with block read ahead, which is then copied and dropped. With the ticker held off
bool take_ahead( uint32_t block, uint8_t *data )
{
	if ( !ahead_count || block != ahead_first )
		return false;
	memcpy( data, ahead[ ahead_head ], BLOCK );
	ahead_head	= ( ahead_head + 1 ) % AHEAD;
	ahead_first	= ahead_first + 1;
	ahead_count	= ahead_count - 1;
	return true;
}

void drop_ahead( void )	{ ahead_count = 0; }
Request		*now;		// the one being done
volatile bool	usb_gone;	// the PC has been reset meanwhile: no answer to it

enum Phase { COMMAND, TOKEN, DATA, RESPONSE, BUSY };
Phase		phase;
uint32_t	step;		// bytes of the block done
uint32_t	since;		// ms

bool		streaming;	// blocks being read one after another, the card selected
uint32_t	next_block;	// of the stream
uint32_t	idle_since;	// ms, the stream's
bool		stopping;	// the stream, waiting for the card

uint8_t		cs_pin;
SPISettings	settings;
bool		block_address;	// SDHC and SDXC: blocks, not bytes
volatile bool	ready;		// to the ticker
mcxTicker	ticker;

//	MISO is read half a clock later: over 10MHz, it came a bit late for the
//	clock's own edge. CFGR1 is written with the LPSPI off
void sample_late( void )
{
	if ( LPSPI1->CFGR1 & LPSPI_CFGR1_SAMPLE_MASK )
		return;

	uint32_t	cr	= LPSPI1->CR;

	LPSPI1->CR	= cr & ~LPSPI_CR_MEN_MASK;
	LPSPI1->CFGR1	|= LPSPI_CFGR1_SAMPLE_MASK;
	LPSPI1->CR	= cr;
}

void begin_transaction( void )
{
	SPI.beginTransaction( settings );
	sample_late();
}

//	The data of a block, through the FIFO itself: the SDK's transfer takes
//	2.5us a byte, waiting on each. Up to 4 bytes in flight, a frame each
void fast_transfer( uint8_t *data, size_t n )
{
	constexpr uint32_t	FIFO	= 4;

	while ( LPSPI1->SR & LPSPI_SR_MBF_MASK )
		;
	LPSPI1->TCR	&= ~( LPSPI_TCR_CONT_MASK | LPSPI_TCR_CONTC_MASK | LPSPI_TCR_RXMSK_MASK | LPSPI_TCR_TXMSK_MASK );
	LPSPI1->CR	|= LPSPI_CR_RRF_MASK;	// nothing left from before

	size_t	sent	= 0, got = 0;

	while ( got < n )
	{
		if ( sent < n && sent - got < FIFO && ( LPSPI1->FSR & LPSPI_FSR_TXCOUNT_MASK ) < FIFO )
			LPSPI1->TDR	= data[ sent++ ];
		if ( LPSPI1->FSR & LPSPI_FSR_RXCOUNT_MASK )
			data[ got++ ]	= LPSPI1->RDR;
	}
}

void select( void )	{ digitalWrite( cs_pin, LOW ); }

void deselect( void )
{
	digitalWrite( cs_pin, HIGH );
	SPI.transfer( 0xFF );	// the card lets go of MISO after a clock
}

//	@return its R1, 0xFF with no answer
uint8_t command( uint8_t index, uint32_t argument )
{
	uint8_t	c[]	= { 0xFF, (uint8_t)( 0x40 | index ), (uint8_t)( argument >> 24 ), (uint8_t)( argument >> 16 ),
			    (uint8_t)( argument >> 8 ), (uint8_t)argument, (uint8_t)( index == 0 ? 0x95 : index == 8 ? 0x87 : 0xFF ) };
	SPI.transfer( c, sizeof( c ) );

	uint8_t	r	= 0xFF;
	for ( int i = 0; i < 10 && ( r & 0x80 ); i++ )
		r	= SPI.transfer( 0xFF );
	return r;
}

uint8_t app_command( uint8_t index, uint32_t argument )
{
	command( 55, 0 );
	return command( index, argument );
}

void stop_stream( void );
void complete( Request *r, bool ok );

void finish( bool ok )
{
	Request	*r	= now;

	if ( ok && r->op == READ )
	{
		streaming	= true;		// the card goes on to the next block
		next_block	= r->block + 1;
		idle_since	= millis();
	}
	else
	{
		if ( r->op == READ )
			stop_stream();	// broken off: the card is still in it
		deselect();
		SPI.endTransaction();
	}

	now	= nullptr;
	if ( r == &from_ahead )
	{
		InterruptLock	lock;	// the USB interrupt takes from it

		//	Not if it was dropped meanwhile, and begun again
		if ( ok && ahead_count < AHEAD && r->block == ahead_first + ahead_count && r->data == ahead[ ( ahead_head + ahead_count ) % AHEAD ] )
			ahead_count	= ahead_count + 1;
		else
			ahead_count	= 0;
		r->op	= NOTHING;
		return;
	}
	complete( r, ok );
}

void complete( Request *r, bool ok )
{
	if ( !ok )
		counts.errors++;
	r->ok	= ok;
	r->op	= NOTHING;

	if ( r == &from_usb && !usb_gone )
	{
		//	TinyUSB's queue of events, which the USB interrupt writes to as well
		InterruptLock	lock;

		tud_msc_async_io_done( ok ? BLOCK : TUD_MSC_RET_ERROR, true );
		NVIC_SetPendingIRQ( USB0_IRQn );	// where TinyUSB runs
	}
}

//	A step of stopping the stream: CMD12, then the card is busy for a while
void stop_step( void )
{
	if ( !stopping )
	{
		uint8_t	c[]	= { 0x4C, 0, 0, 0, 0, 0x61 };
		SPI.transfer( c, sizeof( c ) );
		SPI.transfer( 0xFF );	// a byte with no meaning, then R1

		uint8_t	r	= 0xFF;
		for ( int i = 0; i < 10 && ( r & 0x80 ); i++ )
			r	= SPI.transfer( 0xFF );
		stopping	= true;
		idle_since	= millis();
		return;
	}

	uint8_t	r	= 0;
	for ( uint32_t i = 0; i < POLLS && !r; i++ )
		r	= SPI.transfer( 0xFF );
	if ( r || millis() - idle_since > READ_MS )
	{
		deselect();
		SPI.endTransaction();
		stopping	= false;
		streaming	= false;
	}
}

//	All of it at once, after an error
void stop_stream( void )
{
	stopping	= false;
	stop_step();
	while ( stopping )
		stop_step();
	streaming	= false;
}

//	@return the first byte that isn't 0xFF, or 0xFF
uint8_t poll( void )
{
	uint8_t	r	= 0xFF;

	for ( uint32_t i = 0; i < POLLS && r == 0xFF; i++ )
		r	= SPI.transfer( 0xFF );
	return r;
}

void do_step( void )
{
	uint32_t	elapsed	= millis() - since;

	switch ( phase )
	{
	case COMMAND:
	{
		uint32_t	address	= block_address ? now->block : now->block * BLOCK;

		select();
		uint8_t	r1	= command( now->op == READ ? 18 : 24, address );	// a stream of blocks, or one
		if ( r1 )
		{
			finish( false );
			return;
		}
		if ( now->op == WRITE )
		{
			uint8_t	t[]	= { 0xFF, 0xFE };	// a gap, the start token
			SPI.transfer( t, sizeof( t ) );
		}
		step	= 0;
		since	= millis();
		phase	= now->op == READ ? TOKEN : DATA;
		return;
	}
	case TOKEN:
	{
		uint8_t	r	= poll();

		if ( r == 0xFE )
			phase	= DATA;
		else if ( r != 0xFF || elapsed > READ_MS )
			finish( false );
		return;
	}
	case DATA:
		if ( now->op == READ )
		{
			memset( now->data + step, 0xFF, PIECE );
			fast_transfer( now->data + step, PIECE );
		}
		else
		{
			uint8_t	piece[ PIECE ];	// SPI.transfer() writes over what it sends

			memcpy( piece, now->data + step, PIECE );
			fast_transfer( piece, PIECE );
		}
		step	+= PIECE;
		if ( step < BLOCK )
			return;

		{
			uint8_t	crc[ 2 ]	= { 0xFF, 0xFF };
			SPI.transfer( crc, sizeof( crc ) );
		}
		if ( now->op == READ )
		{
			finish( true );
			return;
		}
		since	= millis();
		phase	= RESPONSE;
		return;

	case RESPONSE:
	{
		uint8_t	r	= poll();

		if ( r == 0xFF )
		{
			if ( elapsed > READ_MS )
				finish( false );
			return;
		}
		if ( ( r & 0x1F ) != 0x05 )	// not accepted
		{
			finish( false );
			return;
		}
		counts.written	+= BLOCK;
		counts.pages++;
		since	= millis();
		phase	= BUSY;
		return;
	}
	case BUSY:
	{
		uint8_t	r	= 0;

		for ( uint32_t i = 0; i < POLLS && !r; i++ )
			r	= SPI.transfer( 0xFF );
		if ( r )
			finish( true );
		else if ( elapsed > WRITE_MS )
			finish( false );
		return;
	}
	}
}

void tick( void )
{
	if ( !ready )
		return;

	uint32_t	start	= micros();

	do
	{
		begin_transaction();	// each time: the sketch may have used SPI
		if ( !now )
		{
			Request	*r	= from_usb.op ? &from_usb : from_sketch.op ? &from_sketch : nullptr;

			if ( r && r->op == READ )
			{
				bool	taken;
				{
					InterruptLock	lock;
					taken	= take_ahead( r->block, r->data );
				}
				if ( taken )
				{
					complete( r, true );
					continue;
				}
			}
			if ( r )
				drop_ahead();	// something else is wanted

			if ( streaming )
			{
				if ( r && r->op == READ && r->block == next_block && !stopping )
				{
					now	= r;
					step	= 0;
					since	= millis();
					phase	= TOKEN;
				}
				else if ( !r && !stopping && ahead_count < AHEAD )
				{
					if ( !ahead_count )
					{
						ahead_first	= next_block;
						ahead_head	= 0;
					}
					from_ahead.block	= next_block;	// read on while USB sends the last ones
					from_ahead.data		= ahead[ ( ahead_head + ahead_count ) % AHEAD ];
					from_ahead.op		= READ;
					now	= &from_ahead;
					step	= 0;
					since	= millis();
					phase	= TOKEN;
				}
				else if ( r || stopping || millis() - idle_since >= STREAM_MS )
				{
					stop_step();
					continue;
				}
				else
					break;
			}
			else if ( r )
			{
				now	= r;
				phase	= COMMAND;
			}
			else
				break;
		}
		do_step();
	}
	while ( micros() - start < STEPS );

	uint32_t	time	= micros() - start;

	if ( counts.longest_us < time )
		counts.longest_us	= time;
}

//	From the sketch: waits for the ticker to do it
bool ask( Op op, uint32_t block, const uint8_t *data )
{
	if ( !ready || __get_PRIMASK() || __get_IPSR() )
		return false;

	from_sketch.block	= block;
	from_sketch.data	= (uint8_t *)data;	// not written to, for a write
	from_sketch.op		= op;
	while ( from_sketch.op )
		;
	return from_sketch.ok;
}

//	With the ticker kept off. @return the card's blocks, 0 with no card
uint32_t start_card( uint32_t hz )
{
	pinMode( cs_pin, OUTPUT );
	digitalWrite( cs_pin, HIGH );
	SPI.begin();
	SPI.beginTransaction( SPISettings( 400000, MSBFIRST, SPI_MODE0 ) );

	for ( int i = 0; i < 10; i++ )	// 80 clocks, not selected
		SPI.transfer( 0xFF );

	uint32_t	blocks	= 0;
	uint8_t		r	= 0xFF;

	select();
	for ( int i = 0; i < 10; i++ )
	{
		if ( ( r = command( 0, 0 ) ) == 0x01 )	// in SPI mode
			break;

		//	A reset broke off a stream of blocks, and the card goes on with it: to its end
		for ( int j = 0; j < 520; j++ )
			SPI.transfer( 0xFF );
	}
	if ( r != 0x01 )
		goto done;

	{
		bool	v2	= command( 8, 0x1AA ) == 0x01;	// 2.7 to 3.6V

		if ( v2 )
		{
			uint8_t	r7[ 4 ]	= { 0xFF, 0xFF, 0xFF, 0xFF };
			SPI.transfer( r7, 4 );
			if ( r7[ 3 ] != 0xAA )
				goto done;
		}

		uint32_t	t	= millis();

		while ( ( r = app_command( 41, v2 ? 0x40000000 : 0 ) ) == 0x01 && millis() - t < 1000 )
			;
		if ( r )
			goto done;

		block_address	= false;
		if ( v2 )
		{
			if ( command( 58, 0 ) )
				goto done;

			uint8_t	ocr[ 4 ]	= { 0xFF, 0xFF, 0xFF, 0xFF };
			SPI.transfer( ocr, 4 );
			block_address	= ocr[ 0 ] & 0x40;
		}
		if ( !block_address && command( 16, BLOCK ) )
			goto done;

		//	The card's size, from its CSD
		if ( command( 9, 0 ) )
			goto done;
		for ( t = millis(); ( r = SPI.transfer( 0xFF ) ) == 0xFF && millis() - t < READ_MS; )
			;
		if ( r != 0xFE )
			goto done;

		uint8_t	csd[ 18 ];
		memset( csd, 0xFF, sizeof( csd ) );
		SPI.transfer( csd, sizeof( csd ) );

		if ( csd[ 0 ] >> 6 == 1 )
			blocks	= ( ( ( csd[ 7 ] & 0x3F ) << 16 | csd[ 8 ] << 8 | csd[ 9 ] ) + 1 ) * 1024;
		else
		{
			uint32_t	length	= csd[ 5 ] & 0x0F;
			uint32_t	size	= ( csd[ 6 ] & 0x03 ) << 10 | csd[ 7 ] << 2 | csd[ 8 ] >> 6;
			uint32_t	mult	= ( csd[ 9 ] & 0x03 ) << 1 | csd[ 10 ] >> 7;

			blocks	= ( size + 1 ) << ( mult + 2 + length - 9 );
		}
	}

done:
	deselect();
	SPI.endTransaction();
	settings	= SPISettings( hz, MSBFIRST, SPI_MODE0 );
	return blocks;
}
}

void start( void )	{}

bool card( uint8_t cs, uint32_t hz )
{
	static bool	ticking	= false;

	if ( __get_PRIMASK() || __get_IPSR() )
		return false;
	while ( ready && ( now || from_usb.op || from_sketch.op || streaming ) )	// the PC doesn't have it
		;

	ready	= false;
	drop_ahead();
	cs_pin	= cs;
	blocks	= start_card( hz );
	ready	= blocks;

	if ( !ticking )
	{
		ticking	= true;
		ticker.attach_ms( 1, tick );
	}
	return blocks;
}

bool read( uint32_t block, uint8_t *data )		{ return ask( READ, block, data ); }
bool write( uint32_t block, const uint8_t *data )	{ return ask( WRITE, block, data ); }

bool wait_saved( void )
{
	if ( __get_PRIMASK() || __get_IPSR() )
		return false;

	while ( ready && !saved() )	// reads may go on: the PC may never stop
		;
	return true;
}

//	No write that isn't on the card yet
bool saved( void )
{
	Request	*r	= now;

	return !( r && r->op == WRITE ) && from_usb.op != WRITE && from_sketch.op != WRITE;
}
void save_soon( void )	{}

int32_t usb_read( uint32_t block, uint32_t offset, uint8_t *data, uint32_t length )
{
	if ( !ready || offset % BLOCK || length != BLOCK || from_usb.op )
		return TUD_MSC_RET_ERROR;

	//	Read ahead already: the ticker is held off by this interrupt
	if ( take_ahead( block + offset / BLOCK, data ) )
	{
		return BLOCK;
	}

	usb_gone	= false;
	from_usb.block	= block + offset / BLOCK;
	from_usb.data	= data;
	from_usb.op	= READ;
	return TUD_MSC_RET_ASYNC;
}

int32_t usb_write( uint32_t block, uint32_t offset, uint8_t *data, uint32_t length )
{
	if ( !ready || offset % BLOCK || length != BLOCK || from_usb.op )
		return TUD_MSC_RET_ERROR;

	usb_gone	= false;
	drop_ahead();
	from_usb.block	= block + offset / BLOCK;
	from_usb.data	= data;
	from_usb.op	= WRITE;
	return TUD_MSC_RET_ASYNC;
}

void usb_reset( void )
{
	InterruptLock	lock;

	usb_gone	= true;
	if ( now != &from_usb )
		from_usb.op	= NOTHING;
}
}

#endif	// CPU_MCXA153VLH
