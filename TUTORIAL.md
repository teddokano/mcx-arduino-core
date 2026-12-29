# mcx-arduino-core Tutorial

Run an NXP FRDM board as an Arduino. **The board and one USB cable are all you
need.** You'll blink an LED, print some text, use a button and read the
temperature.

日本語版はこちら → [TUTORIAL.ja.md](TUTORIAL.ja.md)

**Sections 1 to 4 are also a [video](https://youtu.be/LaySKRQh7mo)** (6 minutes). Copy the URL and the
sketches from this page as you watch.

<a href="https://youtu.be/LaySKRQh7mo"><img src="https://img.youtube.com/vi/LaySKRQh7mo/mqdefault.jpg" alt="Video: getting started with NXP FRDM boards in the Arduino IDE" width="320"></a>

**No board yet?** Try the same sketches in the browser, in [MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=en).
**Never written code?** [Your first code](docs/beginner/first_code.md) explains how to read and write a sketch.

<a name="1-installation"></a><a name="11-what-you-need"></a><a name="12-get-the-arduino-ide"></a><a name="13-on-linux-let-the-ide-reach-the-board"></a><a name="14-which-usb-connector-to-use"></a><a name="15-install-the-board-package"></a><a name="16-a-quick-tour-of-the-arduino-ide-toolbar"></a><a name="17-using-another-board"></a><a name="2-try-it-out"></a><a name="21-your-first-sketch-blink-the-on-board-led"></a><a name="22-serial-output"></a>
## What you need

- **A board**: FRDM-MCXA153, FRDM-MCXA156, FRDM-MCXN947, FRDM-MCXN236 or
  FRDM-MCXC444 ([which one?](docs/beginner/parts_and_wiring.md#which-board))
- **A USB-C cable** that carries **data**. A charge-only one doesn't work
- **A computer** with macOS, Windows or Linux
- **Arduino IDE 2.x**: if you don't have it yet, download the one for your
  computer from [arduino.cc/en/software](https://www.arduino.cc/en/software) and
  install it. It is free. If you have it, any 2.x will do (the old 1.8.x looks
  different, and the steps here don't fit it)

## 1. Add the board to the IDE

You do this once.

1. Open the Arduino IDE's **Preferences** (**Arduino IDE → Preferences** on
   macOS, **File → Preferences** on Windows and Linux).
2. Paste this line into **Additional boards manager URLs**, and click **OK**.

   ```
   https://raw.githubusercontent.com/teddokano/mcx-arduino-core/main/package_nxp_mcx_index.json
   ```

   If there is another URL already, **keep it and add this one**: the button at
   the right of the field lets you write one on each line.

   <img src="img/tutorial_preference_dialog.png" alt="The Preferences window with the line in Additional boards manager URLs" width="450">
3. Install the boards in the **Boards Manager**. The numbers are those in the
   picture.

   <img src="img/wiring/install.svg" alt="The Arduino IDE's Boards Manager: 1 is the board icon, second from the top on the left, 2 the search box, 3 NXP FRDM MCX Series by Tedd OKANO" width="700">

   - **1**: Click the board icon, second from the top on the left (or
      **Tools → Board → Boards Manager** in the menu).
   - **2**: Type `nxp mcx` in the search box.
   - **3**: Click **INSTALL** on **NXP FRDM MCX Series**, the one **by Tedd OKANO**.
      Leave the version next to it as it is: **the latest one is already
      chosen**.

   It downloads 300 to 350 MB, which can take several minutes, and takes about
   1 GB once installed. When it says **installed**, you are done.

If the search doesn't find it, or installing fails, see
[It isn't in the Boards Manager, or installing fails](docs/troubleshooting.md#it-isnt-in-the-boards-manager-or-installing-fails).

> **One more step for FRDM-MCXC444**: this board is written with NXP's
> LinkServer. Install it as in
> [Installing LinkServer](README.md#installing-linkserver): the download needs an
> **NXP account**. The other boards don't need it.

<details>
<summary><b>On Linux</b>: let the IDE write to the board</summary>

Run these two commands once.

```bash
curl -fsSL https://probe.rs/files/69-probe-rs.rules | sudo tee /etc/udev/rules.d/69-probe-rs.rules > /dev/null
```

```bash
sudo udevadm control --reload && sudo udevadm trigger
```

</details>

## 2. Plug the board in

The board has two USB connectors. **Hold it with them at the top, and use the
one on the right** (MCU-Link).

<img src="img/wiring/usb_connectors.svg" alt="The five boards with a cable in the MCU-Link connector: J15 on FRDM-MCXA153, J21 on FRDM-MCXA156, J17 on FRDM-MCXN947, J10 on FRDM-MCXN236 and J13 on FRDM-MCXC444" width="1000">

A few small LEDs light up: the green ones are for power and MCU-Link, and the
red one is MCU-Link's. **The red one may fade in and out. That is normal.**

In the IDE's menus, choose two things. The numbers are those in the picture.

<img src="img/wiring/board_and_port.svg" alt="The Arduino IDE's Tools menu: 1 is Board, then NXP FRDM MCX Series, where the boards are, 2 is Port with the board's port" width="700">

1. **Tools → Board → NXP FRDM MCX Series**: your board. Its name ends in
   **(mcx-arduino-core)**
2. **Tools → Port**: the board's port, such as `/dev/cu.usbmodem...` on macOS,
   `COM3` on Windows or `/dev/ttyACM0` on Linux. It may come without the
   board's name

If there is no port, try another cable, and check that it is in the right-hand
connector.

## 3. Blink the LED

Open a new sketch (**File → New Sketch**). **Delete everything in it**, and paste
this:

```cpp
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

Now write the sketch to the board. The numbers are those in the picture.

<img src="img/wiring/upload.svg" alt="The Arduino IDE's window: 1 is the second round button at the top left, a right arrow, 2 the message Done uploading. at the bottom right" width="700">

1. Click the **→** button (Upload) at the top left.
2. Wait until **Done uploading.** shows at the bottom right. The first time
   takes a little longer. The message **goes away after a few seconds**: if you
   missed it, check as below.

**The board's green LED blinks once a second**. It is in a different place on
each board: look for "LED" in the picture. The small green ones that are always
on are for power and MCU-Link.

<img src="img/wiring/led_and_buttons.svg" alt="Where the LED, the RESET button and SW2 are on the five boards, with the USB connectors at the top. The LED is at the bottom left on FRDM-MCXA153, bottom right on FRDM-MCXA156, halfway down on the right on FRDM-MCXN947, bottom left on FRDM-MCXN236, and a little up and left of the middle on FRDM-MCXC444. RESET is at the top right on all of them. SW2 is at the bottom left on FRDM-MCXA153 and at the bottom right on the others" width="1000">

**A new board may blink before you upload anything**: that is a demo it comes
with. To see that your own sketch is running, change both `500` to `100` and
upload again. **If it blinks faster, it worked.**

**If it doesn't blink, or not faster**, look for red text in the panel at the
bottom of the IDE. If it says `redefinition of 'void setup()'`, some of the old
text is still there: delete everything and paste again. If it says something
else, check the board and the port you chose in 2, and upload again.
If that doesn't help, see
[Upload fails](docs/troubleshooting.md#upload-fails).

Everything is set up. Now change it a little:

- Change only the first `100` to `900`: it stays on for longer than it is off.
- Change `LED_BUILTIN` to `LEDR` or `LEDB`: it blinks red or blue.

On this board `LOW` turns an LED on, and `HIGH` turns it off.

## 4. Print some text

The board sends text to the computer. **Delete the whole sketch** you had, and
paste this:

```cpp
int count = 0;

void setup() {
  Serial.begin(115200);
}

void loop() {
  Serial.print("Hello! ");
  Serial.println(count);
  count++;
  delay(1000);
}
```

The text comes out in the IDE's **Serial Monitor**. The numbers are those in the
picture.

<img src="img/wiring/serial_monitor.svg" alt="The Arduino IDE's window: 1 is the button at the far top right, 2 the speed at the right of the panel that opens, 3 the text from the board" width="700">

Upload the sketch first, as you did for the LED. Then:

1. Click the button at the **far top right**. The Serial Monitor opens at the
   bottom of the window. If you can't find the button, the menu
   **Tools → Serial Monitor** opens it too.
2. Set the speed, at the right of that panel, to **115200 baud**, the number in
   the sketch's `Serial.begin(115200)`. With another speed you get unreadable
   characters such as `�`.
3. `Hello! 0`, `Hello! 1`, `Hello! 2` and so on come out, **one more line every
   second**.

- **It is fine if the numbers don't start at 0**: the sketch was running before
  you opened the monitor. To see `Hello! 0`, press **SW1 (RESET)** on the board,
  and the sketch starts over (it is in [the picture in 3](#3-blink-the-led)).
- **Unreadable characters stay** after you set the speed. If the new lines are
  readable, all is well.
- **If nothing comes out**, check the speed in step 2 first too.

## 5. Light it with a button

The LED is on while you hold the board's button **SW2**. With the USB connectors
at the top, SW2 is at the **bottom left on FRDM-MCXA153, and at the bottom right
on the other boards** (see [the picture in 3](#3-blink-the-led)).

**Delete the whole sketch** you had, paste this and upload it:

```cpp
void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(SW2, INPUT_PULLUP);
}

void loop() {
  digitalWrite(LED_BUILTIN, digitalRead(SW2));
}
```

The button reads `LOW` while it is pressed and `HIGH` when it isn't. `LOW` also
turns the LED on, so the sketch just passes on what it reads.

**Try this**: make SW3 light another color. Add a `pinMode` for `SW3` and one for `LEDR`, and one more `digitalWrite`.

## 6. Read the temperature

This reads the temperature sensor on the board. It is for **FRDM-MCXA153,
FRDM-MCXA156 and FRDM-MCXN947**: FRDM-MCXN236 and FRDM-MCXC444 have no
temperature sensor, so skip it on those.

Here too, **delete the whole sketch** you had, then paste and upload:

```cpp
#include <Wire.h>

// where the sensor is connected depends on the board
#ifdef FRDM_MCXA156
#define SENSOR Wire
#else
#define SENSOR Wire1
#endif

void setup() {
  Serial.begin(115200);
  SENSOR.begin();
}

void loop() {
  SENSOR.beginTransmission(0x48);  // the sensor's address
  SENSOR.write(0x00);              // its temperature register
  SENSOR.endTransmission(false);

  SENSOR.requestFrom(0x48, 2);
  int high = SENSOR.read();
  int low = SENSOR.read();
  int16_t raw = (high << 8) | low;

  Serial.println(raw / 256.0);  // degrees C
  delay(1000);
}
```

The Serial Monitor, opened as in [4](#4-print-some-text), shows the temperature
once a second. Put a finger on the sensor, and it goes up. The sensor is a small
black part marked `P1755`; the board has `U8` printed next to it on
FRDM-MCXA153, `U5` on FRDM-MCXA156 and `U6` on FRDM-MCXN947.

**Try this**: open **Tools → Serial Plotter** and put your finger on the sensor. The numbers become a curve.

## If something doesn't work

[Troubleshooting](docs/troubleshooting.md) goes by what you see. For an `error:` while the sketch is built, see
[A mistake in the sketch](docs/troubleshooting.md#a-mistake-in-the-sketch). If there is no
port, try another cable first, and check that it is in the right-hand connector.

## What next?

One thing before you connect any parts: **the pins are 3.3V. Don't connect a 5V
signal to them.**

| I want to | See |
|---|---|
| Learn by playing: small missions, with or without the board | [MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=en) |
| Make something, step by step | [Small projects](docs/beginner/projects.md) |
| Buy parts, and wire them | [Choosing a board and parts](docs/beginner/parts_and_wiring.md) |
| Read a knob or a sensor | [`analogRead`](docs/more_sketches.md#analog-input-analogread) |
| Change an LED's brightness | [`analogWrite`](docs/more_sketches.md#pwm-output-analogwrite) |
| Play a sound | [`tone`](docs/more_sketches.md#sound-tone--notone) |
| Get on the network | [Ethernet](docs/more_sketches.md#ethernet) |
| See the other sketches | [More sketches](docs/more_sketches.md), or watch nine of them in a [video](https://youtu.be/AUmUq4kav94) (3 minutes) |
| Make a keyboard, a MIDI device or a USB drive | [USB guide](docs/usb_guide.md) |
| Use a library for servos, timers and so on | [Bundled libraries](docs/bundled_libraries.md) |
| Use a sketch or a shield made for UNO | [Coming from Arduino UNO](docs/coming_from_uno.md) |
| Stop the sketch and look inside | [Debugging](README.md#debugging) |
| Look up a function | [API_COMPATIBILITY.md](API_COMPATIBILITY.md) |

**Asking an AI to write a sketch?** Give it this link as well. AI tools don't know these boards well, and
without it they often pick the wrong pins, or names that no longer exist (put your own board's name in):

```
Read https://teddokano.github.io/mcx-arduino-core/llms.txt first. My board is FRDM-MCXA153.
```

## Sections that moved

These used to be on this page:

- <a name="23-serial-input"></a><a name="24-strings"></a><a name="25-digital-input-and-interrupts"></a><a name="26-analog-input-analogread"></a><a name="27-pwm-output-analogwrite"></a><a name="28-timing-millis--micros"></a><a name="29-sound-tone--notone"></a><a name="210-i2c-wire-and-the-on-board-sensor-wire1"></a><a name="211-spi"></a><a name="212-a-second-serial-port-serial1"></a><a name="213-more-functions-that-work-as-on-uno"></a><a name="214-keeping-data-across-resets-eeprom"></a><a name="215-two-boards-on-one-i2c-bus-target-mode"></a><a name="216-ethernet"></a>A sketch for each feature (2.3 to 2.16) → [More sketches](docs/more_sketches.md)
- <a name="3-troubleshooting"></a><a name="31-nothing-shows-up-under-tools--port"></a><a name="32-upload-fails"></a><a name="33-serial-monitor-shows-garbled-text-or-nothing"></a><a name="34-the-red-led-blinks-sos"></a><a name="35-the-port-shows-no-board-name"></a><a name="36-a-sketch-that-built-before-fails-with-zephyr-errors"></a><a name="37-an-older-sketch-fails-with-red-was-not-declared-in-this-scope"></a><a name="38-updating-fails-on-windows-with-access-is-denied"></a>Troubleshooting (chapter 3) → [Troubleshooting](docs/troubleshooting.md)
