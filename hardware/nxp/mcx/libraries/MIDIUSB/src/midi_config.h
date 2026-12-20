/*
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

#ifndef MCX_MIDI_CONFIG_H
#define MCX_MIDI_CONFIG_H

#define	CFG_TUD_MIDI		1
// 16 events each way at full speed, 128 at high speed: one packet
#define	CFG_TUD_MIDI_RX_BUFSIZE	( TUD_OPT_HIGH_SPEED ? 512 : 64 )
#define	CFG_TUD_MIDI_TX_BUFSIZE	CFG_TUD_MIDI_RX_BUFSIZE

#endif	// !MCX_MIDI_CONFIG_H
