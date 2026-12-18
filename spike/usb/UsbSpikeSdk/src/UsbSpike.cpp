/* CDC on the MCUXpresso SDK's USB device stack (khci). The class callbacks
 * follow the SDK's usb_device_cdc_vcom example. */
#include "UsbSpike.h"
#include "usb_clock.h"

extern "C" {
#include "usb_device_config.h"
#include "usb.h"
#include "usb_device.h"
#include "usb_device_class.h"
#include "usb_device_cdc_acm.h"
#include "usb_device_ch9.h"
#include "usb_device_descriptor.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
usb_status_t USB_DeviceCallback(usb_device_handle, uint32_t, void *);
}

extern "C" usb_device_class_struct_t g_UsbDeviceCdcVcomConfig;

#define PACKET FS_CDC_VCOM_BULK_IN_PACKET_SIZE

static usb_device_handle s_device;
static class_handle_t s_cdc;
static volatile bool s_attached, s_dtr, s_txBusy, s_rxArmed;
static uint8_t s_configuration, s_alternate[USB_CDC_VCOM_INTERFACE_COUNT];
static uint8_t s_lineCoding[7] = { 0x00, 0xC2, 0x01, 0x00, 0, 0, 8 };	/* 115200 8N1 */
alignas(4) static uint8_t s_rxPacket[PACKET], s_txPacket[PACKET];

template <unsigned N> struct Ring {
	uint8_t buf[N];
	volatile unsigned head, tail;
	unsigned used() const { return head - tail; }
	unsigned room() const { return N - used(); }
	void put(uint8_t c) { buf[head % N] = c; head = head + 1; }
	uint8_t get() { uint8_t c = buf[tail % N]; tail = tail + 1; return c; }
	void clear() { head = tail = 0; }
};
static Ring<256> s_rx, s_tx;

struct Lock {
	uint32_t sr;
	Lock() : sr(DisableGlobalIRQ()) {}
	~Lock() { EnableGlobalIRQ(sr); }
};

/* Both with interrupts off or from the USB interrupt */
static void armRx()
{
	if (s_attached && !s_rxArmed && s_rx.room() >= PACKET)
		s_rxArmed = kStatus_USB_Success == USB_DeviceCdcAcmRecv(s_cdc, USB_CDC_VCOM_BULK_OUT_ENDPOINT, s_rxPacket, PACKET);
}

static void startTx()
{
	if (!s_attached || s_txBusy || !s_tx.used())
		return;
	unsigned n = 0;
	while (n < PACKET && s_tx.used())
		s_txPacket[n++] = s_tx.get();
	s_txBusy = kStatus_USB_Success == USB_DeviceCdcAcmSend(s_cdc, USB_CDC_VCOM_BULK_IN_ENDPOINT, s_txPacket, n);
}

static void detach()
{
	s_attached = s_dtr = s_txBusy = s_rxArmed = false;
	s_configuration = 0;
	s_tx.clear();
	s_rx.clear();
}

static usb_status_t cdcCallback(class_handle_t handle, uint32_t event, void *param)
{
	auto *req = (usb_device_cdc_acm_request_param_struct_t *)param;
	auto *ep = (usb_device_endpoint_callback_message_struct_t *)param;

	switch (event) {
	case kUSB_DeviceCdcEventSendResponse:
		s_txBusy = false;
		if (ep->length == USB_CANCELLED_TRANSFER_LENGTH)
			return kStatus_USB_Success;
		if (s_tx.used())
			startTx();
		else if (ep->length && !(ep->length % PACKET))	/* end a run of full packets */
			s_txBusy = kStatus_USB_Success == USB_DeviceCdcAcmSend(handle, USB_CDC_VCOM_BULK_IN_ENDPOINT, NULL, 0);
		return kStatus_USB_Success;
	case kUSB_DeviceCdcEventRecvResponse:
		s_rxArmed = false;
		if (ep->length != USB_CANCELLED_TRANSFER_LENGTH)
			for (uint32_t i = 0; i < ep->length; i++)
				s_rx.put(s_rxPacket[i]);
		armRx();
		return kStatus_USB_Success;
	case kUSB_DeviceCdcEventSerialStateNotif:
		((usb_device_cdc_acm_struct_t *)handle)->hasSentState = 0;
		return kStatus_USB_Success;
	case kUSB_DeviceCdcEventGetLineCoding:
	case kUSB_DeviceCdcEventSetLineCoding:
		if (event == kUSB_DeviceCdcEventGetLineCoding || req->isSetup) {
			*req->buffer = s_lineCoding;
			*req->length = sizeof(s_lineCoding);
		}
		return kStatus_USB_Success;
	case kUSB_DeviceCdcEventSetControlLineState:
		s_dtr = req->setupValue & USB_DEVICE_CDC_CONTROL_SIG_BITMAP_DTE_PRESENCE;
		return kStatus_USB_Success;
	default:
		return kStatus_USB_InvalidRequest;
	}
}

