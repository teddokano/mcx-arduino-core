/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/*
 *  Trial of the other way to do medium_card.cpp: the card is talked to in
 *  PendSV, the lowest priority, waiting as it goes, a block at a time, as a
 *  medium of anyone's would be written. SysTick is moved one up, so millis()
 *  goes on meanwhile, and USB is above both.
 *
 *  The USB interrupt and the sketch only ask for a block, and PendSV is set
 *  pending. SysTick sets it too each millisecond, for the stream of blocks to
 *  be read on ahead, or stopped after 2ms with nothing asked.
 *
 *  Meanwhile the sketch must not use SPI itself.
 */

#include	<Arduino.h>
#include	"drive.h"

#if defined( CPU_MCXA153VLH ) && USBDRIVE_WORKER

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
constexpr uint32_t	READ_MS	= 200, WRITE_MS = 600;
constexpr uint32_t	STREAM_MS	= 2;	// with nothing asked for, the stream of blocks is stopped

//	The sketch stands still while PendSV runs. After BUDGET us no further block is
//	begun, and none for REST us: in fact until the next SysTick, or the PC asks.
//	A shorter BUDGET reads too slowly: macOS gives a FAT volume 20s to mount, and
//	reads the whole FAT in it (7.6MB on a 62GB card)
constexpr uint32_t	BUDGET	= 2000;
constexpr uint32_t	REST	= 100;

constexpr uint32_t	PRIORITY	= ( 1u << __NVIC_PRIO_BITS ) - 1;	// the lowest

enum Op { NOTHING, READ, WRITE };

struct Request
{
	volatile Op	op;
	uint32_t	block;
	uint8_t		*data;
	volatile bool	ok;
};

Request		from_usb, from_sketch;
volatile bool	usb_gone;	// the PC has been reset meanwhile: no answer to it
volatile bool	working;	// PendSV is in a block

//	The blocks after the last one read, for the PC to have at once. The USB
//	interrupt takes from the first, PendSV fills the one after the last
constexpr uint32_t	AHEAD	= 4;
uint8_t		ahead[ AHEAD ][ BLOCK ];
volatile uint32_t	ahead_first;	// its block
volatile uint32_t	ahead_head;	// where it is
volatile uint32_t	ahead_count;	// read so far

//	@return true with block read ahead, which is then copied and dropped. Under a lock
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

volatile bool	card_busy;	// writing a block it has taken: the sketch may go on meanwhile
uint32_t	busy_since;	// ms
bool		resting;	// after a long run, the sketch's time
uint32_t	rest_until;	// us
bool		streaming;	// blocks being read one after another, the card selected
uint32_t	next_block;	// of the stream
uint32_t	idle_since;	// ms, the stream's

uint8_t		cs_pin;
SPISettings	settings;
bool		block_address;	// SDHC and SDXC: blocks, not bytes
volatile bool	ready;
mcxTicker	ticker;

void sample_late( void )
{
	if ( LPSPI1->CFGR1 & LPSPI_CFGR1_SAMPLE_MASK )
		return;

	uint32_t	cr	= LPSPI1->CR;

	LPSPI1->CR	= cr & ~LPSPI_CR_MEN_MASK;
	LPSPI1->CFGR1	|= LPSPI_CFGR1_SAMPLE_MASK;
	LPSPI1->CR	= cr;
}

void fast_transfer( uint8_t *data, size_t n )
{
	constexpr uint32_t	FIFO	= 4;

	while ( LPSPI1->SR & LPSPI_SR_MBF_MASK )
		;
	LPSPI1->TCR	&= ~( LPSPI_TCR_CONT_MASK | LPSPI_TCR_CONTC_MASK | LPSPI_TCR_RXMSK_MASK | LPSPI_TCR_TXMSK_MASK );
	LPSPI1->CR	|= LPSPI_CR_RRF_MASK;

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
	SPI.transfer( 0xFF );
}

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

/*
 *  The blocking part: what anyone's medium would be. millis() goes on in it
 */

void release( void )
{
	deselect();
	SPI.endTransaction();
}

void stop_stream( void )
{
	if ( !streaming )
		return;

	uint8_t	c[]	= { 0x4C, 0, 0, 0, 0, 0x61 };
	SPI.transfer( c, sizeof( c ) );
	SPI.transfer( 0xFF );	// a byte with no meaning, then R1

	uint8_t	r	= 0xFF;
	for ( int i = 0; i < 10 && ( r & 0x80 ); i++ )
		r	= SPI.transfer( 0xFF );
	for ( uint32_t t = millis(); !SPI.transfer( 0xFF ) && millis() - t < READ_MS; )	// busy
		;
	release();
	streaming	= false;
}

