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
 *  Never over what is there, which a reset or a pulled cable half way would
 *  take with it, with every other file in the same 8KB, or the whole volume.
 *  It goes to a spare unit, and once it is all there, one record in the map
 *  makes that the unit in use, and the old one a spare. The spares take turns,
 *  so the FAT, written the most, doesn't wear out one place. What is never
 *  written would keep its place out of that, so one unit in MOVE_EVERY goes to a
 *  spare for no other reason, each place in turn. The count is the map's records,
 *  which a reset doesn't lose.
 *
 *  The flash from START: two units for the map, then the drive's and the spares.
 *  A map unit is the whole map with a sequence number and a checksum, then
 *  records, 4 bytes each, one a programming unit. When it is full, the other one
 *  is erased and gets the whole map, and then the full one a mark in its last
 *  place. The highest valid number counts.
 *
 *  A sketch that reaches past START takes the first map unit, or more. Without
 *  the mark, the older map would then count: the right names and sizes, on data
 *  that has gone elsewhere since. A map with the mark never counts, and with no
 *  other the drive starts anew.
 *
 *  On FRDM-MCXA156 and FRDM-MCXC444 the program is in the same flash, and
 *  everything waits for an erase, 2 and 6ms. The ticks lost are made up for.
 */

#include	"UsbDrive.h"

#if !defined( CPU_MCXA153VLH )

#if defined( CPU_MCXA156VLL )
#include	"fsl_romapi.h"
#elif defined( CPU_MCXN947VDF ) || defined( CPU_MCXN236VDF ) || defined( CPU_MCXC444VLH )
#include	"fsl_flash.h"
#else
#error "UsbDrive: this board is not supported"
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

//	What is programmed at once for a record
#if defined( CPU_MCXA156VLL )
constexpr uint32_t	RECORD	= 16;
#elif defined( CPU_MCXC444VLH )
constexpr uint32_t	RECORD	= 4;
#elif defined( CPU_MCXN947VDF ) || defined( CPU_MCXN236VDF )
constexpr uint32_t	RECORD	= PAGE;
#else
#error "UsbDrive: this board is not supported"
#endif

constexpr uint32_t	BLOCK	= UsbDriveMedium::BLOCK;
constexpr uint32_t	DATA	= START + 2 * UNIT;
constexpr uint32_t	PLACES	= ( END - DATA ) / UNIT;
constexpr uint32_t	SPARES	= 4;
constexpr uint32_t	UNITS	= PLACES - SPARES;	// the drive's
constexpr uint32_t	BLOCKS	= UNITS * ( UNIT / BLOCK );
constexpr uint32_t	NONE	= ~0u;
constexpr uint32_t	MOVE_EVERY	= 32;	// records in the map

struct Map
{
	uint32_t	magic, number, sum;
	uint8_t		place[ 256 - 12 ];	// of each of the drive's units
};
constexpr uint32_t	MAGIC	= 0x3150414D;	// "MAP1"
constexpr uint32_t	MARK	= UNIT - RECORD;	// in a map unit: not erased once the other one has taken over
static_assert( sizeof( Map ) == 256 && UNITS <= sizeof( Map::place ) && PLACES <= 255, "the map" );

flash_config_t	flash;

alignas( 4 ) uint8_t	unit[ UNIT ];	// what is, or is to be, in the flash at unit_at
uint32_t		unit_at	= NONE;	// its offset in the drive
bool			dirty;		// it has what the flash has not

alignas( 4 ) Map	map;
uint32_t		map_unit;	// 0 or 1
uint32_t		map_next;	// where the next record goes in it
uint32_t		last_place;	// the spare taken last
uint32_t		number;		// the drive's unit being saved, or moved
uint32_t		place;		// where to
uint32_t		moved_at;	// records() at the last move, done or failed

