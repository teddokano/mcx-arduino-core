# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Highlights
- **The MCU's own USB connector works, on all five boards**: a second serial port (`SerialUSB`), a keyboard and a mouse
  (with the official `Keyboard` and `Mouse` libraries), a MIDI device (`MIDIUSB`), and a USB drive with the sketch's files
  (`UsbDrive`; FRDM-MCXA153 needs an SD card for it)
- **`analogWrite()` works on every digital pin**, so the IDE's `Fade` runs as it is
- **More sketches and libraries run unchanged**: `SoftwareSerial`, and `OneWire` for DS18B20 temperature sensors, come with
  the package, and LoRa, TFT_eSPI, GxEPD2 and Adafruit's ILI9341 and ST7735/ST7789, among others, now build
- **Fixed**: after any `EEPROM` write the whole sketch ran 3.8 to 6.5 times slower until the next reset, on every board but
  FRDM-MCXC444
- **Check your own sketches for one thing**: a global variable named like a binary constant (`B0`, `B1`, `B101`, ...) needs
  another name now, as on UNO

### Added
- `SerialUSB`, a serial port on the MCU's own USB connector, as on Arduino Zero: J8 on FRDM-MCXA153, J23 on
  FRDM-MCXA156, J12 on FRDM-MCXC444, and J11, at high speed (480Mbps), on FRDM-MCXN947 and FRDM-MCXN236.
  `Serial` stays on the MCU-Link USB, and sketches are still uploaded through it. `SERIAL_PORT_USBVIRTUAL` is now
  defined. It runs on TinyUSB 0.21.0 (MIT License), which is linked only into sketches that use it. Each
  board has a USB serial number of its own, made from the chip's unique ID. The new
  [USB guide](docs/usb_guide.md) shows how to use it, and the three features below
- The official `Keyboard` and `Mouse` libraries, from the Library Manager, work unchanged on every board, on the
  MCU's own USB connector and together with `SerialUSB`. What they need of a core is the new bundled library `HID`,
  with the interface of the other cores', on TinyUSB's HID class.
- `MIDIUSB`, a bundled library with the interface of Arduino's: the board is a USB MIDI device on every board, on the
  MCU's own USB connector, together with `SerialUSB`, `Keyboard` and `Mouse`. It is on TinyUSB's MIDI class. An
  example comes with a page that plays what the board sends, for Chrome and Edge
- `UsbDrive`, a bundled library: files in the MCU's flash for the sketch, which `UsbDrive.begin()` shows to the PC as a
  USB drive, next to `SerialUSB`: 912KB on FRDM-MCXN947, 448KB on FRDM-MCXA156, 400KB on FRDM-MCXN236, 114KB on
  FRDM-MCXC444. A reset or a pulled cable during a write leaves the other files whole. FRDM-MCXA153 needs an SD card on
  `SPI`, for which there is `UsbDriveCard`; it and drives on a medium of your own (`UsbDriveMedium`) are experimental, and
  may change in 1.x. It is on TinyUSB's mass storage class and FatFs R0.16. The new
  [UsbDrive guide](docs/usb_drive_guide.md) has the details
- `USB_IDENTITY( vid, pid, "maker", "product" )`, at the top of a sketch, gives a product of your own its USB vendor and
  product ID and names in place of the core's, for everything on the MCU's own USB connector
- `analogWrite()` works on every digital pin. On the pins without PWM hardware (`D0`-`D13` on FRDM-MCXA153 and
  FRDM-MCXN947, for example, so the IDE's `Fade` on `D9`) a timer interrupt makes the PWM, at 1kHz.
  `analogWriteFrequency()` still needs a pin with PWM hardware. Example: `test_analogWrite_any_pin`
- `SoftwareSerial`, a bundled library with the interface of the AVR core's: a serial port on any two digital pins (on
  FRDM-MCXC444, RX on any with an interrupt). Dependable up to 19200 baud, and at 38400 without `Servo`, `tone()` or
  `analogWrite()` on a pin without PWM running too. It takes no timer and no UART, and interrupts stay on while it sends.
  An original implementation, not a port. Example: `test_SoftwareSerial`
- `OneWire`, bundled: Paul Stoffregen's OneWire 2.3.8 with code for this core, for DS18B20 temperature sensors and other
  1-Wire devices. The library as released builds, but reads each bit later than 1-Wire allows on these boards, so
  whether it works is up to the sensor. Sketches, and libraries
  such as DallasTemperature, get the bundled one without a change. Examples: `test_OneWire`, `test_DallasTemperature`