bool read_block( uint32_t block, uint8_t *data )
{
	if ( streaming && block != next_block )
		stop_stream();
	if ( !streaming )
	{
		select();
		if ( command( 18, block_address ? block : block * BLOCK ) )	// a stream of blocks
		{
			release();
			return false;
		}
		streaming	= true;
		next_block	= block;
	}

	uint8_t	r	= 0xFF;

	for ( uint32_t t = millis(); ( r = SPI.transfer( 0xFF ) ) == 0xFF && millis() - t < READ_MS; )
		;
	if ( r != 0xFE )
	{
		stop_stream();
		return false;
	}
	memset( data, 0xFF, BLOCK );
	fast_transfer( data, BLOCK );

	uint8_t	crc[ 2 ]	= { 0xFF, 0xFF };
	SPI.transfer( crc, sizeof( crc ) );

	next_block	= block + 1;
	idle_since	= millis();
	return true;
}

bool write_block( uint32_t block, const uint8_t *data )
{
	static uint8_t	copy[ BLOCK ];	// SPI.transfer() writes over what it sends

	stop_stream();
	select();

	bool	ok	= false;

	if ( !command( 24, block_address ? block : block * BLOCK ) )
	{
		uint8_t	t[]	= { 0xFF, 0xFE };	// a gap, the start token
		SPI.transfer( t, sizeof( t ) );
		memcpy( copy, data, BLOCK );
		fast_transfer( copy, BLOCK );

		uint8_t	crc[ 2 ]	= { 0xFF, 0xFF };
		SPI.transfer( crc, sizeof( crc ) );

		uint8_t		r	= 0xFF;
		uint32_t	t0	= millis();

		while ( ( r = SPI.transfer( 0xFF ) ) == 0xFF && millis() - t0 < READ_MS )
			;
		if ( ( r & 0x1F ) == 0x05 )	// accepted: busy writing it, which is waited for before anything else
		{
			ok		= true;
			card_busy	= true;
			busy_since	= millis();
			counts.written	+= BLOCK;
		}
	}
	release();
	return ok;
}

//	@return true while the card is still writing a block. A few bytes looked at, not waited
bool still_busy( void )
{
	if ( !card_busy )
		return false;

	select();
	SPI.transfer( 0xFF );	// before the card drives MISO again: not its answer

	uint8_t	r	= 0;

	for ( int i = 0; i < 16 && !r; i++ )
		r	= SPI.transfer( 0xFF );
	release();
	if ( !r && millis() - busy_since < WRITE_MS )
		return true;
	if ( !r )
		counts.errors++;	// never done
	card_busy	= false;
	return false;
}

/*
 *  Around it: who asked, and the answer
 */

void complete( Request *r, bool ok )
{
	if ( !ok )
		counts.errors++;
	r->ok	= ok;
	r->op	= NOTHING;

	if ( r == &from_usb && !usb_gone )
	{
		InterruptLock	lock;

		tud_msc_async_io_done( ok ? BLOCK : TUD_MSC_RET_ERROR, true );
		NVIC_SetPendingIRQ( USB0_IRQn );
	}
}

