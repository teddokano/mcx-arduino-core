# Small projects

[日本語](projects.ja.md)

For when you have finished the missions of [MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=en) or
the [tutorial](../../TUTORIAL.md), and want to make something of your own. Each project is split into a few small steps.

| Project | Parts | What is new |
|---|---|---|
| [1. Dice](#1-dice) | none | Numbers by chance (`random`) |
| [2. Who is faster?](#2-who-is-faster) | none | Waiting for a press (`while`) |
| [3. A secret code](#3-a-secret-code) | none | A row of numbers (an array), an instruction of your own (a function) |
| [4. A kitchen timer](#4-a-kitchen-timer) | none (a piezo buzzer adds sound) | Counting down |
| [5. A music box](#5-a-music-box) | piezo buzzer, 10kΩ potentiometer | A tune as data |

## How to go about it

1. **Do one step at a time, and run it each time.** Go on once it works.
2. When you don't know how, open the **hint**. It has a part of the answer.
3. The **finished example** is the last resort. There is more than one way to write it: if yours works, it is right.

You can make all of them in the browser, in
[the Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=button). Delete all the code there
first (**↺ Start over** brings it back). [Your first code](first_code.md) explains `if` and `for`. With a real board, start
with a new sketch in the Arduino IDE.

## 1. Dice

Press SW2 to get a number from 1 to 6. The LED blinks that many times.

**Step 1**: SW2 prints a number from 1 to 6 in the Serial Monitor.

<details>
<summary>Hint</summary>

`random(1, 7)` gives a whole number by chance: at least 1, and **less than** 7. Use it inside an `if`.

```cpp
  if (digitalRead(SW2) == LOW) {
    int dice = random(1, 7);
    Serial.println(dice);
    delay(500);
  }
```

</details>

**Step 2**: the green LED blinks that many times.

<details>
<summary>Hint</summary>

Use `dice` in place of the number of times in a `for`.

```cpp
    for (int i = 0; i < dice; i++) {
```

</details>

**Step 3**: the numbers are different after each RESET. On a real board, they come in **the same order** after every RESET,
because `random` works out numbers that only look like chance.

<details>
<summary>Hint</summary>

Add `randomSeed(micros());` just before `random`. `micros()` is the time since the start, in millionths of a second. Nobody
presses a button at exactly the same time twice, so the calculation starts from a different place.

</details>

<details>
<summary>A finished example</summary>

```cpp
void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(SW2, INPUT_PULLUP);
  digitalWrite(LED_BUILTIN, HIGH);  // off
}

void loop() {
  if (digitalRead(SW2) == LOW) {
    randomSeed(micros());
    int dice = random(1, 7);  // 1 to 6
    Serial.println(dice);

    for (int i = 0; i < dice; i++) {
      digitalWrite(LED_BUILTIN, LOW);
      delay(200);
      digitalWrite(LED_BUILTIN, HIGH);
      delay(200);
    }
    delay(500);
  }
}
```

</details>

**More**: light the red LED for a 6. Throw two dice, and print the sum.

## 2. Who is faster?

A game for two. When the green LED comes on, one presses SW2 and the other SW3. The color of the faster one lights up. In
the Playground, the <kbd>2</kbd> and <kbd>3</kbd> keys work too (click somewhere outside the code first).

**Step 1**: the green LED comes on after 2 to 5 seconds, by chance.

<details>
<summary>Hint</summary>

`delay(random(2000, 5000));` waits between 2 and 5 seconds. Turn all three colors off in `setup()`.

</details>

**Step 2**: wait until one of the buttons is pressed, then turn the green LED off.

<details>
<summary>Hint</summary>

`while (condition) { }` goes on for as long as the condition is true. Here: while neither is pressed, keep reading the
buttons. `&&` means "and".

```cpp
  int left = HIGH;
  int right = HIGH;
  while (left == HIGH && right == HIGH) {
    left = digitalRead(SW2);
    right = digitalRead(SW3);
  }
```

</details>

**Step 3**: red if SW2 was first, blue if SW3 was. It can also be a draw.

<details>
<summary>Hint</summary>

`left` and `right` still hold what was read last. `if (left == LOW && right == LOW)` is a draw, `else if (left == LOW)` is
a win for SW2, and the `else` that is left is a win for SW3.

</details>

<details>
<summary>A finished example</summary>

```cpp
void setup() {
  Serial.begin(115200);
  pinMode(LEDR, OUTPUT);
  pinMode(LEDG, OUTPUT);
  pinMode(LEDB, OUTPUT);
  pinMode(SW2, INPUT_PULLUP);
  pinMode(SW3, INPUT_PULLUP);
  digitalWrite(LEDR, HIGH);  // off
  digitalWrite(LEDG, HIGH);
  digitalWrite(LEDB, HIGH);
}

void loop() {
  Serial.println("Ready...");
  delay(random(2000, 5000));
  digitalWrite(LEDG, LOW);  // go!

  int left = HIGH;
  int right = HIGH;
  while (left == HIGH && right == HIGH) {  // until one is pressed
    left = digitalRead(SW2);
    right = digitalRead(SW3);
  }
  digitalWrite(LEDG, HIGH);

  if (left == LOW && right == LOW) {
    Serial.println("Draw!");
  } else if (left == LOW) {
    Serial.println("SW2 wins!");
    digitalWrite(LEDR, LOW);
  } else {
    Serial.println("SW3 wins!");
    digitalWrite(LEDB, LOW);
  }

  delay(2000);
  digitalWrite(LEDR, HIGH);
  digitalWrite(LEDB, HIGH);
}
```

</details>

**More**: call a false start when a button is down before the green light. The first to win five times is the champion.

## 3. A secret code

Press SW2 and SW3 four times in the right order, and it opens. Red is locked, green is open.

**Step 1**: make an instruction `readButton()` that waits for a press and gives back `2` or `3`. Each press prints one
number in the Serial Monitor.

<details>
<summary>Hint</summary>

`int name() { ... return number; }` makes an instruction of your own that gives back a number. Write it outside `setup()`
and `loop()`. In `loop()`, use it as in `Serial.println(readButton());`.

Inside, wait for a press first. Then **wait until the button is let go**, or one press counts many times. The `delay(50)`s
sit out the moment when the contacts of the button bounce.

</details>

**Step 2**: after four presses, print whether the order was right.

<details>
<summary>Hint</summary>

`const int CODE[4] = {2, 3, 3, 2};` keeps four numbers in a row: an **array**. Take them out with `CODE[0]` to `CODE[3]`.
**The count starts at 0.**

Start with `bool ok = true;`, and make it `ok = false;` as soon as one button is different. `!=` means "is different".

Don't tell on the way that a press was wrong. If you do, anyone can open it by trying one press at a time.

</details>

**Step 3**: if it is right, the green LED is on for three seconds, and it locks again. If not, the red LED blinks.

<details>
<summary>A finished example</summary>

```cpp
const int CODE[4] = {2, 3, 3, 2};  // the secret: SW2, SW3, SW3, SW2

void setup() {
  Serial.begin(115200);
  pinMode(LEDR, OUTPUT);
  pinMode(LEDG, OUTPUT);
  pinMode(SW2, INPUT_PULLUP);
  pinMode(SW3, INPUT_PULLUP);
  digitalWrite(LEDR, LOW);   // red: locked
  digitalWrite(LEDG, HIGH);
}

// Waits for a press, and gives 2 for SW2 or 3 for SW3
int readButton() {
  int button = 0;
  while (button == 0) {
    if (digitalRead(SW2) == LOW) {
      button = 2;
    }
    if (digitalRead(SW3) == LOW) {
      button = 3;
    }
  }
  delay(50);
  while (digitalRead(SW2) == LOW || digitalRead(SW3) == LOW) {
    // wait until it is let go
  }
  delay(50);
  return button;
}

void loop() {
  bool ok = true;
  for (int i = 0; i < 4; i++) {
    if (readButton() != CODE[i]) {
      ok = false;
    }
    Serial.print("*");
  }

  if (ok) {
    Serial.println(" Open!");
    digitalWrite(LEDR, HIGH);
    digitalWrite(LEDG, LOW);
    delay(3000);
    digitalWrite(LEDG, HIGH);
    digitalWrite(LEDR, LOW);
  } else {
    Serial.println(" Wrong");
    for (int i = 0; i < 3; i++) {
      digitalWrite(LEDR, HIGH);
      delay(100);
      digitalWrite(LEDR, LOW);
      delay(100);
    }
  }
}
```

</details>

**More**: use six presses (change every `4`). After three wrong tries, take no presses for 10 seconds.

## 4. A kitchen timer

Each press of SW2 adds 10 seconds, and SW3 starts it. When the time is up, the red LED blinks. With a piezo buzzer between
`D13` and `GND`, it sounds as well ([wiring](../more_sketches.md#sound-tone--notone)).

**Step 1**: each press of SW2 makes the number in the Serial Monitor 10 larger.

<details>
<summary>Hint</summary>

Make the box that remembers the number, `int seconds = 0;`, before `setup()`. A `delay(300);` keeps it from growing many
times in one press.

</details>

**Step 2**: SW3 starts it. The number goes down by 1 every second, and stops at 0.

<details>
<summary>Hint</summary>

Inside `while (seconds > 0) { ... }`, wait for a second, and take 1 away with `seconds--;`.

A short flash of the blue LED shows that it is running: on for 100, off for 900, a second in all.

</details>

**Step 3**: at 0, the red LED blinks ten times, with a sound.

<details>
<summary>Hint</summary>

`tone(D13, 1000, 150);` plays 1000 Hz for 0.15 seconds. The Playground plays it even in a mission that doesn't show the
buzzer.

</details>

<details>
<summary>A finished example</summary>

```cpp
int seconds = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LEDR, OUTPUT);
  pinMode(LEDB, OUTPUT);
  pinMode(SW2, INPUT_PULLUP);
  pinMode(SW3, INPUT_PULLUP);
  digitalWrite(LEDR, HIGH);  // off
  digitalWrite(LEDB, HIGH);
}

void loop() {
  if (digitalRead(SW2) == LOW) {  // 10 seconds more
    seconds = seconds + 10;
    Serial.println(seconds);
    delay(300);
  }

  if (digitalRead(SW3) == LOW && seconds > 0) {  // start
    while (seconds > 0) {
      digitalWrite(LEDB, LOW);
      delay(100);
      digitalWrite(LEDB, HIGH);
      delay(900);
      seconds--;
      Serial.println(seconds);
    }

    Serial.println("Time's up!");
    for (int i = 0; i < 10; i++) {
      digitalWrite(LEDR, LOW);
      tone(D13, 1000, 150);
      delay(200);
      digitalWrite(LEDR, HIGH);
      delay(200);
    }
  }
}
```

</details>

On FRDM-MCXC444, `D13` is also the green LED, so that lights with the sound.

**More**: use red in place of blue for the last 5 seconds. Add a minute at a time, for instant noodles.

## 5. A music box

Press SW2 to hear "Twinkle, Twinkle, Little Star". The knob sets the speed.

**You need**: a piezo buzzer (between `D13` and `GND`) and a 10kΩ potentiometer (the middle leg to `A0`). The wiring is
under [Sound](../more_sketches.md#sound-tone--notone) and [Analog input](../more_sketches.md#analog-input-analogread). In the
Playground, [mission 9](https://teddokano.github.io/mcx-arduino-core/play/?lang=en&mission=theremin) has both.

> **On FRDM-MCXN947**, connect the potentiometer to `A2`, and change `A0` in the sketch to `A2`.

**Step 1**: SW2 plays C, C, G, G, A, A, G.

<details>
<summary>Hint</summary>

Seven pairs of `tone` and `delay` work, but with the notes in an array and a `for` that plays them in turn, it is easy to
change the tune.

| Note | C | D | E | F | G | A | B |
|---|---|---|---|---|---|---|---|
| Hz | 262 | 294 | 330 | 349 | 392 | 440 | 494 |

</details>

**Step 2**: give the notes different lengths, and go on with F, F, E, E, D, D, C.

<details>
<summary>Hint</summary>

Make a second array, `BEATS`: 1 for a normal note, 2 for a long one. A note then lasts `the length of a beat * BEATS[i]`.

Leave a short gap between the notes, or two of the same run together.

</details>

**Step 3**: the knob changes the speed.

<details>
<summary>Hint</summary>

`map(analogRead(A0), 0, 1023, 700, 150)` turns 0-1023 into 700-150. Use it as the length of a beat: the higher the knob,
the shorter the beat, and the faster the tune. Read it inside the `for`, and it changes while the tune plays.

</details>

<details>
<summary>A finished example</summary>

```cpp
const int COUNT = 14;
const int NOTES[COUNT] = {262, 262, 392, 392, 440, 440, 392, 349, 349, 330, 330, 294, 294, 262};
const int BEATS[COUNT] = {1, 1, 1, 1, 1, 1, 2, 1, 1, 1, 1, 1, 1, 2};

void setup() {
  pinMode(SW2, INPUT_PULLUP);
}

void loop() {
  if (digitalRead(SW2) == LOW) {
    for (int i = 0; i < COUNT; i++) {
      int beat = map(analogRead(A0), 0, 1023, 700, 150);  // the knob sets the speed
      int time = beat * BEATS[i];
      tone(D13, NOTES[i], time - 40);  // a short gap between the notes
      delay(time);
    }
  }
}
```

</details>

**More**: play a tune you like. Have SW3 play another one.

## Let it grow

- **Put two together.** Add sounds to the game. Have the lock play a tune when it opens.
- **Keep it with the power off.** [`EEPROM`](../more_sketches.md#keeping-data-across-resets-eeprom) can hold a best score or
  the secret code.
- **Add parts.** [Choosing a board and parts, and wiring them](parts_and_wiring.md) tells what to get, and how to connect
  it.
- **Make it with an AI.** Give it the text under "With an AI as your tutor" at the bottom of the Playground, and tell it
  what you would like to make.