- What third-party libraries expect of a core, found by building the examples of 72 popular ones. LoRa, LedControl,
  LiquidCrystal I2C, Adafruit's ILI9341, ST7735/ST7789 and TouchScreen, GxEPD2, TFT_eSPI, Simple FOC, mcp_can and
  ArduinoHttpClient failed to build for want of these, and now build:
  - The binary constants `B0` to `B11111111`
  - The headers `<pins_arduino.h>`, `<wiring_private.h>`, `<HardwareSerial.h>` and `<WString.h>`, and `<avr/interrupt.h>`
    with `cli()` and `sei()` (without `ISR()`, whose vectors are the AVR's own)
  - `StringSumHelper`; `Stream`'s `timedRead()`, `timedPeek()`, `getTimeout()` and `find(char)`; `PRIu32` and the like
    without including `<inttypes.h>`
  - `Arduino.h` can be included from a `.c` file, and gives it the types, constants, macros and plain functions
  - Libraries that come compiled (`precompiled=true`), such as Bosch's BSEC2, are linked. BSEC2 has no version for
    FRDM-MCXA153's core

  Example: `test_library_headers`
- `BoardCheck` (**File → Examples → mcxBoardCheck**): a sketch that tries the board with no wiring, and prints the board, the
  core's version and what it found, to paste when asking for help
- `MCXEthernet` examples: `NtpClock_N947` (a clock that sets itself from an NTP server), `WebTemperatureGraph_N947` (the
  on-board sensor as a moving graph in a browser) and `WebColorPicker_N947` (the RGB LED's color from a phone or PC)
- Documents: [Coming from Arduino UNO](docs/coming_from_uno.md), in English and Japanese; the tutorial is now short,
  for all five boards, and needs only the board and one USB cable. The rest of it is in
  [More sketches](docs/more_sketches.md), which has wiring figures and a table of what changes on each board, the
  USB guide and [Troubleshooting](docs/troubleshooting.md), which has five more entries. GitHub issues have a form
- [llms.txt](docs/llms.txt), the guide to give an AI tool that writes sketches, now has a table of what differs between the
  boards. The README and the tutorial say how to use it
- The package now carries the full texts of the licenses the NXP MCUXpresso SDK's files (`LICENSE.BSD-3-Clause`) and
  Arm's CMSIS-Core headers (`LICENSE.Apache-2.0`) are under, and THIRD_PARTY_NOTICES lists CMSIS. This project's own
  source files in the core, the libraries and the tools (not the examples) each start with a copyright notice and an
  SPDX license identifier
- [MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/): learn Arduino in the browser with a simulated
  FRDM-MCXA153, no board needed. Twelve small missions, in English and Japanese, with
  [Your first code](docs/beginner/first_code.md) for people who have never written any
- For beginners: [which board and parts to get, and how to wire them](docs/beginner/parts_and_wiring.md),
  [five small projects](docs/beginner/projects.md) in steps, and
  [how to read the errors](docs/troubleshooting.md#a-mistake-in-the-sketch) of the Arduino IDE
- `docs/` is sorted by reader: `docs/beginner/`, `docs/advanced/` (the SDK, I3C, `mcxPinState` and porting guides moved there),
  and a [page that says where to find what](docs/README.md)
- Two more videos, in English and Japanese: a one-minute introduction and nine sketches at work. The README links to them
- The documents show the sketches at work in short moving pictures, with something to try next after each

### Changed
- `B0` to `B11111111` are now names of the core's, so a sketch with a global variable or function named like one
  (`int B1 = 3;`) stops building ("redeclared as different kind of entity"), as on UNO R3 and R4. Rename it. Inside a
  function or a class such a name still works
- `SPI_HAS_TRANSACTION` is defined, as on other cores. Libraries that look for it (Adafruit GFX and SSD1306 on SPI, RF24,
  TFT_eSPI) now set their own SPI clock and mode, where they used the ones `SPI` had
- `CAN0` and `CAN1`, the chip headers' register pointers, are no longer defined in a sketch, so `MCP_CAN CAN0(10);`
  builds. Write `((CAN_Type *)CAN0_BASE)` for the registers
- `analogWrite()` with a value between 0 and the maximum, on a pin without PWM hardware, used to drive the pin steadily
  LOW or HIGH; it now gives PWM. 0 and the maximum are steady levels as before
- `Servo` on pins without PWM hardware shares its timer with that PWM. The timer and its interrupt handler
  (CTIMER2, CTIMER3 on FRDM-MCXN947, TPM2 on FRDM-MCXC444) are now in the core. A sketch can still define
  `CTIMER2_IRQHandler` and use the timer itself, if it uses neither of the two on pins without PWM hardware
- A library of your own named `OneWire`, `SoftwareSerial`, `HID`, `MIDIUSB` or `UsbDrive` gives way to the bundled one of
  that name, unless its `library.properties` names `mcx` in `architectures`
- `Stream`'s protected `_timed_read()` and `_timed_peek()` are now `timedRead()` and `timedPeek()`, the names other cores
  have. Only a class of your own that derives from `Stream` can have used them

### Fixed
- With several boards connected, an upload with probe-rs looks for the selected board's probe up to three times before it
  goes on without it, and says so when the port gave no serial number
- Debugging in Arduino IDE 2 could fail to start ("Failed to launch OpenOCD GDB Server: Timeout") where LinkServer is
  slow to start and several versions of it are installed. The IDE waits 10 seconds, and is now answered in time. The
  versions are no longer asked one by one, so a session with LinkServer also starts a little sooner
- After any `EEPROM` write the whole sketch ran slower until the next reset, some 6.5 times on FRDM-MCXA153 and
  FRDM-MCXA156 and 3.8 times on FRDM-MCXN947 and FRDM-MCXN236: the code cache was cleared after the write, and never
  turned on again. In every version with `EEPROM` up to 1.0.2. FRDM-MCXC444 was not affected
- `micros()` called in an interrupt could rarely read 1ms short, when that interrupt cut into the core's own 1ms
  interrupt just as it started (47 to 165 times in 540,000 calls from a timer interrupt every 37us). In 0.14.0 to 1.0.2
- `SPI.transfer(buffer, size)` sent and received nothing when it came right after a one-byte
  `SPI.transfer()`, or after a transfer at a low rate, while the last frame was still going out (at 400kHz the
  next transfer had to wait some 20us; at 4MHz, rarely; at 12MHz, never seen). The buffer was filled with whatever
  was on the stack. It now waits for the last frame. On every board but FRDM-MCXC444, whose SPI is another
  peripheral. An SD card, which starts at 400kHz, did not answer before this
- `Wire.setClock()` with the rate already in use now returns at once. It set everything up again: 0.5ms a call on
  FRDM-MCXC444, and 0.35ms on FRDM-MCXN947 with a `setWireTimeout()` in effect. U8g2 calls it before every transfer, so
  a frame of a 128x64 OLED took 62ms on FRDM-MCXC444 and, after Adafruit SSD1306 had set a timeout, 51ms on
  FRDM-MCXN947. Now 30ms and 28ms

## [1.0.2] - 2026-12-29

### Highlights
- Windows: sketches build and upload when the user name has a space in it, as in "Jane Doe" (#8)
- No change to the core, the board support or the bundled libraries' code: sketches build to the same binaries as
  with 1.0.1

### Fixed
- Where the folder the package is installed in has a space in its path, as with a Windows user name such as "Jane Doe", no
  sketch built ("cannot specify '-o' with '-c', '-S' or '-E' with multiple files"), and none could have been uploaded. In
  every version up to 1.0.1 (#8)

## [1.0.1] - 2026-12-22

### Highlights
- Windows: updating in Boards Manager no longer fails with "mcx-discovery-windows-amd64.exe: Access is denied".
  Updating from 0.12.0-1.0.0 straight to 1.0.1 works with Arduino IDE left open (#7)
- FRDM-MCXA153: LinkServer 26.12.162 reads the whole 128KB flash; the README and the upload and debug messages
  now point to it
- README and TUTORIAL (English and Japanese) are easier to follow
- No change to the core, the board support or the bundled libraries' code: sketches build to the same binaries as
  with 1.0.0

### Fixed
- Windows: updating the core in Boards Manager failed with "Cannot upgrade platform: ... mcx-discovery-windows-amd64.exe:
  Access is denied" (seen from 0.12.0 to 1.0.0). The IDE keeps `mcx-discovery` running, and Windows will not delete a
  running program, so the old version's folder could not be removed. `mcx-discovery` is now a Boards Manager tool of
  its own, installed apart from the core, so later updates leave it alone. Updating from 0.12.0-1.0.0 to this
  version works too: on Windows, installing the tool first stops and deletes the old core's copy
  (`post_install.bat`). The README and TUTORIAL 3.8 (English and Japanese) say what to do if an update still fails

### Changed
- FRDM-MCXA153: LinkServer 26.12.162 reads the flash as 128KB, so sketches larger than 32KB upload and debug
  with it. The README, and the message an upload or debug session gives when only LinkServer 26.9.130 is there, now
  point to 26.12.162 or later instead of 26.6.137; the README's direct links to 26.6.137 are gone
- README (English and Japanese) is easier to follow: the board changes FRDM-MCXA156 and FRDM-MCXN236 need are a column
  of the boards table (the details stay in the pin mappings), "Uploading and debugging" is one table with short
  sections for Linux and for installing LinkServer, and the source tree and the ArduinoCore-zephyr background fold
  away. The upload and debug messages link to the new "Installing LinkServer" section
- TUTORIAL (English and Japanese): each note on what changes for another board sits just before its sketch, and 1.7
  no longer repeats them (2.6, 2.7 and 2.11 gain the notes only 1.7 had). The troubleshooting items are numbered
  sections (3.1-3.7), listed in the contents
- README and TUTORIAL (English and Japanese) fill gaps a reader could trip on: "Installing LinkServer" says LinkServer
  is needed only for FRDM-MCXC444 and for debugging FRDM-MCXN236, and that FRDM-MCXC444 has no Upload method menu;
  `Serial` is the MCU-Link's USB serial port, with no `Keyboard` or `Mouse`; the board to choose is the one ending in
  "(mcx-arduino-core)"; the example sketch says the LED is active-low; TUTORIAL's troubleshooting explains
  "LinkServer not found", and "Where to go next" points to debugging
- PIN_MAPPING (FRDM-MCXA153 and FRDM-MCXA156): `D13` reads HIGH while a cable is in the MCU USB connector, which the
  board wires to it through a divider

## [1.0.0] - 2026-12-06

### Highlights
- The first stable release: from here on, a 1.x release doesn't break a sketch that uses only what API_COMPATIBILITY's
  "What stays compatible" covers (the Arduino API it lists, the pin and instance names, the bundled libraries'
  interfaces, the board names in the FQBN and the Tools menu options)
- **`RED`, `GREEN`, `BLUE`, `SPI_*` and `ARD_*` are gone**, as 0.14.0 announced: use `LEDR`, `LEDG` and `LEDB` for
  the RGB LED, and `SS`, `MOSI`, `MISO` and `SCK` for the Arduino header's SPI pins. A sketch can now use those old
  names for its own variables and enums
- Nothing else changes for a sketch: the same pins, the same behavior, and slightly smaller sketches that use
  `mcxPinState` or the pin table

### Added
- A Fritzing part for the ZY-45 mini breadboard with 45 holes (`fritzing/ZY-45_Breadboard/`), as sold by Akizuki
  Denshi (113330)

### Changed
- The Fritzing parts of the five boards are made again from the PIN_MAPPING documents: their pin descriptions name
  the LEDs `LEDR`, `LEDG` and `LEDB`, and say what `Wire.setPins(A4, A5)` does on each board

### Removed
- **`RED`, `GREEN` and `BLUE`** (deprecated in 0.14.0). Use `LEDR`, `LEDG` and `LEDB`, the same pins. A sketch can now
  declare its own `RED`, `GREEN` or `BLUE` (`enum Light { RED, YELLOW, GREEN };`)
- **`SPI_CS`, `SPI_MOSI`, `SPI_MISO`, `SPI_SCLK` and `ARD_CS`, `ARD_MOSI`, `ARD_MISO`, `ARD_SCK`** (deprecated in
  0.14.0). Use `SS`, `MOSI`, `MISO` and `SCK` (or `PIN_SPI_*`), the same pins. A sketch can now declare its own
  (`const int SPI_CS = 10;`). The pin numbers of `PWM0`-`PWM5` move down by 4; nothing else's changes

## [0.14.0] - 2026-11-29

### Highlights
- The release before 1.0.0: **`RED`, `GREEN`, `BLUE`, `SPI_*` and `ARD_*` are deprecated and go in 1.0.0**. Use
  `LEDR`, `LEDG` and `LEDB` (new) for the RGB LED, and `SS`, `MOSI`, `MISO` and `SCK` for the Arduino header's SPI pins
- `millis()`, `micros()` and `delay()` count SysTick on every board, so a debugger no longer stops or jumps them; and
  a sketch on FRDM-MCXA153 or FRDM-MCXA156 no longer runs instructions it should skip just after a probe-rs upload
- FRDM-MCXN236 uploads with the bundled probe-rs by default: only FRDM-MCXC444 needs LinkServer to upload
- `String` gets `lastIndexOf()` with a starting place and `begin()`/`end()`; the tutorial and README are easier to
  follow, and the tutorial takes boards other than FRDM-MCXA153 through the same steps

### Added
- **`LEDR`, `LEDG` and `LEDB`** for the on-board RGB LED, the names Arduino's own boards with one use (Nano 33 BLE,
  Nano RP2040 Connect, Portenta, GIGA). `LED_BUILTIN` is `LEDG`. The examples and documents use them

### Deprecated
- **`RED`, `GREEN` and `BLUE`** (the same pins as `LEDR`, `LEDG` and `LEDB`) go in 1.0.0. As global names they kept a
  sketch from declaring its own: `enum Light { RED, YELLOW, GREEN };` or `const int RED = 9;` doesn't build here,
  and does on UNO R4. Using them now warns (`'RED' is deprecated: use LEDR`), with the IDE's compiler warnings on
- **`SPI_CS`, `SPI_MOSI`, `SPI_MISO`, `SPI_SCLK` and `ARD_CS`, `ARD_MOSI`, `ARD_MISO`, `ARD_SCK`** go in 1.0.0, for the
  same reason (`const int SPI_CS = 10;` didn't build). They were the Arduino header's SPI pins, which `SS`, `MOSI`,
  `MISO` and `SCK` (and `PIN_SPI_*`) name as on every Arduino core; those no longer stand for `ARD_*`, so using them
  doesn't warn. API_COMPATIBILITY's known limitations now say which names a sketch can't use for its own

### Changed
- **FRDM-MCXN236 uploads with the bundled probe-rs by default**, as FRDM-MCXA153, FRDM-MCXA156 and FRDM-MCXN947 do,
  so nothing else needs installing to upload to it: **Tools → Upload method** starts at probe-rs there too. probe-rs
  0.32.0 can't debug this board, and the Debug button says to choose LinkServer, which still debugs it. With
  arduino-cli, `:upload_method=linkserver` keeps the old default. FRDM-MCXC444 is now the only board that needs
  LinkServer to upload
- **Each board's `variants/<board>/README.md` is a short English note** on what the directory holds, where its files
  came from and the board changes the core assumes; the record of each port, in Japanese, moved to
  `docs/DEVELOPMENT_LOG.md`. llms.txt now gives the LED and SPI pin names to use, says `while (!Serial);` doesn't wait
  on this core, and where Adafruit NeoPixel stands. The mcxPinState guide's example table shows the names it prints
  now
- **README is in the order a new user reads it**: the boards (with their pin mappings), installation, an example,
  then uploading and debugging (probe-rs and LinkServer), the supported APIs as a short list, and the documents. It
  no longer says probe-rs was checked on macOS only: it was checked on Windows and Linux too, in 0.13.0
- **The tutorial installs with the Arduino IDE and the board package alone**: it no longer has the reader choose
  between probe-rs and LinkServer, as FRDM-MCXA153 uploads with the bundled probe-rs from the start. Linux's one-time
  udev step has a section of its own. A new section, 1.7, takes the reader with another board through it: the board's
  menu name, its MCU-Link connector, whether it needs LinkServer as well, and the sketches in chapter 2 that change on
  it. Each sketch in chapter 2 now says what to connect and what it shows, runs as pasted, and leaves version history
  and the core's internals to API_COMPATIBILITY.md. Troubleshooting moved to the end (chapter 3), and the UNO-style
  helpers are one section (2.13); serial output and input have one each (2.2, 2.3). It no longer says `while (!Serial);` waits for the Serial Monitor, which on this
  core it doesn't: a line printed in `setup()` is seen again with the RESET button
- **mcxPinState's tables show the names to use**: `LEDR`, `LEDG`, `LEDB` and `SS`, `MOSI`, `MISO`, `SCK` where they
  showed the deprecated ones (`D10`'s row on FRDM-MCXA153 reads `D10, SS`)
- **Adafruit NeoPixel**: code for this core is offered to Adafruit
  ([adafruit/Adafruit_NeoPixel#476](https://github.com/adafruit/Adafruit_NeoPixel/pull/476)), as the released library
  builds here but sends nothing. API_COMPATIBILITY's third-party table says how to install it until it is merged, and
  what it was tried with (a WS2812B stick on all five boards, an SK6812 strip on FRDM-MCXN236 and FRDM-MCXC444)
- **`analogRead()` of a number that is no pin at all stops the sketch** (`analogRead: no such pin`), as a pin with
  no ADC does; it read 0, which hid the mistake. `analogRead(0)`-`analogRead(5)` still read `A0`-`A5`
- **What stays compatible from 1.0** says that a 1.x release may lift a limit the file describes (make something work
  that didn't, or add a pin, a board or an option), which isn't a break
- **What stays compatible from 1.0** (`API_COMPATIBILITY.md`) now also covers the bundled `mcxRCServo` and
  `mcxPinState`'s `PinState` (its printed tables still aside), the macros the file lists, and for arduino-cli the
  board names in the FQBN and the Tools menus' option names (`opt`, `eeprom`, `upload_method`). Which option a menu
  starts at, the versions of the tools behind it, and how much flash, RAM and time things take are not covered.
  `mcxRCServo` and `mcxPinState` get a section each
- **`millis()`, `micros()`, `delay()` and `delayMicroseconds()` count SysTick on every board**, as on FRDM-MCXC444:
  the Cortex-M33 boards (FRDM-MCXA153, FRDM-MCXA156, FRDM-MCXN947, FRDM-MCXN236) counted with the DWT cycle counter,
  which belongs to the debugger. A debugger letting go of a running sketch stops it (0.13.0 set it going again), and
  one that writes it back, to measure cycles, made `millis()` jump by tens of seconds. SysTick is the core's own, and
  stands still at a breakpoint, as the core does. What changes: ticks missed while interrupts are off for over 1 ms
  are lost, as on AVR, where the cycle counter brought them back (since v0.11.0); `EEPROM` writes keep interrupts off
  while flash is erased. `delayMicroseconds()` no longer waits about 14us too long on FRDM-MCXA153 and FRDM-MCXA156.
  Checked by `examples/Arduino_compatible_API/test_micros_noInterrupts`, which also writes the cycle counter back now

### Fixed
- **`String::lastIndexOf()` takes a place to search back from**, as Arduino's `String` does:
  `lastIndexOf(ch, fromIndex)` and `lastIndexOf(str, fromIndex)`. The Arduino IDE's own `08.Strings/StringIndexOf`
  example didn't build without them. `String` also has `begin()` and `end()` now, for a range-based `for`. The
  regression check now builds the IDE's own examples (File → Examples) on every board, from the release the current
  IDE ships
- **Right after an upload with probe-rs, a sketch on FRDM-MCXA153 or FRDM-MCXA156 could run up to four instructions it
  should have skipped**, once, about 100ms after it started. probe-rs 0.32.0's reset halts the core then (its
  watchpoint at the boot ROM's exit never hits), and letting it go again loses the state of an IT block, so the
  instructions left in one ran whatever their condition. `delay(200)` came back after 90ms in 3 of 8 runs of
  `release_check/01`, and an IT block that should never run ran in 7 of 10. The core now waits, before anything of the
  sketch runs, until probe-rs has let go (DHCSR.C_DEBUGEN clear, 100-118ms), in a loop with no IT block, for 250ms at
  most: power-on and the RESET button don't wait, a LinkServer upload 1-2ms, and a debug session 250ms once. The
  sketch no longer stands still for 4 to 8ms then either
- **`micros()` read a millisecond short when the 1 ms tick was over half a millisecond late** (FRDM-MCXC444, and every
  board from now on): a tick pending counted only while SysTick was in the top half of the millisecond. It now always
  counts, and SysTick is read again after it

## [0.13.0] - 2026-11-22

### Highlights
- Sketches take 15-55KB less flash: the core now links newlib-nano, as it always meant to (`long long` in `printf()` is the one thing that no longer works there)
- Tools → Upload method: **probe-rs** comes with the package and is the default on FRDM-MCXA153, FRDM-MCXA156 and FRDM-MCXN947, so uploading and debugging need no LinkServer
- The watchdog: `<avr/wdt.h>` and the UNO R4's `WDT` library
- New Tools menus: Optimize (`-O2`/`-Os`) and, on FRDM-MCXA153, EEPROM (1KB / None)
- Fixed: `millis()`, `micros()` and `delay()` stopping after a debugger lets go of a running sketch, and I3C's driver being linked into every sketch that uses `Wire`

### Added
- **The watchdog**: avr-libc's `<avr/wdt.h>` (`wdt_enable(WDTO_15MS` … `WDTO_8S)`, `wdt_reset()`, `wdt_disable()`, and
  `MCUSR` with `WDRF`/`PORF`/`EXTRF`/`BORF` for the cause of the last reset), and the bundled `WDT` library with the
  UNO R4's interface (`WDT.begin(ms)`, `refresh()`, `getTimeout()`, `getCounter()`), so sketches written for either
  build unchanged. The WWDT on the MCX A and N boards, set to the exact time; on FRDM-MCXC444 the core resets the board
  within 1ms of the time, with the COP (1024ms) for when interrupts stop. No board's watchdog can be stopped once
  started: `wdt_disable()` stops it resetting the board, and the core feeds it from then on. While it is enabled,
  `panic()` and a HardFault end in a watchdog reset once their message is out. Example: `WatchdogRefresh`; test:
  `examples/Arduino_compatible_API/test_watchdog`.
- **Tools → Optimize**: Faster (-O2), the default as before, or Smaller (-Os), 1-11% less flash, on every board.
- **Tools → EEPROM** on FRDM-MCXA153: None gives a sketch all 128KB of flash instead of 112KB, without the `EEPROM`
  library (`#include <EEPROM.h>` then stops the build; what EEPROM kept is lost once a sketch grows into it).
- **Sketch → Optimize for Debugging** now builds with `-Og` for the debugger; before, it changed nothing.
- **Tools → Upload method** on FRDM-MCXA153, FRDM-MCXA156, FRDM-MCXN947 and FRDM-MCXN236: [probe-rs](https://probe.rs)
  or LinkServer, for both the Upload and the Debug buttons. Boards Manager installs probe-rs with the package (for
  Windows from this repository's release, packed again into a folder), so **LinkServer is now optional** on
  FRDM-MCXA153, FRDM-MCXA156 and FRDM-MCXN947, and for uploading to FRDM-MCXN236.
  - **probe-rs is the default on FRDM-MCXA153, FRDM-MCXA156 and FRDM-MCXN947**: uploads there no longer use LinkServer
    unless the menu (or `:upload_method=linkserver` in arduino-cli's FQBN) chooses it. FRDM-MCXN236 stays on
    LinkServer, since the bundled probe-rs can't debug it. FRDM-MCXC444 has LinkServer only: probe-rs doesn't know its
    chip.
  - README and the tutorial start with probe-rs, and an upload or debug session set to LinkServer that finds no
    LinkServer says to choose probe-rs (on Linux, probe-rs needs its udev rules, which README gives).
  - probe-rs writes every size of sketch on FRDM-MCXA153, where LinkServer 26.9 stops at 32KB.
  - The SWD clock is 4MHz (probe-rs's own default is 1MHz, which took twice as long), or `PROBE_RS_SPEED` in kHz.
  - probe-rs checks what it wrote when **Verify code after upload** is on in Arduino IDE's preferences (off by
    default; `arduino-cli upload --verify`).
  - Uploading and debugging with probe-rs checked on FRDM-MCXA153, FRDM-MCXA156 and FRDM-MCXN947, with the package
    installed from Boards Manager on macOS, Windows and Linux (on macOS also with no LinkServer installed). With the
    bundled probe-rs 0.32.0, FRDM-MCXN947's first try now and then fails, and an upload tries up to three times by
    itself; FRDM-MCXN236 uploads but doesn't debug (the Debug button says so, and to choose LinkServer). Both work with
    probe-rs's development version.
  - Right after an upload with probe-rs, FRDM-MCXA153 and FRDM-MCXA156 stand still for 4 to 8ms about 100ms after the
    sketch starts (probe-rs halts the core then, as part of its reset), and `millis()`/`micros()` stay that much
    behind. Not after power-on, the RESET button or a LinkServer upload, nor on the other boards.
- `API_COMPATIBILITY.md` starts with a list of the limits that most often surprise a sketch from another board.
- `examples/Arduino_compatible_API/test_Servo_all_pins` (no wiring): the bundled `Servo` on every pin without hardware PWM, read back through the
  pad's own input register; passes on all five boards. `release_check/03` now blinks the green LED three times when it starts taking
  presses and tells a press that was not counted while detached from no press at all.

### Fixed
- **Sketches take 15–55KB less flash: the core now links newlib-nano, as it always meant to.** The sources were
  compiled against newlib-nano's headers, but the link step lacked `-specs=nano.specs`, so the full newlib came in:
  its `printf`/`scanf` and `malloc`, and, through `localtime()`/`mktime()`, multibyte character tables of about
  28KB. On FRDM-MCXA153 the examples of RTC_NXP_Arduino didn't fit (124KB for its 112KB); they now take about 69KB.
  `%f` in `printf()`/`sprintf()`/`snprintf()` and `scanf()` still works, but `long long` (`%lld`, `%llu`, `%llx`)
  and C99's `%zu`/`%jd`/`%td` don't, as in newlib-nano. `Serial.print()`/`println()` and `String` now convert
  `long long` themselves and print it as before.
- `__FILE__` in the core's sources is written relative to the platform folder (`mcx/variants/...`), so the SDK
  drivers' `assert()` messages no longer keep the user's home folder in flash (about 1.2KB less in an I2C sketch on
  FRDM-MCXA153). The paths in the debug information, which the debugger uses to find the sources, are unchanged.
- **A sketch that uses `Wire` but not `Wire1` no longer carries the I3C driver: about 8.5KB less flash on
  FRDM-MCXA153 and FRDM-MCXN947**, whose `Wire1` runs on I3C. `Wire`, `Wire1` and `Wire2` are now filled in when the
  sketch is built instead of by a constructor at startup, so each is linked only into sketches that use it, and the
  I3C driver only with `Wire1`. The mcxPinState library no longer brings `Wire1` (and so the I3C driver) in either.

- On the MCX A and N boards, `millis()`, `micros()`, `delay()` and `delayMicroseconds()` no longer stop after a
  debugger clears `DEMCR` as it lets go of a running sketch (probe-rs does; right after a probe-rs upload to
  FRDM-MCXA153 or FRDM-MCXA156 that comes about 100ms after the sketch starts). They count with the CPU's cycle
  counter, which that stops, and the core now turns it back on whenever it reads it, so with interrupts off
  (`noInterrupts()`) too: there, `micros()` stood still and a wait on it never ended.

### Changed
- `Print` has no virtual destructor any more, as in ArduinoCore-API and AVR. With one, every global object derived
  from it (`Wire`, `Serial1`, ...) had its destructor registered at startup, which kept it linked into every sketch
  (about 550 bytes in a sketch that uses none of them). As on those cores, deleting an object of a class derived from
  `Print` through a `Print *` or `Stream *` no longer runs the derived class's destructor; a class that needs that
  declares a virtual destructor of its own.

## [0.12.0] - 2026-11-01

### Highlights
- Timers for sketches: the bundled `MsTimer2`, `TimerOne` and `mcxTicker` (the ESP cores' `Ticker` interface), and
  `Servo` on any digital pin, so the official examples' `D9` works on every board
- `Wire.setPins(A4, A5)`, for UNO shields with their I2C on `A4`/`A5` (FRDM-MCXA156, FRDM-MCXN236, FRDM-MCXC444)
- Arduino IDE 2 shows which board is on each port, and its debugger shows the peripheral registers
- `analogWrite()` keeps its full resolution at high PWM frequencies
- Fixed: r01lib's `I3C` hanging on a byte left in its receive FIFO (the MCX boards) and finding no target on
  FRDM-MCXN236, `delay()` running long on FRDM-MCXC444, and a sketch's own `class Ticker` failing to build

### Added
- **`MsTimer2` and `TimerOne`, bundled with the interfaces of the AVR libraries of those names**, for calling a
  function from a timer interrupt (UNO R3 has no timer API of its own, and sketches use these libraries for it):
  `#include <MsTimer2.h>` / `#include <TimerOne.h>`, and sketches written for them build unchanged.
  `MsTimer2::set()`, `start()` and `stop()` run on the core's 1 ms SysTick interrupt, so they take no timer and no
  pin. `Timer1.initialize()`, `setPeriod()`, `start()`, `stop()`, `restart()`, `resume()`, `attachInterrupt()` and
  `detachInterrupt()` run on CTIMER1 (the MCX boards; 12 MHz from the same oscillator as the core clock, so the
  periods agree with `millis()` and `micros()`; up to about 357 s) and PIT channel 1 (FRDM-MCXC444; up to about
  178 s). They behave as on AVR: `setPeriod()` also starts a stopped timer, `resume()` goes on with the rest of
  the period, and a period that ended while nothing was attached is called for as soon as something is. The
  functions run at the lowest interrupt priority, so `Serial` still works inside them. TimerOne's PWM functions
  (`pwm()`, `setPwmDuty()`, `disablePwm()`) are not provided and stop the build: on AVR they drive pins 9 and 10
  from Timer1, which have no counterpart here (use `analogWrite()` and `analogWriteFrequency()`). Original
  implementations, not ports (MsTimer2 is LGPL 2.1 or later, TimerOne CC BY 3.0); the build picks them over installed
  copies of those libraries. MsTimer2's example `MultipleTickers` shows several functions, each at a period of its
  own, from its one timer, with a small `Ticker` class like mbed's. Checked by `release_check/09` and
  `examples/Arduino_compatible_API/test_MsTimer2_TimerOne` (no wiring)
- **`mcxTicker`, bundled: any number of functions, each called every given time or once after it**, with the
  interface of the `Ticker` in the ESP32 and ESP8266 cores: `attach(seconds, f)`, `attach_ms(ms, f)`,
  `once(seconds, f)`, `once_ms(ms, f)`, `detach()` and `active()`, each also with one argument for `f` (a pointer,
  or a value no larger than one). Each `mcxTicker` object calls its own function; make as many as needed. A sketch
  written for the ESP `Ticker` moves here by changing `#include <Ticker.h>` to `#include <mcxTicker.h>` and the
  class name to `mcxTicker` (other Arduino libraries have a class named `Ticker` too). It runs on the core's 1 ms
  SysTick interrupt, alongside `MsTimer2`, so it takes no timer and no pin; times are in whole milliseconds, and the
  first call comes at least the given time after `attach()`. The functions run at the lowest interrupt priority,
  so `Serial` still works inside them, and may attach or detach any `mcxTicker`, their own included. Checked on all
  five boards by `release_check/09` and `examples/Arduino_compatible_API/test_mcxTicker` (no wiring)
- **The bundled `Servo` drives a servo from any digital pin**: on a pin without PWM, where `attach()` used to stop
  the sketch with an error message, a timer interrupt now raises and lowers the pin, as the official library does
  on AVR, so its examples' `D9` works on every board. The servos on such pins get their pulses one after another
  every 20 ms (longer if they add up to more), and other interrupts can make a pulse a few microseconds longer or
  shorter; a pin with PWM still gets its pulses from the PWM hardware, which doesn't jitter. The timer is CTIMER2
  (CTIMER3 on FRDM-MCXN947, where `MCXEthernet` has CTIMER2) and TPM2 on FRDM-MCXC444, running only while such a
  servo is attached. `MAX_SERVOS` is 12 on every board, as on UNO R3 (it was the number of PWM pins). Checked on
  all five boards by `release_check/13`, with the jumpers it already had (`D2` and `D4`, measured on `D3` and `D5`).
  The bundled examples `Sweep` and `Knob` use `D9` on every board too, as the official ones do (before, `PWM0`,
  and `D9` on FRDM-MCXC444)
- **`Wire.setPins(sda, scl)`, to put a bus on `A4`/`A5`**, for shields made for UNO boards whose I2C is on `A4`/`A5`
  (the signature is ESP32's; AVR has no such function). Call it before `begin()` or after `end()`:
  `Wire.setPins(A4, A5); Wire.begin();`. It returns `false`, and leaves the pins as they were, for any pins other
  than `A4`/`A5` and the bus's own, after `begin()`, where `A4`/`A5` have no I2C (FRDM-MCXA153 and FRDM-MCXN947), and
  when another `TwoWire` is running the peripheral behind them. `A4`/`A5` are LPI2C1 on FRDM-MCXA156 (`Wire` or
  `Wire1`), LPI2C2 on FRDM-MCXN236 (`Wire1`'s own: `Wire` or `Wire1`, not both at once) and I2C1 on FRDM-MCXC444
  (`Wire`'s own; `Wire` only). The pins a bus leaves go back to plain GPIO inputs, as do those another bus left on the same peripheral. FRDM-MCXA156 and FRDM-MCXN236 have
  no pull-up resistors on `A4`/`A5`; the internal ones are turned on, as on every bus, and external ones are better.
  Checked on all five boards by `release_check/16` (two jumper wires on the boards with an I2C on `A4`/`A5`)
- **`WIRE_HAS_END`**, defined as `1` as on AVR: `Wire.end()` was there, but libraries that check this macro before
  calling it didn't call it
- **Arduino IDE 2 and arduino-cli recognize which board is on a port**: the on-board MCU-LINK probes of all five
  boards have the same USB VID/PID, so a port matched every board and the IDE asked which one it was. The bundled
  `tools/mcx-discovery` reads the board's name from the probe's USB product string (`MCU-LINK FRDM-MCXN947 ...`),
  so the IDE shows the board next to its port, selects it, and `arduino-cli board list` names it. A probe that
  stores no board name reports `MCU-LINK on-board ...` (an FRDM-MCXA156 here does): its port shows as `Unknown`,
  and the board is chosen by hand as before. Another installed core whose boards match every MCU-LINK port by
  VID/PID alone (Zephyr Community Boards does, for its FRDM-MCXN947 and FRDM-RW612) makes the port match more
  than one board, and the IDE then doesn't choose ([TUTORIAL.md](TUTORIAL.md#3-troubleshooting)). Checked on
  macOS with Arduino IDE 2.3.10 and all five boards; on Linux and Windows, `mcx-discovery` names the five ports as on macOS
- **A guide to the bundled libraries**, [docs/bundled_libraries.md](docs/bundled_libraries.md) (and
  [in Japanese](docs/bundled_libraries.ja.md)), where the tutorial ends: which of the eight to use for what, a
  short sketch for each, and which timer each feature takes. Linked from the tutorial's "Where to go next" and the
  README
- **`llms.txt`** for LLMs and AI coding tools, at `https://teddokano.github.io/mcx-arduino-core/llms.txt`
  ([docs/llms.txt](docs/llms.txt)): the documents to read, and a few points to know before writing a sketch for this
  core (the board IDs, that instance names such as `Wire1` differ by board, Ethernet on each board, the bundled
  libraries, `Wire.setPins()`). A repo check
  makes sure its links point at files the repository tracks

### Changed
- **The third-party notices moved from `LICENSE` to `THIRD_PARTY_NOTICES.md`**, so that `LICENSE` holds only the
  MIT License and GitHub recognizes it. arduino-cli's license there is corrected to GNU GPL v3 (it said Apache
  License 2.0)
- **The Boards Manager package carries `LICENSE` and `THIRD_PARTY_NOTICES.md`**, in its top folder. Earlier
  packages had neither, as they hold only `hardware/nxp/mcx/` of the repository. `THIRD_PARTY_NOTICES.md` now also
  gives the license of Go's standard library and runtime, which the `gdb-bridge` and `mcx-discovery` executables
  contain. A repo check makes sure the package's copies match the ones at the top of the repository
- **`analogWrite()` keeps its resolution at high PWM frequencies, and `analogWriteFrequency()` sets the frequency
  to the nearest clock tick** (all boards): `PwmOut` kept the period and pulse width in whole microseconds, so the
  duty had at most as many steps as the period had microseconds. 8 bits held only up to about 3.9 kHz (51 steps
  at 20 kHz, 11 at 100 kHz), at the default 1 kHz no `analogWriteResolution()` gave more than 1001 steps, 30 kHz
  came out at 30.3 kHz, and above 1 MHz the period became 0 (24 MHz on FRDM-MCXC444). They are kept in ticks of
  the PWM's clock now, and on the FlexPWM boards the compare registers are written in ticks too, not through the
  SDK's 16-bit duty fraction. Every value is a step of its own while one period has as many ticks as the
  resolution has values: 8 bits up to 375 kHz on FRDM-MCXA153/A156, about 586 kHz on FRDM-MCXN947/N236 and
  187.5 kHz on FRDM-MCXC444, and 12 bits (and up to 48000 steps) at 1 kHz. A logic analyzer on all five boards
  read 240-260 ns and 480-500 ns for values 1 and 2 at 1 kHz and 12 bits, 180-200 ns and 400 ns for 1 and 2 at
  20 kHz and 8 bits, and a 500 ns period at 2 MHz; by the old arithmetic those pulses were 0. A pulse width set in microseconds
  (`Servo`, `PwmOut::pulsewidth_us()`) comes out as before. `examples/release_check/08` and `13` and
  `test_Servo` pass on all five boards
- **mcxPinState's `Wire` rows show the pins the bus is on**: after `Wire.setPins(A4, A5)`, the row names `A4`/`A5`
  instead of the bus's own pins. With a core before 0.12.0 the rows stay as they were

### Fixed
- **A sketch or library can define a class named `Ticker`** on the MCX boards: r01lib's own `Ticker` came in through
  `Arduino.h`, so a sketch's `class Ticker` (ESP32's core and several timer libraries have one) stopped the build
  with `redefinition of 'class Ticker'`. `Arduino.h` leaves it out now; a sketch that uses r01lib's `Ticker`
  includes `<Ticker.h>` itself, as `examples/Arduino_incompatible_API/r01lib_I3C_demo` does. `release_check/09`
  defines a `Ticker` of its own to keep it so
- **`delay()` on FRDM-MCXC444 no longer runs long under interrupts**: with no cycle counter on its Cortex-M0+, it
  counted a software loop, and every interrupt taken during it added its time on top: `delay(500)` took 501 ms,
  502.5 ms under a 1 kHz `TimerOne` and 514 ms under a 10 kHz one. It counts SysTick's counter now, as
  `delayMicroseconds()` already did there, and takes 500.005 ms by `micros()` in all three cases. The MCX boards
  count the cycle counter, which interrupts don't stop, and were right already
- **r01lib's `I3C` no longer hangs on a byte left in its receive FIFO** (the MCX boards):
  `examples/Arduino_incompatible_API/r01lib_I3C_demo` stopped printing after a few minutes on an FRDM-MCXN947 with
  three P3T1755s whose IBIs were coming in, while the LED kept blinking. A read of a target that had just sent an
  IBI came back right but left one more byte in the controller's receive FIFO, and the SDK's interrupt handler,
  with no transfer of its own going on, never read it, so its interrupt came straight back without end and `loop()`
  never ran again. The same happened with 0.11.0. r01lib now throws such a byte away from the interrupt (not
  while a transfer is reading its own bytes). On FRDM-MCXN947 the demo ran 15 minutes through 90 IBIs.
  `examples/Arduino_incompatible_API/test_r01lib_I3C_rx_leftover` (no wiring, but FRDM-MCXN236 needs an I3C sensor on
  D18/D19) leaves such a byte on purpose, 20 times, and checks that the sketch goes on; with the SDK's handler
  alone, it hangs on the first one. It passes on all four MCX boards (FRDM-MCXN236 with an FRDM-MCXN947's on-board
  P3T1755 wired to its D18/D19)
- **r01lib's `I3C` finds I3C targets on FRDM-MCXN236**: its dynamic address assignment (DAA) found none, so
  nothing past it worked. The board has no I3C device of its own, and r01lib's `I3C` had never been run on it.
  Its I3C1 clock was 12.5 MHz, at which the controller can't reach the push-pull rate r01lib asks for, and the
  open-drain low came out too short for the P3T1755. It is 25 MHz now, as on FRDM-MCXN947, and DAA finds the sensor.
  The same sensor answered at once over I2C on the same pins, before and after
- **The Arduino IDE debugger reads the peripheral registers** (all boards): CORTEX PERIPHERALS showed `0xffffffff`
  in every register, and `x/4wx 0x40105000` in the Debug Console answered `Cannot access memory`. LinkServer gives
  gdb a memory map with only the flash and the RAM, and gdb turned down every address outside it without asking
  the probe. The platform now has the IDE send `set mem inaccessible-by-default off` to gdb at the start of a debug
  session, and FRDM-MCXA153's GPIO3 reads `0x02010000` for `VERID`

## [0.11.0] - 2026-10-25

### Highlights
- Ethernet on every board: FRDM-MCXN947's on-board Ethernet with the bundled `MCXEthernet` library, and the official
  Ethernet library with a W5500 module on any of the five boards; both have the official interface, so its sketches
  move over unchanged or with one `#include`
- `Wire.endTransmission()` returns AVR's `0`-`5`, and `print()` writes hex in upper case, as AVR does
- Fixed: `millis()` and `micros()` count from boot (every board), and `micros()` no longer reads short after a late
  1 ms tick (the four MCX boards)

### Changed
- **`Wire.endTransmission()` returns AVR's codes**: `0` success, `2` the address not acknowledged, `3` a data byte
  not acknowledged, `4` another error, `5` timeout. It returned the driver's status code cut to 8 bits before
  (`134` for a NAK on the LPI2C, `138` for a timeout), so a sketch that compared against those numbers needs `2`
  and `5` now. The LPI2C can't tell a data byte's NAK from the address's and returns `2` for both;
  FRDM-MCXC444's Kinetis I2C tells them apart. The driver's code is still there, in full, from `Wire.lastStatus()`
- **`print()` and `println()` write hex in upper case**, as AVR's `Print` does: `Serial.print(255, HEX)` prints
  `FF` (it printed `ff`), and so do the digits past 9 in the other bases (`print(35, 36)` is `Z`). `String(255, HEX)`
  stays `ff`, as on AVR
- **`print()` and `println()` write a negative number in the other bases, and base `0`, as AVR does**: in any base
  but `DEC`, a negative number is its two's complement (`print(-1, 3)` is `102002022201221111210`; it was `-1` in
  the bases other than 2, 8 and 16, which already matched), and `print(65, 0)` writes the one byte `A` (it wrote
  `65`), as the `BYTE` of Arduino before 1.0 did. `String(n, base)` does the same for a negative number, as
  ArduinoCore-API's does: `String(-5, BIN)` is the 32 bits `11111111111111111111111111111011` (it was `-101`; 8 and
  16 already matched)
- API_COMPATIBILITY.md starts with what stays compatible from 1.0.0 and what doesn't, and a table of the instance
  names (`Wire1`, `Serial1`, `SPI1`, ...) on each board, which stay as they are

### Added
- `Wire.lastStatus()` (not in the official API): the driver's status code from the last `endTransmission()` or
  `requestFrom()`
- `MCXEthernet`, a bundled library for FRDM-MCXN947's on-board Ethernet (the chip's ENET and a LAN8741A PHY),
  with the official Ethernet library's interface: `Ethernet`, `EthernetClient`, `EthernetServer` and
  `EthernetUDP` keep their names, so a sketch moves over by changing `#include <Ethernet.h>` to
  `#include <MCXEthernet.h>`; the official library's 13 examples build that way, and 12 of them were run on the board. The header has its own name so
  that the official library, for W5x00 shields, stays usable on every board. TCP/IP is lwIP 2.2.1, run in a 1 ms
  timer interrupt (CTIMER2), so connections are served while the sketch is busy, as by a W5x00. `Ethernet.begin()`
  with no MAC address makes a locally administered one from the chip's unique ID, and `begin()` with a fixed address
  waits up to 3 s for the link, as a W5x00 does, so a `connect()` straight after it works. On the other boards the library
  stops the build with an error. See [its README](hardware/nxp/mcx/libraries/MCXEthernet/README.md) and the
  Ethernet section of [PIN_MAPPING_N947.md](PIN_MAPPING_N947.md). Its own examples are `DhcpAddress_N947`,
  `WebServerLed_N947`, `UdpEcho_N947`, `HttpGet_N947`, `WebTemperature_N947` (the on-board temperature sensor as a
  page and as JSON) and `WebButtonsRgb_N947` (the buttons and the RGB LED on a page that updates itself). Checked on the board with them and with the new
  `release_check/25_ethernet_pc_N947`, whose PC side (`pc_check.py`) pings the board, echoes UDP and TCP through it
  and has the board connect back
- `MCXEthernet` takes the seed of lwIP's random numbers from the chip's ELS (its PRNG, seeded from the TRNG), and
  gives each TCP connection a random initial sequence number: lwIP's first local port and its sequence numbers came
  out the same at every boot, so a sketch that connected to a server again right after a reset could collide with
  the connection the server still remembered
- New example sketch `test_enet_bringup_N947`: the ENET and PHY on their own, with no lwIP (the PHY's ID over MDIO,
  the link, and a DHCP DISCOVER sent as a raw frame once a second and the OFFER), to tell a hardware problem from one in
  `MCXEthernet`
- CI builds the examples of ten third-party libraries, pinned to a version, on every board: ArduinoJson,
  LiquidCrystal, DHT sensor library, Adafruit NeoPixel, OneWire, Adafruit BusIO, Adafruit Unified Sensor, Ethernet,
  PubSubClient and SD (`.github/third_party/`). The ones known not to build are listed with the reason, and the
  check fails on any other failure and on a listed one that starts to build. On FRDM-MCXN947 it also builds the
  Ethernet examples on `MCXEthernet`
- The official Ethernet library run on a board: on FRDM-MCXA153 with a WIZnet W5500 module, 12 of its 13 examples
  work, and on FRDM-MCXA156, FRDM-MCXN236, FRDM-MCXC444 and FRDM-MCXN947 the four of them tried (see the Ethernet 2.0.2 row
  of [API_COMPATIBILITY.md](API_COMPATIBILITY.md)'s third-party libraries for what was changed in them, and for
  `stop()` taking about 200 ms straight after a write)
- PubSubClient (MQTT) run on a board: its four Ethernet examples work on FRDM-MCXN947 with a mosquitto broker,
  on `MCXEthernet` and on the official Ethernet library with a W5500 module (see its row in
  [API_COMPATIBILITY.md](API_COMPATIBILITY.md))
- New release check `26_ethernet_w5500_external_module`, optional: any board with a W5500 module under the official
  Ethernet library, checked from the PC with #25's `pc_check.py`. The module's RST is on D8 on every board. CI builds
  it with the third-party libraries (`.github/third_party/repo_sketches.txt` lists this repository's sketches that
  need them)
- `MCXEthernet`'s buffers are sized from measurements on the board: lwIP's heap holds a full receive window for
  each of the 8 connections (it ran short with more than 7 before, which slowed them), and the TCP window, send
  buffer and ENET rings give 35-47 Mbit/s from a PC and about 70 Mbit/s to one on a 100 Mbit/s link (23 and 41
  before). A UDP socket keeps up to 16 received packets (4 before), so a burst of 1000 full-size packets arrives
  whole. A sketch using it takes about 133KB of RAM (about 79KB before) of the board's 384KB
- `MCXEthernet`'s `EthernetUDP::beginPacket()` returns `0` for the address 0.0.0.0, port 0 or an IPv6 address, as
  the official library does for the first two (it went on to build a packet with nowhere to go)
- The documents say what the network support leaves out: TLS (HTTPS, MQTT over TLS), IPv6, Wi-Fi and sending a
  ping (the notes in the [Ethernet section of API_COMPATIBILITY.md](API_COMPATIBILITY.md#ethernet), `MCXEthernet`'s
  README, the tutorial). That section now shows both ways of using Ethernet as supported, with these as notes
- New example sketch `test_ethernet_throughput`, with a PC script (`pc_throughput.py`): TCP and UDP rates both
  ways, on FRDM-MCXN947's `MCXEthernet` or, on any board, the official Ethernet library with a W5500 module
- TUTORIAL.md and TUTORIAL.ja.md have an Ethernet section (2.16): a W5500 module with the official library on any
  board, with its wiring and a small web server, and the changes for FRDM-MCXN947's on-board Ethernet
- A Fritzing part for the W5500 Lite module (`fritzing/W5500_Lite/`), for the wiring pictures of the Ethernet section
  and `release_check/26`
- The API reference (`docs/api/`) also covers the bundled `EEPROM`, `Servo` and `MCXEthernet` libraries, and is
  published from `main` on GitHub Pages: <https://teddokano.github.io/mcx-arduino-core/api/>
- The regression check builds in parallel: about 3 minutes for a push (5 before) and 8 for the full and third-party
  run (26 before), with the same results. Locally, `.github/scripts/compile_all_boards.sh` builds the five boards
  from one queue

### Fixed
- **`millis()` and `micros()` count from boot**, as on AVR: the core started them at their first call, so a sketch
  that called `delay(500)` first read `0` there (`delay()` keeps its own time). Now they start before `setup()`.
  Checked by `release_check/09` on all five boards
- **`micros()` stays right when the 1 ms tick runs late** (FRDM-MCXA153, FRDM-MCXN947, FRDM-MCXA156, FRDM-MCXN236):
  the tick took the time it ran as the start of the millisecond, so after a late one `micros()` read short (or went
  back) by however late it was, until the next tick. The tick waits behind `MCXEthernet`'s, which shares its lowest
  priority, and behind code with interrupts off: with the Ethernet busy, a 1 kHz signal timed with `micros()` read
  873-1087 us. It now counts whole milliseconds from the cycle counter, which also brings back ticks missed while
  interrupts were off for over 1 ms

## [0.10.1] - 2026-10-20

Fritzing parts only: the board package is unchanged, so Boards Manager still offers 0.10.0, and this release has no
package zip.

### Added
- Fritzing parts for the five boards: FRDM-MCXA153, FRDM-MCXA156, FRDM-MCXN236, FRDM-MCXN947 and FRDM-MCXC444, one
  `.fzpz` each, with breadboard, schematic and PCB views. They have the Arduino sockets (D0-D13, D18/D19, A0-A5,
  power), `PWM0`-`PWM5` (not on FRDM-MCXC444) and the mikroBUS sockets, with the pin names and MCU pins from the
  PIN_MAPPING documents. Drag a `.fzpz` onto Fritzing to use it (tested with Fritzing 1.0.1 on macOS); see
  [fritzing/README.md](fritzing/README.md). The sockets and buttons were placed from photos of the boards (to about
  1 mm), so the parts are for wiring a breadboard, not for designing a shield PCB

## [0.10.0] - 2026-10-18

### Highlights
- New board: FRDM-MCXC444, a Cortex-M0+ laid out like UNO R3 (see [PIN_MAPPING_C444.md](PIN_MAPPING_C444.md))
- A bundled `Servo` library with the official one's interface, so `#include <Servo.h>` sketches build and run
- `Client`, `Server`, `UDP`, `IPAddress` and `<avr/pgmspace.h>`, so libraries such as `Ethernet` and PubSubClient build
- Fixed on every board: `micros()` no longer turns interrupts back on inside `noInterrupts()`

### Added
- FRDM-MCXC444 support: a fifth board, **FRDM-MCXC444 (mcx-arduino-core)** under Tools → Board. 256KB of flash,
  of which a sketch gets 248KB (the top 8KB hold `EEPROM`), and 32KB of RAM. A sketch can test for it with
  `ARDUINO_FRDM_MCXC444`. The MCXC444 is a Kinetis Cortex-M0+ at 48MHz with no FPU, and the board is laid out
  like UNO R3: `Serial` is both the USB serial port and `D0`/`D1`, with no `Serial1`; `analogWrite` on `D3`, `D5`, `D6`, `D9` and `D10` (TPM; `D5`,
  `D6` and `D9` share one channel, so one of them at a time); `analogRead` on `A0`-`A5` (ADC16); `tone` on the PIT;
  `Wire` on `D18`/`D19`, `Wire1` on the on-board accelerometer's bus; `SPI` on `D10`-`D13`; `EEPROM` in the top 8KB
  of flash; the bundled `Servo`; I2C target mode (a bus can't address its own target there) and
  `Wire.setWireTimeout` (SCL only). The flash
  option byte keeps `D4` (the reset-time NMI pin, also the `SW3` button) from stopping the board when it is low at
  power-up. The Cortex-M0+ has no stack limit, so the stack sits at the bottom of RAM: an overflow locks the core up
  before it overwrites anything, and after the reset the board stops with
  `error: HardFault: stack overflow, most likely (the core locked up and reset)`. See `PIN_MAPPING_C444.md`
- The bundled `mcxPinState` knows FRDM-MCXC444's pins and instances (`Wire1` on the accelerometer's bus, no `SPI1`
  or `Serial1`), names its pins the Kinetis way (`PTA1`), and tells GPIO from a peripheral on a chip whose GPIO is
  ALT1, not ALT0
- The bundled `mcxRCServo`'s examples drive the servo from `D3` on FRDM-MCXC444, which has no `PWM0`-`PWM5`
- The network base classes `Client`, `Server`, `UDP` and `IPAddress` (`Client.h`, `Server.h`, `Udp.h`,
  `IPAddress.h`), with the same virtual functions as ArduinoCore-API's, so libraries built on them now compile:
  the official `Ethernet` library for W5x00 shields, and libraries that take a `Client&` such as PubSubClient.
  `IPAddress` holds an IPv4 or IPv6 address, as in ArduinoCore-API. As on AVR, `Arduino.h` doesn't include them
- `<avr/pgmspace.h>`, with the rest of avr-libc's PROGMEM interface: the `_near`/`_far` forms of `pgm_read_*()`,
  `pgm_read_qword()`, `pgm_get_far_address()`, `PGM_VOID_P`, the `prog_char` family of types, and the `_P` and
  `_PF` string, memory and `printf`/`scanf` functions (`strcpy_P()`, `memcpy_P()`, `strlen_P()`, `sprintf_P()`, ...).
  `Arduino.h` includes it, as AVR's does. Libraries such as PubSubClient stopped at `pgm_read_byte_near()` before
- A bundled `Servo` library with the official Servo library's interface (`#include <Servo.h>`, `attach()`,
  `write()` in degrees or microseconds, `read()`, `detach()`, ...), so sketches written for it build unchanged.
  It runs on the PWM pins (`PWM0`-`PWM5`, and `D3`/`D5`/`D6`/`D9` on FRDM-MCXA156 and FRDM-MCXN236; on FRDM-MCXC444
  `D3`/`D5`/`D6`/`D9`/`D10`), with the
  pulses from the PWM hardware; on other pins `attach()` stops the sketch with an error message. `#include <Servo.h>` stopped with
  "No such file" before, since the official library has no build for this core. Examples `Sweep` and `Knob`
- New example sketches `test_network_base_classes`, `test_avr_pgmspace` and `test_micros_noInterrupts` (no wiring),
  and `test_Servo` (one jumper). For FRDM-MCXC444, `test_bringup_C444` (no wiring: the board's first steps in
  order) and `test_analogRead_precision_C444` (reads known voltages, and the ADC's internal ones)
- `examples/release_check` runs on FRDM-MCXC444; the jumpers it takes there are in its README
- [PIN_MAPPING_C444.md](PIN_MAPPING_C444.md), with pin diagrams. `API_COMPATIBILITY.md`, the READMEs and the
  tutorials cover the fifth board
- The tutorials' install steps have screenshots, and their troubleshooting covers a build that fails because the
  board selector switched to another core's board (every FRDM board's MCU-Link has the same USB ID)

### Changed
- `pgm_read_ptr()` gives `void *`, as in avr-libc, instead of `const void *`
- `pgm_read_word()`, `pgm_read_dword()`, `pgm_read_float()` and `pgm_read_ptr()` read at any address, as on AVR, where
  AVR code reads words from odd offsets of byte tables (on these Cortex-M33 boards they already did; the code is the same)

### Fixed
- `micros()` turned interrupts back on whenever it was called, even between `noInterrupts()` and `interrupts()`, so
  a timing loop that read `micros()` with interrupts off was cut into by SysTick and every other interrupt. It now
  leaves them as it found them. Checked with `test_micros_noInterrupts` on all five boards

## [0.9.1] - 2026-10-11

### Highlights
- Fixed: `analogRead(0)`, as in `randomSeed(analogRead(0))`, no longer stops the sketch on FRDM-MCXA153, FRDM-MCXA156
  and FRDM-MCXN236: `0`-`5` mean `A0`-`A5`, as on AVR
- Fixed: a `static` object inside a function now links (no more "undefined reference to `__cxa_guard_acquire`")
- New example `r01lib_I3C_demo`: I3C dynamic address assignment and In-Band Interrupts with the on-board temperature sensor

### Fixed
- `analogRead(0)` stopped the sketch ("AnalogIn: unsupported analog pin"), and so did the common
  `randomSeed(analogRead(0))`: the core took `0` as `D0`, which has no analog input. As on AVR, `0`-`5` now mean
  `A0`-`A5`. `D0`-`D5` are never analog inputs on these boards, so no call that worked before reads another pin now.
  `0` stops the sketch wherever `A0` does: on FRDM-MCXN947, where `A0`/`A1` have no analog input, use `analogRead(2)`
- A static inside a function that is made at run time (an object with a constructor, such as a lazily made
  "singleton", or a value set from a function call) failed to link with "undefined reference to
  `__cxa_guard_acquire`". The core now builds C++ with `-fno-threadsafe-statics`, as AVR's core does. Sketches
  that built before produce the same binary

### Added
- New example sketch `test_analogRead_channel_numbers` (no wiring), also run by `release_check/08`
- New example sketch `test_function_local_static` (no wiring), also run by `release_check/09`
- New example sketch `Arduino_incompatible_API/r01lib_I3C_demo`: dynamic address assignment (DAA), CCCs and
  In-Band Interrupts with the on-board P3T1755, through r01lib's `I3C` class and its `P3T1755` driver class
  (copied into the sketch's folder). Converted from NXP's r01lib demo for FRDM boards. Checked on FRDM-MCXA153,
  FRDM-MCXA156 and FRDM-MCXN947

### Changed
- `TwoWire`'s constructor is documented as the core's own, for making `Wire`, `Wire1` and `Wire2`: it takes
  r01lib's raw pin values, so a `TwoWire` made in a sketch from names such as `MB_SDA` stops in `panic()` at
  `begin()`. Use `Wire`, `Wire1` or `Wire2`
- The bundled `mcxRCServo`'s README notes `SG90_basic` turning a servo from FRDM-MCXA156's `D3`, `D5`, `D6` and `D9`

## [0.9.0] - 2026-10-09

### Highlights
- New board: FRDM-MCXN236, with two resistors removed for `A1`/`A2` (see [PIN_MAPPING_N236.md](PIN_MAPPING_N236.md))
- FRDM-MCXA156: `analogWrite()` on `D3`, `D5`, `D6` and `D9`, as on an Arduino UNO, in addition to `PWM0`-`PWM5`
- Fixed on every board: two PWM pins that share a period keep the frequency `analogWriteFrequency()` set, and each keeps its own duty
- Fixed on every board: `analogWrite()` after `pinMode()` on the same pin outputs PWM again

### Added
- FRDM-MCXN236 support: a fourth board, **FRDM-MCXN236 (mcx-arduino-core)** under Tools → Board, for the
  Rev C board. The core assumes R25 and R67 are removed, so `A1`/`A2` aren't also wired to the CAN transceiver
  ([PIN_MAPPING_N236.md](PIN_MAPPING_N236.md)). 1MB of flash, of which a sketch gets 960KB (the top 64KB hold
  `EEPROM`), and 224KB of RAM. A sketch can test for it with `ARDUINO_FRDM_MCXN236`
  - `Serial` over USB and `Serial1` on `D0`/`D1` (also the MikroBus UART). No `Serial2`
  - `Wire` on `D18`/`D19`, and `Wire1` on the MikroBus I2C, where the on-board FXLS8974CF accelerometer is
    (at `0x18`). Both are plain I2C, so both have target mode and `setWireTimeout()`. `Serial1` and `Wire1`
    share one FlexComm and work at the same time. The board has no temperature sensor and no I3C device
  - `SPI` on `D10`-`D13` (no `SPI1`: the MikroBus SPI is the same lines), `analogRead()` on `A0`, `A1`, `A2`,
    `A4` and `A5`, `analogWrite()` on `PWM0`-`PWM5`, four of which are `D3`, `D5`, `D6` and `D9`, `tone()`,
    interrupts, `EEPROM` (1KB), uploading and debugging. `A3` is the blue LED's pin, so `analogRead(A3)`
    returns `-1` instead of stopping the sketch
- FRDM-MCXA156: `analogWrite()` and `analogWriteFrequency()` on `D3`, `D5`, `D6` and `D9` (FlexPWM1), ten PWM
  pins in all. `D6` and `D9` share a period; `D3` is also the red LED
- `digitalPinHasPWM()` is true for `D3`, `D5`, `D6` and `D9` on FRDM-MCXA156 and FRDM-MCXN236
- New example sketch `test_analogWrite_pairs_and_pinMode` (the fixes below, no wiring), also run by `release_check/08`
- `release_check/09_no_wiring_software_checks`: the checks that need no peripheral (math constants, compatibility
  macros, AVR-era helpers, `Print`, `String`) moved out of `release_check/01`, which had come within 40 bytes of
  FRDM-MCXA153's flash. Together the two report the same checks `01` did
- The bundled `mcxPinState` knows FRDM-MCXN236's pins and instances, and the bundled `mcxRCServo`'s README lists
  the new PWM pins and which pins share a period
- [PIN_MAPPING_N236.md](PIN_MAPPING_N236.md), with the board change and pin diagrams. `API_COMPATIBILITY.md`,
  the README and the tutorials cover the fourth board

### Fixed
- Two PWM pins share a period when they are the two channels of one FlexPWM submodule (`PWM0`/`PWM1`,
  `PWM2`/`PWM3`, `PWM4`/`PWM5`), as the documentation said, but the core did not keep it so. After
  `analogWriteFrequency()` on one pin, `analogWrite()` on the other put back its own old 1kHz period and left
  the first pin's duty wrong; and a shorter period could leave the other pin stuck high. The period and both
  duties are now kept per pair, so either pin can be written in any order, and a pin whose partner is already
  running starts at the partner's frequency
- `analogWrite()` after `pinMode()` on the same pin set only the duty, and the pin stayed a GPIO. It now puts
  the pin back on PWM, and `mcxPinState` shows one owner for it
- Uploading with several boards connected could fail with "The selected port could not be matched to a debug
  probe" although the board was connected: LinkServer's probe list had once left it out, just after another
  board was flashed. The upload now looks for the port's probe once more a second later before giving up

### Changed
- `analogWrite()`'s documentation said it stops the sketch on a pin without PWM. It sets the pin HIGH or LOW
  (at or above half scale, or below), as the AVR core does, and now says so
- CI compiles every example for FRDM-MCXN236 too
- `release_check/23` runs the `Waveshare_TFT_Touch` library's `SDBitmapViewer` example (1.3.1 or later) on
  every board, in place of `SDBitmapViewerDemo`, which targets FRDM-MCXA153 and FRDM-MCXN947 only
- `release_check/21` (and `test_combined_peripherals`) warns when the temperature sensor does not answer. The
  sensor library returns a leftover value on a failed read, which could pass as a sane temperature

## [0.8.0] - 2026-10-05

### Highlights
- New board: FRDM-MCXA156, with two small changes to the board (see [PIN_MAPPING_A156.md](PIN_MAPPING_A156.md))
- On FRDM-MCXA156: three hardware serial ports (`Serial2` is new), two plain I2C buses that can both be targets, and six analog inputs
- Fixed on every board: `attachInterrupt()` no longer drops the pull-up that `pinMode()` set, and `CHANGE` fires on both edges
- Fixed on every board: a pin read with `analogRead()` works as a digital pin again

### Added
- FRDM-MCXA156 support: a third board, **FRDM-MCXA156 (mcx-arduino-core)** under Tools → Board.
  The core assumes two changes to the board, both in [PIN_MAPPING_A156.md](PIN_MAPPING_A156.md):
  R59/R60 moved to pins 2-3, so `SPI` reaches `D10`-`D13`, and R75/R76 removed, so `A4`/`A5` aren't
  also wired to the CAN transceiver. 1MB of flash, of which a sketch gets 1008KB (the top 16KB hold
  `EEPROM`), and 120KB of RAM. A sketch can test for it with `ARDUINO_FRDM_MCXA156`. Every
  `examples/release_check` item that applies to it passes on hardware, as on the other two boards
  - `Serial` over USB, `Serial1` on `D0`/`D1`, and `Serial2` on the MikroBus UART (`MB_TX`/`MB_RX`), with
    `serialEvent2()`. `Serial2` is new, and this board is the only one with it
  - `Wire` on `D18`/`D19`, where the on-board P3T1755 temperature sensor is (at `0x48`), and `Wire1` on the
    MikroBus I2C (`MB_SDA`/`MB_SCL`). Both are plain I2C, so both have target mode and `setWireTimeout()`,
    which the I3C-based `Wire1` of the other boards lacks
  - `SPI` on `D10`-`D13` and `SPI1` on the MikroBus, `analogRead()` on `A0`-`A5`, `analogWrite()` on
    `PWM0`-`PWM5`, `tone()`, interrupts, `EEPROM` (1KB), uploading and debugging
- The example sketches that read the on-board sensor through `Wire1` use `Wire` on FRDM-MCXA156
- New example sketches `test_attachInterrupt_keeps_pinMode` and `test_digitalRead_after_analogRead`
  (the fixes below, no wiring), both also run by the new `release_check/08`
- `release_check/15_wire_wire1_jumpered_A156`: FRDM-MCXA156's `Wire` and `Wire1` jumpered together
  (`MB_SDA`-`D18`, `MB_SCL`-`D19`): the sensor from `Wire1`, each bus as the other's target, and a stuck bus
- The bundled `mcxPinState` knows FRDM-MCXA156's instances (`Wire1` on the MikroBus I2C, `Serial2`), and
  the bundled `mcxRCServo`'s README lists its `PWM0`-`PWM5` pins (the library's pulse widths are checked
  there by `release_check/13`)
- [PIN_MAPPING_A156.md](PIN_MAPPING_A156.md), with the board changes and pin diagrams. `API_COMPATIBILITY.md`
  covers all three boards. `docs/porting_a_new_board.md` gains what this board taught: pins that come out of
  reset with their input buffer off, and a binary comparison broken by a change in line count
- `release_check/23` names the example to run on FRDM-MCXA156, `SDBitmapViewer`: the library's
  `SDBitmapViewerDemo` does not target this board

### Fixed
- `attachInterrupt()` no longer undoes `pinMode()`. The first call on a pin set it to input with no
  pull, so `pinMode(pin, INPUT_PULLUP)` followed by `attachInterrupt()` (the usual way to wire a button
  or an open-drain INT line) left the pin floating unless something outside pulled it up, and an
  `OUTPUT` pin stopped driving. The pin now keeps its direction and pull, as on AVR
- `attachInterrupt(pin, isr, CHANGE)` fired on the falling edge only. It now fires on both edges
- A pin read with `analogRead()` could no longer be used as a digital pin: after `analogRead(A0)`,
  `pinMode(A0, INPUT_PULLUP)` left `digitalRead(A0)` at 0, and an interrupt on the pin never fired.
  `analogRead()` turns the pin's input buffer off, as the ADC needs, and nothing turned it back on

### Changed
- Every board-specific branch in the core, the bundled libraries and the examples now names each
  board and ends in `#error`, instead of falling back to "the other board" in an `#else`. A board
  added later stops at each place that needs it rather than silently taking another board's settings.
  The hygiene check `board-fallback` keeps it so. The FRDM-MCXA153 and FRDM-MCXN947 builds are unchanged
  (every example's binary is byte-identical before and after)
- Debugging with several boards connected: gdb-bridge now also picks a probe that does not report
  its chip (the FRDM-MCXA156's on-board MCU-LINK leaves it blank), when it is the only such probe and
  no probe reports the board's chip
- CI compiles every example for FRDM-MCXA156 too. A sketch whose directory name ends in a chip name
  (`_N947`, `_A156`, ...) is built for that board only

## [0.7.1] - 2026-09-28

### Highlights
- FRDM-MCXA153: uploading and debugging work with LinkServer 26.9.130 installed, as long as an earlier LinkServer (such as 26.6.137) is installed alongside it
- README and TUTORIAL give direct download links for LinkServer 26.6.137, which NXP's LinkServer page no longer lists

### Fixed
- FRDM-MCXA153: uploading or debugging a sketch larger than 32KB failed with LinkServer 26.9.130 ("Attempt to load into missing flash area"), which reads the board's 128KB of flash as 32KB. `upload.sh`/`upload.bat` and `gdb-bridge` now pass over 26.9 and use another LinkServer installed alongside it. They do so for FRDM-MCXN947 too, which works with 26.9 itself: LinkServer leaves a background server running after an upload, and 26.9 fails ("Redlink interface error 240") when the one it finds was started by 26.6, so both boards have to use the same version. With only 26.9 installed they still use it, since other boards and an FRDM-MCXA153 sketch of 32KB or less are fine, and an FRDM-MCXA153 upload that fails says what to do.

### Changed
- README and TUTORIAL (English and Japanese) explain the LinkServer 26.9.130 problem and link to LinkServer 26.6.137's installer for each OS (Windows, macOS on Apple silicon and Intel, Linux on x86_64 and arm64).

## [0.7.0] - 2026-09-26

### Highlights
- New bundled `EEPROM` library: 1KB that survives resets, power cycles and uploads
- I2C: target (slave) mode on `Wire`, and `setWireTimeout()` so a stuck bus no longer hangs the sketch
- Crashes and errors now print `error: ...` on the Serial Monitor instead of hanging silently, and stack overflows are caught
- More AVR/UNO compatibility: `Serial.begin(baud, config)`, `serialEvent()`, `SDA`/`SCL`, `itoa()`/`dtostrf()` and more
- Fixes: uploading and debugging with two boards attached, a `Wire` buffer overflow, `Serial.print(double)` rounding

### Added
- `EEPROM`, a bundled library with the AVR EEPROM library's interface: `read()`/`write()`/`update()`, `EEPROM[i]`, `get()`/`put()` of any type, `length()`, range-for over `EEPROM`, and `E2END`. 1024 bytes, as on UNO R3, kept across resets, power cycles and uploads. The bytes live in the top of the MCU's on-chip flash, which the linker scripts now keep the program out of: 16KB on FRDM-MCXA153 (so a sketch there gets 112KB, down from 128KB) and 64KB on FRDM-MCXN947, in the second flash bank. Written from scratch, with no code from AVR's library. How it works:
  - A write appends a small record (16 bytes on FRDM-MCXA153, 128 on FRDM-MCXN947, the smallest each flash programs) to one of two halves, in ~0.1-0.5ms. When that half is full, every ~440 writes on FRDM-MCXA153 and ~250 on FRDM-MCXN947, the other half is erased and the current contents written there in one go, so that write takes up to ~6ms / ~11ms (measured). Reads come from a copy in RAM
  - The new half only takes over once its header, written last, is in place, and each record carries a CRC, so a reset or power loss in the middle of a write leaves everything up to the previous write intact. Resets are tested: `examples/Arduino_compatible_API/test_EEPROM_reset_during_write` (also `examples/release_check/07`) resets the board with the watchdog at a random moment inside a write, 1000 times per run, half of them aimed at the writes that erase and copy. On both boards every write before the reset was there afterwards, and the 4-byte value it cut was either wholly there or not at all. That holds for any write of up to 12 bytes on FRDM-MCXA153 and 124 on FRDM-MCXN947, which goes into one record; a longer `put()` cut short can be left part old, part new. Power loss is not tested: it can leave flash cells half programmed, which a reset doesn't
  - A reset in the middle of an erase or a program can leave flash that is a bus fault to read, its ECC no longer matching. On FRDM-MCXN947 that made the first `EEPROM` access after such a reset hang, and every boot after that too, since uploads don't erase the area: the test above found it within a few hundred resets. The library now reads the flash with bus faults masked and treats what it can't read as a half not in use or a record cut short. In the 1000 resets after the fix, 245 boots on FRDM-MCXN947 found unreadable flash and all went on correctly, the first of them from the state that had hung. On FRDM-MCXA153 no reset has left any, in 2000
  - A byte that already holds the value is not written again, so `write()` behaves as `update()`
  - Serial input that keeps arriving during one of the longer writes can be lost, measured with a continuous stream at 115200 baud: ~20 bytes per such write on FRDM-MCXA153, where interrupts wait while the flash the program runs from is busy, and ~60 on FRDM-MCXN947, where they don't, but the 64-byte receive buffer fills while the write blocks. Every gap in the stream came right after one of those writes, none after the other ~9000
  - Uploading a sketch leaves the storage alone, and so does loading one through the debugger: checked on both boards by dumping it before and after `LinkServer flash load` (what `upload.sh` runs) and after gdb's `load` through `gdb-bridge` (what the IDE's Debug button starts). Also checked from Arduino IDE 2 on macOS, with both boards attached: a boot counter kept in `EEPROM` carried on through an upload and through a debug session, on each board

  The flash drivers come from the same MCUXpresso SDK 2.16 releases as the rest of each board's drivers (`fsl_romapi.h` on FRDM-MCXA153, `fsl_flash.c`/`.h` on FRDM-MCXN947), unmodified. Checked on both boards by `examples/Arduino_compatible_API/test_EEPROM` (also `examples/release_check/06`): the API, then a pattern and 2000 writes that make the storage start afresh several times, then a reset it does itself and a read-back; run again, it checks the previous run's data came through the upload. The library has one example, `EEPROM_settings`
- `Wire.setWireTimeout()` / `getWireTimeoutFlag()` / `clearWireTimeoutFlag()` and the `WIRE_HAS_TIMEOUT` macro, with the same signature and defaults as ArduinoCore-avr (disabled until called). A target that holds the bus used to hang the sketch forever inside `endTransmission()`/`requestFrom()`; with a timeout set, the transfer now gives up and returns an error. Built on the LPI2C's hardware pin-low timeout, so what is timed is how long SCL or SDA stays low in one stretch, not the whole transaction. The hardware caps the limit: ~87ms on FRDM-MCXN947 at any bus speed, but on FRDM-MCXA153 ~87ms at 100kHz and ~21.8ms at 400kHz, where even the 25ms default gets clamped. Three things were needed beyond switching the counter on, each found on hardware:
  - This core's own wait for the address to leave the TX FIFO never checked for errors. It was the one loop a stuck bus could still spin in forever, timeout or not
  - A line held low while no transfer is running latched the LPI2C's bus-busy flag, and only a STOP cleared it. Releasing the line is not a STOP, so every later transfer failed as busy, even after a reset. With a timeout set, the bus-idle timeout (`BUSIDLE`) is now enabled too, so a bus that stays high for a moment counts as free again
  - After a timeout, the LPI2C finished the byte it was in once the target let go, then went on holding the bus itself, waiting for a command that never came, so every later transfer timed out at once. A STOP is now queued on a timeout, so the transfer ends cleanly whenever the line is released, with or without `reset_with_timeout`
- The timeout works on the LPI2C buses: `Wire`, and `Wire2` on FRDM-MCXN947. `Wire1` runs on I3C, and `setWireTimeout()` has no effect there. On a timeout `endTransmission()` returns `138` (`kStatus_LPI2C_PinLowTimeout` truncated to `uint8_t`), not AVR's `5`, in line with this core's other non-AVR codes. `Wire` was verified on hardware, both boards, by `examples/Arduino_compatible_API/test_Wire_setWireTimeout`. It needs only two jumper wires per bus: the sketch holds SCL low from a spare pin in the middle of a transfer. `Wire2` is checked by the same sketch on FRDM-MCXN947, with two more jumpers. The same sketch measures the cap at 400kHz, and on FRDM-MCXA153 it matches the numbers above; the cap at 1MHz there, ~10.9ms, was measured too. It also checks that a board that is its own target keeps answering through a timeout, with and without the reset
- AVR-era helpers that sketches and libraries use without including anything, each of which used to be a compile error:
  - `itoa()`/`utoa()`/`ltoa()`/`ultoa()`. `itoa()`/`utoa()` are newlib's own, which `-std=c++20` had hidden; `ltoa()`/`ultoa()` are new. `int` is 32 bits here, so `itoa(-1, s, 16)` gives `"ffffffff"`, not AVR's `"ffff"`
  - `dtostrf()`, rounded and padded as on AVR
  - `word(h, l)` and `makeWord()` (the `word` type was already there), and `_BV()`
  - `DEFAULT`/`INTERNAL`/`EXTERNAL` and `AR_DEFAULT`/`AR_INTERNAL`/`AR_EXTERNAL` for `analogReference()`, which stays a no-op. Until now a sketch's `analogReference(DEFAULT)` failed to build
  - `HardwareSerial` as another name for `Serial`'s class, for libraries that take a `HardwareSerial&`
  - avr-libc's string functions that aren't ISO C: `strlcpy()`, `strlcat()`, `strdup()`, `strndup()`, `strtok_r()`, `strnlen()`, `strsep()`, `memccpy()`, `memmem()` and `strcasestr()`, and `M_PI` with the other `M_` constants of `<math.h>` (`M_E`, `M_LN2`, `M_SQRT2`, …). newlib has them all, but hides them under `-std=c++20`, so they were compile errors; ArduinoJson's `JsonConfigFile` example failed on `strlcpy()`. They are declared in `Arduino.h` rather than switching to `-std=gnu++20`, which AVR and UNO R4 use in their `gnu++` forms: that would expose all of newlib's BSD and XSI names, and a sketch's global `int index` or `int x0, y0, x1, y1`, which builds on AVR, would then fail against `index()` and `y0()`/`y1()` (tried: `'int index' redeclared as different kind of entity`)

  Checked on hardware by `examples/Arduino_compatible_API/test_avr_compat_helpers`, and by a new section in `examples/release_check/01`
- `Serial.begin(baud, config)`, for devices that talk 7E1, 8N2 and the like (Modbus, older instruments). `SERIAL_7N1` through `SERIAL_8O2` are defined, with the same values as ArduinoCore-API. The LPUART can't do 5 or 6 data bits, mark/space parity or 1.5 stop bits, so those constants are left undefined: a sketch that asks for one fails to build, naming the constant, instead of talking to its device in the wrong format. A byte that fails the parity check is dropped, as on AVR. Underneath, r01lib's `Serial` gains Mbed's `format(bits, parity, stop_bits)`. A loopback can't tell a wrong format from a right one, since the receiver expects whatever its own transmitter sends, so `examples/Arduino_compatible_API/test_Serial1_format_end_serialEvent` also reads every frame bit by bit off the RX pin, through the GPIO input register, checking the data bits, the parity bit and the stop bits of all twelve formats, and sends hand-made frames with a wrong parity bit to see them dropped. It passes on both boards, and fails when `format()` is broken on purpose (even and odd swapped, 2 stop bits ignored)
- `Serial.end()`: waits for pending output, stops receiving, drops what wasn't read, and hands the TX/RX pins back as plain GPIO inputs. `begin()` starts the port again. On FRDM-MCXN947, where `Serial1` shares its pins with `Wire1`, ending a `Serial1` that was never begun leaves the pins alone
- `serialEvent()` and `serialEvent1()` are called after each `loop()` while their port has something to read, as on AVR. A sketch could define them before, but nothing called them
- `Wire` is now a `Stream`, as in the official cores, so it has `peek()`, `flush()`, `print()` and the `readBytes()`/`parseInt()` family, and can be passed to code that takes a `Stream&` or `Print&`. Along with it, `Print` gets a virtual `flush()` and `Stream` the `uint8_t*` forms of `readBytes()`/`readBytesUntil()`, both as in ArduinoCore-API
- I2C target (slave) mode on `Wire`: `Wire.begin(address)`, `onReceive()`, `onRequest()`, and `write()`/`available()`/`read()` inside those handlers, as on AVR. The board stays a controller too, as on AVR, and can even address its own target. Built on the SDK's `LPI2C_Slave*` interrupt API, with what it leaves to the caller filled in, each seen on hardware:
  - FRDM-MCXA153's SDK (`fsl_lpi2c` 2.5.4) switches the master off when it starts the slave, so every controller transfer after `begin(address)` waited forever. FRDM-MCXN947's SDK (2.2.4) doesn't. The master is switched back on
  - When a controller reads more than `onRequest()` wrote, the SDK sends nothing and holds the bus with clock stretching for good. The rest is sent as 0xFF, as on AVR
  - A write longer than the 128-byte buffer is NAKed from the byte that doesn't fit, with the byte still read out, since an unread byte leaves the interrupt firing
  - What a target receives is kept apart from what `requestFrom()` reads. Sharing one buffer, a board reading its own target lost the first byte, since the target's `onReceive()` ran in the middle of the read
  - Re-creating the controller (`end()`, or the reset after a `setWireTimeout()` timeout) stops the LPI2C, target side included, so the target is started again with it

  Not on `Wire1`, which runs on the I3C peripheral, nor on FRDM-MCXN947's `Wire2`: its LPI2C3 never sees the bus as a target (its slave status stays 0 through a transfer addressed to it), though it works as a controller and every slave register matches `Wire`'s LPI2C2, which works. The cause wasn't found. `begin(address)` on either stops the sketch with a message saying so. Checking this also gave `Wire2` its first run on hardware as a controller, jumpered to `Wire`: writes, reads and a bus scan all work. Checked on both boards by `examples/Arduino_compatible_API/test_Wire_target_self` (the board as its own target, no wiring, also folded into `examples/release_check/01`) and `test_Wire_target_two_boards` (FRDM-MCXA153 and FRDM-MCXN947 wired together, each the other's target in turn; also `examples/release_check/24`). Two plain examples to wire to each other and watch, one board each: `examples/Arduino_compatible_API/Wire_controller_demo` and `Wire_target_demo`
- `SDA` and `SCL`, the bare pin names every official core has alongside `PIN_WIRE_SDA`/`PIN_WIRE_SCL` (which this core already had), as constants as in AVR's and UNO R4's `pins_arduino.h`. A library that calls `pinMode(SDA, INPUT)` failed to build without them; `FXLS89xx_Arduino`, for NXP's FXLS89xx accelerometers, is one
- `Wire.requestFrom(address, quantity, iaddress, isize, sendStop)`, AVR's five-argument form, which writes a register address and reads after a repeated start in one call. Unlike AVR, it returns 0 without reading if the target doesn't acknowledge the register address

  `Serial.end()` and `serialEvent1()` are checked by the same Serial test. The `Wire` additions and fixes below are checked by `examples/Arduino_compatible_API/test_Wire_Stream_requestFrom5`, against the on-board temperature sensor on `Wire1`. Both pass on both boards, and both are folded into `examples/release_check/11` and `01` respectively
- The tutorials (`TUTORIAL.md`, `TUTORIAL.ja.md`) cover this release's additions: two new sections, "Keeping data across resets: `EEPROM`" and "Two boards on one I2C bus: target mode"; the internal pull-ups and `setWireTimeout()` in the I2C section; `Serial1`'s frame formats and `serialEvent1()`; the AVR-era helpers; and, under Troubleshooting, what the red LED blinking SOS means and how to turn the `error: HardFault: ... PC 0x...` line into a source line. Their snippets compile on both boards
- `docs/porting_a_new_board.md` gains a section on the `EEPROM` library: the four things a new board needs (the linker script's `EEPROM_FLASH` region and its symbols, `boards.txt`'s `upload.maximum_size`, the chip branch in `EEPROM.cpp`, and the SDK's flash driver) and what to check on hardware

### Changed
- `BitOrder` is now a real enum, with `LSBFIRST`/`MSBFIRST` as its enumerators, as in ArduinoCore-API (UNO R4). They used to be `#define`s, and `BitOrder` a `uint8_t` typedef. Library code that overloads on it didn't build: Adafruit BusIO's `spi_modetest` example stopped with `call of overloaded 'Adafruit_SPIDevice(...)' is ambiguous`. `LSBFIRST`/`MSBFIRST` still convert to integers wherever a sketch passes them, but `#ifdef MSBFIRST` is now false, as on UNO R4

  This and the string functions above came out of compiling the examples of seven widely used libraries on both boards: ArduinoJson, LiquidCrystal, DHT sensor library, Adafruit NeoPixel, OneWire, Adafruit BusIO and Adafruit Unified Sensor, 47 in all. With both, every one builds on each board except eight: four NeoPixel examples for BLE boards, one Unified Sensor example that needs the ADXL343 driver, and three ArduinoJson examples that use the Ethernet library, which needs `Client.h`, a network base class this core doesn't have. Compile only for the libraries; the string functions, the `M_` constants and the `BitOrder` overload are checked on both boards by `examples/Arduino_compatible_API/test_avr_compat_helpers` and in `examples/release_check/01`, along with globals named `index`, `y0` and `y1`
- `Wire.begin()` turns on the internal pull-ups of `Wire`'s and `Wire2`'s pins, as AVR's `twi_init()` and UNO R4's `begin()` do, and `Wire.end()` turns them off again, as AVR's does. FRDM-MCXA153 has no pull-up resistors on D18/D19, so a bus with nothing else pulling it up floated: the first transfer after `begin()` found it busy (`132`), and so did a board writing to its own target right after `begin(address)`. Measured on hardware: on FRDM-MCXA153, `begin()` then a transfer at once gave `132` before and a NAK (`134`, nothing at that address) after; FRDM-MCXN947's D18/D19 read high either way. Next to external pull-ups the internal ones change nothing that matters, since the external ones set the rise time. The target-mode examples and tests set the pull-ups through the PORT registers themselves until now; they no longer need to. `Wire1` runs on the I3C peripheral and is left as it was
- `Wire.begin()` now has the standard overloads: `begin()` joins as the controller at 100kHz, and `begin(address)` asks to join as a target (slave), as on every official core. This core's `begin()` used to take the SCL frequency as its argument instead, so a sketch written for a target, calling `Wire.begin(0x10)`, built cleanly and ran as a 16Hz controller, failing somewhere far from the cause. `begin(address)` now does that (see target mode above), or, on a bus that can't be a target, stops the sketch with a message saying why. A value over 127 is no I2C address, so it is still taken as a frequency, and sketches written the old way (`Wire.begin(400000)`) keep working; that form is deprecated in favour of `begin()` then `setClock()`. Nothing in this repository or the NXP driver libraries used it. Checked on both boards by `examples/Arduino_compatible_API/test_Wire_begin_address`, which also checks that `Wire1.begin(address)` stops with its message
- `README.md`/`README.ja.md` no longer list I2C target mode and `setWireTimeout()` among the gaps, and mention the bundled `EEPROM`. The Japanese README still said a build reports 128KB of flash on FRDM-MCXA153; it says 112KB now, as the English one does
- `upload.bat` is stored with CRLF line endings, kept so by a new `.gitattributes`, and goes into the release zip that way. `cmd.exe` can miss a `goto` label in a batch file with bare LF endings, and the script has more of them now
- CI: the workflows no longer use actions that run on Node.js 20, which GitHub is retiring (`actions/checkout` v7, `actions/cache` v6). `arduino/setup-arduino-cli` has no newer release, so `arduino-cli` is installed straight from its GitHub release and checked against the release's checksum file. The regression check can be run by hand on another runner image (a `runner` input), used to try `ubuntu-26.04` before `ubuntu-latest` moves to it on 2026-10-19; it passes
- `CLAUDE.md` now holds only the rules and state in force; the per-version history it had grown moved to `docs/DEVELOPMENT_LOG.md`

### Fixed
- With `setWireTimeout()` in effect, a transfer started right after `begin()`, `setWireTimeout()` or `setClock()` failed as busy (`132`), and the same transfer a moment later went through. So `Wire.begin(); Wire.setWireTimeout(...);` followed at once by a sensor read, the usual AVR sequence, failed its first read. The timeout also turns on the LPI2C's bus-idle detection, and with it on, a controller that has just been switched on counts the bus as busy until it has seen both lines high for that period, up to ~0.34ms. Those calls now wait out that period before returning. Found while checking target mode against timeouts; `examples/Arduino_compatible_API/test_Wire_setWireTimeout` (and `release_check/14`) had missed it, since every transfer there came after a `Serial.flush()` long enough to cover the wait. It now also sends one at once after each call, and fails against the old code
- A `panic()` never showed its message. Every one of this core's hard stops (an unsupported pin for `Serial`, `analogRead()` or `analogWriteFrequency()`, and now `Wire.begin(address)`) calls `panic()`, which printed through `PRINTF`, but the core builds with the SDK debug console off, so `PRINTF` became `printf`, whose output the core discards. All anyone saw was the red LED blinking SOS. `panic()` now writes `error: <message>` straight to the USB serial port, where the Serial Monitor is, by polling the UART: it works before `setup()` (a panic during static initialization), without `Serial.begin()`, and from an interrupt handler. What the sketch printed just before is sent out first, and the message repeats on every round of the blink, so a Serial Monitor opened late still gets it. Checked on both boards, for a panic in `setup()`, one during static initialization, and one with `Serial` never begun. The 0.6.0 entry below saying `analogWriteFrequency()` "stops with a clear message" was true only of the LED until now
- A crash (HardFault) hung the board without a word: no message, not even the SOS blink. The handler, NXP's semihosting one, only looks for a semihosting `BKPT` and otherwise loops. It now goes through `panic()` as well, with what happened, where, and the fault registers, e.g. `error: HardFault: bad memory access to 0x2F000000 at PC 0x000013F0 (CFSR 0x00008200, HFSR 0x40000000)`. The PC is where it crashed, and `arm-none-eabi-addr2line` on the sketch's `.elf` turns it into a source line. The reason names the common cases: a bad memory access, a call through a null function pointer, a stack overflow, an undefined instruction, a breakpoint without a debugger. `in an interrupt` is added when the crash was in an interrupt handler. Checked on both boards with eight kinds of crash, including one in an interrupt handler and one during static initialization: `examples/Arduino_compatible_API/test_fault_report` makes each of them, and says what each should print. The same handler also read the instruction at the crash address before deciding, and a crash from jumping to a bad address would have faulted again right there and locked the core up; it now reads it only for a breakpoint. Under a debugger nothing changes: LinkServer stops at the HardFault as before, and the backtrace reaches the crashing line. This came out of the FRDM-MCXN947 `EEPROM` hang under Added, where all the serial port gave was an empty line
- A stack overflow ran through the heap and the global variables before anything failed, so it showed up as some unrelated misbehaviour, or not at all. The stack now has a hardware limit (`MSPLIM`) at the end of the heap, so it stops with `error: HardFault: stack overflow` when it reaches the heap. The stack can still use the free RAM between the two, as before
- The IDE's RAM report after a build left the heap out (8KB on FRDM-MCXA153, 16KB on FRDM-MCXN947), so the room it gave "for local variables" was that much more than the stack has. On FRDM-MCXA153 a small sketch was told 19668 bytes, of which 11476 are there before the stack reaches the heap. The heap now counts with the global variables, so the report gives the stack's real room. Checked on both boards: a local array 1KB under the reported figure runs, and one 64 bytes over stops with `stack overflow`
- `Wire.write()` never checked its 128-byte buffer. The 129th byte of a transaction went into whatever came after the buffer, starting with the count of bytes queued so far, and `requestFrom()` of more than 128 bytes stored what it read past it the same way. `write()` now returns 0 once the buffer is full and sets the write error, as on AVR, and `requestFrom()` cuts a longer request down to 128 bytes, as AVR cuts one down to its 32. `write()` also returned the total queued so far rather than the bytes it just queued, so `n += Wire.write(x)` counted wrong. It returns 1 now
- `Wire` kept outgoing and incoming bytes in one buffer, so a `beginTransmission()` before everything `requestFrom()` got had been read made `available()` and `read()` hand back the wrong bytes. They have separate buffers now
- `Serial.write(0)` failed to build (`call of overloaded 'write(int)' is ambiguous`): `0` converts to `uint8_t` and to `const char*` equally well. `Serial` and `Wire` now have the `write(int)`-style overloads AVR has, which send the low byte
- Uploading failed whenever more than one board was plugged in, even with a port selected: the upload scripts never passed the port on, so LinkServer saw several probes and stopped with `Multiple probes detected`. The selected port's USB serial number is the probe's own serial number as LinkServer lists it, so `platform.txt` now hands it to `upload.sh`/`upload.bat`, which pass it on as `--probe` when the port is an NXP probe (VID `0x1FC9`). With no port selected, or a port that isn't an NXP probe, the scripts behave as before. When the upload fails that way, they now also say to select the board's port, since LinkServer's own message asks for a `--probe` option an IDE user can't pass. LinkServer refuses to flash at all for a serial number it doesn't list, so the scripts first check that it lists the port's: if not (a port reporting its serial number in another form), they upload without `--probe`, as before, which works with one board attached, and say so. A probe in use by a debug session is still listed, so this never sends an upload to the other board. On Windows and Linux the port reports the serial number in the same form LinkServer lists it, checked with one board attached. Checked on macOS with FRDM-MCXA153 and FRDM-MCXN947 both attached, uploading to each in turn from Arduino IDE 2 and with `arduino-cli upload -p`. Uploading with two boards attached, to each in turn, also checked on Windows and Linux through the 0.7.0-rc1 staging build.
- Debugging had the same problem with more than one board plugged in: `gdb-bridge` started LinkServer's gdbserver without a probe, so it refused to start. The port can't be used here the way uploads use it, because Arduino IDE 2 doesn't pass the selected port when it asks for the debug configuration. `gdb-bridge` now runs `LinkServer probes`, which lists the chip each probe is wired to, and picks the one on the board's own chip (`MCXA153` or `MCXN947`). That tells an FRDM-MCXA153 from an FRDM-MCXN947, not two boards of the same kind. For two of the same kind it now stops with a message saying so, instead of LinkServer's advice to pass `--probe`, which no IDE user can do. Checked on macOS with both boards attached, on both launch paths: `arduino-cli debug` and the way the IDE's cortex-debug starts it. The table parsing and each outcome are covered by a new `go test` in `tools/gdb-bridge/src/`. All five `gdb-bridge` binaries are rebuilt. Also checked with the Debug button in Arduino IDE 2 on macOS, on each board with both attached. Also checked on Windows and Linux the same way, through the 0.7.0-rc1 staging build
- `Serial.print(double)` (any `Print`) and `String(double)` cut digits off instead of rounding, so `Serial.print(1.999)` printed `1.99` where other Arduino cores print `2.00`, and a sensor reading of 21.996 showed as `21.99`. Both round now. `print()` also matches other cores in the edge cases: no trailing `.` when asked for 0 decimals (it printed `2.` for `print(1.999, 0)`), `nan`/`inf`, and `ovf` past 32 bits. Before, anything past `long` came out as garbage (`5e9` and `INFINITY` printed `2147483647.//`), and `NAN` printed `0.00`. `String(double)` is built on `%f`, as theirs is on `dtostrf()`, so it prints large values in full (it gave `2147483647./` for `1e10`), but without the leading space their `String(5.0, 0)` gets. The old code's comment said newlib-nano's `printf` could not do `%f`, but `platform.txt` links it with `-u _printf_float`. Checked on both boards by `examples/Arduino_compatible_API/test_print_float_rounding`, which fails against the old code
- `NUM_ANALOG_INPUTS` was `6` on FRDM-MCXA153, where only `A0`-`A3` have an ADC channel; `analogRead(A4)` or `A5` stops the sketch with an error. A library that reads `NUM_ANALOG_INPUTS` pins from `A0` stopped there. It is `4` now, as on FRDM-MCXN947 (whose four are `A2`-`A5`), and the source comment that said all six were wired to the ADC is corrected
- `Wire.available()` after a failed `requestFrom()` (a NAK, for instance) reported the full requested length, so a sketch that checked `available()` rather than `requestFrom()`'s return value went on to `read()` whatever the buffer held from before. It now reports 0, as on AVR

## [0.6.0] - 2026-09-12

### Added
- `docs/porting_a_new_board.md` — what it actually takes to add another FRDM-MCX board, written from the FRDM-MCXN947 port. Covers the variant tree and `boards.txt`, the twenty shared files under `cores/arduino/` that grow a branch per board, and the traps that each cost real debugging time the first time round (ALT mux values that position-counting gets wrong, pins that only reach a test point, peripheral clocks set in two places or neither)
- CI now runs static checks for the release-prep mistakes this project has repeatedly made by hand: `platform.txt`'s version fields drifting apart or away from `Doxyfile`, a stray `*/` closing a block comment early, `mcxPinState`'s pin-name table falling out of step with `arduino_io.h`, an unconfirmed CHANGELOG heading, and a missing `package_nxp_mcx_index.json` entry. The `mcxPinState` check covers a gap the library's own `static_assert` cannot reach — it compares the two tables entry by entry, so a reordering (same length, wrong labels) is caught rather than left to a manual diff
- [`mcxRCServo`](https://github.com/teddokano/mcxRCServo) is now bundled as `libraries/mcxRCServo/`, alongside `mcxPinState` — hobby RC servos (`SG90` positional, `FS90R` continuous, with their datasheet pulse timing built in) driven from the `PWM0`-`PWM5` pins, available to sketches straight after installing this core. Like `mcxPinState`, its own repo stays the development home and the bundled copy is a release-time snapshot. Bundling also puts its examples into CI's compile sweep, which matters more than it sounds: the library drives servos through `analogWriteFrequency()` and `analogWrite()`, exactly the pair changed below
- `examples/release_check/01`'s new "peripheral source clocks" section: reads back every default peripheral's actual clock (`CLOCK_Get*Freq()`) on both boards and asserts it against the values this cycle's clock audit worked out by reading `mcu.cpp`/`clock_config.c`/driver source. This closes the gap that let the 0.4.1-era `SPI`/`SPI1` clock bugs (requested 24MHz, delivered ~31kHz) go unnoticed for a full release cycle — a wrong source clock now fails a no-wiring check instead of only showing up on a logic analyzer someone happens to be watching
- `examples/release_check/13`'s pulse-width check for the bundled `mcxRCServo` library: jumpers `PWM0` to `D8` and measures its own output with `pulseIn()` against SG90's datasheet pulse widths (0.5/1.45/2.4ms). No other check here exercises `analogWriteResolution(16)` on a real FlexPWM pin at duty this low (2.5%-12%) — a scaling bug in that path would otherwise compile clean, panic nowhere, and just leave a servo at the wrong angle
- Two more CI hygiene checks, alongside the five already added: `doxygen-freshness` (release-only — compares the commit that last touched `docs/api/` against commits since then touching Doxygen's `INPUT` directories, so a source change that never got a `doxygen Doxyfile` re-run before release is caught instead of shipping stale generated docs, as happened twice already in 0.4.0 and 0.4.1) and `platform-paths` (every push — every file `boards.txt`/`platform.txt` names by path, e.g. `gdb-bridge`'s per-OS binaries or the linker scripts, must both exist and be tracked by git; a file that's present locally but gitignored would silently vanish from the release zip while every local check kept passing, which nearly happened when a global `~/.config/git/ignore` rule swallowed a new `gdb-bridge` `.exe`)
- `mcxpinstate-verified` CI hygiene check (release-only): `mcxPinState`'s `PinState.cpp` carries a `MCXPINSTATE_VERIFIED_AGAINST` constant that must be bumped by hand each time its pin tables are re-checked against `arduino_io.h`; this check fails release if that constant doesn't match `platform.txt`'s version, since nothing else enforced it and the underlying `#warning` alone stays easy to miss in a normal build

### Changed
- `gdb-bridge` no longer needs a binary or a launcher script per board. The LinkServer device string now lives in the OpenOCD config file that `boards.txt` names per board (`tools/gdb-bridge/<board>.cfg`), which both launch paths already hand to the bridge — Arduino IDE 2's cortex-debug as `-f`, `arduino-cli debug` as `--file`. So one `launch.sh` and one binary per OS/arch now serve every board, replacing the two per-board Windows executables (~2.9MB each) and the two per-board launcher scripts. Adding a board is now a new `.cfg` plus two `boards.txt` lines, with nothing to cross-compile. Verified end-to-end on real hardware, both boards, all three platforms (macOS, Windows, Linux)

- `analogWrite()` on a pin FlexPWM cannot reach used to `panic()` inside `PwmOut`'s constructor, killing the sketch with an SOS blink. Neither board routes FlexPWM to any of `D0`-`D13` (N947: none at all; A153: only `D3`/`D7`, on channels `PWM5`/`PWM4` already own), so every classic-Arduino `analogWrite(9, ...)` did this. It now falls back to `digitalWrite()` — LOW below the midpoint of the current `analogWriteResolution()`, HIGH at or above — which is what AVR's own core does for a pin with no timer (UNO R4's core silently does nothing; either beats a dead sketch). `analogWriteFrequency()` keeps failing loudly there — a GPIO has no period to set, and unlike `analogWrite()` it is this core's own extension, so no ported sketch reaches it by accident. That distinction matters to the [`mcxRCServo`](https://github.com/teddokano/mcxRCServo) library, which drives servos through both calls: on a wrong pin it now still stops with a clear message instead of leaving a servo silently unable to move

### Fixed
- `i2c.cpp`'s `LPI2C_MASTER_CLOCK_FREQUENCY` hardcoded FlexComm2's clock frequency for every LPI2C instance's baud-rate calculation, so FRDM-MCXN947's `Wire2` (FlexComm3) computed its baud rate off the wrong number. No observable effect yet — both FlexComm2 and FlexComm3 currently run at the same 12MHz — but it was one clock reassignment away from breaking silently the same way `SPI`/`SPI1` did in 0.4.1 (their FlexComm instances moved from 12MHz to 48MHz and nothing was watching). Replaced with a per-instance lookup that `panic()`s on an instance it doesn't recognize instead of returning another peripheral's plausible-looking number
- `examples/release_check/01`'s new clock-source assertions (added this cycle, see Added above) immediately found two of their own expected values wrong on real hardware, both from auditing `mcu.cpp`/`clock_config.c` without checking whether the peripheral's own driver attaches its clock independently: FRDM-MCXN947's `Serial1` (FlexComm5) measured 12MHz against an expected "missing attach"; FRDM-MCXA153's `Serial1` (LPUART2) measured 12MHz against an expected 96MHz. Both are `Serial.cpp`'s own `s_pinMap[]` attaching the UART's clock at construction time (`kFRO12M_to_FLEXCOMM5`/`kFRO12M_to_LPUART2`), which `clock_config.c` never touches on either board — the checks' expected values were corrected to match, and the general lesson (a missing attach in `mcu.cpp`/`clock_config.c` may just mean the peripheral's own driver attaches it lazily elsewhere) is now in `docs/porting_a_new_board.md`
- Every step in an Arduino IDE 2 debug session printed `warning: (Internal error: pc 0x318 in read in CU, but not in symtab.)` to the Debug Console on every stop — harmless (backtraces still resolved correctly past `main()`) but noisy throughout a session. Cause: `--gc-sections` discards `ResetISR`'s original code, and DWARF 4's flat absolute-address range lists leave a stale `[0x0, ...)` hole that happens to cover address `0x318`; gdb's own consistency check flags the mismatch every time cortex-debug's backtrace needs to resolve that address. Switched `compiler.opt_flags` from `-gdwarf-4` (an unexplained holdover from the original MCUXpresso project's defaults) to `-gdwarf-5` (GCC 14's own default), whose base-address+offset range encoding doesn't produce the same false hole. Verified on real hardware, macOS and Windows
- `SPI::cs_manual_control(false)` muxed the CS pin to a hard-coded ALT2 when handing it to the LPSPI hardware chip-select. ALT2 is right only for the Arduino-header pin set; FRDM-MCXN947's MikroBus SPI is FlexComm6, which reaches P3_23 on ALT3, so that pin set would have handed CS to whatever else sits on ALT3. The constructor now records the ALT it actually used and `cs_manual_control()` restores that one. No behaviour changes today: the constructor is the only caller and always passes `true` (plain GPIO, ALT0), so the hard-coded value was never reached — found by finishing the ALT sweep below rather than by anything failing
- FRDM-MCXA153's `I2C` constructor programmed the same ALT mux value for all four supported pin pairs. Two of them were wrong: `I3C_SDA`/`I3C_SCL` (P0_16/P0_17) and `MB_SDA`/`MB_SCL` (P3_28/P3_27) carry LPI2C0 on ALT2, not ALT3 — ALT3 on the first pair is `LPSPI0_PCS2`/`PCS3`, and on the second nothing is assigned to ALT3 at all. The chain of pin comparisons was only ever a whitelist — every branch empty, panicking on anything unlisted — with the ALT supplied separately as a single `constexpr`. That shape came from r01lib's first commit and applied to every board back then; the per-pair form arrived later, with the boards whose several LPI2C instances forced a value into each branch. A153 has one LPI2C, so nothing ever forced those branches open, and the question of whether one ALT suited all four pairs was never asked. Only the D18/D19 pair is reached through `Wire`, and that one was right, so nothing surfaced it. Found by auditing every ALT value in the codebase against Zephyr's pinctrl headers rather than waiting for a report — FRDM-MCXN947's 26 pins, FRDM-MCXC444's and FRDM-MCXA156's I2C pins all checked out correct

## [0.5.0] - 2026-08-28

### Added
- [`mcxPinState`](https://github.com/teddokano/mcxPinState) is now bundled with this package as `libraries/mcxPinState/`, so it's available to sketches immediately after installing this core — no separate library install needed. Its own GitHub repo remains the primary development location; the bundled copy is a release-time-synced snapshot. Zero-cost unless a sketch actually constructs a `PinState` object
- `examples/release_check/04_mcxpinstate_audit` — a copy of `mcxPinState`'s own `CombinedPeripheralsAudit` example, so the bundled library above has a place in the pre-release hardware sweep too. Edit the original under `libraries/mcxPinState/examples/`, not this copy
- `test_Wire_frequency_accuracy_N947`, `test_Wire1_frequency_accuracy_N947` and `test_Wire2_frequency_accuracy_N947` — regression tests for the I2C clock fixes below. No logic analyzer and no external device needed: each times a run of probe transfers at several `setClock()` rates and checks they scale as asked. They bound the time of a *single* transfer as well as the total, which is what the first version of these missed — one pathological 122ms stall disappears into the sum of 500 otherwise-fast transfers

### Fixed
- `Wire` and `Wire2` (both boards) left the bus un-terminated after an address-phase NAK — the STOP for one transaction only appeared once the next one started. Writing to an address nothing answers on, the NAK is not visible yet at either of the earlier checks, so it surfaces inside `LPI2C_MasterStop()`, whose own error check consumes it and returns before the stop command is ever written. Measured on hardware: 1500 of 1500 probe transfers. Affects any code that probes for devices, an I2C bus scan most obviously
- `Wire` and `Wire2` (both boards) could hang, or run a truncated transaction, when `setClock()` raised the clock after a slower setting had been used — for example the common `setClock(100000)` … `setClock(400000)` sequence. The SDK's baud-rate routine only ever raises the SDA glitch filter, never lowers it, so the value left by the slower rate stayed in place and was far too large for the faster one: on a logic analyzer the address phase was cut short after three SCL pulses and restarted, and before the STOP fix above it hung outright. Now the filter fields are cleared before each rate change, so every `setClock()` is computed from a clean slate
- `Wire1.setClock()` (FRDM-MCXN947) produced unrelated rates instead of the requested one — 100kHz came out at ~2.5MHz and 10kHz at ~1.25MHz, while 400kHz happened to be correct. In I2C mode the rate is reached through a 3-bit divider off the I3C open-drain rate, which `setClock()` left at its I3C value, putting everything below it out of reach; asking for less silently truncated into that divider. The open-drain rate now follows the requested I2C rate, and rates outside the reachable range are clamped rather than turned into something unrelated. Measured after the fix: 400kHz → 357kHz, 100kHz → 104kHz, floor ~56kHz. One pre-existing limitation on this bus is unchanged and now documented in the source: an address-phase NAK emits no STOP, and a read's termination carries a repeated START. Neither is reached by the on-board sensor, which ACKs and terminates cleanly

### Changed
- `test_combined_peripherals` (and its `release_check/21` mirror) now also exercises `SPI1` on FRDM-MCXN947 (previously A153-only) and adds a `Wire2` bus probe on FRDM-MCXN947 in place of `Serial1` (which N947 can't run alongside `Wire1`/I3C — see `variants/frdm_mcxn947/README.md`), closing a gap the sketch's own comment had flagged since v0.4.0
- `examples/release_check/` renumbered so the number says what a check needs rather than just its position in an ad-hoc sequence: `0n` = nothing at all, `1n` = jumper wires only, `2n` = an external library, module, or board. See `examples/release_check/README.md` for the full table (and docs/DEVELOPMENT_LOG.md for the old→new mapping, since this shuffles what several past hardware-verification notes point at)

## [0.4.1] - 2026-08-23

### Fixed
- `SPI.beginTransaction()` could silently fail to change the actual SPI clock. `SPI::frequency()` disabled the LPSPI module and immediately called the SDK's `LPSPI_MasterSetBaudRate()`, but that function's own guard reads the module's enable bit back before the disable is observable across the LPSPI's clock domain, so it saw the module as still enabled and returned without programming the clock divider — confirmed directly: reading the enable bit right after clearing it returns set, the very next read returns clear. A second, compounding defect made this far worse in practice: the divider variable being written back was left uninitialized, and the SDK call's success/failure was never checked, so whenever the guard silently failed, an indeterminate stack value got written as the actual clock divider — different (and wrong) on every build, which made the bug look like it came and went with unrelated code changes. Fixed by seeding the divider from the currently-programmed value instead of leaving it uninitialized, waiting (bounded) for the disable to actually take effect before calling into the SDK, and only writing the divider back if that call reports success. Found and hardware-verified (both boards) via a real application hitting it hard — an SD card library sharing one SPI bus with a display, switching between two different clock speeds every frame ([Issue #4](https://github.com/teddokano/mcx-arduino-core/issues/4))

## [0.4.0] - 2026-08-22

### Added
- Arduino IDE 2 debugger support (both boards): breakpoints, stepping, and variable/register inspection now work from the IDE's built-in debug UI. Under the hood this uses NXP LinkServer's own gdbserver — not OpenOCD, which has no MCX chip support — via a small relay (`tools/gdb-bridge`) that presents itself as `openocd` (the only debug server backend `arduino-cli`/the IDE's bundled cortex-debug extension know how to drive) but actually launches and bridges to LinkServer. Verified on real hardware, both through the IDE's own "Start Debugging" flow and directly via `arduino-cli debug`, on both FRDM-MCXA153 and FRDM-MCXN947
- Generated Doxygen HTML class reference at [`docs/api/`](docs/api/index.html), covering the r01lib driver core and the Arduino-compatible API layer (`Doxyfile` at the repo root, configured to match [r01lib](https://github.com/teddokano/r01lib)'s own)
- CMSIS-SVD peripheral register descriptors for both boards (`variants/<board>/svd/`, from the NXP MCUXpresso SDK), wired up via `debug.svd_file` — Arduino IDE 2's debugger "Cortex Peripherals" panel can now show live peripheral register values by name instead of raw addresses
- `MCX_ARDUINO_CORE_VERSION_MAJOR`/`_MINOR`/`_PATCH`, `MCX_ARDUINO_CORE_VERSION` (packed integer), `MCX_ARDUINO_CORE_VERSION_VAL()`, and `MCX_ARDUINO_CORE_VERSION_STR` — this package's own release version, for `#if`-gating a sketch or library on a minimum core version at compile time (`mcx_arduino_core_version.h`, sourced from `platform.txt`)
- Standard cross-core pin/board macros that were previously missing here: `NUM_DIGITAL_PINS`, `NUM_ANALOG_INPUTS`, `digitalPinHasPWM(pin)`, `PIN_WIRE_SDA`/`PIN_WIRE_SCL`/`PIN_SPI_SS`/`PIN_SPI_MOSI`/`PIN_SPI_MISO`/`PIN_SPI_SCK`, `SERIAL_PORT_MONITOR`/`SERIAL_PORT_HARDWARE`/`SERIAL_PORT_HARDWARE_OPEN` (same convention as ArduinoCore-avr's `pins_arduino.h`/ArduinoCore-samd's `variant.h`)
- `FRDM_MCXA153`/`FRDM_MCXN947` board-identification macros (`boards.txt` `build.board_defines`), alongside the existing `ARDUINO_FRDM_MCXA153`/`ARDUINO_FRDM_MCXN947`
- `analogWriteFrequency(pin, hz)` — a non-standard, Teensy-style extension to change a PWM pin's period (the standard Arduino API has no such call; official cores leave this to timer-specific code). Hardware-verified with a logic analyzer on both boards
- [`examples/release_check/`](examples/release_check) — consolidated pre-release check sketches grouped by wiring configuration, covering nearly the full Arduino-compatible API surface in a handful of flashes instead of one sketch per feature. Groups `01`-`06` need no or minimal jumpers; `09`/`0A`/`0B`/`0C` need an external library, sensor, or a second board and are numbered separately. All groups hardware-verified on both boards
- [`mcxPinState`](https://github.com/teddokano/mcxPinState) — a companion library (separate repo) that lists which pins are currently claimed by which peripheral instance and flags conflicting or unexpectedly-configured PORT muxes, for debugging pin-ownership bugs. This core exposes the hooks it needs (`pin_registry_note()`/`forget()`/`read_pcr()`/`pin_name()`, all weak defaults defined in `cores/arduino/` and overridden only if a sketch actually links `mcxPinState`, so sketches that don't use it pay nothing)
- Advanced guides under [`docs/`](docs/), past the standard Arduino API: [`advanced_sdk_tuning.md`](docs/advanced/advanced_sdk_tuning.md) (calling the MCUXpresso SDK directly for raw GPIO speed), [`advanced_r01lib_i3c.md`](docs/advanced/advanced_r01lib_i3c.md) (native I3C via r01lib, for functionality `Wire`-shaped APIs can't expose), [`mcxpinstate_guide.md`](docs/advanced/mcxpinstate_guide.md)
- [`README.ja.md`](README.ja.md) — Japanese translation of the top-level README

### Changed
- Full source distribution: the prebuilt r01lib/arduino_layer `.a` libraries are gone, replaced by plain source under `cores/arduino/` (shared) and `variants/<board>/src/` (board-specific), built the same way as other Arduino cores (AVR, SAMD, renesas_uno, ...). Arduino IDE's "Go to Definition" now works — jumping into `pinMode()`, `Serial`, or any other core function lands in the actual implementing `.cpp`, not just its header declaration
- `cores/arduino/` is now split into three subdirectories by origin — `sdk/` (NXP MCX SDK driver files), `r01lib/` (the hardware driver core), `arduino_api/` (the Arduino-compatible API layer) — instead of one flat pile of 84 files
- `MCUXpresso_project/` removed — it only ever existed to build the now-gone prebuilt library
- Added Doxygen documentation throughout `cores/arduino/`'s r01lib and Arduino-compatible-API source, and fixed several inaccuracies found in existing r01lib doc comments along the way (mismatched parameter names, read buffers documented as write buffers, missing parameters, one doc that had been copy-pasted from an unrelated method)
- Per-board `_A153`/`_N947` example sketch pairs that were otherwise identical are now single sketches using `#if defined(FRDM_MCXA153)` / `#elif defined(FRDM_MCXN947)`, instead of two near-duplicate files
- FRDM-MCXN947's `analogWrite()` pin macros renamed back from `PWM_0`-`PWM_5` to plain `PWM0`-`PWM5`, matching FRDM-MCXA153 — the original underscored names existed only to dodge a name collision with the MCUXpresso SDK's own `PWM0`/`PWM1` peripheral-instance macros; that's now resolved with a scoped `#undef` instead

### Fixed
- FRDM-MCXA153: `SPI1` (MikroBus SPI, `LPSPI0`) could hang forever on `transfer()`/`transfer16()`. `LPSPI0`'s clock was never attached in this build's `init_mcu()` — a fix from the earlier prebuilt-library era that was dropped during the source-reconciliation work for this release. Found via on-hardware bisection, fixed, and re-verified on real hardware
- `Wire.h` reused `Arduino.h`'s own include guard, so `#include <Wire.h>` on its own (without `<Arduino.h>` already included in the same translation unit — a common pattern in third-party I2C libraries) failed to compile. Given its own guard and turned into a proper thin wrapper, matching the existing `SPI.h`/`arduino_spi.h` pattern; `arduino_i2c.h`/`arduino_spi.h` were also made self-contained (missing standard-library includes) so both now work when included standalone
- Native I3C traffic (a sketch's own `I3C`/`Wire1` object) on FRDM-MCXN947 could NAK every transaction and never bring up SDA/SCL, if the sketch also happened to declare anything that pulled in the global `Serial1` object -- `Serial`'s constructor unconditionally muxed its TX/RX pins immediately, and the global `Serial1` (on N947, the exact same physical pins as `Wire1`'s I3C1) is always constructed at static-init time regardless of whether `begin()` is ever called. Since static initialization order across translation units is unspecified by C++, `Serial1` could construct after the sketch's own I3C object and steal its pins. Fixed by deferring the pin mux from `Serial`'s constructor to `Serial::begin()`
- `Wire1.end()` could crash (BusFault) on FRDM-MCXN947 -- the `_no_hw`-guarded destructor path (added for this exact I3C-as-I2C case on A153 previously) was missing from N947's copy of `i2c.cpp`
- `INPUT_PULLDOWN` didn't actually enable the pin's pull-down resistor -- `PORT_SetPinPullUpDown()`'s `enable`/`logic` parameters were mapped to the PCR's PE/PS fields backwards. `INPUT_PULLUP` happened to still work, since its `enable`/`logic` combination was symmetric and masked the bug; the existing hardware test for this (from v0.2.1) also didn't catch it, since it only checked that a floating, unconnected pin read LOW -- which it does anyway, pull or no pull. Both the driver and that test have been fixed, and the test now actively drives the pin the opposite way and checks the pull pulls it back
- `SPI.transfer(buffer, count)` could overflow its internal 128-byte stack buffer for transfers larger than 128 bytes; now splits into 128-byte chunks internally, invisible to the caller
- `Wire.requestFrom(address, count, stop)`'s `stop` parameter was silently ignored at two separate levels: `TwoWire::requestFrom()` never passed it down to `I2C::read()`, and (once that was fixed) `I2C::read_core()` itself unconditionally issued a STOP condition no matter what was passed, unlike the already-correct `write_core()`
- `I2C::scan(start, last)`'s `start` parameter was ignored (always scanned from address 0), and the 2-argument overload's display loop had an off-by-one that silently dropped the requested `last` address from the printed table
- Both boards: the default `SPI` instance (and on FRDM-MCXN947, also `SPI1`/MikroBus) ran at roughly half the requested clock or less -- their Flexcomm instances were left attached to the 12MHz FRO clock instead of the 48MHz FRO_HF_DIV clock (FRDM-MCXA153 already used the faster one). Found via a third-party display+SPI library rendering dramatically slower on N947 than on A153 with identical code
- `delayMicroseconds()`/`delay()` were systematically about 26-28% slower than requested -- the MCUXpresso SDK's precise DWT-cycle-counter delay path is gated behind `SDK_DELAY_USE_DWT`, which this platform never defined, so every call fell back to a coarse, inaccurate software loop instead
- `BusIn`/`BusOut::config()` used `static_assert(true, ...)` as a stand-in for a runtime pin-count check, which never fires; replaced with this codebase's usual `panic()` pattern for invalid configuration caught at runtime
- Several long-lived internal example sketches (`test_Analog_read_write`, `test_analog_resolution_and_misc`, and by extension the now-merged `test_digitalWrite_analog_pins`) crashed (`panic()`) on FRDM-MCXN947 because they read `analogRead(A0)`, a channel that's unwired on N947 (N947 supports A2-A5, not A0-A3 like A153); switched to a channel valid on both boards
- `test_PROGMEM_F_ARDUINO_macros` always reported its board-identification check as failed on FRDM-MCXN947 -- it only tested for `ARDUINO_FRDM_MCXA153`

## [0.3.2] - 2026-08-20

### Added
- `analogWriteFrequency(pin, hz)` (both boards): sets a PWM pin's frequency, independent of `analogWriteResolution()`'s bit depth. Non-standard extension, not part of the official Arduino API — modeled on Teensy's function of the same name. Duty is preserved as an absolute pulse width across a frequency change, not as a ratio, so call this before `analogWrite()` to set duty at the new rate. `PWM0`-`PWM5` pair up two-to-a-FlexPWM-submodule and share the period register within each pair (`PWM0`/`PWM1`, `PWM2`/`PWM3`, `PWM4`/`PWM5`) — changing one pin's frequency changes its paired pin's frequency too. Verified on real hardware (logic analyzer) on both boards
- `FRDM_MCXA153`/`FRDM_MCXN947` preprocessor defines (both boards): board-identifier macros sketches can branch on directly, alongside the existing chip-part-number macros (`CPU_MCXA153VLH`, `CPU_MCXN947VDF`)

### Fixed
- `examples/Arduino_incompatible_API/r01lib_I3C`: constructing `I3C` with `I3C_SDA`/`I3C_SCL` under `<Arduino.h>` panicked (SOS blink) — those names get renumbered by `arduino_io.h` once Arduino.h is included, so they no longer match the raw r01lib pin values `I3C`'s constructor validates against internally. Fixed by using the raw physical pin names instead, and extended to build on both boards

## [0.3.1] - 2026-08-19

### Added
- `examples/Arduino_compatible_API/test_GPIO_toggle_speed_SDK_API`: an example of calling the MCUXpresso SDK's GPIO driver (`GPIO_PortSet`/`GPIO_PortClear`) directly from a sketch, bypassing `digitalWrite()`'s overhead. Measured on real hardware: 34.23x faster on FRDM-MCXA153 (784.7ns vs. 22.9ns per toggle), 33.32x on FRDM-MCXN947 (488.8ns vs. 14.67ns) — both boards' speed difference between the two paths tracks their clock ratio almost exactly, as expected
- `examples/Arduino_compatible_API/test_Wire1_onboard_sensor_raw`: reads the on-board P3T1755 temperature sensor via `Wire1` using plain register access (`beginTransmission`/`write`/`endTransmission`/`requestFrom`/`read`), no external driver library required

### Changed
- TUTORIAL.md/.ja.md's I2C/`Wire1` section now uses the library-free register-access example above instead of the external `P3T1755` library, so the section is runnable without any extra installs (the library-based example is kept and cross-referenced as an alternative)

### Fixed
- Building a sketch that uses the official `SD` library no longer prints `-Waddress-of-packed-member` warnings (harmless — the warning is about `SD`'s own packed-struct code, not anything in this core — but distracting). Suppressed via `-Wno-address-of-packed-member` in `platform.txt`

## [0.3.0] - 2026-08-16

### Added
- FRDM-MCXN947 board support (`nxp:mcx:frdm_mcxn947`). Supported: GPIO, interrupts, `Serial` (USB), `Wire`/`Wire1` (I2C/I3C), `SPI`, `String`, `analogRead`, `analogWrite`, `tone`/`noTone`, and the UNO-compatible macro set — the same feature set as FRDM-MCXA153. `analogRead` covers A2-A5 only (A0/A1 aren't wired on this board)
- FRDM-MCXN947: independent SPI/I2C/UART instances on the MikroBus header — `SPI1` (`MB_MOSI`/`MB_MISO`/`MB_SCK`/`MB_CS`), `Wire2` (`MB_SDA`/`MB_SCL`), and `Serial1` (`MB_TX`/`MB_RX`) — each on its own peripheral, so all can be used alongside `SPI`/`Wire`/`Serial` in the same sketch. `Serial1` is on the MikroBus header rather than D0/D1: those pins share their only UART-capable peripheral (FlexComm2) with `Wire`, so the two can't coexist there, but MikroBus's `MB_TX`/`MB_RX` have a free FlexComm of their own
- FRDM-MCXA153: independent SPI instance on the MikroBus header — `SPI1` (`MB_MOSI`/`MB_MISO`/`MB_SCK`/`MB_CS`, own peripheral `LPSPI0`, vs. `SPI`'s `LPSPI1`), plus confirmed plain GPIO on all 12 MikroBus pins. Unlike N947, this chip has only one physical I2C peripheral and its existing `Serial1` (D0/D1) already shares its only UART route with the MikroBus pins, so an independent `Wire2`/second `Serial1` isn't possible here — MikroBus I2C/UART can only be alternate, mutually-exclusive pin routings for `Wire`/`Serial1`
- Bare `MOSI`/`MISO`/`SCK` pin macros (both boards), aliased to each board's default SPI pins — standard on every other Arduino core and required by third-party libraries (e.g. the official `SD` library) that reference them directly (fixes [#1](https://github.com/teddokano/mcx-arduino-core/issues/1))
- `Print::setWriteError`/`getWriteError`/`clearWriteError` (both boards), matching ArduinoCore-API's placement/signatures — needed by third-party libraries that derive from `Print` and track write failures this way (e.g. the official `SD` library's `SdFile`/`File`) (fixes [#3](https://github.com/teddokano/mcx-arduino-core/issues/3))
- Per-board `F_CPU`, FPU flags, and upload target are now configurable in `boards.txt` rather than hardcoded, as part of adding the second board

### Changed
- Board display names in the Boards Manager/IDE picker changed from "FRDM-MCXA153 (NXP Cortex-M33)" / "FRDM-MCXN947 (NXP Cortex-M33)" to "... (mcx-arduino-core)", so this core is distinguishable from other packages offering the same boards (e.g. Zephyr's)

### Fixed
- `upload.sh`/`upload.bat` always flashed using the FRDM-MCXA153 LinkServer target regardless of which board was selected — harmless before there was only one board, but would have silently flashed the wrong device once a second board existed
- Both boards: `pinMode()` never touched a pin's PORT mux, only its GPIO direction/data registers — harmless for pins that boot up already muxed to GPIO (true almost everywhere), but N947's `MB_RX`/`MB_TX` boot pre-muxed to the on-board I3C sensor, so `digitalWrite` on them was silently a no-op. `pinMode()` now explicitly reclaims ALT0 (GPIO) on every call
- FRDM-MCXA153: the newly-added `SPI1`'s peripheral (`LPSPI0`) had no clock attached in `init_mcu()` — `SPI`'s `LPSPI1` clock setup was there from the start, but `LPSPI0` had simply never been used by anything before now, so nothing had ever wired it up. CS toggled correctly (plain GPIO) but MOSI/MISO/SCK carried no signal at all
- Both boards: the `SPI` class muxed its `cs` constructor pin onto the LPSPI peripheral's hardware PCS function, so any sketch managing its own CS pin via `pinMode()`/`digitalWrite()` (the standard Arduino pattern, used by every real SPI device library) got silently overridden the moment `SPI.begin()` ran. Worse, on a bus shared by multiple devices with separate CS pins (e.g. an LCD + an SD card), *every* `SPI.transfer()` call for *any* device auto-pulsed the first device's hardware-PCS pin, regardless of which device the transfer was actually for — corrupting whichever device thought it was deselected. Found via a real display-corruption report (garbled/glitched LCD output while reading from an SD card on the same bus). CS is now always left as plain GPIO, fully sketch-controlled
- `SPI::frequency()`/`mode()`/`bit_order()` did a full `LPSPI_Deinit()`+`LPSPI_MasterInit()` (peripheral clock off/on, every register rebuilt from scratch) on every settings change, instead of reconfiguring just the affected registers in place — costly for a sketch alternating two `SPISettings` on one bus every loop iteration (fixes [#2](https://github.com/teddokano/mcx-arduino-core/issues/2))
- `SPI.transfer(uint8_t)` (scalar single-byte transfer) routed through the same generic blocking-transfer path as bulk transfers, paying its full disable/flush-FIFO/clear-status-flags/re-enable overhead (~40us measured) for a single byte — dominant cost for callers that move data one byte at a time in a loop, as the standard Arduino `SD` library does for every byte it reads/writes. Added a fast dedicated path that skips the unneeded per-call reset
- FRDM-MCXN947: `analogWrite`'s pins are now named `PWM0`-`PWM5`, matching FRDM-MCXA153, instead of `PWM_0`-`PWM_5` — `io.h` now reclaims the two colliding SDK macro names (`PWM0`/`PWM1`, the chip's own FlexPWM peripheral instance pointers) via `#undef` before redefining them as pin numbers, the same technique already used elsewhere in this codebase for an identical collision. Sketches written against `PWM0`-`PWM5` now compile unmodified on both boards

## [0.2.2] - 2026-08-13

### Fixed
- Build failure on Linux (and any case-sensitive filesystem): the core's actual header file was named `arduino.h`, but every sketch gets `#include <Arduino.h>` auto-prepended by the Arduino IDE/arduino-cli. This only ever worked by accident on macOS/Windows, whose default filesystems don't distinguish case — present since 0.1.0, only caught now with the first real Linux build attempt. Renamed to `Arduino.h`. A second instance of the same bug was found and fixed at the same time: `#include <SPI.h>` (used by most SPI examples) only ever resolved to r01lib's unrelated low-level `spi.h` by the same case-insensitive accident; added a real `SPI.h` (wrapping the existing `arduino_spi.h`, which is the file that actually implements `SPIClass`) after renaming r01lib's low-level SPI class out of the way to `r01lib_spi.h`

## [0.2.1] - 2026-08-12

### Added
- `String` class (original implementation, not a WString port): concatenation (including `long long`/`unsigned long long` and `F("...")`), `substring`/`indexOf`/`replace`, `toInt`/`toFloat`, `getBytes`/`toCharArray`, free `operator+` for all numeric types
- Real `Print`/`Stream`/`Printable` abstract base classes (original implementation, not a port of ArduinoCore-avr/API's LGPL 2.1 `Print`/`Stream`). `Serial`/`Serial1` now derive from `Stream`; any class can inherit `Print` directly (no hardware required) and get `print()`/`println()` for free by implementing `write(uint8_t)`. `print()`/`println()` now return `size_t` (bytes written), matching real Arduino
- `Serial.flush()`, `Serial.peek()`, `Serial.availableForWrite()`
- Serial/Stream helpers: `setTimeout`, `readBytes`, `readBytesUntil`, `readString`, `readStringUntil`, `parseInt`, `parseFloat`, `find`, `find(target, length)`, `findUntil`
- `delayMicroseconds()`, `detachInterrupt()`
- `Wire.setClock()`, `Wire.end()`
- `SPI.end()`, `SPI.transfer16()`, `SPI.usingInterrupt()`/`notUsingInterrupt()`, legacy `SPI.setBitOrder()`/`setDataMode()`/`setClockDivider()`
- `analogReference()`, `analogReadResolution()`, `analogWriteResolution()`
- `INPUT_PULLDOWN`, `OUTPUT_OPENDRAIN` pin modes
- `NOT_AN_INTERRUPT`, `digitalPinToPort`/`digitalPinToBitMask`/`portOutputRegister`/`portInputRegister`/`portModeRegister` (fast-GPIO/bit-banging support)
- `PROGMEM`/`pgm_read_byte`/etc./`PSTR`, `F("...")`/`__FlashStringHelper`, `ARDUINO`/`ARDUINO_ARCH_MCX`/`ARDUINO_FRDM_MCXA153` macros
- `F_CPU`, `clockCyclesPerMicrosecond()`/`clockCyclesToMicroseconds()`/`microsecondsToClockCycles()`, `BitOrder` typedef
- `yield()`, character functions (`isAlpha`, `isDigit`, `isSpace`, etc.)
- Improved Linux `LinkServer` discovery in `upload.sh` (adapted from ArduinoCore-zephyr, Apache 2.0)

### Fixed
- SPI `bitOrder` in `SPISettings` was declared but never actually applied to hardware
- `Serial.print()`/`println()` with `BIN` base silently printed decimal instead (both `Serial` and `String`)
- `Serial.write()` missing overloads due to C++ name hiding (only `write(uint8_t)` was reachable)
- `attachInterrupt(pin, isr, LOW)` silently behaved as `RISING` due to a numeric constant collision with the digital-level `LOW` constant
- BusFault/hang in `Wire.end()` on an I3C-backed `TwoWire` (I2C's destructor dereferenced an intentionally-uninitialized hardware pointer)
- Third-party libraries that inherit `Print` directly or take `Stream&` (ArduinoJson, LiquidCrystal, DHT sensor library, etc.) failed to compile — no real `Print`/`Stream` base classes existed

### Changed
- `README.md`'s full API compatibility table moved to `API_COMPATIBILITY.md`

## [0.2.0] - 2026-08-12

### Added
- `analogRead` (LPADC, `A0`-`A3`, 10bit) and `analogWrite` (FlexPWM0, `PWM0`-`PWM5`, fixed 1kHz period)
- `millis()` / `micros()` (SysTick 1ms tick + DWT cycle counter)
- `tone()` / `noTone()` (CTIMER0, any digital pin, one tone at a time)
- `Wire1` — I3C peripheral driven in I2C-compatibility mode, used for the on-board P3T1755 temperature sensor
- `Serial1` — hardware UART on `D0`(RX)/`D1`(TX), independent of the USB-bridged `Serial`
- `shiftOut()` / `shiftIn()`, `pulseIn()` / `pulseInLong()`, `random()` / `randomSeed()`
- UNO R3/R4 compatibility macros and constants: math constants (`PI`, `HALF_PI`, `TWO_PI`, `DEG_TO_RAD`, `RAD_TO_DEG`, `EULER`), `radians()`/`degrees()`, `LSBFIRST`/`MSBFIRST`/`SERIAL`/`DISPLAY`, `boolean`/`byte`/`word`, `min()`/`max()`, `abs()`/`constrain()`/`sq()`, bit-manipulation macros (`bitRead`, `bitSet`, `bitClear`, `bitToggle`, `bitWrite`, `bit`, `lowByte`, `highByte`), `interrupts()`/`noInterrupts()`, `map()`
- `Serial.print()`/`println()` overloads for `long long`/`unsigned long long`, resolving an ambiguous-overload compile error on `Serial.print(time_t)`

### Fixed
- BusFault when using `Wire1` (I3C) together with `tone()`, caused by an unset base pointer in the I2C base class being reached through a hidden (not overridden) virtual method
- `Serial1` RX not working: input buffer was never enabled on `D0`, and the RX interrupt/ring buffer was never activated
- `Serial.available()` returning only 0/1 instead of the actual number of buffered bytes
- Missing `-lm` in the link recipe, causing link errors for any sketch using standard math functions (`ceilf`, `floorf`, etc.)

## [0.1.8] - 2026-04-06

### Fixed
- `TwoWire::requestFrom` return value

## [0.1.7] - 2026-04-06

### Fixed
- Wire (I2C) hang-up on NAK
- SPI: CS now stays asserted for the full duration of a multi-byte transfer
- Enabled multiple class instances to co-exist by adjusting heap size
- `Serial` instance changed to a static instance

### Changed
- Reorganized `arduino_serial.cpp`/`.h` and adjusted `arduino_i2c.cpp`/linker script paths

## [0.1.6] - 2026-03-30

### Fixed
- Arduino API naming and compatibility issues (`pinMode`, `LED_BUILTIN`, and other API prototype mismatches)

## [0.1.5] - 2026-03-30

### Fixed
- `Wire`/`SPI` global instances changed to lazy initialization in `begin()`, fixing an initialization-order issue under Arduino IDE's `--no-whole-archive` linking
- SPI: only reconfigure clock/mode in `beginTransaction()` when settings actually changed, preventing a spurious CS pulse on LPSPI reinitialization
- `Serial.print(double)` reimplemented with integer arithmetic (`nano.specs` doesn't support float in `snprintf`)
- `Serial.printf()` reimplemented with a custom parser handling `%f`/`%g`/`%e`

### Added
- `digits` parameter to `Serial.print(double, digits)` / `println(double, digits)`

## [0.1.4] - 2026-03-29

### Fixed
- Interrupt handling

## [0.1.3] - 2026-03-28

### Added
- VID/PID for automatic board detection

## [0.1.2] - 2026-03-28

### Added
- Sketch upload support

## [0.1.1] - 2026-03-28

### Fixed
- Build issues: `sbrk`, linker script, `operator new`/`delete`, `arduino_io` without `std::map`

## [0.1.0] - 2026-03-28

### Added
- Initial experimental release for FRDM-MCXA153
