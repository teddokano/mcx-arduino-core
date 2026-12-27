/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

#include	"r01lib.h"
#include	"arduino_shared_timer.h"

extern "C" {
#if defined( CPU_MCXC444VLH )
#include	"fsl_tpm.h"
#else
#include	"fsl_ctimer.h"
#endif
#include	"fsl_clock.h"
}

namespace {

void		(* volatile callbacks[ shared_timer::CHANNELS ])( void )	= {};
bool		ready			= false;
uint32_t	clock_khz		= 0;
uint32_t	margin_ticks	= 0;	// 10us: how far ahead a late match is set
uint32_t	guard_ticks		= 0;	// 2us: closer than this, a match may be missed

#if defined( CPU_MCXC444VLH )

#define	SHARED_IRQn			TPM2_IRQn

void hw_init( void )
{
	//	IRC48M, which PwmOut picks for TPM0 and TPM1 too: the choice is
	//	one for all three. Divided by 32 to 1.5MHz, for 43.7ms a turn
	CLOCK_SetTpmClock( 1u );

	tpm_config_t	cfg;

	TPM_GetDefaultConfig( &cfg );
	cfg.prescale	= kTPM_Prescale_Divide_32;
	TPM_Init( TPM2, &cfg );

	clock_khz	= CLOCK_GetFreq( kCLOCK_McgIrc48MClk ) / 32u / 1000u;

	TPM2->MOD	= shared_timer::COUNT_MASK;

	for ( int ch = 0; ch < shared_timer::CHANNELS; ch++ )
		TPM2->CONTROLS[ ch ].CnSC	= TPM_CnSC_MSA_MASK;	// software compare: no pin

	TPM_StartTimer( TPM2, kTPM_SystemClock );
}

void hw_set_match( int ch, uint32_t t )
{
	TPM2->CONTROLS[ ch ].CnV	= t;	// in output compare, on the next count after the write
}

void hw_clear_flag( int ch )
{
	TPM2->STATUS	= TPM_STATUS_CH0F_MASK << ch;
}

bool hw_flag( int ch )
{
	return	TPM2->STATUS & ( TPM_STATUS_CH0F_MASK << ch );
}

//	Written whole, not read and changed: writing the flag back would clear it
void hw_interrupt( int ch, bool on )
{
	TPM2->CONTROLS[ ch ].CnSC	= TPM_CnSC_MSA_MASK | ( on ? TPM_CnSC_CHIE_MASK : 0u );
}

bool hw_interrupt_on( int ch )
{
	return	TPM2->CONTROLS[ ch ].CnSC & TPM_CnSC_CHIE_MASK;
}

#else

#if defined( CPU_MCXN947VDF )
#define	SHARED_CTIMER		CTIMER3		// CTIMER2 is MCXEthernet's
#define	SHARED_CTIMER_INDEX	3u
#define	SHARED_IRQn			CTIMER3_IRQn
#define	SHARED_CLOCK_ATTACH	kFRO_HF_to_CTIMER3
#elif defined( CPU_MCXA153VLH ) || defined( CPU_MCXA156VLL ) || defined( CPU_MCXN236VDF )
#define	SHARED_CTIMER		CTIMER2
#define	SHARED_CTIMER_INDEX	2u
#define	SHARED_IRQn			CTIMER2_IRQn
#define	SHARED_CLOCK_ATTACH	kFRO_HF_to_CTIMER2
#else
#error "arduino_shared_timer.cpp: pick the timer for pins without PWM on this chip"
#endif

void set_divider( uint32_t div )
{
#if defined( CPU_MCXN947VDF )
	CLOCK_SetClkDiv( kCLOCK_DivCtimer3Clk, div );
#elif defined( CPU_MCXN236VDF )
	CLOCK_SetClkDiv( kCLOCK_DivCtimer2Clk, div );
#elif defined( CPU_MCXA153VLH ) || defined( CPU_MCXA156VLL )
	CLOCK_SetClockDiv( kCLOCK_DivCTIMER2, div );
#else
#error "arduino_shared_timer.cpp: set the timer's clock divider for this chip"
#endif
}

void on_match( uint32_t flags );	// below
ctimer_callback_t	sdk_callback[]	= { on_match };

void hw_init( void )
{
	//	As TimerOne's CTIMER1: FRO_HF, which the core clock comes from too,
	//	divided to 12MHz
	CLOCK_AttachClk( SHARED_CLOCK_ATTACH );
	set_divider( 1u );
	set_divider( CLOCK_GetCTimerClkFreq( SHARED_CTIMER_INDEX ) / 12000000u );

	ctimer_config_t	cfg;

	CTIMER_GetDefaultConfig( &cfg );
	CTIMER_Init( SHARED_CTIMER, &cfg );

	clock_khz	= CLOCK_GetCTimerClkFreq( SHARED_CTIMER_INDEX ) / 1000u;

	CTIMER_RegisterCallBack( SHARED_CTIMER, sdk_callback, kCTIMER_SingleCallback );

	SHARED_CTIMER->MCR	= 0;	// counts freely, no interrupt yet
	CTIMER_StartTimer( SHARED_CTIMER );
}

void hw_set_match( int ch, uint32_t t )
{
	SHARED_CTIMER->MR[ ch ]	= t;
}

//	IR's match flags and MCR's fields go by channel: one bit, and three
void hw_clear_flag( int ch )
{
	SHARED_CTIMER->IR	= CTIMER_IR_MR0INT_MASK << ch;
}

void hw_interrupt( int ch, bool on )
{
	uint32_t	mask	= CTIMER_MCR_MR0I_MASK << ( 3 * ch );

	if ( on )
		SHARED_CTIMER->MCR	|= mask;
	else
		SHARED_CTIMER->MCR	&= ~mask;
}

bool hw_interrupt_on( int ch )
{
	return	SHARED_CTIMER->MCR & ( CTIMER_MCR_MR0I_MASK << ( 3 * ch ) );
}

#endif

}	// namespace

