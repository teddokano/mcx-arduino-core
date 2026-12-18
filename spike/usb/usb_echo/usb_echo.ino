/* USB CDC trial on FRDM-MCXA153's own USB connector (J8). Serial (the
 * MCU-Link) reports the state; SerialUSB takes one-letter commands:
 *   e<text>  echo everything from here on until a '~'
 *   t        send 64 KB as fast as it goes (the PC measures)
 *   c        the clock's error against the PC's 1 ms USB frames
 *   b<text>  as e, but read and written in blocks
 *   p        print the trim registers
 *   h        the trim's history since the start, or since u
 *   u        drop off the bus for 3 s, as if unplugged
 *   o        what one available(), read() and write() cost
 */
/* With the core's own SerialUSB, or else one of the trial libraries */
#ifndef SERIAL_PORT_USBVIRTUAL
#include <UsbSpike.h>
#endif

static bool echoing = false, blocks = false;

/* The core and USB clocks both come from the FIRC, and the PC's frames are
 * good to 0.05 % (USB 2.0): frames counted over micros() give its error. */
static unsigned frame() { uint8_t h, l; do { h = USB0->FRMNUMH; l = USB0->FRMNUML; } while (h != USB0->FRMNUMH); return ((h & 7) << 8) | l; }

static void clockError()
{
	unsigned f = frame();
	while (frame() == f)
		;
	f = frame();
	uint32_t start = micros();
	while (((frame() - f) & 0x7FF) < 2000)
		;
	long us = micros() - start;
	SerialUSB.print("2000 frames in ");
	SerialUSB.print(us);
	SerialUSB.print(" us by this clock: ");
	SerialUSB.print((us - 2000000L) / 2);
	SerialUSB.println(" ppm");
}

/* FRDM-MCXC444 has no SCG: its USB block trims the IRC48M by itself */
#ifdef CPU_MCXC444VLH
static uint32_t trimValue() { return 0; }
#else
static uint32_t trimValue() { return SCG0->FIRCSTAT; }
#endif

static void printTrim()
{
	SerialUSB.print("FIRCSTAT ");
	SerialUSB.print(trimValue(), HEX);
	SerialUSB.print(" RECOVER_CTRL ");
	SerialUSB.print(USB0->CLK_RECOVER_CTRL, HEX);
	SerialUSB.print(" RECOVER_INT ");
	SerialUSB.println(USB0->CLK_RECOVER_INT_STATUS, HEX);
}

/* The trim's history since the start, and what a disconnection does to it */
static struct { uint32_t ms, stat; } history[24];
static unsigned changes = 0;

static void watchTrim()
{
	uint32_t stat = trimValue();
	if (changes < 24 && (!changes || history[changes - 1].stat != stat)) {
		history[changes].ms = millis();
		history[changes++].stat = stat;
	}
}

static void printHistory()
{
	for (unsigned i = 0; i < changes; i++) {
		SerialUSB.print(history[i].ms);
		SerialUSB.print("ms:");
		SerialUSB.print(history[i].stat, HEX);
		SerialUSB.print(' ');
	}
	SerialUSB.println();
}

/* As if the cable was pulled for 3 s */
static void unplug()
{
	changes = 0;
	watchTrim();
#ifdef SERIAL_PORT_USBVIRTUAL
	SerialUSB.end();
#else
	USB0->CONTROL &= ~USB_CONTROL_DPPULLUPNONOTG_MASK;
#endif
	for (uint32_t start = millis(); millis() - start < 3000; )
		watchTrim();
#ifdef SERIAL_PORT_USBVIRTUAL
	SerialUSB.begin();
#else
	USB0->CONTROL |= USB_CONTROL_DPPULLUPNONOTG_MASK;
#endif
}

static void printCosts()
{
	uint32_t t0 = micros();
	for (int i = 0; i < 1000; i++)
		(void)SerialUSB.available();
	uint32_t t1 = micros();
	for (int i = 0; i < 1000; i++)
		(void)SerialUSB.read();
	uint32_t t2 = micros();
	SerialUSB.flush();
	uint32_t t3 = micros();
	for (int i = 0; i < 200; i++)
		SerialUSB.write((uint8_t)'.');
	uint32_t t4 = micros();
	SerialUSB.print(" ns: available ");
	SerialUSB.print(t1 - t0);
	SerialUSB.print(", read (empty) ");
	SerialUSB.print(t2 - t1);
	SerialUSB.print(", write 1 byte ");
	SerialUSB.println((t4 - t3) * 5);
}

void setup()
{
	Serial.begin(115200);
	pinMode(LED_BUILTIN, OUTPUT);
	SerialUSB.begin();
	Serial.print("USB spike, stack: ");
#ifdef SERIAL_PORT_USBVIRTUAL
	Serial.println("the core's");
#else
	Serial.println(SerialUSB.stackName());
#endif
}

void loop()
{
	watchTrim();
	static bool was = false;
	static uint32_t blink = 0;
	bool now = SerialUSB;
	if (now != was) {
		Serial.println(now ? "USB port opened" : "USB port closed");
		echoing = blocks = false;
		was = now;
	}
	if (millis() - blink >= 500) {
		blink = millis();
		digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
	}
	while (SerialUSB.available()) {
		if (echoing && blocks) {
			uint8_t buf[64];
			unsigned n = 0;
			bool end = false;
			while (n < sizeof(buf) && SerialUSB.available() && !end) {
				buf[n] = SerialUSB.read();
				end = buf[n] == '~';
				n += !end;
			}
			SerialUSB.write(buf, n);
			if (end)
				echoing = blocks = false;
			continue;
		}
		int c = SerialUSB.read();
		if (echoing) {
			if (c == '~')
				echoing = false;
			else
				SerialUSB.write((uint8_t)c);
		} else if (c == 'e') {
			echoing = true;
		} else if (c == 'b') {
			echoing = blocks = true;
		} else if (c == 'h') {
			printHistory();
		} else if (c == 'u') {
			unplug();
		} else if (c == 'o') {
			printCosts();
		} else if (c == 'p') {
			printTrim();
		} else if (c == 'c') {
			clockError();
		} else if (c == 't') {
			uint8_t block[256];
			for (int i = 0; i < 256; i++)
				block[i] = i;
			for (int i = 0; i < 256; i++)
				SerialUSB.write(block, sizeof(block));
		}
	}
}
