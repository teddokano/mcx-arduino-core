/** Test of the bundled OneWire library (Paul Stoffregen's, with code for
 *  this core).
 *
 *  Wiring: none, for the first part: the pin's own pull-up and pull-down
 *  stand in for the line. With a DS18B20 on D2 (VDD to 3V3, GND to GND, DQ
 *  to D2, and 4.7kohm between DQ and 3V3) it also finds the sensor and
 *  reads the temperature 20 times. More of them go on the same three lines,
 *  with the one resistor: put them side by side, as their temperatures are
 *  compared.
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

const int MAX_DEVICES = 8;
const int ROUNDS = 20;

float celsiusOf( const uint8_t *data ) {
  return (int16_t)( data[ 1 ] << 8 | data[ 0 ] ) / 16.0;
}

void checkSensors() {
  uint8_t rom[ MAX_DEVICES ][ 8 ];
  int count = 0;
  int bad_rom = 0;
  int sensors = 0;  // the DS18B20s, moved to the front of rom[]

  line.reset_search();
  while ( count < MAX_DEVICES && line.search( rom[ count ] ) ) {
    Serial.print( "a device, its ROM code:" );
    for ( int i = 0; i < 8; i++ ) {
      Serial.print( rom[ count ][ i ] < 16 ? " 0" : " " );
      Serial.print( rom[ count ][ i ], HEX );
    }
    Serial.println( rom[ count ][ 0 ] == 0x28 ? "" : " (not a DS18B20)" );
    if ( OneWire::crc8( rom[ count ], 7 ) != rom[ count ][ 7 ] )
      bad_rom++;
    if ( rom[ count ][ 0 ] == 0x28 ) {
      for ( int i = 0; i < 8; i++ ) {  // swap: search() has a copy of its own of the last one
        uint8_t b = rom[ sensors ][ i ];
        rom[ sensors ][ i ] = rom[ count ][ i ];
        rom[ count ][ i ] = b;
      }
      sensors++;
    }
    count++;
  }
  Serial.print( "devices found: " );
  Serial.print( count );
  Serial.println( " (is that how many are connected?)" );
  check( "search() finds a device", count > 0 );
  check( "every ROM code's CRC", bad_rom == 0 );
  int same = 0;
  for ( int i = 0; i < count; i++ )
    for ( int k = 0; k < i; k++ )
      same += memcmp( rom[ i ], rom[ k ], 8 ) == 0;
  check( "no ROM code is found twice", same == 0 );
  if ( sensors == 0 ) {
    Serial.println( "no DS18B20: no temperature" );
    return;
  }

  line.reset();
  line.skip();
  line.write( 0xB4 );  // who has no supply of its own? It answers 0
  check( "every sensor's VDD is connected", line.read_bit() == 1 );

  int bad_crc = 0;
  int bad_value = 0;
  int apart = 0;
  for ( int n = 0; n < ROUNDS; n++ ) {
    line.reset();
    line.skip();
    line.write( 0x44 );  // convert, all of them at once
    delay( 800 );

    float lowest = 1000;
    float highest = -1000;
    for ( int i = 0; i < sensors; i++ ) {
      uint8_t data[ 9 ];
      line.reset();
      line.select( rom[ i ] );
      line.write( 0xBE );  // read the scratchpad
      line.read_bytes( data, 9 );

      if ( OneWire::crc8( data, 8 ) != data[ 8 ] ) {
        bad_crc++;
        continue;
      }
      float celsius = celsiusOf( data );
      if ( celsius < -10 || celsius > 50 )  // 85 is the value before a conversion
        bad_value++;
      lowest = min( lowest, celsius );
      highest = max( highest, celsius );
      if ( n == ROUNDS - 1 ) {
        Serial.print( "temperature: " );
        Serial.println( celsius );
      }
    }
    if ( highest - lowest > 3 )
      apart++;
  }
  check( "20 readings of each: every CRC", bad_crc == 0 );
  check( "20 readings of each: between -10 and 50 degrees C", bad_value == 0 );
  if ( sensors > 1 )
    check( "the sensors agree within 3 degrees", apart == 0 );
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
    checkSensors();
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
