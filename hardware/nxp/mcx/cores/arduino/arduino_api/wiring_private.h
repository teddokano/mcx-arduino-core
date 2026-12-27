/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/** @file wiring_private.h
 *  For libraries that include <wiring_private.h> next to <pins_arduino.h>
 *  (Adafruit_ILI9341, Adafruit_ST7735), and use nothing from it on a chip
 *  that is not an AVR. AVR's cbi()/sbi() are not here: they work on AVR
 *  registers, which this core does not have.
 */

#ifndef MCX_WIRING_PRIVATE_H
#define MCX_WIRING_PRIVATE_H

#include	"Arduino.h"

#endif // !MCX_WIRING_PRIVATE_H
