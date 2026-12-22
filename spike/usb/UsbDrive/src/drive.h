/*
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

//	Between the files, the PC's side and the medium under them: part of the
//	MCU's flash (medium_flash.cpp), or an SD card on SPI
//	(medium_card_worker.cpp, or medium_card.cpp)

#ifndef MCX_USB_DRIVE_MEDIUM_H
#define MCX_USB_DRIVE_MEDIUM_H

#include	"UsbDrive.h"

//	1: the card is talked to in PendSV, waiting as it goes (medium_card_worker.cpp)
//	0: in SysTick, a little each millisecond, never waiting (medium_card.cpp)
#ifndef USBDRIVE_WORKER
#define	USBDRIVE_WORKER	1
#endif

namespace drive
{
constexpr uint32_t	BLOCK	= 512;

extern uint32_t		blocks;		// 0: no drive
extern UsbDrive_::Stats	counts;

struct InterruptLock
{
	uint32_t	primask	= DisableGlobalIRQ();
	~InterruptLock()	{ EnableGlobalIRQ( primask ); }
};

//	Before USB starts
void	start( void );

#if defined( CPU_MCXA153VLH )
bool	card( uint8_t cs, uint32_t hz );
#endif

//	The sketch's, with interrupts on, not in one. @return false on an error
bool	read( uint32_t block, uint8_t *data );
bool	write( uint32_t block, const uint8_t *data );

//	Everything written is on the medium after this. @return false in an interrupt
bool	wait_saved( void );
bool	saved( void );
void	save_soon( void );

//	From the USB interrupt: the byte count, or TUD_MSC_RET_ASYNC, then
//	tud_msc_async_io_done() once it is done, or TUD_MSC_RET_ERROR
int32_t	usb_read( uint32_t block, uint32_t offset, uint8_t *data, uint32_t length );
int32_t	usb_write( uint32_t block, uint32_t offset, uint8_t *data, uint32_t length );

//	The PC is gone: what it waits for can be dropped
void	usb_reset( void );
}

#endif	// !MCX_USB_DRIVE_MEDIUM_H
