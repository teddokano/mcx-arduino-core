# mcx-arduino-core 入門チュートリアル

NXPのFRDM-MCXA153・FRDM-MCXA156・FRDM-MCXN947・FRDM-MCXN236・FRDM-MCXC444でArduino APIを使うためのハンズオンガイドです。インストールから、対応している各種ペリフェラルまで一通り扱います。各セクションはそのまま書き込んで動く完結したスケッチです。API対応表は[API_COMPATIBILITY.md](API_COMPATIBILITY.md)、概要は[README.ja.md](README.ja.md)、バージョン間の変更点は[CHANGELOG.md](CHANGELOG.md)を参照してください。

> **注**: 写真と画面は**FRDM-MCXA153**のものです。スケッチは5つのボードのどれでも使えます。ボードによって手直しが要るときは、スケッチの直前に注意書きがあります。Arduino UNOを使ったことのある方は、**5Vの部品をつなぐ前に**、[Arduino UNOから来た方へ](docs/coming_from_uno.ja.md)も読んでください。

English version → [TUTORIAL.md](TUTORIAL.md)

## 目次

- [1. インストール](#1-インストール)
  - [1.1. 用意するもの](#11-用意するもの)
  - [1.2. Arduino IDEの入手](#12-arduino-ideの入手)
  - [1.3. Linuxでは: ボードに書き込めるようにする](#13-linuxでは-ボードに書き込めるようにする)
  - [1.4. どちらのUSBコネクタを使うか](#14-どちらのusbコネクタを使うか)
  - [1.5. ボードパッケージのインストール](#15-ボードパッケージのインストール)
  - [1.6. Arduino IDEツールバーの基本](#16-arduino-ideツールバーの基本)
  - [1.7. ボードが動くか確かめる](#17-ボードが動くか確かめる)
- [2. 動作確認](#2-動作確認)
  - [2.1. 最初のスケッチ: オンボードLEDを点滅させる](#21-最初のスケッチ-オンボードledを点滅させる)
  - [2.2. シリアル出力](#22-シリアル出力)
  - [2.3. シリアル入力](#23-シリアル入力)
  - [2.4. 文字列（String）](#24-文字列string)
  - [2.5. デジタル入力と割り込み](#25-デジタル入力と割り込み)
  - [2.6. アナログ入力: `analogRead`](#26-アナログ入力-analogread)
  - [2.7. PWM出力: `analogWrite`](#27-pwm出力-analogwrite)
  - [2.8. 時間計測: `millis` / `micros`](#28-時間計測-millis--micros)
  - [2.9. 音: `tone` / `noTone`](#29-音-tone--notone)
  - [2.10. I2C: `Wire`とオンボードセンサー（`Wire1`）](#210-i2c-wireとオンボードセンサーwire1)
  - [2.11. SPI](#211-spi)
  - [2.12. 2つ目のシリアルポート: `Serial1`](#212-2つ目のシリアルポート-serial1)
  - [2.13. UNOと同じに使えるほかの関数](#213-unoと同じに使えるほかの関数)
  - [2.14. リセットしても消えないデータ: `EEPROM`](#214-リセットしても消えないデータ-eeprom)
  - [2.15. 2枚のボードを1本のI2Cバスで: ターゲットモード](#215-2枚のボードを1本のi2cバスで-ターゲットモード)
  - [2.16. Ethernet](#216-ethernet)
  - [2.17. MCU自身のUSBのシリアルポート: `SerialUSB`](#217-mcu自身のusbのシリアルポート-serialusb)
  - [2.18. USBのキーボードやマウスにする](#218-usbのキーボードやマウスにする)
  - [2.19. USBのMIDI機器にする](#219-usbのmidi機器にする)
  - [2.20. スケッチのファイルをUSBドライブで渡す](#220-スケッチのファイルをusbドライブで渡す)
- [3. トラブルシューティング](#3-トラブルシューティング)
  - [3.1. Tools → Portに何も表示されない](#31-tools--portに何も表示されない)
  - [3.2. アップロードに失敗する](#32-アップロードに失敗する)
  - [3.3. シリアルモニタの表示がおかしい](#33-シリアルモニタの表示がおかしい)
  - [3.4. 赤LEDがSOSで点滅する](#34-赤ledがsosで点滅する)
  - [3.5. ポートにボード名が出ない](#35-ポートにボード名が出ない)
  - [3.6. 前はビルドできたスケッチがZephyrのエラーで失敗する](#36-前はビルドできたスケッチがzephyrのエラーで失敗する)
  - [3.7. 前の版向けのスケッチで`RED`などが見つからない](#37-前の版向けのスケッチでredなどが見つからない)
  - [3.8. Windowsで更新が「Access is denied」で失敗する](#38-windowsで更新がaccess-is-deniedで失敗する)
  - [3.9. I2Cのセンサーやディスプレイが見つからない](#39-i2cのセンサーやディスプレイが見つからない)
  - [3.10. `analogRead()`でスケッチが止まる](#310-analogreadでスケッチが止まる)
  - [3.11. LEDの点き方が逆になる](#311-ledの点き方が逆になる)
  - [3.12. MCU自身のUSBのポートやドライブが出ない](#312-mcu自身のusbのポートやドライブが出ない)
  - [3.13. 質問する](#313-質問する)
- [次に見るべきもの](#次に見るべきもの)

## 1. インストール

### 1.1. 用意するもの

- **macOS、Windows、またはLinux**のコンピュータ
- [下の表](#お使いのボード)のボードのどれか1枚
- Arduino IDE 2.x。コンパイラやボードにスケッチを書き込む道具など、ほかに要るものはボードパッケージがまとめてインストールします
- USB-Cの**データ通信対応**ケーブル（充電専用ケーブルは不可）。安価なUSB-Cケーブルには電源線しかなくデータ線が入っていないものが多く、**Tools → Port**にボードが表示されない場合、まずこれを疑って別のケーブルに交換してみてください

第2章のほとんどは、ほかに何も要りません。ボードにLED・ボタン・温度センサーが載っているためです。いくつかの節では、次の部品を使います。

| 部品 | 使う節 |
|---|---|
| ブレッドボードとジャンパー線 | 2.6、2.7、2.9、2.12、2.15、2.16 |
| 10kΩの可変抵抗（ボリューム） | [2.6](#26-アナログ入力-analogread)、[2.7](#27-pwm出力-analogwrite) |
| LEDと1kΩの抵抗 | [2.7](#27-pwm出力-analogwrite) |
| 圧電ブザー（発振回路の入っていないもの） | [2.9](#29-音-tone--notone) |
| 2枚目のボード | [2.15](#215-2枚のボードを1本のi2cバスで-ターゲットモード) |
| WIZnet W5500のEthernetモジュール | [2.16](#216-ethernet) |

#### お使いのボード

| ボード | MCU-Link USBのコネクタ（[1.4](#14-どちらのusbコネクタを使うか)） | MCU USBのコネクタ（[2.17](#217-mcu自身のusbのシリアルポート-serialusb)から使う） | ほかに入れるもの | ピン配置 |
|---|---|---|---|---|
| [FRDM-MCXA153](https://www.nxp.com/design/design-center/development-boards-and-designs/FRDM-MCXA153) | J15 | J8 | — | [PIN_MAPPING_A153.md](PIN_MAPPING_A153.md) |
| FRDM-MCXA156 | J21 | J23 | — | [PIN_MAPPING_A156.md](PIN_MAPPING_A156.md) |
| FRDM-MCXN947 | J17（表示は「MCU-LINK」） | J11 | — | [PIN_MAPPING_N947.md](PIN_MAPPING_N947.md) |
| FRDM-MCXN236 | J10 | J11 | — | [PIN_MAPPING_N236.md](PIN_MAPPING_N236.md) |
| FRDM-MCXC444 | J13 | J12 | [NXP LinkServer](README.ja.md#linkserverのインストール) | [PIN_MAPPING_C444.md](PIN_MAPPING_C444.md) |

次の2つのボードは、一部のピンを使うのにはんだ付けが要ります。しなくても始められるので、そのピンが要るようになってからで構いません。

| ボード | 改造 | 要る場面 |
|---|---|---|
| FRDM-MCXA156 | R59とR60を2-3側へ付け替える | `SPI`: [2.11](#211-spi)、[2.16](#216-ethernet)、SPIを使うシールド |
| FRDM-MCXA156 | R75とR76を外す | `A4`と`A5`（このチュートリアルでは使いません） |
| FRDM-MCXN236 | R25とR67を外す | `A1`と`A2`の`analogRead()`: [2.20](#220-スケッチのファイルをusbドライブで渡す)（代わりに`A0`も使えます） |

抵抗の場所は、ボードのピン配置の文書にあります。

### 1.2. Arduino IDEの入手

**[arduino.cc/en/software](https://www.arduino.cc/en/software)**からお使いのOS用インストーラをダウンロードしてインストールしてください。**2.x系**の最新版であれば問題ありません（本ガイドは旧版の1.8.x系IDEには対応していません）。

### 1.3. Linuxでは: ボードに書き込めるようにする

macOSとWindowsでは、ここですることはありません。[1.4](#14-どちらのusbコネクタを使うか)へ進んでください。

Linuxでは、スケッチを書き込むために、IDEがボードのオンボードのデバッグプローブ（MCU-Link）を開けるようにする必要があります。次の2つのコマンドを一度だけ実行し、ボードを挿し直してください。

```bash
curl -fsSL https://probe.rs/files/69-probe-rs.rules | sudo tee /etc/udev/rules.d/69-probe-rs.rules > /dev/null
```

```bash
sudo udevadm control --reload && sudo udevadm trigger
```

### 1.4. どちらのUSBコネクタを使うか

このボードには**2つ**のUSB-Cコネクタがあり、間違った方に挿すとIDEに何も表示されません。使うのは**MCU-Link**のほうで、**"MCU-Link USB"**（または「MCU-LINK」）とシルク印刷されています。番号は[1.1の表](#お使いのボード)にあり、FRDM-MCXA153では**J15**です。このポートがオンボードのデバッグプローブで、スケッチの書き込み・ボードへの給電・`Serial`（USB経由のシリアルポート）の出力先すべてを兼ねています。

USBコネクタを上にしてボードを置くと、5つのボードのどれでも、**右側**がMCU-Linkです。

<img src="img/wiring/usb_connectors.svg" alt="MCU-Linkのコネクタにケーブルを挿した5つのボード。FRDM-MCXA153はJ15、FRDM-MCXA156はJ21、FRDM-MCXN947はJ17、FRDM-MCXN236はJ10、FRDM-MCXC444はJ13" width="1000">

実物はこう見えます（写真はFRDM-MCXA153）。

![tutorial_usb](img/tutorial_usb.png)

もう一方の**"MCU USB"**（FRDM-MCXA153では**J8**）というコネクタは、MCU自体のUSBペリフェラルに直結されています。ここからは書き込めません。使うのは[2.17](#217-mcu自身のusbのシリアルポート-serialusb)から[2.20](#220-スケッチのファイルをusbドライブで渡す)だけなので、それまでは何も挿さないでください。

### 1.5. ボードパッケージのインストール

1. Arduino IDEを開き、**Preferences**を開く。macOSでは**Arduino IDE → Preferences**、Windows・Linuxでは**File → Preferences**

   ![tutorial_preference](img/tutorial_preference.png)

2. **Additional boards manager URLs**に以下を追加:
   ```
   https://raw.githubusercontent.com/teddokano/mcx-arduino-core/main/package_nxp_mcx_index.json
   ```
   ![tutorial_preference_dialog](img/tutorial_preference_dialog.png)
3. **Tools → Board → Boards Manager**で`NXP MCX`を検索し**Install**
   — このとき初回はARM GCCツールチェーン（数百MB）も一緒にダウンロードされ、
   回線速度によっては数分かかります。Boards Managerウィンドウ下部の
   プログレスバーが進んでいれば、フリーズしているわけではなく
   ダウンロード中なので待ってください

   ![tutorial_open_board_manager](img/tutorial_open_board_manager.png)

   ![install](img/install.png)
4. **Tools → Board**で、お使いのボード（名前が**(mcx-arduino-core)**で終わるもの）を選択。ここでは**FRDM-MCXA153 (mcx-arduino-core)**

   ![tutorial_selecting_board](img/tutorial_selecting_board.png)

5. ボードを**MCU-Link USB**のコネクタ（ここではJ15）に接続し、**Tools → Port**でポートを選択。下図はmacOSでの例（`/dev/cu.usbmodem...`）。Windowsでは`COM3`のようなCOMポート、Linuxでは`/dev/ttyACM0`のような名前で表示されるので、それを選択

   ![tutorial_selecting_port](img/tutorial_selecting_port.png)

このインストール〜ビルド〜書き込みの流れは、**macOS、Windows 11、Linux**で確かめてあります。詳細は[README.ja.md](README.ja.md#インストール)を参照してください。

### 1.6. Arduino IDEツールバーの基本

スケッチウィンドウ上部のツールバーには、頻繁に使うアイコンがいくつかあります:

| アイコン | 機能 |
|---|---|
| ✔（チェックマーク） | **Verify（検証）** — 書き込みせずにコンパイルのみ行う。エラーを素早く確認するのに便利 |
| →（右向き矢印） | **Upload（アップロード）** — コンパイル**して**ボードへ書き込む（MCU-Link USBコネクタ越し） |
| 🔍（虫眼鏡アイコン、右上） | **Serial Monitor（シリアルモニタ）** — スケッチが`Serial.print`/`println`で送った内容を表示するパネルを開く |

![buttons](img/buttons.png)

コンパイルエラーやアップロードのログは、ウィンドウ下部の黒い出力ペインに表示されます — アップロードに失敗したら、まずここを確認してください。

このチュートリアルのスケッチの多くは、シリアルモニタに表示します。シリアルモニタのボーレート（パネル右下）を、スケッチの`Serial.begin()`の値（このチュートリアルではすべて115200）に合わせてください。合っていないと、文字化けするか、何も表示されません。

うまくいかないときは、[3. トラブルシューティング](#3-トラブルシューティング)を見てください。

### 1.7. ボードが動くか確かめる

ボードパッケージには、何もつながずにボードを試すスケッチが付いています。

1. シールドや配線が付いていれば外す
2. **ファイル → スケッチ例 → mcxBoardCheck → BoardCheck**を開き、**Upload**をクリック
3. シリアルモニタを115200で開き、ボードのRESETボタンを押す

```
==== BoardCheck ====
Board:   FRDM-MCXA153
Core:    mcx-arduino-core 1.1.0
Clock:   96 MHz
Built:   Dec 24 2026 14:11:23
Timing:  OK: delay(100) took 100002 us
Sensor:  P3T1755 OK: 26.2 degrees C
Analog:  A0 reads 153 (anything from 0 to 1023: nothing is connected)
Button:  SW2 OK: not pressed
Button:  SW3 OK: not pressed
====================
```

LEDが赤・緑・青の順に光り、SW2かSW3を押すと1行表示されます。ここまで動けば、ボード・ケーブル・ボードパッケージ・書き込みのどれにも問題はありません。あとで何かがうまくいかなくなったら、もう一度流してみてください。これが動くなら、原因はスケッチか配線にあります。

## 2. 動作確認

この章で使うピンを、ボードごとに1枚の図にまとめてあります。FRDM-MCXA153はこちらです。

![pins-FRDM-MCXA153](img/pins-FRDM-MCXA153-ard.png)

<details>
<summary>FRDM-MCXA156</summary>

![pins-FRDM-MCXA156](img/pins-FRDM-MCXA156-ard.png)

</details>
<details>
<summary>FRDM-MCXN947</summary>

![pins-FRDM-MCXN947](img/pins-FRDM-MCXN947.png)

</details>
<details>
<summary>FRDM-MCXN236</summary>

![pins-FRDM-MCXN236](img/pins-FRDM-MCXN236.png)

</details>
<details>
<summary>FRDM-MCXC444</summary>

![pins-FRDM-MCXC444](img/pins-FRDM-MCXC444-ard.png)

</details>

> **ピンは3.3Vです。** 5Vの信号をつながないでください。ボードが壊れることがあります。詳しくは[Arduino UNOから来た方へ](docs/coming_from_uno.ja.md#5vではなく33v)を参照してください。

FRDM-MCXA153では、どのスケッチもそのまま動きます。ほかのボードで手直しが要るのは次の節で、内容は節の注意書きにあります。表にない節は、そのまま動きます。

| 節 | FRDM-MCXA156 | FRDM-MCXN947 | FRDM-MCXN236 | FRDM-MCXC444 |
|---|---|---|---|---|
| [2.6](#26-アナログ入力-analogread) アナログ入力 | — | `A0`を`A2`に | — | — |
| [2.7](#27-pwm出力-analogwrite) PWM出力 | — | `A0`を`A2`に | — | `PWM0`を`D3`に |
| [2.10](#210-i2c-wireとオンボードセンサーwire1) I2Cのセンサー | `Wire1`を`Wire`に | — | センサーのモジュールが要る | センサーのモジュールが要る |
| [2.11](#211-spi) SPI | R59・R60 | — | — | — |
| [2.12](#212-2つ目のシリアルポート-serial1) `Serial1` | — | ピンが違う | — | `Serial1`が無い |
| [2.16](#216-ethernet) Ethernet | R59・R60 | オンボードのEthernet | — | — |
| [2.20](#220-スケッチのファイルをusbドライブで渡す) USBドライブ | — | — | R25・R67、または`A0`で | — |

2.20は、この4つのボードではそのまま動き、FRDM-MCXA153ではSDカードのモジュールが要ります。

### 2.1. 最初のスケッチ: オンボードLEDを点滅させる

ボードにはRGBのLEDが1つあり、3色はそれぞれ`LEDR`・`LEDG`・`LEDB`です（RGBのLEDを持つArduinoの公式ボードと同じ名前）。**アクティブLow**で配線されているので、`LOW`で点灯、`HIGH`で消灯します。`LED_BUILTIN`は緑の`LEDG`です。

```cpp
#include <Arduino.h>

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_BUILTIN, LOW);   // 点灯
  delay(500);
  digitalWrite(LED_BUILTIN, HIGH);  // 消灯
  delay(500);
}
```

**結果**: **Upload**をクリックすると、緑のLEDが1秒に1回点滅します。

### 2.2. シリアル出力

`Serial`は、MCU-LinkのUSBコネクタから出ているシリアルポートです。

```cpp
#include <Arduino.h>

void setup() {
  Serial.begin(115200);
  Serial.println("Hello, world!");
}

void loop() {
}
```

**結果**: シリアルモニタ（115200 baud）を開くと、次のように表示されます。

```
Hello, world!
```

このスケッチは、起動した直後に1回だけ表示します。シリアルモニタを後から開くと見逃すことがあるので、そのときはボードの**RESET**ボタン（SW1）を押して、スケッチを最初からやり直してください。

### 2.3. シリアル入力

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

![input_serial](img/input_serial.png)

1秒ほどあとに`got: 0`がもう1行出ることがあります。これはどのArduinoボードでも同じ`parseInt()`の動きで、シリアルモニタが数字のあとに送る改行が単独で読まれ、0になるためです。シリアルモニタの改行の設定（ボーレートの隣）を**No Line Ending**にすると出なくなります。

### 2.4. 文字列（String）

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

`substring()`、`indexOf()`、`replace()`、`toUpperCase()`/`toLowerCase()`、`toInt()`/`toFloat()`など、`String`のいつものAPIもすべて使えます。[`examples/Arduino_compatible_API/test_String`](examples/Arduino_compatible_API/test_String)を参照してください。

### 2.5. デジタル入力と割り込み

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

### 2.6. アナログ入力: `analogRead`

**用意するもの**: 10kΩの可変抵抗（ボリューム）。両端を`3V3`と`GND`に、真ん中の端子を`A0`につなぎます（つながないと、`A0`はノイズを読むだけです）。両端はどちら向きでも構いません。逆にすると、つまみを回す向きが逆になるだけです。

<img src="img/wiring/analog_read_A153.svg" alt="ブレッドボードの可変抵抗を、FRDM-MCXA153の3V3・A0・GNDにつないだ図" width="650">

この章の図はFRDM-MCXA153のものです。ほかのボードのソケットも、ピンの並びは同じです。配線が違うボードには、別の図を付けてあります。

<details>
<summary>FRDM-MCXN947の配線</summary>

<img src="img/wiring/analog_read_N947.svg" alt="ブレッドボードの可変抵抗を、FRDM-MCXN947の3V3・A2・GNDにつないだ図" width="650">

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

### 2.7. PWM出力: `analogWrite`

**用意するもの**: 2.6の可変抵抗と、LEDと1kΩの抵抗。LEDと抵抗を直列にして`PWM0`と`GND`の間につなぎます。

LEDには向きがあります。**長い足が＋**で、`PWM0`につなぎます。短い足（ケースの縁が平らな側）が−で、抵抗を通して`GND`につなぎます。逆向きだと光らないので、そのときは向きを変えてください。抵抗に向きはありません。

<img src="img/wiring/analog_write_A153.svg" alt="ブレッドボードのLED・抵抗・可変抵抗をFRDM-MCXA153につないだ図。LEDの長い足はPWM0へ、短い足は抵抗を通してGNDへ" width="750">

<details>
<summary>FRDM-MCXN947の配線</summary>

<img src="img/wiring/analog_write_N947.svg" alt="同じ回路をFRDM-MCXN947につないだ図。可変抵抗はA2へ" width="750">

</details>

<details>
<summary>FRDM-MCXC444の配線</summary>

<img src="img/wiring/analog_write_C444.svg" alt="同じ回路をFRDM-MCXC444につないだ図。LEDはD3へ" width="750">

</details>

`analogWrite`は、ピンがHighになっている時間の割合を、0（ずっとLow）から255（ずっとHigh）で決めます。従来のArduinoと同じです。どのデジタルピンでも使えます。`PWM0`〜`PWM5`にはPWMのハードウェアがあり、最も正確です。ほかのピンではタイマーの割り込みでPWMを作ります。LEDの明るさを変えるにはこれで十分です。この例では、可変抵抗でLEDの明るさを変えます。

> **FRDM-MCXN947では**: 2.6と同じく、`A0`の代わりに`A2`を使ってください。
>
> **FRDM-MCXC444では**: `PWM0`〜`PWM5`がありません。`PWM0`の代わりに`D3`を使ってください。ほかのPWMのピンは[PIN_MAPPING_C444.md](PIN_MAPPING_C444.md)を参照してください。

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

### 2.8. 時間計測: `millis` / `micros`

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

### 2.9. 音: `tone` / `noTone`

**用意するもの**: 発振回路の入っていない圧電ブザー（「圧電サウンダ」「他励式」「パッシブ」とも呼ばれます）。`D13`と`GND`の間につなぎます。向きはありません。**＋**の印が付いた製品なら、そちらを`D13`につなぎます。

<img src="img/wiring/tone.svg" alt="ブレッドボードの圧電ブザーの片方の足をD13に、もう一方をGNDにつないだ図" width="560">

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

**結果**: 1秒ごとに短く「ピッ」（440Hz）と鳴ります。メロディーの例は[`examples/Arduino_compatible_API/test_tone`](examples/Arduino_compatible_API/test_tone)にあります。

### 2.10. I2C: `Wire`とオンボードセンサー（`Wire1`）

FRDM-MCXA153・FRDM-MCXA156・FRDM-MCXN947には、2つ目のI2Cバス`Wire1`（FRDM-MCXA156では`Wire`）に、P3T1755温度センサーがつながっています。配線しなくてもI2Cを試せます。この例では、ライブラリの無いI2Cの機器と同じように、標準の`Wire`の関数で温度のレジスタを読みます。

> **FRDM-MCXA156では**: センサーは`Wire`にあります。下の例の`Wire1`を`Wire`に変えてください。
>
> **FRDM-MCXN236とFRDM-MCXC444では**: ボードにP3T1755が載っていません。P3T1755のモジュールを`D18`/`D19`につなぎ、下の例の`Wire1`を`Wire`に変えてください。電源は`3V3`から取ります。`VCC`と`GND`を逆につなぐとモジュールが壊れることがあるので、USBケーブルを挿す前に確かめてください。

<details>
<summary>FRDM-MCXN236の配線</summary>

<img src="img/wiring/i2c_sensor_N236.svg" alt="P3T1755のモジュールをFRDM-MCXN236につないだ図。SCLはD19、SDAはD18、GNDはGND、VCCは3V3へ" width="700">

</details>

<details>
<summary>FRDM-MCXC444の配線</summary>

<img src="img/wiring/i2c_sensor_C444.svg" alt="P3T1755のモジュールをFRDM-MCXC444につないだ図。SCLはD19、SDAはD18、GNDはGND、VCCは3V3へ" width="700">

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

レジスタを直接読む代わりにライブラリを使う例は、[`examples/Arduino_compatible_API/onboard_temperature_sensor`](examples/Arduino_compatible_API/onboard_temperature_sensor)にあります。

自分で用意したI2Cの機器には、`D18`（SDA）・`D19`（SCL）の`Wire`を、従来のArduinoと同じように使います。`Wire.begin()`がピンのプルアップを入れるので、短いバスなら抵抗は要りません。長いバスには、3.3Vへの4.7kΩのプルアップも付けてください。バスが止まったときの時間切れは、AVRと同じ`setWireTimeout()`で決められます（[API_COMPATIBILITY.md](API_COMPATIBILITY.md#wire-i2c--i3c)を参照）。

### 2.11. SPI

`SPI`は`D10`（CS）・`D11`（MOSI）・`D12`（MISO）・`D13`（SCK）にあり、標準の`SPISettings`を使うAPIで動きます。

> **FRDM-MCXA156では**: `SPI`が`D10`/`D11`に出るのは、R59・R60を2-3側に付け替えたときだけです（[PIN_MAPPING_A156.md](PIN_MAPPING_A156.md)を参照）。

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

**結果**: これだけでは何も見えません。このピンにつないだSPIの機器へ、1秒ごとに4バイト送ります。機器なしでデータが返ってくるのを見るには、`D11`と`D12`を線でつなぎ、[`examples/Arduino_compatible_API/test_SPI_loopback_with_a_wire`](examples/Arduino_compatible_API/test_SPI_loopback_with_a_wire)を試してください。

### 2.12. 2つ目のシリアルポート: `Serial1`

`Serial1`は`D0`（RX）・`D1`（TX）にある2つ目のシリアルポートです。`Serial`をUSBに使ったまま、シリアルの機器とやり取りできます。機器なしで試すには、`D1`と`D0`を線でつなぎます。

<img src="img/wiring/serial1_A153.svg" alt="FRDM-MCXA153のD1とD0を線でつないだ図" width="500">

> **FRDM-MCXN947では**: `Serial1`は`D0`/`D1`ではなく、MikroBusヘッダの`MB_TX`と`MB_RX`にあります。下のスケッチはそのまま使い、線は`MB_TX`と`MB_RX`の間につないでください。この2本は`Wire1`も使います。

<details>
<summary>FRDM-MCXN947の配線</summary>

<img src="img/wiring/serial1_N947.svg" alt="FRDM-MCXN947のMikroBusヘッダのMB_TXとMB_RXを線でつないだ図" width="550">

</details>

> **FRDM-MCXC444では**: `Serial1`がありません。UNO R3と同じく、`Serial`がUSBと`D0`/`D1`の両方に出ています。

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

### 2.13. UNOと同じに使えるほかの関数

Arduino UNO向けに書かれたスケッチは、次の関数をそのまま使えます。`#include`も要りません。

- **ピンとパルス**: `shiftOut()`、`shiftIn()`、`pulseIn()`
- **計算**: `min()`、`max()`、`abs()`、`constrain()`、`map()`、`sq()`、`radians()`、`degrees()`、`PI`
- **ビットとバイト**: `bitRead()`、`bitWrite()`、`bitSet()`、`bitClear()`、`bit()`、`lowByte()`、`highByte()`、`byte`、`word`、`boolean`
- **乱数**: `random()`、`randomSeed()`
- **数値から文字列**: `itoa()`、`dtostrf()`など、AVRと同じもの

1つだけ違うのは、`int`がUNO R3の16ビットではなく32ビットであることです。全部の一覧は[API_COMPATIBILITY.md](API_COMPATIBILITY.md)にあります。

### 2.14. リセットしても消えないデータ: `EEPROM`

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

### 2.15. 2枚のボードを1本のI2Cバスで: ターゲットモード

**用意するもの**: 2枚目のボード。`D18`同士、`D19`同士、`GND`同士をつなぎます。電源は、それぞれのボードのUSBケーブルから取ります。`3V3`や`5V`同士はつながないでください。

<img src="img/wiring/i2c_two_boards.svg" alt="2枚のFRDM-MCXA153のD19・D18・GNDをつないだ図" width="800">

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

コントローラ側は、ふつうの`Wire`のコードです。送るときは`beginTransmission(0x08)` / `write()` / `endTransmission()`、返事を受け取るときは`requestFrom(0x08, 1)` / `read()`を使います。2つのハンドラはI2Cの割り込みから呼ばれるので短くし、表示などは`loop()`で行ってください。2枚でそのまま試せる組は[`examples/Arduino_compatible_API/Wire_target_demo`](examples/Arduino_compatible_API/Wire_target_demo)と[`Wire_controller_demo`](examples/Arduino_compatible_API/Wire_controller_demo)にあります。

### 2.16. Ethernet

**用意するもの**: WIZnet W5500のEthernetモジュールと、IDEのライブラリマネージャーで入れる**Ethernet**ライブラリ（2.0.2）。モジュールは次のように配線します（どのボードでも同じピン。INTはつなぎません）。

| W5500モジュール | ボード |
|---|---|
| 3.3V / GND | `3V3` / `GND` |
| MOSI / MISO / SCLK | `D11` / `D12` / `D13` |
| CS | `D10` |
| RST | `D8` |

<img src="img/W5500-lite_FRDM-MCXA153.png" alt="FRDM-MCXA153に配線したブレッドボード上のW5500 Liteのモジュール" width="500">

モジュールは、DHCPサーバーのあるネットワーク（家庭のルーターにはあります）か、有線のポートに接続を共有しているPC（macOSでは「インターネット共有」）につなぎます。このスケッチは、アドレスを受け取って小さなページを返します。

> **FRDM-MCXA156では**: `SPI`が`D10`/`D11`に出るのは、R59・R60を2-3側に付け替えたときだけです（[PIN_MAPPING_A156.md](PIN_MAPPING_A156.md)を参照）。
>
> **FRDM-MCXN947では**: ボードにEthernetがあり、RJ45コネクタ（J16）と同梱の`MCXEthernet`ライブラリで使えます。W5500のモジュールは要りません。下のスケッチは少し変えるだけで動きます。`<SPI.h>`と`<Ethernet.h>`の代わりに`<MCXEthernet.h>`を読み込み、`Ethernet.begin()`はMACアドレスなしで呼び、RSTのパルス・`Ethernet.init()`・`delay(5)`を外します。[そのREADME](hardware/nxp/mcx/libraries/MCXEthernet/README.md)を参照してください。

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

ライブラリ自身の例（**File → Examples → Ethernet**）も、そのまま動きます。HTTPS、IPv6、Wi-Fiは使えません（[API_COMPATIBILITY.md](API_COMPATIBILITY.md#ethernet)を参照）。

### 2.17. MCU自身のUSBのシリアルポート: `SerialUSB`

**用意するもの**: データ通信対応のUSB-Cケーブルをもう1本。**"MCU USB"**のコネクタ（**J8**）とパソコンをつなぎます。書き込みはこれまでどおりMCU-Link USBから行うので、そちらのケーブルも挿したままにします。

`SerialUSB`は、Arduino Zeroと同じく、MCU自身のUSBに出るもう1つのシリアルポートです。関数は`Serial`と同じです。`Serial`はMCU-Link USBのままなので、データとメッセージを別々のポートに分けられます。

> **ほかのボードでは**: MCU USBのコネクタは、FRDM-MCXA156が**J23**、FRDM-MCXC444が**J12**、FRDM-MCXN947とFRDM-MCXN236が**J11**です。スケッチはそのまま動きます。

```cpp
#include <Arduino.h>

void setup() {
  Serial.begin(115200);
  SerialUSB.begin();
}

void loop() {
  Serial.println(SerialUSB ? "SerialUSB: open" : "SerialUSB: closed");

  SerialUSB.print("seconds: ");
  SerialUSB.println(millis() / 1000);
  delay(1000);
}
```

**結果**: 書き込むと、**Tools → Port**にポートが1つ増えます。書き込みに使うポートでシリアルモニタを開くと、1秒ごとに`SerialUSB: closed`と表示されます。増えたほうのポートに切り替えると、そちらへ送った内容が表示されます。

```
seconds: 12
seconds: 13
```

次に書き込む前に、**Tools → Port**をMCU-Linkのポートに戻してください。

- このポートは、`SerialUSB.begin()`を呼んだスケッチが動いている間だけ現れます。書き込みやリセットのたびに一度消えるので、シリアルモニタを開き直すことがあります。
- `SerialUSB`が真になるのは、パソコン側のプログラムがポートを開いている間だけです。閉じている間に送ったものは失われます。シリアルモニタを待つには`begin()`のあとに`while (!SerialUSB);`と書きますが、パソコンがないとスケッチが先へ進まなくなります。
- USBにはボーレートがないので、`begin()`に数値は要りません。
- Linuxでこのポートを開くときに「Permission denied」と出たら、ユーザーにシリアルポートを使う権限がありません（probe-rsのudevのルールで開けるようになるのは、MCU-Linkのポートだけです）。`sudo usermod -aG dialout $USER`を一度実行し（Arch Linuxではグループ名が`uucp`）、ログアウトしてログインし直してください。
- FRDM-MCXA153とFRDM-MCXA156では、MCU USBのコネクタにケーブルを挿している間、`D13`がHIGHに読めます（各ボードのピン配置を参照）。

### 2.18. USBのキーボードやマウスにする

**用意するもの**: [2.17](#217-mcu自身のusbのシリアルポート-serialusb)と同じ2本目のケーブル（**"MCU USB"**のコネクタ**J8**につなぎます。ほかのボードのコネクタも2.17にあります）と、Arduinoの`Keyboard`ライブラリ。**Tools → Manage Libraries...**で`Keyboard`を検索して入れます。マウスにするときは`Mouse`を入れます。

```cpp
#include <Keyboard.h>

void setup() {
  pinMode(SW2, INPUT_PULLUP);
  Keyboard.begin();
}

void loop() {
  if (digitalRead(SW2) == LOW) {
    Keyboard.println("Hello from my board");
    while (digitalRead(SW2) == LOW)
      ;
    delay(50);
  }
}
```

**結果**: パソコンのテキストエディタをクリックしてから**SW2**を押すと、キーボードで打ったように1行入力されます。

> **打つのは、ボタンを押したときなどだけにしてください。** 文字は、そのとき手前にあるウィンドウに入ります。`loop()`で勝手に打ち続けるスケッチは、IDEにも打ち込みます。そうなったら、MCU USBのコネクタからケーブルを抜き、MCU-Link USBから別のスケッチを書き込んでください。

- ビルドのとき、IDEが「このライブラリはボードと互換性がないかもしれない」と警告しますが、動きます。ライブラリの対応ボードの一覧に、このボードの名前がないだけです。
- macOSでは、初めてつないだときに「キーボード設定アシスタント」が開きます。終了してください。押すように言われるキーはボードにありませんが、終了しても文字は入ります。
- 文字は、US配列のキーボードのキーとして送られます。パソコンの日本語入力は切っておいてください。パソコンのキーボードの配列がUSでないと、一部の記号が別の文字になります。`Keyboard.begin()`には、ライブラリにある配列（`KeyboardLayout_de_DE`など）を渡せます。
- `Mouse`も同じように使えます（`Mouse.begin()`、`Mouse.move(x, y)`、`Mouse.click()`）。両方のスケッチ例は、IDEの**File → Examples → 09.USB**にあります。ピンにボタンやジョイスティックをつなぐものもあります。
- 同じスケッチで、同じケーブルのまま`SerialUSB`も使えます。

### 2.19. USBのMIDI機器にする

**用意するもの**: [2.17](#217-mcu自身のusbのシリアルポート-serialusb)と同じ2本目のケーブル（**"MCU USB"**のコネクタにつなぎます）。`MIDIUSB`ライブラリはmcx-arduino-coreに付いているので、何も入れる必要はありません。

```cpp
#include <MIDIUSB.h>

void setup() {
  pinMode(SW2, INPUT_PULLUP);
}

void loop() {
  if (digitalRead(SW2) == LOW) {
    MidiUSB.sendMIDI({0x09, 0x90, 60, 100});  // note on: middle C, velocity 100
    delay(250);
    MidiUSB.sendMIDI({0x08, 0x80, 60, 0});    // note off
    while (digitalRead(SW2) == LOW)
      ;
    delay(50);
  }
}
```

**結果**: [MIDIの確認ページ（英語）](https://teddokano.github.io/mcx-arduino-core/midi_check.html)をChromeかEdgeで開き、**Start**を押してMIDIの使用を許可し、ボード（`FRDM-MCXA153`）を選びます。ボードの**SW2**を押すと、ページから音が鳴ります。

- ボードが送るのは音ではなく、「どの音を鳴らすか」の情報です。MIDIキーボードを使えるソフトウェアなら、どれでも鳴らせます（MacのGarageBandや、DAWなど）。
- 1つのメッセージは4つの数です。最初がメッセージの種類（`0x09`が音の開始、`0x08`が音の終わり、`0x0B`がコントロールチェンジ）、残りの3つがMIDIそのものの3バイトです。チャンネルは2つ目の数に入ります。`0x90`がチャンネル1、`0x91`がチャンネル2です。
- `MidiUSB.read()`は、パソコンから届いた次のメッセージを返します。届いていなければ`header`が0です。
- ほかのスケッチ例は、**File → Examples → MIDIUSB**の`PlayScale`と`ReceiveNotes`にあります。
- Arduinoの公式の`MIDIUSB`ライブラリと同じ使い方なので、そのライブラリ向けのスケッチもビルドできます。`SerialUSB`や、2.18の`Keyboard`・`Mouse`も、同じスケッチで、同じケーブルのまま使えます。

### 2.20. スケッチのファイルをUSBドライブで渡す

**用意するもの**: [2.17](#217-mcu自身のusbのシリアルポート-serialusb)と同じ2本目のケーブル（**"MCU USB"**のコネクタにつなぎます）。`UsbDrive`ライブラリはmcx-arduino-coreに付いています。FRDM-MCXA153にはドライブに使えるフラッシュの余りがないので、SDカードのモジュールが要ります。配線と、書き足す2行は、[UsbDriveガイド](docs/usb_drive_guide.ja.md#実験的-sdカード)にあります。

> **FRDM-MCXN236では**: `A2`を使うにはR67を外す必要があります（[PIN_MAPPING_N236.md](PIN_MAPPING_N236.md)を参照）。外していないときは、下の例の`A2`を`A0`に変えてください。

このスケッチは、`A2`を100回読んでボードのフラッシュの中のファイルに書き、それをUSBドライブとしてパソコンに見せます。

```cpp
#include <UsbDrive.h>

void setup() {
  UsbDriveFile file = UsbDrive.open("/readings.csv", "w");

  file.println("ms,A2");
  for (int i = 0; i < 100; i++) {
    file.print(millis());
    file.print(',');
    file.println(analogRead(A2));
    delay(10);
  }
  file.close();

  UsbDrive.begin();  // ここからは、パソコンがドライブを持つ
}

void loop() {
}
```

**結果**: パソコンに**MCX DRIVE**という名前のドライブが現れます。中の`readings.csv`は、表計算ソフトで開けます。

- ケーブルを抜く前、RESETを押す前、別のスケッチを書き込む前に、**パソコンでドライブを取り出してください**。USBメモリーと同じです。
- 書けるのは、同時には片方だけです。`UsbDrive.begin()`まではスケッチ、そのあとはパソコン、取り出したあとはまたスケッチです。
- ファイルは、電源を切っても、スケッチを書き込んでも、フラッシュに残ります。
- 書くたびにフラッシュが少しずつ傷みます。`loop()`のたびに書かず、ときどきまとめて書いてください。
- ほかのスケッチ例は、**File → Examples → UsbDrive**にあります。`LogAndShow`は、ログを書き続け、SW2を押すとパソコンに渡します。
- 残りは[UsbDriveガイド](docs/usb_drive_guide.ja.md)にあります。ボードごとのドライブの大きさ、すべての関数、書き込みの回数の目安、SDカード、困ったときのことを書いています。

## 3. トラブルシューティング

### 3.1. Tools → Portに何も表示されない

- 別のUSB-Cケーブルを試す — データ通信対応のケーブルであることを確認（[1.1](#11-用意するもの)参照）
- **MCU USB**ではなく**MCU-Link USB**のコネクタに接続しているか確認（FRDM-MCXA153ではJ8ではなくJ15。[1.4](#14-どちらのusbコネクタを使うか)参照）
- ボードを抜き差しする、またはPC側の別のUSBポートを試す
- 見つからないのが`SerialUSB`のポートなら、[3.12](#312-mcu自身のusbのポートやドライブが出ない)を参照

### 3.2. アップロードに失敗する

- Linuxでは、[1.3](#13-linuxでは-ボードに書き込めるようにする)の2つのコマンドを一度実行し、ボードを挿し直す
- 「LinkServer not found」と出るのは、**Tools → Upload method**がLinkServerになっていて、LinkServerが入っていないときです。メニューを**probe-rs**に戻すか、[README.ja.md](README.ja.md#linkserverのインストール)に従ってLinkServerを入れてください。FRDM-MCXC444にはこのメニューが無く、いつもLinkServerが要ります
- ボードを2枚以上つないでいるときは、**Tools → Port**でこのボードのポートを選ぶ。スケッチはそのポートのボードに書き込まれます
- Windowsでは**デバイスマネージャー**でボードのエントリに黄色い警告アイコン（ドライバの問題）が出ていないか確認
- ポートを掴んだままの他のプログラム（別のシリアルモニタ、ターミナルソフト等）を閉じる
- 「Written on try 2 of 3」のような行はエラーではありません。最初の試みが失敗し、次の試みで書き込めたという意味です（ボードによって起きます）

### 3.3. シリアルモニタの表示がおかしい

文字化けする、または何も表示されない場合です。

- ボーレートを、スケッチの`Serial.begin()`の値に合わせる（[1.6](#16-arduino-ideツールバーの基本)参照）
- 書き込みが終わっているか確認（出力ペインに"Done uploading"が表示される）
- `setup()`で表示する行は、スケッチが起動した直後に1回だけ出ます。RESETボタンを押すと、もう一度見られます

### 3.4. 赤LEDがSOSで点滅する

スケッチが止まり、赤LEDがSOS（`・・・ ─── ・・・`）で点滅する場合です。

- コアが意図的にスケッチを止めています。理由は、シリアルモニタに`error:`で始まる行として数秒ごとに繰り返し表示されます（ボーレートはスケッチの`Serial.begin()`の値、`Serial.begin()`を呼んでいなければ115200）
- `error: HardFault: ...`は、プログラム自体がクラッシュしたことを示します。不正なポインタや、スタックあふれ（ローカル変数の使いすぎや、終わらない再帰）などです。その行の`PC 0x...`が発生箇所です。ソースの行に直すには、ビルドで作られた`.elf`（**Sketch → Export Compiled Binary**でスケッチのフォルダ内の`build/`に出力されます）に対して`arm-none-eabi-addr2line -e <スケッチ>.elf 0x...`を実行します

### 3.5. ポートにボード名が出ない

Tools → Portにボード名が出ない、またはボードが自動で選ばれない場合です。

- ボードパッケージは、MCU-Linkからボード名を読んでポートの横に出します。NXPのボード向けの別のコア（Zephyr Community Boardsなど）が入っていて、そのボードがUSBのIDだけでどのMCU-Linkのポートにも当てはまると、ポートに当てはまるボードが複数になり、IDEはボードを決めません。ポートだけが出るか、前にそのポートで使ったボードが出ます
- **Tools → Board**でボード（名前が「(mcx-arduino-core)」で終わるもの）を選んでください。書き込みはいつもどおりできます。別のコアを使わないなら、ボードマネージャーで削除すると、IDEがまた自動で選ぶようになります
- ボード名が書かれていないMCU-Linkも、ボード名が出ません。同じように選んでください

### 3.6. 前はビルドできたスケッチがZephyrのエラーで失敗する

出力ペインに`zephyr_contrib`や`arm-zephyr-eabi`が出て、「'A2' was not declared in this scope」や、`PWM0`が`PWM_Type *`だというエラーになる場合です。

- 選んでいるボードが、別のコアのボードに変わっています。FRDMボードのMCU-LinkはどれもUSBのIDが同じなので、NXPのボード向けの別のコア（Zephyr Community Boardsなど）が入っていると、同じポートにそのボードも当てはまり、ウィンドウ上部のボードの選択欄からポートを選ぶと、そちらのボードに切り替わることがあります
- **Tools → Board**でボード（名前が「(mcx-arduino-core)」で終わるもの）を、**Tools → Port**でポートを選び直してください。別のコアを使わないなら、ボードマネージャーで削除すると起きなくなります

### 3.7. 前の版向けのスケッチで`RED`などが見つからない

前の版向けに書いたスケッチが「'RED' was not declared in this scope」で失敗する場合です（`GREEN`・`BLUE`・`SPI_CS`・`SPI_MOSI`・`ARD_SCK`なども同じ）。

- これらの名前は1.0.0でなくなりました（0.14.0で予告していました）。RGBのLEDには`LEDR`・`LEDG`・`LEDB`を、ArduinoヘッダーのSPIのピンには`SS`・`MOSI`・`MISO`・`SCK`を使ってください。ピンは同じで、ほかのArduinoのコアと同じ名前です
- `PWM0`〜`PWM5`を番号で書いている（`analogWrite()`の引数などで）場合は、名前で書いてください。1.0.0で番号が変わったので、番号のままではビルドは通っても別のピンが動きます

### 3.8. Windowsで更新が「Access is denied」で失敗する

Boards Managerが「Cannot upgrade platform: ... mcx-discovery-windows-amd64.exe: Access is denied」と出す場合です。

- 0.12.0〜1.0.0から1.0.0へ上げると起きます。代わりに、IDEを開いたまま1.0.1以降へ直接上げてください
- それでも失敗するときは、READMEの[インストール](README.ja.md#インストール)の手順に従ってください

### 3.9. I2Cのセンサーやディスプレイが見つからない

ライブラリの`begin()`が失敗する、またはI2Cスキャナで何も見つからない場合です。

- `A4`/`A5`ではなく、`AREF`の先の2本、`D18`（SDA）と`D19`（SCL）につないでいるか確認。`A4`/`A5`に配線されたシールドなら、[Arduino UNOから来た方へ](docs/coming_from_uno.ja.md#i2cはa4a5にない)を参照
- `Wire`はヘッダーのバスです。オンボードのセンサーは、FRDM-MCXA156以外では`Wire1`にあるので、`Wire`をスキャンしても見つかりません
- 部品の電源は`3V3`から取り、`GND`どうしもつなぐ
- 部品のもう1つのアドレスを試す。ピンやジャンパーで2つから選べる部品が多くあります
- 線が長いときは、2本とも4.7kΩで3.3Vにプルアップする

### 3.10. `analogRead()`でスケッチが止まる

シリアルモニタに`error:`で始まる行が出て、赤LEDがSOSで点滅する場合です。

- そのピンには、このボードではアナログ入力がありません。FRDM-MCXA153の`A4`/`A5`と、FRDM-MCXN947の`A0`/`A1`です。別の`A`のピンを使ってください。使えるピンは、ボードのピン配置の文書にあります
- FRDM-MCXN236の`analogRead(A3)`は、止まらずに`-1`を返します。`A3`は青のLEDのピンです

### 3.11. LEDの点き方が逆になる

`digitalWrite(LED_BUILTIN, HIGH)`で**消えます**。オンボードのLEDは、ピンが`LOW`のときに点きます。点滅させるだけなら違いは分かりませんが、「ボタンを押している間だけ点ける」のように状態を示すスケッチでは、`HIGH`と`LOW`を入れ替えてください。

### 3.12. MCU自身のUSBのポートやドライブが出ない

`SerialUSB`・キーボード・MIDI・USBドライブ（2.17〜2.20）の場合です。

- **MCU USB**のコネクタにも、データ通信対応のケーブルが要ります（番号は[1.1の表](#お使いのボード)）
- スケッチが動いていることが必要です。赤LEDがSOSで点滅していないか確認し、RESETを押す
- 1台のパソコンに何枚もつないでいると、最後のボードのポートが出ないことがあります。パソコンが1台ごとにUSBの通信の枠を確保し、それに上限があるためです。ほかのボードを外すか、同じハブではなく、パソコンの別の側のUSBコネクタを使ってください

### 3.13. 質問する

これでも解決しない場合は、[GitHubリポジトリ](https://github.com/teddokano/mcx-arduino-core/issues/new/choose)でIssueを立ててください（日本語で構いません）。入力欄に従って、ボード、mcx-arduino-coreのバージョン、OS、エラーメッセージの全文、BoardCheckの表示（[1.7](#17-ボードが動くか確かめる)）を書いてください。[README.ja.md](README.ja.md)にも、より詳しい情報があります。

## 次に見るべきもの

- [Arduino UNOから来た方へ](docs/coming_from_uno.ja.md) — UNOと違う所と、UNO向けのシールドやスケッチを使う前に確かめること
- [同梱ライブラリ](docs/bundled_libraries.ja.md) — 12個の同梱ライブラリが何のためのものかと短いスケッチ: タイマー（`mcxTicker`、`MsTimer2`、`TimerOne`）、サーボ（`Servo`、`mcxRCServo`）、`EEPROM`、`MCXEthernet`、ウォッチドッグ（`WDT`）、USB（`HID`、`MIDIUSB`、`UsbDrive`）、`mcxPinState`
- [API_COMPATIBILITY.md](API_COMPATIBILITY.md) — API対応表。このチュートリアルで省いた細かい点もここにあります
- ピン配置: [FRDM-MCXA153](PIN_MAPPING_A153.md)、[FRDM-MCXA156](PIN_MAPPING_A156.md)、[FRDM-MCXN947](PIN_MAPPING_N947.md)、[FRDM-MCXN236](PIN_MAPPING_N236.md)、[FRDM-MCXC444](PIN_MAPPING_C444.md)
- [`examples/Arduino_compatible_API/`](examples/Arduino_compatible_API) — 機能ごとの単体サンプル
- [`examples/Arduino_compatible_API/test_combined_peripherals`](examples/Arduino_compatible_API/test_combined_peripherals) — 全機能同時動作の例
- [デバッグ](README.ja.md#デバッグ) — IDEのDebugボタンで、ブレークポイント・ステップ実行・変数の表示
- [CHANGELOG.md](CHANGELOG.md) — バージョン間の変更点
- 標準Arduino APIの先にある上級者向けガイド（英語のみ）:
  [UsbDriveでファイルをUSBドライブに](docs/usb_drive_guide.ja.md)、
  [MCUXpresso SDKを直接呼び出す](docs/advanced_sdk_tuning.md)、
  [r01libによるネイティブI3C](docs/advanced_r01lib_i3c.md)、
  [mcxPinStateによるピン所有状況のデバッグ](docs/mcxpinstate_guide.md)
