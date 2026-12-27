/** What third-party libraries expect a core to have besides the functions:
 *  the headers some include by name (<pins_arduino.h>, <wiring_private.h>,
 *  <HardwareSerial.h>, <WString.h>, <avr/interrupt.h>), the binary
 *  constants (B101), StringSumHelper, SPI_HAS_TRANSACTION, Stream's
 *  timedRead(), and Arduino.h included from a C file (from_c.c, next to
 *  this one).
 *
 *  Building it is most of the test. Running it checks that the C file's
 *  calls reach the core's own functions.
 *
 *  Wiring: none. D2 must be left unconnected.
 *
 *  Automatic: reads "ALL OK" or "N FAILED" at the end.
 */

#include <pins_arduino.h>
#include <wiring_private.h>
#include <HardwareSerial.h>
#include <WString.h>
#include <avr/interrupt.h>

extern "C" {
int c_binary_constants(void);
int c_macros(void);
int c_pull_up(int pin);
int c_led(int level);
int c_interrupts(int pin);
unsigned long c_time_ms(void);
int c_text(void);
int c_shift(int pin);
}

int failCount = 0;

void check(const char *label, bool ok) {
  Serial.print(label);
  Serial.print(": ");
  Serial.println(ok ? "OK" : "FAIL");
  if (!ok)
    failCount++;
}

// as ArduinoHttpClient's HttpClient does
class OneByteStream : public Stream {
  bool taken = false;
public:
  int available() { return taken ? 0 : 1; }
  int peek() { return taken ? -1 : 'x'; }
  int read() {
    int c = peek();
    taken = true;
    return c;
  }
  size_t write(uint8_t) { return 1; }
  int next() { return timedPeek() < 0 ? -1 : timedRead(); }
};

// a sketch's own object named as the chip headers name a register pointer
struct Can {
  int id;
} CAN0 = {1};

// a library's way to be given a port
void hello(HardwareSerial &port) { port.println("library headers"); }

void setup() {
  Serial.begin(115200);
  while (!Serial)
    ;
  Serial.println("\n=== What libraries expect of a core ===");
  hello(Serial);

  check("binary constants", B0 == 0 && B101 == 5 && B00000001 == 1 && B11111111 == 255);
  int B1 = 7;  // still free as a name inside a function
  check("a local variable named B1", B1 == 7);

  cli();
  bool off = __get_PRIMASK();
  sei();
  check("a global object named CAN0", CAN0.id == 1);
  check("cli() and sei()", off && !__get_PRIMASK());

  char text[16];
  snprintf(text, sizeof(text), "%" PRIu32, (uint32_t)4000000000UL);
  check("PRIu32 without including <inttypes.h>", strcmp(text, "4000000000") == 0);

  StringSumHelper sum = String("a") + 1;
  check("StringSumHelper", sum == "a1");

#if defined(SPI_HAS_TRANSACTION)
  check("SPI_HAS_TRANSACTION", true);
#else
  check("SPI_HAS_TRANSACTION", false);
#endif

  OneByteStream s;
  s.setTimeout(20);
  check("a class derived from Stream calls timedRead()", s.next() == 'x' && s.next() == -1);
  check("Stream::getTimeout()", s.getTimeout() == 20);

  check("C: binary constants", c_binary_constants());
  check("C: macros", c_macros());
  check("C: pinMode() and digitalRead()", c_pull_up(D2));
  check("C: digitalWrite() HIGH", c_led(HIGH));
  check("C: digitalWrite() LOW", c_led(LOW));
  check("C: attachInterrupt()", c_interrupts(D2));
  unsigned long ms = c_time_ms();
  Serial.print("C: delay(20) took ");
  Serial.print(ms);
  Serial.println(" ms");
  check("C: delay(), millis() and micros()", ms >= 19 && ms <= 22);
  check("C: number to text", c_text());
  check("C: shiftIn()", c_shift(D2));

  if (failCount == 0) {
    Serial.println("ALL OK");
  } else {
    Serial.print(failCount);
    Serial.println(" FAILED");
  }
}

void loop() {
}
