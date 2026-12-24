# Supported Arduino APIs

Status of Arduino-standard APIs on this core, covering all five supported
boards (FRDM-MCXA153, FRDM-MCXN947, FRDM-MCXA156, FRDM-MCXN236 and, from 0.10.0,
FRDM-MCXC444). The boards share the
same API surface except where a row below notes a difference. See the main
[README](README.md) for board setup, pin mapping, and general usage.

## What stays compatible

From 1.0.0 this core follows [Semantic Versioning](https://semver.org/): a
1.x release doesn't break a sketch that uses only what this list covers: it
still builds and does the same. A 1.x release may lift a limit this file
describes (make something work that didn't, or add a pin, a board or an
option), and that isn't a break, even for a sketch that counted on the
limit. Anything else can change in any release.

Covered:
- The Arduino functions, classes and macros in this file, with the
  behavior it describes, and its limits until a release lifts them
- The pin names: `D0`-`D19`, `A0`-`A5`, `PWM0`-`PWM5`, the MikroBus names
  (`MB_*`), and the on-board LEDs' and buttons' names (`LEDR`, `LEDG`,
  `LEDB`, `LED_BUILTIN`, `SW2`, `SW3`), on the pins each board's PIN_MAPPING file gives.
  The LEDs' old names `RED`, `GREEN` and `BLUE` (deprecated in v0.14.0) went
  in 1.0.0, so a sketch can declare its own
  (`enum Light { RED, YELLOW, GREEN };`)
- The board macros: `ARDUINO_FRDM_*` and `FRDM_*`
- The instance names and what each is on, per board (below)
- The bundled libraries' interfaces: `EEPROM`, `Servo`, `MsTimer2`, `TimerOne`, `mcxTicker`, `WDT`, `HID`, `MIDIUSB`, `UsbDrive` (its experimental parts aside, below), `MCXEthernet`,
  `mcxRCServo` and `mcxPinState`'s `PinState` (its tables aside, below), and `<avr/wdt.h>`
- The board names in the FQBN (`nxp:mcx:frdm_mcxa153`, `frdm_mcxn947`, `frdm_mcxa156`, `frdm_mcxn236`,
  `frdm_mcxc444`) and the Tools menus' option names for arduino-cli: `opt=o2`/`os`, `eeprom=on`/`off`
  (FRDM-MCXA153) and `upload_method=probe_rs`/`linkserver` ([Build options](#build-options-tools-and-sketch-menus))
- This core's additions to the Arduino API that this file lists, such as
  `analogWriteFrequency()` and `Wire.lastStatus()`

Not covered:
- Using the bundled r01lib, or the MCUXpresso SDK, directly (the
  [advanced guides](docs/)): they follow the chips, not a promise
- The numbers behind the pin names: use the names
- The values `Wire.lastStatus()` returns, which are the SDK's
- `mcxPinState`'s printed tables, which are for people to read
- What is marked experimental: `UsbDriveCard`, `UsbDriveMedium`, and `UsbDriveVolume`'s `hold()` and `release()`
- Which option a Tools menu starts at (the Upload method on each board, for
  one), and the tools behind the menus: the versions of probe-rs, LinkServer
  and the compiler
- How much flash and RAM the core takes, and how long a function takes
  where this file doesn't say
- Anything a source file marks as internal or for testing

### Instance names by board

The same name can be on a different bus on another board, chosen for what
each board has. They stay as they are from 1.0.0.

| Name | FRDM-MCXA153 | FRDM-MCXN947 | FRDM-MCXA156 | FRDM-MCXN236 | FRDM-MCXC444 |
|---|---|---|---|---|---|
| `Wire` | `D18`/`D19` | `D18`/`D19` | `D18`/`D19`, with the on-board P3T1755 | `D18`/`D19` | `D18`/`D19` |
| `Wire1` | I3C, the on-board P3T1755 | I3C, the on-board P3T1755 (on `MB_RX`/`MB_TX`) | the MikroBus I2C | the on-board accelerometer and the MikroBus I2C | the on-board accelerometer (no header pin) |
| `Wire2` | — | the MikroBus I2C | — | — | — |
| `Serial1` | `D0`/`D1` | the MikroBus UART | `D0`/`D1` | `D0`/`D1` | — (`Serial` is on `D0`/`D1`) |
| `Serial2` | — | — | the MikroBus UART | — | — |
| `SPI1` | the MikroBus SPI | the MikroBus SPI | the MikroBus SPI | — | — |
| `SerialUSB` | the MCU USB connector (J8) | the MCU USB connector (J11) | the MCU USB connector (J23) | the MCU USB connector (J11) | the MCU USB connector (J12) |

`Serial` is the MCU-Link's USB serial port and `SPI` is on `D10`-`D13` on every board.

## Known limitations

What most often surprises a sketch written for another board, in one place.
Each row below has the details.

- **Not available**: `SoftwareSerial` (use a hardware `Serial1`/`Serial2`),
  USB device classes other than `SerialUSB`, `Keyboard`, `Mouse`, MIDI and `UsbDrive`, and AVR's registers (`PORTB`,
  `DDRD`, `TCCR1A`, ...) and libraries written only for AVR. `portOutputRegister()`
  and the other pin-register macros work, on this chip's GPIO.
- **Not on every board**: `Serial1`, `Serial2`, `Wire1`, `Wire2` and `SPI1` mean
  different buses per board, and some boards lack them (the table above).
  Which pins do `analogRead()`, and which have PWM hardware (needed by
  `analogWriteFrequency()`), differs by board (each board's PIN_MAPPING file); `analogRead()` on a pin with no ADC stops the
  sketch with a message.
- **`Wire1` on FRDM-MCXA153 and FRDM-MCXN947 runs on I3C**: no
  `setWireTimeout()` and no target (slave) mode there. FRDM-MCXN947's `Wire2`
  has no target mode either.
- **FRDM-MCXC444** is a Cortex-M0+ with Kinetis peripherals: no `Serial1`
  (`Serial` is the USB port and `D0`/`D1` at once), no `SPI1`, no 7-bit serial
  formats, and its I2C can't address its own target ([FRDM-MCXC444](#frdm-mcxc444)).
- **FRDM-MCXA156 and FRDM-MCXN236 need resistor changes** for some pins:
  `SPI` (`D10`-`D13`) and `A4`/`A5` on FRDM-MCXA156, `A1`/`A2` on FRDM-MCXN236;
  see their PIN_MAPPING files.
- **`printf()` has no `long long`** (`%lld`, and C99's `%zu`): newlib-nano's.
  `Serial.print()` and `String` print 64-bit values.
- **The pin names are global**: a sketch can't declare its own variable or
  enum value named like one (`const int SW2 = 7;` or `enum { PWM0, ... };`
  doesn't build; `#define SW2 7` does, and hides this core's). Choose
  another name. Names inside a class or namespace are fine. `RED`, `GREEN`,
  `BLUE`, `SPI_*` and `ARD_*`, which collided most, went in 1.0.0 (use `LEDR`,
  `LEDG`, `LEDB`, `SS`, `MOSI`, `MISO`, `SCK`).
- **The watchdog can't be stopped** once started; `wdt_disable()` only stops it
  resetting the board ([Watchdog](#watchdog)).
- **Third-party libraries that pick code by chip** may not know this core:
  Adafruit NeoPixel from Library Manager builds but sends nothing (its fix is
  offered upstream), and OneWire runs in its slower
  fallback mode ([Third-party libraries](#third-party-libraries)).
- **Flash on FRDM-MCXA153**: 112KB for the sketch, as the `EEPROM` library
  keeps the top 16KB. When a sketch doesn't fit, **Tools → EEPROM → None** gives
  it all 128KB (without `EEPROM`), and **Tools → Optimize → Smaller (-Os)** makes
  it 1-11% smaller, on every board

## FRDM-MCXC444

New in 0.10.0. It is a Kinetis chip, a
Cortex-M0+ with no FPU, so its peripherals differ from the four MCX A/N
boards', and the rows below describe those four unless they say otherwise.
On FRDM-MCXC444 (see [PIN_MAPPING_C444.md](PIN_MAPPING_C444.md)):

| API | Difference |
|-----|------------|
| `Serial` / `Serial1` | `Serial` is both the USB serial port and `D0`/`D1`, as on UNO R3; there is no `Serial1`. No 7-bit formats (`SERIAL_7N1` and the like): `begin()` stops the sketch with a message |
| `analogRead` | ADC16, `A0`-`A5`, converting at 16 bits |
| `analogWrite` / `analogWriteFrequency` | TPM, on `D3`, `D5`, `D6`, `D9` and `D10` (no `PWM0`-`PWM5`); on the other digital pins `analogWrite` runs from a TPM2 interrupt, at 1kHz (since 1.1.0). `D5`, `D6` and `D9` share one channel: only the pin given `analogWrite()` last is PWM, and the one before goes back to GPIO, LOW. Every pin on a TPM shares its period: `D5`/`D6`/`D9`/`D10` on TPM0, `D3` on TPM1 |
| `tone` / `noTone` | On the PIT (there is no CTIMER), on any digital pin, as on the other boards |
| `Wire` / `Wire1` | `Wire` is `D18`/`D19` (I2C1); `A4`/`A5` are the same I2C1, where `Wire.setPins(A4, A5)` moves it (0.12.0). `Wire1` is the on-board accelerometer's bus (I2C0), which no header pin reaches. Both are Kinetis I2Cs: target (slave) mode works on either, but a bus can't address its own target, and `setWireTimeout()` times SCL only (see the `Wire` rows below) |
| `SPI` / `SPI1` | `SPI` on `D10`-`D13`; no `SPI1` (the MikroBus SPI is the same lines) |
| `EEPROM` | 1024 bytes in the top 8KB of flash, which leaves the sketch 248KB. Interrupts wait while flash is erased or written, as on FRDM-MCXA153 |
| `Servo` | Any digital pin. On the PWM pins `D3`, `D5`, `D6`, `D9` and `D10` the TPM makes the pulses, and `D5`/`D6`/`D9` one at a time, as with `analogWrite`; on the others a TPM2 interrupt does |
| HardFault report | The PC only: the Cortex-M0+ has no fault status registers to name the cause. It has no stack limit either; the stack sits at the bottom of RAM instead, so an overflow runs into unmapped space and locks the core up before it overwrites anything. The chip resets, and the core then stops with `error: HardFault: stack overflow, most likely (the core locked up and reset)` |

## GPIO & Interrupts

| API | Status | Notes |
|-----|--------|-------|
| `pinMode` | ✅ | `INPUT` / `OUTPUT` / `INPUT_PULLUP` / `INPUT_PULLDOWN` / `OUTPUT_OPENDRAIN` |
| `digitalWrite` / `digitalRead` | ✅ | |
| `attachInterrupt` | ✅ | RISING / FALLING / CHANGE / LOW (level-triggered, fires repeatedly while held). The pin keeps what `pinMode()` set (direction, pull-up/pull-down), as on AVR. Before 0.8.0 the first call on a pin dropped its pull and made it an input, and CHANGE fired on the falling edge only |
| `detachInterrupt` | ✅ | |
| `digitalPinToInterrupt` / `NOT_AN_INTERRUPT` | ✅ | Every valid GPIO pin on this MCU supports interrupts, so `digitalPinToInterrupt()` never actually returns `NOT_AN_INTERRUPT` -- it's provided so sketches that check for it still compile |
| `digitalPinToPort` / `digitalPinToBitMask` / `portOutputRegister` / `portInputRegister` / `portModeRegister` | ✅ | For fast-GPIO/bit-banging libraries; pin must have `pinMode()` called first |
| `NUM_DIGITAL_PINS` | ✅ | `16` (D0-D13, D18, D19), same on every board |
| `NUM_ANALOG_INPUTS` | ✅ | `4` on FRDM-MCXA153 (`A0`-`A3`; `A4`/`A5` are digital only) and FRDM-MCXN947 (`A2`-`A5`; `A0`/`A1` unavailable there — see Analog section below), `6` on FRDM-MCXA156 (`A0`-`A5`), `5` on FRDM-MCXN236 (`A0`-`A2`, `A4`, `A5`; `A3` is the blue LED's pin), `6` on FRDM-MCXC444 (`A0`-`A5`). Was `6` on FRDM-MCXA153 before 0.7.0 |
| `digitalPinHasPWM(pin)` | ✅ | True for `PWM0`-`PWM5` on every board, and for `D3`/`D5`/`D6`/`D9` on FRDM-MCXA156 and FRDM-MCXN236 (since 0.9.0). On FRDM-MCXA153 and FRDM-MCXN947 PWM lives only on the dedicated pins, not on the D-pins the way it does on AVR boards. FRDM-MCXC444 has no `PWM0`-`PWM5`: true for `D3`/`D5`/`D6`/`D9`/`D10`, as on UNO R3 |
| `PIN_WIRE_SDA` / `PIN_WIRE_SCL` / `PIN_SPI_SS` / `PIN_SPI_MOSI` / `PIN_SPI_MISO` / `PIN_SPI_SCK` | ✅ | Standard `pins_arduino.h`-style aliases (AVR/SAMD convention) for this board's `I2C_SDA`/`I2C_SCL` and the Arduino header's SPI pins, `SS`/`MOSI`/`MISO`/`SCK` (`D10`-`D13`) |
| `SDA` / `SCL` / `SS` / `MOSI` / `MISO` / `SCK` | ✅ | The bare names, as in AVR's and UNO R4's `pins_arduino.h`. `SDA`/`SCL` were added in v0.7.0: before, a library that called `pinMode(SDA, ...)` failed to build |
| `SERIAL_PORT_MONITOR` / `SERIAL_PORT_HARDWARE` / `SERIAL_PORT_HARDWARE_OPEN` | ✅ | Standard AVR/SAMD-convention aliases — `Serial` / `Serial1` / `Serial1`. On FRDM-MCXC444, as on UNO R3, `SERIAL_PORT_HARDWARE` is `Serial` (it is also `D0`/`D1`) and `SERIAL_PORT_HARDWARE_OPEN` isn't defined. `SERIAL_PORT_USBVIRTUAL` is `SerialUSB`, on every board (`Serial` is a hardware UART that the MCU-Link carries over USB, not a virtual port) |

## Serial

| API | Status | Notes |
|-----|--------|-------|
| `Serial.begin` / `print` / `println` / `printf` | ✅ | `printf()`, like `sprintf()`/`snprintf()`, is newlib-nano's: `%f` works, but `long long` (`%lld`, `%llu`, `%llx`) and C99's `%zu`/`%jd`/`%td` don't. `print()`/`println()` and `String` convert `long long` themselves. Up to v0.12.0 the full newlib was linked by mistake (sketches were compiled against newlib-nano's headers), which supported them and took 15–55KB more flash |
| `Serial.begin(baud, config)` | ✅ | Added in v0.7.0. `SERIAL_7N1` through `SERIAL_8O2`: 7 or 8 data bits, no/even/odd parity, 1 or 2 stop bits, with the same values as ArduinoCore-API, so the `SERIAL_DATA_`/`SERIAL_PARITY_`/`SERIAL_STOP_BIT_` parts work too. A byte that fails the parity check is dropped, as on AVR. With 7 data bits, bit 7 of what is read is 0. The LPUART can't do 5 or 6 data bits, mark/space parity or 1.5 stop bits, so `SERIAL_5N1` and the rest aren't defined and a sketch using one fails to build, rather than talking to its device in the wrong format. `begin(baud)` alone goes back to `SERIAL_8N1` |
| `Serial.end` | ✅ | Added in v0.7.0. Waits for pending output, stops receiving, drops what wasn't read, and hands the TX/RX pins back as plain GPIO inputs. `begin()` starts it again |
| `serialEvent()` / `serialEvent1()` / `serialEvent2()` | ✅ | Added in v0.7.0 (`serialEvent2()` in 0.8.0, FRDM-MCXA156 only). Called after each `loop()` while `Serial`/`Serial1`/`Serial2` has something to read, as on AVR. Before v0.7.0 a sketch could define them, but they were never called |
| `Serial.read` / `available` / `write` | ✅ | `write` has all 4 standard overloads (`uint8_t`, `const char*`, `(const uint8_t*, size_t)`, `(const char*, size_t)`), plus `write(int)` and the other integer types, which send the low byte as on AVR. Before v0.7.0 `Serial.write(0)` failed to build: `0` fit `uint8_t` and `const char*` equally well |
| `Serial.print`/`println` with `BIN` base | ✅ | Fixed in v0.2.1 — previously silently printed decimal instead of binary |
| `Serial.print`/`println` of a `float`/`double` | ✅ | Rounded to the requested decimals (2 by default), as on other cores. Fixed in v0.7.0: it used to truncate, so `print(1.999)` gave `1.99` instead of `2.00`. Same edge cases as ArduinoCore-avr/-API: no decimal point for 0 decimals, `nan`, `inf`, and `ovf` once the integer part passes 32 bits |
| `Serial.flush` | ✅ | Blocks until the hardware finishes shifting out the last byte, not just until the software TX buffer is empty |
| `Serial.peek` | ✅ | Only meaningful after `begin()` (always the case for `Serial`/`Serial1`/`Serial2`), since it reads the RX ring buffer |
| `Serial.setTimeout` / `readBytes` / `readBytesUntil` / `readString` / `readStringUntil` / `parseInt` / `parseFloat` / `find` | ✅ | Polled, `millis()`-based timeout (default 1000ms) |
| `Serial.find(target, length)` / `findUntil(target, terminator)` | ✅ | Added in v0.2.1 |
| `Serial.availableForWrite` | ✅ | Added in v0.2.1 — free bytes in the TX ring buffer (max 255) |
| `HardwareSerial` type name | ✅ | Added in v0.7.0. Another name for `SerialClass`, the class of `Serial`/`Serial1`/`Serial2`, for libraries that take a `HardwareSerial&`. It is a `typedef`, so a library that forward-declares `class HardwareSerial;` itself still won't compile |
| `Serial1` | ✅ | Hardware UART, separate from USB-bridged `Serial`. On `D0`/`D1` on FRDM-MCXA153 and FRDM-MCXA156, but on the MikroBus header (`MB_TX`/`MB_RX`) on FRDM-MCXN947: there `D0`/`D1`'s only UART-capable peripheral is the same FlexComm instance `Wire` uses for I2C, and a FlexComm can only be one peripheral mode at a time. The MikroBus pins are also `Wire1`'s, so on that board `Serial1` and `Wire1` take turns rather than run together. On FRDM-MCXN236 `Serial1` is on `D0`/`D1`, which are also the MikroBus UART; its FlexComm also runs `Wire1`'s I2C, in a mode that has both at once, so `Serial1` and `Wire1` work together there (since 0.9.0) |
| `Serial2` | ✅ FRDM-MCXA156 only | Added in 0.8.0. A third hardware UART, on the MikroBus header (`MB_TX`/`MB_RX`, `LPUART1`), with `serialEvent2()`. `Serial`, `Serial1` and `Serial2` each have a UART of their own there and work together. The other boards have no `Serial2` |
| `SerialUSB` | ✅ | New in v1.1.0. A serial port (USB CDC) on the MCU's own USB connector, as on Arduino Zero; `Serial` stays on the MCU-Link USB. High speed (480Mbps) on FRDM-MCXN947 and FRDM-MCXN236, full speed (12Mbps) on the others. Tested with macOS, Windows and Linux on every board. It has everything `Print` and `Stream` have (`print()`, `readBytes()`, ...). `begin()`'s baud rate is ignored, and `end()` drops off the bus, after up to 150ms for the PC to read what was sent. `if (SerialUSB)` is true while a program on the PC has the port open (DTR), so `while (!SerialUSB);` waits for it, forever with no PC. `write()` returns 0 at once while the port is closed, and gives up after 100ms without progress when the PC has it open but doesn't read, returning the bytes it took; `flush()` waits 100ms at most. Receiving holds the PC back when the 256-byte buffer is full, so nothing is lost. Each board has a USB serial number of its own, made from the chip's unique ID, so Windows gives it the same COM number on any connector; a preproduction chip (marked `PMCXA...`) has no unique ID, and no serial number. There is no `serialEvent()` for it. Uploading still goes through the MCU-Link. On FRDM-MCXA153 and FRDM-MCXA156 the core clock follows the PC's USB timing once connected, so `millis()` and the baud rates may shift by up to about 1%, towards the true value. A sketch that uses it takes about 10KB more flash, and 2.6–2.8KB more RAM (4.7KB on FRDM-MCXN947 and FRDM-MCXN236); one that doesn't links none of it |
| `USB_IDENTITY( vid, pid, manufacturer, product )` | ✅ | New in v1.1.0, not in Arduino's API. For a product of your own: written once at the top of the sketch, outside any function, it gives the board your USB vendor and product ID and names in place of the core's, for all that is on the MCU's own USB connector. Names are ASCII, up to 63 characters. The IDs have to be yours to use. The MCU-Link's USB is not affected |

## USB keyboard, mouse and MIDI

The official `Keyboard` and `Mouse` libraries, installed from the Library Manager, work unchanged: the board is a keyboard or mouse to the PC, on the MCU's own USB connector (the one `SerialUSB` uses). They need a `HID` library from the core, which is bundled.

| API | Status | Notes |
|-----|--------|-------|
| `Keyboard` / `Mouse` | ✅ (libraries from the Library Manager) | New in v1.1.0. Every function of `Keyboard` 1.0.7 and `Mouse` 1.0.1. Tried on every board with macOS, Windows and Linux. USB starts before `setup()` in a sketch with them, and the board is also `SerialUSB` on the same cable; `SerialUSB.end()` takes all of them off the bus. Reports go out every 4ms: about 125 characters or 250 mouse moves a second. The IDE warns that the libraries may be incompatible, as their `library.properties` doesn't name this core; they build all the same. They don't wake a sleeping PC, and what is typed while it sleeps is lost. The PC's keyboard lights (Caps Lock and so on) can't be read: the libraries have no function for it |
| `HID().AppendDescriptor` / `HID().SendReport` (`HID.h`) | ✅ | New in v1.1.0. The bundled `HID` library, with the interface other cores' have, for libraries that build on it. `AppendDescriptor()` is for the constructor of a global object, before `setup()`. `SendReport()` waits up to 100ms for the report before to go, and returns the bytes sent, or `-1` at once with no PC or with the PC asleep, so a sketch doesn't stop without a PC. `PluggableUSB.h` isn't there |
| `MidiUSB.read` / `available` / `sendMIDI` / `write` / `flush` (`MIDIUSB.h`) | ✅ | New in v1.1.0. The bundled `MIDIUSB` library, with the interface of Arduino's 1.0.5, whose own source needs `PluggableUSB.h`; with that one installed too, the build still picks this one. One input and one output, on the MCU's own USB connector, next to `SerialUSB` and, in the same sketch, `Keyboard` and `Mouse`. Tried on every board with macOS, Windows and Linux. The computer shows it under the board's name. USB starts before `setup()`. Each message goes out at once, so `flush()` has nothing to do; `available()` counts messages. With the computer not reading, a message waits up to 100ms for room and is then dropped; with no computer, or a sleeping one, it is dropped at once. `if (MidiUSB)` is true with a computer connected and awake. `pitchToNote.h`, `pitchToFrequency.h` and `frequencyToNote.h` are there too |

## USB drive

| API | Status | Notes |
|-----|--------|-------|
| `UsbDrive.begin` / `end` / `open` / `exists` / `remove` / `mkdir` / `rename` / `format` / `totalBytes` / `freeBytes` / `saved` / `errors` / `restart`, `if (UsbDrive)` (`UsbDrive.h`) | ✅ (FRDM-MCXA153: SD card only) | New in v1.1.0. The bundled `UsbDrive` library: a FAT drive in the MCU's flash, 912KB on FRDM-MCXN947, 448KB on FRDM-MCXA156, 400KB on FRDM-MCXN236 and 114KB on FRDM-MCXC444, that `begin()` shows to the PC on the MCU's own USB connector, next to `SerialUSB`. The sketch and the PC take turns writing. Kept across resets and uploads. There is no drive with a sketch larger than 1MB, 512KB, 512KB and 128KB. Tried with macOS, Windows and Linux. How to use it, and what it costs: the [UsbDrive guide](docs/usb_drive_guide.md) |
| `UsbDriveFile` | ✅ | New in v1.1.0. An open file or folder, a `Stream`: also `read(buffer, n)`, `write(buffer, n)`, `seek`, `position`, `size`, `name`, `flush`, `close`, `isDirectory` and `openNextFile`. Four open at once |
| `UsbDriveVolume` | ✅ | New in v1.1.0. The class of `UsbDrive`; each global object of it is one drive, up to four |
| `UsbDriveCard` (`UsbDriveCard.h`), `UsbDriveMedium`, `UsbDriveVolume::hold` / `release` | ⚠️ Experimental | New in v1.1.0. An SD card on `SPI` (not on FRDM-MCXC444), a drive on a medium of your own, and keeping the library off a bus for a moment. A later 1.x version may change them |

## Wire (I2C / I3C)

| API | Status | Notes |
|-----|--------|-------|
| `Wire.begin` / `beginTransmission` / `endTransmission` | ✅ | `begin()` joins as the controller at 100kHz; `setClock()` changes the speed, as on every official core. Before v0.7.0 this core's `begin()` took the SCL frequency as its argument, which clashed with the standard `begin(address)`: a sketch written for a target, calling `Wire.begin(0x10)`, built cleanly and ran as a 16Hz controller. Now `begin(address)` means what it means elsewhere (see target mode below), and a value over 127 is still taken as a frequency for sketches written the old way. That form isn't recommended (use `begin()` then `setClock()`), but stays for all of 1.x. On every LPI2C bus (`Wire`; FRDM-MCXN947's `Wire2`; FRDM-MCXA156's and FRDM-MCXN236's `Wire1`), `begin()` also turns on the pins' internal pull-ups, as AVR's and UNO R4's do (FRDM-MCXC444's `Wire` too; not on FRDM-MCXA153's or FRDM-MCXN947's `Wire1`, which runs on I3C) |
| `Wire.endTransmission()`'s return value, `Wire.lastStatus()` | ✅ | AVR's codes from v0.11.0: `0` success, `2` the address not acknowledged, `3` a data byte not acknowledged, `4` another error (bus busy, arbitration lost, ...), `5` timeout (`setWireTimeout()`). The LPI2C (`Wire` on every board but FRDM-MCXC444, `Wire2` on FRDM-MCXN947, `Wire1` on FRDM-MCXA156 and FRDM-MCXN236) doesn't tell a data byte's NAK from the address's, so it returns `2` for both; FRDM-MCXC444's Kinetis I2C tells them apart. `Wire.lastStatus()` (not in the official API) gives the driver's own status code from the last `endTransmission()` or `requestFrom()`, an MCUXpresso SDK `status_t`. Before v0.11.0 `endTransmission()` returned that code cut to 8 bits (`134` for an LPI2C NAK, for example) |
| `Wire.write` / `read` / `requestFrom` / `available` | ✅ | `write()` returns 1 per byte, and 0 once the 128-byte buffer (`WIRE_BUFFER_SIZE`) is full, setting the write error, as on AVR. Before v0.7.0 it returned the total queued so far and wrote past the end of the buffer. `requestFrom()` of more than 128 bytes is cut down to 128, as AVR cuts down to its 32; before, it overran the buffer too |
| `Wire` as a `Stream` (`peek`, `flush`, `print`, `readBytes`, passing `Wire` as a `Stream&`) | ✅ | Added in v0.7.0. `TwoWire` derives from `Stream`, as in the official cores. `print()` goes into the transaction being built; the `Stream` helpers read what the last `requestFrom()` got. Outgoing and incoming bytes have separate buffers. Before v0.7.0 they shared one, so starting a transaction before reading everything `requestFrom()` got made `available()` and `read()` go wrong. `flush()` does nothing, as on AVR: every transfer is over when `endTransmission()`/`requestFrom()` returns |
| `Wire.requestFrom(address, quantity, iaddress, isize, sendStop)` | ✅ | Added in v0.7.0. AVR's five-argument form: writes the register address (`isize` bytes, at most 3, most significant first), then reads after a repeated start. Unlike AVR, it returns 0 without reading when the target doesn't acknowledge the register address |
| `Wire.setClock` | ✅ | |
| `Wire.end` | ✅ | Added in v0.2.1 — releases the I2C/I3C peripheral. Turns the internal pull-ups off again, as AVR's does. `WIRE_HAS_END` (`1`, as on AVR) since 0.12.0, for libraries that check it before calling `end()` |
| `Wire.setPins(sda, scl)` | ✅ A156, N236, C444 / `false` on A153, N947 | Not in AVR's API: added in 0.12.0, with ESP32's signature. Moves a bus to `A4`/`A5`, or back to its own pins, for shields made for UNO boards whose I2C is on `A4`/`A5`; call it before `begin()` or after `end()`. Returns `false`, with the pins unchanged, for any other pins, after `begin()`, on boards whose `A4`/`A5` have no I2C (FRDM-MCXA153, FRDM-MCXN947), and when another `TwoWire` is running the peripheral behind them. `A4`/`A5` are LPI2C1 on FRDM-MCXA156 (`Wire` or `Wire1` can move there; needs R75/R76 removed, as for `analogRead()`), LPI2C2 on FRDM-MCXN236 (`Wire1`'s own peripheral: `Wire` or `Wire1` can move there, but `Wire` on `A4`/`A5` and `Wire1` can't run at once) and I2C1 on FRDM-MCXC444 (`Wire`'s own; `Wire` only). A `begin()` that would take a peripheral another `TwoWire` is running stops in `panic()`. The pins a bus leaves go back to plain GPIO inputs, unless a `pinMode()` has taken them since, and so do the pins another `TwoWire` left on the same peripheral when a bus begins on it (FRDM-MCXN236's LPI2C2), so that no peripheral drives two pairs of pins. `begin()` turns on the internal pull-ups there as on any pins; FRDM-MCXA156 and FRDM-MCXN236 have no pull-up resistors on `A4`/`A5` (FRDM-MCXC444 has 4.7k). No macro tells whether `A4`/`A5` have an I2C: check the return value. Hardware-verified on all five boards by `release_check/16` |
| `Wire.setWireTimeout` / `clearWireTimeoutFlag` / `getWireTimeoutFlag` | ✅ `Wire`, `Wire2` (N947), `Wire1` (A156, N236, C444) / ❌ `Wire1` (A153, N947) | Added in v0.7.0, with `WIRE_HAS_TIMEOUT`. Same signature and defaults as AVR, and disabled until called. What is timed is how long SCL or SDA stays low in one stretch (the LPI2C's hardware pin-low timeout), not the whole transaction. The hardware caps the limit, and on FRDM-MCXA153 and FRDM-MCXA156 the cap shrinks with bus speed: ~87ms at 100kHz but ~21.8ms at 400kHz, so even the 25ms default is clamped there. FRDM-MCXN947 and FRDM-MCXN236 are ~87ms at every speed. On a timeout `endTransmission()` returns AVR's `5`. A line that is already low when a transfer starts makes it fail at once as busy (`4`) instead, with the flag left clear. The bus recovers once the line is released, with or without `reset_with_timeout`. Not implemented on FRDM-MCXA153's and FRDM-MCXN947's `Wire1`, which runs on I3C, so it has no effect there. FRDM-MCXC444's Kinetis I2C (0.10.0) times SCL only, with its SMBus SCL low timeout: the cap is ~87ms at every speed, a timeout returns `5`, and SCL already held low when a transfer starts times out the same way; SDA held low makes the bus busy, and the transfer fails at once with `4`. Hardware-verified on every board, FRDM-MCXN947's `Wire2` and FRDM-MCXA156's and FRDM-MCXN236's `Wire1` included, as is the cap at 400kHz (and 1MHz on FRDM-MCXA153 and FRDM-MCXN947). FRDM-MCXC444's `Wire1` reaches no header pin, so only its `Wire` is |
| I2C target (slave) mode (`Wire.begin(address)`, `onReceive`, `onRequest`) | ✅ `Wire`, `Wire1` (A156, N236, C444) / ❌ `Wire1` (A153, N947), `Wire2` | Added in v0.7.0, as on AVR: `onReceive(n)` runs when a controller's write ends (STOP or repeated start), with the bytes readable by `available()`/`read()`, and `onRequest()` runs when a controller reads, with `write()` queuing the reply. The board stays a controller too and can address its own target. A controller reading past the reply gets 0xFF; a write past 128 bytes is NAKed from there. Both handlers run from the LPI2C interrupt, as on AVR: keep them short, and keep `Serial` output in them small. `begin()` with no address goes back to controller only. Not on FRDM-MCXA153's and FRDM-MCXN947's `Wire1` (I3C) or on FRDM-MCXN947's `Wire2` (LPI2C3 doesn't respond as a target, though it works as a controller; cause not found): `begin(address)` there stops the sketch with a message saying so. FRDM-MCXA156's `Wire1` is LPI2C3 too, and does respond; FRDM-MCXN236's `Wire1` is LPI2C2 and responds as well. On FRDM-MCXC444 (0.10.0) both buses are Kinetis I2Cs, which are a controller or a target, never both at once: the board stays a controller too, but can't address its own target. Hardware-verified on every board, a board against its own target (both `Wire` and `Wire1` on FRDM-MCXA156 and FRDM-MCXN236), FRDM-MCXA156's `Wire` and `Wire1` against each other, and FRDM-MCXN947 against FRDM-MCXA153, FRDM-MCXA156, FRDM-MCXN236 and FRDM-MCXC444 (its `Wire`; its `Wire1` reaches no header pin) |
| `Wire1` | ✅ | On FRDM-MCXA153 and FRDM-MCXN947: I3C in I2C mode, on the on-board P3T1755 temperature sensor's bus (different physical pins per board -- see the board's pin mapping). On FRDM-MCXA156: a plain LPI2C (`LPI2C3`) on the MikroBus `MB_SDA`/`MB_SCL`. That board's P3T1755 is on `Wire` (`D18`/`D19`, at `0x48`), so a sketch reading the sensor through `Wire1` on the other boards needs `Wire` there. On FRDM-MCXN236: a plain LPI2C (`LPI2C2`) on the MikroBus `MB_SDA`/`MB_SCL`, with the on-board FXLS8974CF accelerometer on it at `0x18`. That board has no temperature sensor; a P3T1755 module on the MikroBus I2C is read through `Wire1` as on FRDM-MCXA153 and FRDM-MCXN947 |

## SPI

| API | Status | Notes |
|-----|--------|-------|
| `SPI.begin` / `end` / `beginTransaction` / `endTransaction` / `transfer` / `transfer16` | ✅ | `bitOrder` in `SPISettings` is now actually applied to hardware (was silently ignored before v0.2.1). CS is always plain GPIO, fully sketch-controlled via `pinMode`/`digitalWrite` -- never muxed to the LPSPI hardware chip-select function -- so multiple devices can correctly share one bus with separate CS pins (e.g. an LCD + an SD card), matching standard Arduino SPI semantics |
| `SPI.usingInterrupt` / `notUsingInterrupt` | ✅ | No-op — declared for sketch compatibility only |
| `SPI.setBitOrder` / `setDataMode` / `setClockDivider` | ✅ | Legacy pre-1.6 API; `setClockDivider` divides `SPI`'s peripheral input clock, not `F_CPU` |
| Bare `MOSI` / `MISO` / `SCK` pin macros | ✅ | This board's default SPI pins, `D11`/`D12`/`D13` on every board (and `SS` is `D10`); needed by third-party libraries (e.g. the official `SD` library) that reference them directly |
| Second SPI instance on MikroBus (`SPI1`) | ✅ / ❌ N236, C444 | `SPI1` on `MB_MOSI`/`MB_MISO`/`MB_SCK`/`MB_CS`, own peripheral (`LPSPI6` on N947, `LPSPI0` on A153 and A156), independent of `SPI` — see [PIN_MAPPING_N947.md](PIN_MAPPING_N947.md) / [PIN_MAPPING_A153.md](PIN_MAPPING_A153.md) / [PIN_MAPPING_A156.md](PIN_MAPPING_A156.md). FRDM-MCXN236 has no `SPI1`: its MikroBus SPI is the same lines as `SPI`, and its CS is `D18`, `Wire`'s SDA — see [PIN_MAPPING_N236.md](PIN_MAPPING_N236.md). Nor does FRDM-MCXC444, whose MikroBus SPI is also the same lines as `SPI` |
| `SPI` on `D10`-`D13` on FRDM-MCXA156 | ✅ | Needs the board's R59/R60 moved to pins 2-3: as shipped, `D10`/`D11` are wired to PWM pins instead, and `SPI`'s CS and MOSI don't reach the header. See [PIN_MAPPING_A156.md](PIN_MAPPING_A156.md) |

## Timing & Tone

| API | Status | Notes |
|-----|--------|-------|
| `delay` | ✅ | Counts SysTick's counter, on every board since v0.14.0 (on FRDM-MCXC444 since v0.12.0, where time spent in interrupts during it used to add to it: `delay(500)` took 501 ms, and 514 ms under a 10 kHz `TimerOne`; now 500.005 ms by `micros()`) |
| `delayMicroseconds` | ✅ | Counts SysTick's counter, as `delay()` does (since v0.14.0 on the Cortex-M33 boards, where it waited about 14us too long on FRDM-MCXA153 and FRDM-MCXA156) |
| `millis` / `micros` | ✅ | SysTick: its 1ms interrupt counts the milliseconds, and `micros()` adds how far SysTick has counted into the next one, on every board (since v0.14.0; the Cortex-M33 boards used the DWT cycle counter for that part before, which a debugger can stop or write back). They count from before `setup()`, as on AVR (since v0.11.0; before, from their first call). A tick held back (by interrupts off, or by `MCXEthernet`'s tick, which shares its lowest priority) doesn't shift `micros()` while it is under 1 ms late; ticks missed while interrupts are off for over 1 ms are lost, as on AVR (`EEPROM` writes keep interrupts off while flash is erased, and Adafruit NeoPixel's `show()` while it sends to more than about 34 pixels). At a breakpoint they stand still with the core |
| `tone` / `noTone` | ✅ | CTIMER0, any digital pin, 1 tone at a time |

## Analog I/O

| API | Status | Notes |
|-----|--------|-------|
| `analogRead` | ✅ | LPADC. `A0`-`A3` on A153; `A2`-`A5` on N947 (`A0`/`A1` aren't wired to an ADC channel on that board); `A0`-`A5` on A156 (`A4`/`A5` need the board's R75/R76 removed: as shipped they are also wired to the CAN transceiver, which drives `A4`); `A0`-`A2`, `A4`, `A5` on N236 (`A1`/`A2` need R25/R67 removed, for the same reason; `analogRead(A3)` returns `-1`, as `A3` is the blue LED's pin: the chip has an ADC input there, which the board's wiring keeps from use, unlike a pin with no ADC, which stops the sketch). A number that is no pin at all stops the sketch too (`analogRead: no such pin`, since 0.14.0; before, it read 0). 10bit (0-1023) default. As on AVR, `0`-`5` also mean `A0`-`A5`, so `analogRead(0)` reads `A0`, and stops the sketch where `A0` does, as on N947 (since 0.9.1; before, `0` was `D0` and stopped the sketch, which broke `randomSeed(analogRead(0))`). Since 0.8.0 a pin read with `analogRead()` works as a digital pin again after `pinMode()`: before, `digitalRead()` stayed at 0 on it |
| `analogWrite` (PWM) | ✅ | FlexPWM0 on A153 and A156 / FlexPWM1 on N947 and N236, 1kHz period by default (see `analogWriteFrequency` below to change it). **Real PWM on the dedicated `PWM0`-`PWM5` pins, and on A156 and N236 also on `D3`/`D5`/`D6`/`D9`** — on A156 those four are FlexPWM1 outputs of their own (since 0.9.0), on N236 they are four of the `PWM0`-`PWM5` pins themselves. No `D0`-`D13` pin has a FlexPWM alternate function on N947, and on A153 only `D3`/`D7` do, on the channels `PWM5`/`PWM4` already use, so those two boards have no PWM hardware on the classic Arduino's PWM pins. After `pinMode()` has made a PWM pin GPIO, the next `analogWrite()` puts it back on FlexPWM (since 0.9.0). **On any other digital pin a timer interrupt makes the PWM** (since 1.1.0; before, the pin only went LOW or HIGH, as on AVR), always at 1kHz, on any number of pins at once. Other interrupts can make a pulse a few microseconds longer or shorter, which an LED doesn't show. The width is set in steps of 1/12us (0.67us on FRDM-MCXC444). 0 and the maximum are steady levels and take no interrupts. `digitalWrite()`, `pinMode()` and `tone()` on the pin end its PWM. The timer is the one `Servo` uses on such pins (CTIMER2, CTIMER3 on FRDM-MCXN947, TPM2 on FRDM-MCXC444), and both can run at once. Checked by `test_analogWrite_any_pin`. Dedicated pins named `PWM0`-`PWM5` on every board -- on N947, `PWM0`/`PWM1` also collide with the chip's own SDK macros for the FlexPWM peripheral instances themselves, so `io.h` explicitly reclaims those two names (`#undef`) before redefining them as pin numbers |
| `analogWriteFrequency(pin, hz)` | ✅ | Fails loudly (`panic()`: an `error:` line on the Serial Monitor, since v0.7.0, and the red LED blinking SOS) on a pin with no PWM hardware: the PWM that a timer interrupt makes there (see `analogWrite` above) stays at 1kHz, and unlike `analogWrite()` this is not a call a sketch ported from another board makes by accident. Non-standard extension, not part of the official Arduino API — modeled on Teensy's function of the same name (official Arduino never standardized PWM frequency control). Sets a pin's PWM period, to the nearest tick of the PWM's clock (since 0.12.0; before, to the nearest whole microsecond, so 30kHz came out at 30.3kHz, and above 1MHz the period became 0: 24MHz on FRDM-MCXC444). The pin's duty is preserved as an absolute pulse width across the change, not as a ratio, so call this *before* `analogWrite()` to set duty at the new rate. `PWM0`-`PWM5` pair up two-to-a-submodule (and A156's `D6`/`D9`) and share the period register within each pair: changing one pin's frequency changes its paired pin's, which keeps its pulse width, and `analogWrite()` on either sets its duty at the shared frequency. Before 0.9.0 `analogWrite()` on the paired pin put its own earlier frequency back — see `PIN_MAPPING_A153.md`/`PIN_MAPPING_N947.md`/`PIN_MAPPING_A156.md`/`PIN_MAPPING_N236.md` |
| `analogReference` | ✅ | No-op — this board's ADC reference voltage is fixed in hardware. Accepts AVR's `DEFAULT`/`INTERNAL`/`EXTERNAL` and the 32-bit cores' `AR_DEFAULT`/`AR_INTERNAL`/`AR_EXTERNAL` (added in v0.7.0) |
| `analogReadResolution` / `analogWriteResolution` | ✅ | 1-16 bit; defaults match classic Arduino (10bit read / 8bit write). `analogWrite()` sets the duty to the nearest tick of the PWM's counter, so every value is a step of its own as long as one period has as many ticks as the resolution has values: 8 bits up to 375kHz on FRDM-MCXA153 and FRDM-MCXA156, about 586kHz on FRDM-MCXN947 and FRDM-MCXN236, and 187.5kHz on FRDM-MCXC444, and at the default 1kHz up to about 15.5 bits (48000 steps; 37500 on FRDM-MCXN947 and FRDM-MCXN236). Above that, neighbouring values share a step. Since 0.12.0: before, the period and duty were kept in whole microseconds, so 8 bits held only up to about 3.9kHz (51 steps at 20kHz), and at 1kHz no resolution gave more than 1001 steps (worked out from the code, not measured). Checked with a logic analyzer on all five boards: at 1kHz and 12 bits, values 1 and 2 give pulses of 240-260ns and 480-500ns |

## Other Digital I/O Helpers

| API | Status | Notes |
|-----|--------|-------|
| `shiftOut` / `shiftIn` | ✅ | Software bit-banged |
| `pulseIn` / `pulseInLong` | ✅ | |
| `random` / `randomSeed` | ✅ | |

## EEPROM

| API | Status | Notes |
|-----|--------|-------|
| `EEPROM.read` / `write` / `update` / `EEPROM[i]` / `get` / `put` / `length` / range-for, `E2END` | ✅ | Added in v0.7.0, as a bundled library with the AVR EEPROM library's interface: `#include <EEPROM.h>`. 1024 bytes, as on UNO R3, kept across resets, power cycles and uploads. They live in the top of the MCU's on-chip flash (16KB on FRDM-MCXA153 and FRDM-MCXA156, 64KB on FRDM-MCXN947 and FRDM-MCXN236), which leaves a sketch 112KB of flash on FRDM-MCXA153 (from v0.13.0, **Tools → EEPROM → None** there gives a sketch that doesn't use EEPROM all 128KB; `#include <EEPROM.h>` then stops the build, and what was kept is lost). FRDM-MCXA156 writes the flash the same way as FRDM-MCXA153, so the figures below for FRDM-MCXA153 apply to it too; FRDM-MCXN236 runs the same code as FRDM-MCXN947 (124-byte units), but its timings below were not measured. A write takes ~0.1-0.5ms; one every ~440 (FRDM-MCXA153) or ~250 (FRDM-MCXN947) takes up to ~6ms / ~11ms, and serial input arriving at full speed during it can be lost (measured at 115200 baud: ~20 / ~60 bytes). `write()` skips a byte that already holds the value, as `update()` does. A reset in the middle of a write leaves every earlier write intact, and that write either done or not if it is up to 12 bytes (FRDM-MCXA153) or 124 (FRDM-MCXN947); a longer `put()` can be left part old, part new (hardware-tested with 1000 watchdog resets on each of the five boards; power loss is not tested). Not for use from an interrupt handler |

## Servo

| API | Status | Notes |
|-----|--------|-------|
| `Servo.attach` / `detach` / `write` / `writeMicroseconds` / `read` / `readMicroseconds` / `attached`, `MIN_PULSE_WIDTH` and the other constants | ⚠️ | Added in v0.10.0, as a bundled library with the official Servo library's interface: `#include <Servo.h>`. Original implementation, not a port of the official library (LGPL 2.1); the build picks it over an installed official Servo, which has no build for this core. **Any digital pin** (since v0.12.0; before, PWM pins only, and `attach()` on another pin stopped the sketch with `panic()`). On a pin with PWM -- `PWM0`-`PWM5`, `D3`/`D5`/`D6`/`D9` on FRDM-MCXA156 and FRDM-MCXN236, and `D3`, `D5`, `D6`, `D9` and `D10` on FRDM-MCXC444, which has no `PWM0`-`PWM5` -- the pulses come from FlexPWM (the TPM on FRDM-MCXC444) at 50Hz, so they don't jitter. On FRDM-MCXC444, `D5`, `D6` and `D9` share one channel, so one of them at a time. On any other pin a timer interrupt raises and lowers the pin, as the official library does on AVR: the servos on such pins get their pulses one after another, every 20ms, or longer when the pulses add up to more (12 servos at 2400us take about 29ms), and other interrupts can make a pulse a few microseconds longer or shorter. A pulse there is at most 20000us. The timer is CTIMER2 (CTIMER3 on FRDM-MCXN947, where `MCXEthernet` has CTIMER2), and TPM2 on FRDM-MCXC444, shared with `analogWrite()` on such pins (since 1.1.0), and interrupts only while such a servo is attached. `attach()` stops the sketch with `panic()` only for a pin that doesn't exist, and returns `INVALID_SERVO` for an object beyond `MAX_SERVOS`, as in the official library. `MAX_SERVOS` is 12, as on UNO R3, for PWM pins and others together (it was the number of PWM pins). The two pins of a FlexPWM submodule share the 50Hz period, as with `analogWriteFrequency()`. Leaves `analogWriteResolution()` alone. Checked by `examples/Arduino_compatible_API/test_Servo` (a PWM pin; one jumper; the board measures its own pulses) and `release_check/13` (`D2` and `D4`, measured on `D3` and `D5`, on all five boards). In v0.10.0 the examples `Sweep` and `Knob` also turned a real SG90 on all five boards, from `PWM0` (`D9` on FRDM-MCXC444); since v0.12.0 they use `D9` on every board, as the official ones do |

## mcxRCServo

| API | Status | Notes |
|-----|--------|-------|
| `SG90` / `FS90R` (`#include <SG90.h>`, `<FS90R.h>`), `position()`, `speed()`, `stop()`, `range()` | ✅ | A bundled library for hobby RC servos on a PWM pin (`analogWrite()`'s pins), developed at [mcxRCServo](https://github.com/teddokano/mcxRCServo). `SG90` (positional) takes `position()`, `FS90R` (continuous rotation) `speed()` and `stop()`; `range()` sets the units: 0.0 to 1.0 for `SG90` and -1.0 to 1.0 for `FS90R` unless changed. Other servos derive from `PositionServo` or `RotationServo` with their pulse timing (constructor: pin, shortest and longest pulse in ms, frequency in Hz, PWM resolution in bits). Examples: `SG90_basic`, `SG90_moves`, `FS90R_rotate` |

## mcxPinState

| API | Status | Notes |
|-----|--------|-------|
| `PinState` (`#include <PinState.h>`), `print(Print &out = Serial)` | ✅ | A bundled debugging aid: a `PinState` object in a sketch records which object holds each pin, and `print()` lists them, with the peripheral each runs on. The printed tables are for people to read and can change in any release. Costs nothing unless a `PinState` is made. See [docs/mcxpinstate_guide.md](docs/mcxpinstate_guide.md) |

## Timer interrupts

UNO R3 has no timer API of its own; sketches call a function from a timer interrupt with the MsTimer2 or TimerOne library. Both are bundled, with those libraries' interfaces, so sketches written for them build unchanged. For several functions, each at a period of its own, the bundled `mcxTicker` takes the interface of the ESP32 and ESP8266 cores' `Ticker`. Original implementations, not ports (MsTimer2 is LGPL 2.1 or later, TimerOne CC BY 3.0); the build picks them over installed copies of those libraries. Checked by `release_check/09` and `examples/Arduino_compatible_API/test_MsTimer2_TimerOne` (no wiring) on all five boards.

| API | Status | Notes |
|-----|--------|-------|
| `MsTimer2::set` / `start` / `stop` | ✅ | Added in v0.12.0: `#include <MsTimer2.h>`. Runs on the core's 1 ms SysTick interrupt (`millis()`'s), so it takes no timer and no pin. As on AVR, `set()` stops a running timer, a period of `0` is taken as 1 ms, and a call missed because the function ran long is made up at the next milliseconds. The function runs at the lowest interrupt priority, so other interrupts, `Serial`'s among them, still run while it does. `MsTimer2::msecs`, `func`, `count`, `overflowing` and `_overflow()` are there as in the library; AVR's `tcnt2` (Timer2's register value) is not. MsTimer2 calls one function at one period; for several, each at a period of its own as mbed's `Ticker` does, its example `MultipleTickers` (File → Examples → MsTimer2) has a small `Ticker` class to copy into a sketch |
| `mcxTicker::attach` / `attach_ms` / `once` / `once_ms` / `detach` / `active` | ⚠️ | Added in v0.12.0: `#include <mcxTicker.h>`. The interface of the `Ticker` in the ESP32 and ESP8266 cores, under the class name `mcxTicker` (other Arduino libraries have a class named `Ticker`): a sketch written for it moves here by changing the `#include` and the class name. Original implementation, not a port. Each object calls its own function, every given time (`attach()` in seconds as a `float`, `attach_ms()`) or once after it (`once()`, `once_ms()`), until `detach()`; `active()` tells whether it still will. Each also takes a function with one argument, a pointer or a value no larger than one; the argument's type comes from the function alone, so `f(int)` takes an `enum` value such as `LEDR`. Any number of objects; an object going out of scope detaches itself. Runs on the core's 1 ms SysTick interrupt, alongside `MsTimer2`, so it takes no timer and no pin, and **times are whole milliseconds** (rounded, at least 1; the ESP cores count microseconds). The first call comes at least the given time after `attach()` (up to 1 ms more), then a period apart; a call that would come while interrupts are off for more than a period is skipped, keeping the timing. The functions run at the lowest interrupt priority, so `Serial` still works inside them, and they may attach or detach any `mcxTicker`, their own included. Don't wait in them for time to pass (on the ESP32 they run in a task, where that is allowed). Checked by `release_check/09` and `examples/Arduino_compatible_API/test_mcxTicker` (no wiring) on all five boards |
| `Timer1.initialize` / `setPeriod` / `start` / `stop` / `restart` / `resume` / `attachInterrupt` / `detachInterrupt` | ⚠️ | Added in v0.12.0: `#include <TimerOne.h>`. Runs on CTIMER1 on the MCX boards (12 MHz, from the same oscillator as the core clock, so the periods agree with `millis()` and `micros()`; up to about 357 s, against about 8.4 s on UNO R3) and on PIT channel 1 on FRDM-MCXC444 (the 24 MHz bus clock; up to about 178 s). A longer period is cut to the longest. As on AVR, `setPeriod()` also starts a stopped timer, `resume()` goes on with the rest of the period, and a period that ended while nothing was attached is called for as soon as something is. On FRDM-MCXC444, a `setPeriod()` while it runs counts the new period from then. The function runs at the lowest interrupt priority, as `MsTimer2`'s; on FRDM-MCXC444, `tone()`'s channel of the PIT shares its interrupt, and moves to that priority too. **No PWM functions**: `pwm()`, `setPwmDuty()` and `disablePwm()` stop the build (`use of deleted function`); on AVR they drive pins 9 and 10 from Timer1, which have no counterpart here. Use `analogWrite()` and `analogWriteFrequency()` on the PWM pins |

## Watchdog

The watchdog resets the board when the sketch stops feeding it, with avr-libc's `<avr/wdt.h>` or the UNO R4's `WDT` library (bundled). Both run on the same watchdog: the WWDT on FRDM-MCXA153, FRDM-MCXA156, FRDM-MCXN947 and FRDM-MCXN236, set to the time asked for; on FRDM-MCXC444, the core's 1 ms SysTick interrupt resets the board (a software reset) once the time has passed since the last feed, with the COP, left on at its reset setting of 1024 ms, as the backstop for when interrupts stop. `examples/release_check/0A_watchdog` and `examples/Arduino_compatible_API/test_watchdog` (no wiring) check a watchdog reset, `wdt_disable()`, a `panic()` while enabled, and `MCUSR`.

| API | Status | Notes |
|-----|--------|-------|
| `<avr/wdt.h>`: `wdt_enable(WDTO_15MS` … `WDTO_8S)` / `wdt_reset` / `wdt_disable`, `MCUSR` with `WDRF` / `PORF` / `EXTRF` / `BORF` | ⚠️ | Added in v0.13.0. The times are exact on every board (15 ms is 15 ms; AVR's are approximate). On FRDM-MCXC444 the reset comes within 1 ms of the time while interrupts run; a hang with interrupts off, or a HardFault, is reset by the COP within 1024 ms, which can be sooner than a longer time asked for. **The watchdog can't be stopped once started** (no board's hardware can stop it): `wdt_disable()` stops it resetting the board, and the core feeds it from then on. While it is enabled, `panic()` and a HardFault (which ends in `panic()`) end in a watchdog reset, after their message goes out; after `wdt_disable()` they stop as they do without a watchdog. The watchdog doesn't count while a debugger halts the board. `MCUSR` holds the cause of the last reset only (on AVR the flags add up over resets until cleared); `MCUSR = 0;` and `MCUSR & _BV(WDRF)` work as on AVR, and writing it changes only this copy. On FRDM-MCXC444, a sketch that includes `<avr/wdt.h>` (or `WDT.h`) has the COP running from reset, fed by the core, so keeping interrupts off for a second or more resets the board, watchdog enabled or not; other sketches have the COP off, as before |
| `WDT.begin` / `refresh` / `getTimeout` / `getCounter` (UNO R4's `WDT` library) | ⚠️ | Added in v0.13.0: `#include <WDT.h>`, a bundled library with the UNO R4's interface, on the same watchdog as `<avr/wdt.h>` (above). As on the UNO R4, `begin(ms)` works once and returns 1 (a second call changes nothing), and there is no way to stop the watchdog. `begin()` takes 1 to 67108 ms (the UNO R4's 1 to 5592 ms) and returns 0 outside it. `getCounter()` returns the milliseconds left, where the UNO R4's returns its hardware's count. The UNO R4's `begin(wdt_cfg_t)` (its FSP configuration) is not there |

## Ethernet

Two ways, both with the official Ethernet library's interface:

| API | Status | Notes |
|-----|--------|-------|
| `Ethernet` / `EthernetClient` / `EthernetServer` / `EthernetUDP` on FRDM-MCXN947's on-board Ethernet | ✅ | Added in v0.11.0, as the bundled library `MCXEthernet`, for the on-board Ethernet (ENET and a LAN8741A PHY): `#include <MCXEthernet.h>` in place of `<Ethernet.h>`. Original implementation with the official Ethernet library's interface (not a port of it), on lwIP 2.2.1; the official library's 13 examples build with only that `#include` changed, and 12 of them have been run on the board (not `BarometricPressureWebServer`, which needs an SCP1000 sensor). The header has its own name so that the official library (W5x00 shields) stays usable on every board, so the two can't be in one sketch. lwIP runs in a 1 ms CTIMER2 interrupt, so connections are served while the sketch is busy, as by a W5x00. `begin()` with no MAC address makes one from the chip's ID; `maintain()` returns 0, as lwIP renews the lease itself; `hardwareStatus()` gives `EthernetMCXENET`. On the other boards `MCXEthernet` stops the build; the official library is the one to use there. Checked on the board with `release_check/25_ethernet_pc_N947` (a PC on the same network runs its `pc_check.py`) and the library's examples. See [its README](hardware/nxp/mcx/libraries/MCXEthernet/README.md) for the differences in full, and [PIN_MAPPING_N947.md](PIN_MAPPING_N947.md) for the pins (`D5` is also the PHY's MDIO line) |
| `Ethernet` / `EthernetClient` / `EthernetServer` / `EthernetUDP` on any of the five boards | ✅ (with a W5500 module) | The official Ethernet library (2.0.2, from the Library Manager), unchanged, with a WIZnet W5500 module on `SPI`: `MOSI` `D11`, `MISO` `D12`, `SCLK` `D13`, chip select `D10` and reset `D8`, the same on every board. Checked on all five boards with `release_check/26_ethernet_w5500_external_module` (optional; the same PC script as `release_check/25`) and the library's examples. See the Ethernet 2.0.2 row of [Third-party libraries](#third-party-libraries) for what was run and the differences (`stop()` straight after a write takes about 200 ms) |

Notes on what neither of them has. None of these is in the official
Ethernet library either:

- **TLS** (HTTPS, MQTT over TLS): lwIP is built without its TLS layer (no `altcp_tls`, no mbedTLS), and the W5x00 chips have none. A TLS library that wraps a `Client` has not been tried
- **IPv6**: `MCXEthernet` builds lwIP for IPv4 only, and the W5x00 chips are IPv4 only. `IPAddress` holds an IPv6 address, as in ArduinoCore-API, but `MCXEthernet`'s `EthernetClient::connect()` and `EthernetUDP::beginPacket()` return `0` for one (`release_check/25`)
- **Sending a ping**: both answer pings (lwIP on FRDM-MCXN947, the W5x00 chip itself)
- **Wi-Fi** (`WiFi.h`): none of the five boards has a radio, and no Wi-Fi library comes with the core. A Wi-Fi module on a serial port or SPI has not been tried

## String, Print & Stream

| API | Status | Notes |
|-----|--------|-------|
| `String` class | ✅ | Original implementation (not a WString port); concatenation (including `long long`/`unsigned long long`, and `F("...")`), `substring`/`indexOf`/`replace`, `lastIndexOf` (also from an index, since v0.14.0), range-based `for` (`begin()`/`end()`, since v0.14.0), `toInt`/`toFloat`, `getBytes`/`toCharArray`, free `operator+` for all numeric types and `F("...")`, etc. `reserve()` is a no-op (always allocates exact-fit). `String(double, decimalPlaces)` rounds, as on other cores (it truncated before v0.7.0), and prints large values in full. Unlike ArduinoCore-avr/-API, `String(5.0, 0)` is `"5"`, not `" 5"`: they pad to `decimalPlaces + 2` characters. `String(n, base)` writes a negative number in any base but `DEC` as its two's complement, as ArduinoCore-API does (`String(-5, BIN)` is 32 bits, `11111111111111111111111111111011`; since v0.11.0, before which it was `-101` in the bases other than 8 and 16), with digits past 9 in lower case |
| `Print` / `Stream` abstract base classes | ✅ | Added in v0.2.1. Original implementation (not a port of ArduinoCore-avr/API's LGPL 2.1 `Print`/`Stream`), matching the real class hierarchy: any class can inherit `Print` directly (no hardware/pins required) and get every `print()`/`println()` overload for free by implementing just `write(uint8_t)`; `Stream` adds `available()`/`read()`/`peek()` plus the polled `find`/`parseInt`/`readBytes`/etc. helpers. `SerialClass` (`Serial`/`Serial1`) derives from both, and since v0.7.0 so does `TwoWire` (`Wire`). `print()`/`println()` return `size_t` (bytes written), matching real Arduino. Since v0.7.0 `Print` also has a virtual `flush()` that does nothing unless overridden, and `Stream` has the `uint8_t*` forms of `readBytes()`/`readBytesUntil()`, as in ArduinoCore-API. Since v0.11.0 `print(n, HEX)` writes upper case (`FF`), as AVR's does, as do the digits past 9 in other bases; it wrote lower case before. `String(n, HEX)` stays lower case, as AVR's does. Also since v0.11.0, as on AVR: a negative number in any base but `DEC` is written as its two's complement (`print(-1, 3)` is `102002022201221111210`; it was `-1` in bases other than 2, 8 and 16), and `print(n, 0)` writes `n` as one byte (it wrote `n` in decimal) |
| `Printable` interface | ✅ | `Print::print`/`println` accept any class implementing `size_t printTo(Print&) const`. Now that `print()`/`println()` return real `size_t` byte counts, the common third-party idiom `size_t n = 0; n += p.print(x); ...; return n;` inside `printTo()` works as written (this previously required a workaround before the `Print`/`Stream` refactor) |
| `Print::setWriteError` / `getWriteError` / `clearWriteError` | ✅ | Matches ArduinoCore-API's placement/signatures (`setWriteError` is `protected`, for a derived class to call internally; `getWriteError`/`clearWriteError` are `public`). Needed by third-party libraries that derive from `Print` and track write failures this way (e.g. the official `SD` library's `SdFile`/`File`) — fixes [#3](https://github.com/teddokano/mcx-arduino-core/issues/3) |
| `PROGMEM` / `pgm_read_byte`/`_word`/`_dword`/`_float`/`_ptr` / `PSTR` | ✅ | No-ops — flash and RAM share one address space on this Cortex-M target, unlike AVR's Harvard split. Declared for sketch/library compatibility only |
| `<avr/pgmspace.h>`: `pgm_read_*_near`/`_far`, `pgm_read_qword`, `pgm_get_far_address`, `PGM_VOID_P`, the `prog_char` family, and the `_P`/`_PF` functions (`strcpy_P`, `memcpy_P`, `strlen_P`, `sprintf_P`, ...) | ✅ | Added in v0.10.0, as macros, as in avr-libc (so a library's `#ifndef pgm_read_byte_near` sees them). Each is the plain read or the ordinary function, since flash is ordinary memory here. `Arduino.h` includes `<avr/pgmspace.h>`, as AVR's does; as on AVR, a sketch using the `printf_P` family includes `<stdio.h>` itself. The multi-byte reads work at any address, as on AVR, where code reads words from odd offsets of byte tables. `pgm_read_ptr()` now gives `void *`, as in avr-libc (before v0.10.0 it gave `const void *`). Needed by libraries such as PubSubClient. Checked by `examples/Arduino_compatible_API/test_avr_pgmspace` |
| `F("...")` / `__FlashStringHelper` | ✅ | Works with `Serial.print`/`println` and `String` (construct/concat) |
| `Client` / `Server` / `UDP` / `IPAddress` (`Client.h`, `Server.h`, `Udp.h`, `IPAddress.h`) | ✅ | Added in v0.10.0. Original implementation of ArduinoCore-API's network base classes (not a port of its LGPL 2.1 source), with the same virtual functions, so libraries built on them compile: the official `Ethernet` library (W5x00 shields) and libraries that take a `Client&` (PubSubClient, ArduinoJson's Ethernet examples). As on AVR, `Arduino.h` doesn't include them; a sketch or library includes the header it uses. `IPAddress` holds IPv4 or IPv6 (`type()`), as in ArduinoCore-API. `toString()` gives the same text as `print()`: for IPv6 that is the RFC 5952 short form (`fe80::1`), where ArduinoCore-API's `toString()` writes all 8 groups. `fromString()` leaves the address unchanged when the text isn't an address. The names are also available as `arduino::IPAddress` and so on, for code written for ArduinoCore-API cores. Checked by `examples/Arduino_compatible_API/test_network_base_classes` (no wiring), which derives in-memory classes from them. From v0.11.0 the bundled `MCXEthernet` builds on them for FRDM-MCXN947's on-board Ethernet (see [Ethernet](#ethernet)) |

## Build options (Tools and Sketch menus)

| Option | Status | Notes |
|-----|--------|-------|
| **Tools → Optimize** | ✅ | Added in v0.13.0, on every board. **Faster (-O2)**, the default and what every release before built with, or **Smaller (-Os)**: 1-11% less flash (FRDM-MCXA153: `hello_world` 39.8KB → 38.7KB, `release_check/01` 71.7KB → 64.1KB), a little slower. With arduino-cli: `--fqbn nxp:mcx:frdm_mcxa153:opt=os` |
| **Tools → EEPROM** | ✅ FRDM-MCXA153 | Added in v0.13.0, on FRDM-MCXA153 only, which has the least flash. **1KB** (the default): the `EEPROM` library keeps the top 16KB, and a sketch has 112KB. **None**: a sketch has all 128KB, and `#include <EEPROM.h>` stops the build. Switching to None and uploading a sketch that grows into the top 16KB loses what EEPROM kept; back on 1KB, `EEPROM` starts empty. With arduino-cli: `:eeprom=off` |
| **Tools → Upload method** | ✅ A153, A156 / ⚠️ N947, N236 / — C444 | Added in v0.13.0. **probe-rs** ([probe.rs](https://probe.rs); the default on A153, A156, N947 and, from v0.14.0, N236) or **LinkServer**. Boards Manager installs probe-rs with the package (also found at `MCX_PROBE_RS`, on PATH, in `~/.cargo/bin` or in Homebrew's directory), for both Upload and Debug. probe-rs writes sketches of any size on FRDM-MCXA153, where LinkServer 26.9.130 stops at 32KB (26.12.162 mends it). With several boards connected, the selected port picks the board to write; for debugging, the probe whose name has the board's (as with LinkServer). Checked on Windows and Linux too (since v0.13.0), and in detail on macOS, with all four boards connected at once: on FRDM-MCXA153 and FRDM-MCXA156, uploading and debugging work (also from Arduino IDE 2's buttons: Upload on FRDM-MCXA153, and Debug on FRDM-MCXA153, FRDM-MCXA156 and FRDM-MCXN947). With the bundled probe-rs 0.32.0, FRDM-MCXN947 now and then fails a reset-and-halt when a sketch is running, so an upload tries up to twice more by itself and a debug session once more, and FRDM-MCXN236 uploads but can't be debugged (gdb's `load` fails; the Debug button stops with a message saying to choose LinkServer); both work with probe-rs's development version, so a later probe-rs release may mend them. FRDM-MCXC444 has LinkServer only: probe-rs doesn't know its chip. Right after an upload with probe-rs, FRDM-MCXA153 and FRDM-MCXA156 start the sketch about 100ms later than after a LinkServer upload: probe-rs halts the core then, as part of its reset, and lets it go losing the state of an IT block, and the core waits for it before the sketch runs (since v0.14.0; before, the sketch stood still for 4 to 8ms then, and could run up to four instructions it should have skipped). Power-on and the RESET button don't wait; a debug session waits 250ms once. probe-rs runs the SWD clock at 4MHz (its own default is 1MHz), so an upload takes about as long as LinkServer's; `PROBE_RS_SPEED` (in kHz) changes it. probe-rs reads the flash back after writing it only when Arduino IDE's **Verify code after upload** is on (off by default; `arduino-cli upload --verify`), which adds about 2s. With arduino-cli: `:upload_method=probe_rs` or `:upload_method=linkserver` |
| **Sketch → Optimize for Debugging** | ✅ | From v0.13.0 it builds with `-Og`, which keeps variables and the order of the source lines for the debugger, in place of Tools → Optimize's choice (before, it changed nothing). Debug information (`-g3`) is in every build either way. With arduino-cli: `--optimize-for-debug` |

## Third-party libraries

The regression check (from v0.11.0) builds the examples of these libraries,
at a pinned version (`.github/third_party/libraries.txt`), on every board.
Building is what is checked; running them on a board is noted where it was
done.

| Library | Builds | Notes |
|---|---|---|
| ArduinoJson 7.4.3 | ✅ | |
| LiquidCrystal 1.0.7 | ✅ | |
| DHT sensor library 1.4.7 | ✅ | Times the sensor's pulses with `digitalRead()` (its AVR-only register path is left out), and `microsecondsToClockCycles()` from this core. Not run on a board |
| Adafruit NeoPixel 1.15.6 | ✅ (except the BLE examples) | **Builds but sends nothing** as released: `show()` picks its signal code by chip, and has none for this core, so it does nothing, with no error or warning. Code for this core is offered to Adafruit ([adafruit/Adafruit_NeoPixel#476](https://github.com/adafruit/Adafruit_NeoPixel/pull/476), not merged yet). Until it is, the [branch it comes from](https://github.com/teddokano/Adafruit_NeoPixel/archive/refs/heads/mcx-arduino-core.zip) can be installed with **Sketch → Include Library → Add .ZIP Library...**; uninstall the Library Manager copy first, as with both installed the IDE may pick that one. With it, an 8-pixel WS2812B stick lit correctly on all five boards, and a 60-pixel SK6812 strip on 5.0 V on FRDM-MCXN236 and FRDM-MCXC444, driven straight from the 3.3 V pin. `show()` keeps interrupts off while it sends, about 30 µs a pixel at 800 kHz, so with more than about 34 pixels each `show()` loses `millis()` ticks (about one with 60 pixels). The BLE examples also need a BLE library and radio |
| OneWire 2.3.8 | ✅ | Runs in its "fallback mode" (it warns so when built): it doesn't know this core, so it moves the pin with `pinMode()`, `digitalWrite()` and `digitalRead()` instead of the GPIO registers. Whether that keeps 1-Wire's microsecond timing has not been checked on a board |
| Adafruit BusIO 1.17.4 | ✅ (except 2 examples on FRDM-MCXC444) | `genericdevice_uartregtest` and `genericdevice_uarttest` use `Serial1`, which FRDM-MCXC444 doesn't have. Moves its pins through this core's `portOutputRegister()` / `portInputRegister()` (its "fast pin I/O" for Arm chips) |
| Adafruit Unified Sensor 1.1.15 | ✅ (except `sensortest`) | `sensortest` needs the Adafruit_ADXL343 library |
| Ethernet 2.0.2 | ✅ | The official library, for W5x00 shields. Run on FRDM-MCXA153 with a W5500 module (`SPI` on `D11`-`D13`, chip select on `D10`; the examples don't drive the module's RST, which the wiring puts on `D8`): 12 of its 13 examples work, with only their fixed addresses changed for the network and `WebServer`'s `analogRead()` loop cut to the pins with an ADC (`A0`-`A3` on FRDM-MCXA153); `BarometricPressureWebServer` needs an SCP1000 sensor and was not run. On FRDM-MCXA156, FRDM-MCXN236, FRDM-MCXC444 and FRDM-MCXN947, wired the same way, `DhcpAddressPrinter`, `WebClient`, `WebServer` (unchanged but for the address on the first three, whose `A0`-`A5` all read, FRDM-MCXN236's `A3` as `-1`; from `A2` on FRDM-MCXN947, whose `A0`/`A1` have no ADC) and `ChatServer` work. On FRDM-MCXN947 the official library and the bundled `MCXEthernet` can't be in one sketch (they share the class names), and `D10` is also the green LED, so it flickers with the chip select. Its chip select is `D10` by default (this core's `PIN_SPI_SS`), as on UNO R3, moved with `digitalWrite()`. `EthernetClient::stop()` waits for the W5500 to close the connection: called straight after a `write()`, it took about 200 ms (the W5500's retransmission time), and after several small `print()`s it sometimes ran past the library's 1 s, after which the library drops the socket without a FIN and the peer waits for its own timeout. A few milliseconds between the last write and `stop()` avoided both. Its examples also build for FRDM-MCXN947's on-board Ethernet on `MCXEthernet`, and 12 of them have been run that way (see [Ethernet](#ethernet)) |
| PubSubClient 2.8 | ✅ (except 3 examples) | Two examples are for the ESP8266, and `mqtt_stream` needs the SRAM library. Run on FRDM-MCXN947 with a mosquitto 2.1 broker, both on `MCXEthernet` (`#include <MCXEthernet.h>` in place of `<Ethernet.h>`) and on the official Ethernet library with a W5500 module: `mqtt_basic`, `mqtt_auth`, `mqtt_publish_in_callback` (payloads of 1-240 bytes came back; past the library's 256-byte buffer they are dropped, as it is written to) and `mqtt_reconnect_nonblocking` (it connected again within 5 s of the broker coming back) work, with only their addresses changed. On the official library, `Ethernet.begin(mac, ip)` with a fixed address starts the local ports at 49153 at every boot (only the DHCP `begin()` mixes in `micros()`), so when the board connects again right after a reset, while the broker still holds the old connection from that port, the first `connect()` fails after about 1 s and the next one works; `mqtt_auth` tries only once. `MCXEthernet` starts from a random port |
| Keyboard 1.0.7, Mouse 1.0.1 | ✅ | Run on every board (above) |
| MIDIUSB 1.0.5 | ✅ | Its examples, on the bundled `MIDIUSB` (above) |
| SD 1.3.0 | ✅ | The examples of `Waveshare_TFT_Touch` (`release_check/23`) run it on every board |

## Compatibility Macros

| API | Status | Notes |
|-----|--------|-------|
| Math constants / compat macros | ✅ | `PI`, `min`/`max`, `bitRead`/`bitWrite`, `map`, etc. (UNO R3/R4 compatible) |
| `word(h, l)` / `makeWord` / `_BV` | ✅ | Added in v0.7.0. `word(...)` is a function-like macro, as on AVR, so `word` still works as a type name |
| `itoa` / `utoa` / `ltoa` / `ultoa` / `dtostrf` | ✅ | Added in v0.7.0, with avr-libc's signatures. `int` and `long` are both 32 bits here, so negative values in a non-decimal base come out 32 bits wide (`itoa(-1, s, 16)` is `"ffffffff"`, not AVR's `"ffff"`). `dtostrf` rounds, and a negative width left-aligns, as on AVR |
| `strlcpy` / `strlcat` / `strdup` / `strndup` / `strtok_r` / `strnlen` / `strsep` / `memccpy` / `memmem` / `strcasestr` | ✅ | Added in v0.7.0: avr-libc has them, and newlib does too but hides them under this core's `-std=c++20`, so `Arduino.h` declares them. Other BSD/POSIX names stay hidden, so a sketch can still have globals named `index` or `y0`/`y1`, as on AVR |
| `M_PI`, `M_E`, `M_LN2`, `M_SQRT2` and the other `M_` constants | ✅ | Added in v0.7.0, for the same reason. Same values as newlib's |
| `BitOrder` with `LSBFIRST` / `MSBFIRST` | ✅ | A real enum since v0.7.0, as in ArduinoCore-API, so libraries can overload on it (Adafruit BusIO does). `LSBFIRST`/`MSBFIRST` are no longer macros, so `#ifdef MSBFIRST` is false, as on UNO R4 |
| `yield` | ✅ | No-op — no cooperative scheduler on this core |
| Character functions (`isAlpha`, `isDigit`, `isSpace`, etc.) | ✅ | Thin wrappers over `<cctype>` |
| `ARDUINO` version macro | ✅ | Defined as `10819` via `platform.txt`, for libraries that gate on `#if ARDUINO >= 100` etc. |
| `ARDUINO_ARCH_MCX` / `ARDUINO_FRDM_MCXA153` / `ARDUINO_FRDM_MCXN947` / `ARDUINO_FRDM_MCXA156` / `ARDUINO_FRDM_MCXN236` / `ARDUINO_FRDM_MCXC444` | ✅ | Defined via `platform.txt` (the board-specific one derived from `boards.txt`'s `build.board`, so only the macro matching the currently-selected board is defined) |
| `static` objects inside a function | ✅ | Since 0.9.1, made the first time the function runs, as on AVR: C++ is built with `-fno-threadsafe-statics`, as AVR's core does. Before, one made at run time (an object with a constructor, or a value set from a function call) failed to link with "undefined reference to `__cxa_guard_acquire`". As on AVR, nothing guards against an interrupt that reaches the same function while the object is being made |
| `MCX_ARDUINO_CORE_VERSION_MAJOR/_MINOR/_PATCH`, `MCX_ARDUINO_CORE_VERSION`, `MCX_ARDUINO_CORE_VERSION_VAL()`, `MCX_ARDUINO_CORE_VERSION_STR` | ✅ | This package's own release version (unrelated to `ARDUINO`, which is the Arduino API level) — `mcx_arduino_core_version.h`, included from `Arduino.h`. `MCX_ARDUINO_CORE_VERSION` packs major/minor/patch into one integer for `#if MCX_ARDUINO_CORE_VERSION >= MCX_ARDUINO_CORE_VERSION_VAL(1, 0, 0)`-style compile-time gating |
