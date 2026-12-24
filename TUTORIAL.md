# Getting Started with mcx-arduino-core

A hands-on walkthrough of the Arduino API on NXP's FRDM-MCXA153,
FRDM-MCXA156, FRDM-MCXN947, FRDM-MCXN236 and FRDM-MCXC444 boards, from
installation to every supported peripheral. Each section is a complete,
runnable sketch. See [API_COMPATIBILITY.md](API_COMPATIBILITY.md) for the full API support table,
[README.md](README.md) for the overview, and [CHANGELOG.md](CHANGELOG.md) for version history.

> **Note**: The photos and screenshots show **FRDM-MCXA153**. The sketches are for
> all five boards: where one needs a change on yours, a note just before it says
> so. If you know Arduino UNO, read
> [Coming from Arduino UNO](docs/coming_from_uno.md) too, **before you connect
> any 5V part**.

日本語版はこちら → [TUTORIAL.ja.md](TUTORIAL.ja.md)

## Contents

- [1. Installation](#1-installation)
  - [1.1. What you need](#11-what-you-need)
  - [1.2. Get the Arduino IDE](#12-get-the-arduino-ide)
  - [1.3. On Linux: let the IDE reach the board](#13-on-linux-let-the-ide-reach-the-board)
  - [1.4. Which USB connector to use](#14-which-usb-connector-to-use)
  - [1.5. Install the board package](#15-install-the-board-package)
  - [1.6. A quick tour of the Arduino IDE toolbar](#16-a-quick-tour-of-the-arduino-ide-toolbar)
  - [1.7. Check that the board works](#17-check-that-the-board-works)
- [2. Try It Out](#2-try-it-out)
  - [2.1. Your first sketch: blink the on-board LED](#21-your-first-sketch-blink-the-on-board-led)
  - [2.2. Serial output](#22-serial-output)
  - [2.3. Serial input](#23-serial-input)
  - [2.4. Strings](#24-strings)
  - [2.5. Digital input and interrupts](#25-digital-input-and-interrupts)
  - [2.6. Analog input: `analogRead`](#26-analog-input-analogread)
  - [2.7. PWM output: `analogWrite`](#27-pwm-output-analogwrite)
  - [2.8. Timing: `millis` / `micros`](#28-timing-millis--micros)
  - [2.9. Sound: `tone` / `noTone`](#29-sound-tone--notone)
  - [2.10. I2C: `Wire` and the on-board sensor (`Wire1`)](#210-i2c-wire-and-the-on-board-sensor-wire1)
  - [2.11. SPI](#211-spi)
  - [2.12. A second serial port: `Serial1`](#212-a-second-serial-port-serial1)
  - [2.13. More functions that work as on UNO](#213-more-functions-that-work-as-on-uno)
  - [2.14. Keeping data across resets: `EEPROM`](#214-keeping-data-across-resets-eeprom)
  - [2.15. Two boards on one I2C bus: target mode](#215-two-boards-on-one-i2c-bus-target-mode)
  - [2.16. Ethernet](#216-ethernet)
  - [2.17. A serial port on the MCU's own USB: `SerialUSB`](#217-a-serial-port-on-the-mcus-own-usb-serialusb)
  - [2.18. The board as a USB keyboard or mouse](#218-the-board-as-a-usb-keyboard-or-mouse)
  - [2.19. The board as a USB MIDI device](#219-the-board-as-a-usb-midi-device)
  - [2.20. A USB drive for the sketch's files](#220-a-usb-drive-for-the-sketchs-files)
- [3. Troubleshooting](#3-troubleshooting)
  - [3.1. Nothing shows up under Tools → Port](#31-nothing-shows-up-under-tools--port)
  - [3.2. Upload fails](#32-upload-fails)
  - [3.3. Serial Monitor shows garbled text or nothing](#33-serial-monitor-shows-garbled-text-or-nothing)
  - [3.4. The red LED blinks SOS](#34-the-red-led-blinks-sos)
  - [3.5. The port shows no board name](#35-the-port-shows-no-board-name)
  - [3.6. A sketch that built before fails with Zephyr errors](#36-a-sketch-that-built-before-fails-with-zephyr-errors)
  - [3.7. An older sketch fails with "'RED' was not declared in this scope"](#37-an-older-sketch-fails-with-red-was-not-declared-in-this-scope)
  - [3.8. Updating fails on Windows with "Access is denied"](#38-updating-fails-on-windows-with-access-is-denied)
  - [3.9. An I2C sensor or display isn't found](#39-an-i2c-sensor-or-display-isnt-found)
  - [3.10. The sketch stops at `analogRead()`](#310-the-sketch-stops-at-analogread)
  - [3.11. The LED does the opposite of what it should](#311-the-led-does-the-opposite-of-what-it-should)
  - [3.12. A port or a drive on the MCU's own USB doesn't show up](#312-a-port-or-a-drive-on-the-mcus-own-usb-doesnt-show-up)
  - [3.13. Asking for help](#313-asking-for-help)
- [Where to go next](#where-to-go-next)

## 1. Installation

### 1.1. What you need

- A **macOS, Windows, or Linux** computer
- One of the boards in the table [below](#your-board)
- Arduino IDE 2.x. The board package installs everything else, the
  compiler and the tool that writes sketches to the board included
- A USB-C **data** cable — not a charge-only one. Many cheap USB-C cables
  only carry power and no data lines; if the board never shows up under
  **Tools → Port**, this is the first thing to try swapping

Most of chapter 2 needs nothing else: the board has LEDs, buttons and a
temperature sensor of its own. A few sections use parts you may already
have:

| Part | Used in |
|---|---|
| A breadboard and jumper wires | 2.6, 2.7, 2.9, 2.12, 2.15, 2.16 |
| A 10kΩ potentiometer | [2.6](#26-analog-input-analogread), [2.7](#27-pwm-output-analogwrite) |
| An LED and a 1kΩ resistor | [2.7](#27-pwm-output-analogwrite) |
| A passive piezo buzzer (no oscillator inside) | [2.9](#29-sound-tone--notone) |
| A second board | [2.15](#215-two-boards-on-one-i2c-bus-target-mode) |
| A WIZnet W5500 Ethernet module | [2.16](#216-ethernet) |

#### Your board

| Board | MCU-Link USB connector ([1.4](#14-which-usb-connector-to-use)) | MCU USB connector ([2.17](#217-a-serial-port-on-the-mcus-own-usb-serialusb) on) | Install as well | Pin mapping |
|---|---|---|---|---|
| [FRDM-MCXA153](https://www.nxp.com/design/design-center/development-boards-and-designs/FRDM-MCXA153) | J15 | J8 | — | [PIN_MAPPING_A153.md](PIN_MAPPING_A153.md) |
| FRDM-MCXA156 | J21 | J23 | — | [PIN_MAPPING_A156.md](PIN_MAPPING_A156.md) |
| FRDM-MCXN947 | J17 (marked "MCU-LINK") | J11 | — | [PIN_MAPPING_N947.md](PIN_MAPPING_N947.md) |
| FRDM-MCXN236 | J10 | J11 | — | [PIN_MAPPING_N236.md](PIN_MAPPING_N236.md) |
| FRDM-MCXC444 | J13 | J12 | [NXP LinkServer](README.md#installing-linkserver) | [PIN_MAPPING_C444.md](PIN_MAPPING_C444.md) |

Two boards need soldering for some of their pins. You can start without it, and
come back when you need those pins:

| Board | Change | Needed for |
|---|---|---|
| FRDM-MCXA156 | Move R59 and R60 to 2-3 | `SPI`: [2.11](#211-spi) and [2.16](#216-ethernet), and any SPI shield |
| FRDM-MCXA156 | Remove R75 and R76 | `A4` and `A5`, which no section here uses |
| FRDM-MCXN236 | Remove R25 and R67 | `analogRead()` on `A1` and `A2`: [2.20](#220-a-usb-drive-for-the-sketchs-files), or use `A0` there |

The board's pin mapping shows where these resistors are.

### 1.2. Get the Arduino IDE

Download the installer for your OS from
**[arduino.cc/en/software](https://www.arduino.cc/en/software)** and install
it. Any recent Arduino IDE **2.x** works (this guide doesn't cover the
legacy 1.8.x IDE).

### 1.3. On Linux: let the IDE reach the board

On macOS and Windows there is nothing to do here: go on to
[1.4](#14-which-usb-connector-to-use).

On Linux, the IDE needs permission to open the board's on-board debug
probe (the MCU-Link) to write sketches to it. Run these two commands once,
then unplug and replug the board:

```bash
curl -fsSL https://probe.rs/files/69-probe-rs.rules | sudo tee /etc/udev/rules.d/69-probe-rs.rules > /dev/null
```

```bash
sudo udevadm control --reload && sudo udevadm trigger
```

### 1.4. Which USB connector to use

The board has **two** USB-C connectors — plugging into the wrong one means
nothing will show up in the IDE. Use the **MCU-Link** one: it is silkscreened
**"MCU-Link USB"** (or "MCU-LINK"), and the table in [1.1](#your-board) has its
number, **J15** on FRDM-MCXA153. That port is the on-board debug probe: it's what
sketches are uploaded through, it powers the board, and it's what `Serial`
(the USB-bridged serial port) comes out of.

Hold the board with the USB connectors at the top: on all five boards, the
MCU-Link is the one on the **right**.

<img src="img/wiring/usb_connectors.svg" alt="The five boards with a cable in the MCU-Link connector: J15 on FRDM-MCXA153, J21 on FRDM-MCXA156, J17 on FRDM-MCXN947, J10 on FRDM-MCXN236 and J13 on FRDM-MCXC444" width="1000">

On a real board, FRDM-MCXA153 here, it looks like this:

![tutorial_usb](img/tutorial_usb.png)

The other connector, silkscreened **"MCU USB"** (**J8** on FRDM-MCXA153), wires
directly to the MCU's own USB peripheral. You can't upload through it, and only
[2.17](#217-a-serial-port-on-the-mcus-own-usb-serialusb) to
[2.20](#220-a-usb-drive-for-the-sketchs-files) use it: leave it empty until then.

### 1.5. Install the board package

1. Open Arduino IDE and open **Preferences**: **Arduino IDE → Preferences**
   on macOS, **File → Preferences** on Windows and Linux

   ![tutorial_preference](img/tutorial_preference.png)

2. Add this URL under **Additional boards manager URLs**:
   ```
   https://raw.githubusercontent.com/teddokano/mcx-arduino-core/main/package_nxp_mcx_index.json
   ```
   ![tutorial_preference_dialog](img/tutorial_preference_dialog.png)
3. **Tools → Board → Boards Manager**, search `NXP MCX`, click **Install**
   — this also downloads the ARM GCC toolchain (a few hundred MB) the
   first time, which can take several minutes depending on your
   connection. Watch the progress bar at the bottom of the Boards Manager
   window; it isn't frozen, just downloading

   ![tutorial_open_board_manager](img/tutorial_open_board_manager.png)

   ![install](img/install.png)
4. **Tools → Board**, select your board, the one ending in
   **(mcx-arduino-core)**: here, **FRDM-MCXA153 (mcx-arduino-core)**

   ![tutorial_selecting_board](img/tutorial_selecting_board.png)

5. Plug the board into the **MCU-Link USB** connector (J15 here) and select its
   port under **Tools → Port**. The picture below is from macOS
   (`/dev/cu.usbmodem...`); on Windows the port shows up as a COM port such
   as `COM3`, and on Linux as a name such as `/dev/ttyACM0`

   ![tutorial_selecting_port](img/tutorial_selecting_port.png)

This install → build → upload flow has been checked on **macOS, Windows 11
and Linux**. Full details are in [README.md](README.md#installation).

### 1.6. A quick tour of the Arduino IDE toolbar

The toolbar at the top of the sketch window has a few icons you'll use
constantly:

| Icon | What it does |
|---|---|
| ✔ (checkmark) | **Verify** — compiles the sketch without uploading, useful to catch errors quickly |
| → (right arrow) | **Upload** — compiles *and* uploads to the board (over the MCU-Link USB connector) |
| 🔍 (magnifying glass), top right | **Serial Monitor** — opens a panel showing whatever the sketch sends with `Serial.print`/`println` |

![buttons](img/buttons.png)

Compiler errors and the upload log show up in the black output pane at the
bottom of the window — if an upload fails, that's the first place to look.

Most sketches in this tutorial print to the Serial Monitor. Set its baud
rate (bottom-right of the Serial Monitor panel) to the sketch's
`Serial.begin()` value, 115200 in every example here — otherwise you'll see
garbled text or nothing at all.

If something doesn't work, see [3. Troubleshooting](#3-troubleshooting).

### 1.7. Check that the board works

The board package has a sketch that tries the board, with nothing connected
to it:

1. Take off any shield and wires
2. Open **File → Examples → mcxBoardCheck → BoardCheck**, and click **Upload**
3. Open the Serial Monitor at 115200, and press the board's RESET button

```
==== BoardCheck ====
Board:   FRDM-MCXA153
Core:    mcx-arduino-core 1.1.0
Clock:   96 MHz
Built:   Dec 24 2026 14:11:23
Timing:  OK: delay(100) took 100002 us
Sensor:  P3T1755 OK: 26.2 degrees C
Analog:  A0 reads 153 (anything from 0 to 1023: nothing is connected)
Button:  SW2 OK: not pressed
Button:  SW3 OK: not pressed
====================
```

The LED lights red, green and blue in turn, and pressing SW2 or SW3 prints a
line. If all that works, so do the board, the cable, the board package and the
upload. When something goes wrong later, run it again: if it still works, the
trouble is in the sketch or the wiring.

## 2. Try It Out

The pins used throughout this chapter are in one picture for each board.
FRDM-MCXA153:

![pins-FRDM-MCXA153](img/pins-FRDM-MCXA153-ard.png)

<details>
<summary>FRDM-MCXA156</summary>

![pins-FRDM-MCXA156](img/pins-FRDM-MCXA156-ard.png)

</details>
<details>
<summary>FRDM-MCXN947</summary>

![pins-FRDM-MCXN947](img/pins-FRDM-MCXN947.png)

</details>
<details>
<summary>FRDM-MCXN236</summary>

![pins-FRDM-MCXN236](img/pins-FRDM-MCXN236.png)

</details>
<details>
<summary>FRDM-MCXC444</summary>

![pins-FRDM-MCXC444](img/pins-FRDM-MCXC444-ard.png)

</details>

> **The pins are 3.3V.** Don't connect a 5V signal to any of them: it can damage
> the board. See [Coming from Arduino UNO](docs/coming_from_uno.md#33v-not-5v).

The sketches run as they are on FRDM-MCXA153. On the other boards these need
a change, and the note in the section says which. Those not listed run as they are.

| Section | FRDM-MCXA156 | FRDM-MCXN947 | FRDM-MCXN236 | FRDM-MCXC444 |
|---|---|---|---|---|
| [2.6](#26-analog-input-analogread) Analog input | — | `A2` for `A0` | — | — |
| [2.7](#27-pwm-output-analogwrite) PWM output | — | `A2` for `A0` | — | `D3` for `PWM0` |
| [2.10](#210-i2c-wire-and-the-on-board-sensor-wire1) I2C sensor | `Wire` for `Wire1` | — | a sensor module | a sensor module |
| [2.11](#211-spi) SPI | R59/R60 | — | — | — |
| [2.12](#212-a-second-serial-port-serial1) `Serial1` | — | other pins | — | no `Serial1` |
| [2.16](#216-ethernet) Ethernet | R59/R60 | on-board Ethernet | — | — |
| [2.20](#220-a-usb-drive-for-the-sketchs-files) USB drive | — | — | R25/R67, or `A0` | — |

2.20 runs as it is on these four, and needs an SD card module on FRDM-MCXA153.

### 2.1. Your first sketch: blink the on-board LED

The board has an RGB LED, whose three colors are `LEDR`, `LEDG` and `LEDB`
(the same names as on Arduino's own boards with one). They are wired
**active-low**: `LOW` turns a LED on, `HIGH` turns it off. `LED_BUILTIN` is
the green one, `LEDG`.

```cpp
#include <Arduino.h>

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_BUILTIN, LOW);   // on
  delay(500);
  digitalWrite(LED_BUILTIN, HIGH);  // off
  delay(500);
}
```

**What you'll see**: click **Upload**, and the green LED blinks once a
second.

### 2.2. Serial output

`Serial` is the serial port that comes out of the MCU-Link USB connector.

```cpp
#include <Arduino.h>

void setup() {
  Serial.begin(115200);
  Serial.println("Hello, world!");
}

void loop() {
}
```

**What you'll see**: open the Serial Monitor (115200 baud), and it shows

```
Hello, world!
```

The sketch prints this once, right after it starts, so the Serial Monitor
may miss it if you open it later. Press the board's **RESET** button (SW1)
to run the sketch again from the start.

### 2.3. Serial input

`Serial` reads what you type, too. Type a number into the Serial Monitor's
input box and press Enter, and `Serial.parseInt()` picks it out:

```cpp
#include <Arduino.h>

void setup() {
  Serial.begin(115200);
}

void loop() {
  if (Serial.available()) {
    int n = Serial.parseInt();
    Serial.print("got: ");
    Serial.println(n);
  }
}
```

**What you'll see**: type `42`, and it shows `got: 42`.

![input_serial](img/input_serial.png)

A second `got: 0` may follow a second later. That's how `parseInt()` works
on every Arduino board: the newline the Serial Monitor sends after the
number is read on its own, and gives 0. Set the Serial Monitor's line
ending (next to the baud rate) to **No Line Ending** to avoid it.

### 2.4. Strings

`String` works the same way as on classic Arduino — build text out of
numbers and other strings with `+`, and pass the result straight to
`Serial.print()`/`println()`:

```cpp
#include <Arduino.h>

int count = 0;

void setup() {
  Serial.begin(115200);
}

void loop() {
  String msg = "reading #" + String(count) + ": " + String(3.3 * count / 10.0, 2) + "V";
  Serial.println(msg);
  count++;
  delay(500);
}
```

**What you'll see**:

```
reading #0: 0.00V
reading #1: 0.33V
reading #2: 0.66V
```

`substring()`, `indexOf()`, `replace()`, `toUpperCase()`/`toLowerCase()`,
`toInt()`/`toFloat()`, and the rest of the usual `String` API are all
available — see
[`examples/Arduino_compatible_API/test_String`](examples/Arduino_compatible_API/test_String).

### 2.5. Digital input and interrupts

The board has two buttons, `SW2` and `SW3`. A button reads `LOW` while it is
pressed, with the pin's pull-up turned on (`INPUT_PULLUP`). This example
toggles the blue LED on a button press, using `attachInterrupt` instead of
checking the button over and over:

```cpp
#include <Arduino.h>

volatile bool sw_pressed = false;
bool led_state = true;

void callback() {
  sw_pressed = true;
}

void setup() {
  Serial.begin(115200);

  pinMode(LEDB, OUTPUT);
  pinMode(SW2, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(SW2), callback, FALLING);

  digitalWrite(LEDB, led_state);
}

void loop() {
  if (sw_pressed) {
    sw_pressed = false;
    led_state = !led_state;
    digitalWrite(LEDB, led_state);
    Serial.println("SW2 pressed");
    delay(100);  // debounce
  }
}
```

**What you'll see**: each press of SW2 turns the blue LED on or off, and the
Serial Monitor shows `SW2 pressed`.

`INPUT_PULLDOWN` is also available, for a button wired the other way
around (reads `HIGH` when pressed).

### 2.6. Analog input: `analogRead`

**You need**: a 10kΩ potentiometer. Connect its ends to `3V3` and `GND`,
and its middle pin to `A0`. (Without it, `A0` just reads noise.) It doesn't
matter which end goes where: swapping them only reverses the direction of the
knob.

<img src="img/wiring/analog_read_A153.svg" alt="A potentiometer on a breadboard, wired to 3V3, A0 and GND of an FRDM-MCXA153" width="650">

The pictures in this chapter show FRDM-MCXA153. The sockets on the other boards
have the same pins in the same order; where the wiring differs, there is another
picture.

<details>
<summary>Wiring on FRDM-MCXN947</summary>

<img src="img/wiring/analog_read_N947.svg" alt="A potentiometer on a breadboard, wired to 3V3, A2 and GND of an FRDM-MCXN947" width="650">

</details>

`analogRead` reads pins `A0`-`A3` and returns a value from 0 (0V) to 1023
(3.3V), as on classic Arduino boards. (`A4`/`A5` can't read analog values on
FRDM-MCXA153; they can on the others.) `analogRead(0)` means `A0` too, as on UNO.

> **On FRDM-MCXN947**: `A0` and `A1` have no ADC, and `analogRead()` of them
> stops the sketch. Connect the potentiometer to `A2`, and use `A2` in place
> of `A0` below.
>
> **On FRDM-MCXN236**: `A3` is the blue LED's pin, and `analogRead(A3)`
> returns `-1`. `A0` works as below.

```cpp
#include <Arduino.h>

void setup() {
  Serial.begin(115200);
}

void loop() {
  int value = analogRead(A0);
  Serial.print("A0 = ");
  Serial.println(value);
  delay(200);
}
```

**What you'll see**: turning the knob moves the number between 0 and 1023:

```
A0 = 512
A0 = 517
```

### 2.7. PWM output: `analogWrite`

**You need**: the potentiometer from 2.6, and an LED with a 1kΩ resistor in
series between `PWM0` and `GND`.

An LED works one way round only. Its **long leg is +** and goes to `PWM0`; its
short leg, on the flat side of the case, is − and goes through the resistor to
`GND`. The other way round it stays dark: turn it. The resistor has no direction.

<img src="img/wiring/analog_write_A153.svg" alt="An LED, a resistor and a potentiometer on a breadboard, wired to an FRDM-MCXA153; the LED's long leg goes to PWM0, its short leg through the resistor to GND" width="750">

<details>
<summary>Wiring on FRDM-MCXN947</summary>

<img src="img/wiring/analog_write_N947.svg" alt="The same circuit on an FRDM-MCXN947, with the potentiometer on A2" width="750">

</details>

<details>
<summary>Wiring on FRDM-MCXC444</summary>

<img src="img/wiring/analog_write_C444.svg" alt="The same circuit on an FRDM-MCXC444, with the LED on D3" width="750">

</details>

`analogWrite` sets how much of the time a pin is high, from 0 (never) to
255 (always), as on classic Arduino. It works on every digital pin. The pins
`PWM0`-`PWM5` have PWM hardware, which is the most exact; on the others a
timer interrupt makes the PWM, which is fine for an LED. This example sets the LED's brightness from the
potentiometer:

> **On FRDM-MCXN947**: use `A2` in place of `A0`, as in 2.6.
>
> **On FRDM-MCXC444**: there's no `PWM0`-`PWM5`. Use `D3` in place of
> `PWM0`. See [PIN_MAPPING_C444.md](PIN_MAPPING_C444.md) for its other PWM
> pins.

```cpp
#include <Arduino.h>

void setup() {
}

void loop() {
  int value = analogRead(A0);
  analogWrite(PWM0, value >> 2);  // 0-1023 -> 0-255
  delay(200);
}
```

**What you'll see**: turning the knob dims and brightens the LED.

The PWM runs at 1kHz; `analogWriteFrequency()` changes it, on the pins with
PWM hardware only.

### 2.8. Timing: `millis` / `micros`

`millis()` and `micros()` count the milliseconds and microseconds since the
board started, as on classic Arduino. `millis()` rolls back to 0 after
about 49 days.

```cpp
#include <Arduino.h>

void setup() {
  Serial.begin(115200);
}

void loop() {
  Serial.print("millis = ");
  Serial.print(millis());
  Serial.print("  micros = ");
  Serial.println(micros());
  delay(500);
}
```

**What you'll see**: both numbers go up, `micros` a thousand times faster:

```
millis = 1500  micros = 1500213
millis = 2000  micros = 2000245
```

### 2.9. Sound: `tone` / `noTone`

**You need**: a **passive** piezo buzzer (one with no oscillator inside, also
sold as a piezo sounder) between `D13` and `GND`. It works either way round; if
yours has a leg marked **+**, connect that one to `D13`.

<img src="img/wiring/tone.svg" alt="A piezo buzzer on a breadboard, one leg wired to D13 and the other one to GND" width="560">

> **Two other kinds look much the same.** An *active* buzzer has an oscillator
> inside and beeps at its own pitch as soon as it gets power, so `tone()` can't
> play notes on it; it does have a + and a −. A *magnetic* one (with a coil)
> can draw more current than a pin can give: don't connect it to a pin without
> a transistor.

`tone()` plays a square wave on **any** digital pin.
One tone plays at a time.

```cpp
#include <Arduino.h>

#define BUZZER_PIN D13

void setup() {
}

void loop() {
  tone(BUZZER_PIN, 440, 200);  // A4, 200ms
  delay(300);
  noTone(BUZZER_PIN);
  delay(700);
}
```

**What you'll see**: a short beep (440Hz) once a second. See
[`examples/Arduino_compatible_API/test_tone`](examples/Arduino_compatible_API/test_tone)
for a melody.

### 2.10. I2C: `Wire` and the on-board sensor (`Wire1`)

FRDM-MCXA153, FRDM-MCXA156 and FRDM-MCXN947 have a P3T1755 temperature sensor
on board, on the second I2C bus, `Wire1` (`Wire` on FRDM-MCXA156), so you can try I2C without wiring anything. This example reads its
temperature register with the standard `Wire` calls, as you would with any
I2C device that has no library:

> **On FRDM-MCXA156**: the sensor is on `Wire`. Use `Wire` in place of
> `Wire1` below.
>
> **On FRDM-MCXN236 and FRDM-MCXC444**: there's no P3T1755 on the board.
> Connect a P3T1755 module to `D18`/`D19` and use `Wire` in place of
> `Wire1` below. Take its power from `3V3`, and check `VCC` and `GND` before
> you plug in the USB cable: swapping them can damage the module.

<details>
<summary>Wiring on FRDM-MCXN236</summary>

<img src="img/wiring/i2c_sensor_N236.svg" alt="A P3T1755 module wired to an FRDM-MCXN236: SCL to D19, SDA to D18, GND to GND, VCC to 3V3" width="700">

</details>

<details>
<summary>Wiring on FRDM-MCXC444</summary>

<img src="img/wiring/i2c_sensor_C444.svg" alt="A P3T1755 module wired to an FRDM-MCXC444: SCL to D19, SDA to D18, GND to GND, VCC to 3V3" width="700">

</details>

```cpp
#include <Arduino.h>

const uint8_t SENSOR_ADDR = 0x48;
const uint8_t TEMP_REG = 0x00;

void setup() {
  Serial.begin(115200);
  Wire1.begin();
}

void loop() {
  Wire1.beginTransmission(SENSOR_ADDR);
  Wire1.write(TEMP_REG);
  Wire1.endTransmission(false);  // repeated start, keep the bus held

  Wire1.requestFrom(SENSOR_ADDR, (size_t)2);
  uint8_t msb = Wire1.read();
  uint8_t lsb = Wire1.read();

  // The temperature register: 2 bytes, MSB first, the value in the top
  // 11 bits, 0.125 degC a step.
  int16_t raw = (int16_t)((msb << 8) | lsb) >> 5;
  Serial.println(raw * 0.125f, 4);

  delay(1000);
}
```

**What you'll see**: the temperature in °C, once a second. Put a finger on
the sensor and it rises:

```
24.1250
24.2500
```

To use a library instead of the registers, see
[`examples/Arduino_compatible_API/onboard_temperature_sensor`](examples/Arduino_compatible_API/onboard_temperature_sensor).

For an I2C device of your own, use `Wire`, on `D18` (SDA) and `D19` (SCL),
the same way, as on a classic Arduino. `Wire.begin()` turns on the pins'
pull-ups, so a short bus needs no resistors; a long one wants 4.7kΩ
pull-ups to 3.3V as well. For a time limit on a stuck bus,
`setWireTimeout()` works as on AVR: see
[API_COMPATIBILITY.md](API_COMPATIBILITY.md#wire-i2c--i3c).

### 2.11. SPI

`SPI` is on `D10` (CS), `D11` (MOSI), `D12` (MISO) and `D13` (SCK), with
the standard `SPISettings`-based API:

> **On FRDM-MCXA156**: `SPI` reaches `D10`/`D11` only with R59/R60 moved to
> 2-3 (see [PIN_MAPPING_A156.md](PIN_MAPPING_A156.md)).

```cpp
#include <Arduino.h>

void setup() {
  SPI.begin();
  pinMode(SS, OUTPUT);
}

void loop() {
  uint8_t data[] = { 0x00, 0x01, 0x02, 0x03 };

  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  digitalWrite(SS, LOW);
  SPI.transfer(data, sizeof(data));
  digitalWrite(SS, HIGH);
  SPI.endTransaction();

  delay(1000);
}
```

**What you'll see**: nothing by itself: this sends four bytes a second to an
SPI device on those pins. To see data come back without one, connect `D11`
to `D12` with a wire, and try
[`examples/Arduino_compatible_API/test_SPI_loopback_with_a_wire`](examples/Arduino_compatible_API/test_SPI_loopback_with_a_wire).

### 2.12. A second serial port: `Serial1`

`Serial1` is a second serial port on `D0` (RX) and `D1` (TX), for talking
to a serial device while `Serial` stays on USB. To try it without one, connect
`D1` to `D0` with a wire:

<img src="img/wiring/serial1_A153.svg" alt="A wire from D1 to D0 on an FRDM-MCXA153" width="500">

> **On FRDM-MCXN947**: `Serial1` is on the MikroBus header's `MB_TX` and
> `MB_RX`, not on `D0`/`D1`. Run the sketch below as it is, and put the wire
> between `MB_TX` and `MB_RX`. `Wire1` uses the same two pins.

<details>
<summary>Wiring on FRDM-MCXN947</summary>

<img src="img/wiring/serial1_N947.svg" alt="A wire from MB_TX to MB_RX on the MikroBus header of an FRDM-MCXN947" width="550">

</details>

> **On FRDM-MCXC444**: there's no `Serial1`. As on UNO R3, `Serial` itself
> is on `D0`/`D1` as well as the USB.

```cpp
#include <Arduino.h>

void setup() {
  Serial.begin(115200);
  Serial1.begin(9600);
}

void loop() {
  Serial1.println("hello from Serial1");
  while (Serial1.available())
    Serial.write(Serial1.read());
  delay(1000);
}
```

**What you'll see**: connect `D1` to `D0` with a wire, and the Serial
Monitor shows what `Serial1` sent and read back:

```
hello from Serial1
```

For a device that doesn't use 8 data bits, no parity and 1 stop bit, give
the format as a second argument, as on AVR: `Serial1.begin(9600, SERIAL_8E1);`.

### 2.13. More functions that work as on UNO

Sketches written for an Arduino UNO can use these as they are, with no
extra `#include`:

- **Pins and pulses**: `shiftOut()`, `shiftIn()`, `pulseIn()`
- **Math**: `min()`, `max()`, `abs()`, `constrain()`, `map()`, `sq()`,
  `radians()`, `degrees()`, `PI`
- **Bits and bytes**: `bitRead()`, `bitWrite()`, `bitSet()`, `bitClear()`,
  `bit()`, `lowByte()`, `highByte()`, `byte`, `word`, `boolean`
- **Random numbers**: `random()`, `randomSeed()`
- **Text from numbers**: `itoa()`, `dtostrf()`, and the rest of AVR's

One difference: `int` is 32 bits here, not 16 as on UNO R3. The full list
is in [API_COMPATIBILITY.md](API_COMPATIBILITY.md).

### 2.14. Keeping data across resets: `EEPROM`

The bundled `EEPROM` library works as on UNO R3, with the same 1KB. What
you store stays through resets, power cycles and uploads of a new sketch.
This sketch counts how many times the board has started:

```cpp
#include <Arduino.h>
#include <EEPROM.h>

void setup() {
  Serial.begin(115200);

  uint32_t starts;
  EEPROM.get(0, starts);
  if (starts == 0xFFFFFFFF)  // never written: every byte reads 0xFF
    starts = 0;
  starts++;
  EEPROM.put(0, starts);

  Serial.print("started ");
  Serial.print(starts);
  Serial.println(" times");
}

void loop() {
}
```

**What you'll see**: each press of the RESET button adds one:

```
started 1 times
started 2 times
```

As with any EEPROM, write when something changes, not on every pass
through `loop()`. The library's own example, `EEPROM_settings` (under
EEPROM in **File → Examples**), keeps a setting you type into the Serial
Monitor.

On FRDM-MCXA153 the EEPROM takes 16KB of the flash, which leaves 112KB for
the sketch. If a sketch that doesn't use EEPROM grows too large, **Tools →
EEPROM → None** gives it all 128KB (what EEPROM kept is lost then).

### 2.15. Two boards on one I2C bus: target mode

**You need**: a second board. Connect `D18` to `D18`, `D19` to `D19` and
`GND` to `GND`. Each board gets its power from its own USB cable: don't connect
`3V3` or `5V` between them.

<img src="img/wiring/i2c_two_boards.svg" alt="Two FRDM-MCXA153 boards with D19, D18 and GND connected" width="800">

`Wire.begin(address)` makes the board an I2C *target* at that address, as
on AVR: the other board, the controller, then writes to it and reads from
it. The target side:

```cpp
#include <Arduino.h>

volatile int received = 0;

void receiveEvent(int howMany) {  // the controller wrote howMany bytes
  while (Wire.available())
    received = Wire.read();
}

void requestEvent() {  // the controller is reading: queue the reply
  Wire.write((uint8_t)(received + 1));
}

void setup() {
  Wire.onReceive(receiveEvent);
  Wire.onRequest(requestEvent);
  Wire.begin(0x08);
}

void loop() {
}
```

The controller side is ordinary `Wire` code: `beginTransmission(0x08)` /
`write()` / `endTransmission()` to send, `requestFrom(0x08, 1)` / `read()`
to get the reply. The handlers run from the I2C interrupt, so keep them
short and do the printing from `loop()`. For a complete pair to try, see
[`examples/Arduino_compatible_API/Wire_target_demo`](examples/Arduino_compatible_API/Wire_target_demo)
and
[`Wire_controller_demo`](examples/Arduino_compatible_API/Wire_controller_demo).

### 2.16. Ethernet

**You need**: a WIZnet W5500 Ethernet module, and the **Ethernet** library
(2.0.2), installed from the IDE's Library Manager. Wire the module as below
(the same pins on every board; INT stays unconnected):

| W5500 module | Board |
|---|---|
| 3.3V / GND | `3V3` / `GND` |
| MOSI / MISO / SCLK | `D11` / `D12` / `D13` |
| CS | `D10` |
| RST | `D8` |

<img src="img/W5500-lite_FRDM-MCXA153.png" alt="A W5500 Lite module on a breadboard wired to FRDM-MCXA153" width="500">

Plug the module into a network with a DHCP server (a home router has one),
or straight into a PC that shares its connection to its wired port (macOS:
Internet Sharing). This sketch takes an address and serves a small page:

> **On FRDM-MCXA156**: `SPI` reaches `D10`/`D11` only with R59/R60 moved to
> 2-3 (see [PIN_MAPPING_A156.md](PIN_MAPPING_A156.md)).
>
> **On FRDM-MCXN947**: the board has Ethernet of its own, on its RJ45
> connector (J16), with the bundled `MCXEthernet` library. No W5500 module
> is needed. The sketch below works with a few changes: include
> `<MCXEthernet.h>` in place of `<SPI.h>` and `<Ethernet.h>`, call
> `Ethernet.begin()` with no MAC address, and leave out the RST pulse,
> `Ethernet.init()` and the `delay(5)`. See
> [its README](hardware/nxp/mcx/libraries/MCXEthernet/README.md).

```cpp
#include <Arduino.h>
#include <SPI.h>
#include <Ethernet.h>

byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };
EthernetServer server(80);

void setup() {
  Serial.begin(115200);

  pinMode(D8, OUTPUT);  // the module's RST: a reset to start from
  digitalWrite(D8, LOW);
  delay(1);
  digitalWrite(D8, HIGH);
  delay(50);

  Ethernet.init(D10);  // the module's CS (D10 is also the default)
  if (Ethernet.begin(mac) == 0) {
    Serial.println("no address from DHCP: check the cable");
    while (true)
      ;
  }
  server.begin();
  Serial.print("open http://");
  Serial.println(Ethernet.localIP());
}

void loop() {
  EthernetClient client = server.accept();
  if (!client)
    return;

  // read the browser's request up to the blank line that ends it
  bool lineIsBlank = true;
  while (client.connected()) {
    if (!client.available())
      continue;
    char c = client.read();
    if (c == '\n' && lineIsBlank)
      break;
    if (c == '\n')
      lineIsBlank = true;
    else if (c != '\r')
      lineIsBlank = false;
  }

  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/plain");
  client.println("Connection: close");
  client.println();
  client.print("A2 reads ");
  client.println(analogRead(A2));
  client.print("up for ");
  client.print(millis() / 1000);
  client.println(" s");

  delay(5);  // let the reply go out before closing
  client.stop();
}
```

**What you'll see**: the Serial Monitor shows the board's address, such as

```
open http://192.168.1.23
```

Open it in a browser on the same network, and the page shows `A2`'s
reading and how long the board has been up. Every board on one network
needs a MAC address of its own: change the last byte for a second one.

The library's own examples (**File → Examples → Ethernet**) work as they
are. HTTPS, IPv6 and Wi-Fi aren't available (see
[API_COMPATIBILITY.md](API_COMPATIBILITY.md#ethernet)).

### 2.17. A serial port on the MCU's own USB: `SerialUSB`

**You need**: a second USB-C data cable, from the **"MCU USB"** connector
(**J8**) to the computer. Keep the MCU-Link USB cable in too: sketches are
still uploaded through it.

`SerialUSB` is one more serial port, on the MCU's own USB, as on Arduino
Zero. It has the same functions as `Serial`, which stays on the MCU-Link
USB, so a sketch can use one port for its data and the other for messages.

> **On the other boards**: the MCU USB connector is **J23** on FRDM-MCXA156,
> **J12** on FRDM-MCXC444, and **J11** on FRDM-MCXN947 and FRDM-MCXN236. The
> sketch runs as it is.

```cpp
#include <Arduino.h>

void setup() {
  Serial.begin(115200);
  SerialUSB.begin();
}

void loop() {
  Serial.println(SerialUSB ? "SerialUSB: open" : "SerialUSB: closed");

  SerialUSB.print("seconds: ");
  SerialUSB.println(millis() / 1000);
  delay(1000);
}
```

**What you'll see**: after the upload, one more port is in **Tools → Port**.
Open the Serial Monitor on the port you upload to, and it says
`SerialUSB: closed` each second. Choose the new port instead, and the Serial
Monitor shows what was sent there:

```
seconds: 12
seconds: 13
```

Before the next upload, set **Tools → Port** back to the MCU-Link's port.

- The port is there only while a sketch that called `SerialUSB.begin()`
  runs. It goes away for a moment at each upload or reset, and the Serial
  Monitor may have to be opened again.
- `SerialUSB` is true only while a program on the computer has the port
  open, and what is sent while it is closed is lost. To wait for the Serial
  Monitor, put `while (!SerialUSB);` after `begin()`, but the sketch then
  doesn't start without a computer.
- USB has no baud rate, so `begin()` needs no number.
- On Linux, "Permission denied" when this port is opened means your user may
  not use serial ports (probe-rs's udev rules open only the MCU-Link's).
  Run `sudo usermod -aG dialout $USER` once (the group is `uucp` on Arch
  Linux), then log out and in again.
- On FRDM-MCXA153 and FRDM-MCXA156, `D13` reads HIGH while a cable is in the
  MCU USB connector (see the board's pin mapping).

### 2.18. The board as a USB keyboard or mouse

**You need**: the second cable of [2.17](#217-a-serial-port-on-the-mcus-own-usb-serialusb),
in the **"MCU USB"** connector (**J8**; the other boards' are listed there),
and the `Keyboard` library by Arduino: **Tools → Manage Libraries...**,
search for `Keyboard`, and install it. For a mouse, install `Mouse`.

```cpp
#include <Keyboard.h>

void setup() {
  pinMode(SW2, INPUT_PULLUP);
  Keyboard.begin();
}

void loop() {
  if (digitalRead(SW2) == LOW) {
    Keyboard.println("Hello from my board");
    while (digitalRead(SW2) == LOW)
      ;
    delay(50);
  }
}
```

**What you'll see**: click in a text editor on the computer and press
**SW2**, and the line is typed there, as if on a keyboard.

> **Type only when asked to.** The text goes to whatever window is in front.
> A sketch that types by itself in `loop()` types into the IDE too. If one
> does, unplug the cable from the MCU USB connector, then upload another
> sketch through the MCU-Link USB.

- While compiling, the IDE says the library may be incompatible with your
  board. It works: the library's list of boards just doesn't name these.
- macOS opens its Keyboard Setup Assistant the first time. Quit it: the
  board has no keys for it to ask for, and it types without it.
- The text is sent as the keys of a US keyboard. Turn off Japanese (or
  other) input on the computer first. If its keyboard layout isn't US,
  some symbols come out as others; `Keyboard.begin()` takes a layout, such
  as `KeyboardLayout_de_DE`, for the ones the library has.
- `Mouse` works the same way: `Mouse.begin()`, `Mouse.move(x, y)`,
  `Mouse.click()`. The IDE's own sketches for both are in **File → Examples
  → 09.USB**; some of them need buttons or a joystick on the pins.
- `SerialUSB` can be used in the same sketch, on the same cable.

### 2.19. The board as a USB MIDI device

**You need**: the second cable of [2.17](#217-a-serial-port-on-the-mcus-own-usb-serialusb),
in the **"MCU USB"** connector. The `MIDIUSB` library comes with
mcx-arduino-core, so there is nothing to install.

```cpp
#include <MIDIUSB.h>

void setup() {
  pinMode(SW2, INPUT_PULLUP);
}

void loop() {
  if (digitalRead(SW2) == LOW) {
    MidiUSB.sendMIDI({0x09, 0x90, 60, 100});  // note on: middle C, velocity 100
    delay(250);
    MidiUSB.sendMIDI({0x08, 0x80, 60, 0});    // note off
    while (digitalRead(SW2) == LOW)
      ;
    delay(50);
  }
}
```

**What you'll see**: open the [MIDI check page](https://teddokano.github.io/mcx-arduino-core/midi_check.html)
in Chrome or Edge, press **Start**, allow MIDI, and choose your board
(`FRDM-MCXA153`). Press **SW2** on the board, and the page plays the note.

- The board sends notes, not sound. Any program that takes a MIDI keyboard
  can play them, such as GarageBand on a Mac or a DAW.
- A message is four numbers: the kind of message (`0x09` for note on, `0x08`
  for note off, `0x0B` for a control change), then the three bytes of MIDI
  itself. The channel is in the second number: `0x90` is channel 1, `0x91`
  channel 2.
- `MidiUSB.read()` returns the next message from the computer; its `header`
  is 0 when there is none.
- More sketches are in **File → Examples → MIDIUSB**: `PlayScale` and
  `ReceiveNotes`.
- The interface is that of Arduino's own `MIDIUSB` library, so sketches
  written for that build here too. `SerialUSB`, and the `Keyboard` and
  `Mouse` libraries of 2.18, can be used in the same sketch, on the same
  cable.

### 2.20. A USB drive for the sketch's files

**You need**: the second cable of [2.17](#217-a-serial-port-on-the-mcus-own-usb-serialusb),
in the **"MCU USB"** connector. The `UsbDrive` library comes with
mcx-arduino-core. FRDM-MCXA153 has no flash to spare for a drive and needs an
SD card module: the
[UsbDrive guide](docs/usb_drive_guide.md#experimental-an-sd-card) has the
wiring and the two lines to add.

> **On FRDM-MCXN236**: `A2` needs R67 removed (see
> [PIN_MAPPING_N236.md](PIN_MAPPING_N236.md)). Without that, use `A0` in place
> of `A2` below.

The sketch reads `A2` a hundred times into a file in the board's flash, then
shows the file to the computer on a USB drive.

```cpp
#include <UsbDrive.h>

void setup() {
  UsbDriveFile file = UsbDrive.open("/readings.csv", "w");

  file.println("ms,A2");
  for (int i = 0; i < 100; i++) {
    file.print(millis());
    file.print(',');
    file.println(analogRead(A2));
    delay(10);
  }
  file.close();

  UsbDrive.begin();  // from here on, the computer has the drive
}

void loop() {
}
```

**What you'll see**: a drive named **MCX DRIVE** shows up on the computer,
with `readings.csv` in it, which opens in a spreadsheet.

- **Eject the drive on the computer** before you unplug the cable, press RESET
  or upload another sketch, as with a USB memory stick.
- Only one side can write at a time. Up to `UsbDrive.begin()` it is the
  sketch, then the computer, and after the eject the sketch again.
- The files stay in the flash without power, and through uploads.
- Writing wears the flash: write now and then, not on every pass through
  `loop()`.
- More sketches are in **File → Examples → UsbDrive**. `LogAndShow` keeps a log and hands
  it to the computer when you press SW2.
- The [UsbDrive guide](docs/usb_drive_guide.md) has the rest: the size of the
  drive on each board, all the functions, how often to write, SD cards, and
  what to do when something goes wrong.

## 3. Troubleshooting

### 3.1. Nothing shows up under Tools → Port

- Try a different USB-C cable — make sure it's a data cable, not
  charge-only (see [1.1](#11-what-you-need))
- Make sure you're plugged into the **MCU-Link USB** connector, not **MCU USB**
  (J15 and not J8 on FRDM-MCXA153; see [1.4](#14-which-usb-connector-to-use))
- Unplug and replug the board, or try a different USB port on your
  computer
- If it's `SerialUSB`'s port that is missing, see
  [3.12](#312-a-port-or-a-drive-on-the-mcus-own-usb-doesnt-show-up)

### 3.2. Upload fails

- On Linux, run the two commands in [1.3](#13-on-linux-let-the-ide-reach-the-board)
  once, then unplug and replug the board
- "LinkServer not found" means **Tools → Upload method** is set to
  LinkServer, which isn't installed. Set the menu back to **probe-rs**, or
  install LinkServer as [README.md](README.md#installing-linkserver)
  describes. FRDM-MCXC444 has no such menu: it always needs LinkServer
- With more than one board connected, select this board's port under
  **Tools → Port**: the sketch is written to the board on that port
- On Windows, check **Device Manager** for a driver problem (a yellow
  warning icon) on the board's entry
- Close any other program that might be holding the port open (another
  Serial Monitor instance, a terminal program, etc.)
- A line such as "Written on try 2 of 3" is not an error: the first try
  failed and the next one wrote the sketch (this happens on some boards)

### 3.3. Serial Monitor shows garbled text or nothing

- Set its baud rate to the sketch's `Serial.begin()` value (see
  [1.6](#16-a-quick-tour-of-the-arduino-ide-toolbar))
- Make sure the upload finished ("Done uploading" in the output pane)
- A line printed in `setup()` comes out once, right after the sketch
  starts: press the RESET button to see it again

### 3.4. The red LED blinks SOS

The sketch stops, and the red LED blinks SOS (`... --- ...`):

- The core stopped the sketch on purpose. The Serial Monitor shows why, in
  a line starting with `error:`, repeated every few seconds (at the
  sketch's baud rate, or 115200 if it never called `Serial.begin()`)
- `error: HardFault: ...` means the program itself crashed: a bad pointer,
  a stack overflow (too much in local variables, or recursion that never
  ends), and so on. The `PC 0x...` in that line is where it happened. To
  turn it into a source line, run `arm-none-eabi-addr2line -e <sketch>.elf
  0x...` on the `.elf` from the build (**Sketch → Export Compiled Binary**
  puts one under `build/` in the sketch folder)

### 3.5. The port shows no board name

Tools → Port shows the port without the board's name, or the board isn't
selected by itself:

- The board package reads the board's name from the MCU-Link and shows it
  next to the port. If another installed core for NXP boards, such as
  Zephyr Community Boards, matches every MCU-Link port by its USB ID alone,
  the port matches more than one board and the IDE doesn't choose: it
  shows the port alone, or the board last used with it
- Select the board under **Tools → Board** (the one ending in
  "(mcx-arduino-core)"); uploading works as usual. If you don't use the
  other core, removing it in the Boards Manager lets the IDE choose by
  itself again
- An MCU-Link that stores no board name shows no name either, and is chosen
  the same way

### 3.6. A sketch that built before fails with Zephyr errors

The output pane shows `zephyr_contrib` or `arm-zephyr-eabi`, with an error
such as "'A2' was not declared in this scope", or `PWM0` being a
`PWM_Type *`:

- The selected board has changed to another core's board. Every FRDM
  board's MCU-Link has the same USB ID, so another installed core for NXP
  boards, such as Zephyr Community Boards, matches the same port, and
  picking the port from the board selector at the top of the window can
  switch to its board
- Pick the board again under **Tools → Board** (the one ending in
  "(mcx-arduino-core)"), and the port under **Tools → Port**. If you don't
  use the other core, removing it in the Boards Manager stops this from
  happening

### 3.7. An older sketch fails with "'RED' was not declared in this scope"

The same can happen for `GREEN`, `BLUE`, `SPI_CS`, `SPI_MOSI`, `ARD_SCK`
and the like:

- These names went in 1.0.0 (0.14.0 warned that they would). Use `LEDR`,
  `LEDG` and `LEDB` for the RGB LED, and `SS`, `MOSI`, `MISO` and `SCK`
  for the Arduino header's SPI pins: the same pins under the names other
  Arduino cores use
- If the sketch gives `PWM0`-`PWM5` as numbers (in `analogWrite()`, say),
  write the names instead: their numbers changed in 1.0.0, and a number
  still builds but drives another pin

### 3.8. Updating fails on Windows with "Access is denied"

Boards Manager says "Cannot upgrade platform: ...
mcx-discovery-windows-amd64.exe: Access is denied":

- This happens when updating from 0.12.0–1.0.0 to 1.0.0. Update straight
  to 1.0.1 or later instead, with the IDE left open
- If that fails too, follow the steps in the README's
  [Installation](README.md#installation)

### 3.9. An I2C sensor or display isn't found

The library's `begin()` fails, or the I2C scanner finds nothing:

- Check that the part is on `D18` (SDA) and `D19` (SCL), the two pins past
  `AREF`, not on `A4`/`A5`. Most boards for UNO R3 use either pair. If yours is a
  shield wired to `A4`/`A5`, see
  [Coming from Arduino UNO](docs/coming_from_uno.md#i2c-is-not-on-a4a5)
- `Wire` is the header's bus. The on-board sensor is on `Wire1` on every board
  but FRDM-MCXA156, so a scan of `Wire` doesn't find it
- Power the part from `3V3`, and connect its `GND` to the board's
- Try the part's other address: many have two, set by a pin or a jumper
- Long wires need pull-up resistors, 4.7kΩ to 3.3V on both lines

### 3.10. The sketch stops at `analogRead()`

The Serial Monitor shows a line starting with `error:`, and the red LED blinks SOS:

- That pin has no analog input on this board: `A4`/`A5` on FRDM-MCXA153, and
  `A0`/`A1` on FRDM-MCXN947. Use another `A` pin: the board's pin mapping lists
  those that work
- On FRDM-MCXN236, `analogRead(A3)` returns `-1` instead: `A3` is the blue LED

### 3.11. The LED does the opposite of what it should

`digitalWrite(LED_BUILTIN, HIGH)` turns it **off**: the on-board LEDs light when
the pin is `LOW`. A sketch that blinks looks the same either way; one that shows a
state, such as "on while the button is pressed", needs `HIGH` and `LOW` swapped.

### 3.12. A port or a drive on the MCU's own USB doesn't show up

`SerialUSB`, the keyboard, MIDI and the USB drive (2.17 to 2.20):

- There has to be a cable in the **MCU USB** connector as well (the table in
  [1.1](#your-board) has its number), a data cable
- The sketch has to be running. Check for a red SOS, and press RESET
- With several boards on one computer, the last one may get no port: a computer
  sets aside a limited share of USB for each. Unplug the others, or use a USB
  connector on another side of the computer, not another one on the same hub

### 3.13. Asking for help

If none of this helps, open an issue on the
[GitHub repo](https://github.com/teddokano/mcx-arduino-core/issues/new/choose). Its
form asks for the board, the version of mcx-arduino-core, your OS, the whole error
message, and what BoardCheck printed ([1.7](#17-check-that-the-board-works)). The
[README.md](README.md) has more detail too.

## Where to go next

- [Coming from Arduino UNO](docs/coming_from_uno.md) — what is different, and what to check before using a UNO shield or sketch
- [Bundled libraries](docs/bundled_libraries.md) — what each of the twelve bundled libraries is for, with a short sketch: timers (`mcxTicker`, `MsTimer2`, `TimerOne`), servos (`Servo`, `mcxRCServo`), `EEPROM`, `MCXEthernet`, the watchdog (`WDT`), USB (`HID`, `MIDIUSB`, `UsbDrive`) and `mcxPinState`
- [API_COMPATIBILITY.md](API_COMPATIBILITY.md) — full API support table, with the details this tutorial leaves out
- Pin mapping: [FRDM-MCXA153](PIN_MAPPING_A153.md), [FRDM-MCXA156](PIN_MAPPING_A156.md), [FRDM-MCXN947](PIN_MAPPING_N947.md), [FRDM-MCXN236](PIN_MAPPING_N236.md), [FRDM-MCXC444](PIN_MAPPING_C444.md)
- [`examples/Arduino_compatible_API/`](examples/Arduino_compatible_API) — one focused sketch per feature
- [`examples/Arduino_compatible_API/test_combined_peripherals`](examples/Arduino_compatible_API/test_combined_peripherals) — everything running at once
- [Debugging](README.md#debugging) — breakpoints, stepping and variables in the IDE, with its Debug button
- [CHANGELOG.md](CHANGELOG.md) — what changed between versions
- Advanced guides, past the standard Arduino API:
  [files on a USB drive with UsbDrive](docs/usb_drive_guide.md),
  [calling the MCUXpresso SDK directly](docs/advanced_sdk_tuning.md),
  [native I3C via r01lib](docs/advanced_r01lib_i3c.md), and
  [debugging pin ownership with mcxPinState](docs/mcxpinstate_guide.md)