namespace shared_timer {

uint32_t now( void )
{
#if defined( CPU_MCXC444VLH )
	return	TPM2->CNT & COUNT_MASK;
#else
	return	SHARED_CTIMER->TC;
#endif
}

uint32_t us_to_ticks( uint32_t us )
{
	return	us * clock_khz / 1000u;
}

void begin( Channel ch, void (*callback)( void ) )
{
	callbacks[ ch ]	= callback;

	if ( ready )
		return;

	hw_init();
	margin_ticks	= us_to_ticks( 10u );	// once: the Cortex-M0+ divides in software
	guard_ticks		= us_to_ticks( 2u );
	ready			= true;

	NVIC_ClearPendingIRQ( SHARED_IRQn );
	NVIC_EnableIRQ( SHARED_IRQn );
}

uint32_t schedule( Channel ch, uint32_t t )
{
	t	&= COUNT_MASK;
	hw_clear_flag( ch );	// left by a match while the interrupt was off
	hw_set_match( ch, t );

	//	A match already passed, or too close to set safely, would wait for
	//	the counter to come round again (6 minutes on CTIMER): run late
	//	instead. The flag, if any, is that passed match's
	if ( !after( t, now() + guard_ticks ) )
	{
		t	= ( now() + margin_ticks ) & COUNT_MASK;
		hw_set_match( ch, t );
		hw_clear_flag( ch );
	}

	return	t;
}

void enable( Channel ch )
{
	hw_interrupt( ch, true );
}

void disable( Channel ch )
{
	hw_interrupt( ch, false );
	hw_clear_flag( ch );
}

}	// namespace shared_timer

//	The interrupt. The core is linked whole into every sketch, so a function
//	named CTIMER2_IRQHandler (or TPM2_IRQHandler) here would stop a sketch that
//	has one of its own from linking. The startup code's are weak and call the
//	..._DriverIRQHandler: the SDK's on a CTIMER, which clears the flags and calls
//	the function hw_init() gave it, and this file's on the TPM
//
//	A channel's flag counts only while its interrupt is on: on the TPM it sets
//	on every match either way
#if defined( CPU_MCXC444VLH )

extern "C" void TPM2_DriverIRQHandler( void )
{
	for ( int ch = 0; ch < shared_timer::CHANNELS; ch++ )
	{
		if ( hw_interrupt_on( ch ) && hw_flag( ch ) )
		{
			hw_clear_flag( ch );
			callbacks[ ch ]();
		}
	}
}

#else

namespace {

void on_match( uint32_t flags )
{
	for ( int ch = 0; ch < shared_timer::CHANNELS; ch++ )
	{
		if ( hw_interrupt_on( ch ) && ( flags & ( CTIMER_IR_MR0INT_MASK << ch ) ) )
			callbacks[ ch ]();
	}
}

}	// namespace

#endif
