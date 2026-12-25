/*
 *  @author Tedd OKANO
 *  Copyright (c) 2026 Tedd OKANO
 *  SPDX-License-Identifier: MIT
 */

#include	"Arduino.h"
#include	"arduino_usb_hooks.h"

#if defined( SERIAL_PORT_USBVIRTUAL )

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wvolatile"	// in TinyUSB's osal_none.h
#include	"tusb.h"
#include	"device/dcd.h"
#include	"device/usbd_pvt.h"
#pragma GCC diagnostic pop
#include	"fsl_clock.h"
#if !defined( CPU_MCXC444VLH )
#include	"fsl_reset.h"
#endif
#if defined( CPU_MCXA153VLH ) || defined( CPU_MCXA156VLL )
#include	"fsl_romapi.h"
#elif defined( CPU_MCXN947VDF ) || defined( CPU_MCXN236VDF )
#include	"fsl_flash.h"
#include	"fsl_flash_ffr.h"
#endif

#if defined( CPU_MCXA153VLH )
#define	USB_PRODUCT	"FRDM-MCXA153 SerialUSB"
#elif defined( CPU_MCXA156VLL )
#define	USB_PRODUCT	"FRDM-MCXA156 SerialUSB"
#elif defined( CPU_MCXC444VLH )
#define	USB_PRODUCT	"FRDM-MCXC444 SerialUSB"
#elif defined( CPU_MCXN947VDF )
#define	USB_PRODUCT	"FRDM-MCXN947 SerialUSB"
#elif defined( CPU_MCXN236VDF )
#define	USB_PRODUCT	"FRDM-MCXN236 SerialUSB"
#else
#error "arduino_usb_serial.cpp: unsupported board"
#endif

// The MCUXpresso SDK's CDC example's: for trials, to be settled before a release
#define	USB_VID		0x1FC9
#define	USB_PID		0x0094

//	USB_IDENTITY() in a sketch takes its place
extern const UsbIdentity	usb_identity __attribute__(( weak ))	= { USB_VID, USB_PID, "mcx-arduino-core", USB_PRODUCT };

#define	NAME_MAX	63	// characters of a USB string
#define	PACKET		64	// bytes moved at a time, whatever the USB packet size
#define	BUFFER		CFG_TUD_CDC_TX_BUFSIZE	// TinyUSB's, one USB packet each way
#define	DATA_IN		0x83	// endpoint
#define	WRITE_GIVE_UP	100	// ms with no progress
#define	AT_ONCE		16	// bytes write() copies with interrupts off

namespace
{
template<unsigned N>
struct Ring
{
	//	volatile too: the compiler would else move get()'s read of it past
	//	the store to tail, and the interrupt could write there in between
	volatile uint8_t	buf[ N ];
	volatile uint32_t	head;
	volatile uint32_t	tail;

