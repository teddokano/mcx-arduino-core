/** Press SW2, and the board plays a scale on the PC, over USB MIDI.
 *
 *  Connect the MCU USB connector to the PC, and open a program there that
 *  plays what a MIDI keyboard sends.
 */

#include <MIDIUSB.h>

const uint8_t CHANNEL = 0;  // 0 to 15, for MIDI channels 1 to 16

void noteOn(uint8_t pitch, uint8_t velocity) {
  midiEventPacket_t event = {0x09, (uint8_t)(0x90 | CHANNEL), pitch, velocity};
  MidiUSB.sendMIDI(event);
  MidiUSB.flush();
}

void noteOff(uint8_t pitch) {
  midiEventPacket_t event = {0x08, (uint8_t)(0x80 | CHANNEL), pitch, 0};
  MidiUSB.sendMIDI(event);
  MidiUSB.flush();
}

void setup() {
  pinMode(SW2, INPUT_PULLUP);
}

void loop() {
  if (digitalRead(SW2) == HIGH)
    return;

  for (uint8_t pitch : {60, 62, 64, 65, 67, 69, 71, 72}) {  // 60 is middle C
    noteOn(pitch, 100);
    delay(250);
    noteOff(pitch);
  }
}
