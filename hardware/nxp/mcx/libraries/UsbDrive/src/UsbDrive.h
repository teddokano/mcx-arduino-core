/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/** @file UsbDrive.h
 *  A drive for the sketch's files that the PC can have too, on the MCU's own USB
 *  connector, next to SerialUSB. docs/usb_drive_guide.md shows how to use it.
 *
 *  - UsbDrive: the drive in the MCU's flash, on every board but FRDM-MCXA153
 *  - UsbDriveFile: an open file, a Stream
 *  - UsbDriveVolume: what UsbDrive is one of. A drive on another medium is one too
 *  - UsbDriveMedium (experimental): what keeps the 512-byte blocks. Three
 *    functions to write. An SD card's is in UsbDriveCard.h
 *
 *  Experimental: a later version may change it.
 */

#ifndef MCX_USB_DRIVE_H
#define MCX_USB_DRIVE_H

#include	<Arduino.h>

/** What keeps the blocks. Derive from it to add a medium. Experimental.
 *
 *  begin() is called from the sketch. read(), write(), sync() and idle() are
 *  called one at a time, never while another of any medium is running, in the
 *  interrupt of the lowest priority. In them:
 *  - waiting is fine: millis(), delay(), USB and the other interrupts go on
 *    Only loop() stands still, so something long is better cut up with AGAIN
 *  - no Serial, no malloc(), no files, and nothing the sketch may be in the
 *    middle of using, like a bus: see UsbDriveVolume::hold()
 *
 *  The constructor must not touch the hardware: it runs before setup().
 */
class UsbDriveMedium
{
public:
	static constexpr uint32_t	BLOCK	= 512;	///< bytes in a block, always

	/** What read(), write() and sync() answer, besides true and false (an error):
	 *  not yet, call me again with the same arguments. loop() goes on, and the
	 *  call comes again within a millisecond. Until then nothing else of this
	 *  medium is called, but another medium may be: leave the bus, as in idle().
	 *  After a second of it, it is an error. A call for a PC that has gone
	 *  meanwhile doesn't come again */
	static constexpr int	AGAIN	= 2;

	/** Make it ready. Again after a card is changed, by UsbDriveVolume::restart().
	 *  @return how many blocks it has, 0 with no medium */
	virtual uint32_t	begin( void )						= 0;

	/** One block. data may be at any address, not only a multiple of 4 */
	virtual int		read( uint32_t block, uint8_t *data )			= 0;

	/** One block. True once it is taken: it may still be on its way until sync(),
	 *  but read() has to give it from then on */
	virtual int		write( uint32_t block, const uint8_t *data )		= 0;

	/** Everything written is to stay without power after this. Called when a file
	 *  is closed or flushed, when the PC asks, and 300ms after the last write */
	virtual int		sync( void )		{ return true; }

	/** Nothing asked for 2ms, or another medium is next, or hold(): leave the bus.
	 *  Not called again until something is asked */
	virtual void		idle( void )		{}

	/** What the PC calls the drive, up to 16 characters */
	virtual const char	*name( void )		{ return "Drive"; }

	/** True: a medium without a FAT volume is formatted when it is first used.
	 *  Only for one that is the drive's own, never for a card */
	virtual bool		auto_format( void )	{ return false; }

protected:
	~UsbDriveMedium() = default;	// never deleted through this
};

class UsbDriveVolume;

/** An open file or directory. Closed when it goes out of scope */
class UsbDriveFile : public Stream
{
public:
	UsbDriveFile( void )	{}
	UsbDriveFile( UsbDriveFile &&from );
	UsbDriveFile &operator=( UsbDriveFile &&from );
	~UsbDriveFile()		{ close(); }

	operator bool( void )	{ return entry; }	///< whether it is open

	int		available( void ) override;
	int		read( void ) override;
	int		peek( void ) override;
	size_t		write( uint8_t c ) override;
	size_t		write( const uint8_t *data, size_t length ) override;
	using		Print::write;
	void		flush( void ) override;		///< what was written stays without power after this, and after close()

	int		read( void *data, size_t length );	///< @return bytes read, or -1
	bool		seek( uint32_t at );		///< to this byte. @return false past the end of the file
	uint32_t	position( void );		///< @return the byte read or written next
	uint32_t	size( void );			///< @return bytes in the file
	const char	*name( void );			///< @return its name, without the directory
	bool		isDirectory( void );		///< @return whether it is a directory
	UsbDriveFile	openNextFile( void );		///< of a directory. One that can't be opened, as it is open for writing, is left out
	bool		close( void );			///< @return false when not everything written was saved

private:
	friend class UsbDriveVolume;
	struct Entry;
	Entry	*entry	= nullptr;
};

/** One drive. The PC has it from begin() to end(), or until it ejects it (when the
 *  cable is plugged in again it is back, unless the sketch has written meanwhile). The
 *  sketch can read files at any time, and write them while the PC doesn't have
 *  this drive: two writers would spoil it. Every drive is on its own in this.
 *
 *  Up to MAX of them, each a global object: the PC asks how many there are
 *  before setup(). The medium is made ready when the drive is first used.
 */
class UsbDriveVolume
{
public:
	static constexpr uint8_t	MAX	= 4;

	/** @param medium where the files are, which has to outlive this */
	explicit UsbDriveVolume( UsbDriveMedium &medium );
	UsbDriveVolume( const UsbDriveVolume & )		= delete;
	UsbDriveVolume &operator=( const UsbDriveVolume & )	= delete;

	/** Show the drive to the PC. @return false with a file open for writing, or no medium */
	bool		begin( void );

	/** Take the drive back from the PC. Eject it there first: if not, what the PC
	 *  hasn't written yet is lost, and USB is off for a moment, with SerialUSB and
	 *  the other drives */
	bool		end( void );

	/** @return true while a connected PC has the drive */
	operator bool( void );

	/** After the card is changed, while the PC doesn't have the drive, with no file
	 *  open for writing. @return false with no medium, or one that can't be read */
	bool		restart( void );

	/** Erase everything and make a FAT volume, up to 128MB. Not while the PC has it */
	bool		format( void );

	/** @param path of the file, such as "log.txt" or "/data/log.txt"
	 *  @param mode "r", "w" (a new file) or "a" (at the end), as fopen()'s */
	UsbDriveFile	open( const char *path, const char *mode = "r" );
	bool		exists( const char *path );	///< @return whether there is a file or directory of this name
	bool		remove( const char *path );	///< a file, or an empty directory
	bool		mkdir( const char *path );	///< make a directory
	bool		rename( const char *from, const char *to );	///< or move, within the drive
	uint64_t	totalBytes( void );		///< @return room for files, used or not
	uint64_t	freeBytes( void );		///< @return room left

	bool		saved( void );			///< everything written stays without power
	uint32_t	errors( void );			///< blocks not read or written so far

	/** Experimental, with release(). The sketch wants a bus a medium is on, or the flash for EEPROM: every medium
	 *  leaves it, and none is called until release(). The PC waits meanwhile, so
	 *  keep it to some 100ms; files can't be used. @return false in an interrupt */
	static bool	hold( void );
	static void	release( void );		///< after hold(): the media may be used again

	struct State;	// the FAT volume and who has it

private:
	friend class UsbDriveFile;
	bool		use( void );
	bool		mount( bool to_write );
	uint8_t		lun;
};

#if !defined( CPU_MCXA153VLH )
/** Part of the MCU's flash. FRDM-MCXA153 has none to spare */
extern UsbDriveVolume	UsbDrive;
#endif

#endif	// !MCX_USB_DRIVE_H
