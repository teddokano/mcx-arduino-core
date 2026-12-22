/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/*
 *  An SD card in its SPI mode. Reading is a stream of blocks (CMD18), stopped
 *  in idle(). Writing is a block at a time (CMD24), and the card is busy for up
 *  to 44ms after it, which isn't waited for: the next call says AGAIN
 */

#include	<SPI.h>
#include	"UsbDriveCard.h"

#if !defined( CPU_MCXC444VLH )

//	What SPI (D11-D13) is on
#if defined( CPU_MCXN236VDF )
#define	CARD_SPI	LPSPI3
#else
#define	CARD_SPI	LPSPI1
#endif

namespace
{
constexpr uint32_t	READ_MS	= 200, WRITE_MS = 600;

void sample_late( void )
{
	if ( CARD_SPI->CFGR1 & LPSPI_CFGR1_SAMPLE_MASK )
		return;

	uint32_t	cr	= CARD_SPI->CR;

	CARD_SPI->CR	= cr & ~LPSPI_CR_MEN_MASK;
	CARD_SPI->CFGR1	|= LPSPI_CFGR1_SAMPLE_MASK;
	CARD_SPI->CR	= cr;
}

void fast_transfer( uint8_t *data, size_t n )
{
	constexpr uint32_t	FIFO	= 4;

	while ( CARD_SPI->SR & LPSPI_SR_MBF_MASK )
		;
	CARD_SPI->TCR	&= ~( LPSPI_TCR_CONT_MASK | LPSPI_TCR_CONTC_MASK | LPSPI_TCR_RXMSK_MASK | LPSPI_TCR_TXMSK_MASK );
	CARD_SPI->CR	|= LPSPI_CR_RRF_MASK;

	size_t	sent	= 0, got = 0;

	while ( got < n )
	{
		if ( sent < n && sent - got < FIFO && ( CARD_SPI->FSR & LPSPI_FSR_TXCOUNT_MASK ) < FIFO )
			CARD_SPI->TDR	= data[ sent++ ];
		if ( CARD_SPI->FSR & LPSPI_FSR_RXCOUNT_MASK )
			data[ got++ ]	= CARD_SPI->RDR;
	}
}
}

void UsbDriveCard::select( void )
{
	SPI.beginTransaction( SPISettings( hz, MSBFIRST, SPI_MODE0 ) );
	if ( hz > 400000 )
		sample_late();
	digitalWrite( cs, LOW );
}

void UsbDriveCard::release( void )
{
	digitalWrite( cs, HIGH );
	SPI.transfer( 0xFF );
	SPI.endTransaction();
}

uint8_t UsbDriveCard::command( uint8_t index, uint32_t argument )
{
	uint8_t	c[]	= { 0xFF, (uint8_t)( 0x40 | index ), (uint8_t)( argument >> 24 ), (uint8_t)( argument >> 16 ),
			    (uint8_t)( argument >> 8 ), (uint8_t)argument, (uint8_t)( index == 0 ? 0x95 : index == 8 ? 0x87 : 0xFF ) };
	SPI.transfer( c, sizeof( c ) );

	uint8_t	r	= 0xFF;
	for ( int i = 0; i < 10 && ( r & 0x80 ); i++ )
		r	= SPI.transfer( 0xFF );
	return r;
}

uint8_t UsbDriveCard::app_command( uint8_t index, uint32_t argument )
{
	command( 55, 0 );
	return command( index, argument );
}

void UsbDriveCard::stop_stream( void )
{
	if ( !streaming )
		return;

	uint8_t	c[]	= { 0x4C, 0, 0, 0, 0, 0x61 };
	SPI.transfer( c, sizeof( c ) );
	SPI.transfer( 0xFF );	// a byte with no meaning, then R1

	uint8_t	r	= 0xFF;
	for ( int i = 0; i < 10 && ( r & 0x80 ); i++ )
		r	= SPI.transfer( 0xFF );
	for ( uint32_t t = millis(); !SPI.transfer( 0xFF ) && millis() - t < READ_MS; )	// busy
		;
	release();
	streaming	= false;
}

int UsbDriveCard::read( uint32_t block, uint8_t *data )
{
	if ( int r = settled(); r != true )
		return r;
	if ( streaming && block != next_block )
		stop_stream();
	if ( !streaming )
	{
		select();
		if ( command( 18, block_address ? block : block * BLOCK ) )	// a stream of blocks
		{
			release();
			return false;
		}
		streaming	= true;
		next_block	= block;
	}

	uint8_t	r	= 0xFF;

	for ( uint32_t t = millis(); ( r = SPI.transfer( 0xFF ) ) == 0xFF && millis() - t < READ_MS; )
		;
	if ( r != 0xFE )
	{
		stop_stream();
		return false;
	}
	memset( data, 0xFF, BLOCK );
	fast_transfer( data, BLOCK );

	uint8_t	crc[ 2 ]	= { 0xFF, 0xFF };
	SPI.transfer( crc, sizeof( crc ) );

	next_block	= block + 1;
	return true;
}