enum State { READY, MOVE, COPY, COMPARE, ERASE, PROGRAM, COMMIT, ERASE_MAP, PROGRAM_MAP, MARK_MAP };
State			state	= READY;	// of saving it
uint32_t		step;			// offset in unit
bool			fresh;			// place has just been erased
bool			moving;			// not unit, but one that is in its way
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
	//	The bit stays as written, and while it is 1 nothing is cached
	SYSCON->LPCAC_CTRL	|= SYSCON_LPCAC_CTRL_CLR_LPCAC_MASK;
	__DSB();
	SYSCON->LPCAC_CTRL	&= ~SYSCON_LPCAC_CTRL_CLR_LPCAC_MASK;
	__ISB();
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
#elif defined( CPU_MCXN947VDF ) || defined( CPU_MCXN236VDF )
	status_t	s	= FLASH_Erase( &flash, address, UNIT, kFLASH_ApiEraseKey );
#else
#error "UsbDrive: this board is not supported"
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
#elif defined( CPU_MCXN947VDF ) || defined( CPU_MCXN236VDF )
	status_t	s	= FLASH_Program( &flash, address, (uint8_t *)page, PAGE );
#else
#error "UsbDrive: this board is not supported"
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

//	For the map. @return false when it failed
bool program_record( uint32_t address, const uint8_t *data )
{
#if defined( CPU_MCXA156VLL )
	bool	ok	= FLASH_ProgramPhrase( &flash, address, (uint8_t *)data, RECORD ) == kStatus_Success;

	clear_cache();
	return ok;
#elif defined( CPU_MCXC444VLH )
	bool	ok;
	{
		InterruptLock	lock;

		ok	= FLASH_Program( &flash, address, (uint8_t *)data, RECORD ) == kStatus_Success;
	}
	clear_cache();
	return ok;
#elif defined( CPU_MCXN947VDF ) || defined( CPU_MCXN236VDF )
	return program( address, data );
#else
#error "UsbDrive: this board is not supported"
#endif
}

bool erased( const uint8_t *p, size_t n )
{
	while ( n-- )
		if ( *p++ != 0xFF )
			return false;
	return true;
}

uint32_t map_address( uint32_t n )	{ return START + n * UNIT; }
uint32_t place_address( uint32_t n )	{ return DATA + n * UNIT; }

//	In the flash, of an offset in the drive
uint32_t address_of( uint32_t at )	{ return place_address( map.place[ at / UNIT ] ) + at % UNIT; }

uint32_t map_sum( const Map &m )
{
	uint32_t	h	= 2166136261u ^ m.number;

	for ( uint8_t c : m.place )
		h	= ( h ^ c ) * 16777619u;
	return h;
}

bool read_map( uint32_t n, Map &m )
{
	for ( uint32_t i = 0; i < sizeof( Map ); i += PAGE )
		if ( !read_flash( (uint8_t *)&m + i, map_address( n ) + i, PAGE ) )
			return false;
	if ( m.magic != MAGIC || m.sum != map_sum( m ) )
		return false;
	for ( uint32_t i = 0; i < UNITS; i++ )
		if ( m.place[ i ] >= PLACES )
			return false;
	return true;
}

//	All there have been, with a whole map as one of them
uint32_t records( void )
{
	return map.number * ( ( MARK - sizeof( Map ) ) / RECORD + 1 ) + ( map_next - sizeof( Map ) ) / RECORD;
}

//	@return the drive's unit to move: what is in the place whose turn it is, or in
//	the next one. Not unit's, which goes to a spare itself
uint32_t unit_to_move( void )
{
	for ( uint32_t p = records() / MOVE_EVERY; ; p++ )
	{
		const void	*found	= memchr( map.place, p % PLACES, UNITS );
		uint32_t	n	= (const uint8_t *)found - map.place;

		if ( found && n != unit_at / UNIT )
			return n;
	}
}

//	@return a spare unit, the next one after the last taken
uint32_t spare( void )
{
	for ( ;; )
	{
		last_place	= ( last_place + 1 ) % PLACES;
		if ( !memchr( map.place, last_place, UNITS ) )
			return last_place;
	}
}

