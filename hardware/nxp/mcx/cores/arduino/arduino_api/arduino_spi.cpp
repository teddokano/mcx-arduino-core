/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

#include	"r01lib.h"

// r01lib の SPI クラスを別名で退避（arduino_spi.h で SPIClass SPI を宣言するため）
using r01libSPI = SPI;

#include	"arduino_spi.h"

SPISettings::SPISettings( uint32_t freq, int order, int mode ) : clock( freq ), bitOrder( order ), dataMode( mode )
{
}

SPIClass::SPIClass( int mosi, int miso, int sclk, int cs ) : _mosi( mosi ), _miso( miso ), _sclk( sclk ), _cs( cs )
{
}

void SPIClass::begin( void )
{
	if ( !spi )
		spi	= new r01libSPI( _mosi, _miso, _sclk, _cs );
}

void SPIClass::end( void )
{
	delete spi;
	spi			= nullptr;
	_last_clock	= 0;
	_last_mode	= -1;
	_last_order	= -1;
}

void	SPIClass::beginTransaction( SPISettings settings )
{
	if ( settings.clock != _last_clock )
	{
		spi->frequency( settings.clock );
		_last_clock	= settings.clock;
	}
	if ( settings.dataMode != _last_mode )
	{
		spi->mode( settings.dataMode );
		_last_mode	= settings.dataMode;
	}
	if ( settings.bitOrder != _last_order )
	{
		spi->bit_order( (uint8_t)settings.bitOrder );
		_last_order	= settings.bitOrder;
	}
}

void SPIClass::endTransaction( void )
{
}

uint8_t SPIClass::transfer( uint8_t data )
{
	return spi->transfer_byte( data );
}

uint16_t SPIClass::transfer16( uint16_t data )
{
	union { uint16_t val; struct { uint8_t lo; uint8_t hi; } b; } t;

	t.val	= data;

	// MSBFIRST: high byte goes out first on the wire; LSBFIRST: low byte first
	if ( _last_order == MSBFIRST )
	{
		t.b.hi	= transfer( t.b.hi );
		t.b.lo	= transfer( t.b.lo );
	}
	else
	{
		t.b.lo	= transfer( t.b.lo );
		t.b.hi	= transfer( t.b.hi );
	}

	return	t.val;
}

void SPIClass::transfer( void *buf, size_t count )
{
	txrx( static_cast<uint8_t *>( buf ), count );
}

void SPIClass::setBitOrder( uint8_t order )
{
	if ( !spi )
		begin();

	spi->bit_order( order );
	_last_order	= order;
}

void SPIClass::setDataMode( uint8_t mode )
{
	if ( !spi )
		begin();

	spi->mode( mode );
	_last_mode	= mode;
}

void SPIClass::setClockDivider( uint8_t divider )
{
	if ( !spi )
		begin();

	uint32_t	div;

	switch ( divider )
	{
		case SPI_CLOCK_DIV2:	div	= 2;	break;
		case SPI_CLOCK_DIV4:	div	= 4;	break;
		case SPI_CLOCK_DIV8:	div	= 8;	break;
		case SPI_CLOCK_DIV16:	div	= 16;	break;
		case SPI_CLOCK_DIV32:	div	= 32;	break;
		case SPI_CLOCK_DIV64:	div	= 64;	break;
		case SPI_CLOCK_DIV128:	div	= 128;	break;
		default:				div	= 4;	break;
	}

	uint32_t	freq	= spi->clock_freq() / div;

	spi->frequency( freq );
	_last_clock	= freq;
}

void SPIClass::txrx( uint8_t *data, size_t size )
{
	// Chunked through a fixed-size stack buffer rather than a single
	// size-sized one -- a caller-supplied count has no compile-time bound,
	// and CS stays under the sketch's own digitalWrite() control across
	// this whole call (see SPIClass's header comment), so splitting into
	// multiple back-to-back r01lib write() calls is transparent to the bus.
	static constexpr size_t	READ_BUFFER_SIZE	= 128;

	uint8_t	r_data[ READ_BUFFER_SIZE ];

	while ( size > 0 )
	{
		size_t	chunk	= size < READ_BUFFER_SIZE ? size : READ_BUFFER_SIZE;

		spi->write( data, r_data, (int)chunk );
		memcpy( data, r_data, chunk );

		data	+= chunk;
		size	-= chunk;
	}
}

SPIClass	SPI;
#if !defined( CPU_MCXN236VDF ) && !defined( CPU_MCXC444VLH )
SPIClass	SPI1( MB_MOSI, MB_MISO, MB_SCK, MB_CS );
#endif	// FRDM-MCXN236's MikroBus SPI is SPI's own lines, with CS on D18, and
	// FRDM-MCXC444's is SPI's own D10-D13
