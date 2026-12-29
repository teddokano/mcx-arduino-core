# Troubleshooting

Run [BoardCheck](#check-that-the-board-works) first: it tells a problem with the board or the cable from one in the sketch or the wiring.

日本語版はこちら → [troubleshooting.ja.md](troubleshooting.ja.md)

| What happens | See |
|---|---|
| The boards can't be added | [Not found, or it fails](#it-isnt-in-the-boards-manager-or-installing-fails) |
| No port | [Nothing shows up](#nothing-shows-up-under-tools--port), [no board name](#the-port-shows-no-board-name), [the MCU's own USB](#a-port-or-a-drive-on-the-mcus-own-usb-doesnt-show-up) |
| An error in the sketch | [A mistake in the sketch](#a-mistake-in-the-sketch) (`expected ';'`, `was not declared` and so on) |
| It doesn't upload or build | [Upload fails](#upload-fails), [`redefinition`](#redefinition-of-void-setup), [Zephyr errors](#a-sketch-that-built-before-fails-with-zephyr-errors), [`cannot specify '-o'`](#nothing-builds-cannot-specify--o), [`can't create`](#nothing-builds-on-windows-cant-create-with--in-the-path), [`RED` not declared](#an-older-sketch-fails-with-red-was-not-declared-in-this-scope) |
| Wrong text | [Serial Monitor](#serial-monitor-shows-garbled-text-or-nothing) |
| The sketch stops | [Red SOS](#the-red-led-blinks-sos), [`analogRead()`](#the-sketch-stops-at-analogread) |
| A part doesn't work | [I2C part not found](#an-i2c-sensor-or-display-isnt-found), [LED the wrong way](#the-led-does-the-opposite-of-what-it-should) |
| It doesn't update | [Access is denied](#updating-fails-on-windows-with-access-is-denied) |
| None of these | [Asking for help](#asking-for-help) |

## Check that the board works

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

## It isn't in the Boards Manager, or installing fails

If searching for `nxp mcx` doesn't find it:

- Open **Additional boards manager URLs** in **Preferences**, and check that
  [the tutorial's URL](../TUTORIAL.md#1-add-the-board-to-the-ide) is there up to
  the `.json` at its end, with nothing extra around it. Click **OK** after
  pasting
- If you have other URLs too, check that each is on its own line (the button at
  the right of the field opens them)
- Quit the IDE and open it again: it reads the list again
- An error such as "Download failed" at the bottom right means the list couldn't
  be downloaded. Open the URL in a web browser: if a page of text shows up, the
  URL and the network are fine. If not, a company's or a school's network may be
  blocking it

If installing stops halfway:

- Click **INSTALL** again: it downloads 300 to 350 MB, and fails if the
  connection drops
- Check the free disk space: it takes about 1 GB once installed, and more while
  installing

## Nothing shows up under Tools → Port

- Try a different USB-C cable — make sure it's a data cable, not
  charge-only (see [What you need](../TUTORIAL.md#what-you-need))
- Make sure you're plugged into the **MCU-Link USB** connector, not **MCU USB**
  (the right-hand one with the USB connectors at the top; see ["Plug the board in"](../TUTORIAL.md#2-plug-the-board-in))
- Unplug and replug the board, or try a different USB port on your
  computer
- If it's `SerialUSB`'s port that is missing, see
  [A port or a drive on the MCU's own USB doesn't show up](#a-port-or-a-drive-on-the-mcus-own-usb-doesnt-show-up)

## Upload fails

- On Linux, run the two commands in [the tutorial's "Add the board to the IDE"](../TUTORIAL.md#1-add-the-board-to-the-ide)
  once, then unplug and replug the board
- "LinkServer not found" means **Tools → Upload method** is set to
  LinkServer, which isn't installed. Set the menu back to **probe-rs**, or
  install LinkServer as [README.md](../README.md#installing-linkserver)
  describes. FRDM-MCXC444 has no such menu: it always needs LinkServer
- With more than one board connected, select this board's port under
  **Tools → Port**: the sketch is written to the board on that port
- On Windows, check **Device Manager** for a driver problem (a yellow
  warning icon) on the board's entry
- Close any other program that might be holding the port open (another
  Serial Monitor instance, a terminal program, etc.)
- A line such as "Written on try 2 of 3" is not an error: the first try
  failed and the next one wrote the sketch (this happens on some boards)

## A mistake in the sketch

An error while the sketch is being built is nearly always a typing mistake in it. The board is fine, and still runs the
sketch it had. The red text in the Output pane says where and why:

```
sketch.ino:7:13: error: expected ';' before 'digitalWrite'
```

`7:13` is line 7, character 13, and the reason comes after `error:`. Three things help:

- **Start with the first `error:`.** One mistake can cause many. Correct it, and build again
- **If that line looks right, look at the one above.** A missing `;` or `)` sometimes shows only when the next line comes
- **`note:` is a clue and `warning:` is advice.** What stops the build is `error:`

| You see | What to do |
|---|---|
| `expected ';' before ...` | Add the `;` at the end of the instruction |
| `expected ')' before ...` | Add the `)`, or the `,` between the values inside `( )` |
| `expected '}' at end of input` | Add a `}`. The `note: to match this '{'` line shows the `{` that has no partner |
| `expected declaration before '}' token` | Remove a `}`: there is one too many |
| `'digitalwrite' was not declared in this scope` | The name isn't known. Check capital letters and spelling. Make a variable first, as in `int count = 0;`. Put text to show between `" "` |
| `... has no member named 'printline'` | The name after the `.`, as in `Serial.`, is wrong |
| `lvalue required as left operand of assignment` | Use `==`, not `=`, to compare in an `if` |
| `missing terminating " character` | Close the `"` |
| `extended character ... is not valid in an identifier` | A curly quote (`“ ”`) or another special character got in, often by copying. Type it again |
| `too few arguments to function ...` | Give more values inside `( )` |
| `a function-definition is not allowed here before '{' token` | A `}` is missing somewhere above |
| `expected constructor, destructor, or type conversion before '(' token` | Move the instruction inside `setup()` or `loop()` |
| ``undefined reference to `loop()'`` | Add `loop()`, or check that it isn't written `Loop`. The same goes for `setup()` |
| `fatal error: ....h: No such file or directory` | Install that library: **Tools → Manage Libraries...** |
| `redefinition of 'void setup()'` | See [the next section](#redefinition-of-void-setup) |

**No error, but it does the wrong thing?** Look for these two. Both are correct C++, so nothing complains:

- a `;` right after `if (...)` or `for (...)`: what is inside `{ }` then runs once, whatever the condition says
- `=` used to compare a variable, as in `if (count = 3)`: it is always true, and `count` becomes 3

[Your first code](beginner/first_code.md) explains how to write a sketch. If the message doesn't help, paste the sketch into
[MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=en), which says it in plainer words (as long as
the sketch uses only what the Playground knows).

## `redefinition of 'void setup()'`

The sketch has two of `setup()` and `loop()`. This happens when you paste a sketch
without deleting what a new sketch starts with, or the one before. Select
everything (⌘A on macOS, Ctrl+A on Windows and Linux), delete it, and paste
again.

## Serial Monitor shows garbled text or nothing

- Set its baud rate to the sketch's `Serial.begin()` value. The garbled text
  that is already there stays (see
  ["Print some text"](../TUTORIAL.md#4-print-some-text))
- Make sure the upload finished: "Done uploading." shows at the bottom right
  for a few seconds. When it fails, red text stays in the Output panel
- A line printed in `setup()` comes out once, right after the sketch
  starts: press the RESET button to see it again

## The red LED blinks SOS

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

## The port shows no board name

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

## A sketch that built before fails with Zephyr errors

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

## An older sketch fails with "'RED' was not declared in this scope"

The same can happen for `GREEN`, `BLUE`, `SPI_CS`, `SPI_MOSI`, `ARD_SCK`
and the like:

- These names went in 1.0.0 (0.14.0 warned that they would). Use `LEDR`,
  `LEDG` and `LEDB` for the RGB LED, and `SS`, `MOSI`, `MISO` and `SCK`
  for the Arduino header's SPI pins: the same pins under the names other
  Arduino cores use
- If the sketch gives `PWM0`-`PWM5` as numbers (in `analogWrite()`, say),
  write the names instead: their numbers changed in 1.0.0, and a number
  still builds but drives another pin

## Nothing builds: "cannot specify '-o'"

On Windows, every sketch fails with "cannot specify '-o' with '-c', '-S' or '-E'
with multiple files":

- This happens with 1.0.1 and earlier when the Windows user name has a space in
  it. Update to 1.0.2 or later in the Boards Manager

## Nothing builds on Windows: "can't create", with ??? in the path

Every sketch fails with an error such as "can't create C:\Users\???\...:
Invalid argument" or "cannot open output file":

- The Windows user name has letters the compiler can't handle there, such as
  Japanese ones on an English Windows. The sketch's own name and folder are not
  the cause
- The simplest way out is a Windows user account whose name has only plain
  letters and digits
- Or keep the account, and move the folders the compiler uses:
  1. Make the folders `C:\arduino` and `C:\arduino\temp`, and quit the IDE
  2. Open `arduino-cli.yaml`, in the folder `.arduinoIDE` in your user folder,
     with Notepad. Under `directories:`, change the `data:` line to
     `data: C:\arduino\data`. Under `build_cache:`, add the line
     `path: C:\arduino\cache`, with as many spaces before it as the lines around
     it have
  3. In Windows's Settings, search for "environment variables", open
     "Edit environment variables for your account", and set both `TEMP` and `TMP`
     to `C:\arduino\temp`. To use the IDE's Debug too, make two new variables
     there: `ARDUINO_DIRECTORIES_DATA`, set to `C:\arduino\data`, and
     `ARDUINO_BUILD_CACHE_PATH`, set to `C:\arduino\cache` (Debug doesn't read
     `arduino-cli.yaml`)
  4. Open the IDE again, and install the board package again

## Updating fails on Windows with "Access is denied"

Boards Manager says "Cannot upgrade platform: ...
mcx-discovery-windows-amd64.exe: Access is denied":

- This happens when updating from 0.12.0–1.0.0 to 1.0.0. Update straight
  to 1.0.1 or later instead, with the IDE left open
- If that fails too, close Arduino IDE, delete the old version's folder
  `%LOCALAPPDATA%\Arduino15\packages\nxp\hardware\mcx\<old version>` in
  File Explorer, then start the IDE and install the new version again

The IDE keeps that program running, and Windows will not let Boards Manager
delete the old version. From 1.0.1 the program is installed apart from the
core, and the update stops the old one first.

## An I2C sensor or display isn't found

The library's `begin()` fails, or the I2C scanner finds nothing:

- Check that the part is on `D18` (SDA) and `D19` (SCL), the two pins past
  `AREF`, not on `A4`/`A5`. Most boards for UNO R3 use either pair. If yours is a
  shield wired to `A4`/`A5`, see
  [Coming from Arduino UNO](coming_from_uno.md#i2c-is-not-on-a4a5)
- `Wire` is the header's bus. The on-board sensor is on `Wire1` on every board
  but FRDM-MCXA156, so a scan of `Wire` doesn't find it
- Power the part from `3V3`, and connect its `GND` to the board's
- Try the part's other address: many have two, set by a pin or a jumper
- Long wires need pull-up resistors, 4.7kΩ to 3.3V on both lines

## The sketch stops at `analogRead()`

The Serial Monitor shows a line starting with `error:`, and the red LED blinks SOS:

- That pin has no analog input on this board: `A4`/`A5` on FRDM-MCXA153, and
  `A0`/`A1` on FRDM-MCXN947. Use another `A` pin: the board's pin mapping lists
  those that work
- On FRDM-MCXN236, `analogRead(A3)` returns `-1` instead: `A3` is the blue LED

## The LED does the opposite of what it should

`digitalWrite(LED_BUILTIN, HIGH)` turns it **off**: the on-board LEDs light when
the pin is `LOW`. A sketch that blinks looks the same either way; one that shows a
state, such as "on while the button is pressed", needs `HIGH` and `LOW` swapped.

## A port or a drive on the MCU's own USB doesn't show up

`SerialUSB`, the keyboard, MIDI and the USB drive:

- There has to be a cable in the **MCU USB** connector as well (the table in
  the [USB guide](usb_guide.md) has its number), a data cable
- The sketch has to be running. Check for a red SOS, and press RESET
- With several boards on one computer, the last one may get no port: a computer
  sets aside a limited share of USB for each. Unplug the others, or use a USB
  connector on another side of the computer, not another one on the same hub

## Asking for help

If none of this helps, open an issue on the
[GitHub repo](https://github.com/teddokano/mcx-arduino-core/issues/new/choose). Its
form asks for the board, the version of mcx-arduino-core, your OS, the whole error
message, and what BoardCheck printed ([Run BoardCheck first](#check-that-the-board-works)). The
[README.md](../README.md) has more detail too.