//	One that can't be read is a mark cut short: the other map was there by then
bool marked( uint32_t n )
{
	alignas( 4 ) uint8_t	mark[ RECORD ];

	return !read_flash( mark, map_address( n ) + MARK, RECORD ) || !erased( mark, RECORD );
}

//	Without it, all that is lost is what it is for
void mark( uint32_t n )
{
	alignas( 4 ) uint8_t	mark[ RECORD ];

	memset( mark, 0xFF, RECORD );
	memset( mark, 0, 4 );
	program_record( map_address( n ) + MARK, mark );
}

//	Nothing of what was there: neither a map, nor a volume where the first unit is to be
bool new_map( void )
{
	memset( &map, 0xFF, sizeof( map ) );
	map.magic	= MAGIC;
	map.number	= 1;
	for ( uint32_t i = 0; i < UNITS; i++ )
		map.place[ i ]	= i;
	map.sum		= map_sum( map );
	map_unit	= 0;
	map_next	= sizeof( Map );

	bool	ok	= erase( map_address( 1 ) ) && erase( place_address( 0 ) ) && erase( map_address( 0 ) );

	for ( uint32_t i = 0; ok && i < sizeof( Map ); i += PAGE )
		ok	= program( map_address( 0 ) + i, (uint8_t *)&map + i );
	return ok;
}

//	At the start, from the sketch. @return false when the flash doesn't take it
bool open_map( void )
{
	alignas( 4 ) Map	other;
	bool			first	= read_map( 0, map ) && !marked( 0 );
	bool			second	= read_map( 1, other ) && !marked( 1 );

	map_unit	= 0;
	last_place	= 0;
	moved_at	= NONE;
	if ( !first && !second )
		return new_map();
	if ( second && ( !first || (int32_t)( other.number - map.number ) > 0 ) )
	{
		map		= other;
		map_unit	= 1;
	}
	if ( first && second )	// cut short between the map and the mark
		mark( !map_unit );

	for ( map_next = sizeof( Map ); map_next < MARK; map_next += RECORD )
	{
		alignas( 4 ) uint8_t	record[ RECORD ];

		//	One cut short is skipped: what it was for hasn't happened
		if ( !read_flash( record, map_address( map_unit ) + map_next, RECORD ) )
			continue;
		if ( erased( record, RECORD ) )
			break;
		if ( ( record[ 0 ] ^ record[ 2 ] ) == 0xFF && ( record[ 1 ] ^ record[ 3 ] ) == 0xFF && record[ 0 ] < UNITS && record[ 1 ] < PLACES )
		{
			map.place[ record[ 0 ] ]	= record[ 1 ];
			last_place			= record[ 1 ];
		}
	}
	return true;
}

void load( uint32_t at )
{
	for ( uint32_t i = 0; i < UNIT; i += PAGE )
		if ( !read_flash( unit + i, address_of( at + i ), PAGE ) )
			memset( unit + i, 0xFF, PAGE );
	unit_at	= at;
}

void compare( void )
{
	number	= unit_at / UNIT;
	place	= map.place[ number ];
	step	= 0;
	fresh	= false;
	moving	= false;
	state	= COMPARE;
}

void finish( bool ok )
{
	if ( moving )
		return compare();	// a failed move has changed nothing

	failed	= !ok;
	dirty	= false;
	state	= READY;
	if ( !ok )
		unit_at	= NONE;		// what is in the flash counts
}

