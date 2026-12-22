/** Release check 33: the bundled MIDIUSB library, on the MCU's own USB
 *  connector, next to SerialUSB.
 *
 *  Wiring: none. A cable from the MCU USB connector (J8 on FRDM-MCXA153, J23
 *  on FRDM-MCXA156, J12 on FRDM-MCXC444, J11 on FRDM-MCXN947 and
 *  FRDM-MCXN236) to the PC.
 *
 *  By hand: open docs/midi_check.html in Chrome or Edge, press "Start",
 *  choose the board, then "Test the round trip": 2,000 messages sent and
 *  2,000 back, "OK". Then press SW2: eight notes up the scale sound, 0.25s
 *  apart, and the page lists 60, 62, 64, 65, 67, 69, 71 and 72.
 *
 *  Each MIDI message goes back to the PC, and so does what SerialUSB gets.
 *  The LED blinks while the sketch runs.
 */

#include <MIDIUSB.h>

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

void setup() {
  pinMode(SW2, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  Serial.println("33_usb_midi: open docs/midi_check.html, test the round trip, then press SW2");
}

void loop() {
  digitalWrite(LED_BUILTIN, millis() / 500 % 2);
  echo();

  if (digitalRead(SW2) == HIGH)
    return;

  for (uint8_t pitch : {60, 62, 64, 65, 67, 69, 71, 72}) {
    MidiUSB.sendMIDI({0x09, 0x90, pitch, 100});
    echoFor(250);
    MidiUSB.sendMIDI({0x08, 0x80, pitch, 0});
  }

  while (digitalRead(SW2) == LOW)
    echo();
  echoFor(50);
}
