/*  The C half of test_library_headers: Arduino.h in a .c file, as font
 *  tables and C protocol libraries include it.
 */

#include <Arduino.h>

static const uint8_t glyph[] PROGMEM = { B00111100, B01111110 };

static volatile int count;
static void on_change( void ) { count = count + 1; }

int c_binary_constants( void ) {
  return pgm_read_byte( &glyph[ 0 ] ) == 0x3C && pgm_read_byte( &glyph[ 1 ] ) == 0x7E;
}

int c_macros( void ) {
  byte b = 0;
  bitSet( b, 3 );
  return b == 8 && highByte( 0x1234 ) == 0x12 && constrain( 12, 0, 10 ) == 10 &&
         min( 3, 4 ) == 3 && max( 3, 4 ) == 4 && map( 5, 0, 10, 0, 100 ) == 50;
}

int c_pull_up( int pin ) {
  pinMode( pin, INPUT_PULLUP );
  delay( 1 );
  if ( digitalRead( pin ) != HIGH )
    return 0;
  pinMode( pin, INPUT_PULLDOWN );
  delay( 1 );
  return digitalRead( pin ) == LOW;
}

int c_led( int level ) {
  pinMode( LED_BUILTIN, OUTPUT );
  digitalWrite( LED_BUILTIN, level );
  return digitalRead( LED_BUILTIN ) == level;
}

/* the pin's own level changes raise its interrupt */
int c_interrupts( int pin ) {
  pinMode( pin, OUTPUT );
  digitalWrite( pin, LOW );
  count = 0;
  attachInterrupt( digitalPinToInterrupt( pin ), on_change, CHANGE );
  digitalWrite( pin, HIGH );
  delayMicroseconds( 100 );
  digitalWrite( pin, LOW );
  delayMicroseconds( 100 );
  noInterrupts();
  int seen = count;
  interrupts();
  detachInterrupt( digitalPinToInterrupt( pin ) );
  digitalWrite( pin, HIGH );
  delayMicroseconds( 100 );
  return seen == 2 && count == 2;
}

unsigned long c_time_ms( void ) {
  unsigned long ms = millis(), us = micros();
  delay( 20 );
  us = micros() - us;
  ms = millis() - ms;
  return ( us / 1000 > ms + 1 || ms > us / 1000 + 1 ) ? 0 : ms;
}

int c_text( void ) {
  char s[ 16 ];
  if ( strcmp( itoa( -12, s, 10 ), "-12" ) != 0 )
    return 0;
  return strcmp( dtostrf( 1.5, 6, 2, s ), "  1.50" ) == 0;
}

/* data and clock on pins of their own; the pull-up gives all ones */
int c_shift( int pin ) {
  pinMode( pin, INPUT_PULLUP );
  pinMode( D3, OUTPUT );
  delay( 1 );
  shiftOut( D3, D3, MSBFIRST, 0x55 );
  return shiftIn( pin, D3, MSBFIRST ) == 0xFF;
}