//	Compares or programs one page, or erases. A page the flash already has is left
//	alone. With only erased pages to fill it stays where it is
void do_step( void )
{
	switch ( state )
	{
	case MOVE:
		moved_at	= records();
		number		= unit_to_move();
		place		= spare();
		step		= 0;
		state		= COPY;
		if ( !erase( place_address( place ) ) )
			finish( false );
		return;

	case COPY:
	{
		alignas( 4 ) uint8_t	page[ PAGE ];

		//	One that can't be read stays erased, as read() has it
		if ( read_flash( page, place_address( map.place[ number ] ) + step, PAGE ) && !erased( page, PAGE )
				&& !program( place_address( place ) + step, page ) )
			return finish( false );
		step	+= PAGE;
		if ( step == UNIT )
			state	= COMMIT;
		return;
	}
	case COMPARE:
	{
		alignas( 4 ) uint8_t	now[ PAGE ];
		bool	readable	= read_flash( now, place_address( place ) + step, PAGE );
		bool	same		= readable && !memcmp( now, unit + step, PAGE );
		bool	to_erase	= !same && !( readable && erased( now, PAGE ) );

		step	+= PAGE;
		if ( to_erase )
		{
			place	= spare();
			state	= ERASE;
		}
		else if ( step == UNIT )
		{
			step	= 0;
			state	= PROGRAM;
		}
		return;
	}
	case ERASE:
		step	= 0;
		fresh	= true;
		state	= PROGRAM;
		if ( !erase( place_address( place ) ) )
			finish( false );
		return;

	case PROGRAM:
	{
		//	After an erase, the flash isn't read: what it read ahead may still be there
		alignas( 4 ) uint8_t	now[ PAGE ];
		bool	same	= fresh ? erased( unit + step, PAGE )
					: read_flash( now, place_address( place ) + step, PAGE ) && !memcmp( now, unit + step, PAGE );

		if ( !same && !program( place_address( place ) + step, unit + step ) )
			return finish( false );
		step	+= PAGE;
		if ( step == UNIT )
		{
			if ( fresh )
				state	= COMMIT;
			else
				finish( true );
		}
		return;
	}
	case COMMIT:
	{
		if ( map_next >= MARK )
		{
			state	= ERASE_MAP;
			return;
		}

		alignas( 4 ) uint8_t	record[ RECORD ];

		memset( record, 0xFF, RECORD );
		record[ 0 ]	= number;
		record[ 1 ]	= place;
		record[ 2 ]	= ~number;
		record[ 3 ]	= ~place;

		bool	ok	= program_record( map_address( map_unit ) + map_next, record );

		//	Records after one that isn't there wouldn't be read: on to the other map unit
		if ( !ok )
		{
			map_next	= MARK;
			return;
		}
		map_next		+= RECORD;
		map.place[ number ]	= place;
		return finish( true );
	}
	case ERASE_MAP:
		step	= 0;
		state	= PROGRAM_MAP;
		if ( !erase( map_address( !map_unit ) ) )
			finish( false );
		return;

	case PROGRAM_MAP:
	{
		alignas( 4 ) Map	next	= map;

		next.number++;
		next.place[ number ]		= place;
		next.sum			= map_sum( next );
		if ( !program( map_address( !map_unit ) + step, (uint8_t *)&next + step ) )
			return finish( false );
		step	+= PAGE;
		if ( step == sizeof( Map ) )
		{
			map		= next;
			map_unit	= !map_unit;
			map_next	= sizeof( Map );
			state		= MARK_MAP;
		}
		return;
	}
	case MARK_MAP:
		mark( !map_unit );
		return finish( true );

	case READY:
		return;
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
		failed	= false;
		compare();
		if ( records() % MOVE_EVERY == 0 && records() != moved_at )
		{
			moving	= true;
			state	= MOVE;
		}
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
#elif defined( CPU_MCXN947VDF ) || defined( CPU_MCXN236VDF ) || defined( CPU_MCXC444VLH )
		FLASH_Init( &flash );
#else
#error "UsbDrive: this board is not supported"
#endif
		unit_at	= NONE;
		dirty	= false;
		state	= READY;
		return open_map() ? BLOCKS : 0;
	}

	//	What an erase or a program cut short has left unreadable is as if erased
	int read( uint32_t block, uint8_t *data ) override
	{
		uint32_t	at	= block * BLOCK;

		if ( unit_of( at ) == unit_at )
			memcpy( data, unit + at - unit_at, BLOCK );
		else
			for ( uint32_t i = 0; i < BLOCK; i += PAGE )
				if ( !read_flash( data + i, address_of( at + i ), PAGE ) )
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
