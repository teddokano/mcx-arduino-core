/** A drive on a medium of your own: here, 8KB of RAM. Experimental: a later
 *  version may change UsbDriveMedium.
 *
 *  Connect the MCU USB connector to the PC. It has the RAM disk, empty after
 *  each reset, while the sketch goes on writing the board's own drive. Not on
 *  FRDM-MCXA153, which has too little RAM for it.
 */

#include <UsbDrive.h>

#if defined(FRDM_MCXA153)

void setup() {
  Serial.begin(115200);
  Serial.println("OwnMedium needs more RAM than FRDM-MCXA153 has");
}

void loop() {
}

#elif defined(FRDM_MCXN947) || defined(FRDM_MCXA156) || defined(FRDM_MCXN236) || defined(FRDM_MCXC444)

// All a medium needs: how many blocks of 512 bytes, and one read or written
class RamDisk : public UsbDriveMedium {
public:
  uint32_t begin() override {
    return BLOCKS;
  }

  int read(uint32_t block, uint8_t *data) override {
    memcpy(data, memory + block * BLOCK, BLOCK);
    return true;
  }

  int write(uint32_t block, const uint8_t *data) override {
    memcpy(memory + block * BLOCK, data, BLOCK);
    return true;
  }

  const char *name() override {
    return "RAM disk";
  }

  bool auto_format() override {  // without a FAT volume, make one
    return true;
  }

private:
  static constexpr uint32_t BLOCKS = 16;
  uint8_t memory[BLOCKS * BLOCK];
};

RamDisk ram;
UsbDriveVolume ramDrive(ram);

void setup() {
  ramDrive.begin();
}

void loop() {
  UsbDriveFile log = UsbDrive.open("/log.txt", "a");
  log.println(analogRead(A2));
  log.close();
  delay(1000);
}

#else
#error "OwnMedium: which board is this?"
#endif
