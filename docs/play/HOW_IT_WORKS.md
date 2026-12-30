# How MCX Playground works

[日本語](HOW_IT_WORKS.ja.md)

This is for people who used [MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/) and wondered what is going
on inside. To change the page, see [README.md](README.md).

The short answer: there is no compiler, no chip emulator and no server. A few plain JavaScript files read your sketch, act
it out line by line, and move a drawing of the board. After the page has loaded, it needs no network.

```mermaid
flowchart LR
  A["Your sketch"] --> B["Read it<br>sim.js"]
  B -->|a mistake| E["Error message<br>play.js"]
  B --> C["Act it out<br>sim.js"]
  C -->|a mistake| E
  C --> D["The simulated board<br>pins, clock, serial"]
  D --> F["Drawing, sound,<br>Serial Monitor<br>play.js"]
  D --> G["Mission done?<br>missions.js"]
  R["A real board"] -->|Web Serial| F
```

## Reading the sketch

The Arduino IDE translates a sketch into instructions for the chip. This page never does that. It *interprets*: it works
out what the sketch says, and does it. [`sim.js`](sim.js) takes three steps.

1. **Cut the text into pieces** (`tokenize`). `digitalWrite(LEDR, LOW);` becomes seven pieces: `digitalWrite` `(` `LEDR`
   `,` `LOW` `)` `;`. Comments and spaces go away. Each piece remembers its line number, which the error messages need later.
   `#define` and `#ifdef` are handled here too (`preprocess`).
2. **Build a tree** (`parse`). The pieces are put together by the rules of the language. That line becomes "a call of
   `digitalWrite`, with `LEDR` and `LOW`", inside the block of `loop()`, inside the sketch.
3. **Walk the tree** (`Runner`). For an `if`, work out the condition and go down one branch. For a call, look for a function
   of that name in your sketch, then in the table `API`, where `pinMode`, `digitalWrite` and the others are short JavaScript
   functions.

JavaScript's numbers are not those of C++, so every value carries its type. That is why `7 / 2` is 3, a `uint8_t` holding
250 becomes 4 when you add 10, and `2147483647 + 1` comes out negative, as on the board.

## Making time pass

A browser runs a page's JavaScript and draws the page in turns. If `delay(1000)` really waited, or `loop()` really never
ended, the page would freeze.

So the interpreter is written with JavaScript's *generator functions* (`function*`), which can stop in the middle and go on
later from the same place. The board has a clock of its own, `board.now`, in microseconds:

- About 60 times a second, the browser asks for a new picture. The page tells the interpreter "16 more milliseconds may
  pass".
- Each statement moves the clock on by a few microseconds, and `delay(500)` moves it on by 500,000.
- When the time given is used up, the interpreter stops where it is, even halfway through a `delay()`. The page draws the
  board, and the interpreter goes on at the next picture.

Even `while (true) {}` can't freeze the page: each turn of it costs a microsecond of the board's time.

Interrupts fit in here too. When you press SW2, the function given to `attachInterrupt()` is put in a queue. It runs the
next time the clock moves, which may be in the middle of a `delay()`, just as on a real board.

The few microseconds per statement are a rough guess, not measured. `delay()` and `millis()` agree with each other, but
don't use this page to time your code.

## The error messages

Mistakes are found at three moments. The page stops at the first one, marks its line number in red, and shows one message.

