/** The LED is on while the PC plays a note to the board over USB MIDI, and
 *  each message is printed on Serial.
 *
 *  Connect the MCU USB connector to the PC, and choose the board as the MIDI
 *  output of a program there.
 */

#include <MIDIUSB.h>

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);  // off: the LED is active-low
  Serial.begin(115200);
}

void loop() {
  midiEventPacket_t event = MidiUSB.read();

  if (event.header == 0)  // nothing has come
    return;

  uint8_t type = event.byte1 & 0xF0;

  if (type == 0x90 && event.byte3 > 0)
    digitalWrite(LED_BUILTIN, LOW);
  else if (type == 0x80 || type == 0x90)  // a note on with velocity 0 is a note off
    digitalWrite(LED_BUILTIN, HIGH);

  Serial.print(event.byte1, HEX);
  Serial.print(' ');
  Serial.print(event.byte2);
  Serial.print(' ');
  Serial.println(event.byte3);
}
