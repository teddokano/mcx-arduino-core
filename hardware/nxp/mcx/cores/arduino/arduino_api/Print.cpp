/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

#include	"Print.h"

#include	<cmath>
#include	<cstdio>
#include	<cstring>

// ---- write() ----

size_t Print::write( const uint8_t *buffer, size_t size )
{
	size_t	n	= 0;

	while ( size-- )
		n	+= write( *buffer++ );

	return	n;
}

size_t Print::write( const char *buffer, size_t size )
{
	return	write( (const uint8_t *)buffer, size );
}

size_t Print::write( const char *str )
{
	return	str ? write( (const uint8_t *)str, strlen( str ) ) : 0;
}

// ---- print overloads ----

namespace {

/*
 *  snprintf()/printf() have no format specifier for arbitrary radixes (no
 *  %b for binary, and nothing at all for bases other than 8/10/16), so
 *  BIN -- and any other non-DEC/HEX/OCT base a sketch might pass, matching
 *  real Arduino's support for any radix 2-36 -- has to be hand-converted.
 *  Digits past 9 are upper case, in HEX too, as AVR's Print writes them
 *  (String(n, HEX) stays lower case, as AVR's does). Also as AVR's: a
 *  negative number in a base other than DEC is written as its two's
 *  complement, and base 0 writes the number as one byte.
 */
void _utoa_radix( unsigned long long value, int base, char *buf, size_t bufsize )
{
	static const char	digits[]	= "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";

	if ( base < 2 || base > 36 )
		base	= 10;

	char	tmp[ 66 ];
	int		i	= 0;

	if ( value == 0 )
		tmp[ i++ ]	= '0';

	while ( value > 0 && i < (int)sizeof(tmp) - 1 )
	{
		tmp[ i++ ]	= digits[ value % (unsigned)base ];
		value		/= (unsigned)base;
	}

	size_t	j	= 0;
	while ( i > 0 && j < bufsize - 1 )
		buf[ j++ ]	= tmp[ --i ];
	buf[ j ]	= '\0';
}

}	// namespace

size_t Print::print( const char *s )
{
	return	write( s );
}

size_t Print::print( char c )
{
	return	write( (uint8_t)c );
}

size_t Print::_print_num( long n, int base )
{
	if ( base == 0 )
		return	write( (uint8_t)n );
	if ( base != DEC )
		return	_print_unum( (unsigned long)n, base );	// as AVR: a negative number in any other base is its two's complement

	char	buf[ 34 ];
	snprintf( buf, sizeof(buf), "%ld", n );
	return	print( buf );
}

size_t Print::_print_unum( unsigned long n, int base )
{
	if ( base == 0 )
		return	write( (uint8_t)n );

	char	buf[ 34 ];
	if ( base == DEC )
		snprintf( buf, sizeof(buf), "%lu", n );
	else if ( base == HEX )
		snprintf( buf, sizeof(buf), "%lX", n );
	else if ( base == OCT )
		snprintf( buf, sizeof(buf), "%lo", n );
	else
		_utoa_radix( (unsigned long long)n, base, buf, sizeof(buf) );
	return	print( buf );
}

size_t Print::_print_num64( long long n, int base )
{
	if ( base == 0 )
		return	write( (uint8_t)n );
	if ( base != DEC )
		return	_print_unum64( (unsigned long long)n, base );

	//	Not snprintf()'s %lld: newlib-nano, which the core links, has no long long
	//	in its printf
	char				buf[ 66 ];
	unsigned long long	u	= (unsigned long long)n;

	if ( n < 0 )
	{
		buf[ 0 ]	= '-';
		u			= 0ULL - u;		//	LLONG_MIN too, which -n would overflow
	}
	_utoa_radix( u, DEC, buf + ( n < 0 ), sizeof(buf) - ( n < 0 ) );
	return	print( buf );
}

