# 作例集

[入門チュートリアル](../TUTORIAL.ja.md)の次に見る、機能ごとの短いスケッチです。順番に読む必要はありません。使いたいものだけ見てください。どれも、そのまま書き込んで動く完結したスケッチです。

ボードや部品がなくても、多くはブラウザーで試せます: [MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja)

**このうち9つは、[動画](https://youtu.be/opG_TXLK_rw)でも見られます**（3分）。ボードがどう動くかが分かります。

<a href="https://youtu.be/opG_TXLK_rw"><img src="https://img.youtube.com/vi/opG_TXLK_rw/mqdefault.jpg" alt="動画: NXP FRDMボードとArduino IDEで作る9つの作例" width="320"></a>

ブレッドボードが初めての方は、[ボードと部品の選び方、配線の基本](beginner/parts_and_wiring.ja.md)を見てください。

English version → [more_sketches.md](more_sketches.md)

| やりたいこと | 作例 | 要る部品 |
|---|---|---|
| つまみの位置を読む | [`analogRead`](#アナログ入力-analogread) | 10kΩの可変抵抗、ブレッドボード、ジャンパー線 |
| LEDの明るさを変える | [`analogWrite`](#pwm出力-analogwrite) | 上の部品と、LED、1kΩの抵抗 |
| 音を鳴らす | [`tone`](#音-tone--notone) | 発振回路の入っていない圧電ブザー |
| ボタンが押された瞬間を捕まえる | [割り込み](#デジタル入力と割り込み) | なし |
| I2Cのセンサーを読む | [`Wire`](#i2c-wireとオンボードセンサーwire1) | なし（FRDM-MCXN236とFRDM-MCXC444ではセンサーのモジュール） |
| SPIの機器を使う | [`SPI`](#spi) | 使う機器 |
| シリアルの機器を使う | [`Serial1`](#2つ目のシリアルポート-serial1) | 試すだけならジャンパー線1本 |
| ネットワークにつなぐ | [Ethernet](#ethernet) | WIZnet W5500のモジュール（FRDM-MCXN947は無しでも可） |
| 電源を切っても値を残す | [`EEPROM`](#リセットしても消えないデータ-eeprom) | なし |
| 2枚のボードで通信する | [ターゲットモード](#2枚のボードを1本のi2cバスで-ターゲットモード) | 2枚目のボード |
| パソコンから数字を送る | [シリアル入力](#シリアル入力) | なし |
| 文字列を組み立てる | [`String`](#文字列string) | なし |
| 時間を測る | [`millis`](#時間計測-millis--micros) | なし |
| そのほかの関数 | [UNOと同じ関数](#unoと同じに使えるほかの関数) | — |

パソコンにキーボードやUSBドライブとして見せるには、[USBガイド](usb_guide.ja.md)を見てください。タイマーやサーボなどのライブラリは[同梱ライブラリ](bundled_libraries.ja.md)にあります。

> **ピンは3.3Vです。** 5Vの信号をつながないでください。ボードが壊れることがあります。詳しくは[Arduino UNOから来た方へ](coming_from_uno.ja.md#5vではなく33v)を参照してください。

## ボードごとの違い

FRDM-MCXA153では、どのスケッチもそのまま動きます。ほかのボードで手直しが要るのは次の作例です。内容は、それぞれのスケッチの直前に書いてあります。

| 作例 | FRDM-MCXA156 | FRDM-MCXN947 | FRDM-MCXN236 | FRDM-MCXC444 |
|---|---|---|---|---|
| [`analogRead`](#アナログ入力-analogread) | — | `A0`を`A2`に | — | — |
| [`analogWrite`](#pwm出力-analogwrite) | — | `A0`を`A2`に | — | `PWM0`を`D3`に |
| [I2Cのセンサー](#i2c-wireとオンボードセンサーwire1) | `Wire1`を`Wire`に | — | センサーのモジュールが要る | センサーのモジュールが要る |
| [`SPI`](#spi) | R59・R60 | — | — | — |
| [`Serial1`](#2つ目のシリアルポート-serial1) | — | ピンが違う | — | `Serial1`が無い |
| [Ethernet](#ethernet) | R59・R60 | オンボードのEthernet | — | — |

次の2つのボードは、一部のピンを使うのにはんだ付けが要ります。そのピンが要るようになってからで構いません。

| ボード | 改造 | 要る場面 |
|---|---|---|
| FRDM-MCXA156 | R59とR60を2-3側へ付け替える | `SPI`、Ethernet、SPIを使うシールド |
| FRDM-MCXA156 | R75とR76を外す | `A4`と`A5` |
| FRDM-MCXN236 | R25とR67を外す | `A1`と`A2`の`analogRead()`（代わりに`A0`も使えます） |

抵抗の場所は、ボードのピン配置の文書にあります: [FRDM-MCXA153](../PIN_MAPPING_A153.md)、[FRDM-MCXA156](../PIN_MAPPING_A156.md)、[FRDM-MCXN947](../PIN_MAPPING_N947.md)、[FRDM-MCXN236](../PIN_MAPPING_N236.md)、[FRDM-MCXC444](../PIN_MAPPING_C444.md)。

## ピンの場所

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

## アナログ入力: `analogRead`

<img src="../img/motion/analog_read.gif" alt="つまみを回すと、シリアルモニタの数字が変わる" width="640">

**用意するもの**: 10kΩの可変抵抗（ボリューム）。両端を`3V3`と`GND`に、真ん中の端子を`A0`につなぎます（つながないと、`A0`はノイズを読むだけです）。両端はどちら向きでも構いません。逆にすると、つまみを回す向きが逆になるだけです。

<img src="../img/wiring/analog_read_A153.svg" alt="ブレッドボードの可変抵抗を、FRDM-MCXA153の3V3・A0・GNDにつないだ図" width="650">

このページの図はFRDM-MCXA153のものです。ほかのボードのソケットも、ピンの並びは同じです。配線が違うボードには、別の図を付けてあります。

<details>
<summary>FRDM-MCXN947の配線</summary>

<img src="../img/wiring/analog_read_N947.svg" alt="ブレッドボードの可変抵抗を、FRDM-MCXN947の3V3・A2・GNDにつないだ図" width="650">

</details>

`analogRead`は`A0`〜`A3`のピンを読み、0（0V）から1023（3.3V）の値を返します。従来のArduinoボードと同じ範囲です（FRDM-MCXA153の`A4`/`A5`はアナログ値を読めません。ほかのボードでは読めます）。UNOと同じく、`analogRead(0)`も`A0`を読みます。

> **FRDM-MCXN947では**: `A0`と`A1`にはADCが無く、`analogRead()`するとスケッチが止まります。可変抵抗を`A2`につなぎ、下の例の`A0`を`A2`に変えてください。
>
> **FRDM-MCXN236では**: `A3`は青のLEDのピンで、`analogRead(A3)`は`-1`を返します。`A0`は下の例のとおりに使えます。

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

**結果**: つまみを回すと、数字が0から1023の間で変わります。

```
A0 = 512
A0 = 517
```

**次にやってみよう**: 数字だけを出すようにして（`Serial.println(value);`だけを残す）、**Tools → Serial Plotter**を開いてみましょう。つまみで、線が描けます。[ブラウザーでも試せます](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=knob)。

## PWM出力: `analogWrite`

<img src="../img/motion/analog_write.gif" alt="つまみを回すと、LEDの明るさと、PWMの波形のHighの長さが変わる" width="640">

**用意するもの**: [`analogRead`](#アナログ入力-analogread)の可変抵抗と、LEDと1kΩの抵抗。LEDと抵抗を直列にして`PWM0`と`GND`の間につなぎます。

LEDには向きがあります。<b>長い足が＋</b>で、`PWM0`につなぎます。短い足（ケースの縁が平らな側）が−で、抵抗を通して`GND`につなぎます。逆向きだと光らないので、そのときは向きを変えてください。抵抗に向きはありません。

<img src="../img/wiring/analog_write_A153.svg" alt="ブレッドボードのLED・抵抗・可変抵抗をFRDM-MCXA153につないだ図。LEDの長い足はPWM0へ、短い足は抵抗を通してGNDへ" width="750">

<details>
<summary>FRDM-MCXN947の配線</summary>

<img src="../img/wiring/analog_write_N947.svg" alt="同じ回路をFRDM-MCXN947につないだ図。可変抵抗はA2へ" width="750">

</details>

<details>
<summary>FRDM-MCXC444の配線</summary>

<img src="../img/wiring/analog_write_C444.svg" alt="同じ回路をFRDM-MCXC444につないだ図。LEDはD3へ" width="750">

</details>

`analogWrite`は、ピンがHighになっている時間の割合を、0（ずっとLow）から255（ずっとHigh）で決めます。従来のArduinoと同じです。どのデジタルピンでも使えます。`PWM0`〜`PWM5`にはPWMのハードウェアがあり、最も正確です。ほかのピンではタイマーの割り込みでPWMを作ります。LEDの明るさを変えるにはこれで十分です。この例では、可変抵抗でLEDの明るさを変えます。

> **FRDM-MCXN947では**: `analogRead`の例と同じく、`A0`の代わりに`A2`を使ってください。
>
> **FRDM-MCXC444では**: `PWM0`〜`PWM5`がありません。`PWM0`の代わりに`D3`を使ってください。ほかのPWMのピンは[PIN_MAPPING_C444.md](../PIN_MAPPING_C444.md)を参照してください。

```cpp
#include <Arduino.h>

void setup() {
}

void loop() {
  int value = analogRead(A0);
  analogWrite(PWM0, value >> 2);  // 0〜1023 → 0〜255
  delay(200);
}
```

**結果**: つまみを回すと、LEDが暗くなったり明るくなったりします。

PWMの周波数は1kHzです。`analogWriteFrequency()`で変えられます（PWMのハードウェアがあるピンだけ）。

**次にやってみよう**: つまみなしで、LEDに息をさせてみましょう。`for (int i = 0; i < 256; i++) { analogWrite(PWM0, i); delay(5); }`と、その逆向きを続けます。[ブラウザーでも試せます](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=dimmer)。

## 音: `tone` / `noTone`

<img src="../img/motion/tone.gif" alt="ブザーがメロディーを鳴らし、音ごとにD13の波形が変わる" width="640">

**用意するもの**: 発振回路の入っていない圧電ブザー（「圧電サウンダ」「他励式」「パッシブ」とも呼ばれます）。`D13`と`GND`の間につなぎます。向きはありません。<b>＋</b>の印が付いた製品なら、そちらを`D13`につなぎます。

<img src="../img/wiring/tone.svg" alt="ブレッドボードの圧電ブザーの片方の足をD13に、もう一方をGNDにつないだ図" width="560">

> **見た目のよく似た、別の種類が2つあります。** *発振回路入り*（電子ブザー、自励式、アクティブ）は、電源をつなぐと決まった高さの音で鳴るので、`tone()`で音程を変えられません。こちらには＋と−があります。*電磁式*（コイルを使うもの）は、ピンが出せるより大きな電流が流れることがあります。トランジスタを通さずにピンへつながないでください。

`tone()`は、**どの**デジタルピンにも方形波を出せます。同時に鳴らせる音は1つです。

```cpp
#include <Arduino.h>

#define BUZZER_PIN D13

void setup() {
}

void loop() {
  tone(BUZZER_PIN, 440, 200);  // A4（ラ）、200ms
  delay(300);
  noTone(BUZZER_PIN);
  delay(700);
}
```

**結果**: 1秒ごとに短く「ピッ」（440Hz）と鳴ります。メロディーの例は[`examples/Arduino_compatible_API/test_tone`](../examples/Arduino_compatible_API/test_tone)にあります。

**次にやってみよう**: つまみを足して、楽器にしてみましょう。`tone(BUZZER_PIN, 200 + analogRead(A0));`[ブラウザーでも試せます](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=melody)。

## デジタル入力と割り込み

<img src="../img/motion/interrupt.gif" alt="SW2を押すたびにcallback()が動き、青のLEDが点いたり消えたりする" width="640">

ボードには`SW2`と`SW3`の2つのボタンがあります。ピンのプルアップを入れておくと（`INPUT_PULLUP`）、押している間は`LOW`を読みます。この例では、ボタンを何度も調べる代わりに`attachInterrupt`を使い、ボタンを押すたびに青のLEDを切り替えます。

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
    delay(100);  // チャタリング対策
  }
}
```

**結果**: SW2を押すたびに青のLEDが点いたり消えたりし、シリアルモニタに`SW2 pressed`と表示されます。

逆向きに配線したボタン（押すと`HIGH`を読む）には、`INPUT_PULLDOWN`も使えます。

**次にやってみよう**: 押した回数を数えて表示してみましょう。[反射神経のゲーム](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=reaction)も作れます。

## I2C: `Wire`とオンボードセンサー（`Wire1`）

<img src="../img/motion/temperature.gif" alt="センサーに指を当てると、温度が上がる" width="640">

FRDM-MCXA153・FRDM-MCXA156・FRDM-MCXN947には、2つ目のI2Cバス`Wire1`（FRDM-MCXA156では`Wire`）に、P3T1755温度センサーがつながっています。配線しなくてもI2Cを試せます。この例では、ライブラリの無いI2Cの機器と同じように、標準の`Wire`の関数で温度のレジスタを読みます。

> **FRDM-MCXA156では**: センサーは`Wire`にあります。下の例の`Wire1`を`Wire`に変えてください。
>
> **FRDM-MCXN236とFRDM-MCXC444では**: ボードにP3T1755が載っていません。P3T1755のモジュールを`D18`/`D19`につなぎ、下の例の`Wire1`を`Wire`に変えてください。電源は`3V3`から取ります。`VCC`と`GND`を逆につなぐとモジュールが壊れることがあるので、USBケーブルを挿す前に確かめてください。

<details>
<summary>FRDM-MCXN236の配線</summary>

<img src="../img/wiring/i2c_sensor_N236.svg" alt="P3T1755のモジュールをFRDM-MCXN236につないだ図。SCLはD19、SDAはD18、GNDはGND、VCCは3V3へ" width="700">

</details>

<details>
<summary>FRDM-MCXC444の配線</summary>

<img src="../img/wiring/i2c_sensor_C444.svg" alt="P3T1755のモジュールをFRDM-MCXC444につないだ図。SCLはD19、SDAはD18、GNDはGND、VCCは3V3へ" width="700">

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
  Wire1.endTransmission(false);  // リピーテッドスタート、バスは保持したまま

  Wire1.requestFrom(SENSOR_ADDR, (size_t)2);
  uint8_t msb = Wire1.read();
  uint8_t lsb = Wire1.read();

  // 温度のレジスタ: 2バイト、上位バイトが先、値は上位11ビット、1段0.125℃
  int16_t raw = (int16_t)((msb << 8) | lsb) >> 5;
  Serial.println(raw * 0.125f, 4);

  delay(1000);
}
```

**結果**: 1秒ごとに温度（℃）が表示されます。センサーに指を当てると上がります。

```
24.1250
24.2500
```

レジスタを直接読む代わりにライブラリを使う例は、[`examples/Arduino_compatible_API/onboard_temperature_sensor`](../examples/Arduino_compatible_API/onboard_temperature_sensor)にあります。

自分で用意したI2Cの機器には、`D18`（SDA）・`D19`（SCL）の`Wire`を、従来のArduinoと同じように使います。`Wire.begin()`がピンのプルアップを入れるので、短いバスなら抵抗は要りません。長いバスには、3.3Vへの4.7kΩのプルアップも付けてください。バスが止まったときの時間切れは、AVRと同じ`setWireTimeout()`で決められます（[API_COMPATIBILITY.md](../API_COMPATIBILITY.md#wire-i2c--i3c)を参照）。

**次にやってみよう**: 30℃を超えたら赤のLEDを点け、下がったら消してみましょう。[ブラウザーでも試せます](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=temperature)。

## SPI

`SPI`は`D10`（CS）・`D11`（MOSI）・`D12`（MISO）・`D13`（SCK）にあり、標準の`SPISettings`を使うAPIで動きます。

> **FRDM-MCXA156では**: `SPI`が`D10`/`D11`に出るのは、R59・R60を2-3側に付け替えたときだけです（[PIN_MAPPING_A156.md](../PIN_MAPPING_A156.md)を参照）。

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

**結果**: これだけでは何も見えません。このピンにつないだSPIの機器へ、1秒ごとに4バイト送ります。機器なしでデータが返ってくるのを見るには、`D11`と`D12`を線でつなぎ、[`examples/Arduino_compatible_API/test_SPI_loopback_with_a_wire`](../examples/Arduino_compatible_API/test_SPI_loopback_with_a_wire)を試してください。

## 2つ目のシリアルポート: `Serial1`

`Serial1`は`D0`（RX）・`D1`（TX）にある2つ目のシリアルポートです。`Serial`をUSBに使ったまま、シリアルの機器とやり取りできます。機器なしで試すには、`D1`と`D0`を線でつなぎます。

<img src="../img/wiring/serial1_A153.svg" alt="FRDM-MCXA153のD1とD0を線でつないだ図" width="500">

> **FRDM-MCXN947では**: `Serial1`は`D0`/`D1`ではなく、MikroBusヘッダの`MB_TX`と`MB_RX`にあります。下のスケッチはそのまま使い、線は`MB_TX`と`MB_RX`の間につないでください。この2本は`Wire1`も使います。

<details>
<summary>FRDM-MCXN947の配線</summary>

<img src="../img/wiring/serial1_N947.svg" alt="FRDM-MCXN947のMikroBusヘッダのMB_TXとMB_RXを線でつないだ図" width="550">

</details>

> **FRDM-MCXC444では**: `Serial1`がありません。UNO R3と同じく、`Serial`がUSBと`D0`/`D1`の両方に出ています。シリアルの機器は、ほかの2本のピンで[`SoftwareSerial`](bundled_libraries.ja.md#softwareserial-好きな2本のピンでシリアル通信)を使ってつなぎます。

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

**結果**: `D1`と`D0`を線でつなぐと、`Serial1`が送って受け取ったものがシリアルモニタに表示されます。

```
hello from Serial1
```

データ8ビット・パリティなし・ストップ1ビット以外の機器には、AVRと同じく2つ目の引数で形式を指定します: `Serial1.begin(9600, SERIAL_8E1);`

## Ethernet

**用意するもの**: WIZnet W5500のEthernetモジュールと、IDEのライブラリマネージャーで入れる**Ethernet**ライブラリ（2.0.2）。モジュールは次のように配線します（どのボードでも同じピン。INTはつなぎません）。

| W5500モジュール | ボード |
|---|---|
| 3.3V / GND | `3V3` / `GND` |
| MOSI / MISO / SCLK | `D11` / `D12` / `D13` |
| CS | `D10` |
| RST | `D8` |

<img src="../img/W5500-lite_FRDM-MCXA153.png" alt="FRDM-MCXA153に配線したブレッドボード上のW5500 Liteのモジュール" width="500">

モジュールは、DHCPサーバーのあるネットワーク（家庭のルーターにはあります）か、有線のポートに接続を共有しているPC（macOSでは「インターネット共有」）につなぎます。このスケッチは、アドレスを受け取って小さなページを返します。

> **FRDM-MCXA156では**: `SPI`が`D10`/`D11`に出るのは、R59・R60を2-3側に付け替えたときだけです（[PIN_MAPPING_A156.md](../PIN_MAPPING_A156.md)を参照）。
>
> **FRDM-MCXN947では**: ボードにEthernetがあり、RJ45コネクタ（J16）と同梱の`MCXEthernet`ライブラリで使えます。W5500のモジュールは要りません。下のスケッチは少し変えるだけで動きます。`<SPI.h>`と`<Ethernet.h>`の代わりに`<MCXEthernet.h>`を読み込み、`Ethernet.begin()`はMACアドレスなしで呼び、RSTのパルス・`Ethernet.init()`・`delay(5)`を外します。[そのREADME](../hardware/nxp/mcx/libraries/MCXEthernet/README.md)を参照してください。

```cpp
#include <Arduino.h>
#include <SPI.h>
#include <Ethernet.h>

byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };
EthernetServer server(80);

void setup() {
  Serial.begin(115200);

  pinMode(D8, OUTPUT);  // モジュールのRST: リセットしてから始める
  digitalWrite(D8, LOW);
  delay(1);
  digitalWrite(D8, HIGH);
  delay(50);

  Ethernet.init(D10);  // モジュールのCS（D10は既定値でもある）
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

  // ブラウザのリクエストを、終わりを示す空行まで読む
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

  delay(5);  // 閉じる前に返事を送り出す
  client.stop();
}
```

**結果**: シリアルモニタに、次のようにボードのアドレスが表示されます。

```
open http://192.168.1.23
```

同じネットワークのブラウザでそのアドレスを開くと、`A2`の値と、ボードが起動してからの時間が表示されます。1つのネットワークのボードには、それぞれ別のMACアドレスが要ります。2枚目は最後のバイトを変えてください。

ライブラリ自身の例（**File → Examples → Ethernet**）も、そのまま動きます。HTTPS、IPv6、Wi-Fiは使えません（[API_COMPATIBILITY.md](../API_COMPATIBILITY.md#ethernet)を参照）。

## リセットしても消えないデータ: `EEPROM`

<img src="../img/motion/eeprom.gif" alt="RESETを押すたびに、数が1つ増える" width="640">

同梱の`EEPROM`ライブラリは、UNO R3と同じ1KBで、同じように使えます。保存したデータは、リセットしても、電源を切っても、新しいスケッチを書き込んでも残ります。このスケッチは、ボードが起動した回数を数えます。

```cpp
#include <Arduino.h>
#include <EEPROM.h>

void setup() {
  Serial.begin(115200);

  uint32_t starts;
  EEPROM.get(0, starts);
  if (starts == 0xFFFFFFFF)  // 一度も書いていない: どのバイトも0xFFを読む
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

**結果**: RESETボタンを押すたびに、1つずつ増えます。

```
started 1 times
started 2 times
```

どのEEPROMとも同じく、`loop()`のたびに書くのではなく、値が変わったときに書いてください。ライブラリ自身の例`EEPROM_settings`（**File → Examples**のEEPROMの下）は、シリアルモニタで入力した設定を保存します。

FRDM-MCXA153では、EEPROMがフラッシュの16KBを使うので、スケッチに使えるのは112KBです。EEPROMを使わないスケッチが大きくなりすぎたら、**Tools → EEPROM → None**で128KB全部を使えます（そのときEEPROMの中身は消えます）。

**次にやってみよう**: ゲームの最高記録を残してみましょう。[ブラウザーでも試せます](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja&mission=highscore)。

## 2枚のボードを1本のI2Cバスで: ターゲットモード

<img src="../img/motion/two_boards.gif" alt="1枚が数を送ると、もう1枚が1を足して返す" width="640">

**用意するもの**: 2枚目のボード。`D18`同士、`D19`同士、`GND`同士をつなぎます。電源は、それぞれのボードのUSBケーブルから取ります。`3V3`や`5V`同士はつながないでください。

<img src="../img/wiring/i2c_two_boards.svg" alt="2枚のFRDM-MCXA153のD19・D18・GNDをつないだ図" width="800">

`Wire.begin(address)`で、ボードはそのアドレスのI2Cの*ターゲット*になります。AVRと同じです。もう1枚のボード（コントローラ）が、そこへ書き込んだり読み出したりします。ターゲット側のスケッチ:

```cpp
#include <Arduino.h>

volatile int received = 0;

void receiveEvent(int howMany) {  // コントローラがhowManyバイト書いた
  while (Wire.available())
    received = Wire.read();
}

void requestEvent() {  // コントローラが読もうとしている: 返す値を用意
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

コントローラ側は、ふつうの`Wire`のコードです。送るときは`beginTransmission(0x08)` / `write()` / `endTransmission()`、返事を受け取るときは`requestFrom(0x08, 1)` / `read()`を使います。2つのハンドラはI2Cの割り込みから呼ばれるので短くし、表示などは`loop()`で行ってください。2枚でそのまま試せる組は[`examples/Arduino_compatible_API/Wire_target_demo`](../examples/Arduino_compatible_API/Wire_target_demo)と[`Wire_controller_demo`](../examples/Arduino_compatible_API/Wire_controller_demo)にあります。

**次にやってみよう**: 数の代わりに`digitalRead(SW2)`を送り、相手の`loop()`でLEDに渡してみましょう。有線のリモコンになります。

## シリアル入力

`Serial`は、シリアルモニタで入力したものも読めます。シリアルモニタの入力欄に数字を入れてEnterを押すと、`Serial.parseInt()`がそれを取り出します。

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

**結果**: `42`と入れると、`got: 42`と表示されます。

![input_serial](../img/input_serial.png)

1秒ほどあとに`got: 0`がもう1行出ることがあります。これはどのArduinoボードでも同じ`parseInt()`の動きで、シリアルモニタが数字のあとに送る改行が単独で読まれ、0になるためです。シリアルモニタの改行の設定（ボーレートの隣）を**No Line Ending**にすると出なくなります。

## 文字列（String）

`String`は従来のArduinoと同じように使えます。`+`で数値や他の文字列とつないでテキストを組み立て、その結果をそのまま`Serial.print()`/`println()`に渡せます。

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

**結果**:

```
reading #0: 0.00V
reading #1: 0.33V
reading #2: 0.66V
```

`substring()`、`indexOf()`、`replace()`、`toUpperCase()`/`toLowerCase()`、`toInt()`/`toFloat()`など、`String`のいつものAPIもすべて使えます。[`examples/Arduino_compatible_API/test_String`](../examples/Arduino_compatible_API/test_String)を参照してください。

## 時間計測: `millis` / `micros`

`millis()`と`micros()`は、ボードが起動してからのミリ秒とマイクロ秒を数えます。従来のArduinoと同じです。`millis()`は約49日で0に戻ります。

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

**結果**: どちらの数字も増えていき、`micros`は`millis`の1000倍の速さで増えます。

```
millis = 1500  micros = 1500213
millis = 2000  micros = 2000245
```

## UNOと同じに使えるほかの関数

Arduino UNO向けに書かれたスケッチは、次の関数をそのまま使えます。`#include`も要りません。

- **ピンとパルス**: `shiftOut()`、`shiftIn()`、`pulseIn()`
- **計算**: `min()`、`max()`、`abs()`、`constrain()`、`map()`、`sq()`、`radians()`、`degrees()`、`PI`
- **ビットとバイト**: `bitRead()`、`bitWrite()`、`bitSet()`、`bitClear()`、`bit()`、`lowByte()`、`highByte()`、`byte`、`word`、`boolean`
- **乱数**: `random()`、`randomSeed()`
- **数値から文字列**: `itoa()`、`dtostrf()`など、AVRと同じもの

1つだけ違うのは、`int`がUNO R3の16ビットではなく32ビットであることです。全部の一覧は[API_COMPATIBILITY.md](../API_COMPATIBILITY.md)にあります。

## さらに多くの作例

[`examples/Arduino_compatible_API/`](../examples/Arduino_compatible_API)に、ここに載せていないものも含めた、機能ごとの作例があります。[`test_combined_peripherals`](../examples/Arduino_compatible_API/test_combined_peripherals)は、いろいろな機能を同時に使う例です。
