/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

/** @file avr/interrupt.h
 *  cli() and sei(), for AVR code that includes <avr/interrupt.h> only for
 *  them. ISR() is left out on purpose: its vectors (TIMER1_COMPA_vect and
 *  the like) are the AVR's own timers and pins, so a sketch that uses it
 *  fails to build instead of never being called.
 */

#ifndef MCX_AVR_INTERRUPT_H
#define MCX_AVR_INTERRUPT_H

/** Interrupts off, as noInterrupts() */
#define	cli()	__asm volatile ( "cpsid i" ::: "memory" )
/** Interrupts on, as interrupts() */
#define	sei()	__asm volatile ( "cpsie i" ::: "memory" )

#endif // !MCX_AVR_INTERRUPT_H
