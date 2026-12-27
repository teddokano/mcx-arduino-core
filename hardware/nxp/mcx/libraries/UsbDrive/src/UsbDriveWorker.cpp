/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/*
 *  The media are called in PendSV, the lowest priority, waiting as they go, a
 *  block at a time. SysTick is moved one up, so millis() goes on meanwhile, and
 *  USB is above both.
 *
 *  The USB interrupt and the sketch only ask, and set PendSV pending. SysTick
 *  sets it too each millisecond while there is anything to go on with.
 */

#include	<mcxTicker.h>
#include	"UsbDriveWorker.h"
#include	"msc_config.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wvolatile"	// TinyUSB's, in osal_none.h
#include	"tusb.h"
#pragma GCC diagnostic pop

#if TUD_OPT_HIGH_SPEED
#define	USB_IRQ	USB1_HS_IRQn
#else
#define	USB_IRQ	USB0_IRQn
#endif

namespace drive
{
Stats	counts;

namespace
{
constexpr uint32_t	SYNC_MS		= 300;	// with no write
constexpr uint32_t	IDLE_MS		= 2;	// with nothing asked for
constexpr uint32_t	AGAIN_MS	= 1000;	// no longer

//	The sketch stands still while PendSV runs. After BUDGET us no further block is
//	begun, and none for REST us: in fact until the next SysTick, or the PC asks.
//	Not so while the sketch itself waits for a block. A shorter BUDGET reads too
//	slowly: macOS gives a FAT volume 20s to mount, and reads the whole FAT in it
//	(7.6MB on a 62GB card)
constexpr uint32_t	BUDGET	= 2000;
constexpr uint32_t	REST	= 100;

constexpr uint32_t	PRIORITY	= ( 1u << __NVIC_PRIO_BITS ) - 1;	// the lowest

enum Op { NOTHING, READ, WRITE };

struct Request
{
	volatile Op	op;
	uint8_t		lun;
	uint32_t	block;
	uint8_t		*data;
	uint32_t	count;		// blocks
	uint32_t	done;
	volatile bool	ok;
};

struct Slot
{
	UsbDriveMedium	*medium;
	uint32_t	blocks;
	volatile bool	dirty;		// written, and sync() not done since
	volatile bool	sync_now;
	volatile bool	lost;		// the last sync() failed
	volatile bool	unreported;	// one has, since the last save()
	volatile uint32_t	pc_writes;
	uint32_t	last_write;	// ms
	uint32_t	last_use;	// ms
	bool		active;		// used since idle()
	Request		*again;		// it has said AGAIN to this
	bool		sync_again;	// or to sync()
	uint32_t	again_since;	// ms
	uint32_t	asked;		// the run it last said AGAIN in
	uint32_t	errors;
};

Slot		slots[ UsbDriveVolume::MAX ];
uint8_t		count;

Request		from_usb, from_sketch;
volatile bool	usb_gone;	// the PC has been reset meanwhile: no answer to it
Request * volatile	current;	// what PendSV is in a block of
volatile uint8_t	held;
volatile uint8_t	flash_busy;	// the sketch is in a flash command, EEPROM's
bool		sketch_next;	// they take turns
uint8_t		last_lun;
bool		resting;	// after a long run, the sketch's time
uint32_t	rest_until;	// us
uint32_t	run_end;	// us
uint32_t	in_a_row;	// us, of the runs with less than REST between them
uint32_t	run;
mcxTicker	ticker;

//	The blocks after the last one read, once two have been read in a row. The USB
//	interrupt takes from the first, PendSV fills the one after the last
constexpr uint32_t	AHEAD	= 4;
uint8_t			ahead[ AHEAD ][ BLOCK ];
volatile uint32_t	ahead_first;	// its block
volatile uint32_t	ahead_head;	// where it is
volatile uint32_t	ahead_count;	// read so far
volatile bool		ahead_on;	// go on reading
volatile uint8_t	ahead_lun;
uint32_t		row_next;	// the block after the last one read
uint8_t			row_lun;

//	@return true with block read ahead, which is then copied and dropped
bool take_ahead( uint8_t lun, uint32_t block, uint8_t *data )
{
	InterruptLock	lock;

	if ( !ahead_count || lun != ahead_lun || block != ahead_first )
		return false;
	memcpy( data, ahead[ ahead_head ], BLOCK );
	ahead_head	= ( ahead_head + 1 ) % AHEAD;
	ahead_first	= ahead_first + 1;
	ahead_count	= ahead_count - 1;
	row_lun		= lun;
	row_next	= block + 1;
	return true;
}

void drop_ahead( void )
{
	InterruptLock	lock;

	ahead_on	= false;
	ahead_count	= 0;
}

void failed( Slot &s )	{ s.errors++; counts.errors++; }

void rest_medium( Slot &s )
{
	if ( s.active )
	{
		s.active	= false;
		s.medium->idle();
	}
}

//	Before anything of a medium is called
void turn_to( uint8_t lun )
{
	if ( lun != last_lun && !slots[ last_lun ].again && !slots[ last_lun ].sync_again )
		rest_medium( slots[ last_lun ] );
	last_lun		= lun;
	slots[ lun ].active	= true;
}

void complete( Request *r, bool ok )
{
	r->ok	= ok;

	if ( r != &from_usb )
	{
		r->op	= NOTHING;
		return;
	}

	InterruptLock	lock;

	r->op	= NOTHING;
	if ( !usb_gone )
	{
		tud_msc_async_io_done( ok ? (int32_t)( r->count * BLOCK ) : (int32_t)TUD_MSC_RET_ERROR, true );
		NVIC_SetPendingIRQ( USB_IRQ );	// where TinyUSB runs
	}
}

//	@return true when it was AGAIN, and there is still time for it
bool said_again( Slot &s, int answer, bool before )
{
	if ( answer != UsbDriveMedium::AGAIN )
		return false;
	if ( !before )
		s.again_since	= millis();
	s.asked	= run;
	return millis() - s.again_since < AGAIN_MS;
}

//	One block of a request
void serve( Request *r )
{
	Slot		&s	= slots[ r->lun ];
	uint32_t	block	= r->block + r->done;
	uint8_t		*data	= r->data + r->done * BLOCK;
	bool		read	= r->op == READ;
	int		answer	= true;

	{
		InterruptLock	lock;

		if ( !r->op )		// dropped by usb_reset()
			return;
		current	= r;
	}

	if ( !read || !take_ahead( r->lun, block, data ) )
	{
		if ( !s.again )
			drop_ahead();
		turn_to( r->lun );
		answer		= read ? s.medium->read( block, data ) : s.medium->write( block, data );
		s.last_use	= millis();

		if ( said_again( s, answer, s.again ) )
		{
			InterruptLock	lock;

			current	= nullptr;
			if ( r == &from_usb && usb_gone )
				r->op	= NOTHING;
			s.again	= r->op ? r : nullptr;
			return;
		}
		s.again	= nullptr;

		//	Only now: FatFs may have read the old block a moment ago
		if ( !read && r == &from_usb )
			s.pc_writes	= s.pc_writes + 1;

		if ( read && answer == true )
		{
			InterruptLock	lock;

			if ( row_lun == r->lun && row_next == block )
			{
				ahead_lun	= r->lun;
				ahead_first	= block + 1;
				ahead_head	= 0;
				ahead_on	= true;
			}
			row_lun		= r->lun;
			row_next	= block + 1;
		}
	}

	bool	ok	= answer == true;

	if ( !ok )
		failed( s );
	else if ( !read )
	{
		s.last_write	= millis();
		s.dirty		= true;
		counts.written	+= BLOCK;
	}

	{
		InterruptLock	lock;

		current	= nullptr;
		if ( r == &from_usb && usb_gone )
		{
			r->op	= NOTHING;
			return;
		}
		if ( !ok || ++r->done == r->count )
			complete( r, ok );
	}
}

//	@return true with one more block there
bool read_ahead( void )
{
	uint32_t	block;
	uint8_t		*data;
	uint8_t		lun;
	{
		InterruptLock	lock;

		if ( !ahead_on || ahead_count >= AHEAD )
			return false;
		lun	= ahead_lun;
		block	= ahead_first + ahead_count;
		data	= ahead[ ( ahead_head + ahead_count ) % AHEAD ];
	}

	Slot	&s	= slots[ lun ];

	if ( block >= s.blocks || s.again || s.sync_again )
		return false;

	turn_to( lun );

	int	answer	= s.medium->read( block, data );

	s.last_use	= millis();
	if ( answer != true )		// also AGAIN: when it is asked for, it is read
	{
		drop_ahead();
		return false;
	}

	InterruptLock	lock;		// the USB interrupt takes from it

	ahead_count	= ahead_count + 1;
	return true;
}

//	@return true while there is more to do for this medium
bool look_after( Slot &s, uint8_t lun )
{
	if ( s.again || ( s.sync_again && s.asked == run ) )
		return false;

	if ( s.sync_again || ( s.dirty && ( s.sync_now || millis() - s.last_write >= SYNC_MS ) ) )
	{
		turn_to( lun );

		int	answer	= s.medium->sync();

		s.last_use	= millis();
		s.sync_again	= said_again( s, answer, s.sync_again );
		if ( s.sync_again )
			return false;
		s.lost	= answer != true;
		if ( s.lost )
		{
			s.unreported	= true;
			failed( s );
		}
		s.sync_now	= false;
		s.dirty		= false;
		return true;
	}
	if ( !s.dirty )
		s.sync_now	= false;
	if ( s.active && millis() - s.last_use >= IDLE_MS )
		rest_medium( s );
	return false;
}

bool can( Request &r )
{
	if ( !r.op )
		return false;

	Slot	&s	= slots[ r.lun ];

	return !s.sync_again && ( !s.again || ( s.again == &r && s.asked != run ) );
}

void work( void )
{
	if ( held || flash_busy || ( resting && !from_sketch.op && (int32_t)( micros() - rest_until ) < 0 ) )
		return;
	resting	= false;
	run++;

	uint32_t	start	= micros();
	bool		more	= true, first = true;

	//	A run which ends early, with AGAIN, may be followed by the next at once
	if ( start - run_end >= REST )
		in_a_row	= 0;

	while ( more )
	{
		//	Always once: the sketch, waiting, starts the next run at once, and what
		//	it waits for may be another request that has said AGAIN, or sync()
		if ( !first && in_a_row + ( micros() - start ) >= BUDGET && !can( from_sketch ) )
			break;
		first	= false;

		more	= false;
		for ( uint8_t i = 0; i < count; i++ )
			more	|= slots[ i ].sync_again && look_after( slots[ i ], i );

		bool	usb	= can( from_usb ), sketch = can( from_sketch );

		if ( usb || sketch )
		{
			Request	*r	= usb && !( sketch && sketch_next ) ? &from_usb : &from_sketch;

			sketch_next	= r == &from_usb;
			serve( r );
			more	= true;
			continue;
		}
		if ( read_ahead() )
		{
			more	= true;
			continue;
		}
		for ( uint8_t i = 0; i < count; i++ )
			more	|= look_after( slots[ i ], i );
	}

	uint32_t	time	= micros() - start;

	run_end		= start + time;
	in_a_row	+= time;

	//	After AGAIN the sketch goes on until the next SysTick, also when one came meanwhile
	bool	waiting	= false;

	for ( uint8_t i = 0; i < count; i++ )
		waiting	|= slots[ i ].again || slots[ i ].sync_again;
	if ( in_a_row >= BUDGET || waiting )
	{
		resting		= true;
		rest_until	= run_end + REST;
	}
	if ( counts.longest_us < time )
		counts.longest_us	= time;
}

void wake( void )	{ SCB->ICSR = SCB_ICSR_PENDSVSET_Msk; }

void tick( void )
{
	bool	any	= from_usb.op || from_sketch.op || ( ahead_on && ahead_count < AHEAD );

	for ( uint8_t i = 0; i < count; i++ )
		any	|= slots[ i ].active || slots[ i ].dirty;
	if ( any )
		wake();
}

bool in_interrupt( void )	{ return __get_PRIMASK() || __get_IPSR(); }

bool ask( Op op, uint8_t lun, uint32_t block, const uint8_t *data )
{
	if ( held || in_interrupt() || block >= blocks( lun ) )
		return false;

	from_sketch.lun		= lun;
	from_sketch.block	= block;
	from_sketch.data	= (uint8_t *)data;
	from_sketch.count	= 1;
	from_sketch.done	= 0;
	from_sketch.op		= op;
	wake();
	while ( from_sketch.op )
		wake();		// after AGAIN: nothing else to do meanwhile
	return from_sketch.ok;
}

int32_t usb_ask( Op op, uint8_t lun, uint32_t block, uint8_t *data, uint32_t length )
{
	if ( from_usb.op || !length || length % BLOCK )
		return TUD_MSC_RET_ERROR;

	usb_gone	= false;
	from_usb.lun	= lun;
	from_usb.block	= block;
	from_usb.data	= data;
	from_usb.count	= length / BLOCK;
	from_usb.done	= 0;
	from_usb.op	= op;
	wake();
	return TUD_MSC_RET_ASYNC;
}
}

extern "C" void PendSV_Handler( void )	{ work(); }

//	EEPROM calls these around its flash commands. For every drive, also one that
//	isn't in the flash: they are short
extern "C" void mcx_flash_busy( void )
{
	InterruptLock	lock;

	flash_busy	= flash_busy + 1;
}

extern "C" void mcx_flash_free( void )
{
	InterruptLock	lock;

	flash_busy	= flash_busy - 1;
	if ( !flash_busy )
		wake();
}

void start( void )
{
	NVIC_SetPriority( PendSV_IRQn, PRIORITY );
	NVIC_SetPriority( SysTick_IRQn, PRIORITY - 1 );	// above PendSV, still below USB
	ticker.attach_ms( 1, tick );
}

uint8_t add( UsbDriveMedium &medium )
{
	if ( count == UsbDriveVolume::MAX )
		return 0xFF;
	slots[ count ].medium	= &medium;
	return count++;
}

uint32_t errors( uint8_t lun )		{ return lun < count ? slots[ lun ].errors : 0; }
uint8_t drives( void )			{ return count; }
UsbDriveMedium &medium( uint8_t lun )	{ return *slots[ lun ].medium; }
uint32_t blocks( uint8_t lun )		{ return lun < count ? slots[ lun ].blocks : 0; }

bool open( uint8_t lun )
{
	if ( lun >= count || !hold() )
		return false;

	Slot	&s	= slots[ lun ];

	drop_ahead();
	s.blocks	= 0;
	s.dirty		= false;
	s.lost		= false;
	s.unreported	= false;
	s.again		= nullptr;
	s.sync_again	= false;
	s.blocks	= s.medium->begin();
	release();
	return s.blocks;
}

bool read( uint8_t lun, uint32_t block, uint8_t *data )		{ return ask( READ, lun, block, data ); }
bool write( uint8_t lun, uint32_t block, const uint8_t *data )	{ return ask( WRITE, lun, block, data ); }

static bool pending( uint8_t lun )
{
	InterruptLock	lock;

	return slots[ lun ].dirty || ( from_usb.op == WRITE && from_usb.lun == lun );
}

bool settle( uint8_t lun )
{
	if ( held || in_interrupt() || lun >= count )
		return false;

	while ( pending( lun ) )
	{
		slots[ lun ].sync_now	= true;
		wake();
	}
	return true;
}

bool save( uint8_t lun )
{
	if ( !settle( lun ) )
		return false;

	bool	ok	= !slots[ lun ].unreported;

	slots[ lun ].unreported	= false;
	return ok;
}

bool saved( uint8_t lun )		{ return lun >= count || ( !pending( lun ) && !slots[ lun ].lost ); }
uint32_t pc_writes( uint8_t lun )	{ return lun < count ? slots[ lun ].pc_writes : 0; }

void save_soon( uint8_t lun )
{
	if ( lun < count )
		slots[ lun ].sync_now	= true;
}

//	The sketch runs, so PendSV doesn't, and won't from here on
bool hold( void )
{
	if ( in_interrupt() )
		return false;

	held	= held + 1;
	for ( uint8_t i = 0; i < count; i++ )
		if ( !slots[ i ].again && !slots[ i ].sync_again )	// else it has left the bus
			rest_medium( slots[ i ] );
	return true;
}

void release( void )
{
	if ( held )
		held	= held - 1;
	wake();
}

int32_t usb_read( uint8_t lun, uint32_t block, uint8_t *data, uint32_t length )
{
	uint32_t	n	= 0;

	//	Read ahead already: PendSV is held off by this interrupt, or between blocks
	while ( n < length && take_ahead( lun, block, data + n ) )
	{
		block++;
		n	+= BLOCK;
	}
	if ( n )
	{
		wake();		// for the next
		return n;
	}
	return usb_ask( READ, lun, block, data, length );
}

int32_t usb_write( uint8_t lun, uint32_t block, const uint8_t *data, uint32_t length )
{
	return usb_ask( WRITE, lun, block, (uint8_t *)data, length );
}

void usb_reset( void )
{
	InterruptLock	lock;

	usb_gone	= true;
	if ( current == &from_usb )	// dropped when the block is done
		return;
	from_usb.op	= NOTHING;
	for ( uint8_t i = 0; i < count; i++ )
		if ( slots[ i ].again == &from_usb )
			slots[ i ].again	= nullptr;
}
}