int UsbDriveCard::write( uint32_t block, const uint8_t *data )
{
	static uint8_t	copy[ BLOCK ];	// SPI.transfer() writes over what it sends

	stop_stream();
	if ( int r = settled(); r != true )
		return r;
	select();

	bool	ok	= false;

	if ( !command( 24, block_address ? block : block * BLOCK ) )
	{
		uint8_t	t[]	= { 0xFF, 0xFE };	// a gap, the start token
		SPI.transfer( t, sizeof( t ) );
		memcpy( copy, data, BLOCK );
		fast_transfer( copy, BLOCK );

		uint8_t	crc[ 2 ]	= { 0xFF, 0xFF };
		SPI.transfer( crc, sizeof( crc ) );

		uint8_t		r	= 0xFF;
		uint32_t	t0	= millis();

		while ( ( r = SPI.transfer( 0xFF ) ) == 0xFF && millis() - t0 < READ_MS )
			;
		if ( ( r & 0x1F ) == 0x05 )	// accepted: busy writing it, which is waited for before anything else
		{
			ok		= true;
			busy		= true;
			busy_since	= millis();
		}
	}
	release();
	return ok;
}

//	@return AGAIN while the card is still writing a block, false if it never ends. A few bytes looked at, not waited
int UsbDriveCard::settled( void )
{
	if ( !busy )
		return true;

	select();
	SPI.transfer( 0xFF );	// before the card drives MISO again: not its answer

	uint8_t	r	= 0;

	for ( int i = 0; i < 16 && !r; i++ )
		r	= SPI.transfer( 0xFF );
	release();
	if ( !r && millis() - busy_since < WRITE_MS )
		return AGAIN;
	busy	= false;
	return r != 0;
}

int UsbDriveCard::sync( void )
{
	stop_stream();
	return settled();
}

void UsbDriveCard::idle( void )	{ stop_stream(); }

uint32_t UsbDriveCard::begin( void )
{
	const uint32_t	full	= hz;

	pinMode( cs, OUTPUT );
	digitalWrite( cs, HIGH );
	SPI.begin();

	streaming	= false;
	busy		= false;
	hz		= 400000;

	uint32_t	n	= start();

	hz		= full;
	return n;
}

//	@return the card's blocks, 0 with no card
uint32_t UsbDriveCard::start( void )
{
	SPI.beginTransaction( SPISettings( 400000, MSBFIRST, SPI_MODE0 ) );

	for ( int i = 0; i < 10; i++ )
		SPI.transfer( 0xFF );
	SPI.endTransaction();

	uint32_t	blocks	= 0;
	uint8_t		r	= 0xFF;

	select();
	for ( int i = 0; i < 10; i++ )
	{
		if ( ( r = command( 0, 0 ) ) == 0x01 )
			break;

		//	A reset broke off a stream of blocks, and the card goes on with it: to its end
		for ( int j = 0; j < 520; j++ )
			SPI.transfer( 0xFF );
	}
	if ( r != 0x01 )
		goto done;

	{
		bool	v2	= command( 8, 0x1AA ) == 0x01;

		if ( v2 )
		{
			uint8_t	r7[ 4 ]	= { 0xFF, 0xFF, 0xFF, 0xFF };
			SPI.transfer( r7, 4 );
			if ( r7[ 3 ] != 0xAA )
				goto done;
		}

		uint32_t	t	= millis();

		while ( ( r = app_command( 41, v2 ? 0x40000000 : 0 ) ) == 0x01 && millis() - t < 1000 )
			;
		if ( r )
			goto done;

		block_address	= false;
		if ( v2 )
		{
			if ( command( 58, 0 ) )
				goto done;

			uint8_t	ocr[ 4 ]	= { 0xFF, 0xFF, 0xFF, 0xFF };
			SPI.transfer( ocr, 4 );
			block_address	= ocr[ 0 ] & 0x40;
		}
		if ( !block_address && command( 16, BLOCK ) )
			goto done;

		if ( command( 9, 0 ) )
			goto done;
		for ( t = millis(); ( r = SPI.transfer( 0xFF ) ) == 0xFF && millis() - t < READ_MS; )
			;
		if ( r != 0xFE )
			goto done;

		uint8_t	csd[ 18 ];
		memset( csd, 0xFF, sizeof( csd ) );
		SPI.transfer( csd, sizeof( csd ) );

		if ( csd[ 0 ] >> 6 == 1 )
			blocks	= ( ( ( csd[ 7 ] & 0x3F ) << 16 | csd[ 8 ] << 8 | csd[ 9 ] ) + 1 ) * 1024;
		else
		{
			uint32_t	length	= csd[ 5 ] & 0x0F;
			uint32_t	size	= ( csd[ 6 ] & 0x03 ) << 10 | csd[ 7 ] << 2 | csd[ 8 ] >> 6;
			uint32_t	mult	= ( csd[ 9 ] & 0x03 ) << 1 | csd[ 10 ] >> 7;

			blocks	= ( size + 1 ) << ( mult + 2 + length - 9 );
		}
	}

done:
	release();
	return blocks;
}

#endif	// !CPU_MCXC444VLH