	uint32_t	used( void ) const	{ return head - tail; }
	uint32_t	room( void ) const	{ return N - used(); }
	void		put( uint8_t c )	{ uint32_t h = head; buf[ h % N ] = c; head = h + 1; }
	uint8_t		get( void )		{ uint32_t t = tail; uint8_t c = buf[ t % N ]; tail = t + 1; return c; }
	void		clear( void )		{ tail = head; }
};

Ring<256>	rx;
Ring<256>	tx;
bool		started;

//	Set by begin(), so that the vector table doesn't link TinyUSB into every sketch
void		(*usb_isr)( void );

struct InterruptLock
{
	uint32_t	primask;
	InterruptLock( void ) : primask( DisableGlobalIRQ() )	{}
	~InterruptLock( void )					{ EnableGlobalIRQ( primask ); }
};

//	read() and write() leave pull() and push() to the USB interrupt. With
//	interrupts off in the sketch they held up its other interrupts for 100us
//	and more, which SoftwareSerial, for one, can't have
volatile bool	kicked;
volatile bool	sof_on;		// at high speed: push() comes at the next frame

void kick( void )
{
	kicked	= true;
#if TUD_OPT_HIGH_SPEED
	NVIC_SetPendingIRQ( USB1_HS_IRQn );
#else
	NVIC_SetPendingIRQ( USB0_IRQn );
#endif
}

//	Each of these runs in the USB interrupt

void pull( void )
{
	uint8_t	packet[ PACKET ];

	//	What has no room stays in TinyUSB's buffer, and the PC waits
	while ( rx.room() >= PACKET && tud_cdc_available() )
	{
		uint32_t	n = tud_cdc_read( packet, sizeof( packet ) );

		for ( uint32_t i = 0; i < n; i++ )
			rx.put( packet[ i ] );
	}
}

void push( void )
{
	uint8_t		packet[ PACKET ];
	uint32_t	n;

	do
	{
		uint32_t	room	= tud_cdc_write_available();

		for ( n = 0; n < room && n < sizeof( packet ) && tx.used(); )
			packet[ n++ ]	= tx.get();

		if ( n )
			tud_cdc_write( packet, n );
	} while ( n == sizeof( packet ) );

	tud_cdc_write_flush();
}

void kick_service( void )
{
	if ( !kicked )
		return;
	kicked	= false;

	pull();
	if ( tx.used() >= PACKET && tud_cdc_write_available() == BUFFER )
		push();
#if TUD_OPT_HIGH_SPEED
	if ( tx.used() )
	{
		dcd_sof_enable( 0, true );
		sof_on	= true;
	}
#endif
}

#if !TUD_OPT_HIGH_SPEED
/*	The FIRC, which the USB block's 48MHz comes from, was 0.8% fast on the
 *	FRDM-MCXA153 measured, and full-speed USB allows 0.25%. It can follow the
 *	PC's 1ms frames, with the USB block's clock recovery and the SCG's
 *	auto-trim both on: the first alone changes nothing, and the second alone
 *	(or with no frames coming) sits 1.7% slow. So it starts when the PC
 *	has configured the device, and settles within 5ms. The core clock is the
 *	same FIRC: millis() and the baud rates come closer to the truth too.
 *
 *	FRDM-MCXC444's needs the USB block's only, which
 *	CLOCK_EnableUsbfs0Clock() starts.
 */
void follow_host_clock( void )
{
#if !defined( CPU_MCXC444VLH )
	if ( USB0->CLK_RECOVER_CTRL & USB_CLK_RECOVER_CTRL_CLOCK_RECOVER_EN_MASK )
		return;

	USB0->CLK_RECOVER_IRC_EN	|= USB_CLK_RECOVER_IRC_EN_IRC_EN_MASK;
	USB0->CLK_RECOVER_CTRL		|= USB_CLK_RECOVER_CTRL_CLOCK_RECOVER_EN_MASK;

	//	Not CLOCK_FROHFTrimConfig(): it writes FIRCCSR whole
	SCG0->FIRCCSR	&= ~SCG_FIRCCSR_LK_MASK;
	SCG0->FIRCTCFG	 = SCG_FIRCTCFG_TRIMSRC( 0 );	// USB0's start of frame
	SCG0->FIRCCSR	|= SCG_FIRCCSR_FIRCTREN_MASK | SCG_FIRCCSR_FIRCTRUP_MASK;
#endif
}

//	TinyUSB's work is all done here, so a sketch that doesn't come back to
//	loop() keeps its port
void interrupt( void )
{
	uint8_t	status	= USB0->ISTAT & USB0->INTEN;

	//	The bus has been quiet for 3ms: the cable is out, or the PC asleep.
	//	TinyUSB would turn the transceiver off here and wait for its resume
	//	interrupt, which can come at once with the cable out: the suspension
	//	was then over, and SerialUSB stayed true. So this is kept from TinyUSB,
	//	the transceiver stays on, and the PC's next frame ends the suspension
	if ( status & USB_ISTAT_SLEEP_MASK )
	{
		USB0->INTEN	 = ( USB0->INTEN & ~USB_INTEN_SLEEPEN_MASK ) | USB_INTEN_SOFTOKEN_MASK;
		USB0->ISTAT	 = USB_ISTAT_SLEEP_MASK;
		dcd_event_bus_signal( 0, DCD_EVENT_SUSPEND, true );
	}
	else if ( status & USB_ISTAT_SOFTOK_MASK )
	{
		USB0->INTEN	|= USB_INTEN_SLEEPEN_MASK;
	}

	tud_int_handler( 0 );
	tud_task();
	kick_service();
}
#else
/*	The USB block's clock is the PHY's own PLL, on the 24MHz crystal, so
 *	nothing has to follow the PC. The core's voltage is already the 1.2V that
 *	the MCUXpresso SDK's USB examples set (BOARD_BootClockPLL150M()).
 */
void start_phy( void )
{
	CLOCK_SetupExtClocking( 24000000U );
	SYSCON->CLOCK_CTRL	|= SYSCON_CLOCK_CTRL_CLKIN_ENA_MASK | SYSCON_CLOCK_CTRL_CLKIN_ENA_FM_USBH_LPT_MASK;

	CLOCK_EnableClock( kCLOCK_UsbHs );
	CLOCK_EnableClock( kCLOCK_UsbHsPhy );
	CLOCK_EnableUsbhsPhyPllClock( kCLOCK_Usbphy480M, 24000000U );

	//	As the SDK's and TinyUSB's examples for FRDM-MCXN947
	USBPHY->TRIM_OVERRIDE_EN	= 0x1F;
	USBPHY->CTRL	|= USBPHY_CTRL_SET_ENUTMILEVEL2_MASK | USBPHY_CTRL_SET_ENUTMILEVEL3_MASK;
	USBPHY->PWD	 = 0;
	USBPHY->TX	 = ( USBPHY->TX & ~( USBPHY_TX_D_CAL_MASK | USBPHY_TX_TXCAL45DM_MASK | USBPHY_TX_TXCAL45DP_MASK ) )
			 | USBPHY_TX_D_CAL( 4 ) | USBPHY_TX_TXCAL45DP( 7 ) | USBPHY_TX_TXCAL45DM( 7 );
}

void interrupt( void )
{
	uint32_t	status	= USBHS1__USBC->USBSTS & USBHS1__USBC->USBINTR;
	uint32_t	address	= USBHS1__USBC->DEVICEADDR >> 25;

	//	The bus has been quiet for 3ms: the cable is out, or the PC asleep.
	//	TinyUSB 0.21.0 looks at the address's low 4 bits only to tell that the
	//	PC has given one, and would miss this at 16, 32 and so on
	if ( ( status & USBHS_USBSTS_SLI_MASK ) && ( USBHS1__USBC->PORTSC1 & USBHS_PORTSC1_SUSP_MASK ) && address && !( address & 0x0F ) )
		dcd_event_bus_signal( 0, DCD_EVENT_SUSPEND, true );

	tud_int_handler( 0 );
	tud_task();
	kick_service();
}
#endif

tusb_desc_device_t	device_descriptor	= {
	.bLength		= sizeof( tusb_desc_device_t ),
	.bDescriptorType	= TUSB_DESC_DEVICE,
	.bcdUSB			= 0x0200,
	.bDeviceClass		= TUSB_CLASS_MISC,
	.bDeviceSubClass	= MISC_SUBCLASS_COMMON,
	.bDeviceProtocol	= MISC_PROTOCOL_IAD,
	.bMaxPacketSize0	= CFG_TUD_ENDPOINT0_SIZE,
	.idVendor		= 0,	// both from usb_identity, in begin()
	.idProduct		= 0,
	.bcdDevice		= 0x0100,
	.iManufacturer		= 1,
	.iProduct		= 2,
	.iSerialNumber		= 0,	// 3 once there is one
	.bNumConfigurations	= 1,
};

//	From the chip's own number, so the PC can tell two boards of a kind apart and
//	knows a board again on another connector. Without it there's no number: the
//	same one on two boards would be worse than none. Preproduction MCX A chips
//	(marked PMCXA...) have all 0xFF there
char	serial_number[ 16 + 1 ];

void make_serial_number( void )
{
	uint8_t	id[ 16 ]	= {};

#if defined( CPU_MCXC444VLH )
	const uint32_t	uid[]	= { SIM->UIDL, SIM->UIDML, SIM->UIDMH };
	memcpy( id, uid, sizeof( uid ) );
#elif defined( CPU_MCXN947VDF ) || defined( CPU_MCXN236VDF )
	static_assert( sizeof( id ) == FLASH_FFR_UUID_SIZE, "" );
	flash_config_t	config	= {};
	if ( FLASH_Init( &config ) != kStatus_Success || FFR_Init( &config ) != kStatus_Success || FFR_GetUUID( &config, id ) != kStatus_Success )
		return;
#elif defined( CPU_MCXA153VLH ) || defined( CPU_MCXA156VLL )
	ROMAPI_GetUUID( id );
#else
#error "make_serial_number(): unsupported board"
#endif

	uint64_t	h	= 0xCBF29CE484222325ull;	// FNV-1a, as in MCXEthernet's MAC address
	uint8_t		any	= 0;
	uint8_t		all	= 0xFF;

	for ( uint8_t c : id )
	{
		h	 = ( h ^ c ) * 0x100000001B3ull;
		any	|= c;
		all	&= c;
	}
	if ( !any || all == 0xFF )
		return;

	for ( int i = 0; i < 16; i++ )
		serial_number[ i ]	= "0123456789ABCDEF"[ ( h >> ( 60 - 4 * i ) ) & 0xF ];
	device_descriptor.iSerialNumber	= 3;
}

//	TUD_CDC_DESCRIPTOR() has the PC ask for notifications every 1ms (every 125us
//	at high speed), and none are ever sent. The PC sets that time aside: with
//	five full-speed boards on one Mac, some got no port for want of it
constexpr size_t	INTERVAL	= TUD_CONFIG_DESC_LEN + 8 + 9 + 5 + 5 + 4 + 5 + 6;

struct Configuration
{
	uint8_t	bytes[ TUD_CONFIG_DESC_LEN + TUD_CDC_DESC_LEN ];
};

constexpr Configuration configuration( uint16_t bulk, uint8_t interval )
{
	Configuration	c	= { {
		TUD_CONFIG_DESCRIPTOR( 1, 2, 0, sizeof( Configuration ), TUSB_DESC_CONFIG_ATT_SELF_POWERED, 100 ),
		TUD_CDC_DESCRIPTOR( 0, 0, 0x81, 8, 0x02, DATA_IN, bulk ),
	} };

	c.bytes[ INTERVAL ]	= interval;
	return c;
}

constexpr Configuration	configuration_full_speed	= configuration( 64, 16 );	// 16ms
static_assert( configuration_full_speed.bytes[ INTERVAL - 4 ] == 0x81, "INTERVAL isn't the notification endpoint's" );

#if TUD_OPT_HIGH_SPEED
constexpr Configuration	configuration_high_speed	= configuration( 512, 8 );	// 2^(8-1) x 125us = 16ms

const tusb_desc_device_qualifier_t	device_qualifier	= {
	.bLength		= sizeof( tusb_desc_device_qualifier_t ),
	.bDescriptorType	= TUSB_DESC_DEVICE_QUALIFIER,
	.bcdUSB			= 0x0200,
	.bDeviceClass		= TUSB_CLASS_MISC,
	.bDeviceSubClass	= MISC_SUBCLASS_COMMON,
	.bDeviceProtocol	= MISC_PROTOCOL_IAD,
	.bMaxPacketSize0	= CFG_TUD_ENDPOINT0_SIZE,
	.bNumConfigurations	= 1,
	.bReserved		= 0,
};
#endif

//	In flash for SerialUSB alone, in RAM with a library's function after it
const uint8_t *configuration_at( bool high_speed )
{
	const uint8_t	*desc	= configuration_full_speed.bytes;

#if TUD_OPT_HIGH_SPEED
	if ( high_speed )
		desc	= configuration_high_speed.bytes;
#endif
	return usb_configuration_hook ? usb_configuration_hook( desc, high_speed ) : desc;
}
}

