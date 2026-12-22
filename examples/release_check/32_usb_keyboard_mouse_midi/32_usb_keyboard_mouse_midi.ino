/** Release check 32: Arduino's Keyboard and Mouse libraries and the bundled
 *  MIDIUSB, all on the MCU's own USB connector, next to SerialUSB.
 *
 *  Needs the official Keyboard (1.0.7) and Mouse (1.0.1) libraries from the
 *  Library Manager.
 *
 *  Wiring: none. A cable from the MCU USB connector (J8 on FRDM-MCXA153, J23
 *  on FRDM-MCXA156, J12 on FRDM-MCXC444, J11 on FRDM-MCXN947 and
 *  FRDM-MCXN236) to the PC.
 *
 *  By hand, with docs/midi_check.html open in Chrome or Edge:
 *    1. Press "Start", choose the board, then "Test the round trip": "OK",
 *       2,000 messages sent and 2,000 back.
 *    2. Set the keyboard input to plain English, put the pointer on the word
 *       "two" in the page's text field, and press SW2. The pointer goes round
 *       a square, the word is double-clicked, "mouse " is typed in its place,
 *       and eight notes up the scale sound. The page then says "OK" for the
 *       mouse, the keyboard and the notes.
 *  macOS opens its Keyboard Setup Assistant the first time: quit it.
 *
 *  Nothing is typed or clicked until SW2 is pressed. Each MIDI message goes
 *  back to the PC all the while, and so does what SerialUSB gets. The LED
 *  blinks while the sketch runs.
 */

#include <Keyboard.h>
#include <MIDIUSB.h>
#include <Mouse.h>

void echo() {
  uint8_t buf[64];
  int n = 0;

  while (n < (int)sizeof(buf) && SerialUSB.available())
    buf[n++] = SerialUSB.read();
  if (n)
    SerialUSB.write(buf, n);

  for (midiEventPacket_t e = MidiUSB.read(); e.header; e = MidiUSB.read())
    MidiUSB.sendMIDI(e);
  MidiUSB.flush();
}

void echoFor(uint32_t ms) {
  uint32_t start = millis();

  while (millis() - start < ms)
    echo();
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
  Serial.println("32_usb_keyboard_mouse_midi: open docs/midi_check.html, test the round trip, then press SW2 with the pointer on \"two\"");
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
  echoFor(60);
  Mouse.click();
  echoFor(300);
  Keyboard.print("mouse ");

  for (uint8_t pitch : {60, 62, 64, 65, 67, 69, 71, 72}) {
    MidiUSB.sendMIDI({0x09, 0x90, pitch, 100});
    echoFor(250);
    MidiUSB.sendMIDI({0x08, 0x80, pitch, 0});
  }

  Serial.print("200 moves in ");
  Serial.print(time);
  Serial.println(" ms (about 800, with a PC)");

  while (digitalRead(SW2) == LOW)
    echo();
  echoFor(50);
}
