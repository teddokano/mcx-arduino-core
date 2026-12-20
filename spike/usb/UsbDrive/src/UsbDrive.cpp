/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/*
 *  The PC writes 512-byte blocks, and the flash is erased 8KB at a time (1KB
 *  on FRDM-MCXC444). So one erase unit is kept in RAM, and goes to the flash
 *  when the PC moves on to another, or has written nothing for a while.
 *
 *  The USB interrupt only copies. Erasing and programming are done in the
 *  SysTick interrupt, the lowest priority, a step or two each millisecond:
 *  no tick is lost, and SerialUSB goes on. On FRDM-MCXC444 everything waits
 *  for an erase, 6ms, and the ticks lost are made up for.
 */

#include	"msc_config.h"

#include	"UsbDrive.h"
#include	"arduino_usb_hooks.h"
#include	"fatfs/ff.h"
#include	"fatfs/diskio.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wvolatile"	// TinyUSB's, in osal_none.h
#include	"tusb.h"
#include	"device/usbd_pvt.h"
#pragma GCC diagnostic pop

#if defined( CPU_MCXA156VLL )
#include	"fsl_romapi.h"
#else
#include	"fsl_flash.h"
#endif

namespace
{
constexpr uint32_t	BLOCK	= 512;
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
uint32_t	blocks;		// 0: no drive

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
volatile uint32_t	pc_writes;
FATFS			fat;
uint32_t		fat_at	= NONE;	// pc_writes when fat was mounted
uint32_t		writers;	// files open for writing
UsbDrive_::Stats	counts;
mcxTicker		ticker;

struct InterruptLock
{
	uint32_t	primask	= DisableGlobalIRQ();
	~InterruptLock()	{ EnableGlobalIRQ( primask ); }
};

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

void start( void )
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

void descriptors( uint8_t *desc, uint8_t interface, bool high_speed )
{
	static bool	started	= false;

	if ( !started )		// before USB is
	{
		started	= true;
		start();
	}

	const uint8_t	d[]	= { TUD_MSC_DESCRIPTOR( interface, 0, 0x06, 0x86, high_speed ? 512 : 64 ) };
	memcpy( desc, d, sizeof( d ) );
}

void reset( uint8_t rhport )
{
	if ( pending_usb )
		pending	= nullptr;
	ejected	= false;
	mscd_reset( rhport );
}

const usbd_class_driver_t	driver	= {
	.name			= "MSC",
	.init			= mscd_init,
	.deinit			= mscd_deinit,
	.reset			= reset,
	.open			= mscd_open,
	.control_xfer_cb	= mscd_control_xfer_cb,
	.xfer_cb		= mscd_xfer_cb,
	.xfer_isr		= NULL,
	.sof			= NULL,
};

UsbFunction	function	= { 3, 1, TUD_MSC_DESC_LEN, &driver, descriptors, nullptr };

bool pc_has( void )	{ return blocks && shown && !ejected; }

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

UsbDrive_	UsbDrive;

struct UsbDriveFile::Entry
{
	union
	{
		FIL	file;
		DIR	dir;
	};
	bool	directory;
	bool	write;
	char	path[ 1 ];
};

namespace
{
//	The flash is written in the SysTick interrupt
bool wait_saved( void )
{
	if ( __get_PRIMASK() || __get_IPSR() )
		return false;

	save_now	= true;
	while ( dirty || pending || state != READY )
		save_now	= true;
	return true;
}

//	What the PC has written since the last time is seen by mounting again. That
//	closes the files open for reading
bool mount( bool to_write )
{
	if ( !blocks || ( to_write && pc_has() ) )
		return false;

	uint32_t	now	= pc_writes;

	if ( fat_at == now )
		return true;
	if ( f_mount( &fat, "", 1 ) != FR_OK )
		return false;
	fat_at	= now;
	return true;
}
}

extern "C"
{
DSTATUS disk_initialize( BYTE drive )	{ return 0; }
DSTATUS disk_status( BYTE drive )	{ return 0; }

DRESULT disk_read( BYTE drive, BYTE *data, LBA_t block, UINT count )
{
	for ( ; count--; data += BLOCK )
		if ( !UsbDrive.read( block++, data ) )
			return RES_ERROR;
	return RES_OK;
}

DRESULT disk_write( BYTE drive, const BYTE *data, LBA_t block, UINT count )
{
	if ( block + count > blocks || pc_has() || __get_PRIMASK() || __get_IPSR() )
		return RES_ERROR;

	for ( ; count--; data += BLOCK, block++ )
	{
		{
			InterruptLock	lock;
			uint32_t	at	= block * BLOCK;

			if ( state == READY && !pending && unit_of( at ) == unit_at )
			{
				copy_in( at, data, BLOCK );
				continue;
			}
			pending_at	= at;
			pending_length	= BLOCK;
			pending_done	= 0;
			pending_usb	= false;
			pending		= data;
		}
		while ( pending )
			;
	}
	return RES_OK;
}

DRESULT disk_ioctl( BYTE drive, BYTE command, void *data )
{
	return command == CTRL_SYNC && wait_saved() ? RES_OK : RES_ERROR;
}
}

UsbDrive_::UsbDrive_( void )	{ usb_add_function( &function ); }

uint32_t UsbDrive_::blocks( void )	{ return ::blocks; }

bool UsbDrive_::saved( void )		{ return !dirty && !pending && state == READY; }

UsbDrive_::Stats UsbDrive_::stats( void )	{ return counts; }

bool UsbDrive_::read( uint32_t block, void *buffer )
{
	InterruptLock	lock;

	return block < ::blocks && read_drive( block * BLOCK, (uint8_t *)buffer, BLOCK );
}

bool UsbDrive_::begin( void )
{
	if ( !::blocks || writers )
		return false;

	wait_saved();
	if ( !pc_has() )
	{
		fat_at		= NONE;
		ejected		= false;
		new_medium	= true;
		shown		= true;
	}
	return true;
}

bool UsbDrive_::end( void )
{
	if ( !::blocks || !wait_saved() )
		return false;

	bool	taken	= pc_has() && tud_mounted();

	shown	= false;	// what the PC still had to write is refused from here on
	fat_at	= NONE;

	//	macOS doesn't look whether the medium is still there. Refusing to have it
	//	locked in makes it look, but then it doesn't tell when it is ejected
	if ( taken )
	{
		SerialUSB.end();
		delay( 200 );
		SerialUSB.begin();
	}
	return wait_saved();
}

UsbDrive_::operator bool( void )	{ return pc_has() && tud_ready(); }

UsbDriveFile UsbDrive_::open( const char *path, const char *mode )
{
	UsbDriveFile	f;
	bool		write	= mode[ 0 ] != 'r' || strchr( mode, '+' );
	BYTE		how	= FA_READ;

	if ( mode[ 0 ] == 'w' )
		how	= FA_READ | FA_WRITE | FA_CREATE_ALWAYS;
	else if ( mode[ 0 ] == 'a' )
		how	= FA_READ | FA_WRITE | FA_OPEN_APPEND;
	else if ( write )
		how	= FA_READ | FA_WRITE;

	if ( !mount( write ) )
		return f;

	f.entry	= (UsbDriveFile::Entry *)calloc( 1, sizeof( UsbDriveFile::Entry ) + strlen( path ) );
	if ( !f.entry )
		return f;
	strcpy( f.entry->path, path );
	f.entry->write	= write;

	FILINFO		info;
	bool		root	= !strcmp( path, "/" ) || !*path;

	if ( !write && ( root || ( f_stat( path, &info ) == FR_OK && ( info.fattrib & AM_DIR ) ) ) )
	{
		f.entry->directory	= true;
		if ( f_opendir( &f.entry->dir, path ) == FR_OK )
			return f;
	}
	else if ( f_open( &f.entry->file, path, how ) == FR_OK )
	{
		writers	+= write;
		return f;
	}
	free( f.entry );
	f.entry	= nullptr;
	return f;
}

bool UsbDrive_::exists( const char *path )
{
	FILINFO	info;

	return mount( false ) && f_stat( path, &info ) == FR_OK;
}

bool UsbDrive_::remove( const char *path )			{ return mount( true ) && f_unlink( path ) == FR_OK; }
bool UsbDrive_::mkdir( const char *path )			{ return mount( true ) && f_mkdir( path ) == FR_OK; }
bool UsbDrive_::rename( const char *from, const char *to )	{ return mount( true ) && f_rename( from, to ) == FR_OK; }

uint32_t UsbDrive_::freeBytes( void )
{
	FATFS	*fs;
	DWORD	clusters;

	return mount( false ) && f_getfree( "", &clusters, &fs ) == FR_OK ? clusters * fs->csize * BLOCK : 0;
}

UsbDriveFile::UsbDriveFile( UsbDriveFile &&from )	{ entry = from.entry; from.entry = nullptr; }

UsbDriveFile &UsbDriveFile::operator=( UsbDriveFile &&from )
{
	if ( this != &from )
	{
		close();
		entry		= from.entry;
		from.entry	= nullptr;
	}
	return *this;
}

bool UsbDriveFile::close( void )
{
	bool	ok	= true;

	if ( !entry )
		return true;

	if ( entry->directory )
		f_closedir( &entry->dir );
	else
	{
		ok	= f_close( &entry->file ) == FR_OK;
		writers	-= entry->write;
	}
	free( entry );
	entry	= nullptr;
	return ok;
}

bool UsbDriveFile::is_file( void )	{ return entry && !entry->directory; }
bool UsbDriveFile::isDirectory( void )	{ return entry && entry->directory; }
const char *UsbDriveFile::name( void )	{ const char *s = entry ? strrchr( entry->path, '/' ) : nullptr; return s ? s + 1 : entry ? entry->path : ""; }
uint32_t UsbDriveFile::size( void )	{ return is_file() ? f_size( &entry->file ) : 0; }
uint32_t UsbDriveFile::position( void )	{ return is_file() ? f_tell( &entry->file ) : 0; }
int UsbDriveFile::available( void )	{ return size() - position(); }
bool UsbDriveFile::seek( uint32_t at )	{ return is_file() && at <= size() && f_lseek( &entry->file, at ) == FR_OK; }
void UsbDriveFile::flush( void )	{ if ( is_file() && entry->write ) f_sync( &entry->file ); }
size_t UsbDriveFile::write( uint8_t c )	{ return write( &c, 1 ); }

size_t UsbDriveFile::write( const uint8_t *data, size_t length )
{
	UINT	done	= 0;

	if ( is_file() && entry->write )
		f_write( &entry->file, data, length, &done );
	return done;
}

int UsbDriveFile::read( void *data, size_t length )
{
	UINT	done	= 0;

	return is_file() && f_read( &entry->file, data, length, &done ) == FR_OK ? (int)done : -1;
}

int UsbDriveFile::read( void )
{
	uint8_t	c;

	return read( &c, 1 ) == 1 ? c : -1;
}

int UsbDriveFile::peek( void )
{
	uint32_t	at	= position();
	int		c	= read();

	if ( c >= 0 )
		f_lseek( &entry->file, at );
	return c;
}

UsbDriveFile UsbDriveFile::openNextFile( void )
{
	FILINFO	info;

	if ( !isDirectory() || f_readdir( &entry->dir, &info ) != FR_OK || !info.fname[ 0 ] )
		return UsbDriveFile();

	size_t	n	= strlen( entry->path );
	char	path[ n + 1 + strlen( info.fname ) + 1 ];

	strcpy( path, entry->path );
	if ( n && path[ n - 1 ] != '/' )
		strcat( path, "/" );
	strcat( path, info.fname );
	return UsbDrive.open( path );
}

extern "C"
{
void tud_msc_inquiry_cb( uint8_t lun, uint8_t vendor_id[ 8 ], uint8_t product_id[ 16 ], uint8_t product_rev[ 4 ] )
{
	memcpy( vendor_id, "MCX     ", 8 );
	memcpy( product_id, "Flash drive     ", 16 );
	memcpy( product_rev, "1.0 ", 4 );
}

bool tud_msc_test_unit_ready_cb( uint8_t lun )
{
	if ( !pc_has() )
		return false;
	if ( new_medium )
	{
		new_medium	= false;
		tud_msc_set_sense( lun, SCSI_SENSE_UNIT_ATTENTION, 0x28, 0x00 );	// may have changed
		return false;
	}
	return true;
}

void tud_msc_capacity_cb( uint8_t lun, uint32_t *count, uint16_t *size )
{
	*count	= pc_has() ? blocks : 0;
	*size	= BLOCK;
}

bool tud_msc_is_writable_cb( uint8_t lun )	{ return true; }

bool tud_msc_start_stop_cb( uint8_t lun, uint8_t power_condition, bool start, bool load_eject )
{
	save_now	= true;
	if ( load_eject )
		ejected	= !start;
	return true;
}

int32_t tud_msc_scsi_cb( uint8_t lun, uint8_t const cmd[ 16 ], void *buffer, uint16_t size )
{
	if ( cmd[ 0 ] == 0x35 )		// SYNCHRONIZE CACHE
	{
		save_now	= true;
		return 0;
	}
	tud_msc_set_sense( lun, SCSI_SENSE_ILLEGAL_REQUEST, 0x20, 0x00 );
	return -1;
}

int32_t tud_msc_read10_cb( uint8_t lun, uint32_t lba, uint32_t offset, void *buffer, uint32_t size )
{
	if ( !pc_has() || lba >= blocks || lba * BLOCK + offset + size > blocks * BLOCK )
		return TUD_MSC_RET_ERROR;

	if ( !read_drive( lba * BLOCK + offset, (uint8_t *)buffer, size ) )
		counts.errors++;
	return size;
}

int32_t tud_msc_write10_cb( uint8_t lun, uint32_t lba, uint32_t offset, uint8_t *buffer, uint32_t size )
{
	uint32_t	at	= lba * BLOCK + offset;

	if ( !pc_has() || lba >= blocks || at + size > blocks * BLOCK )
		return TUD_MSC_RET_ERROR;

	pc_writes	= pc_writes + 1;

	if ( state == READY && unit_of( at ) == unit_at && unit_of( at + size - 1 ) == unit_at )
	{
		copy_in( at, buffer, size );
		return size;
	}

	pending_at	= at;
	pending_length	= size;
	pending_done	= 0;
	pending_usb	= true;
	pending		= buffer;
	return TUD_MSC_RET_ASYNC;
}
}
