/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/*
 *  The files, and the PC's side. The medium under them is in medium_*.cpp
 */

#include	"msc_config.h"

#include	"drive.h"
#include	"arduino_usb_hooks.h"
#include	"fatfs/ff.h"
#include	"fatfs/diskio.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wvolatile"	// TinyUSB's, in osal_none.h
#include	"tusb.h"
#include	"device/usbd_pvt.h"
#pragma GCC diagnostic pop

using namespace drive;


namespace drive
{
uint32_t		blocks;
UsbDrive_::Stats	counts;
}

namespace
{
constexpr uint32_t	NONE	= ~0u;

volatile bool		shown;		// to the PC
volatile bool		ejected;	// by the PC, since
volatile bool		new_medium;	// the PC is to be told
volatile uint32_t	pc_writes;
FATFS			fat;
uint32_t		fat_at	= NONE;	// pc_writes when fat was mounted
uint32_t		writers;	// files open for writing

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
		if ( !drive::write( block, data ) )
			return RES_ERROR;
	return RES_OK;
}

DRESULT disk_ioctl( BYTE drive, BYTE command, void *data )
{
	return command == CTRL_SYNC && wait_saved() ? RES_OK : RES_ERROR;
}
}

UsbDrive_::UsbDrive_( void )	{ usb_add_function( &function ); }

uint32_t UsbDrive_::blocks( void )	{ return drive::blocks; }

bool UsbDrive_::saved( void )		{ return drive::saved(); }

UsbDrive_::Stats UsbDrive_::stats( void )	{ return counts; }

bool UsbDrive_::read( uint32_t block, void *buffer )
{
	return block < drive::blocks && drive::read( block, (uint8_t *)buffer );
}

#if defined( CPU_MCXA153VLH )
bool UsbDrive_::card( uint8_t cs, uint32_t hz )
{
	if ( pc_has() || writers )
		return false;
	fat_at	= NONE;
	return drive::card( cs, hz );
}
#endif

bool UsbDrive_::begin( void )
{
	if ( !drive::blocks || writers )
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
	if ( !drive::blocks || !wait_saved() )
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

uint64_t UsbDrive_::freeBytes( void )
{
	FATFS	*fs;
	DWORD	clusters;

	return mount( false ) && f_getfree( "", &clusters, &fs ) == FR_OK ? (uint64_t)clusters * fs->csize * BLOCK : 0;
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
	save_soon();
	if ( load_eject )
		ejected	= !start;
	return true;
}

int32_t tud_msc_scsi_cb( uint8_t lun, uint8_t const cmd[ 16 ], void *buffer, uint16_t size )
{
	if ( cmd[ 0 ] == 0x35 )		// SYNCHRONIZE CACHE
	{
		save_soon();
		return 0;
	}
	tud_msc_set_sense( lun, SCSI_SENSE_ILLEGAL_REQUEST, 0x20, 0x00 );
	return -1;
}

//	In blocks: an SD card's bytes don't fit in 32 bits
bool inside( uint32_t lba, uint32_t offset, uint32_t size )
{
	return pc_has() && lba < blocks && offset + size <= ( blocks - lba ) * (uint64_t)BLOCK;
}

int32_t tud_msc_read10_cb( uint8_t lun, uint32_t lba, uint32_t offset, void *buffer, uint32_t size )
{
	return inside( lba, offset, size ) ? usb_read( lba, offset, (uint8_t *)buffer, size ) : TUD_MSC_RET_ERROR;
}

int32_t tud_msc_write10_cb( uint8_t lun, uint32_t lba, uint32_t offset, uint8_t *buffer, uint32_t size )
{
	if ( !inside( lba, offset, size ) )
		return TUD_MSC_RET_ERROR;

	pc_writes	= pc_writes + 1;
	return usb_write( lba, offset, buffer, size );
}
}
