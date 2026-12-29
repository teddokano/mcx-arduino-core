# UsbDrive guide

English | [日本語](usb_drive_guide.ja.md)

`UsbDrive` keeps files in the board's own flash. The sketch reads and writes them, and
the computer opens them from a USB drive. This guide picks up where the
[USB guide](usb_guide.md#a-usb-drive-for-the-sketchs-files) ends: how big and how fast
the drive is, how the sketch and the computer share it, and what to do when something
goes wrong. SD cards and drives of your own are at the end, and are experimental.

- [The drive on each board](#the-drive-on-each-board)
- [Files in the sketch](#files-in-the-sketch)
- [Sharing the drive with the computer](#sharing-the-drive-with-the-computer)
- [When a write is cut short](#when-a-write-is-cut-short)
- [How often to write](#how-often-to-write)
- [What it does to the rest of the sketch](#what-it-does-to-the-rest-of-the-sketch)
- [Experimental: an SD card](#experimental-an-sd-card)
- [Experimental: two drives, and your own medium](#experimental-two-drives-and-your-own-medium)
- [Troubleshooting](#troubleshooting)

## The drive on each board

| Board | Size | Sketch up to | The computer writes / reads |
|---|---|---|---|
| FRDM-MCXN947 | 912 KB | 1 MB | 200 / 12,000 KB/s |
| FRDM-MCXA156 | 448 KB | 512 KB | 90 / 850 KB/s |
| FRDM-MCXN236 | 400 KB | 512 KB | 100 / 11,000 KB/s |
| FRDM-MCXC444 | 114 KB | 128 KB | 20 / 640 KB/s |
| FRDM-MCXA153 | none: [an SD card](#experimental-an-sd-card) | | |

- The drive takes the flash above the sketch, below `EEPROM`'s. With a sketch larger than
  the third column there is no drive: files don't open and `begin()` returns `false`.
  Uploading such a sketch also overwrites the files: with a smaller sketch after it, the
  drive is there again, empty.
- Any other upload leaves the files as they are, with or without `UsbDrive` in the sketch.
- The speeds were measured on a Mac with one large file, and are only a guide. Many small
  files take longer.
- A sketch with `UsbDrive` takes about 75 to 80 KB of flash. Its global variables come to
  35 to 40 KB of RAM, 19 KB on FRDM-MCXC444 and FRDM-MCXA153. Each open file takes
  another 0.6 KB or so.

## Files in the sketch

```cpp
#include <UsbDrive.h>

void setup() {
  Serial.begin(115200);
  while (!Serial)
    ;

  UsbDriveFile file = UsbDrive.open("/notes.txt", "a");  // add to the end
  file.println("started");
  file.close();

  file = UsbDrive.open("/notes.txt");                    // read
  while (file.available())
    Serial.write(file.read());
  file.close();
}

void loop() {
}
```

| Function | What it does |
|---|---|
| `UsbDrive.open(path, mode)` | `"r"` (the default) reads, `"w"` starts a new file, `"a"` adds to the end; with `+`, reads and writes. `if (file)` is false when it can't be opened |
| `UsbDrive.exists()` / `remove()` / `rename()` / `mkdir()` | on a path; `remove()` takes a file or an empty folder |
| `UsbDrive.totalBytes()` / `freeBytes()` | the size, and the room left |
| `UsbDrive.format()` | erases everything |
| `UsbDrive.saved()` / `errors()` | whether all that was written is in the flash, and how many blocks could not be read or written |
| `file.print()`, `read()`, `available()`, ... | as `Serial`'s: a file is a `Stream` |
| `file.read(buffer, n)` / `write(buffer, n)` | many bytes at once, much faster than one at a time |
| `file.seek()` / `position()` / `size()` / `name()` | |
| `file.flush()` / `close()` | after either, what was written stays without power. `close()` returns `false` when it couldn't be saved |
| `file.isDirectory()` / `openNextFile()` | go through a folder: `UsbDrive.open("/")`. A file open for writing is left out |

- Paths start with `/`. Names may be long, and in any language (UTF-8).
- Up to four files can be open at once. A file closes by itself when its variable goes out
  of scope.
- The board has no clock, so files the sketch writes are all dated January 1, 2026.

## Sharing the drive with the computer

Two writers on one drive would spoil it, so only one has it at a time:

| | The sketch reads | The sketch writes | The computer |
|---|---|---|---|
| After a reset | yes | yes | sees no drive |
| After `UsbDrive.begin()` | yes | no: `open()` for writing fails | reads and writes |
| After the computer ejects it | yes | yes | no longer sees it |
| After `UsbDrive.end()` | yes | yes | no longer sees it |

- **Close files opened for writing before `begin()`**. It returns `false` otherwise.
- **Eject the drive on the computer before `end()`**, as before unplugging a USB memory
  stick. What the computer hasn't written yet is lost otherwise. `end()` also takes the
  board off USB for a moment when the drive wasn't ejected, with `SerialUSB`. On Linux, the
  board isn't always told of an eject: call `end()` after it.
- After an eject, `begin()` shows the drive again. So does plugging the cable in again, unless the sketch has
  written to the drive meanwhile.
- `if (UsbDrive)` is true while a connected computer has the drive. It is false while the
  computer sleeps too, so don't take it for an eject.
- The sketch can read a file the computer has just written, but computers write late: wait
  until the computer has ejected the drive to be sure to get all of it.
- When the computer has changed something, files the sketch had open for reading are no
  longer valid: open them again.

`LogAndShow`, in **File → Examples → UsbDrive**, is a log that goes to the computer on a
button and goes on after the eject.

## When a write is cut short

A reset, or a cable pulled out, in the middle of a write doesn't harm the other files, nor
the drive: the library never erases what is in use before the new contents are in the
flash. It was tried with 200 resets on each board, and by pulling the cable. What is lost:

- The file being written may be cut short or, when it was being written anew, gone.
- A little of the free room, about 2 KB each time, is no longer there. `UsbDrive.format()`
  brings it back, with everything erased.

## How often to write

Flash wears out. NXP guarantees 10,000 erases of each place in it, though most chips last
far longer. Every `close()` or `flush()` after a write erases about two places. The library
spreads them over the whole drive, whatever the files are, so what to count on depends on
how many places it has. These are calculated, for two places each time:

| `close()` or `flush()` | FRDM-MCXN947, FRDM-MCXC444: 450,000 | FRDM-MCXN236, FRDM-MCXA156: 200,000 |
|---|---|---|
| every second | 5 days | 2 days |
| every minute | 10 months | 4 months |
| every 10 minutes | 8 years | 3 years |
| every hour | 50 years | 20 years |

So gather data in RAM and write it in larger pieces, as `LogAndShow` does. Reading doesn't
wear anything, and neither does `print()` as long as the file stays open and the data is
less than 512 bytes. A log that has to be saved all the time belongs on an SD card.

## What it does to the rest of the sketch

- **`loop()` stops for 2 to 3 ms at a time** while the computer reads and writes, 8 ms on
  FRDM-MCXC444, with `SerialUSB` in use too. With the sketch writing `EEPROM` at the same
  time, up to about 20 ms.
- **`millis()` stays right**, and `Serial` and other interrupts go on. On FRDM-MCXA156 and
  FRDM-MCXC444 the program is in the same flash as the drive, so there everything, interrupts
  included, waits while a place is erased: 2 ms on FRDM-MCXA156, 6 ms on FRDM-MCXC444. A
  pulse made by an interrupt (`Servo` or `analogWrite()` on a pin without PWM hardware,
  `tone()`) can be off for as long.
- **`EEPROM` can be used** at any time from `setup()` and `loop()`. Not from an interrupt
  while the drive is in use.
- `SerialUSB`, `Keyboard`, `Mouse` and `MIDIUSB` work in the same sketch, on the same cable.
- Don't use files in an interrupt, or in a function `mcxTicker`, `MsTimer2` or `TimerOne`
  calls.
- The library uses the PendSV interrupt and contains FatFs, so it doesn't build together
  with FreeRTOS or another library that contains FatFs.

## Experimental: an SD card

A later version may change this part. On every board but FRDM-MCXC444, an SD card in a
module on `SPI` can be the drive, or a second one. On FRDM-MCXA153 it is the only way:

```cpp
#include <UsbDrive.h>
#include <UsbDriveCard.h>

UsbDriveCard sd(D5);         // the pin the module's CS is on
UsbDriveVolume UsbDrive(sd);  // FRDM-MCXA153: the rest of a sketch stays the same
```

On the other boards `UsbDrive` is already the flash's, so give the card another name:
`UsbDriveVolume card(sd);`.

- Wiring: MOSI on `D11`, MISO on `D12`, SCK on `D13`, CS on any pin, 3.3 V and GND.
- The card must be formatted as FAT16 or FAT32. exFAT, which cards over 32 GB come with,
  can't be read. The sketch never formats a card by itself.
- Keep its wires short. Each block is checked and sent again if it came out wrong. If the
  card still fails, use a slower clock: `UsbDriveCard sd(D5, 4000000);`.
- The other chips on the same `SPI`, such as a display, must have their CS HIGH: set it in
  `setup()` before the first use of the card.
- The library uses `SPI` whenever the drive is in use. For your own transfers, put them
  between `UsbDriveVolume::hold()` and `UsbDriveVolume::release()`, for 100 ms at most.
- After changing the card, call `restart()`, with the drive ejected.
- A Mac takes about 15 seconds to show a 64 GB card.
- Tried with one 64 GB card, on FRDM-MCXA153, FRDM-MCXA156, FRDM-MCXN947 and FRDM-MCXN236.

## Experimental: two drives, and your own medium

A later version may change this part. Each `UsbDriveVolume`, a global variable, is one
drive, up to four of them. Each has its own `begin()` and `end()`, so the computer can have
one while the sketch writes another.

Any memory can be a drive: derive a class from `UsbDriveMedium` with three functions. They
handle blocks of 512 bytes:

```cpp
class RamDisk : public UsbDriveMedium {
public:
  uint32_t begin() override;                                  // how many blocks, 0 for none
  int read(uint32_t block, uint8_t *data) override;           // true, or false for an error
  int write(uint32_t block, const uint8_t *data) override;
};
```

The example `OwnMedium` is a whole one, and the comments in
[`UsbDrive.h`](../hardware/nxp/mcx/libraries/UsbDrive/src/UsbDrive.h) say what the functions
may do, and what else a medium can have (`sync()`, `idle()`, `name()`, `auto_format()`, and
answering `AGAIN` for "not yet"). The smallest medium is 16 blocks (8 KB).

## Troubleshooting

**No drive shows up.** Is the cable in the "MCU USB" connector, not only in the MCU-Link's?
Did `begin()` return `true`? It doesn't with a file still open for writing, or with a sketch
too large ([above](#the-drive-on-each-board)).

**The sketch can't write a file.** The computer has the drive: eject it there, or call
`end()`. Or the drive is full: `freeBytes()` tells.

**Windows says "There's a problem with this drive. Scan the drive now and fix it."** The
drive was once unplugged without being ejected, and is marked so. The files are fine. The
message comes each time until you let Windows repair the drive once. After that, eject before
unplugging.

**macOS says the disk was not ejected properly.** The board was reset, unplugged or given a
new sketch while the Mac had the drive. Eject it before that.

**An SD card is busy for minutes on a Mac, and can't be ejected.** Spotlight, the Mac's
search, is making its index on the card, which can write hundreds of MB. Put an empty file
named `.metadata_never_index` in the card's top folder, and it leaves the card alone. This
wasn't seen with the drive in the flash.

**The drive fills up although its files are small.** macOS adds hidden files, 4 KB for each
file it copies, which counts on FRDM-MCXC444's 114 KB. Writes that were cut short take room
too ([above](#when-a-write-is-cut-short)).
