// Passes what comes in on a software serial port to the Serial Monitor, and
// the other way round. Connect a 3.3V device: its TX to D10, its RX to D11.
#include <SoftwareSerial.h>

SoftwareSerial mySerial(10, 11);  // RX, TX

void setup() {
  Serial.begin(115200);
  mySerial.begin(9600);
}

void loop() {
  if (mySerial.available())
    Serial.write(mySerial.read());
  if (Serial.available())
    mySerial.write(Serial.read());
}
