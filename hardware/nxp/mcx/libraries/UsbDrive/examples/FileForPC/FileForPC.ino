/** The sketch writes a file, and the PC opens it from a USB drive.
 *
 *  Connect the MCU USB connector to the PC. A drive named "MCX DRIVE" shows
 *  up, with readings.csv in it: 100 readings of A2. Eject it on the PC before
 *  the cable is unplugged or another sketch is uploaded.
 */

#include <UsbDrive.h>

#if defined(FRDM_MCXA153)
// No flash to spare on this board: an SD card on D11 to D13, its CS on D5
#include <UsbDriveCard.h>
UsbDriveCard sd(D5);
UsbDriveVolume UsbDrive(sd);
#endif

void setup() {
  Serial.begin(115200);

  UsbDriveFile file = UsbDrive.open("/readings.csv", "w");
  if (!file) {
    Serial.println("The file can't be written");
    return;
  }

  file.println("ms,A2");
  for (int i = 0; i < 100; i++) {
    file.print(millis());
    file.print(',');
    file.println(analogRead(A2));
    delay(10);
  }
  file.close();

  UsbDrive.begin();  // from here on, the PC has the drive
  Serial.println("The PC can open readings.csv now");
}

void loop() {
}