| When | What is found | Example |
|---|---|---|
| Reading, when you press Run | Text that breaks the rules: a missing `;` or `}`, a quote that is not closed | `Line 5: Is a ; missing at the end of this line?` |
| Checking the names, before anything runs (`checkNames`) | Names that don't exist, anywhere in the sketch, even in a branch that would never run | `Line 5: digitalwrite isn't known. Did you mean digitalWrite?` |
| Running | What depends on the values: a division by zero, a position outside an array | `Line 6: This divides by zero.` |

The simulator itself doesn't write sentences. It throws a `SketchError` with a short code, a line number and one word, such
as `unknown`, 5, `digitalwrite`. [`play.js`](play.js) has a table, `ERR`, that turns the code into a sentence in English or
Japanese.

What makes the messages friendly is mostly small tricks:

- **The line before.** Reading on after a missing `;`, you only notice at the first word of the next line. A compiler says
  `expected ';' before 'delay'`. This page goes back to the last piece it understood, and names the line where the `;`
  belongs.
- **"Did you mean ...?"** (`nearest`). It counts how many letters to add, remove or change to get from your word to each
  name it knows. This is called the *edit distance*. The closest name is offered, if it is close enough. A word that differs
  only in capital letters counts as very close, because that is the most common slip in Arduino.
- **A `}` missing far above.** If `void loop() {` turns up inside another function, a compiler says
  `a function-definition is not allowed here`. This page names the likely reason: a `}` is missing above.
- **Wide characters.** With a Japanese keyboard it is easy to type a wide space or `；`, which look almost right. They get a
  message of their own.
- **"Works on a real board."** `SPI`, `Servo` or `struct` are not mistakes: this page just doesn't know them. The message
  says that, so that nobody goes looking for a mistake that isn't there.

One message is stricter than the real thing. Reading or writing outside an array gives no error on a real board: it quietly
uses whatever memory is there. Here the sketch stops and tells you.

## The simulated board

The board is an object with the state of each pin, two buttons, a knob, a temperature, 1024 bytes of EEPROM and the serial
data. `digitalWrite()` changes a pin, and the drawing follows.

- **Brightness.** The page adds up how long a pin was on since the last picture, and lights the LED by the average. So a
  very fast blink looks dim here too, as it does to your eyes. `analogWrite()` gives the average directly.
- **The temperature sensor.** The sketch talks to it over I2C, as on the real board. The simulated `Wire1` answers at
  address `0x48` with two bytes in the format of the real P3T1755. Holding the "finger" lets the temperature creep toward
  34 °C.
- **RESET.** Variables start over and the EEPROM keeps its content, which is what mission 11 is about. Reloading the page
  clears the EEPROM.
- **Sound.** `tone()` sets the pitch of a square wave made by the browser (Web Audio).

The drawing in `bench.js` comes from the same data as the wiring diagrams in this project's documents.

## How a mission knows it is done

It never compares your sketch with an answer. It watches **what the board does**, so any way of writing it counts. Each
mission in [`missions.js`](missions.js) has a small function, `check()`, called at every picture until it says yes.

| Mission | What `check()` looks at |
|---|---|
| 1. Blink the LED | The times of the last five `LOW`s on the LED's pin: on average less than 340 ms apart |
| 2. Mix a color | Red and blue are lit and green is not, for 0.4 seconds without a break |
| 3. A message from the board | A finished line in the Serial Monitor has letters other than "hello" |
| 4. Press the button | It has seen both: SW3 down with the red LED on, and SW3 up with it off |
| 5. A thermometer | It has seen both: above 30.5 °C with the red LED on, and below 29.5 °C with it off |
| 11. Keep the record | After a RESET, the first count is larger than the last one before it |

"It has seen both" matters. If mission 4 only looked for a red LED while SW3 is down, a sketch that leaves the LED on all the
time would pass. And that is why you have to press the button, or warm the sensor, before a mission is done.

It can be fooled. Mission 10 reads your time from the text, so a sketch that just prints `1 ms` passes. This is a place to
play, not an exam. Finding out how to fool a mission is a good exercise in reading code.

The missions test themselves, too. Open the page with `?selftest` at the end of its address: each sketch as given must not
pass, and with its answer it must. (Two missions are played, not written, so for them only the second is tried.)

## Using a real board

A web page can't build a sketch for the board or upload it. So the work is shared:

1. **Copy for my board** copies your sketch, with the names changed where the board you chose differs: `A0` becomes `A2` for
   FRDM-MCXN947, for example. The list is `REAL` in `missions.js`.
2. You paste it into the **Arduino IDE**, which compiles and uploads it. From then on it runs on the chip, and the simulator
   has no part in it.
3. **Use my real board** connects the page to the board's serial port.

The third step uses *Web Serial*, a feature of Chrome and Edge on a computer. A page can't open a port by itself: the browser
shows a list, and only the port you pick is opened. The list has only USB devices with NXP's vendor ID (`0x1FC9`), which the
MCU-Link debug probe on the FRDM boards uses. The port is opened at 115200 baud, so the sketch needs `Serial.begin(115200)`.

From there, text goes both ways, exactly as with the IDE's Serial Monitor. What arrives goes through the same function as
the simulated board's text, `receive()`, so the Serial Monitor and the plotter work the same. In mission 12, the jump game
only looks for the word `JUMP` in that text. It doesn't know or care whether the button is real.

- Only one program can have the port open. Close the IDE's Serial Monitor before you connect the page, and disconnect the
  page before you open the IDE's again.
- Text is all the page gets. It can't see the real board's pins, so the drawing stays dark, and only mission 12 can be
  completed with a real board.

## Small things

- **The editor** is an ordinary text box with transparent letters, on top of a colored copy of the same text.
- **The plotter** draws the first number in each line, for the last 150 lines.
- **Your sketches stay with you.** They and your finished missions are kept in the browser's `localStorage`, and are sent nowhere.
- **Only the opening of the page is counted**, with [GoatCounter](https://www.goatcounter.com/help/privacy). The page loads a
  picture of one dot from there, and its address says two things: the language of the page, and the site you came from. From
  the request itself GoatCounter tells the country and the browser; it doesn't store your IP address, and sets no cookie.
- **"Post on X"** is an ordinary link: it opens X with a text filled in, and nothing is posted until you press the button there.

## Look inside while it runs

Press Run, open the browser's developer tools (F12, or Option+Command+I on a Mac), and try these in the console:

```js
preprocess("digitalWrite(LEDR, LOW);", []).map((t) => t.v)  // the pieces
runner.ast.funcs.get("loop").body                           // the tree of your loop()
board.now / 1000                                            // milliseconds since the start
board.log.slice(-5)                                         // the last writes: [microseconds, pin, level]
check.lamp                                                  // how bright each color is, 0 to 1
setKnob(0)                                                  // turn the knob
nearest("digitalRaed")                                      // "Did you mean ...?"
```

The whole page is about 1,200 lines without the drawing. [`sim.js`](sim.js) reads from top to bottom in the order above:
values, pieces, tree, board, running.

## What it can't do

It knows the part of C++ and of the Arduino API that beginners' sketches use. There are no libraries, pointers, structs or
two-dimensional arrays, and no `SPI` or `Serial1`. A sketch that works here should work on a real board after "Copy for my
board", but the reverse isn't true. When you outgrow it, go on to the [tutorial](../../TUTORIAL.md) and a real board.
