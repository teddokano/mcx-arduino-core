# Bundled libraries

English | [日本語](bundled_libraries.ja.md)

mcx-arduino-core comes with fourteen libraries. They install with the board package, so
there is nothing to add in the Library Manager: `#include` the header and use it. This
guide picks up where the [tutorial](../TUTORIAL.md) ends. It says what each library is
for, shows a short sketch, and lists what to know on these boards. The full API of
each is in [API_COMPATIBILITY.md](../API_COMPATIBILITY.md) and the library's own README,
and every library's examples are under **File → Examples** in the IDE, in the
library's name. (`mcxBoardCheck`, listed there too, is only a sketch that
[tries the board](troubleshooting.md#check-that-the-board-works).)

`Servo`, `SoftwareSerial`, `OneWire`, `MsTimer2`, `TimerOne` and `WDT` have the same names and interfaces as the
libraries sketches for UNO R3 and R4 already use, so those sketches build unchanged. If one of
those libraries is installed from the Library Manager too, the build picks the
bundled one, which is the one written for these boards.

## Which one to use

| To do this | Use | Header |
|---|---|---|
| Call a function every given time, several of them, or once after a delay | `mcxTicker` | `<mcxTicker.h>` |
| Call one function every few milliseconds, as an AVR sketch with MsTimer2 does | `MsTimer2` | `<MsTimer2.h>` |
| Call one function at a period finer than a millisecond | `TimerOne` | `<TimerOne.h>` |
| Turn a hobby RC servo, from any digital pin | `Servo` | `<Servo.h>` |
| Turn an SG90 or a continuous-rotation FS90R, in degrees or speed | `mcxRCServo` | `<SG90.h>`, `<FS90R.h>` |
| Keep settings or counts across resets and uploads | `EEPROM` | `<EEPROM.h>` |
| Talk to a serial device on any two pins, as on UNO R3 | `SoftwareSerial` | `<SoftwareSerial.h>` |
| Read a DS18B20 temperature sensor, or another 1-Wire device | `OneWire` | `<OneWire.h>` |
| Use FRDM-MCXN947's on-board Ethernet | `MCXEthernet` | `<MCXEthernet.h>` |
| Reset the board when the sketch stops, as the UNO R4's WDT library does | `WDT` | `<WDT.h>` |
| Make the board a USB keyboard or mouse, with the official `Keyboard` and `Mouse` libraries | `HID` | `<Keyboard.h>`, `<Mouse.h>` |
| Make the board a USB MIDI device | `MIDIUSB` | `<MIDIUSB.h>` |
| Keep files, and give them to the computer on a USB drive | `UsbDrive` | `<UsbDrive.h>` |
| Find what holds a pin, when two features fight over one | `mcxPinState` | `<PinState.h>` |

## Calling a function on a timer

The three timer libraries call a function of yours from an interrupt. That function
cuts into `loop()` wherever it happens to be, so keep it short: set a flag, count, or
toggle a pin, and leave the slow work (printing a lot, `delay()`, talking to a sensor)
to `loop()`. A variable that both sides use should be `volatile`. The functions run at
the lowest interrupt priority, so `Serial` and the other interrupts still work while
one runs.

### `mcxTicker`: any number of functions

Each `mcxTicker` object calls its own function, either every given time (`attach()`
in seconds, `attach_ms()` in milliseconds) or once after it (`once()`, `once_ms()`).
Make as many objects as you need:

```cpp
#include <Arduino.h>
#include <mcxTicker.h>

mcxTicker blinker;
mcxTicker reporter;
volatile bool report_due = false;

void blink() {
  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
}

void report() {
  report_due = true;  // printing is left to loop()
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  blinker.attach_ms(250, blink);
  reporter.attach(2.0, report);
}

void loop() {
  if (report_due) {
    report_due = false;
    Serial.println(millis());
  }
}
```

It runs on the core's 1 ms tick, the one `millis()` counts, so it takes no timer and
no pin, and times are whole milliseconds. `detach()` stops an object, and `active()`
tells whether it will still call. Each method also comes in a form that passes one
argument to the function (`blinker.attach_ms(250, toggle, LEDR)` calls `toggle(LEDR)`).
This is the interface of the `Ticker` in the ESP32 and ESP8266 cores, under the class
name `mcxTicker`: a sketch written for one of those moves here by changing the
`#include` and the class name. Examples: `Blink`, `ArgumentAndOnce`.

### `MsTimer2`: one function, every given milliseconds

```cpp
#include <Arduino.h>
#include <MsTimer2.h>

void blink() {
  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  MsTimer2::set(500, blink);  // every 500 ms
  MsTimer2::start();
}

void loop() {
}
```

The interface of the MsTimer2 library for AVR, on the same 1 ms tick as `mcxTicker`,
so it too takes no timer and no pin. Use it when a sketch written for UNO uses it;
for new sketches `mcxTicker` does the same and more. Examples: `BlinkEvery500ms`, and
`MultipleTickers`, which builds several periods on its one timer.

### `TimerOne`: one function, every given microseconds

```cpp
#include <Arduino.h>
#include <TimerOne.h>

void blink() {
  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Timer1.initialize(150000);  // every 150000 us
  Timer1.attachInterrupt(blink);
}

void loop() {
}
```

The interface of the TimerOne library for AVR, for periods finer than a millisecond
or not a whole number of them. It takes CTIMER1 on the MCX boards and channel 1 of
the PIT on FRDM-MCXC444. Its PWM functions (`pwm()`, `setPwmDuty()`, `disablePwm()`)
are not there and stop the build: use `analogWrite()` and `analogWriteFrequency()`
instead. Example: `BlinkEvery150ms`.

## Servos

### `Servo`: the official library's interface

```cpp
#include <Arduino.h>
#include <Servo.h>

Servo servo;

void setup() {
  servo.attach(D9);
}

void loop() {
  servo.write(0);    // degrees, 0 to 180
  delay(1000);
  servo.write(180);
  delay(1000);
}
```

Any digital pin works, up to 12 servos. On a PWM pin the PWM hardware makes the
pulses, steady to the clock; on another pin a timer interrupt raises and lowers the
pin, as the official library does on UNO, and other interrupts can move a pulse
edge by a few microseconds. Which pins have PWM is in each board's pin mapping
(`PIN_MAPPING_*.md`). A PWM pin's partner in the same FlexPWM submodule runs at the
servo's 50 Hz too, if you `analogWrite()` it. The timer for the other pins is CTIMER2,
CTIMER3 on FRDM-MCXN947 (where `MCXEthernet` uses CTIMER2), and TPM2 on FRDM-MCXC444;
`analogWrite()` uses it too, on such pins, and both can run at once. Examples: `Sweep`, and `Knob`, which
follows a potentiometer on `A2`.

Power the servo from its own 5 V supply, with its ground tied to the board's, when
it is larger than an SG90 or when several move at once: a servo starting up can pull
more current than the board's USB can give.

### `mcxRCServo`: SG90 and FS90R

```cpp
#include <Arduino.h>
#include <SG90.h>

#if defined(FRDM_MCXC444)
#define SERVO_PIN D3  // FRDM-MCXC444 has no PWM0
#else
#define SERVO_PIN PWM0
#endif

SG90 servo(SERVO_PIN);

void setup() {
  servo.range(-90, 90);  // work in degrees, centered on 0
}

void loop() {
  servo.position(90);
  delay(500);
  servo.position(-90);
  delay(500);
}
```

Classes for two servos, with each one's pulse timing from its datasheet: `SG90`
(positional) and `FS90R` (continuous rotation, `speed(-1.0 ... 1.0)` and `stop()`).
It needs a PWM pin, and sets that pin's FlexPWM submodule (the TPM on FRDM-MCXC444) to
50 Hz. See its [README](../hardware/nxp/mcx/libraries/mcxRCServo/README.md) for the
pins on each board. Examples: `SG90_basic`, `SG90_moves`, `FS90R_rotate`.

## `EEPROM`: data that outlives a reset

1024 bytes with the interface of the AVR EEPROM library (`read()`, `write()`,
`update()`, `get()`, `put()`, `EEPROM[i]`), kept in the top of the on-chip flash
across resets, power cycles and uploads.
[More sketches](more_sketches.md#keeping-data-across-resets-eeprom) has a sketch that counts
how many times the board has started; what a write costs is in
[API_COMPATIBILITY](../API_COMPATIBILITY.md#eeprom). Write when something
changes, not on every pass through `loop()`. Example: `EEPROM_settings`.

## `SoftwareSerial`: a serial port on any two pins

The interface of the library that comes with the AVR boards, for a sketch written with it,
or for one serial device more than the board has ports for. Where `Serial1` is free, use
that: it is hardware, and loses nothing however busy the sketch is.

```cpp
#include <Arduino.h>
#include <SoftwareSerial.h>

SoftwareSerial device(10, 11);  // RX, TX

void setup() {
  Serial.begin(115200);
  device.begin(9600);
}

void loop() {
  if (device.available())
    Serial.write(device.read());
  if (Serial.available())
    device.write(Serial.read());
}
```

Connect the device's TX to `D10` and its RX to `D11`, and GND to GND. **The pins take 3.3V
only**: a device that sends at 5V needs a level shifter or a voltage divider on `D10`.

- **Speed**: up to 19200 on every board, also while `Servo`, `tone()` and `analogWrite()` on
  pins without PWM run. 38400 works too, as long as none of those runs at the same time.
  Faster than that, use `Serial1`
- **RX pin**: any digital pin, except that FRDM-MCXC444 has no interrupt on `D6`, `D7`, `D18`, `D19`
  and `A0`-`A3`. `begin()` stops the sketch with a message there
- As on UNO R3, only one `SoftwareSerial` receives at a time: the last one that `begin()` or
  `listen()` was called for. 63 bytes wait to be read; `overflow()` says that more came
- Unlike on UNO R3, interrupts stay on while it sends, so `millis()` keeps time, and it can
  receive and send at once
- What arrives while interrupts are off is lost or garbled: during an `EEPROM` or `UsbDrive`
  write, or while a NeoPixel strip is set
- 8 data bits, no parity, 1 stop bit

Example: `SoftwareSerialExample`.

## `OneWire`: DS18B20 and other 1-Wire devices

Paul Stoffregen's OneWire library, with code for these boards added: the one in the Library Manager
builds, but reads each bit here later than 1-Wire allows: it works with some sensors, not surely with all. Libraries that use it, such as DallasTemperature,
get this one.

Wire the sensor's VDD to `3V3` (not 5V: the pins are 3.3V), GND to GND, and DQ to a digital pin, with a
4.7kohm resistor between DQ and `3V3`. This prints the ROM code of each device on the line:

```cpp
#include <Arduino.h>
#include <OneWire.h>

OneWire line(2);

void setup() {
  Serial.begin(115200);
}

void loop() {
  uint8_t rom[8];

  while (line.search(rom)) {
    for (int i = 0; i < 8; i++)
      Serial.printf("%02X ", rom[i]);
    Serial.println();
  }
  line.reset_search();
  delay(1000);
}
```

Interrupts are off for up to about 70us at a time, for each bit.

Example: `DS18x20_Temperature` (set its pin, 10, to yours).

## `MCXEthernet`: FRDM-MCXN947's on-board Ethernet

The official Ethernet library's classes (`Ethernet`, `EthernetClient`,
`EthernetServer`, `EthernetUDP`) on the board's own RJ45 port, through lwIP:
`#include <MCXEthernet.h>` in place of `<Ethernet.h>`, and the rest of a sketch for the
official library stays as it is. FRDM-MCXN947 only. On any of the five boards, the
official Ethernet library works with a WIZnet W5500 module instead.
[More sketches](more_sketches.md#ethernet) starts there, and the library's
[README](../hardware/nxp/mcx/libraries/MCXEthernet/README.md) has what is supported
and what is not (no TLS, IPv6 or Wi-Fi). Examples: `DhcpAddress_N947`,
`WebServerLed_N947`, `UdpEcho_N947`, `HttpGet_N947`, `NtpClock_N947`,
`WebTemperature_N947`, `WebButtonsRgb_N947`, `WebTemperatureGraph_N947`,
`WebColorPicker_N947`.

## `WDT`: reset the board when the sketch stops

The watchdog, with the interface of the UNO R4's WDT library: `WDT.begin(ms)` starts
it, and the sketch calls `WDT.refresh()` more often than that; if it stops, the
board resets. avr-libc's `<avr/wdt.h>` (`wdt_enable(WDTO_2S)`, `wdt_reset()`,
`MCUSR & _BV(WDRF)`) is in the core and runs on the same watchdog, for sketches
written for UNO R3.

```cpp
#include <Arduino.h>
#include <WDT.h>

void setup() {
  WDT.begin(2000);  // 2 seconds
}

void loop() {
  WDT.refresh();
  // ... work that must never take 2 seconds ...
}
```

As on the UNO R4, it can't be stopped once begun. While it runs, a `panic()` (or a
HardFault) ends in a watchdog reset once its message is out, and a debugger halting
the board stops it counting. On FRDM-MCXC444, a sketch that uses it is reset by it if
interrupts stay off for a second or more. The details are in
[API_COMPATIBILITY.md](../API_COMPATIBILITY.md#watchdog). Example: `WatchdogRefresh`.

## `mcxPinState`: who holds this pin?

When two features want the same pin, or a pin stops doing what you set it to,
this prints each pin's settings and the kind of object that holds it, and the pins
each `Serial`, `Wire` and `SPI` is on:

```cpp
#include <Arduino.h>
#include <PinState.h>

PinState pins;  // tracking starts when this is made

void setup() {
  Serial.begin(115200);
  while (!Serial)
    ;
  pinMode(LED_BUILTIN, OUTPUT);
  Wire.begin();
  pins.print();  // the pins, then the instances
}

void loop() {
}
```

A tool for debugging, not for a finished sketch. The
[mcxPinState guide](advanced/mcxpinstate_guide.md) explains how to read the table and a
conflict. Examples: `BasicPinDump`, `ConflictDemo`, `PullModeCheck`,
`MultiPeripheralDump`, `CombinedPeripheralsAudit`.

## `HID`: for the Keyboard and Mouse libraries

What Arduino's `Keyboard` and `Mouse` libraries need of a core. There is nothing to
`#include` from it: install `Keyboard` or `Mouse` in the Library Manager, and the build
picks `HID` up by itself. The board is then a keyboard or mouse on the MCU USB
connector, next to `SerialUSB`. The [USB guide](usb_guide.md#the-board-as-a-usb-keyboard-or-mouse)
has a sketch and what to know.

## `MIDIUSB`: USB MIDI

The interface of Arduino's `MIDIUSB` library, for notes and controls to and from a
program on the computer. The board is a MIDI device on the MCU USB connector, next to
`SerialUSB`, and to `Keyboard` and `Mouse` if the sketch has them. Arduino's own library
isn't needed; if it is installed, the build picks this one. The
[USB guide](usb_guide.md#the-board-as-a-usb-midi-device) has a sketch. Examples:
`PlayScale`, `ReceiveNotes`.

## `UsbDrive`: files, on a USB drive

Files in the board's flash, 114 to 912 KB, for the sketch to read and write
(`UsbDrive.open("/log.csv", "a")` gives a `Stream`). `UsbDrive.begin()` shows them to the
computer as a drive on the MCU USB connector, next to `SerialUSB`. One side writes at a
time: the computer has the drive until it ejects it. FRDM-MCXA153 has no room for it, and
uses an SD card. The [USB guide](usb_guide.md#a-usb-drive-for-the-sketchs-files) has a
first sketch, and the [UsbDrive guide](usb_drive_guide.md) everything else. SD cards and
drives on a medium of your own are experimental. Examples: `FileForPC`, `LogAndShow`,
`SDCard`, `OwnMedium`.

## Which timer each feature takes

Two features that want the same timer can't both run. The bundled libraries and the
core are set up so that all of these can run at once:

| Feature | MCX boards | FRDM-MCXC444 |
|---|---|---|
| `millis()`, `delay()`, `MsTimer2`, `mcxTicker`, `UsbDrive`, `SoftwareSerial` | SysTick | SysTick |
| `tone()` | CTIMER0 | PIT channel 0 |
| `TimerOne` | CTIMER1 | PIT channel 1 |
| `analogWrite()` and `Servo` on a pin without PWM, together | CTIMER2 (CTIMER3 on FRDM-MCXN947) | TPM2 |
| `MCXEthernet` (FRDM-MCXN947) | CTIMER2 | — |
| `analogWrite()`, `Servo` and `mcxRCServo` on a PWM pin | FlexPWM | TPM0, TPM1 |

## See also

- [API_COMPATIBILITY.md](../API_COMPATIBILITY.md): every function of these libraries and its status
- [More sketches](more_sketches.md): the Arduino functions on these boards, one short sketch for each
- `PIN_MAPPING_*.md` at the top of the repository: the pins of each board, and which have PWM
