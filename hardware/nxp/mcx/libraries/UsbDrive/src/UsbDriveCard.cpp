/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/*
 *  An SD card in its SPI mode. Reading is a stream of blocks (CMD18), stopped
 *  in idle(). Writing is a block at a time (CMD24), and the card is busy for up
 *  to 44ms after it, which isn't waited for: the next call says AGAIN
 *
 *  Both ways a block has a CRC after it. What was read is checked here, what is
 *  written by the card (CMD59), and one that came out wrong is done again. The
 *  sum is made while waiting for the bytes, so it takes no time of its own
 */

#include	<Arduino.h>

#if !defined( CPU_MCXC444VLH )

#include	<SPI.h>
#include	"UsbDriveCard.h"

//	What SPI (D11-D13) is on
#if defined( CPU_MCXN236VDF )
#define	CARD_SPI	LPSPI3
#elif defined( CPU_MCXN947VDF ) || defined( CPU_MCXA156VLL ) || defined( CPU_MCXA153VLH )
#define	CARD_SPI	LPSPI1
#else
#error "UsbDriveCard: this board is not supported"
#endif

namespace
{
constexpr uint32_t	READ_MS	= 200, WRITE_MS = 600;
constexpr uint8_t	TRIES	= 4;	// of a block that comes out wrong

//	CRC-16 (0x1021) of the data blocks
inline uint32_t crc16( uint32_t crc, uint8_t b )
{
	crc	 = ( crc >> 8 | crc << 8 ) & 0xFFFF;
	crc	^= b;
	crc	^= ( crc & 0xFF ) >> 4;
	crc	^= ( crc << 12 ) & 0xFFFF;
	crc	^= ( crc & 0xFF ) << 5;
	return crc;
}

//	The last byte of a command: CRC-7 (0x09) and a 1
uint8_t crc7( const uint8_t *p, int n )
{
	uint8_t	crc	= 0;

	while ( n-- )
	{
		crc	^= *p++;
		for ( int i = 0; i < 8; i++ )
			crc	= crc & 0x80 ? crc << 1 ^ 0x12 : crc << 1;
	}
	return crc | 1;
}

void sample_late( void )
{
	if ( CARD_SPI->CFGR1 & LPSPI_CFGR1_SAMPLE_MASK )
		return;

	uint32_t	cr	= CARD_SPI->CR;

	CARD_SPI->CR	= cr & ~LPSPI_CR_MEN_MASK;
	CARD_SPI->CFGR1	|= LPSPI_CFGR1_SAMPLE_MASK;
	CARD_SPI->CR	= cr;
}

//	Everything read at the full rate has to come through here, or one byte at a time:
//	with sample_late(), SPI.transfer( buffer, n ) gets the last byte's first bit wrong at 12MHz
//	@return the CRC of what was received, or with SEND of what was sent
template <bool SEND>
uint16_t fast_transfer( uint8_t *data, size_t n )
{
	constexpr uint32_t	FIFO	= 4;

	while ( CARD_SPI->SR & LPSPI_SR_MBF_MASK )
		;
	CARD_SPI->TCR	&= ~( LPSPI_TCR_CONT_MASK | LPSPI_TCR_CONTC_MASK | LPSPI_TCR_RXMSK_MASK | LPSPI_TCR_TXMSK_MASK );
	CARD_SPI->CR	|= LPSPI_CR_RRF_MASK;

	size_t		sent	= 0, got = 0;
	uint32_t	crc	= 0;

	while ( got < n )
	{
		if ( sent < n && sent - got < FIFO && ( CARD_SPI->FSR & LPSPI_FSR_TXCOUNT_MASK ) < FIFO )
		{
			uint8_t	b	= data[ sent++ ];

			CARD_SPI->TDR	= b;
			if ( SEND )
				crc	= crc16( crc, b );
		}
		if ( CARD_SPI->FSR & LPSPI_FSR_RXCOUNT_MASK )
		{
			uint8_t	b	= CARD_SPI->RDR;

			data[ got++ ]	= b;
			if ( !SEND )
				crc	= crc16( crc, b );
		}
	}
	return crc;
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
			    (uint8_t)( argument >> 8 ), (uint8_t)argument, 0 };
	c[ 6 ]	= crc7( c + 1, 5 );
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

//	A block came out wrong. @return AGAIN, false after too many
int UsbDriveCard::again( void )
{
	if ( ++tries < TRIES )
		return AGAIN;
	tries	= 0;
	return false;
}

int UsbDriveCard::read( uint32_t block, uint8_t *data )
{
	if ( settled() == AGAIN )	// a write that failed is sync()'s to tell
		return AGAIN;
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

	uint16_t	sum	= fast_transfer<false>( data, BLOCK );
	uint8_t		crc[ 2 ]	= { 0xFF, 0xFF };

	fast_transfer<false>( crc, sizeof( crc ) );
	if ( sum != ( crc[ 0 ] << 8 | crc[ 1 ] ) )
	{
		stop_stream();
		return again();
	}
	tries		= 0;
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

	bool	ok	= false, wrong = false;

	if ( !command( 24, block_address ? block : block * BLOCK ) )
	{
		uint8_t	t[]	= { 0xFF, 0xFE };	// a gap, the start token
		SPI.transfer( t, sizeof( t ) );
		memcpy( copy, data, BLOCK );

		uint16_t	sum	= fast_transfer<true>( copy, BLOCK );
		uint8_t		crc[ 2 ]	= { (uint8_t)( sum >> 8 ), (uint8_t)sum };

		SPI.transfer( crc, sizeof( crc ) );

		uint8_t		r	= 0xFF;
		uint32_t	t0	= millis();

		while ( ( r = SPI.transfer( 0xFF ) ) == 0xFF && millis() - t0 < READ_MS )
			;
		if ( ( r & 0x1F ) == 0x05 )	// accepted: busy writing it, which is waited for before anything else
		{
			ok		= true;
			busy		= true;
			programming	= true;
			busy_since	= millis();
			tries		= 0;
		}
		else if ( ( r & 0x1F ) == 0x0B )	// the CRC was wrong, and nothing is written. It may be busy all the same
		{
			wrong		= true;
			busy		= true;
			programming	= false;
			busy_since	= millis();
		}
	}
	release();
	return wrong ? again() : ok;
}

//	@return AGAIN while the card is still writing a block, false if it never ends or the card
//	couldn't write it. A few bytes looked at, not waited
int UsbDriveCard::settled( void )
{
	if ( !busy )
		return true;

	select();
	SPI.transfer( 0xFF );	// before the card drives MISO again: not its answer

	uint8_t	r	= 0;

	for ( int i = 0; i < 16 && !r; i++ )
		r	= SPI.transfer( 0xFF );
	if ( !r && millis() - busy_since < WRITE_MS )
	{
		release();
		return AGAIN;
	}

	bool	ok	= r;

	if ( ok && programming )
	{
		//	SEND_STATUS: locked, error, controller error, write protected. The other
		//	bits may be left from reading, as "out of range" is after the last block
		ok	= command( 13, 0 ) == 0;
		ok	= !( SPI.transfer( 0xFF ) & 0x2D ) && ok;
	}
	release();
	busy	= false;
	if ( !ok )
		spoiled	= true;
	return ok;
}

int UsbDriveCard::sync( void )
{
	stop_stream();
	if ( settled() == AGAIN )
		return AGAIN;

	bool	ok	= !spoiled;

	spoiled	= false;
	return ok;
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
	spoiled		= false;
	tries		= 0;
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
		command( 59, 1 );	// the card checks the CRCs too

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
