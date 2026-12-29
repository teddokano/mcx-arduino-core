# Your first code

[日本語](first_code.ja.md)

This page is for people who have never written any code. You need no board: try everything as you read, in the browser, in
[MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=blink).

**To begin with, [1](#1-run-it-then-change-one-thing) and [2](#2-how-to-read-the-code) are enough.** Come back for the
rest when a mission makes you wonder "how do I write that?" No mistake you type can break the Playground or a board, so
change things and see.

| I want to | See |
|---|---|
| Just start | [1. Run it, then change one thing](#1-run-it-then-change-one-thing) |
| Know what the words mean | [2. How to read the code](#2-how-to-read-the-code) |
| Understand a red error message | [3. Five rules for writing](#3-five-rules-for-writing) |
| Add lines of my own | [4. Adding lines](#4-adding-lines) |
| Have the board remember a number | [5. Variables](#5-variables-a-name-for-a-number) |
| Do something only in some cases | [6. `if`](#6-if-only-when) |
| Do the same thing many times | [7. `for`](#7-for-again-and-again) |
| Find out why it does something else | [8. Look inside](#8-look-inside-serialprintln), [9. When you are stuck](#9-when-you-are-stuck) |

## 1. Run it, then change one thing

Open [mission 1 of the Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=blink) in another
tab. The code is on the left, and a drawing of the board on the right (below it on a phone).

1. Press **▶ Run**. The green LED on the board blinks slowly.
2. Change both `500`s in the code to `100`.
3. Press **▶ Run** again. It blinks faster, and the mission is complete!

You have just written code. **Change a little, run it, and look**: that is what everyone who writes code does, over and
over.

- Changing the text alone changes nothing on the board. Press **▶ Run** after each change.
- If you get lost, **↺ Start over** brings the first code back.

## 2. How to read the code

What you write for the board is called a **sketch** in Arduino. This is the one you just ran, with notes:

```cpp
void setup() {                      // what to do once, at the start
  pinMode(LED_BUILTIN, OUTPUT);     // get the LED ready to be turned on and off
}

void loop() {                       // what to do after that, again and again
  digitalWrite(LED_BUILTIN, LOW);   // turn the LED on
  delay(500);                       // wait for half a second
  digitalWrite(LED_BUILTIN, HIGH);  // turn the LED off
  delay(500);                       // wait for half a second
}
```

The board goes **from top to bottom, one line at a time**. It does what is between the `{` and the `}` of `setup()` once,
and then what is between those of `loop()`, over and over until you stop it. On, wait, off, wait, and back to the top:
that is a blink.

<img src="../../img/setup_loop.svg" alt="Run, then setup() once, then the four steps of loop() from top to bottom, and an arrow from the last step back to the first: again" width="640">

One instruction looks like this:

> `digitalWrite` `(` `LED_BUILTIN` `,` `LOW` `)` `;`

- **`digitalWrite`** is what to do: the name of the instruction
- **inside `( )`** is what to do it to, and how, with a `,` between them
- **`;`** ends the instruction, as a period ends a sentence

So this line says "make `LED_BUILTIN`, the LED on the board, `LOW`".

| You write | It means |
|---|---|
| `pinMode(which, OUTPUT)` | Use it to send something **out** of the board, such as light or sound |
| `pinMode(which, INPUT_PULLUP)` | Use it to **read** something, such as a button |
| `digitalWrite(which, LOW)` | Make it `LOW`. The LED on this board is **on** when it is `LOW` |
| `digitalWrite(which, HIGH)` | Make it `HIGH`. The LED on this board is **off** when it is `HIGH` |
| `delay(500)` | Wait. 1000 is one second, so 500 is half a second |
| `// ...` | A note for people. The board skips it |

> On with `LOW` looks the wrong way round. It comes from how the LED is wired on this board. For now, "`LOW` is on" is all
> you need.

## 3. Five rules for writing

A computer reads exactly what you wrote, so one wrong character stops it. Everybody makes these mistakes, every day. The
Playground tells you the line and the reason in red.

| Rule | Break it, and you see |
|---|---|
| End each instruction with `;` | `Line 7: Is a ; missing at the end of this line?` |
| Every `{` needs its `}`, and every `(` its `)` | `Line 5: A { has no } to close it.` |
| Capital letters matter: `digitalWrite` has a capital `W` | `Line 6: digitalwrite isn't known. Did you mean digitalWrite?` |
| Text to show goes between `"` and `"` | `Line 8: Hello isn't known.` |
| Instructions go inside `setup()` or `loop()` | `Line 11: delay(...) is outside setup() and loop(). Move it into one of them.` |

The spaces at the start of a line are there to make it easy to read. The sketch works with any number of them.

## 4. Adding lines

You can write as many instructions as you like. While you are new to it, the safest way is to **copy a line that works, and
change a little of it**. New lines go between the `{` and the `}` of `setup()` or `loop()`.

This sketch has the lines of the blink twice, with a longer rest at the end. The LED beats like a heart.

**To try it**: delete all the code in the Playground (Ctrl+A, or Command+A on a Mac, selects it all), paste this, and press
**▶ Run**.

```cpp
void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_BUILTIN, LOW);   // ba
  delay(100);
  digitalWrite(LED_BUILTIN, HIGH);
  delay(150);
  digitalWrite(LED_BUILTIN, LOW);   // dum
  delay(100);
  digitalWrite(LED_BUILTIN, HIGH);
  delay(700);                       // a longer rest
}
```

**Try this**: change every `LED_BUILTIN` to `LEDR`, and the heart is red. `LEDB` makes it blue.

## 5. Variables: a name for a number

A **variable** is a box with a name on it, which holds a number.

```cpp
int interval = 50;  // make a box named interval, and put 50 in it

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_BUILTIN, LOW);
  delay(interval);                  // wait for the number in the box
  digitalWrite(LED_BUILTIN, HIGH);
  delay(interval);
  interval = interval + 20;         // make the number 20 larger
}
```

The blink starts fast, and gets slower and slower.

- **`int`** means "make a box for a whole number". Write it once, where you make the box. For numbers such as `25.5`, use
  `float` in place of `int`.
- **`=`** doesn't mean "is equal to". It means "**put what is on the right into the box on the left**". So
  `interval = interval + 20` takes what is in the box, adds 20, and puts it back.
- **The name** is up to you. One that says what the number is for helps you read the sketch later.
- `+`, `-`, `*` and `/` add, subtract, multiply and divide. Dividing whole numbers gives a whole number: `7 / 2` is `3`.
- Adding 1 is so common that `count = count + 1;` has a short form: `count++;`
- Make a box that has to remember its number at the very top, before `setup()`. One made inside `loop()` is new each time
  round.

## 6. `if`: only when

What is inside `{ }` is done only when what is inside `( )` is true. After `else` comes what to do when it isn't.

```cpp
void setup() {
  pinMode(LEDR, OUTPUT);
  pinMode(SW2, INPUT_PULLUP);
}

void loop() {
  if (digitalRead(SW2) == LOW) {  // if SW2 is pressed
    digitalWrite(LEDR, LOW);      // turn the red LED on
  } else {                        // if it isn't
    digitalWrite(LEDR, HIGH);     // turn it off
  }
}
```

Press **▶ Run**, then hold **SW2** below the board: the LED is red for as long as you hold it. `digitalRead(SW2)` reads the
button, and gives `LOW` while it is pressed.

| You write | It means |
|---|---|
| `a == b` | is the same (**two** `=`) |
| `a != b` | is different |
| `a > b`, `a < b` | is larger, is smaller |
| `a >= b`, `a <= b` | is at least, is at most |

`=` puts a number in, `==` compares. People who have written code for years still mix them up.

**Try this**: in the sketch of [5](#5-variables-a-name-for-a-number), add these three lines after
`interval = interval + 20;`. When the blink gets slow, it starts again from fast.

```cpp
  if (interval > 300) {
    interval = 50;
  }
```

## 7. `for`: again and again

To do something a fixed number of times, use `for` rather than writing the lines again and again.

```cpp
void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  for (int i = 0; i < 3; i++) {       // three times
    digitalWrite(LED_BUILTIN, LOW);
    delay(100);
    digitalWrite(LED_BUILTIN, HIGH);
    delay(100);
  }
  delay(1000);                        // rest for a second
}
```

Three quick blinks, and a rest. You can take `for (int i = 0; i < 3; i++)` as a set phrase for "three times", and change
the `3`.

Read in full, it says: start with 0 in a box named `i`, go on while `i` is smaller than 3, and add 1 each time. You can use
`i` inside the `{ }` too: it is 0, then 1, then 2.

## 8. Look inside: `Serial.println`

You can't see what goes on inside the board, so have it send you text.

```cpp
void setup() {
  Serial.begin(115200);         // get ready to send text
  pinMode(SW2, INPUT_PULLUP);
}

void loop() {
  int button = digitalRead(SW2);
  Serial.print("button = ");    // send what is between the " " as it is
  Serial.println(button);       // send the number in the box, and start a new line
  delay(200);
}
```

`button = 1` comes up again and again in the **Serial Monitor** below the board, and `button = 0` while you hold SW2.
`HIGH` is 1, and `LOW` is 0.

- With `" "` you get the very words you wrote. Without them, you get **what is in** the box of that name.
- `print` stays on the same line, `println` starts a new one after it.

When a sketch does something you didn't expect, print the numbers you wonder about. Most of the time, that shows you why.

## 9. When you are stuck

1. **Look at the line number in red.** If that line looks right, look at **the one above** too: that is often where a `;`
   is missing.
2. **Suspect your last change.** Change one thing at a time, and go on once it works.
3. **Print the numbers inside** with [`Serial.println`](#8-look-inside-serialprintln).
4. Press **↺ Start over**, and begin again from something that works.
5. **Ask an AI.** Give it the text under "With an AI as your tutor" at the bottom of the Playground, and it starts with
   hints. Paste your code and the error message too.

The Arduino IDE says it in other words: [how to read them](../troubleshooting.md#a-mistake-in-the-sketch).

**You can leave a line you don't understand as it is.** The missions can be solved without knowing what every line does.

## 10. What each mission uses

| Mission | What you do | See |
|---|---|---|
| [1. Blink the LED](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=blink) | Change a number | [1](#1-run-it-then-change-one-thing) |
| [2. Mix a color](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=colors) | Change `HIGH` and `LOW` | [2](#2-how-to-read-the-code) |
| [3. A message from the board](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=hello) | Change what is between the `" "` | [8](#8-look-inside-serialprintln) |
| [4. Press the button](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=button) | Copy lines, and change a little | [4](#4-adding-lines) |
| [5. A thermometer](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=temperature) | If it is above 30 degrees... | [6](#6-if-only-when) |
| [6. Read a knob](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=knob) | Repeat a `*` as often as the knob says | [7](#7-for-again-and-again) |
| [7. A dimmer](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=dimmer) | Change a calculation | [5](#5-variables-a-name-for-a-number) |
| [8. Play a tune](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=melody) | Copy lines, and change the numbers | [4](#4-adding-lines) |
| [9. A spooky instrument](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=theremin) | If SW2 is pressed... | [6](#6-if-only-when) |
| [10. How fast are you?](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=reaction) | Just play | |
| [11. Keep the record](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=highscore) | Put a variable and an `if` together | [5](#5-variables-a-name-for-a-number), [6](#6-if-only-when) |
| [12. A game controller](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=game) | Just play | |

There is no need to go in order. Start with the one that looks like fun.

## Next

- **Run it on a real board**: the [tutorial](../../TUTORIAL.md). The sketches on this page work on a real board as they are.
- **Make something of your own**: [Small projects](projects.md), step by step, with hints
- **Use a knob, sounds and sensors**: [More sketches](../more_sketches.md)
- **Look things up**: Arduino's own [Language Reference](https://docs.arduino.cc/language-reference/) explains the
  instructions one by one.
