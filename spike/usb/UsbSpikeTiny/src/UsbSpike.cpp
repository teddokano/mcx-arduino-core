/* CDC on TinyUSB (the ci_fs driver). tud_task() runs in the USB interrupt,
 * so a sketch that doesn't return to loop() keeps its USB port. */
#include "UsbSpike.h"
#include "tusb.h"
#include "usb_clock.h"
#include "fsl_clock.h"
#include "fsl_reset.h"

struct Lock {
	uint32_t sr;
	Lock() : sr(DisableGlobalIRQ()) {}
	~Lock() { EnableGlobalIRQ(sr); }
};

extern "C" void USB0_IRQHandler(void)
{
	tud_int_handler(0);
	tud_task();
}

static const tusb_desc_device_t s_deviceDesc = {
	sizeof(tusb_desc_device_t), TUSB_DESC_DEVICE, 0x0200,
	TUSB_CLASS_MISC, MISC_SUBCLASS_COMMON, MISC_PROTOCOL_IAD, CFG_TUD_ENDPOINT0_SIZE,
	0x1FC9, 0x0094, 0x0101, 1, 2, 0, 1	/* the SDK example's IDs: for trials only */
};
static const uint8_t s_configDesc[] = {
	TUD_CONFIG_DESCRIPTOR(1, 2, 0, TUD_CONFIG_DESC_LEN + TUD_CDC_DESC_LEN, TUSB_DESC_CONFIG_ATT_SELF_POWERED, 100),
	TUD_CDC_DESCRIPTOR(0, 0, 0x81, 8, 0x02, 0x83, 64),
};

/* A flush after each write() costs about 20 us a byte, so what write() leaves
 * short of a packet goes out at the next 1 ms frame */
extern "C" void tud_mount_cb(void)
{
	usbFollowHostClock();
	tud_sof_cb_enable(true);
	USB0->INTEN |= USB_INTEN_SOFTOKEN_MASK;	/* ci_fs's dcd_sof_enable() is still a TODO in 0.21.0 */
}
extern "C" void tud_sof_cb(uint32_t) { tud_cdc_write_flush(); }

extern "C" uint8_t const *tud_descriptor_device_cb(void) { return (const uint8_t *)&s_deviceDesc; }
extern "C" uint8_t const *tud_descriptor_configuration_cb(uint8_t) { return s_configDesc; }
extern "C" uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t)
{
	static uint16_t desc[32];
	static const char *const text[] = { "", "mcx-arduino-core", "USB spike TinyUSB" };
	unsigned n = 0;
	if (index >= 3)
		return NULL;
	if (index == 0)
		desc[++n] = 0x0409;
	else
		for (const char *s = text[index]; *s; s++)
			desc[++n] = *s;
	desc[0] = (TUSB_DESC_STRING << 8) | (2 * n + 2);
	return desc;
}

void UsbSpikeSerial::begin(unsigned long)
{
	if (tud_inited())
		return;
	RESET_PeripheralReset(kUSB0_RST_SHIFT_RSTn);
	CLOCK_EnableUsbfsClock();
	NVIC_SetPriority(USB0_IRQn, 3);
	const tusb_rhport_init_t init = { TUSB_ROLE_DEVICE, TUSB_SPEED_FULL };
	tusb_init(0, &init);
}

UsbSpikeSerial::operator bool() { return tud_cdc_connected(); }
int UsbSpikeSerial::available() { Lock lock; return tud_cdc_available(); }
int UsbSpikeSerial::read() { Lock lock; return tud_cdc_available() ? tud_cdc_read_char() : -1; }
int UsbSpikeSerial::peek() { Lock lock; uint8_t c; return tud_cdc_peek(&c) ? c : -1; }
int UsbSpikeSerial::availableForWrite() { Lock lock; return tud_cdc_write_available(); }
const char *UsbSpikeSerial::stackName() { return "TinyUSB"; }

size_t UsbSpikeSerial::write(const uint8_t *data, size_t size)
{
	size_t done = 0;
	uint32_t last = millis();
	while (done < size && *this) {
		Lock lock;
		size_t n = tud_cdc_write(data + done, size - done);
		done += n;
		if (n)
			last = millis();
		else if (millis() - last > 100)
			break;
	}
	return done;
}

void UsbSpikeSerial::flush()
{
	uint32_t start = millis();
	while (*this && tud_cdc_write_available() < CFG_TUD_CDC_TX_BUFSIZE && millis() - start < 100) {
		Lock lock;
		tud_cdc_write_flush();
	}
}

UsbSpikeSerial SerialUSB;
