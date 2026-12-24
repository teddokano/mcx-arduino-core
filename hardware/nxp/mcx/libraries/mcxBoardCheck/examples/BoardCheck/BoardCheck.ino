/** Is the board all right?
 *
 *  Checks the board and the board package with no wiring. Take the shields
 *  and wires off first, upload it, open the Serial Monitor at 115200 and
 *  press RESET.
 *
 *  - It prints the board, the version of mcx-arduino-core and what it found.
 *    When you ask for help, paste the text between the two lines of ====.
 *  - The RGB LED lights red, green and blue in turn, over and over.
 *  - Press SW2 and SW3: each press is printed.
 *
 *  @author  Tedd OKANO
 *
 *  Released under the MIT license
 */

#include <Wire.h>

// The sensor on each board, the bus it is on, and a pin with an ADC
#if defined(FRDM_MCXA153)
#define BOARD "FRDM-MCXA153"
#define SENSOR_WIRE Wire1
#define SENSOR_THERMOMETER 1
#define ANALOG_PIN A0
#define ANALOG_NAME "A0"
#elif defined(FRDM_MCXA156)
#define BOARD "FRDM-MCXA156"
#define SENSOR_WIRE Wire
#define SENSOR_THERMOMETER 1
#define ANALOG_PIN A0
#define ANALOG_NAME "A0"
#elif defined(FRDM_MCXN947)
#define BOARD "FRDM-MCXN947"
#define SENSOR_WIRE Wire1
#define SENSOR_THERMOMETER 1
#define ANALOG_PIN A2  // A0 and A1 have no ADC on this board
#define ANALOG_NAME "A2"
#elif defined(FRDM_MCXN236)
#define BOARD "FRDM-MCXN236"
#define SENSOR_WIRE Wire1
#define SENSOR_THERMOMETER 0
#define ANALOG_PIN A0
#define ANALOG_NAME "A0"
#elif defined(FRDM_MCXC444)
#define BOARD "FRDM-MCXC444"
#define SENSOR_WIRE Wire1
#define SENSOR_THERMOMETER 0
#define ANALOG_PIN A0
#define ANALOG_NAME "A0"
#else
#error "This sketch has no settings for this board yet"
#endif

#if SENSOR_THERMOMETER
const uint8_t SENSOR_ADDRESS = 0x48;  // P3T1755
const uint8_t SENSOR_REGISTER = 0x00;  // the temperature, two bytes
#else
const uint8_t SENSOR_ADDRESS = 0x18;  // FXLS8974CF
const uint8_t SENSOR_REGISTER = 0x13;  // WHO_AM_I, one byte
#endif

const int LEDS[] = { LEDR, LEDG, LEDB };
const int BUTTONS[] = { SW2, SW3 };
const char *const BUTTON_NAMES[] = { "SW2", "SW3" };
int before[] = { HIGH, HIGH };

void checkSensor() {
  const uint8_t size = SENSOR_THERMOMETER ? 2 : 1;

  SENSOR_WIRE.begin();
  SENSOR_WIRE.beginTransmission(SENSOR_ADDRESS);
  SENSOR_WIRE.write(SENSOR_REGISTER);
  uint8_t error = SENSOR_WIRE.endTransmission(false);

  if (error || SENSOR_WIRE.requestFrom(SENSOR_ADDRESS, size) != size) {
    Serial.print("NG: no answer (error ");
    Serial.print(error);
    Serial.println(")");
    return;
  }

#if SENSOR_THERMOMETER
  int16_t raw = SENSOR_WIRE.read() << 8;
  raw |= SENSOR_WIRE.read();
  float t = raw / 256.0;
  Serial.print(t > -20 && t < 70 ? "OK: " : "NG: ");
  Serial.print(t, 1);
  Serial.println(" degrees C");
#else
  int id = SENSOR_WIRE.read();
  Serial.print(id == 0x86 ? "OK: ID 0x" : "NG: ID 0x");
  Serial.println(id, HEX);
#endif
}

void report() {
  Serial.println();
  Serial.println("==== BoardCheck ====");
  Serial.println("Board:   " BOARD);
  Serial.println("Core:    mcx-arduino-core " MCX_ARDUINO_CORE_VERSION_STR);
  Serial.print("Clock:   ");
  Serial.print(F_CPU / 1000000);
  Serial.println(" MHz");
  Serial.println("Built:   " __DATE__ " " __TIME__);

  uint32_t start = micros();
  delay(100);
  uint32_t took = micros() - start;
  Serial.print("Timing:  ");
  Serial.print(took >= 99000 && took <= 102000 ? "OK: " : "NG: ");
  Serial.print("delay(100) took ");
  Serial.print(took);
  Serial.println(" us");

  Serial.print(SENSOR_THERMOMETER ? "Sensor:  P3T1755 " : "Sensor:  FXLS8974CF ");
  checkSensor();

  Serial.print("Analog:  " ANALOG_NAME " reads ");
  Serial.print(analogRead(ANALOG_PIN));
  Serial.println(" (anything from 0 to 1023: nothing is connected)");

  for (int i = 0; i < 2; i++) {
    Serial.print("Button:  ");
    Serial.print(BUTTON_NAMES[i]);
    Serial.println(digitalRead(BUTTONS[i]) == HIGH ? " OK: not pressed" : " NG: reads as pressed");
  }
  Serial.println("====================");
  Serial.println("The LED should light red, green and blue in turn.");
  Serial.println("Press SW2 and SW3: each press is printed here.");
}

void setup() {
  Serial.begin(115200);

  for (int led : LEDS) {
    pinMode(led, OUTPUT);
    digitalWrite(led, HIGH);  // off: the LEDs light when LOW
  }
  for (int button : BUTTONS)
    pinMode(button, INPUT_PULLUP);
  delay(10);

  report();
}

void loop() {
  int lit = millis() / 700 % 3;

  for (int i = 0; i < 3; i++)
    digitalWrite(LEDS[i], i == lit ? LOW : HIGH);

  for (int i = 0; i < 2; i++) {
    int now = digitalRead(BUTTONS[i]);
    if (now != before[i] && now == LOW) {
      Serial.print(BUTTON_NAMES[i]);
      Serial.println(" pressed");
    }
    before[i] = now;
  }
  delay(20);  // rides out the buttons' bounce
}
