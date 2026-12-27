# Coming from Arduino UNO

English | [日本語](coming_from_uno.ja.md)

The FRDM boards have the UNO's headers and this package has its functions, so many
sketches run unchanged. This page is what is different: first what can damage the
board, then what makes a sketch or a shield not work.

## 3.3V, not 5V

**Every pin is 3.3V.** Unlike UNO R3 and R4, these boards' chips take no 5V on their
pins: NXP's data sheets put the limit at 0.3V above the chip's own supply, which is
3.3V. More can damage the chip.

(The two exceptions, `MB_SCL` and `MB_SDA` on FRDM-MCXA153 and FRDM-MCXA156, are on
the MikroBus header. Treat them as 3.3V too, and nothing can go wrong.)

Before you connect something:

| What you connect | What to do |
|---|---|
| A sensor or module that runs on 3.3V | Power it from `3V3` |
| A module marked 3.3V-5V | Power it from `3V3`, so that its signals are 3.3V |
| A module that needs 5V and sends a signal back, such as an HC-SR04 | Put a level shifter, or a voltage divider, between its output and the pin |
| An I2C module that needs 5V | Its pull-up resistors often go to 5V: use a level shifter made for I2C |
| A UNO shield | Check that it says it works at 3.3V. One made only for 5V boards can put 5V on the pins |
| A potentiometer or an analog sensor | Connect it to `3V3`, not to 5V. `analogRead()` gives 1023 at 3.3V |

A 5V part that only listens usually takes a 3.3V signal, but not always: some need
more than 3.3V to see a HIGH, and then want a level shifter as well.

As on UNO, don't drive a motor, relay or strip of LEDs from a pin: use a driver or a
transistor.

## I2C is not on `A4`/`A5`

`Wire` is on `D18` (SDA) and `D19` (SCL), the two pins past `AREF`. On UNO R3 the same
bus is on `A4`/`A5` as well; here it isn't. A shield that uses `A4`/`A5` for I2C needs
one line before `Wire.begin()`:

```cpp
Wire.setPins(A4, A5);
```

It works on FRDM-MCXA156 (with R75 and R76 removed), FRDM-MCXN236 and FRDM-MCXC444. The
`A4`/`A5` of FRDM-MCXA153 and FRDM-MCXN947 have no I2C: connect the shield's SDA and SCL
to `D18`/`D19` with wires.

## The LED lights on `LOW`

`LED_BUILTIN` is the green part of an RGB LED, which lights when the pin is `LOW` and
goes out on `HIGH`, the other way round from UNO's. It isn't on `D13` either, but on
FRDM-MCXC444. In a sketch that writes `13` for the LED, write `LED_BUILTIN`.

The LEDs share pins with the headers on some boards (`D3`, `D5` and `D6` on
FRDM-MCXA153, for example), so they may light when a shield uses those pins.

## What each board has

| | FRDM-MCXA153 | FRDM-MCXA156 | FRDM-MCXN947 | FRDM-MCXN236 | FRDM-MCXC444 |
|---|---|---|---|---|---|
| `analogRead()` on | `A0`-`A3` | `A0`-`A3`, `A4`/`A5` (1) | `A2`-`A5` | `A0`, `A1`/`A2` (2), `A4`, `A5` | `A0`-`A5` |
| `Serial1` on | `D0`/`D1` | `D0`/`D1` | the MikroBus header | `D0`/`D1` | none: `Serial` is on `D0`/`D1` too |
| `SPI` on `D10`-`D13` | yes | with R59 and R60 moved | yes | yes | yes |
| On-board I2C sensor | temperature, `Wire1` | temperature, `Wire` | temperature, `Wire1` | accelerometer, `Wire1` | accelerometer, `Wire1` |

(1) With R75 and R76 removed. (2) With R25 and R67 removed. The
[More sketches](more_sketches.md#what-differs-by-board) lists these changes, and each board's pin mapping
shows where the resistors are.

`analogRead()` on another pin stops the sketch, with a message on the Serial Monitor.

## In the sketch

What works better, or more simply, than on UNO R3:

- `analogWrite()` works on every digital pin, and so does `attachInterrupt()`, except on `D6`, `D7`, `D18`, `D19`
  and `A0`-`A3` on FRDM-MCXC444: calling it there stops the sketch, with a message on the Serial Monitor
- `Serial` and `Serial1` are separate ports, on every board but FRDM-MCXC444, so a
  device on `D0`/`D1` doesn't get in the way of uploading
- There is much more RAM and flash, and `F()` is no longer needed (it still works)

What to look out for:

- **`int` is 32 bits**, not 16, and `double` is 64 bits, not 32. A sketch that counts on
  an `int` going round at 32767, or that sends or stores an `int` or a `struct` as raw
  bytes, needs `int16_t` instead
- **`char` is unsigned**: `char c = -1; if (c < 0)` is never true. Use `int8_t` for small
  negative numbers, and keep the result of `Serial.read()` in an `int`, as Arduino's own
  examples do
- **AVR registers** (`PORTB`, `DDRD`, `TCCR1A`, ...) don't exist, and neither do libraries
  written only with them. For timers there are `MsTimer2`, `TimerOne` and `mcxTicker`:
  see [Bundled libraries](bundled_libraries.md)
- **`SoftwareSerial` is there, up to 19200**, or 38400 in a sketch without `Servo`, `tone()`
  or `analogWrite()` on a pin without PWM. `Serial1`
  is better where it's free: see [Bundled libraries](bundled_libraries.md#softwareserial-a-serial-port-on-any-two-pins)
- **Opening the Serial Monitor doesn't restart the sketch**, as it does on UNO R3. Press
  RESET to see what `setup()` printed
- **Pin names are taken**: a variable of your own can't be called `SW2`, `PWM0` or `LEDR`

The whole list, function by function, is in
[API_COMPATIBILITY.md](../API_COMPATIBILITY.md).

## Next

- Try the board with nothing connected:
  [Check that the board works](troubleshooting.md#check-that-the-board-works)
- [Tutorial](../TUTORIAL.md), [More sketches](more_sketches.md) and [Troubleshooting](troubleshooting.md)