extern "C"
{
//	The startup code's handler, weak so a sketch can have its own, calls this
#if TUD_OPT_HIGH_SPEED
void USB1_HS_DriverIRQHandler( void )
#else
void USB0_DriverIRQHandler( void )
#endif
{
	if ( usb_isr )
		usb_isr();
}

usbd_class_driver_t const *usbd_app_driver_get_cb( uint8_t *count )
{
	return usb_driver_hook ? (usbd_class_driver_t const *)usb_driver_hook( count ) : NULL;
}

uint8_t const *tud_descriptor_device_cb( void )
{
	return (const uint8_t *)&device_descriptor;
}

uint8_t const *tud_descriptor_configuration_cb( uint8_t index )
{
	return configuration_at( tud_speed_get() == TUSB_SPEED_HIGH );
}

#if TUD_OPT_HIGH_SPEED
uint8_t const *tud_descriptor_device_qualifier_cb( void )
{
	return (const uint8_t *)&device_qualifier;
}

//	How the device would be at the speed it isn't at now
uint8_t const *tud_descriptor_other_speed_configuration_cb( uint8_t index )
{
	static uint8_t	serial[ sizeof( Configuration ) ];
	uint8_t		*desc	= (uint8_t *)configuration_at( tud_speed_get() != TUSB_SPEED_HIGH );

	if ( !usb_configuration_hook )	// that one can't be written to
		desc	= (uint8_t *)memcpy( serial, desc, sizeof( serial ) );
	desc[ 1 ]	= TUSB_DESC_OTHER_SPEED_CONFIG;
	return desc;
}
#endif

uint16_t const *tud_descriptor_string_cb( uint8_t index, uint16_t langid )
{
	const char *const	text[]	= { "", usb_identity.manufacturer, usb_identity.product, serial_number };
	static uint16_t		desc[ 1 + NAME_MAX ];
	uint32_t		n	= 0;

	if ( index >= sizeof( text ) / sizeof( text[ 0 ] ) )
		return NULL;

	if ( !index )
		desc[ ++n ]	= 0x0409;	// English (US)

	//	The board's name alone when it is more than SerialUSB: programs show
	//	this as the MIDI port's name. A sketch's own name stays whole
	const char	*s		= text[ index ];
	bool		board_only	= index == 2 && usb_start_hook && !strcmp( s, USB_PRODUCT );

	for ( ; *s && n < NAME_MAX && !( board_only && *s == ' ' ); s++ )
		desc[ ++n ]	= *s;

	desc[ 0 ]	= ( TUSB_DESC_STRING << 8 ) | ( 2 * n + 2 );
	return desc;
}

void tud_mount_cb( void )
{
	//	What write() leaves short of a packet goes out at the next frame
	tud_sof_cb_enable( true );
	sof_on	= false;	// the next write() makes sure

#if !TUD_OPT_HIGH_SPEED
	follow_host_clock();

	//	dcd_sof_enable() is still to be written for this controller in
	//	TinyUSB 0.21.0, so its interrupt is turned on here
	USB0->INTEN	|= USB_INTEN_SOFTOKEN_MASK;
#endif
}

void tud_umount_cb( void )
{
	tx.clear();
}

void tud_cdc_line_state_cb( uint8_t itf, bool dtr, bool rts )
{
	if ( !dtr )	// closed: what it didn't read is not for the next program
		tx.clear();
}

void tud_sof_cb( uint32_t frame_count )
{
	push();

#if TUD_OPT_HIGH_SPEED
	//	A high-speed frame is 125us: no interrupt for each with nothing to
	//	send. write() turns it on again
	if ( !tx.used() )
	{
		dcd_sof_enable( 0, false );
		sof_on	= false;
	}
#endif
}

void tud_cdc_tx_complete_cb( uint8_t itf )	{ push(); }
void tud_cdc_rx_cb( uint8_t itf )		{ pull(); }
}

