/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

#include	"arduino_string.h"
#include	"mcu.h"

#include	<cstdio>
#include	<cstring>
#include	<cstdlib>
#include	<cctype>

namespace {

/*
 *  snprintf()/printf() have no format specifier for arbitrary radixes (no
 *  %b for binary, and nothing at all for bases other than 8/10/16) --
 *  matches the identical helper in Print.cpp (duplicated rather than
 *  shared across the two translation units).
 */
void _utoa_radix( unsigned long long value, int base, char *buf, size_t bufsize )
{
	static const char	digits[]	= "0123456789abcdefghijklmnopqrstuvwxyz";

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

// Rounded, as ArduinoCore-avr/ArduinoCore-API's String(double) is: they
// build it on dtostrf(), and so does this, through the same %f
// (platform.txt links the full float printf with -u _printf_float). Sized
// by a first snprintf() pass, so no value is ever cut short. One deliberate
// difference: they pass dtostrf() a width of decimalPlaces + 2, which pads
// String(5.0, 0) to " 5". This gives "5".
void String::_from_double( double value, unsigned char decimalPlaces )
{
	int	len	= snprintf( nullptr, 0, "%.*f", (int)decimalPlaces, value );
	if ( len < 0 )
		len	= 0;

	_alloc_copy( nullptr, (unsigned int)len );
	snprintf( _buf, (size_t)len + 1, "%.*f", (int)decimalPlaces, value );
}

void String::_init( void )
{
	_buf	= nullptr;
	_len	= 0;
}

bool String::_alloc_copy( const char *src, unsigned int len )
{
	char	*newbuf	= new char[ len + 1 ];

	if ( newbuf == nullptr )
		panic( "error @ new, in String" );

	if ( src != nullptr )
		memcpy( newbuf, src, len );
	newbuf[ len ]	= '\0';

	delete[] _buf;
	_buf	= newbuf;
	_len	= len;

	return	true;
}

String::String( void )
{
	_init();
}

String::String( const char *cstr )
{
	_init();
	_alloc_copy( cstr, cstr ? (unsigned int)strlen( cstr ) : 0 );
}

String::String( const String &s )
{
	_init();
	_alloc_copy( s._buf, s._len );
}

String::String( String &&s ) noexcept
{
	_buf	= s._buf;
	_len	= s._len;
	s._buf	= nullptr;
	s._len	= 0;
}

String::String( char c )
{
	_init();
	char	tmp[ 2 ]	= { c, '\0' };
	_alloc_copy( tmp, 1 );
}

String::String( const std::string &s )
{
	_init();
	_alloc_copy( s.c_str(), (unsigned int)s.length() );
}

String::String( const __FlashStringHelper *pstr )
{
	_init();
	// F()-wrapped strings are just regular flash-resident const char* on
	// this platform (see arduino.h) -- the "cast back" is the whole point.
	const char	*cstr	= reinterpret_cast<const char *>( pstr );
	_alloc_copy( cstr, cstr ? (unsigned int)strlen( cstr ) : 0 );
}

String::String( int value, unsigned char base )
{
	_init();
	*this	= String( (long)value, base );
}

String::String( unsigned int value, unsigned char base )
{
	_init();
	*this	= String( (unsigned long)value, base );
}

String::String( long value, unsigned char base )
{
	_init();
	if ( base != 10 )
	{
		*this	= String( (unsigned long)value, base );	// as ArduinoCore-API's ltoa(): a negative number in any other base is its two's complement
		return;
	}

	char	buf[ 34 ];
	snprintf( buf, sizeof(buf), "%ld", value );
	_alloc_copy( buf, (unsigned int)strlen( buf ) );
}

String::String( unsigned long value, unsigned char base )
{
	_init();
	char	buf[ 34 ];
	if ( base == 16 )
		snprintf( buf, sizeof(buf), "%lx", value );
	else if ( base == 8 )
		snprintf( buf, sizeof(buf), "%lo", value );
	else if ( base == 10 )
		snprintf( buf, sizeof(buf), "%lu", value );
	else
		_utoa_radix( (unsigned long long)value, base, buf, sizeof(buf) );
	_alloc_copy( buf, (unsigned int)strlen( buf ) );
}

String::String( long long value, unsigned char base )
{
	_init();
	if ( base != 10 )
	{
		*this	= String( (unsigned long long)value, base );
		return;
	}

	//	Not snprintf()'s %lld: newlib-nano, which the core links, has no long long
	//	in its printf
	char				buf[ 66 ];
	unsigned long long	u	= (unsigned long long)value;

	if ( value < 0 )
	{
		buf[ 0 ]	= '-';
		u			= 0ULL - u;		//	LLONG_MIN too, which -value would overflow
	}
	_utoa_radix( u, 10, buf + ( value < 0 ), sizeof(buf) - ( value < 0 ) );
	_alloc_copy( buf, (unsigned int)strlen( buf ) );
}

String::String( unsigned long long value, unsigned char base )
{
	_init();
	//	Every base by hand, 10/16/8 too: newlib-nano's printf has no %llu, %llx
	//	or %llo. _utoa_radix() here writes lower case, as %llx did
	char	buf[ 66 ];
	_utoa_radix( value, base, buf, sizeof(buf) );
	_alloc_copy( buf, (unsigned int)strlen( buf ) );
}

String::String( float value, unsigned char decimalPlaces )
{
	_init();
	_from_double( (double)value, decimalPlaces );
}

String::String( double value, unsigned char decimalPlaces )
{
	_init();
	_from_double( value, decimalPlaces );
}

String::~String()
{
	delete[] _buf;
}

String& String::operator=( const String &rhs )
{
	if ( this != &rhs )
		_alloc_copy( rhs._buf, rhs._len );
	return	*this;
}

String& String::operator=( String &&rhs ) noexcept
{
	if ( this != &rhs )
	{
		delete[] _buf;
		_buf		= rhs._buf;
		_len		= rhs._len;
		rhs._buf	= nullptr;
		rhs._len	= 0;
	}
	return	*this;
}

String& String::operator=( const char *cstr )
{
	_alloc_copy( cstr, cstr ? (unsigned int)strlen( cstr ) : 0 );
	return	*this;
}

bool String::reserve( unsigned int size )
{
	(void)size;
	return	true;
}

void String::getBytes( unsigned char *buf, unsigned int bufsize ) const
{
	if ( buf == nullptr || bufsize == 0 )
		return;

	unsigned int	n	= ( _len < bufsize - 1 ) ? _len : ( bufsize - 1 );

	memcpy( buf, c_str(), n );
	buf[ n ]	= '\0';
}

void String::toCharArray( char *buf, unsigned int bufsize ) const
{
	getBytes( (unsigned char *)buf, bufsize );
}

bool String::concat( const String &s )
{
	return	concat( s.c_str() );
}

bool String::concat( const char *cstr )
{
	if ( cstr == nullptr )
		return	false;

	unsigned int	addlen	= (unsigned int)strlen( cstr );
	unsigned int	newlen	= _len + addlen;
	char			*newbuf	= new char[ newlen + 1 ];

	if ( newbuf == nullptr )
		panic( "error @ new, in String::concat" );

	if ( _buf != nullptr )
		memcpy( newbuf, _buf, _len );
	memcpy( newbuf + _len, cstr, addlen );
	newbuf[ newlen ]	= '\0';

	delete[] _buf;
	_buf	= newbuf;
	_len	= newlen;

	return	true;
}

bool String::concat( const __FlashStringHelper *pstr )
{
	return	concat( reinterpret_cast<const char *>( pstr ) );
}

bool String::concat( char c )
{
	char	tmp[ 2 ]	= { c, '\0' };
	return	concat( tmp );
}

bool String::concat( int num )         { return	concat( String( num ) ); }
bool String::concat( unsigned int num ){ return	concat( String( num ) ); }
bool String::concat( long num )        { return	concat( String( num ) ); }
bool String::concat( unsigned long num){ return	concat( String( num ) ); }
bool String::concat( long long num )          { return	concat( String( num ) ); }
bool String::concat( unsigned long long num ) { return	concat( String( num ) ); }
bool String::concat( float num )       { return	concat( String( num ) ); }
bool String::concat( double num )      { return	concat( String( num ) ); }

bool String::equals( const String &s ) const
{
	return	equals( s.c_str() );
}

bool String::equals( const char *cstr ) const
{
	if ( cstr == nullptr )
		return	_len == 0;
	return	strcmp( c_str(), cstr ) == 0;
}

bool String::equalsIgnoreCase( const String &s ) const
{
	const char	*a	= c_str();
	const char	*b	= s.c_str();

	while ( *a && *b )
	{
		if ( tolower( (unsigned char)*a ) != tolower( (unsigned char)*b ) )
			return	false;
		a++;
		b++;
	}

	return	*a == *b;
}

int String::compareTo( const String &s ) const
{
	return	strcmp( c_str(), s.c_str() );
}

char String::charAt( unsigned int index ) const
{
	return	( index < _len ) ? _buf[ index ] : '\0';
}

void String::setCharAt( unsigned int index, char c )
{
	if ( index < _len )
		_buf[ index ]	= c;
}

char String::operator[]( unsigned int index ) const
{
	return	charAt( index );
}

char& String::operator[]( unsigned int index )
{
	static char	dummy	= '\0';
	return	( index < _len ) ? _buf[ index ] : dummy;
}

bool String::startsWith( const String &s ) const
{
	return	startsWith( s, 0 );
}

bool String::startsWith( const String &s, unsigned int offset ) const
{
	if ( offset > _len || s._len > ( _len - offset ) )
		return	false;
	return	strncmp( c_str() + offset, s.c_str(), s._len ) == 0;
}

bool String::endsWith( const String &s ) const
{
	if ( s._len > _len )
		return	false;
	return	strcmp( c_str() + ( _len - s._len ), s.c_str() ) == 0;
}

int String::indexOf( char ch, unsigned int fromIndex ) const
{
	if ( fromIndex >= _len )
		return	-1;

	const char	*p	= strchr( c_str() + fromIndex, ch );
	return	p ? (int)( p - c_str() ) : -1;
}

int String::indexOf( const String &s, unsigned int fromIndex ) const
{
	if ( fromIndex >= _len )
		return	( s._len == 0 ) ? (int)_len : -1;

	const char	*p	= strstr( c_str() + fromIndex, s.c_str() );
	return	p ? (int)( p - c_str() ) : -1;
}

int String::lastIndexOf( char ch ) const
{
	const char	*p	= strrchr( c_str(), ch );
	return	p ? (int)( p - c_str() ) : -1;
}

int String::lastIndexOf( const String &s ) const
{
	if ( s._len == 0 || s._len > _len )
		return	-1;

	for ( int i = (int)( _len - s._len ); i >= 0; i-- )
	{
		if ( strncmp( c_str() + i, s.c_str(), s._len ) == 0 )
			return	i;
	}

	return	-1;
}

int String::lastIndexOf( char ch, unsigned int fromIndex ) const
{
	if ( fromIndex >= _len )
		return	-1;

	for ( int i = (int)fromIndex; i >= 0; i-- )
	{
		if ( _buf[ i ] == ch )
			return	i;
	}

	return	-1;
}

int String::lastIndexOf( const String &s, unsigned int fromIndex ) const
{
	if ( s._len == 0 || s._len > _len )
		return	-1;

	if ( fromIndex >= _len )
		fromIndex	= _len - 1;

	unsigned int	last	= _len - s._len;
	int				i		= (int)( fromIndex < last ? fromIndex : last );

	for ( ; i >= 0; i-- )
	{
		if ( strncmp( c_str() + i, s.c_str(), s._len ) == 0 )
			return	i;
	}

	return	-1;
}

String String::substring( unsigned int beginIndex ) const
{
	return	substring( beginIndex, _len );
}

String String::substring( unsigned int beginIndex, unsigned int endIndex ) const
{
	if ( beginIndex > _len )
		beginIndex	= _len;
	if ( endIndex > _len )
		endIndex	= _len;
	if ( beginIndex >= endIndex )
		return	String();

	String	result;
	result._alloc_copy( c_str() + beginIndex, endIndex - beginIndex );
	return	result;
}

void String::replace( char find, char rep )
{
	for ( unsigned int i = 0; i < _len; i++ )
	{
		if ( _buf[ i ] == find )
			_buf[ i ]	= rep;
	}
}

void String::replace( const String &find, const String &rep )
{
	if ( find._len == 0 )
		return;

	String	result;
	unsigned int	i	= 0;

	while ( i < _len )
	{
		if ( _len - i >= find._len && strncmp( c_str() + i, find.c_str(), find._len ) == 0 )
		{
			result.concat( rep );
			i	+= find._len;
		}
		else
		{
			result.concat( _buf[ i ] );
			i++;
		}
	}

	*this	= result;
}

void String::remove( unsigned int index )
{
	remove( index, _len );
}

void String::remove( unsigned int index, unsigned int count )
{
	if ( index >= _len )
		return;

	unsigned int	end	= index + count;
	if ( end > _len || end < index )
		end	= _len;

	String	result	= substring( 0, index );
	result.concat( substring( end ) );
	*this	= result;
}

void String::toUpperCase( void )
{
	for ( unsigned int i = 0; i < _len; i++ )
		_buf[ i ]	= (char)toupper( (unsigned char)_buf[ i ] );
}

void String::toLowerCase( void )
{
	for ( unsigned int i = 0; i < _len; i++ )
		_buf[ i ]	= (char)tolower( (unsigned char)_buf[ i ] );
}

void String::trim( void )
{
	if ( _len == 0 )
		return;

	unsigned int	start	= 0;
	unsigned int	end		= _len;

	while ( start < end && isspace( (unsigned char)_buf[ start ] ) )
		start++;
	while ( end > start && isspace( (unsigned char)_buf[ end - 1 ] ) )
		end--;

	*this	= substring( start, end );
}

long String::toInt( void ) const
{
	return	strtol( c_str(), nullptr, 10 );
}

float String::toFloat( void ) const
{
	return	strtof( c_str(), nullptr );
}

double String::toDouble( void ) const
{
	return	strtod( c_str(), nullptr );
}

String operator+( String lhs, const String &rhs ) { lhs += rhs; return lhs; }
String operator+( String lhs, const char *rhs )    { lhs += rhs; return lhs; }
String operator+( const char *lhs, const String &rhs ) { String s( lhs ); s += rhs; return s; }
String operator+( String lhs, char rhs )           { lhs += rhs; return lhs; }
String operator+( String lhs, const __FlashStringHelper *rhs ) { lhs += rhs; return lhs; }
String operator+( String lhs, int rhs )                 { lhs += rhs; return lhs; }
String operator+( String lhs, unsigned int rhs )        { lhs += rhs; return lhs; }
String operator+( String lhs, long rhs )                { lhs += rhs; return lhs; }
String operator+( String lhs, unsigned long rhs )       { lhs += rhs; return lhs; }
String operator+( String lhs, long long rhs )           { lhs += rhs; return lhs; }
String operator+( String lhs, unsigned long long rhs )  { lhs += rhs; return lhs; }
String operator+( String lhs, float rhs )               { lhs += rhs; return lhs; }
String operator+( String lhs, double rhs )              { lhs += rhs; return lhs; }
