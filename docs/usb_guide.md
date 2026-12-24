# USB guide: a keyboard, a MIDI device, a USB drive

Besides the MCU-Link USB that sketches are uploaded through, the board has a second USB connector: the MCU's own. With
it, the board can be a serial port, a keyboard, a mouse, a MIDI device or a USB drive on your computer. Once you have
done the [tutorial](../TUTORIAL.md), start with any of these.

日本語版はこちら → [usb_guide.ja.md](usb_guide.ja.md)

| I want to | Section |
|---|---|
| Use one more serial port | [`SerialUSB`](#a-serial-port-on-the-mcus-own-usb-serialusb) |
| Type text with a button, move the mouse | [Keyboard and mouse](#the-board-as-a-usb-keyboard-or-mouse) |
| Play a music app | [MIDI](#the-board-as-a-usb-midi-device) |
| Log to a file and open it on the computer | [USB drive](#a-usb-drive-for-the-sketchs-files) |

**They all need a second USB-C data cable**, in the connector marked **"MCU USB"**: the left-hand one, with the USB
connectors at the top.

| Board | MCU USB connector |
|---|---|
| FRDM-MCXA153 | J8 |
| FRDM-MCXA156 | J23 |
| FRDM-MCXN947 | J11 |
| FRDM-MCXN236 | J11 |
| FRDM-MCXC444 | J12 |

Sketches are still uploaded through the MCU-Link USB, so keep that cable in too. If something doesn't work, see
[Troubleshooting](troubleshooting.md).

## A serial port on the MCU's own USB: `SerialUSB`

**You need**: a second USB-C data cable, from the **"MCU USB"** connector
to the computer. Keep the MCU-Link USB cable in too: sketches are
still uploaded through it.

`SerialUSB` is one more serial port, on the MCU's own USB, as on Arduino
Zero. It has the same functions as `Serial`, which stays on the MCU-Link
USB, so a sketch can use one port for its data and the other for messages.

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

## The board as a USB keyboard or mouse

**You need**: the second cable of [`SerialUSB`](#a-serial-port-on-the-mcus-own-usb-serialusb),
in the **"MCU USB"** connector,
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

## The board as a USB MIDI device

**You need**: the second cable of [`SerialUSB`](#a-serial-port-on-the-mcus-own-usb-serialusb),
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
  `Mouse` libraries above, can be used in the same sketch, on the same
  cable.

## A USB drive for the sketch's files

**You need**: the second cable of [`SerialUSB`](#a-serial-port-on-the-mcus-own-usb-serialusb),
in the **"MCU USB"** connector. The `UsbDrive` library comes with
mcx-arduino-core. FRDM-MCXA153 has no flash to spare for a drive and needs an
SD card module: the
[UsbDrive guide](usb_drive_guide.md#experimental-an-sd-card) has the
wiring and the two lines to add.

> **On FRDM-MCXN236**: `A2` needs R67 removed (see
> [PIN_MAPPING_N236.md](../PIN_MAPPING_N236.md)). Without that, use `A0` in place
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
- The [UsbDrive guide](usb_drive_guide.md) has the rest: the size of the
  drive on each board, all the functions, how often to write, SD cards, and
  what to do when something goes wrong.
