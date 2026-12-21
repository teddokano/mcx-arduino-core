/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/*
 *  The medium on every board but FRDM-MCXA153: part of the MCU's flash.
 *
 *  The PC writes 512-byte blocks, and the flash is erased 8KB at a time (1KB
 *  on FRDM-MCXC444). So one erase unit is kept in RAM, and goes to the flash
 *  when the PC moves on to another, or has written nothing for a while.
 *
 *  The USB interrupt only copies. Erasing and programming are done in the
 *  SysTick interrupt, the lowest priority, a step or two each millisecond:
 *  no tick is lost, and SerialUSB goes on. On FRDM-MCXC444 everything waits
 *  for an erase, 6ms, and the ticks lost are made up for.
 */

#include	<Arduino.h>

#if !defined( CPU_MCXA153VLH )

#include	"msc_config.h"
#include	"drive.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wvolatile"	// TinyUSB's, in osal_none.h
#include	"tusb.h"
#pragma GCC diagnostic pop

#if defined( CPU_MCXA156VLL )
#include	"fsl_romapi.h"
#else
#include	"fsl_flash.h"
#endif

namespace drive
{
namespace
{
constexpr uint32_t	IDLE	= 300;	// ms with no write, and what is in RAM is saved
constexpr uint32_t	STEPS	= 450;	// us: no further step in the same tick after this
#if !defined( CPU_MCXC444VLH )
constexpr uint32_t	PAGE	= 128;
#endif
#if defined( CPU_MCXN947VDF )
constexpr uint32_t	START	= 0x100000, END = 0x1F0000, UNIT = 8192;	// the second bank, up to EEPROM
#elif defined( CPU_MCXN236VDF )
constexpr uint32_t	START	= 0x80000, END = 0xF0000, UNIT = 8192;
#elif defined( CPU_MCXA156VLL )
constexpr uint32_t	START	= 0x80000, END = 0xFC000, UNIT = 8192;
#elif defined( CPU_MCXC444VLH )
constexpr uint32_t	START	= 0x20000, END = 0x3E000, UNIT = 1024;
constexpr uint32_t	PAGE	= 32;	// 60us for 4 bytes
#else
#error "UsbDrive: this board is not supported"
#endif

#if TUD_OPT_HIGH_SPEED
#define	USB_IRQ	USB1_HS_IRQn
#else
#define	USB_IRQ	USB0_IRQn
#endif

constexpr uint32_t	BLOCKS	= ( END - START ) / BLOCK;
constexpr uint32_t	NONE	= ~0u;

flash_config_t	flash;

alignas( 4 ) uint8_t	unit[ UNIT ];	// what the PC sees of unit_at
uint32_t		unit_at	= NONE;	// its offset in the drive
volatile bool		dirty;		// it has what the flash has not
volatile uint32_t	last_write;	// ms
volatile bool		save_now;

enum State { READY, LOAD, COMPARE, ERASE, PROGRAM };
volatile State		state	= READY;	// LOAD: filling unit, the others: saving it
uint32_t		load_at;
uint32_t		step;			// offset in unit
uint32_t		lost;			// ticks to make up for
bool			fresh;			// unit's sector has just been erased

//	What is for another unit, or comes while unit is saved. TinyUSB or the sketch
//	keeps it until it is done
const uint8_t * volatile	pending;
volatile bool		pending_usb;	// TinyUSB's, not the sketch's
uint32_t		pending_at, pending_length, pending_done;

volatile bool		shown;		// to the PC
volatile bool		ejected;	// by the PC, since
volatile bool		new_medium;	// the PC is to be told
mcxTicker		ticker;

void clear_cache( void )
{
#if defined( CPU_MCXC444VLH )
	MCM->PLACR		|= MCM_PLACR_CFCC_MASK;
#else
	SYSCON->LPCAC_CTRL	|= SYSCON_LPCAC_CTRL_CLR_LPCAC_MASK;
#if defined( SYSCON_NVM_CTRL_CLR_FLASH_CACHE_MASK )
	SYSCON->NVM_CTRL	|= SYSCON_NVM_CTRL_CLR_FLASH_CACHE_MASK;
	SYSCON->NVM_CTRL	&= ~SYSCON_NVM_CTRL_CLR_FLASH_CACHE_MASK;
#endif
#endif
}

#if defined( CPU_MCXC444VLH )
//	Runs in RAM, as nothing can be read from the flash meanwhile, and with
//	interrupts off. @return the milliseconds that went by
__attribute__(( section( ".ramfunc" ), noinline, long_call )) uint32_t flash_command( void )
{
	uint32_t	ms	= 0;

	(void)SysTick->CTRL;	// clears COUNTFLAG
	FTFA->FSTAT	= FTFA_FSTAT_CCIF_MASK;
	while ( !( FTFA->FSTAT & FTFA_FSTAT_CCIF_MASK ) )
		if ( SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk )
			ms++;
	return ms;
}

status_t erase_sector( uint32_t address )
{
	constexpr uint8_t	ERRORS	= FTFA_FSTAT_ACCERR_MASK | FTFA_FSTAT_FPVIOL_MASK;
	InterruptLock		lock;

	FTFA->FSTAT	= ERRORS | FTFA_FSTAT_RDCOLERR_MASK;
	FTFA->FCCOB0	= 0x09;	// erase a sector
	FTFA->FCCOB1	= address >> 16;
	FTFA->FCCOB2	= address >> 8;
	FTFA->FCCOB3	= address;

	uint32_t	ms	= flash_command();

	if ( ms > 1 )
		lost	+= ms - 1;	// one tick waits
	return FTFA->FSTAT & ( ERRORS | FTFA_FSTAT_MGSTAT0_MASK ) ? kStatus_Fail : kStatus_Success;
}
#endif

bool erase( uint32_t address )
{
#if defined( CPU_MCXA156VLL )
	status_t	s	= FLASH_EraseSector( &flash, address, UNIT, kFLASH_ApiEraseKey );
#elif defined( CPU_MCXC444VLH )
	status_t	s	= erase_sector( address );
#else
	status_t	s	= FLASH_Erase( &flash, address, UNIT, kFLASH_ApiEraseKey );
#endif
	clear_cache();
	counts.erases++;
	return s == kStatus_Success;
}

bool program( uint32_t address, const uint8_t *page )
{
#if defined( CPU_MCXA156VLL )
	status_t	s	= FLASH_ProgramPage( &flash, address, (uint8_t *)page, PAGE );
#elif defined( CPU_MCXC444VLH )
	status_t	s	= kStatus_Success;

	for ( uint32_t i = 0; i < PAGE && s == kStatus_Success; i += 4 )
	{
		InterruptLock	lock;	// the program is in the same flash

		s	= FLASH_Program( &flash, address + i, (uint8_t *)page + i, 4 );
	}
#else
	status_t	s	= FLASH_Program( &flash, address, (uint8_t *)page, PAGE );
#endif
	clear_cache();
	counts.pages++;
	return s == kStatus_Success;
}

//	As EEPROM's: flash an erase or a program cut short has left may not be
//	readable, and gives false instead of a fault
bool read_flash( void *dst, uint32_t address, size_t n )
{
#if defined( CPU_MCXC444VLH )
	memcpy( dst, (const void *)address, n );
	return true;
#else
	const volatile uint32_t	*s	= (const volatile uint32_t *)address;
	uint32_t		*d	= (uint32_t *)dst;
	uint32_t		faultmask	= __get_FAULTMASK();

	//	What the flash reads ahead isn't cleared by anything: it gave FRDM-MCXA156
	//	a page as it was before an erase
	uint32_t	nvm	= SYSCON->NVM_CTRL;

	SYSCON->NVM_CTRL	= nvm | SYSCON_NVM_CTRL_DIS_DATA_SPEC_MASK;
	SCB->CFSR	= SCB_CFSR_BUSFAULTSR_Msk;
	__set_FAULTMASK( 1 );
	SCB->CCR	|= SCB_CCR_BFHFNMIGN_Msk;
	__DSB();
	__ISB();

	for ( size_t i = 0; i < n / 4; i++ )
		d[ i ]	= s[ i ];

	__DSB();
	uint32_t	bfsr	= SCB->CFSR & SCB_CFSR_BUSFAULTSR_Msk;
	SCB->CFSR	= bfsr;
	SCB->CCR	&= ~SCB_CCR_BFHFNMIGN_Msk;
	__set_FAULTMASK( faultmask );
	SYSCON->NVM_CTRL	= nvm;
	__ISB();
	return bfsr == 0;
#endif
}

bool erased( const uint8_t *p, size_t n )
{
	while ( n-- )
		if ( *p++ != 0xFF )
			return false;
	return true;
}

void begin_load( uint32_t at )
{
	unit_at	= NONE;		// until it is all there, reads are from the flash
	load_at	= at;
	step	= 0;
	state	= LOAD;
}

void begin_save( void )
{
	step	= 0;
	fresh	= false;
	state	= COMPARE;
}

//	Does one step: one page to load, compare or program (all of unit at once
//	would hold up the tick for 3ms, even for reading), or the erase. A page the flash already has is left alone, and with only
//	erased pages to fill there's no erasing
void do_step( void )
{
	if ( state == LOAD )
	{
		if ( !read_flash( unit + step, START + load_at + step, PAGE ) )
		{
			memset( unit + step, 0xFF, PAGE );
			counts.errors++;
		}
		step	+= PAGE;
		if ( step == UNIT )
		{
			unit_at	= load_at;
			state	= READY;
		}
		return;
	}

	if ( state == ERASE )
	{
		if ( !erase( START + unit_at ) )
			counts.errors++;
		fresh	= true;
		state	= PROGRAM;
		return;
	}

	//	After an erase, the flash isn't read: what it read ahead may still be there
	alignas( 4 ) uint8_t	now[ PAGE ];
	bool			readable	= !fresh && read_flash( now, START + unit_at + step, PAGE );
	bool			same		= fresh ? erased( unit + step, PAGE ) : readable && !memcmp( now, unit + step, PAGE );

	if ( state == COMPARE )
	{
		bool	to_erase	= !same && !( readable && erased( now, PAGE ) );

		step	+= PAGE;
		if ( to_erase || step == UNIT )
		{
			step	= 0;
			fresh	= false;
			state	= to_erase ? ERASE : PROGRAM;
		}
		return;
	}

	if ( same )
		counts.skipped++;
	else if ( !program( START + unit_at + step, unit + step ) )
		counts.errors++;

	step	+= PAGE;
	if ( step == UNIT )
	{
		dirty	= false;	// before state: a write in between waits in pending
		state	= READY;
	}
}

uint32_t unit_of( uint32_t at )	{ return at / UNIT * UNIT; }

void copy_in( uint32_t at, const uint8_t *data, uint32_t n )
{
	memcpy( unit + at - unit_at, data, n );
	last_write	= millis();
	dirty		= true;
	counts.written	+= n;
}

//	@return false with nothing left to do
bool work( void )
{
	if ( state != READY )
	{
		do_step();
		return true;
	}

	if ( pending )
	{
		uint32_t	at	= pending_at + pending_done;

		if ( unit_of( at ) != unit_at )
		{
			if ( dirty )
			{
				begin_save();
				return true;
			}
			begin_load( unit_of( at ) );
			return true;
		}

		uint32_t	n	= min( pending_length - pending_done, unit_at + UNIT - at );
		copy_in( at, pending + pending_done, n );
		pending_done	+= n;

		if ( pending_done == pending_length )
		{
			InterruptLock	lock;

			pending	= nullptr;
			if ( pending_usb )
			{
				tud_msc_async_io_done( pending_length, true );
				NVIC_SetPendingIRQ( USB_IRQ );	// where TinyUSB runs
			}
		}
		return true;
	}

	if ( dirty && ( save_now || millis() - last_write >= IDLE ) )
	{
		save_now	= false;
		begin_save();
		return true;
	}
	save_now	= false;
	return false;
}

void tick( void )
{
	//	Ticks lost: one more interrupt each, unless a real one is near
	if ( lost )
	{
		InterruptLock	lock;

		if ( !( SCB->ICSR & SCB_ICSR_PENDSTSET_Msk ) && SysTick->VAL > SysTick->LOAD / 16 )
		{
			lost--;
			SCB->ICSR	= SCB_ICSR_PENDSTSET_Msk;
		}
		return;
	}

	if ( state == READY && !pending && !dirty )
		return;

	//	Late already, as after an erase: work now could hold up two more ticks,
	//	and the second would be lost
	if ( SysTick->LOAD - SysTick->VAL > SysTick->LOAD / 16 )
		return;

	uint32_t	start	= micros();
#if !defined( CPU_MCXC444VLH )
	//	An erase takes 1.6 to 2.05ms: over 2 from this tick's start, and a tick
	//	is lost. They are counted by the cycle counter. The C444 counts in its erase
	uint32_t	period	= SysTick->LOAD + 1;
	uint32_t	into	= SysTick->LOAD - SysTick->VAL;
	uint32_t	c0	= MSDK_GetCpuCycleCount();
#endif

	//	An erase alone, so that it starts at the beginning of a tick
	if ( state == ERASE )
		work();
	else
		while ( work() && state != ERASE && micros() - start < STEPS )
			;

#if defined( CPU_MCXC444VLH )
	uint32_t	time	= micros() - start;
#else
	uint32_t	took	= MSDK_GetCpuCycleCount() - c0;
	uint32_t	ticks	= ( into + took ) / period;	// one of them waits, pending
	uint32_t	time	= took / ( period / 1000 );

	if ( ticks > 1 && ticks < 100 )		// not if a debugger has written the counter
		lost	+= ticks - 1;
#endif
	if ( counts.longest_us < time )
		counts.longest_us	= time;
}

//	The first address after the sketch: the last thing in the flash is what .data starts with
uint32_t sketch_end( void );

void put16( uint8_t *p, uint32_t v )	{ p[ 0 ] = v; p[ 1 ] = v >> 8; }

void write_now( uint32_t block, const uint8_t *data )
{
	uint32_t	at	= block * BLOCK;

	if ( unit_of( at ) != unit_at )
	{
		if ( dirty )
			for ( begin_save(); state != READY; )
				do_step();
		for ( begin_load( unit_of( at ) ); state != READY; )
			do_step();
	}
	copy_in( at, data, BLOCK );
}

constexpr uint32_t	ROOT_BLOCKS	= 16;	// 256 entries
//	macOS 27.3 mixes up the files of a FAT12 or FAT16 drive with one block a
//	cluster, its own newfs_msdos's too; with two or more it doesn't
constexpr uint32_t	CLUSTER		= 2;	// blocks
constexpr uint32_t	FAT_BLOCKS	= ( ( BLOCKS / CLUSTER + 2 ) * 3 / 2 + BLOCK - 1 ) / BLOCK;	// FAT12
static_assert( BLOCKS / CLUSTER < 4085, "FAT12 has no more clusters" );

void format( void )
{
	static const uint8_t	boot[]	= {
		0xEB, 0x3C, 0x90, 'M', 'S', 'D', 'O', 'S', '5', '.', '0',
		BLOCK & 0xFF, BLOCK >> 8, CLUSTER, 1, 0, 2, ( ROOT_BLOCKS * 16 ) & 0xFF, ( ROOT_BLOCKS * 16 ) >> 8,
		BLOCKS & 0xFF, BLOCKS >> 8, 0xF8, FAT_BLOCKS, 0, 63, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0x80, 0, 0x29, 0x4D, 0x43, 0x58, 0x01,
		'M', 'C', 'X', ' ', 'D', 'R', 'I', 'V', 'E', ' ', ' ', 'F', 'A', 'T', '1', '2', ' ', ' ', ' ' };
	static_assert( sizeof( boot ) == 62, "the boot block's fields" );
	uint8_t	b[ BLOCK ];

	memset( b, 0, BLOCK );
	memcpy( b, boot, sizeof( boot ) );
	b[ 510 ]	= 0x55;
	b[ 511 ]	= 0xAA;
	write_now( 0, b );

	for ( uint32_t i = 0; i < 2 * FAT_BLOCKS + ROOT_BLOCKS; i++ )
	{
		memset( b, 0, BLOCK );
		if ( i == 0 || i == FAT_BLOCKS )
		{
			b[ 0 ]	= 0xF8;
			b[ 1 ]	= b[ 2 ]	= 0xFF;
		}
		if ( i == 2 * FAT_BLOCKS )
		{
			memcpy( b, boot + 43, 11 );
			b[ 11 ]	= 0x08;		// the volume's name
			put16( b + 24, 0x0021 );	// 1980-01-01
		}
		write_now( 1 + i, b );
	}
	for ( begin_save(); state != READY; )
		do_step();
}

extern "C" const uint32_t	__data_section_table[], __data_section_table_end[];

uint32_t sketch_end( void )
{
	uint32_t	end	= 0;

	for ( const uint32_t *p = __data_section_table; p < __data_section_table_end; p += 3 )
		end	= max( end, p[ 0 ] + p[ 2 ] );
	return end;
}

void begin_flash( void )
{
	if ( sketch_end() > START )
		return;

#if defined( CPU_MCXA156VLL )
	FLASH_API->flash_init( &flash );
#else
	FLASH_Init( &flash );
#endif

	alignas( 4 ) uint8_t	b[ BLOCK ];
	if ( !read_flash( b, START, BLOCK ) || b[ 510 ] != 0x55 || b[ 511 ] != 0xAA || ( b[ 0 ] != 0xEB && b[ 0 ] != 0xE9 )
	     || ( b[ 11 ] | b[ 12 ] << 8 ) != BLOCK || ( b[ 19 ] | b[ 20 ] << 8 ) != BLOCKS || b[ 13 ] < CLUSTER )
		format();

	blocks	= BLOCKS;
	ticker.attach_ms( 1, tick );
}

//	From the USB interrupt, or with it off
bool read_drive( uint32_t at, uint8_t *data, uint32_t length )
{
	bool	ok	= true;

	for ( uint32_t i = 0; i < length; i += PAGE )
	{
		if ( unit_of( at + i ) == unit_at )
			memcpy( data + i, unit + at + i - unit_at, PAGE );
		else if ( !read_flash( data + i, START + at + i, PAGE ) )
		{
			memset( data + i, 0xFF, PAGE );
			ok	= false;
		}
	}
	return ok;
}
}

void start( void )	{ begin_flash(); }

bool read( uint32_t block, uint8_t *data )
{
	InterruptLock	lock;

	return read_drive( block * BLOCK, data, BLOCK );
}

//	The flash is written in the SysTick interrupt
bool write( uint32_t block, const uint8_t *data )
{
	{
		InterruptLock	lock;
		uint32_t	at	= block * BLOCK;

		if ( state == READY && !pending && unit_of( at ) == unit_at )
		{
			copy_in( at, data, BLOCK );
			return true;
		}
		pending_at	= at;
		pending_length	= BLOCK;
		pending_done	= 0;
		pending_usb	= false;
		pending		= data;
	}
	while ( pending )
		;
	return true;
}

bool wait_saved( void )
{
	if ( __get_PRIMASK() || __get_IPSR() )
		return false;

	save_now	= true;
	while ( dirty || pending || state != READY )
		save_now	= true;
	return true;
}

bool saved( void )	{ return !dirty && !pending && state == READY; }
void save_soon( void )	{ save_now = true; }

int32_t usb_read( uint32_t block, uint32_t offset, uint8_t *data, uint32_t length )
{
	uint32_t	at	= block * BLOCK + offset;

	if ( !read_drive( at, data, length ) )
		counts.errors++;
	return length;
}

int32_t usb_write( uint32_t block, uint32_t offset, uint8_t *data, uint32_t length )
{
	uint32_t	at	= block * BLOCK + offset;

	if ( state == READY && unit_of( at ) == unit_at && unit_of( at + length - 1 ) == unit_at )
	{
		copy_in( at, data, length );
		return length;
	}

	pending_at	= at;
	pending_length	= length;
	pending_done	= 0;
	pending_usb	= true;
	pending		= data;
	return TUD_MSC_RET_ASYNC;
}

void usb_reset( void )
{
	if ( pending_usb )
		pending	= nullptr;
}
}

#endif	// !CPU_MCXA153VLH
