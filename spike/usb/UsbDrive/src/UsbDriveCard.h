/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/** @file UsbDriveCard.h
 *  Trial: an SD card on SPI, as a medium. Not on FRDM-MCXC444. Tried
 *  on FRDM-MCXA153 and FRDM-MCXN947
 */

#ifndef MCX_USB_DRIVE_CARD_H
#define MCX_USB_DRIVE_CARD_H

#include	"UsbDrive.h"

class UsbDriveCard : public UsbDriveMedium
{
public:
	explicit UsbDriveCard( uint8_t cs, uint32_t hz = 12000000 )	: cs( cs ), hz( hz )	{}

	uint32_t	begin( void ) override;
	int		read( uint32_t block, uint8_t *data ) override;		// CMD18, going on from the last
	int		write( uint32_t block, const uint8_t *data ) override;	// AGAIN while the card is busy with the last
	int		sync( void ) override;					// AGAIN while it is busy
	void		idle( void ) override;					// CMD12, and CS high
	const char	*name( void ) override	{ return "SD card"; }

private:
	uint8_t		command( uint8_t index, uint32_t argument );
	uint8_t		app_command( uint8_t index, uint32_t argument );
	uint32_t	start( void );
	void		select( void );
	void		release( void );
	void		stop_stream( void );
	int		settled( void );
	int		again( void );

	uint8_t		cs;
	uint32_t	hz;
	bool		block_address	= false;
	bool		streaming	= false;
	bool		busy		= false;
	uint8_t		tries		= 0;	// of a block that came out wrong
	uint32_t	next_block	= 0;
	uint32_t	busy_since	= 0;	// ms
};

#endif	// !MCX_USB_DRIVE_CARD_H
