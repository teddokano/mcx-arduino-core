/** Release check 27: SerialUSB, the serial port on the MCU's own USB
 *  connector, against a PC (FRDM-MCXA153, FRDM-MCXA156 and FRDM-MCXC444;
 *  the other boards have no SerialUSB, and print SKIP).
 *
 *  Wiring: none. Two cables to the PC: the MCU-Link USB, as always, and the
 *  MCU USB connector (J8 on FRDM-MCXA153, J23 on FRDM-MCXA156, J12 on
 *  FRDM-MCXC444).
 *
 *  Automatic, on the PC: run pc_check.py, in this folder, which prints
 *  "ALL OK" or "N FAILED". This side only does what that script asks, one
 *  line a request; Serial says what to run.
 */

#include <Arduino.h>

#ifndef SERIAL_PORT_USBVIRTUAL

void setup() {
  Serial.begin(115200);
}

void loop() {
  Serial.println("SKIP: this board has no SerialUSB");
  delay(2000);
}

#else

#if defined(FRDM_MCXA153)
#define BOARD "FRDM-MCXA153"
#elif defined(FRDM_MCXA156)
#define BOARD "FRDM-MCXA156"
#elif defined(FRDM_MCXC444)
#define BOARD "FRDM-MCXC444"
#else
#error "27_usb_serial_pc: which board is this?"
#endif

uint8_t buf[256];

// The bytes both sides send and expect: never the same 256 bytes later, so
// a byte from another place in a buffer shows
uint8_t pattern(uint32_t i) {
  return i * 7 + (i >> 8);
}

// Sends n bytes back, one at a time or up to a packet at a time. Gives up
// after 2s with nothing to read
void echo(uint32_t n, bool blocks) {
  uint32_t last = millis();

  while (n && millis() - last < 2000) {
    if (!SerialUSB.available())
      continue;
    last = millis();

    if (!blocks) {
      SerialUSB.write(SerialUSB.read());
      n--;
      continue;
    }

    uint32_t len = 0;
    while (len < 64 && len < n && SerialUSB.available())
      buf[len++] = SerialUSB.read();
    SerialUSB.write(buf, len);
    n -= len;
  }
}

void sendPattern(uint32_t n) {
  for (uint32_t i = 0; i < n;) {
    uint32_t len = 0;
    while (len < sizeof(buf) && i < n)
      buf[len++] = pattern(i++);
    SerialUSB.write(buf, len);
  }
}

// How long 2000 of the PC's 1ms USB frames take by this board's clock
void clockError() {
  const uint32_t FRAMES = 2000;
  uint32_t frames = 0;
  uint32_t start = 0;
  uint32_t timeout = millis();
  uint8_t last = USB0->FRMNUML;
  bool started = false;

  while (frames < FRAMES && millis() - timeout < 4000) {
    uint8_t now = USB0->FRMNUML;
    if (now == last)
      continue;
    if (!started) {
      started = true;
      start = micros();
    } else {
      frames += (uint8_t)(now - last);
    }
    last = now;
  }
  uint32_t us = micros() - start;
  SerialUSB.print("clock ");
  SerialUSB.print(frames);
  SerialUSB.print(' ');
  SerialUSB.println(us);
}

// The results the PC can't be told at once, as its port is closed or unread
uint32_t result[2];

void writeWhileClosed() {
  uint32_t start = millis();

  result[0] = result[1] = 0xFFFFFFFF;
  while (SerialUSB)
    if (millis() - start > 5000)
      return;
  delay(50);

  uint32_t t = micros();
  result[0] = SerialUSB.write(buf, sizeof(buf));
  result[1] = micros() - t;
}

// Until a write() comes back short, or 6s: the PC may take it all
void writeUnread() {
  uint32_t start = millis();

  result[0] = result[1] = 0;
  while (millis() - start < 6000) {
    uint32_t t = millis();
    size_t n = SerialUSB.write(buf, sizeof(buf));
    result[0] += n;
    if (n < sizeof(buf)) {
      result[1] = millis() - t;
      return;
    }
  }
}

void readLate(uint32_t n) {
  uint32_t got = 0;
  uint32_t wrong = 0;

  delay(2000);
  for (uint32_t last = millis(); got < n && millis() - last < 2000;) {
    if (!SerialUSB.available())
      continue;
    last = millis();
    if (SerialUSB.read() != pattern(got++))
      wrong++;
  }
  SerialUSB.print("late ");
  SerialUSB.print(got);
  SerialUSB.print(' ');
  SerialUSB.println(wrong);
}

void request(char *line) {
  char *end;
  uint32_t n = strtoul(line + 1, &end, 10);

  switch (line[0]) {
    case 'I':
      SerialUSB.println("27_usb_serial_pc " BOARD);
      break;
    case 'E':
      echo(n, false);
      break;
    case 'B':
      echo(n, true);
      break;
    case 'T':
      sendPattern(n);
      break;
    case 'C':
      clockError();
      break;
    case 'X':
      writeWhileClosed();
      break;
    case 'W':
      writeUnread();
      break;
    case 'R':
      SerialUSB.print("\nresult ");
      SerialUSB.print(result[0]);
      SerialUSB.print(' ');
      SerialUSB.println(result[1]);
      break;
    case 'L':
      readLate(n);
      break;
    case 'F':
      SerialUSB.print("tail");
      SerialUSB.flush();
      SerialUSB.end();
      delay(2000);
      SerialUSB.begin();
      break;
  }
}

void setup() {
  Serial.begin(115200);
  SerialUSB.begin();
}

void loop() {
  static char line[16];
  static uint8_t len;
  static uint32_t told;

  if (!SerialUSB && millis() - told > 2000) {
    told = millis();
    Serial.println("27_usb_serial_pc on " BOARD ": on the PC, run pc_check.py (in this sketch's folder)");
  }

  while (SerialUSB.available()) {
    char c = SerialUSB.read();

    if (c != '\n') {
      if (len < sizeof(line) - 1)
        line[len++] = c;
      continue;
    }
    line[len] = '\0';
    len = 0;
    request(line);
  }
}

#endif
