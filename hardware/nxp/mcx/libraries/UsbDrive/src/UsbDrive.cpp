/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/*
 *  The files, and the PC's side. The media are called in UsbDriveWorker.cpp
 */

#include	"msc_config.h"

#include	"UsbDriveWorker.h"
#include	"arduino_usb_hooks.h"
#include	"fatfs/ff.h"
#include	"fatfs/diskio.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wvolatile"	// TinyUSB's, in osal_none.h
#include	"tusb.h"
#include	"device/usbd_pvt.h"
#pragma GCC diagnostic pop

using namespace drive;

static_assert( FF_VOLUMES == UsbDriveVolume::MAX, "ffconf.h" );

//	All 0 at first
struct UsbDriveVolume::State
{
	volatile bool		shown;		// to the PC
	volatile bool		ejected;	// by the PC, since
	volatile bool		sketchs;	// written by the sketch since that: not the PC's until begin()
	volatile bool		new_medium;	// the PC is to be told
	bool			mounted;
	bool			unread;		// not known whether there is a volume: restart() again
	uint32_t		fat_at;		// drive::pc_writes() when fat was mounted
	uint32_t		writers;	// files open for writing
	FATFS			fat;

	bool pc_has( uint8_t lun )	{ return drive::blocks( lun ) && shown && !ejected; }

	//	Before the sketch writes. @return false while the PC has the drive
	bool claim( uint8_t lun )
	{
		InterruptLock	lock;

		if ( pc_has( lun ) )
			return false;
		sketchs	= true;
		return true;
	}

	//	The PC looks again after an eject: plugged in anew, or started anew
	void back( void )	{ if ( !sketchs ) ejected = false; }
};

