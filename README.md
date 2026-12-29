# mcx-arduino-core

<p align="center">
  <img src="img/FRDM-MCXA153.jpg" alt="FRDM-MCXA153 running an mcx-arduino-core sketch" width="400"><br>
  <em>FRDM-MCXA153</em>
</p>

**Use NXP's FRDM boards like an Arduino.** Write a sketch in the Arduino IDE, with the functions you already know, and
click Upload. It works on five boards, on macOS, Windows and Linux, and it is free and open source.

🎬 See what it is in one minute: [the introduction video](https://youtu.be/8sRKxRNXJhk)

日本語版はこちら → [README.ja.md](README.ja.md)

| Hold a button, and the LED lights | Turn a knob, and it gets brighter |
|---|---|
| <img src="img/motion/button.gif" alt="The sketch, and the green LED on the board, which is on while SW2 is pressed" width="400"> | <img src="img/motion/analog_write.gif" alt="The sketch, a knob and an LED on a breadboard, and the PWM signal that changes with the knob" width="400"> |

## Where to start

| You | Start here |
|---|---|
| have no board yet, or just want a look | 🎮 [MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=en): twelve small missions with a simulated board, in the browser |
| wonder what to buy | 🛒 [Choosing a board and parts](docs/beginner/parts_and_wiring.md): which board, which parts, and how a breadboard works |
| have a board on the desk | 📖 the [tutorial](TUTORIAL.md): from installing to a blinking LED, a button and a thermometer |
| would rather watch first | 🎬 the videos: [introduction](https://youtu.be/8sRKxRNXJhk) (1 minute), [getting started](https://youtu.be/LaySKRQh7mo) (6 minutes), [nine sketches](https://youtu.be/AUmUq4kav94) (3 minutes) |
| have done the tutorial | 🔧 [More sketches](docs/more_sketches.md): knobs, sounds, sensors, the network |
| want to make something | 🎲 [Small projects](docs/beginner/projects.md): a dice, a game for two, a lock, a timer, a music box |
| come from Arduino UNO | 🔁 [Coming from Arduino UNO](docs/coming_from_uno.md): what is different. **The pins are 3.3V, not 5V** |
| have an AI write your sketches | 🤖 [Give it this link](#asking-an-ai-to-write-a-sketch) as well |

## Supported Boards

| Board | MCU | Extra setup | Pin mapping |
|-------|-----|------------------|-------------|
| FRDM-MCXA153 | MCXA153 (Cortex-M33) | — | [PIN_MAPPING_A153.md](PIN_MAPPING_A153.md) |
| FRDM-MCXA156 | MCXA156 (Cortex-M33) | Only to use `SPI` and `A4`/`A5`: move R59 and R60 to 2-3, and remove R75 and R76 | [PIN_MAPPING_A156.md](PIN_MAPPING_A156.md) |
| FRDM-MCXN947 | MCXN947 (Cortex-M33) | — | [PIN_MAPPING_N947.md](PIN_MAPPING_N947.md) |
| FRDM-MCXN236 | MCXN236 (Cortex-M33) | Only to use `A1`/`A2`: remove R25 and R67 | [PIN_MAPPING_N236.md](PIN_MAPPING_N236.md) |
| FRDM-MCXC444 | MCXC444 (Cortex-M0+) | Install NXP LinkServer | [PIN_MAPPING_C444.md](PIN_MAPPING_C444.md) |

Each pin mapping has a picture of the board's pins and the full
Arduino-pin-to-MCU-pin table, with the on-board LEDs, buttons and
peripheral pins. It also says why a board needs the changes above, and what
works differently on it. For [Fritzing](https://fritzing.org/), parts for
the five boards are in [fritzing/](fritzing/).

The resistor changes are only for some pins (`SPI` and `A4`/`A5` on
FRDM-MCXA156, `A1`/`A2` on FRDM-MCXN236): the board works without them
otherwise.

**The pins are 3.3V, not 5V.** Before you connect a 5V part or a UNO shield, see
[Coming from Arduino UNO](docs/coming_from_uno.md).

### Asking an AI to write a sketch

Give it this link as well. AI tools don't know these boards well, and without it they often pick the wrong pins, or names that no longer exist (put your own board's name in):

```
Read https://teddokano.github.io/mcx-arduino-core/llms.txt first. My board is FRDM-MCXA153.
```

## Installation

1. Open [Arduino IDE](https://docs.arduino.cc/software/ide/) 2.x
2. Go to **Arduino IDE → Preferences** (macOS) or **File → Preferences** (Windows, Linux)
3. Add the following URL to **Additional boards manager URLs**:
   ```
   https://raw.githubusercontent.com/teddokano/mcx-arduino-core/main/package_nxp_mcx_index.json
   ```
4. Go to **Tools → Board → Boards Manager**
5. Search for `NXP MCX` and click **Install**
6. Choose the board under **Tools → Board** (the one ending in
   "(mcx-arduino-core)")

Every board but FRDM-MCXC444 is then ready to upload to. On Linux, first
do the [one-time step](#on-linux). FRDM-MCXC444 needs
[NXP LinkServer](#installing-linkserver) as well.

The install → build → upload flow has been checked on **macOS, Windows 11
and Linux**.

If an update on Windows fails with "Access is denied", see
[Troubleshooting](docs/troubleshooting.md#updating-fails-on-windows-with-access-is-denied).

## Example Sketch

```cpp
#include <Arduino.h>

void setup() {
    Serial.begin(115200);
    Serial.println("Hello from FRDM-MCXA153!");
    pinMode(LEDR, OUTPUT);
}

void loop() {
    digitalWrite(LEDR, LOW);    // on: the LED is active-low
    delay(500);
    digitalWrite(LEDR, HIGH);   // off
    delay(500);
}
```

## Uploading and debugging

Two tools upload sketches and run Arduino IDE 2's debugger (breakpoints,
stepping, variable inspection). **Tools → Upload method** picks one:

| Board | probe-rs (comes with the package) | NXP LinkServer (installed separately) |
|-------|-----------------------------------|----------------------------------------|
| FRDM-MCXA153 | Uploads and debugs (the default) | Optional |
| FRDM-MCXA156 | Uploads and debugs (the default) | Optional |
| FRDM-MCXN947 | Uploads and debugs (the default) | Optional |
| FRDM-MCXN236 | Uploads (the default); can't debug | **Needed for debugging** |
| FRDM-MCXC444 | — (doesn't know this chip) | **Needed** (the only choice) |

So on every board but FRDM-MCXC444, the Upload and Debug buttons work as
soon as the package is installed. Debugging FRDM-MCXN236 is the exception:
the bundled probe-rs 0.32.0 can't, and the Debug button stops with a
message saying to choose LinkServer. If an upload says "LinkServer not
found", the menu is set to LinkServer.

Both tools have been checked on macOS, Windows and Linux.

### On Linux

probe-rs needs permission to open the board's MCU-Link. Install probe-rs's
udev rules once, then unplug and replug the board:

```bash
curl -fsSL https://probe.rs/files/69-probe-rs.rules | sudo tee /etc/udev/rules.d/69-probe-rs.rules > /dev/null
```

```bash
sudo udevadm control --reload && sudo udevadm trigger
```

LinkServer's installer sets up rules of its own, so with LinkServer
installed this step isn't needed.

### Installing LinkServer

LinkServer is needed only for FRDM-MCXC444, and for debugging
FRDM-MCXN236. probe-rs does everything else, uploading to FRDM-MCXN236
included, so otherwise you don't have to install it; it is there as an
alternative.

👉 Download: https://www.nxp.com/linkserver (it needs an **NXP account**: create
one if it asks you to sign in)

| OS | Installer |
|----|-----------|
| macOS | `.pkg` file, double-click to install |
| Windows | `.exe` installer |
| Linux | `.deb.bin` file |

The upload script finds LinkServer by itself: there is no path to set. Then
choose **Tools → Upload method → LinkServer** (with arduino-cli, add
`:upload_method=linkserver` to `-b`). FRDM-MCXC444 has no such menu: it
always uses LinkServer. LinkServer runs the debugger with its
own gdbserver, since upstream OpenOCD doesn't support the MCX chips yet.

> **FRDM-MCXA153 and LinkServer 26.9:** LinkServer 26.9.130 reads the FRDM-MCXA153's flash as 32KB, so a sketch
> larger than that fails to upload ("Attempt to load into missing flash area"). Install 26.12.162 or later: uploading
> and debugging use the newest LinkServer installed. probe-rs, the default, writes sketches of any size.

### Debugging

Tick **Sketch → Optimize for Debugging** before uploading: it builds with
`-Og`, which keeps variables and the order of the source lines for the
debugger, where the usual `-O2` (or `-Os`, from **Tools → Optimize**)
rearranges them.

## Supported Arduino APIs

- **Pins**: `pinMode`/`digitalWrite`/`digitalRead`, `attachInterrupt`,
  `analogRead`, `analogWrite` (PWM), `shiftOut`/`shiftIn`/`pulseIn`
- **Serial ports**: `Serial` through the MCU-Link's USB serial port, and
  hardware UARTs (`Serial1`, ...). `SerialUSB` is one more port, on the
  MCU's own USB connector ([how to use it](docs/usb_guide.md#a-serial-port-on-the-mcus-own-usb-serialusb)).
  The official `Keyboard` and `Mouse` libraries work there too
  ([how to use them](docs/usb_guide.md#the-board-as-a-usb-keyboard-or-mouse)), and so does MIDI
  ([how to use it](docs/usb_guide.md#the-board-as-a-usb-midi-device))
- **I2C and SPI**: `Wire` (controller and target), `SPI`, and the on-board
  sensors on `Wire1`
- **Time and sound**: `millis`/`micros`/`delay`, `tone`/`noTone`
- **Text**: `String`, the `Print`/`Stream`/`Printable` base classes,
  `F()`/`PROGMEM`, and the UNO R3/R4 helpers and macros
- **Bundled libraries**: `EEPROM`, `Servo`, `SoftwareSerial`, `OneWire`, the timer-interrupt libraries
  `MsTimer2`, `TimerOne` and `mcxTicker`, the watchdog (`<avr/wdt.h>` and
  `WDT`), `HID` (for `Keyboard` and `Mouse`), `MIDIUSB`, `UsbDrive` (files, on a USB
  drive), and `mcxRCServo` and `mcxPinState`
  ([what each is for](docs/bundled_libraries.md))
- **Ethernet**: the official Ethernet library with a WIZnet W5500 module on
  every board, and FRDM-MCXN947's on-board Ethernet with the bundled
  `MCXEthernet` (no TLS, IPv6 or Wi-Fi)
- **Third-party libraries** that use `Print`, `Stream` or `Wire`, such as
  ArduinoJson, LiquidCrystal, the Adafruit sensor libraries, and Adafruit
  SSD1306 and U8g2 for I2C OLED displays

What each board supports, and the details and limits of each function, are
in [API_COMPATIBILITY.md](API_COMPATIBILITY.md).

## Documentation

### Start here

- [MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=en) — learn Arduino in the browser, with a
  simulated FRDM-MCXA153 and twelve small missions ([docs/play/](docs/play))
- [Your first code](docs/beginner/first_code.md) — for someone who has never written
  any: how to read and write a sketch, to read next to the Playground
- [Choosing a board and parts, and wiring them](docs/beginner/parts_and_wiring.md) —
  for people new to electronics
- [Tutorial](TUTORIAL.md) ([日本語版](TUTORIAL.ja.md)) — from installation to
  the first sketches, with the board and one USB cable. Sections 1 to 4 are
  also a [![youtube](img/youtube.png) video](https://youtu.be/LaySKRQh7mo)
  ([日本語版](https://youtu.be/ByjYE5n3A0k))
- [Small projects](docs/beginner/projects.md) — five things to make step by step, with
  hints; four need only the board

### Use it

- [More sketches](docs/more_sketches.md) — one for each feature, with wiring
  figures
- [USB guide](docs/usb_guide.md) — the board as a serial port, a keyboard, a
  MIDI device or a USB drive
- [Bundled libraries](docs/bundled_libraries.md) — what each bundled
  library is for, with a short sketch
- [Coming from Arduino UNO](docs/coming_from_uno.md) — what is different, and
  what to check before using a UNO shield or sketch
- [Troubleshooting](docs/troubleshooting.md) — what to do, by what you see

### Look it up

- [API_COMPATIBILITY.md](API_COMPATIBILITY.md) — the full API support
  table, with each board's differences and limits
- Pin mapping: [FRDM-MCXA153](PIN_MAPPING_A153.md),
  [FRDM-MCXA156](PIN_MAPPING_A156.md), [FRDM-MCXN947](PIN_MAPPING_N947.md),
  [FRDM-MCXN236](PIN_MAPPING_N236.md), [FRDM-MCXC444](PIN_MAPPING_C444.md)
- [API reference](https://teddokano.github.io/mcx-arduino-core/api/) — the
  Doxygen class reference (also in [docs/api/](docs/api/index.html))
- [`examples/Arduino_compatible_API/`](examples/Arduino_compatible_API) —
  one focused sketch per feature (more of them than the documents show), and
  [`examples/release_check/`](examples/release_check) for a quick pass over
  most of them in a handful of uploads
- [CHANGELOG.md](CHANGELOG.md) — what changed in each release
- [llms.txt](https://teddokano.github.io/mcx-arduino-core/llms.txt) — for
  LLMs and AI coding tools: these documents, with a few points to know
  before writing a sketch for this core

### Go further

- Advanced guides, past the standard Arduino API:
  [calling the MCUXpresso SDK directly](docs/advanced/advanced_sdk_tuning.md),
  [native I3C via r01lib](docs/advanced/advanced_r01lib_i3c.md), and
  [debugging pin ownership with mcxPinState](docs/advanced/mcxpinstate_guide.md)
- [Porting a new board](docs/advanced/porting_a_new_board.md) — adding another
  FRDM-MCX board to this core
- [Let the Elves See the Shoes](docs/let_the_elves_see_the_shoes.md) — an
  article on how this project is developed with a coding agent, and how the
  boards tell it what really happened
  ([in Japanese](https://qiita.com/teddokano/items/1631cc3176f9f8328ad1), on Qiita)

## Architecture

The package ships full source, built the same way as any other Arduino
core (AVR, SAMD, renesas_uno, ...), with no prebuilt library. So Arduino
IDE's "Go to Definition" works normally: jumping into `pinMode()`,
`Serial` or any other function lands in the `.cpp` that implements it,
not just its header.

<details>
<summary>The source tree</summary>

```
mcx-arduino-core/
├── hardware/nxp/mcx/
│   ├── platform.txt          # Compiler/linker/debugger settings
│   ├── boards.txt            # Board definitions
│   ├── cores/arduino/        # Shared source, built into core.a for every board, split by origin:
│   │   ├── arduino_api/      #   Arduino-compatible API layer (digitalWrite, Wire, SPI,
│   │   │                     #   Serial.print, String, Print/Stream, ...)
│   │   ├── r01lib/           #   r01lib hardware driver core (Serial, I2C/I3C, SPI, GPIO,
│   │   │                     #   AnalogIn, PwmOut, InterruptIn, Ticker, ...)
│   │   ├── sdk/               #   NXP MCX SDK driver files common to all supported chips
│   │   └── usb/               #   TinyUSB, for SerialUSB and the USB libraries
│   ├── libraries/            # Bundled libraries
│   │   ├── EEPROM/            #   AVR-compatible EEPROM, 1KB in on-chip flash (lives here)
│   │   ├── HID/               #   What the official Keyboard and Mouse libraries need, on TinyUSB (lives here)
│   │   ├── MIDIUSB/           #   USB MIDI with the official MIDIUSB library's API, on TinyUSB (lives here)
│   │   ├── MCXEthernet/       #   FRDM-MCXN947's on-board Ethernet, with the official Ethernet API (lives here)
│   │   ├── MsTimer2/          #   MsTimer2's API: a function every N ms, on the 1 ms tick (lives here)
│   │   ├── OneWire/           #   OneWire 2.3.8 with code for this core: DS18B20 and other 1-Wire devices
│   │   ├── Servo/             #   The official Servo library's API, on any pin (lives here)
│   │   ├── SoftwareSerial/    #   The AVR core's SoftwareSerial API: a serial port on any two pins (lives here)
│   │   ├── TimerOne/          #   TimerOne's API: a function every N us, without its PWM (lives here)
│   │   ├── UsbDrive/          #   Files in the flash, as a USB drive for the PC, on TinyUSB and FatFs (lives here)
│   │   ├── WDT/               #   The UNO R4's WDT API: the watchdog (lives here; <avr/wdt.h> is in the core)
│   │   ├── mcxTicker/         #   The ESP32/ESP8266 cores' Ticker API: many functions, each every N ms (lives here)
│   │   ├── mcxBoardCheck/     #   Only an example: BoardCheck, a sketch that tries the board (lives here)
│   │   ├── mcxPinState/       #   Pin-ownership debugging (see docs/advanced/mcxpinstate_guide.md);
│   │   │                      #   developed in its own repo, synced here at release time
│   │   └── mcxRCServo/        #   RC servo driver for the PWM pins; likewise synced
│   ├── tools/
│   │   ├── upload.sh         # Upload script (auto-detects LinkServer), upload.bat for Windows
│   │   ├── upload_probe-rs.sh # Upload with probe-rs (Tools → Upload method), .bat for Windows
│   │   └── gdb-bridge/       # Bridges Arduino IDE 2's cortex-debug (expects OpenOCD) to
│   │                         #   LinkServer's or probe-rs's gdbserver, for in-IDE debugging
│   └── variants/
│       └── frdm_mcxa153/     # one such directory per supported board
│           ├── include/      # Board-specific headers
│           ├── linker/       # Linker scripts
│           ├── svd/          # CMSIS-SVD peripheral-register descriptor, for the IDE
│           │                 #   debugger's Cortex Peripherals register view
│           └── src/          # Board-specific source: pin_mux, clock_config, board,
│                              #   device startup, and the SDK drivers that differ per chip
├── tools/mcx-discovery/      # Tells the IDE which board is on a port, from the name in
│                             #   the MCU-LINK probe's USB product string; Boards Manager
│                             #   installs it as a tool of its own (from 1.0.1)
└── package_nxp_mcx_index.json
```

</details>

## Branches and releases

- `main` is the latest release. Boards Manager reads the package index (`package_nxp_mcx_index.json`) from here
- Development happens on a `<version>-dev` branch (the newest one in the
  [branch list](https://github.com/teddokano/mcx-arduino-core/branches)), which goes into `main` at the next release
- A release is tagged first, then checked on macOS, Windows and Linux from a staging copy of the package index.
  Only after that does the release's entry go into the index on `main`, so `main` is a little ahead of the release's
  tag: by the index entry, and by corrections to the documents

## License

MIT License — see [LICENSE](LICENSE). The code from other projects, and the projects whose interfaces it was
written to match, are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Relationship to ArduinoCore-zephyr

mcx-arduino-core is an independent, community project, not a product of Arduino or NXP.
Arduino's own [ArduinoCore-zephyr](https://github.com/arduino/ArduinoCore-zephyr) supports some NXP MCX boards,
FRDM-MCXN947 among them, but not FRDM-MCXA153: its design needs far more RAM than the FRDM-MCXA153's 24KB.
mcx-arduino-core exists to cover boards such as FRDM-MCXA153.

Both cores can be installed in one Arduino IDE, but the boards of ArduinoCore-zephyr's Zephyr Community Boards match every MCU-Link port by its USB ID alone, so with it installed the IDE doesn't select the board by itself. See [Troubleshooting](docs/troubleshooting.md).

<details>
<summary>Why ArduinoCore-zephyr doesn't fit on FRDM-MCXA153</summary>

ArduinoCore-zephyr flashes a Zephyr-based "loader" once, then loads each sketch on top of it at runtime as a Zephyr **LLEXT** (Loadable Extension), rather than building one self-contained binary. That architecture keeps a Zephyr kernel, an LLEXT runtime, and symbol tables resident in RAM, plus a buffer to hold the incoming sketch during upload — the loader's source defines that buffer as `SKETCH_RAM_BUFFER_LEN 131072` (128KB). FRDM-MCXA153 has only **24KB of total RAM**, so that single buffer alone is over 5x the chip's entire RAM. FRDM-MCXN947, with far more RAM to spare, fits this architecture comfortably.

mcx-arduino-core takes the opposite approach: each sketch is compiled and statically linked into one monolithic binary together with the r01lib core — no loader, no dynamic linking, nothing LLEXT-shaped resident in RAM. That's what lets it fit inside FRDM-MCXA153's actual 24KB RAM / 128KB flash budget (of which the build output reports 112KB for the sketch: the top 16KB holds the `EEPROM` library's data).

(Zephyr RTOS itself runs fine on FRDM-MCXA153 — LinkServer is even its default flash runner in mainline Zephyr. It's specifically the LLEXT-based Arduino layer that doesn't fit, not Zephyr as a whole.)

</details>
