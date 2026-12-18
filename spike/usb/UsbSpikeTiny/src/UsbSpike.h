/* Trial of USB CDC on the MCU's own USB. The same class in UsbSpikeSdk and
 * UsbSpikeTiny, so one sketch builds against either stack. */
#ifndef USB_SPIKE_H
#define USB_SPIKE_H

#include <Arduino.h>

class UsbSpikeSerial : public Stream {
public:
	void begin(unsigned long baud = 0);
	operator bool();		/* the port is open on the PC (DTR) */
	int available() override;
	int read() override;
	int peek() override;
	int availableForWrite() override;
	void flush() override;
	size_t write(uint8_t c) override { return write(&c, 1); }
	size_t write(const uint8_t *data, size_t size) override;
	using Print::write;
	static const char *stackName();
};

extern UsbSpikeSerial SerialUSB;

#endif