namespace
{
UsbDriveVolume::State	*states[ UsbDriveVolume::MAX ];	// made when the drive is first used

bool pc_has( uint8_t lun )	{ return lun < UsbDriveVolume::MAX && states[ lun ] && states[ lun ]->pc_has( lun ); }

void descriptors( uint8_t *desc, uint8_t interface, bool high_speed )
{
	static bool	started	= false;

	if ( !started )		// before USB is
	{
		started	= true;
		drive::start();
	}

	const uint8_t	d[]	= { TUD_MSC_DESCRIPTOR( interface, 0, 0x06, 0x86, high_speed ? 512 : 64 ) };
	memcpy( desc, d, sizeof( d ) );
}

void reset( uint8_t rhport )
{
	usb_reset();
	for ( auto s : states )
		if ( s )
			s->back();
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

//	FatFs's name of a file: its drive's number first
struct Path
{
	char	*s;

	Path( char *buffer, uint8_t lun, const char *path )	: s( buffer )
	{
		s[ 0 ]	= '0' + lun;
		s[ 1 ]	= ':';
		strcpy( s + 2, path );
	}
	operator const char *( void )	{ return s; }
};

#define	PATH( name, path )	char name##_buffer[ strlen( path ) + 3 ]; Path name( name##_buffer, lun, path )
}

struct UsbDriveFile::Entry
{
	union
	{
		FIL	file;
		DIR	dir;
	};
	UsbDriveVolume	*volume;
	bool		directory;
	bool		write;
	bool		unsaved;	// flush() failed: close() tells
	char		path[ 1 ];
};

extern "C"
{
DSTATUS disk_initialize( BYTE lun )	{ return 0; }
DSTATUS disk_status( BYTE lun )		{ return 0; }

DRESULT disk_read( BYTE lun, BYTE *data, LBA_t block, UINT count )
{
	for ( ; count--; data += BLOCK )
		if ( !drive::read( lun, block++, data ) )
			return RES_ERROR;
	return RES_OK;
}

DRESULT disk_write( BYTE lun, const BYTE *data, LBA_t block, UINT count )
{
	if ( pc_has( lun ) )
		return RES_ERROR;

	for ( ; count--; data += BLOCK )
		if ( !drive::write( lun, block++, data ) )
			return RES_ERROR;
	return RES_OK;
}

DRESULT disk_ioctl( BYTE lun, BYTE command, void *data )
{
	return command == CTRL_SYNC && drive::save( lun ) ? RES_OK : RES_ERROR;
}
}

/*
 *  An empty FAT12 volume
 */

namespace
{
void put16( uint8_t *p, uint32_t v )	{ p[ 0 ] = v; p[ 1 ] = v >> 8; }
void put32( uint8_t *p, uint32_t v )	{ put16( p, v ); put16( p + 2, v >> 16 ); }

bool make_fat( uint8_t lun )
{
	const uint32_t	blocks	= drive::blocks( lun );
	const uint32_t	root	= blocks < 128 ? 2 : 16;	// 16 entries each
	//	macOS 27.3 mixes up the files of a FAT12 or FAT16 drive with one block a
	//	cluster, its own newfs_msdos's too; with two or more it doesn't
	uint32_t	cluster	= 2;

	while ( cluster < 64 && blocks / cluster >= 4085 )	// FAT12 has no more
		cluster	*= 2;
	if ( blocks < 16 || blocks / cluster >= 4085 )
		return false;

	const uint32_t	fat	= ( ( blocks / cluster + 2 ) * 3 / 2 + BLOCK - 1 ) / BLOCK;
	static const uint8_t	boot[]	= {
		0xEB, 0x3C, 0x90, 'M', 'S', 'D', 'O', 'S', '5', '.', '0',
		BLOCK & 0xFF, BLOCK >> 8, 0, 1, 0, 2, 0, 0, 0, 0, 0xF8, 0, 0, 63, 0, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0x80, 0, 0x29, 0x4D, 0x43, 0x58, 0x01,
		'M', 'C', 'X', ' ', 'D', 'R', 'I', 'V', 'E', ' ', ' ', 'F', 'A', 'T', '1', '2', ' ', ' ', ' ' };
	static_assert( sizeof( boot ) == 62, "the boot block's fields" );
	uint8_t	b[ BLOCK ];

	memset( b, 0, BLOCK );
	memcpy( b, boot, sizeof( boot ) );
	b[ 13 ]	= cluster;
	put16( b + 17, root * 16 );
	if ( blocks < 0x10000 )
		put16( b + 19, blocks );
	else
		put32( b + 32, blocks );
	put16( b + 22, fat );
	b[ 42 ]	+= lun;			// the volume's number
	put16( b + 510, 0xAA55 );

	//	The boot block last: cut short, there is no volume, and not half of one
	uint8_t	first[ BLOCK ];
	memcpy( first, b, BLOCK );
	memset( b, 0, BLOCK );
	if ( !drive::write( lun, 0, b ) )
		return false;

	for ( uint32_t i = 0; i < 2 * fat + root; i++ )
	{
		memset( b, 0, BLOCK );
		if ( i == 0 || i == fat )
			memset( b, 0xFF, 3 ), b[ 0 ] = 0xF8;
		if ( i == 2 * fat )
		{
			memcpy( b, boot + 43, 11 );
			b[ 11 ]	= 0x08;			// the volume's name
			put16( b + 24, 0x0021 );	// 1980-01-01
		}
		if ( !drive::write( lun, 1 + i, b ) )
			return false;
	}
	return drive::write( lun, 0, first ) && drive::save( lun );
}

//	A FAT volume bigger than the medium, as from another version of the sketch
bool too_big( uint8_t lun )
{
	uint8_t	b[ BLOCK ];

	if ( !drive::read( lun, 0, b ) )
		return true;

	uint32_t	n	= b[ 19 ] | b[ 20 ] << 8;

	return ( n ? n : b[ 32 ] | b[ 33 ] << 8 | b[ 34 ] << 16 | (uint32_t)b[ 35 ] << 24 ) > drive::blocks( lun );
}
}

UsbDriveVolume::UsbDriveVolume( UsbDriveMedium &medium )
{
	lun	= drive::add( medium );
	if ( lun == 0 )
		usb_add_function( &function );
}

//	@return true with a medium. The first time, it is made ready
bool UsbDriveVolume::use( void )
{
	if ( lun >= MAX )
		return false;
	if ( states[ lun ] )
		return states[ lun ]->unread ? restart() : drive::blocks( lun );

	State	*s	= (State *)calloc( 1, sizeof( State ) );

	if ( !s )
		return false;
	states[ lun ]	= s;
	return restart();
}

bool UsbDriveVolume::restart( void )
{
	if ( lun < MAX && !states[ lun ] )
		return use();
	if ( lun >= MAX || pc_has( lun ) || states[ lun ]->writers )
		return false;

	State	&s	= *states[ lun ];

	s.mounted	= false;
	s.unread	= false;
	drive::save( lun );
	if ( !drive::open( lun ) )
		return false;

	if ( drive::medium( lun ).auto_format() )
	{
		PATH( root, "" );

		const uint32_t	errors	= drive::errors( lun );
		FRESULT		r	= f_mount( &s.fat, root, 1 );
		bool		big	= r == FR_OK && too_big( lun );

		//	The medium failed: there may well be a volume, with files
		if ( drive::errors( lun ) != errors )
		{
			s.unread	= true;
			return false;
		}
		//	FR_DISK_ERR is then a volume that points outside the medium
		if ( ( r == FR_NO_FILESYSTEM || r == FR_DISK_ERR || big ) && s.claim( lun ) )
			make_fat( lun );
	}
	return true;
}

bool UsbDriveVolume::format( void )
{
	if ( !use() || states[ lun ]->writers || !states[ lun ]->claim( lun ) )
		return false;
	states[ lun ]->mounted	= false;
	return make_fat( lun );
}

//	What the PC has written since the last time is seen by mounting again. That
//	closes the files open for reading
bool UsbDriveVolume::mount( bool to_write )
{
	if ( !use() || ( to_write && !states[ lun ]->claim( lun ) ) )
		return false;

	State		&s	= *states[ lun ];
	uint32_t	now	= drive::pc_writes( lun );

	if ( s.mounted && s.fat_at == now )
		return true;

	PATH( root, "" );
	s.mounted	= f_mount( &s.fat, root, 1 ) == FR_OK;
	s.fat_at	= now;
	return s.mounted;
}

bool UsbDriveVolume::saved( void )		{ return drive::saved( lun ); }
uint32_t UsbDriveVolume::errors( void )		{ return drive::errors( lun ); }
bool UsbDriveVolume::hold( void )		{ return drive::hold(); }
void UsbDriveVolume::release( void )		{ drive::release(); }

bool UsbDriveVolume::begin( void )
{
	if ( !use() || states[ lun ]->writers || !drive::settle( lun ) )
		return false;

	State	&s	= *states[ lun ];

	if ( !pc_has( lun ) )
	{
		s.mounted	= false;
		s.sketchs	= false;
		s.ejected	= false;
		s.new_medium	= true;
		s.shown		= true;
	}
	return true;
}

bool UsbDriveVolume::end( void )
{
	if ( !use() || !drive::settle( lun ) )
		return false;

	State	&s	= *states[ lun ];
	bool	taken	= pc_has( lun ) && tud_mounted();

	s.shown		= false;	// what the PC still had to write is refused from here on
	s.mounted	= false;

	//	macOS doesn't look whether the medium is still there. Refusing to have it
	//	locked in makes it look, but then it doesn't tell when it is ejected
	if ( taken )
	{
		SerialUSB.end();
		delay( 200 );
		SerialUSB.begin();
	}
	return drive::save( lun );
}

UsbDriveVolume::operator bool( void )	{ return pc_has( lun ) && tud_ready(); }

UsbDriveFile UsbDriveVolume::open( const char *path, const char *mode )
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
	f.entry->volume	= this;
	f.entry->write	= write;

