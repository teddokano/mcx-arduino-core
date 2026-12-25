/** SoftwareSerial, the bundled library, against itself and against a
 *  hardware UART.
 *
 *  First on single pins: an object whose RX and TX are one pin hears what it
 *  sends. That checks begin(), listen(), peek(), overflow(), inverted logic,
 *  the bit rate against millis(), and EEPROM writes between bytes.
 *
 *  Then through the jumpers: SoftwareSerial to Serial1 and back, both ways at
 *  once, at 9600, 19200 and 38400 baud, and again at the first two with two
 *  servos, analogWrite() on pins without PWM and tone() running, whose timer
 *  interrupts delay SoftwareSerial's.
 *
 *  Wiring: two jumpers, and nothing on D4 and D5.
 *    FRDM-MCXA153, FRDM-MCXA156, FRDM-MCXN236: D1-D2, D0-D3
 *    FRDM-MCXN947: MB_TX-D2, MB_RX-D3 (Serial1 is on the MikroBus header)
 *    FRDM-MCXC444: D2-D3 only. It has no Serial1: SoftwareSerial sends to
 *    another SoftwareSerial
 *
 *  It writes 20 bytes of the EEPROM. D6 to D9, D11 and D12 carry pulses for
 *  a few seconds.
 *
 *  Automatic: reads "ALL OK" or "N FAILED" at the end, after about 15 seconds.
 */

#include <Arduino.h>
#include <EEPROM.h>
#include <Servo.h>
#include <SoftwareSerial.h>

const int SOFT_RX = D2;
const int SOFT_TX = D3;

#if defined(FRDM_MCXC444)
#define NO_SERIAL1
#elif !defined(FRDM_MCXA153) && !defined(FRDM_MCXA156) && !defined(FRDM_MCXN236) && !defined(FRDM_MCXN947)
#error "This sketch has no settings for this board yet"
#endif

const int BLOCK = 40;  // bytes sent before the other side reads them
const int BLOCKS = 10;

SoftwareSerial one(D4, D4);
SoftwareSerial other(D5, D5);
SoftwareSerial inverse(D5, D5, true);
SoftwareSerial soft(SOFT_RX, SOFT_TX);

Servo servoA, servoB;

int failures = 0;

void check(const String &name, bool ok) {
  Serial.print(ok ? "  OK    " : "  FAIL  ");
  Serial.println(name);
  if (!ok)
    failures++;
}

// What a port sent to itself comes back, all of it and nothing more
bool echoes(SoftwareSerial &port, const char *text) {
  while (port.read() >= 0)
    ;
  port.print(text);
  delay(3);
  String got;
  while (port.available())
    got += (char)port.read();
  return got == text;
}

void singlePins() {
  Serial.println("--- on one pin: D4, D5 ---");

  one.begin(9600);
  check("begin() listens", one.isListening());
  check("hears itself at 9600", echoes(one, "hello, world"));

  other.begin(19200);
  check("the last begin() listens, and no other", other.isListening() && !one.isListening());
  check("hears itself at 19200", echoes(other, "hello again"));
  one.print("lost");
  delay(3);
  check("one that doesn't listen receives nothing", one.available() == 0 && other.available() == 0);
  check("listen() is true, and false when it listens already", one.listen() && !one.listen());
  check("hears itself after listen()", echoes(one, "back"));

  one.print("xyz");
  delay(3);
  check("peek() leaves the byte", one.peek() == 'x' && one.available() == 3 && one.read() == 'x' && one.peek() == 'y');
  while (one.read() >= 0)
    ;

  for (int i = 0; i < 70; i++)
    one.write(i);
  delay(3);
  check("63 bytes wait of 70", one.available() == 63);
  check("overflow() says so, once", one.overflow() && !one.overflow());
  bool ok = true;
  for (int i = 0; i < 63; i++)
    ok = (one.read() == i) && ok;
  check("and they are the first ones", ok);

  check("stopListening() is true, then false", one.stopListening() && !one.stopListening());

  inverse.begin(9600);
  delay(1);
  check("inverted logic: LOW between bytes", digitalRead(D5) == LOW);
  check("inverted logic: hears itself", echoes(inverse, "inverse \x01\x80 logic"));
  inverse.end();
  check("end() stops listening", !inverse.isListening());

  one.begin(2400);
  unsigned long ms = millis();
  for (int i = 0; i < 240; i++)
    one.write(0x55);
  ms = millis() - ms;
  check("240 bytes at 2400 baud take 999 - 1003 ms: " + String(ms), ms >= 999 && ms <= 1003);

  one.begin(9600);
  ok = true;
  for (int i = 0; i < 20; i++) {
    EEPROM.write(i, EEPROM.read(i) + 1);
    ok = echoes(one, "between writes") && ok;
  }
  check("EEPROM writes between bytes do no harm", ok);
  one.end();
}

