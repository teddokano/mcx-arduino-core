/*
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

//	What calls the media: PendSV, for the PC's side and the sketch's files

#ifndef MCX_USB_DRIVE_WORKER_H
#define MCX_USB_DRIVE_WORKER_H

#include	"UsbDrive.h"

namespace drive
{
constexpr uint32_t	BLOCK	= UsbDriveMedium::BLOCK;

struct InterruptLock
{
	uint32_t	primask	= DisableGlobalIRQ();
	~InterruptLock()	{ EnableGlobalIRQ( primask ); }
};

//	For tests: of all the drives
struct Stats { uint32_t written, errors, longest_us; };
extern Stats	counts;

//	Before USB starts
void		start( void );

//	A drive's number is the PC's LUN. In a constructor. @return 0xFF with no room
uint8_t		add( UsbDriveMedium &medium );
uint8_t		drives( void );
UsbDriveMedium	&medium( uint8_t lun );

//	0 until open()
uint32_t	blocks( uint8_t lun );

//	The sketch's, with interrupts on, not in one. @return false on an error
bool		open( uint8_t lun );	// the medium's begin()
bool		read( uint8_t lun, uint32_t block, uint8_t *data );
bool		write( uint8_t lun, uint32_t block, const uint8_t *data );
bool		settle( uint8_t lun );	// have everything written saved, and wait for the end of it. @return false when it can't wait
bool		save( uint8_t lun );	// settle(). @return false also when a sync() has failed since the last save()
bool		saved( uint8_t lun );
uint32_t	pc_writes( uint8_t lun );	// blocks, counted when they are in the medium
uint32_t	errors( uint8_t lun );
bool		hold( void );
void		release( void );

//	From the USB interrupt. Whole blocks: @return the bytes, or TUD_MSC_RET_ASYNC
//	and tud_msc_async_io_done() once it is done, or TUD_MSC_RET_ERROR
int32_t		usb_read( uint8_t lun, uint32_t block, uint8_t *data, uint32_t length );
int32_t		usb_write( uint8_t lun, uint32_t block, const uint8_t *data, uint32_t length );
void		save_soon( uint8_t lun );

//	The PC is gone: what it waits for can be dropped
void		usb_reset( void );
}

#endif	// !MCX_USB_DRIVE_WORKER_H
