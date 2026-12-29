# はじめてのコード

[English](first_code.md)

コードを一度も書いたことがない人のためのページです。ボードがなくても、ブラウザーの[MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=blink)で、読みながら試せます。

**最初に読むのは、[1](#1-まず動かして1か所だけ変える)と[2](#2-コードの読み方)だけで十分です。** 残りは、ミッションで「これ、どう書くんだろう？」と思ったときに見に来てください。何を書き間違えても、Playgroundもボードも壊れません。安心して、いろいろ変えてみましょう。

| 知りたいこと | 見るところ |
|---|---|
| とにかく始めたい | [1. まず動かして、1か所だけ変える](#1-まず動かして1か所だけ変える) |
| 書いてある文字の意味 | [2. コードの読み方](#2-コードの読み方) |
| 赤い字でエラーが出た | [3. 書くときの5つの決まり](#3-書くときの5つの決まり) |
| 自分で行を足したい | [4. 行を足す](#4-行を足す) |
| 数を覚えさせたい | [5. 変数](#5-変数-数に名前をつける) |
| 「もし〜なら」 | [6. if](#6-if-もしも) |
| 同じことを何回もしたい | [7. for](#7-for-くり返す) |
| 思ったとおりに動かない | [8. 中をのぞく](#8-中をのぞく-serialprintln)、[9. 困ったときは](#9-困ったときは) |

## 1. まず動かして、1か所だけ変える

[Playgroundのミッション1](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=blink)を、別のタブで開いてください。左にコード、右にボードの絵があります（スマートフォンでは、上と下）。

1. **▶ 動かす**を押します。ボードの緑のLEDが、ゆっくり点滅します。
2. コードの中の`500`を、2つとも`100`に書き換えます。
3. もう一度、**▶ 動かす**を押します。点滅が速くなり、ミッション クリアです！

これで、もうコードを書きました。**少し変えて、動かして、見る。** コードを書く人は、みんなこれをくり返しています。

- 書き換えただけでは、動きは変わりません。変えたら、**▶ 動かす**を押します。
- わけが分からなくなったら、**↺ はじめに戻す**で元のコードに戻ります。

## 2. コードの読み方

ボードへの指示を書いたものを、Arduinoでは**スケッチ**と呼びます。いま動かしたスケッチに、説明を付けました。

```cpp
void setup() {                      // 最初に1回だけすること
  pinMode(LED_BUILTIN, OUTPUT);     // LEDを、点けたり消したりできるようにする
}

void loop() {                       // そのあと、ずっとくり返すこと
  digitalWrite(LED_BUILTIN, LOW);   // LEDを点ける
  delay(500);                       // 0.5秒待つ
  digitalWrite(LED_BUILTIN, HIGH);  // LEDを消す
  delay(500);                       // 0.5秒待つ
}
```

**上から下へ、1行ずつ順番に**進みます。`setup()`の`{`から`}`までを1回だけ行い、そのあとは`loop()`の`{`から`}`までを、止めるまで何度もくり返します。点けて、待って、消して、待って、また最初へ。だから点滅します。

<img src="../../img/setup_loop.ja.svg" alt="動かすと、setup()を1回だけ行い、次にloop()の4つの手順を上から下へ進む。最後の手順から最初の手順へ、くり返しの矢印が戻る" width="640">

命令の1行は、こんな形をしています。

> `digitalWrite` `(` `LED_BUILTIN` `,` `LOW` `)` `;`

- **`digitalWrite`** — すること（命令の名前）
- **`( )`の中** — 何に、どうするか。2つ以上あるときは`,`で区切る
- **`;`** — 命令の終わり。文の「。」にあたります

この行は、「`LED_BUILTIN`（ボードのLED）を、`LOW`にする」という意味です。

| 書き方 | 意味 |
|---|---|
| `pinMode(どれ, OUTPUT)` | 光らせる・鳴らすなど、ボードから**出す**ために使う |
| `pinMode(どれ, INPUT_PULLUP)` | ボタンなどを**読む**ために使う |
| `digitalWrite(どれ, LOW)` | `LOW`にする。このボードのLEDは、`LOW`で**点きます** |
| `digitalWrite(どれ, HIGH)` | `HIGH`にする。このボードのLEDは、`HIGH`で**消えます** |
| `delay(500)` | 待つ。1000で1秒なので、500は0.5秒 |
| `// ...` | 人のためのメモ。ボードは読み飛ばします。日本語で書いても大丈夫 |

> `LOW`で点くのは、逆のように見えますね。このボードのLEDのつなぎ方のためです。いまは「`LOW`で点く」と覚えておけば十分です。

## 3. 書くときの5つの決まり

コンピューターは、書いてあるとおりにしか読みません。1文字違うだけで止まりますが、だれでも毎日やる間違いです。Playgroundは、赤い字で行の番号と理由を教えてくれます。

| 決まり | 間違えると、こう出る |
|---|---|
| 命令の終わりに`;`を付ける | `7行目: この行の最後に ; がないようです。` |
| `{`と`}`、`(`と`)`は、必ず組にする | `5行目: { を閉じる } が足りません。` |
| 大文字と小文字を区別する。`digitalWrite`の`W`は大文字 | `6行目: digitalwrite という名前はありません。 digitalWrite のことですか？` |
| **半角**で書く。`；`や`５`や全角の空白は使えない | `7行目: 全角の ； が入っています。半角で入れ直してください。` |
| 画面に出す文字は、`"`と`"`で囲む | `8行目: Hello という名前はありません。` |

- 全角の文字が使えるのは、`//`のあとのメモと、`" "`の中だけです。日本語を入れたあとは、半角に戻し忘れないようにしましょう。
- 行の頭の空白は、読みやすくするためのものです。数が違っていても動きます。

## 4. 行を足す

命令は、好きなだけ並べられます。慣れないうちは、**動いている行をコピーして、少しだけ変える**のがいちばん確実です。足す場所は、`setup()`か`loop()`の`{`と`}`の間です。

次のスケッチは、点滅の4行をコピーして増やし、最後だけ長く休むようにしたものです。心臓のように、ドクン・ドクンと光ります。

**試し方**: Playgroundのコードを全部消してから（Ctrl+A、MacではCommand+Aで全部選べます）、貼り付けて、**▶ 動かす**を押します。

```cpp
void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_BUILTIN, LOW);   // ドクン
  delay(100);
  digitalWrite(LED_BUILTIN, HIGH);
  delay(150);
  digitalWrite(LED_BUILTIN, LOW);   // ドクン
  delay(100);
  digitalWrite(LED_BUILTIN, HIGH);
  delay(700);                       // 長めに休む
}
```

**やってみよう**: `LED_BUILTIN`を全部`LEDR`に変えると、赤い心臓になります。`LEDB`なら青です。

## 5. 変数: 数に名前をつける

**変数**は、数をしまっておける、名前の付いた箱です。

```cpp
int interval = 50;  // intervalという名前の箱を作って、50を入れる

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_BUILTIN, LOW);
  delay(interval);                  // 箱の中の数だけ待つ
  digitalWrite(LED_BUILTIN, HIGH);
  delay(interval);
  interval = interval + 20;         // 中の数を20増やす
}
```

最初は速く、だんだんゆっくりになります。

- **`int`** は、「整数を入れる箱を作る」という意味です。箱を作るときに1回だけ書きます。`25.5`のような小数を入れるなら、`int`の代わりに`float`です。
- **`=`** は、「等しい」ではなく「**右の数を、左の箱に入れる**」です。だから`interval = interval + 20`は、「いまの中身に20を足して、入れ直す」になります。
- **名前**は、英語の文字で自由に付けられます。何の数か分かる名前にすると、あとで読みやすくなります。
- 計算は、`+`（足す）、`-`（引く）、`*`（掛ける）、`/`（割る）です。整数どうしの割り算は、`7 / 2`が`3`になります（余りは切り捨て）。
- 1増やすことはとても多いので、`count = count + 1;`を`count++;`と短く書けます。
- 覚えておきたい数の箱は、いちばん上、`setup()`より前に作ります。`loop()`の中で作った箱は、くり返すたびに新しくなります。

## 6. if: もしも

`( )`の中が当たっているときだけ、`{ }`の中を行います。`else`のあとは、そうでないときにすることです。

```cpp
void setup() {
  pinMode(LEDR, OUTPUT);
  pinMode(SW2, INPUT_PULLUP);
}

void loop() {
  if (digitalRead(SW2) == LOW) {  // もし、SW2が押されていたら
    digitalWrite(LEDR, LOW);      // 赤を点ける
  } else {                        // そうでなければ
    digitalWrite(LEDR, HIGH);     // 赤を消す
  }
}
```

**▶ 動かす**を押してから、ボードの下の**SW2**を押してみてください。押している間だけ、赤く光ります。`digitalRead(SW2)`はボタンを読む命令で、押している間は`LOW`になります。

| 書き方 | 意味 |
|---|---|
| `a == b` | 同じ（`=`を**2つ**） |
| `a != b` | 違う |
| `a > b`、`a < b` | 大きい、小さい |
| `a >= b`、`a <= b` | 以上、以下 |

`=`は「入れる」、`==`は「同じか比べる」です。ここは、慣れた人でも間違えます。

**やってみよう**: [5](#5-変数-数に名前をつける)のスケッチの`interval = interval + 20;`の次に、この3行を足してください。ゆっくりになったら、また速い点滅に戻ります。

```cpp
  if (interval > 300) {
    interval = 50;
  }
```

## 7. for: くり返す

同じことを決まった回数だけするときは、行を並べる代わりに`for`を使います。

```cpp
void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  for (int i = 0; i < 3; i++) {       // 3回くり返す
    digitalWrite(LED_BUILTIN, LOW);
    delay(100);
    digitalWrite(LED_BUILTIN, HIGH);
    delay(100);
  }
  delay(1000);                        // 1秒休む
}
```

チカチカチカ、と3回光って休みます。`for (int i = 0; i < 3; i++)`は、「3回くり返す」という決まり文句だと思って大丈夫です。回数を変えるには、`3`を変えます。

中身を読むと、「箱`i`に0を入れて始め、`i`が3より小さい間、1回ごとに1ずつ増やしながらくり返す」と書いてあります。`{ }`の中では`i`も使えて、0、1、2と変わっていきます。

## 8. 中をのぞく: `Serial.println`

ボードの中で何が起きているかは、外からは見えません。そんなときは、ボードに文字を送ってもらいます。

```cpp
void setup() {
  Serial.begin(115200);         // 文字を送る準備
  pinMode(SW2, INPUT_PULLUP);
}

void loop() {
  int button = digitalRead(SW2);
  Serial.print("button = ");    // " "の中を、そのまま送る
  Serial.println(button);       // 箱の中の数を送って、改行する
  delay(200);
}
```

ボードの下の**シリアルモニタ**に、`button = 1`が並びます。SW2を押している間は、`button = 0`になります。`HIGH`は1、`LOW`は0のことです。

- `" "`で囲むと、書いた文字がそのまま出ます。囲まないと、その名前の箱の**中身**が出ます。
- `print`は続けて書き、`println`は最後に改行します。

思ったとおりに動かないときは、気になる数を`Serial.println`で出してみてください。原因は、たいていそこで見つかります。

## 9. 困ったときは

1. **赤い字の行番号を見る。** その行におかしい所がなければ、**1つ上の行**も見ます。`;`の忘れは、よくそこにあります。
2. **最後に変えた所を疑う。** 一度に変えるのは、1か所だけに。動いたら、次を変えます。
3. **[`Serial.println`](#8-中をのぞく-serialprintln)で、中の数を出してみる。**
4. **↺ はじめに戻す**で、動くところからやり直す。
5. **AIに聞く。** Playgroundの下の「AIに先生になってもらう」の文を渡すと、ヒントから教えてくれます。エラーの文とコードも、一緒に貼り付けてください。

Arduino IDEでは、エラーは英語で出ます。[読み方の表](../troubleshooting.ja.md#スケッチの書き間違いでエラーになる)があります。

意味の分からない行は、**そのままにしておいて大丈夫**です。ミッションは、全部を理解しなくても解けるようにできています。

## 10. ミッションで使うもの

| ミッション | すること | 見るところ |
|---|---|---|
| [1. LEDをピカピカ](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=blink) | 数を変える | [1](#1-まず動かして1か所だけ変える) |
| [2. 色をまぜよう](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=colors) | `HIGH`と`LOW`を変える | [2](#2-コードの読み方) |
| [3. ボードからのメッセージ](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=hello) | `" "`の中を変える | [8](#8-中をのぞく-serialprintln) |
| [4. ボタンでスイッチ](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=button) | 行をコピーして、少し変える | [4](#4-行を足す) |
| [5. 温度計をつくる](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=temperature) | もし30度を超えたら | [6](#6-if-もしも) |
| [6. つまみを読む](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=knob) | `*`を、つまみに合わせてくり返す | [7](#7-for-くり返す) |
| [7. 明るさを変える](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=dimmer) | 計算を変える | [5](#5-変数-数に名前をつける) |
| [8. 音を鳴らす](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=melody) | 行をコピーして、数を変える | [4](#4-行を足す) |
| [9. あやしい楽器](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=theremin) | もしSW2が押されていたら | [6](#6-if-もしも) |
| [10. 反射神経テスト](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=reaction) | 遊ぶだけ | |
| [11. 記録を残す](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=highscore) | 変数と`if`を組み合わせる | [5](#5-変数-数に名前をつける)、[6](#6-if-もしも) |
| [12. ゲームのコントローラー](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=game) | 遊ぶだけ | |

順番どおりでなくても構いません。おもしろそうなものから、どうぞ。

## このつぎは

- **本物のボードで動かす**: [入門チュートリアル](../../TUTORIAL.ja.md)。ここで書いたスケッチは、そのまま本物のボードでも動きます。
- **自分で何か作る**: [小さな作品集](projects.ja.md)。ヒントを見ながら、少しずつ作ります。
- **つまみ、音、センサーを使う**: [作例集](../more_sketches.ja.md)
- **もっと詳しく調べる**: Arduino公式の[言語リファレンス](https://docs.arduino.cc/language-reference/)（英語）に、命令が1つずつ説明されています。
