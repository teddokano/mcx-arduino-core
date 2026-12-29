# Choosing a board and parts, and wiring them

[日本語](parts_and_wiring.ja.md)

This page is for people new to electronics: which board to buy, which parts to get, and how to put them into a
breadboard. At the end, you light an LED of your own.

Not ready to buy anything? Try [MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=en) in the browser
first.

## Which board?

**If you aren't sure, take FRDM-MCXA153.** The guides and sketches of this project are written for it: every sketch runs
as it is, with no other software to install. It is also the board you see in the Playground.

| Board | Good for | Flash / RAM for a sketch | Know before you start |
|---|---|---|---|
| **FRDM-MCXA153** | **A first board** | 112KB / 24KB | Nothing special. Has a temperature sensor |
| FRDM-MCXN947 | Ethernet, and large projects | 1984KB / 384KB | Has a temperature sensor and Ethernet. A knob goes to `A2`, not `A0` |
| FRDM-MCXA156 | More memory than the A153 | 1008KB / 120KB | Has a temperature sensor. `SPI` and some other pins need soldering |
| FRDM-MCXN236 | A fast board, without Ethernet | 960KB / 224KB | No temperature sensor (it has an accelerometer) |
| FRDM-MCXC444 | You already have one | 248KB / 32KB | Uploading needs NXP's LinkServer. No temperature sensor (it has an accelerometer) |

[More sketches](../more_sketches.md#what-differs-by-board) lists the differences in detail. If you already have one of
these, start with that.

## What to buy?

**A board and a USB-C cable that carries data are enough to start.** The board has LEDs and buttons on it, so the
[tutorial](../../TUTORIAL.md) and projects 1 to 4 of [Small projects](projects.md) need no parts.

When you want a sound or a knob, get these. They cover `analogRead`, `analogWrite` and `tone` in
[More sketches](../more_sketches.md).

| Part | How many | What to look for |
|---|---|---|
| Breadboard | 1 | Joins parts without soldering. A small one, with about 400 holes, is plenty |
| Jumper wires, male to male | about 10 | With a pin at both ends. They go straight into the board's sockets |
| LED, red, 5 mm | 2 or 3 | With two legs. Blue and white ones can look dimmer than red |
| 1kΩ resistor | about 5 | Its bands are brown, black, red and gold |
| 10kΩ potentiometer | 1 | Three legs that fit a breadboard, "linear" or "B" |
| **Passive** piezo buzzer | 1 | One without an oscillator inside, also sold as a piezo sounder. An active one can't change its pitch |

**The next thing to get** could be an I2C OLED display (0.96 inch, SSD1306, for 3.3V): text and pictures with four wires.

> **Stay away from parts for 5V only.** The pins of these boards are 3.3V, and 5V can damage them. Look for "3.3V" or
> "3.3V-5V". Motors and relays need a driver: never connect one to a pin directly. See
> [Coming from Arduino UNO](../coming_from_uno.md#33v-not-5v).

## How a breadboard works

The holes are joined inside. Once you know which ones, you can read any wiring figure.

<img src="../../img/wiring/breadboard_basics.svg" alt="Four breadboards: the five holes side by side are joined, up to the groove in the middle; a resistor across two rows is right; one with both ends in the same row is wrong; the plus and minus rails at the edge are joined from top to bottom" width="1000">

1. **Five holes side by side are one wire.** Legs in the same row are connected. The left and the right of the groove
   in the middle are not.
2. **The legs of a part go into different rows**, so that the current goes through the part.
3. **With both legs in one row, nothing happens.** This is the most common mistake.
4. Larger breadboards have **rails** at the edges, joined from top to bottom. Connect `3V3` and `GND` to them to share
   these among many parts. On some breadboards a rail is cut half way: check, if a part gets no power.

(This is with the rows lying across, as in the figure. Turn the breadboard, and it is five holes up and down.)

## Before you wire

- **Unplug the USB cable** before you connect or move anything.
- **Never connect `3V3` or `5V` straight to `GND`.** That is a short circuit, and can damage the board and the parts.
- **Keep to colors**: red for `3V3`, black for `GND`, and others for signals. You will thank yourself later.
- **Look again before you plug in.** Compare each wire with the figure.
- If something gets hot or smells, **pull the USB cable out at once**.

## Try it: light an LED

An LED and a 1kΩ resistor go between `D2` and `GND`. It is the same on every board.

<img src="../../img/wiring/first_led.svg" alt="On FRDM-MCXA153, D2 goes to the long leg of the LED, and the short leg goes through a 1k resistor to GND" width="760">

1. Unplug the USB cable.
2. Put the **resistor** across two rows. It works either way round.
3. Put the **short leg** of the **LED** in the same row as one end of the resistor, and the **long leg** in another row.
4. Connect the row of the long leg to `D2`.
5. Connect the row of the resistor's other end to `GND`.
6. Compare with the figure, plug the USB cable in, and upload this sketch.

```cpp
void setup() {
  pinMode(D2, OUTPUT);
}

void loop() {
  digitalWrite(D2, HIGH);  // on
  delay(500);
  digitalWrite(D2, LOW);   // off
  delay(500);
}
```

It goes on and off every half second.

- **This one is on with `HIGH`.** The LED on the board is on with `LOW`, the other way round. Yours lights when current
  goes from `D2` to `GND`; the one on the board, when it goes from `3V3` into the pin.
- **Don't leave the resistor out.** It keeps the current from getting too large.

**No light?** Look at these, in this order:

1. The LED's direction. The long leg is on the side of `D2`. The wrong way round does no harm, so just turn it and see.
2. The rows. Are the short leg and the resistor in the same row? Are the two legs of the LED in different rows?
3. The pin. Is the wire in `D2`, and not in `D3` or `D1` next to it?
4. The board. Does its own LED blink, with the sketch of [the tutorial's section 3](../../TUTORIAL.md#3-blink-the-led)?

## Next

- [More sketches](../more_sketches.md): wiring figures and sketches for a knob, brightness and sound
- [Small projects](projects.md): a dice, a quiz buzzer, a music box, built a little at a time
- [Your first code](first_code.md): how to read and write a sketch
