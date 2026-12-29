# 小さな作品集

[English](projects.md)

[MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja)のミッションや[入門チュートリアル](../../TUTORIAL.ja.md)が終わって、「自分で何か作ってみたい」と思った人のための課題です。どれも、いくつかの小さな段階に分けてあります。

| 作品 | 要る部品 | 新しく出てくること |
|---|---|---|
| [1. さいころ](#1-さいころ) | なし | でたらめな数（`random`） |
| [2. 早押し対決](#2-早押し対決) | なし | 押されるまで待つ（`while`） |
| [3. 暗証番号の鍵](#3-暗証番号の鍵) | なし | 数の並び（配列）、自分の命令（関数） |
| [4. キッチンタイマー](#4-キッチンタイマー) | なし（圧電ブザーがあれば音も） | 残り時間を数える |
| [5. 音楽箱](#5-音楽箱) | 圧電ブザー、10kΩの可変抵抗 | 曲をデータにする |

## 進め方

1. **1段階ずつ作って、そのたびに動かします。** 動いてから、次へ進みます。
2. 分からないときは、**ヒント**を開きます。答えの一部が書いてあります。
3. **できあがりの例**は、最後の手段です。書き方は1つではないので、違っていても、動けば正解です。

どれも、ブラウザーの[Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=button)で作れます。コードを全部消してから、書き始めてください（元のコードは、**↺ はじめに戻す**で戻ります）。`if`や`for`の書き方は、[はじめてのコード](first_code.ja.md)にあります。本物のボードで作るときは、Arduino IDEで新しいスケッチを開きます。

## 1. さいころ

SW2を押すと、1から6のどれかが出て、LEDがその回数だけ光ります。

**段階1**: SW2を押すと、シリアルモニタに1から6の数が出る。

<details>
<summary>ヒント</summary>

`random(1, 7)`は、1以上**7未満**の、でたらめな整数です。`if`の中に書きます。

```cpp
  if (digitalRead(SW2) == LOW) {
    int dice = random(1, 7);
    Serial.println(dice);
    delay(500);
  }
```

</details>

**段階2**: 出た数だけ、緑のLEDが点滅する。

<details>
<summary>ヒント</summary>

`for`でくり返す回数に、数字の代わりに`dice`を使います。

```cpp
    for (int i = 0; i < dice; i++) {
```

</details>

**段階3**: RESETのあと、毎回違う目が出る。本物のボードでは、RESETするたびに**同じ順番**で目が出てしまいます。`random`は、決まった計算で「でたらめに見える数」を作っているからです。

<details>
<summary>ヒント</summary>

`random`のすぐ前に`randomSeed(micros());`を足します。`micros()`は、動き始めてからの時間（100万分の1秒単位）です。人がボタンを押す時刻は毎回わずかに違うので、計算の出発点が変わります。

</details>

<details>
<summary>できあがりの例</summary>

```cpp
void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(SW2, INPUT_PULLUP);
  digitalWrite(LED_BUILTIN, HIGH);  // 消す
}

void loop() {
  if (digitalRead(SW2) == LOW) {
    randomSeed(micros());
    int dice = random(1, 7);  // 1から6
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

**もっと**: 6が出たら赤く光らせる。さいころを2つにして、合計を出す。

## 2. 早押し対決

2人で遊びます。緑が光ったら、1人はSW2、もう1人はSW3を押します。先に押したほうの色が光ります。Playgroundでは、キーボードの<kbd>2</kbd>と<kbd>3</kbd>でも遊べます（先に、コードの外を1回クリックします）。

**段階1**: 2〜5秒のでたらめな時間を待ってから、緑が点く。

<details>
<summary>ヒント</summary>

`delay(random(2000, 5000));`で、2秒から5秒の間、待ちます。3つの色は`setup()`で全部消しておきます。

</details>

**段階2**: どちらかが押されるまで待って、緑が消える。

<details>
<summary>ヒント</summary>

`while (条件) { }`は、条件が当たっている間、くり返します。「どちらも押されていない間、ボタンを読み続ける」と書きます。`&&`は「しかも」です。

```cpp
  int left = HIGH;
  int right = HIGH;
  while (left == HIGH && right == HIGH) {
    left = digitalRead(SW2);
    right = digitalRead(SW3);
  }
```

</details>

**段階3**: SW2が先なら赤、SW3が先なら青が光る。同時なら引き分け。

<details>
<summary>ヒント</summary>

`left`と`right`に、最後に読んだ値が残っています。`if (left == LOW && right == LOW)`で引き分け、`else if (left == LOW)`でSW2の勝ち、残りの`else`がSW3の勝ちです。

</details>

<details>
<summary>できあがりの例</summary>

```cpp
void setup() {
  Serial.begin(115200);
  pinMode(LEDR, OUTPUT);
  pinMode(LEDG, OUTPUT);
  pinMode(LEDB, OUTPUT);
  pinMode(SW2, INPUT_PULLUP);
  pinMode(SW3, INPUT_PULLUP);
  digitalWrite(LEDR, HIGH);  // 消す
  digitalWrite(LEDG, HIGH);
  digitalWrite(LEDB, HIGH);
}

void loop() {
  Serial.println("Ready...");
  delay(random(2000, 5000));
  digitalWrite(LEDG, LOW);  // 押せ！

  int left = HIGH;
  int right = HIGH;
  while (left == HIGH && right == HIGH) {  // どちらかが押されるまで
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

**もっと**: 緑が光る前から押していたら、「お手つき」にする。先に5回勝ったほうが優勝。

## 3. 暗証番号の鍵

SW2とSW3を、決めた順番で4回押すと開きます。赤が「閉まっている」、緑が「開いた」です。

**段階1**: 押されたボタンを読んで、`2`か`3`を返す命令`readButton()`を作る。押すたびに、シリアルモニタに数が1つ出る。

<details>
<summary>ヒント</summary>

`int 名前() { ... return 数; }`と書くと、数を返す命令を自分で作れます。`setup()`と`loop()`の外に書きます。`loop()`では、`Serial.println(readButton());`のように使います。

中では、まず押されるまで待ちます。次に、**離されるまで待ちます**。これが無いと、1回押しただけで何回も数えてしまいます。途中の`delay(50)`は、押した瞬間や離した瞬間にボタンの接点が細かく震えるのを、やり過ごすためです。

</details>

**段階2**: 4回押すと、順番が合っているかどうかが表示される。

<details>
<summary>ヒント</summary>

`const int CODE[4] = {2, 3, 3, 2};`で、4つの数を並べて覚えておけます（**配列**といいます）。取り出すときは`CODE[0]`から`CODE[3]`まで。**番号は0から**です。

`bool ok = true;`で始めて、違うボタンが1つでもあれば`ok = false;`にします。`!=`は「違う」です。

途中で「違う」と教えないのがこつです。教えると、1つずつ試すだけで開いてしまいます。

</details>

**段階3**: 合っていれば3秒間、緑が光って、また閉まる。違っていれば、赤が点滅する。

<details>
<summary>できあがりの例</summary>

```cpp
const int CODE[4] = {2, 3, 3, 2};  // 暗証番号: SW2、SW3、SW3、SW2

void setup() {
  Serial.begin(115200);
  pinMode(LEDR, OUTPUT);
  pinMode(LEDG, OUTPUT);
  pinMode(SW2, INPUT_PULLUP);
  pinMode(SW3, INPUT_PULLUP);
  digitalWrite(LEDR, LOW);   // 赤: 閉まっている
  digitalWrite(LEDG, HIGH);
}

// 押されるまで待ち、SW2なら2、SW3なら3を返す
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
    // 離されるまで待つ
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

**もっと**: 6けたにする（`4`を全部変えるのを忘れずに）。3回続けて間違えたら、10秒間は受け付けない。

## 4. キッチンタイマー

SW2を押すたびに10秒増え、SW3で始まります。時間が来ると、赤が点滅して知らせます。圧電ブザーがあれば、`D13`と`GND`の間につなぐと、音も鳴ります（[配線図](../more_sketches.ja.md#音-tone--notone)）。

**段階1**: SW2を押すたびに、シリアルモニタの数が10ずつ増える。

<details>
<summary>ヒント</summary>

数を覚えておく箱`int seconds = 0;`は、`setup()`より前に作ります。押している間に何度も増えないように、`delay(300);`を入れます。

</details>

**段階2**: SW3を押すと、1秒ごとに1ずつ減って、0で止まる。

<details>
<summary>ヒント</summary>

`while (seconds > 0) { ... }`の中で、1秒待って、`seconds--;`で1減らします。

青を一瞬光らせると、動いていることが分かります。そのときは、点けて100、消して900で、合わせて1秒です。

</details>

**段階3**: 0になったら、赤が10回点滅して、音が鳴る。

<details>
<summary>ヒント</summary>

`tone(D13, 1000, 150);`で、1000Hzの音が0.15秒鳴ります。Playgroundでは、ブザーが見えないミッションでも、音は出ます。

</details>

<details>
<summary>できあがりの例</summary>

```cpp
int seconds = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LEDR, OUTPUT);
  pinMode(LEDB, OUTPUT);
  pinMode(SW2, INPUT_PULLUP);
  pinMode(SW3, INPUT_PULLUP);
  digitalWrite(LEDR, HIGH);  // 消す
  digitalWrite(LEDB, HIGH);
}

void loop() {
  if (digitalRead(SW2) == LOW) {  // 10秒増やす
    seconds = seconds + 10;
    Serial.println(seconds);
    delay(300);
  }

  if (digitalRead(SW3) == LOW && seconds > 0) {  // 始める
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

FRDM-MCXC444では、`D13`が緑のLEDにもつながっているので、音と一緒に緑も光ります。

**もっと**: 残り5秒から、青の代わりに赤を光らせる。1回で1分増えるようにして、カップ麺用にする。

## 5. 音楽箱

SW2を押すと、「きらきら星」が流れます。つまみで、速さが変わります。

**使うもの**: 圧電ブザー（`D13`と`GND`の間）と、10kΩの可変抵抗（真ん中の足を`A0`へ）。配線図は、[音](../more_sketches.ja.md#音-tone--notone)と[つまみ](../more_sketches.ja.md#アナログ入力-analogread)にあります。Playgroundでは、[ミッション9](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=theremin)の画面に、両方ともそろっています。

> **FRDM-MCXN947では**、可変抵抗を`A2`につなぎ、スケッチの`A0`も`A2`に変えてください。

**段階1**: SW2を押すと、ド・ド・ソ・ソ・ラ・ラ・ソと鳴る。

<details>
<summary>ヒント</summary>

`tone`と`delay`を7組並べても動きますが、音の高さを配列に入れて`for`で順番に鳴らすと、曲を変えるのが楽になります。

| 音 | ド | レ | ミ | ファ | ソ | ラ | シ |
|---|---|---|---|---|---|---|---|
| Hz | 262 | 294 | 330 | 349 | 392 | 440 | 494 |

</details>

**段階2**: 音の長さも変えて、「ファ・ファ・ミ・ミ・レ・レ・ド」まで続ける。

<details>
<summary>ヒント</summary>

長さの配列`BEATS`を、もう1つ作ります。ふつうの音は1、伸ばす音は2。鳴らす時間は、`1拍の長さ * BEATS[i]`です。

音と音の間に少しだけすき間を空けると、同じ音が続いても、つながって聞こえません。

</details>

**段階3**: つまみで、速さが変わる。

<details>
<summary>ヒント</summary>

`map(analogRead(A0), 0, 1023, 700, 150)`は、0〜1023を700〜150に置きかえます。1拍の長さに使うと、つまみを上げるほど短く、つまり速くなります。`for`の中で読めば、鳴っている途中でも変わります。

</details>

<details>
<summary>できあがりの例</summary>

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
      int beat = map(analogRead(A0), 0, 1023, 700, 150);  // つまみで速さを変える
      int time = beat * BEATS[i];
      tone(D13, NOTES[i], time - 40);  // 音と音の間を少し空ける
      delay(time);
    }
  }
}
```

</details>

**もっと**: 好きな曲に変える。SW3で、別の曲が流れるようにする。

## 作ったものを育てる

- **2つを組み合わせてみる。** 早押しに音を付ける。鍵が開いたら、曲が流れる。
- **電源を切っても残す。** 最高記録や暗証番号は、[`EEPROM`](../more_sketches.ja.md#リセットしても消えないデータ-eeprom)に書いておけます。
- **部品を足す。** 選び方とつなぎ方は、[ボードと部品の選び方、配線の基本](parts_and_wiring.ja.md)に。
- **AIと一緒に作る。** Playgroundの下の「AIに先生になってもらう」の文を渡して、作りたいものを相談してみてください。
