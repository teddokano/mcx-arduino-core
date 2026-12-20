/*
 *  @author Tedd OKANO
 *  Copyright (c) 2024-2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

#include	"fsl_port.h"
#include	"fsl_gpio.h"
#include	"fsl_common.h"
#include	"fsl_debug_console.h"
#include	"irq.h"

#if defined( CPU_MCXN947VDF ) || defined( CPU_MCXN236VDF )
void GPIO00_IRQHandler( void )
{	irq_handler( 0 );
}

void GPIO10_IRQHandler( void )
{	irq_handler( 1 );
}

void GPIO20_IRQHandler( void )
{	irq_handler( 2 );
}

void GPIO30_IRQHandler( void )
{	irq_handler( 3 );
}

void GPIO40_IRQHandler( void )
{	irq_handler( 4 );
}

void GPIO50_IRQHandler( void )
{	irq_handler( 5 );
}

#elif	CPU_MCXC444VLH
void PORTA_DriverIRQHandler( void )
{
	irq_handler( 0 );
}

void PORTC_PORTD_DriverIRQHandler( void )
{
	irq_handler( 1 );
}

#elif	CPU_MCXA153VLH
void GPIO0_IRQHandler( void )
{	irq_handler( 0 );
}

void GPIO1_IRQHandler( void )
{	irq_handler( 1 );
}

void GPIO2_IRQHandler( void )
{	irq_handler( 2 );
}

void GPIO3_IRQHandler( void )
{
	irq_handler( 3 );
}

#elif	CPU_MCXA156VLL
void GPIO0_IRQHandler( void )
{	irq_handler( 0 );
}

void GPIO1_IRQHandler( void )
{	irq_handler( 1 );
}

void GPIO2_IRQHandler( void )
{	irq_handler( 2 );
}

void GPIO3_IRQHandler( void )
{	irq_handler( 3 );
}

void GPIO4_IRQHandler( void )
{	irq_handler( 4 );
}

#else
#error "irq.c: no GPIO interrupt handlers for this chip -- list its GPIO banks here"
#endif


