/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/*
 *  UsbDrive: part of the MCU's flash, on every board but FRDM-MCXA153.
 *
 *  Blocks are 512 bytes, and the flash is erased 8KB at a time (1KB on
 *  FRDM-MCXC444). So one erase unit is kept in RAM, and goes to the flash when
 *  another is written, or in sync().
 *
 *  On FRDM-MCXA156 and FRDM-MCXC444 the program is in the same flash, and
 *  everything waits for an erase, 2 and 6ms. The ticks lost are made up for.
 */

#include	"UsbDrive.h"

#if !defined( CPU_MCXA153VLH )

#if defined( CPU_MCXA156VLL )
#include	"fsl_romapi.h"
#else
#include	"fsl_flash.h"
#endif

namespace
{
constexpr uint32_t	STEPS	= 450;	// us: no further page in the same call after this. The rest
					// of the millisecond is the sketch's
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

constexpr uint32_t	BLOCK	= UsbDriveMedium::BLOCK;
constexpr uint32_t	BLOCKS	= ( END - START ) / BLOCK;
constexpr uint32_t	NONE	= ~0u;

flash_config_t	flash;

alignas( 4 ) uint8_t	unit[ UNIT ];	// what is, or is to be, in the flash at unit_at
uint32_t		unit_at	= NONE;	// its offset in the drive
bool			dirty;		// it has what the flash has not

enum State { READY, COMPARE, ERASE, PROGRAM };
State			state	= READY;	// of saving it
uint32_t		step;			// offset in unit
bool			fresh;			// unit's sector has just been erased
bool			failed;

struct InterruptLock
{
	uint32_t	primask	= DisableGlobalIRQ();
	~InterruptLock()	{ EnableGlobalIRQ( primask ); }
};

//	Has SysTick's interrupt, which is above this one, run for ticks it missed
void make_up( uint32_t ticks )
{
	while ( ticks )
	{
		InterruptLock	lock;

		//	Not near a real one: two at once would be one. VAL first: the other
		//	way round, one may come in between
		if ( SysTick->VAL > SysTick->LOAD / 16 && !( SCB->ICSR & SCB_ICSR_PENDSTSET_Msk ) )
		{
			SCB->ICSR	= SCB_ICSR_PENDSTSET_Msk;
			ticks--;
		}
	}
}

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
	uint32_t		ms;
	uint8_t			status;
	{
		InterruptLock		lock;

		FTFA->FSTAT	= ERRORS | FTFA_FSTAT_RDCOLERR_MASK;
		FTFA->FCCOB0	= 0x09;	// erase a sector
		FTFA->FCCOB1	= address >> 16;
		FTFA->FCCOB2	= address >> 8;
		FTFA->FCCOB3	= address;

		ms	= flash_command();
		status	= FTFA->FSTAT;
	}
	if ( ms > 1 )
		make_up( ms - 1 );	// one tick waited
	return status & ( ERRORS | FTFA_FSTAT_MGSTAT0_MASK ) ? kStatus_Fail : kStatus_Success;
}
#else

//	A moment well inside a tick: which one, how far in it, and the cycle counter
struct Moment
{
	uint32_t	ms, into, cycles;

	Moment( void )
	{
		for ( ;; )
		{
			InterruptLock	lock;

			//	VAL first: the other way round, a tick may come in between,
			//	and millis() is one behind
			if ( SysTick->VAL < SysTick->LOAD / 16 || ( SCB->ICSR & SCB_ICSR_PENDSTSET_Msk ) )
				continue;
			ms	= millis();
			into	= SysTick->LOAD - SysTick->VAL;
			cycles	= MSDK_GetCpuCycleCount();
			return;
		}
	}
};
#endif