void USBSerialClass::begin( unsigned long baud )
{
	if ( started )
	{
		tud_connect();
		return;
	}
	started	= true;
	usb_isr	= interrupt;
	make_serial_number();
	device_descriptor.idVendor	= usb_identity.vid;
	device_descriptor.idProduct	= usb_identity.pid;

#if defined( CPU_MCXC444VLH )
	CLOCK_EnableUsbfs0Clock( kCLOCK_UsbSrcIrc48M, 48000000U );
#elif TUD_OPT_HIGH_SPEED
	start_phy();
#else
	RESET_PeripheralReset( kUSB0_RST_SHIFT_RSTn );
	CLOCK_EnableUsbfsClock();
#endif

#if TUD_OPT_HIGH_SPEED
	NVIC_SetPriority( USB1_HS_IRQn, 3 );

	const tusb_rhport_init_t	init	= { TUSB_ROLE_DEVICE, TUSB_SPEED_HIGH };
#else
	NVIC_SetPriority( USB0_IRQn, 3 );

	const tusb_rhport_init_t	init	= { TUSB_ROLE_DEVICE, TUSB_SPEED_FULL };
#endif

	InterruptLock	lock;
	tusb_init( 0, &init );

#if !TUD_OPT_HIGH_SPEED
	//	The clock recovery's overflow interrupt is on after a reset and comes
	//	in through interrupt(), where TinyUSB doesn't clear it
	USB0->CLK_RECOVER_INT_EN	= 0;
#endif
}

