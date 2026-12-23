/** An SD card in a module on SPI: the sketch lists its files, then the PC has
 *  it as a USB drive. Experimental: a later version may change UsbDriveCard.
 *
 *  Wiring: the module's MOSI, MISO and SCK on D11, D12 and D13, its CS on D5,
 *  and 3.3V and GND. Not on FRDM-MCXC444.
 *
 *  A shield with a display or a touch panel on the same SPI: set the CS pins of
 *  those to OUTPUT and HIGH at the top of setup(), or the card isn't found.
 *
 *  The card has to be formatted already, as FAT16 or FAT32 (not exFAT, which
 *  cards over 32GB come with). Nothing here erases it.
 */

#include <UsbDrive.h>

#if defined(FRDM_MCXC444)

void setup() {
  Serial.begin(115200);
  Serial.println("UsbDriveCard isn't for FRDM-MCXC444");
}

#else

#include <UsbDriveCard.h>

UsbDriveCard sd(D5);
UsbDriveVolume card(sd);

void setup() {
  Serial.begin(115200);
  while (!Serial)
    ;

  UsbDriveFile root = card.open("/");
  if (!root) {
    Serial.println("No card, or not FAT16 or FAT32");
    return;
  }

  while (UsbDriveFile file = root.openNextFile()) {
    Serial.print(file.name());
    if (file.isDirectory()) {
      Serial.println('/');
    } else {
      Serial.print("  ");
      Serial.println(file.size());
    }
  }

  card.begin();  // from here on, the PC has the card
}

#endif

void loop() {
}