bool erase( uint32_t address )
{
#if !defined( CPU_MCXC444VLH )
	Moment		from;
#endif
#if defined( CPU_MCXA156VLL )
	status_t	s	= FLASH_EraseSector( &flash, address, UNIT, kFLASH_ApiEraseKey );
#elif defined( CPU_MCXC444VLH )
	status_t	s	= erase_sector( address );
#else
	status_t	s	= FLASH_Erase( &flash, address, UNIT, kFLASH_ApiEraseKey );
#endif
	clear_cache();
#if !defined( CPU_MCXC444VLH )
	Moment		to;
	uint32_t	period	= SysTick->LOAD + 1;
	uint32_t	ticks	= ( from.into + ( to.cycles - from.cycles ) - to.into + period / 2 ) / period;

	if ( ticks > to.ms - from.ms && ticks < 100 )	// not if a debugger has written the counter
		make_up( ticks - ( to.ms - from.ms ) );
#endif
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

void load( uint32_t at )
{
	for ( uint32_t i = 0; i < UNIT; i += PAGE )
		if ( !read_flash( unit + i, START + at + i, PAGE ) )
			memset( unit + i, 0xFF, PAGE );
	unit_at	= at;
}

//	Compares or programs one page, or erases. A page the flash already has is left
//	alone, and with only erased pages to fill there's no erasing
void do_step( void )
{
	if ( state == ERASE )
	{
		if ( !erase( START + unit_at ) )
			failed	= true;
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

	if ( !same && !program( START + unit_at + step, unit + step ) )
		failed	= true;

	step	+= PAGE;
	if ( step == UNIT )
	{
		dirty	= false;
		state	= READY;
	}
}

uint32_t unit_of( uint32_t at )	{ return at / UNIT * UNIT; }

//	A few pages of it. @return true when unit is in the flash
int save( void )
{
	if ( state == READY )
	{
		if ( !dirty )
			return true;
		step	= 0;
		fresh	= false;
		failed	= false;
		state	= COMPARE;
	}

	for ( uint32_t start = micros(); state != READY; )
	{
		if ( micros() - start >= STEPS )
			return UsbDriveMedium::AGAIN;
		do_step();
	}
	return !failed;
}

extern "C" const uint32_t	__data_section_table[], __data_section_table_end[];

//	The first address after the sketch: the last thing in the flash is what .data starts with
uint32_t sketch_end( void )
{
	uint32_t	end	= 0;

	for ( const uint32_t *p = __data_section_table; p < __data_section_table_end; p += 3 )
		end	= max( end, p[ 0 ] + p[ 2 ] );
	return end;
}

class Flash : public UsbDriveMedium
{
public:
	uint32_t begin( void ) override
	{
		if ( sketch_end() > START )
			return 0;

#if defined( CPU_MCXA156VLL )
		FLASH_API->flash_init( &flash );
#else
		FLASH_Init( &flash );
#endif
		return BLOCKS;
	}

	//	What an erase or a program cut short has left unreadable is as if erased
	int read( uint32_t block, uint8_t *data ) override
	{
		uint32_t	at	= block * BLOCK;

		if ( unit_of( at ) == unit_at )
			memcpy( data, unit + at - unit_at, BLOCK );
		else
			for ( uint32_t i = 0; i < BLOCK; i += PAGE )
				if ( !read_flash( data + i, START + at + i, PAGE ) )
					memset( data + i, 0xFF, PAGE );
		return true;
	}

	int write( uint32_t block, const uint8_t *data ) override
	{
		uint32_t	at	= block * BLOCK;

		if ( state != READY || ( dirty && unit_of( at ) != unit_at ) )
			if ( int r = save(); r != true )
				return r;
		if ( unit_of( at ) != unit_at )
			load( unit_of( at ) );
		memcpy( unit + at - unit_at, data, BLOCK );
		dirty	= true;
		return true;
	}

	int		sync( void ) override		{ return save(); }
	const char	*name( void ) override		{ return "Flash drive"; }
	bool		auto_format( void ) override	{ return true; }
};

Flash	medium;
}

UsbDriveVolume	UsbDrive( medium );

#endif	// !CPU_MCXA153VLH
