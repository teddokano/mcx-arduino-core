/** analogWrite() on pins without PWM hardware
 *
 *  Since 1.1.0 a timer interrupt makes the PWM on these pins, at 1kHz.
 *  D2, D4, D8 and D11 have no PWM hardware on any of the boards. Nothing
 *  to wire, but nothing else should drive these pins: the sketch reads back
 *  what it sends, and prints "ALL OK" or the number of failures.
 *
 *  After the checks the four pins stay on, each with a pulse width of its
 *  own (4, 251, 502 and 996us), for a logic analyzer.
 */

#include <Arduino.h>

const int PINS[] = { D2, D4, D8, D11 };
const int PIN_COUNT = sizeof(PINS) / sizeof(PINS[0]);

struct Pulses {
  int count;             // whole periods seen in 50ms
  unsigned long high;    // mean pulse width [us]
  unsigned long period;  // mean period [us]
};

int failCount = 0;

void check(const char *label, bool ok) {
  Serial.print(label);
  Serial.print(": ");
  Serial.println(ok ? "OK" : "FAIL");
  if (!ok)
    failCount++;
}

// Watches a pin's level itself: digitalRead() on an output gives what
// digitalWrite() set last
Pulses measure(int pin) {
  volatile uint32_t *in = portInputRegister(digitalPinToPort(pin));
  uint32_t mask = digitalPinToBitMask(pin);
  unsigned long begin = micros(), first = 0, last = 0, rise = 0, high = 0;
  int rises = 0;
  bool level = *in & mask;

  while (micros() - begin < 50000UL) {
    bool now = *in & mask;
    if (now == level)
      continue;
    level = now;
    unsigned long t = micros();
    if (now) {
      if (rises == 0)
        first = t;
      else
        high += last - rise;  // the pulse that ended before this rise
      rise = t;
      rises++;
    } else {
      last = t;
    }
  }

  Pulses p = { 0, 0, 0 };
  if (rises > 1) {
    p.count = rises - 1;
    p.high = high / p.count;
    p.period = (rise - first) / p.count;
  }
  return p;
}

bool near(unsigned long value, unsigned long expected, unsigned long tolerance) {
  return value + tolerance >= expected && value <= expected + tolerance;
}

void checkPwm(int pin, int value, int maxValue) {
  delay(3);
  Pulses p = measure(pin);
  unsigned long expected = 1000UL * value / maxValue;

  Serial.print("  "); Serial.print(p.count); Serial.print(" periods of ");
  Serial.print(p.period); Serial.print("us, high for "); Serial.print(p.high);
  Serial.print("us (expected "); Serial.print(expected); Serial.println("us)");
  Serial.print("D"); Serial.print(pin); Serial.print(" at ");
  Serial.print(value); Serial.print("/"); Serial.print(maxValue);
  check("", p.count >= 47 && near(p.period, 1000, 3) && near(p.high, expected, 8));
}

void checkLevel(const char *label, int pin, bool expected) {
  delay(3);
  volatile uint32_t *in = portInputRegister(digitalPinToPort(pin));
  uint32_t mask = digitalPinToBitMask(pin);
  bool steady = true;
  unsigned long begin = micros();

  while (micros() - begin < 5000UL)
    steady = steady && ((*in & mask) != 0) == expected;
  check(label, steady);
}

void setup() {
  Serial.begin(115200);
  while (!Serial)
    ;
  Serial.println("\n=== analogWrite() on pins without PWM hardware ===");

  for (int pin : PINS)
    for (int value : { 32, 128, 224 }) {
      analogWrite(pin, value);
      checkPwm(pin, value, 255);
    }

  // All four at once, each with its own duty
  for (int i = 0; i < PIN_COUNT; i++)
    analogWrite(PINS[i], 40 + 50 * i);
  for (int i = 0; i < PIN_COUNT; i++)
    checkPwm(PINS[i], 40 + 50 * i, 255);

  analogWriteResolution(12);
  analogWrite(D2, 1000);
  checkPwm(D2, 1000, 4095);
  analogWriteResolution(8);

  // 0 and the maximum are plain levels; the other pins go on
  analogWrite(D2, 0);
  checkLevel("D2 at 0 stays LOW", D2, LOW);
  analogWrite(D2, 255);
  checkLevel("D2 at 255 stays HIGH", D2, HIGH);
  checkPwm(D4, 90, 255);

  // digitalWrite() and pinMode() end the PWM, and analogWrite() starts it again
  analogWrite(D2, 128);
  digitalWrite(D2, HIGH);
  checkLevel("digitalWrite(D2, HIGH) ends its PWM", D2, HIGH);
  analogWrite(D2, 128);
  checkPwm(D2, 128, 255);
  pinMode(D2, INPUT_PULLUP);
  checkLevel("pinMode(D2, INPUT_PULLUP) ends its PWM", D2, HIGH);
  analogWrite(D2, 64);
  checkPwm(D2, 64, 255);

  Serial.println();
  if (failCount == 0) {
    Serial.println("ALL OK");
  } else {
    Serial.print(failCount);
    Serial.println(" FAILED");
  }

  analogWrite(D2, 1);
  analogWrite(D4, 64);
  analogWrite(D8, 128);
  analogWrite(D11, 254);
}

void loop() {
}
