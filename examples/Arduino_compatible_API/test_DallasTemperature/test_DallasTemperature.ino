/** Test of the DallasTemperature library (Miles Burton's, 4.1.0, from the
 *  Library Manager) on the bundled OneWire.
 *
 *  Wiring: that of test_OneWire: one or more DS18B20 on D2 (VDD to 3V3, GND
 *  to GND, DQ to D2), and one 4.7kohm between DQ and 3V3.
 *
 *  Prints "ALL OK" or "N FAILED". The sensors are left at 12 bits, as they
 *  come from the maker (the library saves the setting in them).
 *
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>

const int LINE = 2;
const int ROUNDS = 10;

OneWire line( LINE );
DallasTemperature sensors( &line );

int fail_count = 0;

void check( const char *label, bool ok ) {
  Serial.print( label );
  Serial.println( ok ? ": OK" : ": FAIL" );
  if ( !ok )
    fail_count++;
}

void checkResolution( int bits, uint32_t longest_ms ) {
  sensors.setResolution( bits );
  uint32_t start = millis();
  int bad = 0;
  for ( int n = 0; n < ROUNDS; n++ ) {
    sensors.requestTemperatures();  // waits until the sensors have it
    for ( int i = 0; i < sensors.getDeviceCount(); i++ ) {
      float celsius = sensors.getTempCByIndex( i );
      if ( celsius < -10 || celsius > 50 )  // -127 is DEVICE_DISCONNECTED_C
        bad++;
      if ( n == ROUNDS - 1 ) {
        Serial.print( "  sensor " );
        Serial.print( i );
        Serial.print( ": " );
        Serial.println( celsius, 4 );
      }
    }
  }
  uint32_t each = ( millis() - start ) / ROUNDS;
  Serial.print( bits );
  Serial.print( " bits, a round takes " );
  Serial.print( each );
  Serial.println( "ms" );
  check( "  10 readings of each: between -10 and 50 degrees C", bad == 0 );
  check( "  a round is not too long", each <= longest_ms );
}

void setup() {
  Serial.begin( 115200 );
  delay( 1500 );
  Serial.println( "=== test_DallasTemperature ===" );

  sensors.begin();
  int count = sensors.getDeviceCount();
  Serial.print( "sensors found: " );
  Serial.print( count );
  Serial.println( " (is that how many are connected?)" );
  check( "begin() finds a sensor", count > 0 );

  if ( count > 0 ) {
    check( "every sensor's VDD is connected", !sensors.isParasitePowerMode() );
    // the conversion (94 and 750ms at most) and 50ms for each sensor's reading
    checkResolution( 9, 100 + 50 * count );
    checkResolution( 12, 760 + 50 * count );
  }

  if ( fail_count == 0 )
    Serial.println( "ALL OK" );
  else {
    Serial.print( fail_count );
    Serial.println( " FAILED" );
  }
}

void loop() {}