	PATH( full, path );
	FILINFO		info;
	bool		root	= !strcmp( path, "/" ) || !*path;

	if ( !write && ( root || ( f_stat( full, &info ) == FR_OK && ( info.fattrib & AM_DIR ) ) ) )
	{
		f.entry->directory	= true;
		if ( f_opendir( &f.entry->dir, full ) == FR_OK )
			return f;
	}
	else if ( f_open( &f.entry->file, full, how ) == FR_OK )
	{
		states[ lun ]->writers	+= write;
		return f;
	}
	free( f.entry );
	f.entry	= nullptr;
	return f;
}

bool UsbDriveVolume::exists( const char *path )
{
	PATH( full, path );
	FILINFO	info;

	return mount( false ) && f_stat( full, &info ) == FR_OK;
}

bool UsbDriveVolume::remove( const char *path )
{
	PATH( full, path );

	return mount( true ) && f_unlink( full ) == FR_OK;
}

bool UsbDriveVolume::mkdir( const char *path )
{
	PATH( full, path );

	return mount( true ) && f_mkdir( full ) == FR_OK;
}

bool UsbDriveVolume::rename( const char *from, const char *to )
{
	PATH( full, from );
	PATH( full_to, to );

	return mount( true ) && f_rename( full, full_to ) == FR_OK;
}

uint64_t UsbDriveVolume::totalBytes( void )
{
	return mount( false ) ? (uint64_t)( states[ lun ]->fat.n_fatent - 2 ) * states[ lun ]->fat.csize * BLOCK : 0;
}

uint64_t UsbDriveVolume::freeBytes( void )
{
	PATH( root, "" );
	FATFS	*fs;
	DWORD	clusters;

	return mount( false ) && f_getfree( root, &clusters, &fs ) == FR_OK ? (uint64_t)clusters * fs->csize * BLOCK : 0;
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
		ok	= f_close( &entry->file ) == FR_OK && !entry->unsaved;
		states[ entry->volume->lun ]->writers	-= entry->write;
	}
	free( entry );
	entry	= nullptr;
	return ok;
}

