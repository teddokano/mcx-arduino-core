/* FRDM-MCXA153's FIRC was 0.8 % fast on the board measured, and full-speed
 * USB asks for 0.25 %. The FIRC can follow the PC's 1 ms frames: it takes both
 * the USB block's clock recovery and the SCG's auto-trim, either alone
 * doesn't work (measured: 8000 ppm off without, within 130 ppm with both).
 *
 * Call it once the PC has configured the device: without frames the
 * auto-trim sits at its middle value, about 1.7 % slow on the board measured.
 * The core clock is the same FIRC, so millis() and the baud rates follow. */
#ifndef USB_SPIKE_CLOCK_H
#define USB_SPIKE_CLOCK_H

#include "fsl_common.h"

static inline void usbFollowHostClock(void)
{
	if (USB0->CLK_RECOVER_CTRL & USB_CLK_RECOVER_CTRL_CLOCK_RECOVER_EN_MASK)
		return;
	/* The overflow interrupt shares USB0's, and TinyUSB's driver never clears
	 * it: the interrupt then repeats for ever. */
	USB0->CLK_RECOVER_INT_EN = 0;
	USB0->CLK_RECOVER_IRC_EN |= USB_CLK_RECOVER_IRC_EN_IRC_EN_MASK;
	USB0->CLK_RECOVER_CTRL |= USB_CLK_RECOVER_CTRL_CLOCK_RECOVER_EN_MASK;
	SCG0->FIRCCSR &= ~SCG_FIRCCSR_LK_MASK;
	SCG0->FIRCTCFG = SCG_FIRCTCFG_TRIMSRC(0);	/* USB0's start of frame */
	SCG0->FIRCCSR |= SCG_FIRCCSR_FIRCTREN_MASK | SCG_FIRCCSR_FIRCTRUP_MASK;
}

#endif
