# mcx-arduino-core

<p align="center">
  <img src="img/FRDM-MCXA153.jpg" alt="FRDM-MCXA153 running an mcx-arduino-core sketch" width="400"><br>
  <em>FRDM-MCXA153</em>
</p>

Arduino board support package for NXP FRDM MCX Series boards: write
sketches for them in the Arduino IDE, with the Arduino API you already know.

日本語版はこちら → [README.ja.md](README.ja.md)

**New here?** Start with the [tutorial](TUTORIAL.md) ([日本語版](TUTORIAL.ja.md)),
or watch the [![youtube](img/youtube.png) setup guide video](https://youtu.be/g_rDAxnVnro).

> **Note**: mcx-arduino-core is an independent, community project and is not
> part of or affiliated with Arduino's official
> [ArduinoCore-zephyr](https://github.com/arduino/ArduinoCore-zephyr). See
> [Relationship to ArduinoCore-zephyr](#relationship-to-arduinocore-zephyr)
> at the end of this document for why this project exists alongside it.

## Supported Boards

| Board | MCU | Pin mapping |
|-------|-----|-------------|
| FRDM-MCXA153 | MCXA153 (Cortex-M33) | [PIN_MAPPING_A153.md](PIN_MAPPING_A153.md) |
| FRDM-MCXA156 | MCXA156 (Cortex-M33) | [PIN_MAPPING_A156.md](PIN_MAPPING_A156.md) |
| FRDM-MCXN947 | MCXN947 (Cortex-M33) | [PIN_MAPPING_N947.md](PIN_MAPPING_N947.md) |
| FRDM-MCXN236 | MCXN236 (Cortex-M33) | [PIN_MAPPING_N236.md](PIN_MAPPING_N236.md) |
| FRDM-MCXC444 | MCXC444 (Cortex-M0+) | [PIN_MAPPING_C444.md](PIN_MAPPING_C444.md) |

Each pin mapping has a picture of the board's pins and the full
Arduino-pin-to-MCU-pin table, with the on-board LEDs, buttons and
peripheral pins. For [Fritzing](https://fritzing.org/), parts for the five
boards are in [fritzing/](fritzing/).

> **FRDM-MCXA156 needs two small board changes** for the Arduino header to
> work fully: move R59 and R60 to their 2-3 position, or `SPI`'s CS and
> MOSI never reach `D10`/`D11`; and remove R75 and R76, or the on-board
> CAN transceiver drives `A4`. See
> [PIN_MAPPING_A156.md](PIN_MAPPING_A156.md).

> **FRDM-MCXN236 needs R25 and R67 removed** for `A1`/`A2` to work as
> analog inputs, or the on-board CAN transceiver drives them. `A3` is the
> blue LED's pin, so `analogRead(A3)` returns `-1`. See
> [PIN_MAPPING_N236.md](PIN_MAPPING_N236.md).

> **FRDM-MCXC444 is laid out like UNO R3**: `Serial` is `D0`/`D1` (the USB
> serial port too) and there is no `Serial1`, and `analogWrite` works on
> `D3`, `D5`, `D6`, `D9` and `D10` (there are no `PWM0`-`PWM5` pins; `D5`,
> `D6` and `D9` share one PWM channel). It is a Cortex-M0+ with no FPU. Its
> I2C buses can't address their own target, and `Wire.setWireTimeout`
> watches SCL only. See [PIN_MAPPING_C444.md](PIN_MAPPING_C444.md) and
> [API_COMPATIBILITY.md](API_COMPATIBILITY.md).

## Installation

1. Open [Arduino IDE](https://docs.arduino.cc/software/ide/) 2.x
2. Go to **Arduino IDE → Preferences** (macOS) or **File → Preferences** (Windows, Linux)
3. Add the following URL to **Additional boards manager URLs**:
   ```
   https://raw.githubusercontent.com/teddokano/mcx-arduino-core/main/package_nxp_mcx_index.json
   ```
4. Go to **Tools → Board → Boards Manager**
5. Search for `NXP MCX` and click **Install**
6. Choose the board under **Tools → Board**

FRDM-MCXA153, FRDM-MCXA156 and FRDM-MCXN947 are then ready to upload to.
FRDM-MCXN236 and FRDM-MCXC444 also need NXP LinkServer, and on Linux every
board needs a one-time step: see
[Uploading and debugging](#uploading-and-debugging).

The install → build → upload flow has been checked on **macOS, Windows 11
and Linux**.

## Example Sketch

```cpp
#include <Arduino.h>

void setup() {
    Serial.begin(115200);
    Serial.println("Hello from FRDM-MCXA153!");
    pinMode(LEDR, OUTPUT);
}

void loop() {
    digitalWrite(LEDR, LOW);
    delay(500);
    digitalWrite(LEDR, HIGH);
    delay(500);
}
```

## Uploading and debugging

Two tools can upload sketches and run Arduino IDE 2's built-in debugger
(breakpoints, stepping, variable inspection). Each board picks one under
**Tools → Upload method**:

- **[probe-rs](https://probe.rs)** comes with the board package: there is
  nothing else to install. It is the menu's default on FRDM-MCXA153,
  FRDM-MCXA156 and FRDM-MCXN947
- **NXP LinkServer** is installed separately. It is the menu's default on
  FRDM-MCXN236, and the only choice on FRDM-MCXC444

| Board | probe-rs | NXP LinkServer |
|-------|----------|----------------|
| FRDM-MCXA153 | Uploads and debugs | Optional |
| FRDM-MCXA156 | Uploads and debugs | Optional |
| FRDM-MCXN947 | Uploads and debugs | Optional |
| FRDM-MCXN236 | Uploads only: the bundled probe-rs 0.32.0 can't debug it | Optional for uploading, **required for debugging** |
| FRDM-MCXC444 | — (probe-rs doesn't know this chip) | **Required** |

probe-rs and LinkServer have both been checked on macOS, Windows and
Linux.

### With probe-rs

On FRDM-MCXA153, FRDM-MCXA156 and FRDM-MCXN947, **Tools → Upload method**
starts at **probe-rs**, so the Upload and Debug buttons work as soon as the
package is installed. On FRDM-MCXN236, choose **probe-rs** in the menu to
upload without LinkServer (with arduino-cli,
`-b nxp:mcx:frdm_mcxn236:upload_method=probe_rs`). If an upload says
"LinkServer not found", the menu is set to LinkServer.

On Linux, probe-rs needs permission to open the board's MCU-Link. Install
probe-rs's udev rules once, then unplug and replug the board (LinkServer's
installer sets up its own rules, so this is only for going without it):

```bash
curl -fsSL https://probe.rs/files/69-probe-rs.rules | sudo tee /etc/udev/rules.d/69-probe-rs.rules > /dev/null
```

```bash
sudo udevadm control --reload && sudo udevadm trigger
```

### With LinkServer (FRDM-MCXC444, and debugging FRDM-MCXN236)

LinkServer uploads sketches, and its own gdbserver runs the debugger, since
upstream OpenOCD has no support for the MCX chip family yet. Install it
before using the Upload or Debug buttons with **Tools → Upload method →
LinkServer** (the menu's default on FRDM-MCXN236; on the other boards,
choose it in the menu, or add `:upload_method=linkserver` to arduino-cli's
`-b`).

👉 Download: https://www.nxp.com/linkserver

| OS | Installer |
|----|-----------|
| macOS | `.pkg` file, double-click to install |
| Windows | `.exe` installer |
| Linux | `.deb.bin` file |

After installation, the upload script finds LinkServer by itself — no path
configuration needed.

> **FRDM-MCXA153 and LinkServer 26.9:** LinkServer 26.9.130 reads the FRDM-MCXA153's flash as 32KB, so a sketch
> larger than that fails to upload ("Attempt to load into missing flash area"). Also install an earlier version
> (26.6 or before); having both installed is fine. Uploading and debugging then pass over 26.9 by themselves, for every board
> (FRDM-MCXN947, FRDM-MCXA156 and FRDM-MCXN236 work with 26.9, but all boards have to use the same LinkServer version, or the second one to upload fails;
> FRDM-MCXC444 has been checked with 26.6.137 only). probe-rs writes sketches of any size on FRDM-MCXA153.
>
> NXP's LinkServer page lists only the newest version. 26.6.137 can be downloaded directly:
>
> | OS | LinkServer 26.6.137 |
> |----|---------------------|
> | Windows | [LinkServer_26.6.137.exe](https://www.nxp.com/lgfiles/updates/mcuxpresso/LinkServer_26.6.137.exe) |
> | macOS (Apple silicon) | [LinkServer_26.6.137.aarch64.pkg](https://www.nxp.com/lgfiles/updates/mcuxpresso/LinkServer_26.6.137.aarch64.pkg) |
> | macOS (Intel) | [LinkServer_26.6.137.x86-64.pkg](https://www.nxp.com/lgfiles/updates/mcuxpresso/LinkServer_26.6.137.x86-64.pkg) |
> | Linux (x86_64) | [LinkServer_26.6.137.x86_64.deb.bin](https://www.nxp.com/lgfiles/updates/mcuxpresso/LinkServer_26.6.137.x86_64.deb.bin) |
> | Linux (arm64) | [LinkServer_26.6.137.aarch64.deb.bin](https://www.nxp.com/lgfiles/updates/mcuxpresso/LinkServer_26.6.137.aarch64.deb.bin) |
>
> As with the download page, downloading LinkServer means accepting NXP's software license agreement.

### Debugging

Tick **Sketch → Optimize for Debugging** before uploading: it builds with
`-Og`, which keeps variables and the order of the source lines for the
debugger, where the usual `-O2` (or `-Os`, from **Tools → Optimize**)
rearranges them.

## Supported Arduino APIs

- **Pins**: `pinMode`/`digitalWrite`/`digitalRead`, `attachInterrupt`,
  `analogRead`, `analogWrite` (PWM), `shiftOut`/`shiftIn`/`pulseIn`
- **Serial ports**: `Serial` over USB, and hardware UARTs (`Serial1`, ...)
- **I2C and SPI**: `Wire` (controller and target), `SPI`, and the on-board
  sensors on `Wire1`
- **Time and sound**: `millis`/`micros`/`delay`, `tone`/`noTone`
- **Text**: `String`, the `Print`/`Stream`/`Printable` base classes,
  `F()`/`PROGMEM`, and the UNO R3/R4 helpers and macros
- **Bundled libraries**: `EEPROM`, `Servo`, the timer-interrupt libraries
  `MsTimer2`, `TimerOne` and `mcxTicker`, the watchdog (`<avr/wdt.h>` and
  `WDT`), and `mcxRCServo` and `mcxPinState`
  ([what each is for](docs/bundled_libraries.md))
- **Ethernet**: the official Ethernet library with a WIZnet W5500 module on
  every board, and FRDM-MCXN947's on-board Ethernet with the bundled
  `MCXEthernet` (no TLS, IPv6 or Wi-Fi)
- **Third-party libraries** that use `Print`, `Stream` or `Wire`, such as
  ArduinoJson, LiquidCrystal and the Adafruit sensor libraries

What each board supports, and the details and limits of each function, are
in [API_COMPATIBILITY.md](API_COMPATIBILITY.md).

## Documentation

- [Tutorial](TUTORIAL.md) ([日本語版](TUTORIAL.ja.md)) — from installation to
  every peripheral, one sketch at a time
- [API_COMPATIBILITY.md](API_COMPATIBILITY.md) — the full API support
  table, with each board's differences and limits
- [Bundled libraries](docs/bundled_libraries.md) — what each bundled
  library is for, with a short sketch
- Pin mapping: [FRDM-MCXA153](PIN_MAPPING_A153.md),
  [FRDM-MCXA156](PIN_MAPPING_A156.md), [FRDM-MCXN947](PIN_MAPPING_N947.md),
  [FRDM-MCXN236](PIN_MAPPING_N236.md), [FRDM-MCXC444](PIN_MAPPING_C444.md)
- [API reference](https://teddokano.github.io/mcx-arduino-core/api/) — the
  Doxygen class reference (also in [docs/api/](docs/api/index.html))
- [CHANGELOG.md](CHANGELOG.md) — what changed in each release
- [llms.txt](https://teddokano.github.io/mcx-arduino-core/llms.txt) — for
  LLMs and AI coding tools: these documents, with a few points to know
  before writing a sketch for this core
- Advanced guides, past the standard Arduino API:
  [calling the MCUXpresso SDK directly](docs/advanced_sdk_tuning.md),
  [native I3C via r01lib](docs/advanced_r01lib_i3c.md), and
  [debugging pin ownership with mcxPinState](docs/mcxpinstate_guide.md)
- [Porting a new board](docs/porting_a_new_board.md) — adding another
  FRDM-MCX board to this core

## Architecture

This package ships full source, built the same way as any other Arduino
core (AVR, SAMD, renesas_uno, ...) — no prebuilt library:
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
│   │   └── sdk/               #   NXP MCX SDK driver files common to all supported chips
│   ├── libraries/            # Bundled libraries
│   │   ├── EEPROM/            #   AVR-compatible EEPROM, 1KB in on-chip flash (lives here)
│   │   ├── MCXEthernet/       #   FRDM-MCXN947's on-board Ethernet, with the official Ethernet API (lives here)
│   │   ├── MsTimer2/          #   MsTimer2's API: a function every N ms, on the 1 ms tick (lives here)
│   │   ├── Servo/             #   The official Servo library's API, on any pin (lives here)
│   │   ├── TimerOne/          #   TimerOne's API: a function every N us, without its PWM (lives here)
│   │   ├── WDT/               #   The UNO R4's WDT API: the watchdog (lives here; <avr/wdt.h> is in the core)
│   │   ├── mcxTicker/         #   The ESP32/ESP8266 cores' Ticker API: many functions, each every N ms (lives here)
│   │   ├── mcxPinState/       #   Pin-ownership debugging (see docs/mcxpinstate_guide.md);
│   │   │                      #   developed in its own repo, synced here at release time
│   │   └── mcxRCServo/        #   RC servo driver for the PWM pins; likewise synced
│   ├── tools/
│   │   ├── upload.sh         # Upload script (auto-detects LinkServer), upload.bat for Windows
│   │   ├── upload_probe-rs.sh # Upload with probe-rs (Tools → Upload method), .bat for Windows
│   │   ├── gdb-bridge/       # Bridges Arduino IDE 2's cortex-debug (expects OpenOCD) to
│   │   │                     #   LinkServer's or probe-rs's gdbserver, for in-IDE debugging
│   │   └── mcx-discovery/    # Tells the IDE which board is on a port, from the name
│   │                         #   in the MCU-LINK probe's USB product string
│   └── variants/
│       └── frdm_mcxa153/     # one such directory per supported board
│           ├── include/      # Board-specific headers
│           ├── linker/       # Linker scripts
│           ├── svd/          # CMSIS-SVD peripheral-register descriptor, for the IDE
│           │                 #   debugger's Cortex Peripherals register view
│           └── src/          # Board-specific source: pin_mux, clock_config, board,
│                              #   device startup, and the SDK drivers that differ per chip
└── package_nxp_mcx_index.json
```

Since it's all source, Arduino IDE's "Go to Definition" works normally —
jumping into `pinMode()`, `Serial`, or any other function lands you in the
actual implementing `.cpp`, not just its header declaration.

`examples/Arduino_compatible_API/` has one focused sketch per feature
(what [TUTORIAL.md](TUTORIAL.md) walks through); for a quick pass over
most of it in a handful of flashes instead, see
[`examples/release_check/`](examples/release_check).

## License

MIT License — see [LICENSE](LICENSE). The code from other projects, and the projects whose interfaces it was
written to match, are listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Relationship to ArduinoCore-zephyr

Arduino's own [ArduinoCore-zephyr](https://github.com/arduino/ArduinoCore-zephyr) project already brings official Arduino support to some NXP MCX boards, including FRDM-MCXN947 — but not FRDM-MCXA153, and not by oversight. This project (mcx-arduino-core) is independent and unaffiliated with Arduino; it exists to cover FRDM-MCXA153, which ArduinoCore-zephyr's architecture can't fit on.

ArduinoCore-zephyr flashes a Zephyr-based "loader" once, then loads each sketch on top of it at runtime as a Zephyr **LLEXT** (Loadable Extension), rather than building one self-contained binary. That architecture keeps a Zephyr kernel, an LLEXT runtime, and symbol tables resident in RAM, plus a buffer to hold the incoming sketch during upload — the loader's source defines that buffer as `SKETCH_RAM_BUFFER_LEN 131072` (128KB). FRDM-MCXA153 has only **24KB of total RAM**, so that single buffer alone is over 5x the chip's entire RAM. FRDM-MCXN947, with far more RAM to spare, fits this architecture comfortably.

mcx-arduino-core takes the opposite approach: each sketch is compiled and statically linked into one monolithic binary together with the r01lib core — no loader, no dynamic linking, nothing LLEXT-shaped resident in RAM. That's what lets it fit inside FRDM-MCXA153's actual 24KB RAM / 128KB flash budget (of which the build output reports 112KB for the sketch: the top 16KB holds the `EEPROM` library's data).

(Zephyr RTOS itself runs fine on FRDM-MCXA153 — LinkServer is even its default flash runner in mainline Zephyr. It's specifically the LLEXT-based Arduino layer that doesn't fit, not Zephyr as a whole.)

Both cores can be installed in one Arduino IDE, but the boards of ArduinoCore-zephyr's Zephyr Community Boards match every MCU-Link port by its USB ID alone, so with it installed the IDE doesn't select the board by itself. See [TUTORIAL.md's troubleshooting](TUTORIAL.md#3-troubleshooting).
