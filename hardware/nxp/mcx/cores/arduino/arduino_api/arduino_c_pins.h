/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/** @file arduino_c_pins.h
 *  The pin numbers arduino_c.h gives a C file: the ones of ArduinoPinNum
 *  (arduino_io.h), which C can't include. arduino_io.cpp checks that they
 *  are the same.
 */

#ifndef MCX_ARDUINO_C_PINS_H
#define MCX_ARDUINO_C_PINS_H

#define	MCX_C_PINS \
	MCX_C_PIN( D0, 0 ) MCX_C_PIN( D1, 1 ) MCX_C_PIN( D2, 2 ) MCX_C_PIN( D3, 3 ) \
	MCX_C_PIN( D4, 4 ) MCX_C_PIN( D5, 5 ) MCX_C_PIN( D6, 6 ) MCX_C_PIN( D7, 7 ) \
	MCX_C_PIN( D8, 8 ) MCX_C_PIN( D9, 9 ) MCX_C_PIN( D10, 10 ) MCX_C_PIN( D11, 11 ) \
	MCX_C_PIN( D12, 12 ) MCX_C_PIN( D13, 13 ) MCX_C_PIN( D18, 14 ) MCX_C_PIN( D19, 15 ) \
	MCX_C_PIN( A0, 16 ) MCX_C_PIN( A1, 17 ) MCX_C_PIN( A2, 18 ) MCX_C_PIN( A3, 19 ) \
	MCX_C_PIN( A4, 20 ) MCX_C_PIN( A5, 21 ) MCX_C_PIN( LEDR, 36 ) MCX_C_PIN( LEDG, 37 ) \
	MCX_C_PIN( LEDB, 38 )

#endif // !MCX_ARDUINO_C_PINS_H