bool UsbDriveFile::isDirectory( void )	{ return entry && entry->directory; }
const char *UsbDriveFile::name( void )	{ const char *s = entry ? strrchr( entry->path, '/' ) : nullptr; return s ? s + 1 : entry ? entry->path : ""; }
uint32_t UsbDriveFile::size( void )	{ return ( entry && !entry->directory ) ? f_size( &entry->file ) : 0; }
uint32_t UsbDriveFile::position( void )	{ return ( entry && !entry->directory ) ? f_tell( &entry->file ) : 0; }
int UsbDriveFile::available( void )	{ return size() - position(); }
bool UsbDriveFile::seek( uint32_t at )	{ return ( entry && !entry->directory ) && at <= size() && f_lseek( &entry->file, at ) == FR_OK; }
void UsbDriveFile::flush( void )	{ if ( ( entry && !entry->directory ) && entry->write && f_sync( &entry->file ) != FR_OK ) entry->unsaved = true; }
size_t UsbDriveFile::write( uint8_t c )	{ return write( &c, 1 ); }

size_t UsbDriveFile::write( const uint8_t *data, size_t length )
{
	UINT	done	= 0;

	if ( ( entry && !entry->directory ) && entry->write )
		f_write( &entry->file, data, length, &done );
	return done;
}

int UsbDriveFile::read( void *data, size_t length )
{
	UINT	done	= 0;

	return ( entry && !entry->directory ) && f_read( &entry->file, data, length, &done ) == FR_OK ? (int)done : -1;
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

	while ( isDirectory() && f_readdir( &entry->dir, &info ) == FR_OK && info.fname[ 0 ] )
	{
		size_t	n	= strlen( entry->path );
		char	path[ n + 1 + strlen( info.fname ) + 1 ];

		strcpy( path, entry->path );
		if ( n && path[ n - 1 ] != '/' )
			strcat( path, "/" );
		strcat( path, info.fname );

		UsbDriveFile	f	= entry->volume->open( path );

		if ( f )
			return f;
		//	Open for writing, say: an empty answer would end the list here
	}
	return UsbDriveFile();
}

extern "C"
{
uint8_t tud_msc_get_maxlun_cb( void )	{ return drives(); }

void tud_msc_inquiry_cb( uint8_t lun, uint8_t vendor_id[ 8 ], uint8_t product_id[ 16 ], uint8_t product_rev[ 4 ] )
{
	memcpy( vendor_id, "MCX     ", 8 );
	memset( product_id, ' ', 16 );
	if ( lun < drives() )
	{
		const char	*name	= drive::medium( lun ).name();

		memcpy( product_id, name, strnlen( name, 16 ) );
	}
	memcpy( product_rev, "1.0 ", 4 );
}

bool tud_msc_test_unit_ready_cb( uint8_t lun )
{
	if ( !pc_has( lun ) )
		return false;
	if ( states[ lun ]->new_medium )
	{
		states[ lun ]->new_medium	= false;
		tud_msc_set_sense( lun, SCSI_SENSE_UNIT_ATTENTION, 0x28, 0x00 );	// may have changed
		return false;
	}
	return true;
}

void tud_msc_capacity_cb( uint8_t lun, uint32_t *count, uint16_t *size )
{
	*count	= pc_has( lun ) ? drive::blocks( lun ) : 0;
	*size	= BLOCK;
}

bool tud_msc_is_writable_cb( uint8_t lun )	{ return true; }

bool tud_msc_start_stop_cb( uint8_t lun, uint8_t power_condition, bool start, bool load_eject )
{
	save_soon( lun );
	if ( load_eject && lun < drives() && states[ lun ] )
	{
		if ( start )
			states[ lun ]->back();
		else
			states[ lun ]->ejected	= true;
	}
	return true;
}

int32_t tud_msc_scsi_cb( uint8_t lun, uint8_t const cmd[ 16 ], void *buffer, uint16_t size )
{
	if ( cmd[ 0 ] == 0x35 )		// SYNCHRONIZE CACHE
	{
		save_soon( lun );
		return 0;
	}
	tud_msc_set_sense( lun, SCSI_SENSE_ILLEGAL_REQUEST, 0x20, 0x00 );
	return -1;
}

//	In blocks: an SD card's bytes don't fit in 32 bits
static bool inside( uint8_t lun, uint32_t lba, uint32_t offset, uint32_t size )
{
	return pc_has( lun ) && !( offset % BLOCK ) && lba < drive::blocks( lun )
	       && offset + size <= ( drive::blocks( lun ) - lba ) * (uint64_t)BLOCK;
}

int32_t tud_msc_read10_cb( uint8_t lun, uint32_t lba, uint32_t offset, void *buffer, uint32_t size )
{
	return inside( lun, lba, offset, size ) ? usb_read( lun, lba + offset / BLOCK, (uint8_t *)buffer, size ) : (int32_t)TUD_MSC_RET_ERROR;
}

int32_t tud_msc_write10_cb( uint8_t lun, uint32_t lba, uint32_t offset, uint8_t *buffer, uint32_t size )
{
	if ( !inside( lun, lba, offset, size ) )
		return TUD_MSC_RET_ERROR;
	return usb_write( lun, lba + offset / BLOCK, buffer, size );
}
}