// Sends blocks both ways at once and counts the bytes that came out wrong
// or not at all. Serial1 sends from its interrupt while soft.write() waits.
void bothWays(long baud, const char *with) {
  uint8_t down[BLOCK];
  int badDown = 0;

#if defined(NO_SERIAL1)
  SoftwareSerial &peer = soft;  // D3 to D2, itself
  soft.begin(baud);
#else
  uint8_t up[BLOCK];
  int badUp = 0;
  HardwareSerial &peer = Serial1;
  Serial1.begin(baud);
  soft.begin(baud);
#endif
  delay(3);
  while (soft.read() >= 0)
    ;
  while (peer.read() >= 0)
    ;

  for (int b = 0; b < BLOCKS; b++) {
    for (int i = 0; i < BLOCK; i++)
      down[i] = random(256);
#if !defined(NO_SERIAL1)
    for (int i = 0; i < BLOCK; i++)
      up[i] = random(256);
    Serial1.write(up, BLOCK);
#endif
    for (int i = 0; i < BLOCK; i++)
      soft.write(down[i]);
    peer.flush();
    delay(3);

    int n = 0;
    while (peer.available()) {
      int c = peer.read();
      if (n >= BLOCK || c != down[n])
        badDown++;
      n++;
    }
    if (n < BLOCK)
      badDown += BLOCK - n;
#if !defined(NO_SERIAL1)
    n = 0;
    while (soft.available()) {
      int c = soft.read();
      if (n >= BLOCK || c != up[n])
        badUp++;
      n++;
    }
    if (n < BLOCK)
      badUp += BLOCK - n;
#endif
  }
  soft.end();
  String at = String(baud) + with + ": ";
#if defined(NO_SERIAL1)
  check(at + badDown + " of 400 wrong, D3 to D2", badDown == 0);
#else
  check(at + badDown + " of 400 wrong to Serial1, " + badUp + " from it", badDown == 0 && badUp == 0);
#endif
}

void setup() {
  Serial.begin(115200);
  while (!Serial)
    ;

  Serial.println("=== SoftwareSerial ===");
  singlePins();

  Serial.println("--- through the jumpers ---");
  bothWays(9600, "");
  bothWays(19200, "");
  bothWays(38400, "");

  servoA.attach(D7);
  servoB.attach(D8);
  servoA.write(60);
  servoB.write(120);
  analogWrite(D12, 77);
  analogWrite(D11, 130);
  analogWrite(D9, 200);
  tone(D6, 2000);
  bothWays(9600, " with servos, PWM and tone()");
  bothWays(19200, " with servos, PWM and tone()");
  noTone(D6);
  servoA.detach();
  servoB.detach();
  digitalWrite(D12, LOW);
  digitalWrite(D11, LOW);
  digitalWrite(D9, LOW);

  Serial.println();
  if (failures == 0) {
    Serial.println("ALL OK");
  } else {
    Serial.print(failures);
    Serial.println(" FAILED");
  }
}

void loop() {}
