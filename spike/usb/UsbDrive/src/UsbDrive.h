/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/** @file UsbDrive.h
 *  Trial: part of the MCU's flash as a drive, for the sketch's files, and for
 *  the PC over USB, next to SerialUSB. On FRDM-MCXA153, an SD card on SPI.
 *
 *  The PC has it from begin() to end(), or until it ejects it. The sketch can
 *  read files at any time, and write them while the PC doesn't have the drive:
 *  two writers would spoil it.
 */

#ifndef MCX_USB_DRIVE_H
#define MCX_USB_DRIVE_H

#include	<Arduino.h>
#include	<mcxTicker.h>

/** An open file or directory. Closed when it goes out of scope */
class UsbDriveFile : public Stream
{
public:
	UsbDriveFile( void )	{}
	UsbDriveFile( UsbDriveFile &&from );
	UsbDriveFile &operator=( UsbDriveFile &&from );
	~UsbDriveFile()		{ close(); }

	operator bool( void )	{ return entry; }

	int		available( void ) override;
	int		read( void ) override;
	int		peek( void ) override;
	size_t		write( uint8_t c ) override;
	size_t		write( const uint8_t *data, size_t length ) override;
	using		Print::write;
	void		flush( void ) override;		///< what was written is in the flash after this, and after close()

	int		read( void *data, size_t length );	///< @return bytes read, or -1
	bool		seek( uint32_t at );
	uint32_t	position( void );
	uint32_t	size( void );
	const char	*name( void );
	bool		isDirectory( void );
	UsbDriveFile	openNextFile( void );		///< of a directory
	bool		close( void );

private:
	friend class UsbDrive_;
	struct Entry;
	bool	is_file( void );
	Entry	*entry	= nullptr;
};

class UsbDrive_
{
public:
	UsbDrive_( void );

#if defined( CPU_MCXA153VLH )
	/** The SD card on SPI, FRDM-MCXA153's drive. Before anything else, and
	 *  again after the card is changed, while the PC doesn't have the drive.
	 *  The sketch must not use SPI itself while the drive is in use.
	 *  @return false with no card */
	bool	card( uint8_t cs, uint32_t hz = 12000000 );
#endif

	/** Show the drive to the PC. @return false with a file open for writing */
	bool	begin( void );

	/** Take the drive back from the PC. Eject it there first: if not, what the PC
	 *  hasn't written yet is lost, and USB is off for a moment, SerialUSB too */
	bool	end( void );

	/** @return true while a connected PC has the drive */
	operator bool( void );

	/** @param mode "r", "w" (a new file) or "a" (at the end), as fopen()'s */
	UsbDriveFile	open( const char *path, const char *mode = "r" );
	bool		exists( const char *path );
	bool		remove( const char *path );	///< a file, or an empty directory
	bool		mkdir( const char *path );
	bool		rename( const char *from, const char *to );
	uint64_t	freeBytes( void );

	/** @return 512-byte blocks, 0 when the sketch reaches into the drive's part of the flash, or with no card */
	uint32_t	blocks( void );

	/** @return false when part of it couldn't be read */
	bool	read( uint32_t block, void *buffer );

	/** @return true with everything the PC wrote in the flash */
	bool	saved( void );

	struct Stats { uint32_t written, erases, pages, skipped, errors, longest_us; };
	Stats	stats( void );
};

extern UsbDrive_	UsbDrive;

#endif	// !MCX_USB_DRIVE_H