void work( void )
{
	if ( !ready || ( resting && (int32_t)( micros() - rest_until ) < 0 ) )
		return;
	resting	= false;

	uint32_t	start	= micros();

	working	= true;
	SPI.beginTransaction( settings );	// each time: the sketch may have used SPI
	sample_late();

	for ( ;; )
	{
		if ( micros() - start >= BUDGET )
			break;
		if ( still_busy() )	// again in the next millisecond
			break;

		Request	*r	= from_usb.op ? &from_usb : from_sketch.op ? &from_sketch : nullptr;

		if ( r )
		{
			if ( r->op == READ )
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
			drop_ahead();
			complete( r, r->op == READ ? read_block( r->block, r->data ) : write_block( r->block, r->data ) );
			continue;
		}
		if ( streaming && ahead_count < AHEAD )
		{
			uint32_t	block;
			uint8_t		*data;
			{
				InterruptLock	lock;

				if ( !ahead_count )
				{
					ahead_first	= next_block;
					ahead_head	= 0;
				}
				block	= ahead_first + ahead_count;
				data	= ahead[ ( ahead_head + ahead_count ) % AHEAD ];
			}
			if ( block != next_block )	// taken and dropped meanwhile
			{
				drop_ahead();
				continue;
			}

			bool	ok	= read_block( block, data );

			InterruptLock	lock;	// the USB interrupt takes from it

			if ( ok && ahead_count < AHEAD && block == ahead_first + ahead_count && data == ahead[ ( ahead_head + ahead_count ) % AHEAD ] )
				ahead_count	= ahead_count + 1;
			else
				ahead_count	= 0;
			continue;
		}
		if ( streaming && millis() - idle_since >= STREAM_MS )
			stop_stream();
		break;
	}
	working	= false;

	uint32_t	time	= micros() - start;

	if ( time >= BUDGET )
	{
		resting		= true;
		rest_until	= micros() + REST;
	}

	if ( counts.longest_us < time )
		counts.longest_us	= time;
}

void wake( void )	{ SCB->ICSR = SCB_ICSR_PENDSVSET_Msk; }

void tick( void )
{
	if ( ready && ( streaming || card_busy || from_usb.op || from_sketch.op ) )
		wake();
}

bool ask( Op op, uint32_t block, const uint8_t *data )
{
	if ( !ready || __get_PRIMASK() || __get_IPSR() )
		return false;

	from_sketch.block	= block;
	from_sketch.data	= (uint8_t *)data;
	from_sketch.op		= op;
	wake();
	while ( from_sketch.op )
		;
	return from_sketch.ok;
}

//	With PendSV kept off. @return the card's blocks, 0 with no card
uint32_t start_card( uint32_t hz )
{
	pinMode( cs_pin, OUTPUT );
	digitalWrite( cs_pin, HIGH );
	SPI.begin();
	SPI.beginTransaction( SPISettings( 400000, MSBFIRST, SPI_MODE0 ) );

	for ( int i = 0; i < 10; i++ )
		SPI.transfer( 0xFF );

	uint32_t	blocks	= 0;
	uint8_t		r	= 0xFF;

	select();
	for ( int i = 0; i < 10; i++ )
	{
		if ( ( r = command( 0, 0 ) ) == 0x01 )
			break;

		//	A reset broke off a stream of blocks, and the card goes on with it: to its end
		for ( int j = 0; j < 520; j++ )
			SPI.transfer( 0xFF );
	}
	if ( r != 0x01 )
		goto done;

	{
		bool	v2	= command( 8, 0x1AA ) == 0x01;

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

extern "C" void PendSV_Handler( void )	{ work(); }

void start( void )
{
	NVIC_SetPriority( PendSV_IRQn, PRIORITY );
	NVIC_SetPriority( SysTick_IRQn, PRIORITY - 1 );	// above PendSV, still below USB
}

bool card( uint8_t cs, uint32_t hz )
{
	static bool	ticking	= false;

	if ( __get_PRIMASK() || __get_IPSR() )
		return false;
	while ( ready && ( working || card_busy || from_usb.op || from_sketch.op || streaming ) )	// the PC doesn't have it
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

	while ( ready && !saved() )
		;
	return true;
}

//	No write that isn't on the card yet. A write being done is still in from_usb or from_sketch
bool saved( void )	{ return !card_busy && from_usb.op != WRITE && from_sketch.op != WRITE; }
void save_soon( void )	{}

int32_t usb_read( uint32_t block, uint32_t offset, uint8_t *data, uint32_t length )
{
	if ( !ready || offset % BLOCK || length != BLOCK || from_usb.op )
		return TUD_MSC_RET_ERROR;

	//	Read ahead already: PendSV is held off by this interrupt, or between blocks
	{
		InterruptLock	lock;

		if ( take_ahead( block + offset / BLOCK, data ) )
			return BLOCK;
	}

	usb_gone	= false;
	from_usb.block	= block + offset / BLOCK;
	from_usb.data	= data;
	from_usb.op	= READ;
	wake();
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
	wake();
	return TUD_MSC_RET_ASYNC;
}

void usb_reset( void )
{
	InterruptLock	lock;

	usb_gone	= true;
	if ( !working )
		from_usb.op	= NOTHING;
}
}

#endif	// CPU_MCXA153VLH && USBDRIVE_WORKER
