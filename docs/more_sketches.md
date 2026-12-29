# More sketches

Short sketches, one for each feature, for after the [tutorial](../TUTORIAL.md). There is no need to read them in
order: pick the one you want. Each is complete and runs as it is.

Many of them also run in the browser, without a board or parts: [MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=en).

**Nine of these sketches are also in a [video](https://youtu.be/AUmUq4kav94)** (3 minutes), with what each one does on the board:

<a href="https://youtu.be/AUmUq4kav94"><img src="https://img.youtube.com/vi/AUmUq4kav94/mqdefault.jpg" alt="Video: nine Arduino sketches for NXP FRDM boards" width="320"></a>

New to breadboards? See [Choosing a board and parts, and wiring them](beginner/parts_and_wiring.md).

日本語版はこちら → [more_sketches.ja.md](more_sketches.ja.md)

| I want to | Sketch | Parts |
|---|---|---|
| Read a knob | [`analogRead`](#analog-input-analogread) | A 10kΩ potentiometer, a breadboard, jumper wires |
| Change an LED's brightness | [`analogWrite`](#pwm-output-analogwrite) | The same, an LED and a 1kΩ resistor |
| Play a sound | [`tone`](#sound-tone--notone) | A passive piezo buzzer |
| Catch the moment a button is pressed | [Interrupts](#digital-input-and-interrupts) | None |
| Read an I2C sensor | [`Wire`](#i2c-wire-and-the-on-board-sensor-wire1) | None (a sensor module on FRDM-MCXN236 and FRDM-MCXC444) |
| Use an SPI device | [`SPI`](#spi) | The device |
| Use a serial device | [`Serial1`](#a-second-serial-port-serial1) | One jumper wire, to try it |
| Get on the network | [Ethernet](#ethernet) | A WIZnet W5500 module (FRDM-MCXN947 can do without) |
| Keep a value with the power off | [`EEPROM`](#keeping-data-across-resets-eeprom) | None |
| Have two boards talk | [Target mode](#two-boards-on-one-i2c-bus-target-mode) | A second board |
| Send a number from the computer | [Serial input](#serial-input) | None |
| Build up a text | [`String`](#strings) | None |
| Measure time | [`millis`](#timing-millis--micros) | None |
| Use another function | [The same as on UNO](#more-functions-that-work-as-on-uno) | — |

To have the board appear as a keyboard or a USB drive, see the [USB guide](usb_guide.md). Timers, servos and other
libraries are in [Bundled libraries](bundled_libraries.md).

> **The pins are 3.3V.** Don't connect a 5V signal to any of them: it can damage
> the board. See [Coming from Arduino UNO](coming_from_uno.md#33v-not-5v).

## What differs by board

Every sketch runs as it is on FRDM-MCXA153. On the other boards these need a change; the note just before the sketch
says which.

| Sketch | FRDM-MCXA156 | FRDM-MCXN947 | FRDM-MCXN236 | FRDM-MCXC444 |
|---|---|---|---|---|
| [`analogRead`](#analog-input-analogread) | — | `A2` for `A0` | — | — |
| [`analogWrite`](#pwm-output-analogwrite) | — | `A2` for `A0` | — | `D3` for `PWM0` |
| [I2C sensor](#i2c-wire-and-the-on-board-sensor-wire1) | `Wire` for `Wire1` | — | a sensor module | a sensor module |
| [`SPI`](#spi) | R59/R60 | — | — | — |
| [`Serial1`](#a-second-serial-port-serial1) | — | other pins | — | no `Serial1` |
| [Ethernet](#ethernet) | R59/R60 | on-board Ethernet | — | — |

Two boards need soldering for some of their pins. It can wait until you need those pins.

| Board | Change | Needed for |
|---|---|---|
| FRDM-MCXA156 | Move R59 and R60 to 2-3 | `SPI`, Ethernet and any SPI shield |
| FRDM-MCXA156 | Remove R75 and R76 | `A4` and `A5` |
| FRDM-MCXN236 | Remove R25 and R67 | `analogRead()` on `A1` and `A2` (or use `A0`) |

The board's pin mapping shows where these resistors are: [FRDM-MCXA153](../PIN_MAPPING_A153.md),
[FRDM-MCXA156](../PIN_MAPPING_A156.md), [FRDM-MCXN947](../PIN_MAPPING_N947.md),
[FRDM-MCXN236](../PIN_MAPPING_N236.md), [FRDM-MCXC444](../PIN_MAPPING_C444.md).

## Where the pins are

<details>
<summary>FRDM-MCXA153</summary>

![pins-FRDM-MCXA153](../img/pins-FRDM-MCXA153-ard.png)

</details>
<details>
<summary>FRDM-MCXA156</summary>

![pins-FRDM-MCXA156](../img/pins-FRDM-MCXA156-ard.png)

</details>
<details>
<summary>FRDM-MCXN947</summary>

![pins-FRDM-MCXN947](../img/pins-FRDM-MCXN947.png)

</details>
<details>
<summary>FRDM-MCXN236</summary>

![pins-FRDM-MCXN236](../img/pins-FRDM-MCXN236.png)

</details>
<details>
<summary>FRDM-MCXC444</summary>

![pins-FRDM-MCXC444](../img/pins-FRDM-MCXC444-ard.png)

</details>

## Analog input: `analogRead`

<img src="../img/motion/analog_read.gif" alt="Turning the knob changes the number in the Serial Monitor" width="640">

**You need**: a 10kΩ potentiometer. Connect its ends to `3V3` and `GND`,
and its middle pin to `A0`. (Without it, `A0` just reads noise.) It doesn't
matter which end goes where: swapping them only reverses the direction of the
knob.

<img src="../img/wiring/analog_read_A153.svg" alt="A potentiometer on a breadboard, wired to 3V3, A0 and GND of an FRDM-MCXA153" width="650">

The pictures on this page show FRDM-MCXA153. The sockets on the other boards
have the same pins in the same order; where the wiring differs, there is another
picture.

<details>
<summary>Wiring on FRDM-MCXN947</summary>

<img src="../img/wiring/analog_read_N947.svg" alt="A potentiometer on a breadboard, wired to 3V3, A2 and GND of an FRDM-MCXN947" width="650">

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

**Try next**: print the number alone (`Serial.println(value);`, without the other `print`), and open
**Tools → Serial Plotter**: the knob draws a curve.
No parts at hand? [Try it in the browser](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=knob).

## PWM output: `analogWrite`

<img src="../img/motion/analog_write.gif" alt="Turning the knob changes the LED's brightness, and how long the PWM signal is high" width="640">

**You need**: the potentiometer from [`analogRead`](#analog-input-analogread), and an LED with a 1kΩ resistor in
series between `PWM0` and `GND`.

An LED works one way round only. Its **long leg is +** and goes to `PWM0`; its
short leg, on the flat side of the case, is − and goes through the resistor to
`GND`. The other way round it stays dark: turn it. The resistor has no direction.

<img src="../img/wiring/analog_write_A153.svg" alt="An LED, a resistor and a potentiometer on a breadboard, wired to an FRDM-MCXA153; the LED's long leg goes to PWM0, its short leg through the resistor to GND" width="750">

<details>
<summary>Wiring on FRDM-MCXN947</summary>

<img src="../img/wiring/analog_write_N947.svg" alt="The same circuit on an FRDM-MCXN947, with the potentiometer on A2" width="750">

</details>

<details>
<summary>Wiring on FRDM-MCXC444</summary>

<img src="../img/wiring/analog_write_C444.svg" alt="The same circuit on an FRDM-MCXC444, with the LED on D3" width="750">

</details>

`analogWrite` sets how much of the time a pin is high, from 0 (never) to
255 (always), as on classic Arduino. It works on every digital pin. The pins
`PWM0`-`PWM5` have PWM hardware, which is the most exact; on the others a
timer interrupt makes the PWM, which is fine for an LED. This example sets the LED's brightness from the
potentiometer:

> **On FRDM-MCXN947**: use `A2` in place of `A0`, as with `analogRead`.
>
> **On FRDM-MCXC444**: there's no `PWM0`-`PWM5`. Use `D3` in place of
> `PWM0`. See [PIN_MAPPING_C444.md](../PIN_MAPPING_C444.md) for its other PWM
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

**Try next**: make the LED breathe by itself, with no knob:
`for (int i = 0; i < 256; i++) { analogWrite(PWM0, i); delay(5); }`, and the same again downwards.
No parts at hand? [Try it in the browser](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=dimmer).

## Sound: `tone` / `noTone`

<img src="../img/motion/tone.gif" alt="The buzzer plays a tune, and the square wave on D13 changes with each note" width="640">

**You need**: a **passive** piezo buzzer (one with no oscillator inside, also
sold as a piezo sounder) between `D13` and `GND`. It works either way round; if
yours has a leg marked **+**, connect that one to `D13`.

<img src="../img/wiring/tone.svg" alt="A piezo buzzer on a breadboard, one leg wired to D13 and the other one to GND" width="560">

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
[`examples/Arduino_compatible_API/test_tone`](../examples/Arduino_compatible_API/test_tone)
for a melody.

**Try next**: add the knob, and play it like an instrument: `tone(BUZZER_PIN, 200 + analogRead(A0));`
No parts at hand? [Try it in the browser](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=melody).

## Digital input and interrupts

<img src="../img/motion/interrupt.gif" alt="Each press of SW2 runs callback(), and the blue LED goes on or off" width="640">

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

**Try next**: count the presses and print the count, or make a [reaction game](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=reaction).

## I2C: `Wire` and the on-board sensor (`Wire1`)

<img src="../img/motion/temperature.gif" alt="With a finger on the sensor, the temperature goes up" width="640">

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

<img src="../img/wiring/i2c_sensor_N236.svg" alt="A P3T1755 module wired to an FRDM-MCXN236: SCL to D19, SDA to D18, GND to GND, VCC to 3V3" width="700">

</details>

<details>
<summary>Wiring on FRDM-MCXC444</summary>

<img src="../img/wiring/i2c_sensor_C444.svg" alt="A P3T1755 module wired to an FRDM-MCXC444: SCL to D19, SDA to D18, GND to GND, VCC to 3V3" width="700">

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
[`examples/Arduino_compatible_API/onboard_temperature_sensor`](../examples/Arduino_compatible_API/onboard_temperature_sensor).

For an I2C device of your own, use `Wire`, on `D18` (SDA) and `D19` (SCL),
the same way, as on a classic Arduino. `Wire.begin()` turns on the pins'
pull-ups, so a short bus needs no resistors; a long one wants 4.7kΩ
pull-ups to 3.3V as well. For a time limit on a stuck bus,
`setWireTimeout()` works as on AVR: see
[API_COMPATIBILITY.md](../API_COMPATIBILITY.md#wire-i2c--i3c).

**Try next**: turn the red LED on above 30 °C, and off again below.
This one also [runs in the browser](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=temperature).

## SPI

`SPI` is on `D10` (CS), `D11` (MOSI), `D12` (MISO) and `D13` (SCK), with
the standard `SPISettings`-based API:

> **On FRDM-MCXA156**: `SPI` reaches `D10`/`D11` only with R59/R60 moved to
> 2-3 (see [PIN_MAPPING_A156.md](../PIN_MAPPING_A156.md)).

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
[`examples/Arduino_compatible_API/test_SPI_loopback_with_a_wire`](../examples/Arduino_compatible_API/test_SPI_loopback_with_a_wire).

## A second serial port: `Serial1`

`Serial1` is a second serial port on `D0` (RX) and `D1` (TX), for talking
to a serial device while `Serial` stays on USB. To try it without one, connect
`D1` to `D0` with a wire:

<img src="../img/wiring/serial1_A153.svg" alt="A wire from D1 to D0 on an FRDM-MCXA153" width="500">

> **On FRDM-MCXN947**: `Serial1` is on the MikroBus header's `MB_TX` and
> `MB_RX`, not on `D0`/`D1`. Run the sketch below as it is, and put the wire
> between `MB_TX` and `MB_RX`. `Wire1` uses the same two pins.

<details>
<summary>Wiring on FRDM-MCXN947</summary>

<img src="../img/wiring/serial1_N947.svg" alt="A wire from MB_TX to MB_RX on the MikroBus header of an FRDM-MCXN947" width="550">

</details>

> **On FRDM-MCXC444**: there's no `Serial1`. As on UNO R3, `Serial` itself
> is on `D0`/`D1` as well as the USB. For a serial device, use
> [`SoftwareSerial`](bundled_libraries.md#softwareserial-a-serial-port-on-any-two-pins) on two other pins.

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

## Ethernet

**You need**: a WIZnet W5500 Ethernet module, and the **Ethernet** library
(2.0.2), installed from the IDE's Library Manager. Wire the module as below
(the same pins on every board; INT stays unconnected):

| W5500 module | Board |
|---|---|
| 3.3V / GND | `3V3` / `GND` |
| MOSI / MISO / SCLK | `D11` / `D12` / `D13` |
| CS | `D10` |
| RST | `D8` |

<img src="../img/W5500-lite_FRDM-MCXA153.png" alt="A W5500 Lite module on a breadboard wired to FRDM-MCXA153" width="500">

Plug the module into a network with a DHCP server (a home router has one),
or straight into a PC that shares its connection to its wired port (macOS:
Internet Sharing). This sketch takes an address and serves a small page:

> **On FRDM-MCXA156**: `SPI` reaches `D10`/`D11` only with R59/R60 moved to
> 2-3 (see [PIN_MAPPING_A156.md](../PIN_MAPPING_A156.md)).
>
> **On FRDM-MCXN947**: the board has Ethernet of its own, on its RJ45
> connector (J16), with the bundled `MCXEthernet` library. No W5500 module
> is needed. The sketch below works with a few changes: include
> `<MCXEthernet.h>` in place of `<SPI.h>` and `<Ethernet.h>`, call
> `Ethernet.begin()` with no MAC address, and leave out the RST pulse,
> `Ethernet.init()` and the `delay(5)`. See
> [its README](../hardware/nxp/mcx/libraries/MCXEthernet/README.md).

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
[API_COMPATIBILITY.md](../API_COMPATIBILITY.md#ethernet)).

## Keeping data across resets: `EEPROM`

<img src="../img/motion/eeprom.gif" alt="Each press of RESET adds one to the count" width="640">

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

**Try next**: keep a game's best score.
This one also [runs in the browser](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=highscore).

## Two boards on one I2C bus: target mode

<img src="../img/motion/two_boards.gif" alt="One board sends a number, and the other sends it back with 1 added" width="640">

**You need**: a second board. Connect `D18` to `D18`, `D19` to `D19` and
`GND` to `GND`. Each board gets its power from its own USB cable: don't connect
`3V3` or `5V` between them.

<img src="../img/wiring/i2c_two_boards.svg" alt="Two FRDM-MCXA153 boards with D19, D18 and GND connected" width="800">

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
[`examples/Arduino_compatible_API/Wire_target_demo`](../examples/Arduino_compatible_API/Wire_target_demo)
and
[`Wire_controller_demo`](../examples/Arduino_compatible_API/Wire_controller_demo).

**Try next**: send `digitalRead(SW2)` instead of a number, and have the other board's `loop()` pass it on
to its LED: a wired remote control.

## Serial input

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

![input_serial](../img/input_serial.png)

A second `got: 0` may follow a second later. That's how `parseInt()` works
on every Arduino board: the newline the Serial Monitor sends after the
number is read on its own, and gives 0. Set the Serial Monitor's line
ending (next to the baud rate) to **No Line Ending** to avoid it.

## Strings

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
[`examples/Arduino_compatible_API/test_String`](../examples/Arduino_compatible_API/test_String).

## Timing: `millis` / `micros`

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

## More functions that work as on UNO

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
is in [API_COMPATIBILITY.md](../API_COMPATIBILITY.md).

## Even more examples

[`examples/Arduino_compatible_API/`](../examples/Arduino_compatible_API) has one sketch for each feature, including those
not shown here. [`test_combined_peripherals`](../examples/Arduino_compatible_API/test_combined_peripherals) runs many of
them at once.