void USBSerialClass::end( void )
{
	if ( !started )
		return;

	flush();

	//	The PC has the last bytes now, but macOS drops them when the port
	//	goes away before the program there reads them: 1ms usually, up to
	//	37ms seen on a busy Mac
	if ( *this && !__get_PRIMASK() && !__get_IPSR() )
		delay( 50 );

	InterruptLock	lock;
	tud_disconnect();
	tx.clear();
	rx.clear();
}

USBSerialClass::operator bool( void )
{
	return started && tud_cdc_connected();
}

int USBSerialClass::available( void )
{
	return rx.used();
}

int USBSerialClass::read( void )
{
	if ( !rx.used() )
		return -1;

	uint8_t	c	= rx.get();

	//	Only once there is room again for what the PC may be held up with
	if ( rx.room() == PACKET )
		kick();
	return c;
}

int USBSerialClass::peek( void )
{
	return rx.used() ? rx.buf[ rx.tail % sizeof( rx.buf ) ] : -1;
}

int USBSerialClass::availableForWrite( void )
{
	return *this ? tx.room() : 0;
}

size_t USBSerialClass::write( const uint8_t *buffer, size_t size )
{
	size_t		done		= 0;
	uint32_t	last		= millis();
	//	With interrupts off, or in one, neither USB nor millis() may move
	bool		can_wait	= !__get_PRIMASK() && !__get_IPSR();

	while ( done < size && *this )
	{
		size_t	before	= done;

		{
			InterruptLock	lock;	// an interrupt's write() may cut in

			for ( int i = 0; i < AT_ONCE && done < size && tx.room(); i++ )
				tx.put( buffer[ done++ ] );
		}

		if ( tx.used() >= PACKET || ( TUD_OPT_HIGH_SPEED && !sof_on ) )
			kick();

		if ( done != before )
			last	= millis();
		else if ( !can_wait || millis() - last > WRITE_GIVE_UP )
			break;
	}
	return done;
}

void USBSerialClass::flush( void )
{
	if ( __get_PRIMASK() || __get_IPSR() )
		return;

	uint32_t	start	= millis();

	//	In the order the bytes go. The last packet has left TinyUSB's buffer
	//	before the PC takes it, and end() would then take it back
	while ( *this && ( tx.used() || tud_cdc_write_available() < BUFFER || usbd_edpt_busy( 0, DATA_IN ) ) && millis() - start < WRITE_GIVE_UP )
		;
}

//	No constructor to run at startup, which would link it into every sketch
constinit USBSerialClass	SerialUSB;

#endif
