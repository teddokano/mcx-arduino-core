/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

#include	"arduino_serial.h"

// Captured here, before arduino_io.h's #include below redefines MB_TX/MB_RX
// as small Arduino-renumbered indices (they're part of its
// ARDUINO_PIN_RENUMBERING table, unlike USBTX/USBRX). Serial1 needs the raw
// r01lib io.h physical-pin values Serial::resolve_pins()'s s_pinMap[]
// actually matches against -- passing the renumbered ones through
// unconditionally panic()s ("unsupported TX/RX pin combination") at
// static-init time, before setup() even runs (confirmed on real hardware).
#ifdef	CPU_MCXN947VDF
constexpr int	SERIAL1_TX_PIN	= MB_TX;
constexpr int	SERIAL1_RX_PIN	= MB_RX;
#endif

// The same for Serial on FRDM-MCXC444: its USB serial is D0/D1's own
// LPUART0, so r01lib's io.h defines USBTX/USBRX as D1/D0, which the
// renumbering below would turn into 1 and 0.
#if defined( CPU_MCXC444VLH )
constexpr int	SERIAL_TX_PIN	= USBTX;
constexpr int	SERIAL_RX_PIN	= USBRX;
#endif

#include	"arduino_io.h"

void SerialClass::begin( unsigned long baud, uint16_t config )
{
	int		bits	= 0;
	Parity	parity	= Forced0;	// anything format() refuses
	int		stop	= 0;

	switch ( config & SERIAL_DATA_MASK )
	{
		case SERIAL_DATA_7:	bits	= 7;	break;
		case SERIAL_DATA_8:	bits	= 8;	break;
	}
	switch ( config & SERIAL_PARITY_MASK )
	{
		case SERIAL_PARITY_NONE:	parity	= None;	break;
		case SERIAL_PARITY_EVEN:	parity	= Even;	break;
		case SERIAL_PARITY_ODD:		parity	= Odd;	break;
	}
	switch ( config & SERIAL_STOP_BIT_MASK )
	{
		case SERIAL_STOP_BIT_1:	stop	= 1;	break;
		case SERIAL_STOP_BIT_2:	stop	= 2;	break;
	}

	apply_pin_mux();
	format( bits, parity, stop );	// panic()s on anything left unset above
	this->baud( (int)baud );
	attach( []{}, RxIrq );
}

// Global Arduino-compatible Serial instance(s) (no heap, directly inherit
// r01lib Serial)
// Serial:  USB-bridged UART (USBTX/USBRX, not part of the pin-renumbering table)
#if defined( CPU_MCXC444VLH )
SerialClass	Serial(  SERIAL_TX_PIN, SERIAL_RX_PIN );
#else
SerialClass	Serial(  USBTX, USBRX );
#endif

#ifdef	CPU_MCXN947VDF
// Serial1 (D0/D1 hardware UART) is intentionally NOT supported on this board:
// D0/D1's only UART-capable alt-function is FC2_P2/FC2_P3, the same FlexComm2
// instance Wire already uses for I2C -- a FlexComm can only be one peripheral
// mode at a time, so the two can't coexist in a sketch. See
// variants/frdm_mcxn947/README.md for the full writeup.
//
// Serial1 IS supported on the MikroBus header instead (MB_TX/MB_RX, physical
// P1_17/P1_16) via FC5_P1/FC5_P0 -> LPUART5 -- a FlexComm instance nothing
// else on this board claims. These are the same physical pins as I3C_SDA/
// I3C_SCL (used by Wire1) and are also plain GPIO-capable; pinMode()
// explicitly reclaims ALT0 on every call and Wire1/Serial1's begin() each
// explicitly set their own ALT, so all three switch cleanly on the same two
// pins (just not simultaneously).
SerialClass	Serial1( SERIAL1_TX_PIN, SERIAL1_RX_PIN );
#elif defined( CPU_MCXA153VLH )
// Serial1: hardware UART on D0(RX)/D1(TX) -- arduino_pin_by_number[] converts
//          the renumbered D0/D1 indices back to the raw physical pin macros
//          Serial::resolve_pins() expects (same trick pinMode()/digitalWrite()
//          use).
SerialClass	Serial1( arduino_pin_by_number[ D1 ], arduino_pin_by_number[ D0 ] );
#elif defined( CPU_MCXA156VLL )
// Serial1: hardware UART on D0(RX)/D1(TX) (LPUART2), as on FRDM-MCXA153.
// Serial2: the MikroBus UART (MB_TX/MB_RX, LPUART1). This board's only one
//          with a Serial2: on FRDM-MCXA153 the MikroBus UART pins reach
//          only the same LPUART2 as D0/D1, and on FRDM-MCXN947 they are
//          Serial1.
SerialClass	Serial1( arduino_pin_by_number[ D1 ], arduino_pin_by_number[ D0 ] );
SerialClass	Serial2( arduino_pin_by_number[ MB_TX ], arduino_pin_by_number[ MB_RX ] );
#elif defined( CPU_MCXN236VDF )
// Serial1: hardware UART on D0(RX)/D1(TX), LPUART2. The MikroBus UART is
//          these same two pins, so there is no Serial2. LP_FLEXCOMM2 is
//          also Wire1's LPI2C2, and runs both at once (Serial.cpp).
SerialClass	Serial1( arduino_pin_by_number[ D1 ], arduino_pin_by_number[ D0 ] );
#elif defined( CPU_MCXC444VLH )
// No Serial1: Serial is LPUART0, which is both the USB serial and D0/D1, as
// on UNO R3. The MikroBus UART (LPUART1) is on Wire's D18/D19, and the other
// UART (UART2, D2/D9) isn't an LPUART.
#else
#error "arduino_serial.cpp: say where this board's Serial1 is"
#endif