size_t Print::_print_unum64( unsigned long long n, int base )
{
	if ( base == 0 )
		return	write( (uint8_t)n );

	//	Every base by hand, DEC/HEX/OCT too: newlib-nano's printf has no %llu,
	//	%llX or %llo. _utoa_radix() writes HEX in upper case, as %llX did
	char	buf[ 66 ];
	_utoa_radix( n, base, buf, sizeof(buf) );
	return	print( buf );
}

size_t Print::print( int n, int base )                { return _print_num( n, base ); }
size_t Print::print( unsigned int n, int base )        { return _print_unum( n, base ); }
size_t Print::print( long n, int base )                { return _print_num( n, base ); }
size_t Print::print( unsigned long n, int base )       { return _print_unum( n, base ); }
size_t Print::print( long long n, int base )           { return _print_num64( n, base ); }
size_t Print::print( unsigned long long n, int base )  { return _print_unum64( n, base ); }

size_t Print::print( double n, int digits )
{
	return	_print_double( n, digits );
}

size_t Print::print( const std::string &s )  { return write( s.c_str(), s.length() ); }
size_t Print::print( std::string_view s )
{
	size_t	n	= 0;
	for ( char c : s )
		n	+= write( (uint8_t)c );
	return	n;
}
size_t Print::print( const String &s )        { return write( s.c_str(), s.length() ); }
size_t Print::print( const __FlashStringHelper *pstr )
{
	return	print( reinterpret_cast<const char *>( pstr ) );
}

size_t Print::print( const Printable &p )
{
	return	p.printTo( *this );
}

// ---- println overloads ----

size_t Print::println( void )                        { return print( "\r\n" ); }
size_t Print::println( const char *s )               { size_t n = print(s); return n + println(); }
size_t Print::println( char c )                      { size_t n = print(c); return n + println(); }
size_t Print::println( int n, int base )             { size_t r = print(n, base); return r + println(); }
size_t Print::println( unsigned int n, int base )    { size_t r = print(n, base); return r + println(); }
size_t Print::println( long n, int base )            { size_t r = print(n, base); return r + println(); }
size_t Print::println( unsigned long n, int base )   { size_t r = print(n, base); return r + println(); }
size_t Print::println( long long n, int base )       { size_t r = print(n, base); return r + println(); }
size_t Print::println( unsigned long long n, int base ) { size_t r = print(n, base); return r + println(); }
size_t Print::println( double n, int digits )        { size_t r = print(n, digits); return r + println(); }
size_t Print::println( const std::string &s )        { size_t n = print(s); return n + println(); }
size_t Print::println( std::string_view s )          { size_t n = print(s); return n + println(); }
size_t Print::println( const String &s )              { size_t n = print(s); return n + println(); }
size_t Print::println( const __FlashStringHelper *pstr ) { size_t n = print(pstr); return n + println(); }
size_t Print::println( const Printable &p )               { size_t n = print(p); return n + println(); }

// ---- helpers ----

// Written to give the same output as ArduinoCore-avr/ArduinoCore-API's
// printFloat(), not copied from it: rounded to `digits` places by adding
// half of the last place before truncating, no decimal point when digits is
// 0, and "nan"/"inf"/"ovf" where the integer part won't fit 32 bits.
size_t Print::_print_double( double val, int digits )
{
	if ( std::isnan( val ) )
		return	print( "nan" );
	if ( std::isinf( val ) )
		return	print( "inf" );
	if ( val > 4294967040.0 || val < -4294967040.0 )
		return	print( "ovf" );

	if ( digits < 0 )
		digits	= 0;

	size_t	bytes	= 0;

	if ( val < 0.0 ) { bytes += write( '-' ); val = -val; }

	double	rounding	= 0.5;
	for ( int i = 0; i < digits; i++ )
		rounding	/= 10.0;
	val	+= rounding;

	unsigned long	integer	= (unsigned long)val;
	double			frac	= val - (double)integer;
	bytes	+= print( integer );

	if ( digits > 0 )
		bytes	+= write( '.' );

	for ( int i = 0; i < digits; i++ )
	{
		frac	*= 10;
		int	d	= (int)frac;
		bytes	+= write( (uint8_t)('0' + d) );
		frac	-= d;
	}

	return	bytes;
}
