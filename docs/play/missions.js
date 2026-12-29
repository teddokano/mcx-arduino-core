// Copyright (c) 2026 Tedd OKANO
// SPDX-License-Identifier: MIT
// The missions: a sketch that works, and a change to make to it. check() looks at the simulated board, many times a second,
// and is true once the change works. c.m starts empty at every Run. `answer` is one way to do it; ?selftest runs them all.
const NEEDS_SENSOR = "sensor";
const MISSIONS = [
  {
    id: "blink", icon: "💡", view: [-8, -4, 70, 97], doc: "tutorial:3-blink-the-led:3-ledを点滅させる",
    title: { en: "Blink the LED", ja: "LEDをピカピカ" },
    story: { en: "The first thing everyone does with a new board. <code>LOW</code> turns this LED on, <code>HIGH</code> turns it off, and <code>delay()</code> waits, in milliseconds.", ja: "新しいボードで、だれもが最初にやること。このLEDは<code>LOW</code>で点き、<code>HIGH</code>で消えます。<code>delay()</code>は待つ時間で、単位は1000分の1秒です。" },
    todo: { en: "Make it blink fast: at least 3 times a second.", ja: "もっと速く！ 1秒に3回以上、点滅させよう。" },
    hint: { en: "One blink is both <code>delay</code>s added together. 3 times a second is 333 ms or less for the two.", ja: "1回の点滅は、2つの<code>delay</code>を足した長さ。1秒に3回なら、2つ合わせて333以下です。" },
    sketch: `void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_BUILTIN, LOW);   // on
  delay(500);
  digitalWrite(LED_BUILTIN, HIGH);  // off
  delay(500);
}
`,
    answer: (s) => s.replaceAll("500", "100"),
    check: (c) => { const a = c.b.log.filter((x) => x[1] === PIN.LEDG && x[2] === 0).slice(-5).map((x) => x[0]); return a.length === 5 && (a[4] - a[0]) / 4 < 340e3 && (a[4] - a[0]) / 4 > 20e3; },
  },
  {
    id: "colors", icon: "🌈", view: [-8, -4, 70, 97], doc: "tutorial:3-blink-the-led:3-ledを点滅させる",
    title: { en: "Mix a color", ja: "色をまぜよう" },
    story: { en: "The LED is really three: red (<code>LEDR</code>), green (<code>LEDG</code>) and blue (<code>LEDB</code>). Light two at once and the colors mix.", ja: "このLEDの中身は、赤（<code>LEDR</code>）・緑（<code>LEDG</code>）・青（<code>LEDB</code>）の3つ。いっしょに点けると、色がまざります。" },
    todo: { en: "Make purple.", ja: "むらさき色にしよう。" },
    hint: { en: "Purple is red and blue. Which line keeps the blue one off?", ja: "むらさきは、赤と青。青を消しているのは、どの行？" },
    sketch: `void setup() {
  pinMode(LEDR, OUTPUT);
  pinMode(LEDG, OUTPUT);
  pinMode(LEDB, OUTPUT);

  digitalWrite(LEDR, LOW);   // on
  digitalWrite(LEDG, HIGH);  // off
  digitalWrite(LEDB, HIGH);  // off
}

void loop() {
}
`,
    answer: (s) => s.replace("LEDB, HIGH", "LEDB, LOW"),
    check: (c) => c.hold("purple", c.lamp.r > 0.3 && c.lamp.b > 0.3 && c.lamp.g < 0.1, 400),
  },
  {
    id: "hello", icon: "💬", view: [-8, -4, 70, 97], doc: "tutorial:4-print-some-text:4-文字を表示する",
    title: { en: "A message from the board", ja: "ボードからのメッセージ" },
    story: { en: "The board sends text to your computer with <code>Serial</code>. Look at the Serial Monitor below. <code>println</code> starts a new line at the end, <code>print</code> doesn't.", ja: "ボードは<code>Serial</code>で、パソコンに文字を送れます。下のシリアルモニタを見てください。<code>println</code>は最後に改行し、<code>print</code>はしません。" },
    todo: { en: "Put your name in the message.", ja: "メッセージに、あなたの名前を入れよう。" },
    hint: { en: "Change the text between the quotes, such as <code>\"Hello, Alex! \"</code>.", ja: "<code>\"</code>と<code>\"</code>の間の文字を、<code>\"Hello, Taro! \"</code>のように変えます。" },
    sketch: `int count = 0;

void setup() {
  Serial.begin(115200);
}

void loop() {
  Serial.print("Hello! ");
  Serial.println(count);
  count++;
  delay(1000);
}
`,
    answer: (s) => s.replace("Hello! ", "Hello, Alex! "),
    check: (c) => c.text.split("\n").slice(0, -1).some((l) => /\p{L}/u.test(l.replace(/hello/gi, ""))),
  },
  {
    id: "button", icon: "👆", view: [-8, -4, 70, 97], doc: "tutorial:5-light-it-with-a-button:5-ボタンで光らせる",
    title: { en: "Press the button", ja: "ボタンでスイッチ" },
    story: { en: "Hold <b>SW2</b> (on the board, or the button below it). A button reads <code>LOW</code> while it is pressed.", ja: "<b>SW2</b>を押してみてください（ボードの上でも、下のボタンでも）。ボタンは、押している間<code>LOW</code>と読めます。" },
    todo: { en: "Add the other button: SW3 lights the red LED.", ja: "もう1つのボタンも使おう。SW3で、赤が点くように。" },
    hint: { en: "You need three more lines: a <code>pinMode</code> for <code>LEDR</code>, one for <code>SW3</code>, and a <code>digitalWrite</code> in <code>loop()</code>.", ja: "3行足します。<code>LEDR</code>と<code>SW3</code>の<code>pinMode</code>と、<code>loop()</code>の中の<code>digitalWrite</code>です。" },
    sketch: `void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(SW2, INPUT_PULLUP);
}

void loop() {
  digitalWrite(LED_BUILTIN, digitalRead(SW2));
}
`,
    answer: (s) => s.replace("SW2, INPUT_PULLUP);", "SW2, INPUT_PULLUP);\n  pinMode(LEDR, OUTPUT);\n  pinMode(SW3, INPUT_PULLUP);").replace("digitalRead(SW2));", "digitalRead(SW2));\n  digitalWrite(LEDR, digitalRead(SW3));"),
    play: [[300, "sw3", true], [800, "sw3", false]],
    check: (c) => c.both(c.b.sw3 && c.lamp.r > 0.5, !c.b.sw3 && c.lamp.r < 0.1),
  },
  {
    id: "temperature", icon: "🌡️", view: [-8, -4, 70, 97], needs: NEEDS_SENSOR, doc: "tutorial:6-read-the-temperature:6-温度を測る",
    title: { en: "A thermometer", ja: "温度計をつくる" },
    story: { en: "The small chip near the bottom of the board measures the temperature. Put a <b>finger</b> on it (the button below) and watch the numbers.", ja: "ボードの下のほうにある小さなチップが、温度を測っています。<b>指</b>を当てて（下のボタン）、数字を見てください。" },
    todo: { en: "Make a heat alarm: the red LED lights above 30 degrees, and goes out below.", ja: "暑さ警報をつくろう。30度を超えたら赤が点き、下がったら消えるように。" },
    hint: { en: "<code>if (t > 30) { ... } else { ... }</code>, with a <code>digitalWrite(LEDR, ...)</code> in each. <code>LOW</code> is on.", ja: "<code>if (t > 30) { ... } else { ... }</code>の両方に、<code>digitalWrite(LEDR, ...)</code>を書きます。<code>LOW</code>で点きます。" },
    sketch: `#include <Wire.h>

float readTemperature() {
  Wire1.beginTransmission(0x48);  // the sensor
  Wire1.write(0x00);              // its temperature
  Wire1.endTransmission(false);
  Wire1.requestFrom(0x48, 2);
  int high = Wire1.read();
  int low = Wire1.read();
  int16_t raw = (high << 8) | low;
  return raw / 256.0;
}

void setup() {
  Serial.begin(115200);
  Wire1.begin();
  pinMode(LEDR, OUTPUT);
  digitalWrite(LEDR, HIGH);  // off
}

void loop() {
  float t = readTemperature();
  Serial.println(t);

  delay(300);
}
`,
    answer: (s) => s.replace("println(t);\n", "println(t);\n  if (t > 30) {\n    digitalWrite(LEDR, LOW);\n  } else {\n    digitalWrite(LEDR, HIGH);\n  }\n"),
    play: [[500, "temp", 33], [1500, "temp", 25]],
    check: (c) => c.both(c.b.temp > 30.5 && c.lamp.r > 0.5, c.b.temp < 29.5 && c.lamp.r < 0.1, 500),
  },
  {
    id: "knob", icon: "🎛️", view: [-73, 21, 133, 56], doc: "more:analog-input-analogread:アナログ入力-analogread",
    title: { en: "Read a knob", ja: "つまみを読む" },
    story: { en: "Turn the blue knob. <code>analogRead</code> gives a number from 0 to 1023. Try the <b>Plotter</b> tab too: it draws the numbers.", ja: "青いつまみを回してみてください。<code>analogRead</code>で、0から1023の数字になります。<b>プロッタ</b>のタブを開くと、グラフにもなります。" },
    todo: { en: "Print a bar of <code>*</code> instead of the number: longer when you turn the knob up.", ja: "数字の代わりに<code>*</code>を並べて、つまみを上げるほど長くなる棒にしよう。" },
    hint: { en: "<code>for (int i = 0; i < value / 25; i++) Serial.print(\"*\");</code> and then an empty <code>Serial.println();</code>", ja: "<code>for (int i = 0; i < value / 25; i++) Serial.print(\"*\");</code>のあとに、<code>Serial.println();</code>で改行します。" },
    sketch: `void setup() {
  Serial.begin(115200);
}

void loop() {
  int value = analogRead(A0);
  Serial.println(value);
  delay(100);
}
`,
    answer: (s) => s.replace("  Serial.println(value);", "  for (int i = 0; i < value / 25; i++) {\n    Serial.print(\"*\");\n  }\n  Serial.println();"),
    play: [[300, "knob", 100], [700, "knob", 900]],
    check: (c) => { const a = c.text.split("\n").slice(-60, -1).map((l) => l.trim()).filter((l) => /^\D*$/.test(l)).map((l) => (l.match(/[*#=■█-]/g) || []).length); return a.length > 3 && Math.max(...a) - Math.min(...a) >= 8; },
  },
  {
    id: "dimmer", icon: "🔆", view: [-73, 21, 133, 56], doc: "more:pwm-output-analogwrite:pwm出力-analogwrite",
    title: { en: "A dimmer", ja: "明るさを変える" },
    story: { en: "<code>analogWrite</code> takes 0 to 255 and makes the red LED dim or bright. <code>value / 4</code> brings 0-1023 down to 0-255.", ja: "<code>analogWrite</code>に0から255を渡すと、赤いLEDの明るさが変わります。<code>value / 4</code>で、0〜1023を0〜255にしています。" },
    todo: { en: "Turn it round: the LED gets brighter as you turn the knob <b>down</b>.", ja: "逆にしよう。つまみを<b>下げる</b>ほど、明るくなるように。" },
    hint: { en: "255 is full brightness. What is <code>255 - something</code>?", ja: "255がいちばん明るい。<code>255 - なにか</code>にすると…？" },
    sketch: `void setup() {
  pinMode(PWM0, OUTPUT);
}

void loop() {
  int value = analogRead(A0);
  analogWrite(PWM0, value / 4);
  delay(20);
}
`,
    answer: (s) => s.replace("PWM0, value / 4", "PWM0, 255 - value / 4"),
    play: [[300, "knob", 20], [800, "knob", 1010]],
    check: (c) => c.both(c.b.knob < 100 && c.led > 0.8, c.b.knob > 900 && c.led < 0.2),
  },
  {
    id: "melody", icon: "🎵", view: [20, 14, 98, 56], doc: "more:sound-tone--notone:音-tone--notone",
    title: { en: "Play a tune", ja: "音を鳴らす" },
    story: { en: "<code>tone(D13, 262, 300)</code> plays 262 Hz, which is a C (do), for 300 ms. (Turn the sound on with 🔊.)", ja: "<code>tone(D13, 262, 300)</code>は、262Hz（ド）の音を0.3秒鳴らします（音が出ないときは🔊を確かめてください）。" },
    todo: { en: "Play C, D, E (do, re, mi): D is 294 and E is 330.", ja: "ド・レ・ミと続けて鳴らそう。レは294、ミは330です。" },
    hint: { en: "Copy the <code>tone</code> and <code>delay</code> lines twice, and change the 262.", ja: "<code>tone</code>と<code>delay</code>の2行を2回コピーして、262を変えます。" },
    sketch: `void setup() {
}

void loop() {
  tone(D13, 262, 300);  // C (do)
  delay(400);

  delay(1000);
}
`,
    answer: (s) => s.replace("  delay(400);\n", "  delay(400);\n  tone(D13, 294, 300);\n  delay(400);\n  tone(D13, 330, 300);\n  delay(400);\n"),
    check: (c) => { const t = c.b.tones, near = (a, b) => Math.abs(a - b) <= 4; return t.some((x, i) => near(x, 262) && near(t[i + 1], 294) && near(t[i + 2], 330)); },
  },
  {
    id: "theremin", icon: "👻", view: [-73, -4, 191, 97], doc: "more:sound-tone--notone:音-tone--notone",
    title: { en: "A spooky instrument", ja: "あやしい楽器" },
    story: { en: "The knob is now the pitch: <code>map</code> turns 0-1023 into 200-1000 Hz. Put two things you know together, and you have an instrument.", ja: "つまみで、音の高さが変わります。<code>map</code>が0〜1023を200〜1000Hzに直しています。知っていることを2つ組み合わせると、楽器になりました。" },
    todo: { en: "Sound only while SW2 is held, so that you can play it.", ja: "SW2を押している間だけ鳴るようにして、演奏しよう。" },
    hint: { en: "<code>if (digitalRead(SW2) == LOW) { tone(...); } else { noTone(D13); }</code>", ja: "<code>if (digitalRead(SW2) == LOW) { tone(...); } else { noTone(D13); }</code>" },
    sketch: `void setup() {
  pinMode(SW2, INPUT_PULLUP);
}

void loop() {
  int value = analogRead(A0);
  int pitch = map(value, 0, 1023, 200, 1000);
  tone(D13, pitch);
  delay(20);
}
`,
    answer: (s) => s.replace("  tone(D13, pitch);", "  if (digitalRead(SW2) == LOW) {\n    tone(D13, pitch);\n  } else {\n    noTone(D13);\n  }"),
    play: [[300, "sw2", true], [900, "sw2", false]],
    check: (c) => c.both(c.b.sw2 && c.b.tone, !c.b.sw2 && !c.b.tone, 200),
  },
  {
    id: "reaction", icon: "⚡", view: [-8, -4, 70, 97], doc: "more:timing-millis--micros:時間計測-millis--micros",
    title: { en: "How fast are you?", ja: "反射神経テスト" },
    story: { en: "A real game. Wait for the green light, then press SW2 as fast as you can (the <kbd>2</kbd> key works too). <code>millis()</code> is the stopwatch.", ja: "これはもう、本物のゲームです。緑が光ったら、すぐにSW2（キーボードの<kbd>2</kbd>でも可）。<code>millis()</code>がストップウォッチです。" },
    todo: { en: "Beat 350 ms. No changes needed, only speed!", ja: "350ミリ秒を切ろう。書き換えは要りません。必要なのは速さだけ！" },
    hint: { en: "Keep your finger on the key, and look only at the light. Lowering <code>random(2000, 5000)</code> doesn't help: you still have to react.", ja: "指はキーの上に置いたまま、光だけを見ます。待ち時間を短くしても、速くはなりません。" },
    sketch: `void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(SW2, INPUT_PULLUP);
  digitalWrite(LED_BUILTIN, HIGH);  // off
}

void loop() {
  Serial.println("Ready...");
  delay(random(2000, 5000));

  if (digitalRead(SW2) == LOW) {
    Serial.println("Too early!");
    delay(1000);
    return;  // back to the start of loop()
  }

  digitalWrite(LED_BUILTIN, LOW);  // go!
  unsigned long start = millis();
  while (digitalRead(SW2) == HIGH) {
    // wait for the button
  }
  unsigned long time = millis() - start;
  digitalWrite(LED_BUILTIN, HIGH);

  Serial.print(time);
  Serial.println(" ms");
  delay(1500);
}
`,
    answer: (s) => s, auto: (c) => { if (c.b.pins.get(PIN.LEDG)?.level === 0) { c.m.w = (c.m.w || 0) + 1; if (c.m.w === 6) c.b.press("sw2", true); } else if (c.b.sw2) { c.b.press("sw2", false); c.m.w = 0; } },
    check: (c) => [...c.text.matchAll(/(\d+) ms\b/g)].some((x) => +x[1] < 350 && +x[1] > 0),
  },
  {
    id: "highscore", icon: "🏆", view: [-8, -4, 70, 97], doc: "more:keeping-data-across-resets-eeprom:リセットしても消えないデータ-eeprom",
    title: { en: "Keep the record", ja: "記録を残す" },
    story: { en: "Variables are forgotten at <b>RESET</b>. <code>EEPROM</code> is a notebook the board keeps with the power off. Here it counts the starts: press RESET a few times.", ja: "変数の中身は、<b>RESET</b>で消えます。<code>EEPROM</code>は、電源を切っても消えないノート。ここでは起動の回数を数えています。RESETを何度か押してみてください。" },
    todo: { en: "Add a second record: count the presses of SW2 at address 4, and have the number still there after RESET.", ja: "記録をもう1つ。SW2を押した回数を4番地に書いて、RESETのあとも残っているようにしよう。" },
    hint: { en: "In <code>setup()</code>, read it as <code>starts</code> is read, with 4 in place of 0. In <code>loop()</code>, after <code>presses++</code>, write it with <code>EEPROM.put(4, presses);</code>", ja: "<code>setup()</code>で、<code>starts</code>と同じように、0の代わりに4から読みます。<code>loop()</code>では、<code>presses++</code>のあとに<code>EEPROM.put(4, presses);</code>で書きます。" },
    sketch: `#include <EEPROM.h>

long starts, presses = 0;

void setup() {
  Serial.begin(115200);
  pinMode(SW2, INPUT_PULLUP);

  EEPROM.get(0, starts);
  if (starts == -1) {  // never written
    starts = 0;
  }
  starts++;
  EEPROM.put(0, starts);

  Serial.print("starts: ");
  Serial.println(starts);
}

void loop() {
  if (digitalRead(SW2) == LOW) {
    presses++;
    Serial.print("presses: ");
    Serial.println(presses);
    delay(300);
  }
}
`,
    answer: (s) => s.replace("  Serial.print(\"starts: ", "  EEPROM.get(4, presses);\n  if (presses == -1) {\n    presses = 0;\n  }\n\n  Serial.print(\"starts: ").replace("presses++;", "presses++;\n    EEPROM.put(4, presses);"),
    play: [[200, "sw2", true], [350, "sw2", false], [700, "reset", 0], [1000, "sw2", true], [1150, "sw2", false]],
    check: (c) => {
      const count = (t) => [...t.matchAll(/presses:\s*(\d+)/g)].map((x) => +x[1]);
      const before = count(c.before), now = count(c.text);
      return c.resets > 0 && before.length > 0 && now.length > 0 && now[0] > before[before.length - 1];
    },
  },
  {
    id: "game", icon: "🎮", view: [-8, -4, 70, 97], game: true, doc: "more:digital-input-and-interrupts:デジタル入力と割り込み",
    title: { en: "A game controller", ja: "ゲームのコントローラー" },
    story: { en: "The sketch says <code>JUMP</code> when SW2 is pressed, and the game on this page listens to it. With a real board connected, you play with the button in your hand.", ja: "SW2を押すと、スケッチが<code>JUMP</code>と送り、このページのゲームがそれを聞いています。本物のボードをつなげば、手元のボタンで遊べます。" },
    todo: { en: "Jump over 5 blocks in a row.", ja: "ブロックを5つ続けて飛び越えよう。" },
    hint: { en: "Press a little before the block reaches you. The sketch needs no change; for a harder game, have <code>delay(200)</code> wait longer.", ja: "ブロックが来る、少し手前で押します。スケッチはこのままで大丈夫。難しくしたければ、<code>delay(200)</code>を長くしてみてください。" },
    sketch: `volatile bool pressed = false;

void onPress() {
  pressed = true;
}

void setup() {
  Serial.begin(115200);
  pinMode(SW2, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(SW2), onPress, FALLING);
}

void loop() {
  if (pressed) {
    Serial.println("JUMP");
    delay(200);
    pressed = false;
  }
}
`,
    answer: (s) => s, auto: (c) => { c.b.press("sw2", c.game.near()); },
    check: (c) => c.game.score >= 5,
  },
];

// The sketch as it has to be on another board: the same changes as docs/more_sketches.md gives
const REAL = {
  A153: { name: "FRDM-MCXA153", swap: [] },
  A156: { name: "FRDM-MCXA156", swap: [["Wire1", "Wire"]] },
  N947: { name: "FRDM-MCXN947", swap: [["A0", "A2"]] },
  N236: { name: "FRDM-MCXN236", swap: [], lacks: NEEDS_SENSOR },
  C444: { name: "FRDM-MCXC444", swap: [["PWM0", "D3"]], lacks: NEEDS_SENSOR },
};
const forBoard = (src, b) => REAL[b].swap.reduce((s, [x, y]) => s.replace(new RegExp(`\\b${x}\\b`, "g"), y), src);
