/** Test of the bundled OneWire library (Paul Stoffregen's, with code for
 *  this core).
 *
 *  Wiring: none, for the first part: the pin's own pull-up and pull-down
 *  stand in for the line. With a DS18B20 on D2 (VDD to 3V3, GND to GND, DQ
 *  to D2, and 4.7kohm between DQ and 3V3) it also finds the sensor and
 *  reads the temperature 20 times.
 *
 *  Prints "ALL OK" or "N FAILED".
 *
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

#include <Arduino.h>
#include <OneWire.h>

const int LINE = 2;

OneWire line( LINE );  // global, as sketches have it: set up before setup()

int fail_count = 0;

void check( const char *label, bool ok ) {
  Serial.print( label );
  Serial.println( ok ? ": OK" : ": FAIL" );
  if ( !ok )
    fail_count++;
}

void checkWithoutSensor( bool pulled_up ) {
  if ( !pulled_up ) {
    pinMode( LINE, INPUT_PULLDOWN );
    delay( 1 );
    check( "a line held low: reset() gives 0", line.reset() == 0 );
    check( "a line held low: read() gives 0x00", line.read() == 0x00 );
    line.write_bit( 1 );
    check( "write_bit() leaves the line driven high", digitalRead( LINE ) == HIGH );
    line.depower();
    delayMicroseconds( 100 );
    check( "depower() lets go of the line", digitalRead( LINE ) == LOW );
  }

  pinMode( LINE, INPUT_PULLUP );
  delay( 1 );
  int wrong = 0;
  for ( int i = 0; i < 100; i++ )
    wrong += line.read() != 0xFF;
  check( "a line let go: read() gives 0xFF, 100 times", wrong == 0 );

  uint32_t start = micros();
  for ( int i = 0; i < 100; i++ )
    line.read_bit();
  uint32_t slot = ( micros() - start ) / 100;
  Serial.print( "a read slot takes " );
  Serial.print( slot );
  Serial.println( "us" );
  check( "a read slot is 60 to 80us", 60 <= slot && slot <= 80 );

  // the example in Maxim's application note 27
  const uint8_t rom[ 8 ] = { 0x02, 0x1C, 0xB8, 0x01, 0x00, 0x00, 0x00, 0xA2 };
  check( "crc8()", OneWire::crc8( rom, 7 ) == rom[ 7 ] );
  check( "crc16()", OneWire::crc16( (const uint8_t *)"123456789", 9 ) == 0xBB3D );
}

void checkSensor() {
  uint8_t rom[ 8 ];
  line.reset_search();
  bool found = line.search( rom );
  check( "search() finds a device", found );
  if ( !found )
    return;

  Serial.print( "its ROM code:" );
  for ( int i = 0; i < 8; i++ ) {
    Serial.print( rom[ i ] < 16 ? " 0" : " " );
    Serial.print( rom[ i ], HEX );
  }
  Serial.println();
  check( "the ROM code's CRC", OneWire::crc8( rom, 7 ) == rom[ 7 ] );
  if ( rom[ 0 ] != 0x28 ) {
    Serial.println( "not a DS18B20: no temperature" );
    return;
  }

  int bad_crc = 0;
  int bad_value = 0;
  float celsius = 0;
  for ( int i = 0; i < 20; i++ ) {
    line.reset();
    line.select( rom );
    line.write( 0x44 );  // convert
    delay( 800 );

    uint8_t data[ 9 ];
    line.reset();
    line.select( rom );
    line.write( 0xBE );  // read the scratchpad
    line.read_bytes( data, 9 );

    if ( OneWire::crc8( data, 8 ) != data[ 8 ] )
      bad_crc++;
    celsius = (int16_t)( data[ 1 ] << 8 | data[ 0 ] ) / 16.0;
    if ( celsius < -10 || celsius > 50 )  // 85 is the value before a conversion
      bad_value++;
  }
  Serial.print( "temperature: " );
  Serial.println( celsius );
  check( "20 readings: every CRC", bad_crc == 0 );
  check( "20 readings: between -10 and 50 degrees C", bad_value == 0 );
}

void setup() {
  Serial.begin( 115200 );
  delay( 1500 );
  Serial.println( "=== test_OneWire ===" );

  pinMode( LINE, INPUT_PULLDOWN );
  delay( 1 );
  bool pulled_up = digitalRead( LINE ) == HIGH;
  checkWithoutSensor( pulled_up );

  if ( line.reset() )
    checkSensor();
  else
    Serial.println( "no 1-Wire device on D2: its part is left out" );

  if ( fail_count == 0 )
    Serial.println( "ALL OK" );
  else {
    Serial.print( fail_count );
    Serial.println( " FAILED" );
  }
}

void loop() {}
