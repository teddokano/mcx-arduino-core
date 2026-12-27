/** Release check 33: UsbDrive, files the sketch and the PC share, on the MCU's
 *  own USB connector.
 *
 *  Wiring: that of 31: two cables to the PC, the MCU-Link USB and the MCU USB
 *  connector (J8 on FRDM-MCXA153, J23 on FRDM-MCXA156, J12 on FRDM-MCXC444,
 *  J11 on FRDM-MCXN947 and FRDM-MCXN236). FRDM-MCXA153 also needs an SD card,
 *  on the shield of 23 (CS on D5).
 *
 *  Automatic, on the PC: run pc_check.py, in this folder, which prints
 *  "ALL OK" or "N FAILED". This side only does what that script asks, one
 *  line a request; Serial says what to run. The RGB LED is green at the end
 *  for "ALL OK", red for "N FAILED".
 *
 *  Overwrites the EEPROM, and the folder check33 on the drive.
 */

#include <Arduino.h>
#include <EEPROM.h>
#include <UsbDrive.h>

#if defined(FRDM_MCXA153)
#define BOARD "FRDM-MCXA153"
#include <UsbDriveCard.h>
UsbDriveCard sd(D5);
UsbDriveVolume UsbDrive(sd);
#elif defined(FRDM_MCXA156)
#define BOARD "FRDM-MCXA156"
#elif defined(FRDM_MCXN947)
#define BOARD "FRDM-MCXN947"
#elif defined(FRDM_MCXN236)
#define BOARD "FRDM-MCXN236"
#elif defined(FRDM_MCXC444)
#define BOARD "FRDM-MCXC444"
#else
#error "33_usb_drive: which board is this?"
#endif

#define FOLDER "/check33/"

int failed;

void check(const char *label, bool ok) {
  SerialUSB.print(label);
  SerialUSB.println(ok ? ": OK" : ": FAIL");
  if (!ok)
    failed++;
}

// Every answer to a request ends in such a line
void answer(uint32_t a, uint32_t b = 0) {
  SerialUSB.print("= ");
  SerialUSB.print(a);
  SerialUSB.print(' ');
  SerialUSB.println(b);
}

// The bytes both sides write and expect in a file: seed makes each its own
uint8_t pattern(uint32_t i, uint32_t seed) {
  return i * 7 + (i >> 8) + seed * 31;
}

bool writeFile(const char *path, uint32_t size, uint32_t seed) {
  UsbDriveFile f = UsbDrive.open(path, "w");
  uint8_t part[100];  // not a divisor of 512

  if (!f)
    return false;
  for (uint32_t i = 0; i < size;) {
    uint32_t n = 0;
    while (n < sizeof(part) && i < size)
      part[n++] = pattern(i++, seed);
    if (f.write(part, n) != n)
      return false;
  }
  return f.close();
}

// @return how many bytes are as writeFile() makes them
uint32_t sameFile(const char *path, uint32_t seed) {
  UsbDriveFile f = UsbDrive.open(path);
  uint8_t part[100];
  uint32_t same = 0;
  uint32_t at = 0;
  int n;

  while ((n = f.read(part, sizeof(part))) > 0)
    for (int i = 0; i < n; i++)
      same += part[i] == pattern(at++, seed);
  return same;
}

uint32_t eepromSum() {
  uint32_t sum = 2166136261u;
  for (int i = 0; i < (int)EEPROM.length(); i++)
    sum = (sum ^ EEPROM.read(i)) * 16777619u;
  return sum;
}

void removeFiles() {
  // The "._" ones are macOS's, 4KB each, beside the files it writes
  for (const char *name : {"big.bin", "moved.bin", "log.txt", "id.txt", "pc0.bin", "pc1.bin", "pc2.bin", "after.bin", "eeprom.txt",
                           "._pc0.bin", "._pc1.bin", "._pc2.bin"}) {
    char path[32];
    snprintf(path, sizeof(path), FOLDER "%s", name);
    UsbDrive.remove(path);
  }
}

