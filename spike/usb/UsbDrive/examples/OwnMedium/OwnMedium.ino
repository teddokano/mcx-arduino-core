/*
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

//	A medium of anyone's, a RAM disk, as a drive next to the board's own. The PC
//	has the RAM disk, while the sketch goes on writing the other

#include	<UsbDrive.h>

//	All a medium needs
class RamDisk : public UsbDriveMedium
{
public:
	uint32_t begin( void ) override	{ return BLOCKS; }

	int read( uint32_t block, uint8_t *data ) override
	{
		memcpy( data, memory + block * BLOCK, BLOCK );
		return true;
	}

	int write( uint32_t block, const uint8_t *data ) override
	{
		memcpy( memory + block * BLOCK, data, BLOCK );
		return true;
	}

	const char	*name( void ) override		{ return "RAM disk"; }
	bool		auto_format( void ) override	{ return true; }

private:
	static constexpr uint32_t	BLOCKS	= 16;
	uint8_t				memory[ BLOCKS * BLOCK ];
};

RamDisk		ram;

UsbDriveVolume	ramDrive( ram );

void setup( void )
{
	ramDrive.begin();
}

void loop( void )
{
	UsbDriveFile	f	= UsbDrive.open( "/log.txt", "a" );

	f.println( analogRead( A0 ) );
	f.close();

	delay( 1000 );
}
