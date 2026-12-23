/** A log the sketch goes on writing, and shows to the PC on a button.
 *
 *  Connect the MCU USB connector to the PC. A2 is read every second, and
 *  log.csv gets a minute's readings at a time: every write wears the flash.
 *  Press SW2, and the PC has the drive: the LED is on, and nothing is logged.
 *  Eject the drive on the PC, and the log goes on within a minute.
 */

#include <UsbDrive.h>

#if defined(FRDM_MCXA153)
// No flash to spare on this board: an SD card on D11 to D13, its CS on D5
#include <UsbDriveCard.h>
UsbDriveCard sd(D5);
UsbDriveVolume UsbDrive(sd);
#endif

const uint32_t LIMIT = 50000;  // bytes; then the log starts anew

struct Reading {
  uint32_t ms;
  int value;
} readings[60];

int count = 0;
bool shown = false;
uint32_t last = 0;

void led(bool on) {
  digitalWrite(LED_BUILTIN, on ? LOW : HIGH);
}

// @return false while the PC has the drive: the file doesn't open for writing
bool save() {
  UsbDriveFile log = UsbDrive.open("/log.csv", "a");

  if (log && log.size() > LIMIT) {
    log.close();
    log = UsbDrive.open("/log.csv", "w");
  }
  if (!log)
    return false;

  for (int i = 0; i < count; i++) {
    log.print(readings[i].ms);
    log.print(',');
    log.println(readings[i].value);
  }
  return log.close();  // it is in the flash after this, even if the power goes
}

void setup() {
  pinMode(SW2, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);
  led(false);
}

void loop() {
  if (digitalRead(SW2) == LOW) {
    if (shown) {  // pressed again: take the drive back, for when no PC is there
      shown = !UsbDrive.end();
    } else {
      if (save())
        count = 0;
      shown = UsbDrive.begin();
    }
    led(shown);
    while (digitalRead(SW2) == LOW)
      ;
    delay(50);
  }

  if (millis() - last >= 1000) {
    last = millis();
    readings[count++] = {last, analogRead(A2)};
    if (count == 60) {
      if (save()) {
        shown = false;  // the PC has ejected it
        led(shown);
      }
      count = 0;  // not saved, they are lost
    }
  }
}
