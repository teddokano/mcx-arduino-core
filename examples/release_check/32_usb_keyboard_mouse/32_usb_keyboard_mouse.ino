/** Release check 32: Arduino's Keyboard and Mouse libraries, on the MCU's own
 *  USB connector, next to SerialUSB.
 *
 *  Needs the official Keyboard (1.0.7) and Mouse (1.0.1) libraries from the
 *  Library Manager.
 *
 *  Wiring: none. A cable from the MCU USB connector (J8 on FRDM-MCXA153, J23
 *  on FRDM-MCXA156, J12 on FRDM-MCXC444, J11 on FRDM-MCXN947 and
 *  FRDM-MCXN236) to the PC.
 *
 *  By hand: nothing is typed or clicked until SW2 is pressed. Open a text
 *  editor with some text in it, set the keyboard input to plain English, put
 *  the pointer on a word and press SW2. Expected each time: the pointer goes
 *  round a square, back to about where it was; the word is double-clicked,
 *  which selects it; and "mouse " is typed in its place. macOS opens its
 *  Keyboard Setup Assistant the first time: quit it.
 *
 *  SerialUSB sends back what it gets all the while, for a terminal on the PC.
 *  The LED blinks while the sketch runs.
 */

#include <Keyboard.h>
#include <Mouse.h>

void echo() {
  uint8_t buf[64];
  int n = 0;

  while (n < (int)sizeof(buf) && SerialUSB.available())
    buf[n++] = SerialUSB.read();
  if (n)
    SerialUSB.write(buf, n);
}

void side(int x, int y) {
  for (int i = 0; i < 50; i++) {
    Mouse.move(x, y);
    echo();
  }
}

void setup() {
  pinMode(SW2, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  Keyboard.begin();
  Mouse.begin();
  Serial.println("32_usb_keyboard_mouse: pointer on a word in a text editor, then press SW2");
}

void loop() {
  digitalWrite(LED_BUILTIN, millis() / 500 % 2);
  echo();

  if (digitalRead(SW2) == HIGH)
    return;

  uint32_t start = millis();
  side(3, 0);
  side(0, 3);
  side(-3, 0);
  side(0, -3);
  uint32_t time = millis() - start;

  Mouse.click();
  delay(60);
  Mouse.click();
  delay(300);
  Keyboard.print("mouse ");

  Serial.print("200 moves in ");
  Serial.print(time);
  Serial.println(" ms (about 800, with a PC)");

  while (digitalRead(SW2) == LOW)
    echo();
  delay(50);
}