// What needs no PC. Leaves the file id.txt, by which the PC knows the drive
void selfTest(uint32_t id) {
  failed = 0;

  check("the drive is there", UsbDrive.totalBytes() > 0);
  removeFiles();
  UsbDrive.mkdir("/check33");
  check("a folder", UsbDrive.exists("/check33"));

  check("20KB written", writeFile(FOLDER "big.bin", 20000, 1));
  check("20KB read back", sameFile(FOLDER "big.bin", 1) == 20000);
  check("renamed", UsbDrive.rename(FOLDER "big.bin", FOLDER "moved.bin") && !UsbDrive.exists(FOLDER "big.bin")
                     && sameFile(FOLDER "moved.bin", 1) == 20000);

  uint32_t before = UsbDrive.freeBytes();
  check("removed, and the room is back", UsbDrive.remove(FOLDER "moved.bin") && UsbDrive.freeBytes() >= before + 20000);

  for (int i = 0; i < 20; i++) {
    UsbDriveFile log = UsbDrive.open(FOLDER "log.txt", "a");
    log.println("twelve bytes");  // and CR LF
  }
  {
    UsbDriveFile log = UsbDrive.open(FOLDER "log.txt");
    check("20 lines appended", log.size() == 20 * 14);
    log.seek(14 * 19);
    check("the last one read", log.readStringUntil('\r') == "twelve bytes");
  }
  {
    UsbDriveFile f = UsbDrive.open(FOLDER "id.txt", "w");
    f.print(id);
    check("begin() refused with a file open for writing", !UsbDrive.begin());
  }
  check("everything saved", UsbDrive.saved() && UsbDrive.errors() == 0);
  answer(failed);
}

bool eepromBusy = false;
uint32_t eepromWrites;

void led(int pin) {  // this one on, the others off; -1 for none
  digitalWrite(LEDR, pin == LEDR ? LOW : HIGH);
  digitalWrite(LEDG, pin == LEDG ? LOW : HIGH);
  digitalWrite(LEDB, pin == LEDB ? LOW : HIGH);
}

void request(char *line) {
  char *name = line + 1;
  char *space = strchr(line, ' ');
  uint32_t n = space ? strtoul(space + 1, nullptr, 10) : strtoul(line + 1, nullptr, 10);
  uint32_t seed = space && strchr(space + 1, ' ') ? strtoul(strchr(space + 1, ' ') + 1, nullptr, 10) : 0;
  char path[40];

  if (space)
    *space = '\0';
  snprintf(path, sizeof(path), FOLDER "%s", name);

  switch (line[0]) {
    case 'I':
      led(-1);
      SerialUSB.println("33_usb_drive " BOARD);
      break;
    case 'F':  // KB free, without what an earlier run has left
      removeFiles();
      answer(UsbDrive.freeBytes() / 1024);
      break;
    case 'E':  // erase the whole drive
      answer(UsbDrive.format());
      break;
    case 'S':  // self test
      selfTest(n);
      break;
    case 'B':  // show the drive
      answer(UsbDrive.begin());
      break;
    case 'P':  // has the PC the drive?
      answer(UsbDrive ? 1 : 0);
      break;
    case 'C':  // compare a file: "Cname seed"
      answer(sameFile(path, n));
      break;
    case 'W':  // write one: "Wname size seed"
      answer(writeFile(path, n, seed), UsbDrive.errors());
      break;
    case 'G':  // EEPROM written all the time from here on
      eepromWrites = 0;
      eepromBusy = true;
      answer(1);
      break;
    case 'X':  // until here
      eepromBusy = false;
      answer(eepromWrites);
      break;
    case 'K':  // keep the EEPROM's sum on the drive, for after the reset
      {
        UsbDriveFile f = UsbDrive.open(FOLDER "eeprom.txt", "w");
        f.print(eepromSum());
        answer(f.close());
      }
      break;
    case 'V':  // is it the same?
      {
        UsbDriveFile f = UsbDrive.open(FOLDER "eeprom.txt");
        answer(f && f.readString() == String(eepromSum()));
      }
      break;
    case 'N':  // take the drive back
      UsbDrive.end();
      break;
    case 'Z':
      NVIC_SystemReset();
      break;
    case 'D':
      led(n ? LEDR : LEDG);
      break;
  }
}

void setup() {
  pinMode(LEDR, OUTPUT);
  pinMode(LEDG, OUTPUT);
  pinMode(LEDB, OUTPUT);
  led(-1);
#if defined(FRDM_MCXA153)
  for (int cs : {D10, D4}) {  // the shield's LCD and touch panel off the bus
    pinMode(cs, OUTPUT);
    digitalWrite(cs, HIGH);
  }
#endif
  Serial.begin(115200);
  SerialUSB.begin();
}

void loop() {
  static char line[40];
  static uint8_t len;
  static uint32_t told;

  if (!SerialUSB && millis() - told > 2000) {
    told = millis();
    Serial.println("33_usb_drive on " BOARD ": on the PC, run pc_check.py (in this sketch's folder)");
  }

  if (eepromBusy) {
    uint32_t record[6];
    for (uint32_t &r : record)
      r = random(0x7FFFFFFF);
    EEPROM.put((int)random(EEPROM.length() - sizeof(record)), record);
    eepromWrites++;
  }

  while (SerialUSB.available()) {
    char c = SerialUSB.read();

    if (c != '\n') {
      if (len < sizeof(line) - 1)
        line[len++] = c;
      continue;
    }
    line[len] = '\0';
    len = 0;
    request(line);
  }
}