extern "C" usb_status_t USB_DeviceCallback(usb_device_handle handle, uint32_t event, void *param)
{
	uint8_t *p8 = (uint8_t *)param;
	uint16_t *p16 = (uint16_t *)param;

	switch (event) {
	case kUSB_DeviceEventBusReset:
		detach();
		return kStatus_USB_Success;
	case kUSB_DeviceEventSetConfiguration:
		if (*p8 == 0) {
			detach();
			return kStatus_USB_Success;
		}
		if (*p8 != USB_CDC_VCOM_CONFIGURE_INDEX)
			return kStatus_USB_InvalidRequest;
		s_configuration = *p8;
		s_attached = true;
		usbFollowHostClock();
		armRx();
		return kStatus_USB_Success;
	case kUSB_DeviceEventSetInterface: {
		uint8_t i = *p16 >> 8;
		if (!s_attached || i >= USB_CDC_VCOM_INTERFACE_COUNT || (*p16 & 0xFF))
			return kStatus_USB_InvalidRequest;
		s_alternate[i] = 0;
		return kStatus_USB_Success;
	}
	case kUSB_DeviceEventGetConfiguration:
		*p8 = s_configuration;
		return kStatus_USB_Success;
	case kUSB_DeviceEventGetInterface: {
		uint8_t i = *p16 >> 8;
		if (i >= USB_CDC_VCOM_INTERFACE_COUNT)
			return kStatus_USB_InvalidRequest;
		*p16 = (*p16 & 0xFF00U) | s_alternate[i];
		return kStatus_USB_Success;
	}
	case kUSB_DeviceEventGetDeviceDescriptor:
		return USB_DeviceGetDeviceDescriptor(handle, (usb_device_get_device_descriptor_struct_t *)param);
	case kUSB_DeviceEventGetConfigurationDescriptor:
		return USB_DeviceGetConfigurationDescriptor(handle, (usb_device_get_configuration_descriptor_struct_t *)param);
	case kUSB_DeviceEventGetStringDescriptor:
		return USB_DeviceGetStringDescriptor(handle, (usb_device_get_string_descriptor_struct_t *)param);
	default:
		return kStatus_USB_InvalidRequest;
	}
}

static usb_device_class_config_struct_t s_class[1] = {{ cdcCallback, 0, &g_UsbDeviceCdcVcomConfig }};
static usb_device_class_config_list_struct_t s_classList = { s_class, USB_DeviceCallback, 1 };

extern "C" void USB0_IRQHandler(void)
{
	USB_DeviceKhciIsrFunction(s_device);
}

void UsbSpikeSerial::begin(unsigned long)
{
	if (s_device)
		return;
	RESET_PeripheralReset(kUSB0_RST_SHIFT_RSTn);
	CLOCK_EnableUsbfsClock();
	if (kStatus_USB_Success != USB_DeviceClassInit(kUSB_ControllerKhci0, &s_classList, &s_device)) {
		s_device = NULL;
		return;
	}
	s_cdc = s_class[0].classHandle;
	NVIC_SetPriority(USB0_IRQn, 3);
	EnableIRQ(USB0_IRQn);
	delay(5);	/* DP down long enough for the PC to see a disconnection */
	USB_DeviceRun(s_device);
}

UsbSpikeSerial::operator bool() { return s_attached && s_dtr; }
int UsbSpikeSerial::available() { return s_rx.used(); }
int UsbSpikeSerial::peek() { return s_rx.used() ? s_rx.buf[s_rx.tail % sizeof(s_rx.buf)] : -1; }
int UsbSpikeSerial::availableForWrite() { return s_tx.room(); }
const char *UsbSpikeSerial::stackName() { return "SDK"; }

int UsbSpikeSerial::read()
{
	Lock lock;
	if (!s_rx.used())
		return -1;
	int c = s_rx.get();
	armRx();
	return c;
}

size_t UsbSpikeSerial::write(const uint8_t *data, size_t size)
{
	size_t done = 0;
	uint32_t last = millis();
	while (done < size && *this) {
		Lock lock;
		size_t before = done;
		while (done < size && s_tx.room())
			s_tx.put(data[done++]);
		startTx();
		if (done != before)
			last = millis();
		else if (millis() - last > 100)
			break;
	}
	return done;
}

void UsbSpikeSerial::flush()
{
	uint32_t start = millis();
	while (*this && (s_tx.used() || s_txBusy) && millis() - start < 100)
		;
}

UsbSpikeSerial SerialUSB;
