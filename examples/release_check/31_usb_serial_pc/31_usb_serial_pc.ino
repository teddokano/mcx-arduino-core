/** Release check 31: SerialUSB, the serial port on the MCU's own USB
 *  connector, against a PC.
 *
 *  Wiring: none. Two cables to the PC: the MCU-Link USB, as always, and the
 *  MCU USB connector (J8 on FRDM-MCXA153, J23 on FRDM-MCXA156, J12 on
 *  FRDM-MCXC444, J11 on FRDM-MCXN947 and FRDM-MCXN236).
 *
 *  Automatic, on the PC: run pc_check.py, in this folder, which prints
 *  "ALL OK" or "N FAILED". This side only does what that script asks, one
 *  line a request; Serial says what to run.
 *
 *  The RGB LED says what to do at the end: blinking blue, unplug the cable
 *  from the MCU USB connector; steady blue, plug it in again. Then steady
 *  green is "ALL OK", and steady red is "N FAILED".
 */

#include <Arduino.h>

#if defined(FRDM_MCXA153)
#define BOARD "FRDM-MCXA153"
#elif defined(FRDM_MCXA156)
#define BOARD "FRDM-MCXA156"
#elif defined(FRDM_MCXN947)
#define BOARD "FRDM-MCXN947"
#elif defined(FRDM_MCXN236)
#define BOARD "FRDM-MCXN236"
#elif defined(FRDM_MCXC444)
#define BOARD "FRDM-MCXC444"
#else
#error "31_usb_serial_pc: which board is this?"
#endif

uint8_t buf[256];

// The number of the PC's latest 1ms frame, its low 8 bits
uint8_t frameNumber() {
#if defined(FRDM_MCXN947) || defined(FRDM_MCXN236)
  // In 125us, and it changes on another clock than the core's: a read can
  // catch it half changed, but not twice the same
  uint32_t a, b = USBHS1__USBC->FRINDEX >> 3;
  do {
    a = b;
    b = USBHS1__USBC->FRINDEX >> 3;
  } while (a != b);
  return b;
#elif defined(FRDM_MCXA153) || defined(FRDM_MCXA156) || defined(FRDM_MCXC444)
  return USB0->FRMNUML;
#else
#error "31_usb_serial_pc: which board is this?"
#endif
}

// The results the PC can't be told at once: its port is closed or unread
uint32_t result[2];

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
  uint8_t last = frameNumber();
  bool started = false;

  while (frames < FRAMES && millis() - timeout < 4000) {
    uint8_t now = frameNumber();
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

void led(int pin) {  // this one on, the others off; -1 for none
  digitalWrite(LEDR, pin == LEDR ? LOW : HIGH);
  digitalWrite(LEDG, pin == LEDG ? LOW : HIGH);
  digitalWrite(LEDB, pin == LEDB ? LOW : HIGH);
}

enum { NOTHING, UNPLUG, PLUG_IN, BACK } cable = NOTHING;

// Shows what to do with the cable. The PC's frames stop when it is out. If
// the contact only bounced, the cable goes out once more after it was back
void showCable() {
  static uint8_t frame;
  static uint32_t seen;

  if (cable == NOTHING)
    return;

  uint8_t now = frameNumber();
  if (now != frame) {
    frame = now;
    seen = millis();
  }
  bool out = millis() - seen > 100;

  if (cable != PLUG_IN) {
    if (cable == UNPLUG)
      led(millis() / 250 % 2 ? LEDB : -1);
    if (out) {
      cable = PLUG_IN;
      result[0] = SerialUSB ? 1 : 0;  // the PC had the port open
      result[1] = 0;
    }
  } else if (out) {
    led(LEDB);
  } else {
    led(-1);
    cable = BACK;
  }
}

void request(char *line) {
  char *end;
  uint32_t n = strtoul(line + 1, &end, 10);

  switch (line[0]) {
    case 'I':
      led(-1);
      cable = NOTHING;
      SerialUSB.println("31_usb_serial_pc " BOARD);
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
    case 'U':
      cable = UNPLUG;
      result[0] = 0xFFFFFFFF;  // not out yet
      break;
    case 'D':
      cable = NOTHING;
      led(n ? LEDR : LEDG);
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
  pinMode(LEDR, OUTPUT);
  pinMode(LEDG, OUTPUT);
  pinMode(LEDB, OUTPUT);
  led(-1);
  Serial.begin(115200);
  SerialUSB.begin();
}

void loop() {
  static char line[16];
  static uint8_t len;
  static uint32_t told;

  if (!SerialUSB && millis() - told > 2000) {
    told = millis();
    Serial.println("31_usb_serial_pc on " BOARD ": on the PC, run pc_check.py (in this sketch's folder)");
  }

  showCable();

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
