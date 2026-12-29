# mcx-arduino-core 入門チュートリアル

NXPのFRDMボードをArduinoとして動かします。使うのは**ボードとUSBケーブル1本だけ**です。LEDの点滅から始めて、文字の表示、ボタン、温度センサーへと進みます。

English version → [TUTORIAL.md](TUTORIAL.md)

**1〜4節は[動画](https://youtu.be/ByjYE5n3A0k)でも見られます**（6分）。貼り付けるURLとスケッチは、このページからコピーしてください。

<a href="https://youtu.be/ByjYE5n3A0k"><img src="https://img.youtube.com/vi/ByjYE5n3A0k/mqdefault.jpg" alt="動画: NXP FRDMボードをArduino IDEで使う" width="320"></a>

**ボードがまだ無い方は**、[MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja)で、同じスケッチをブラウザーで試せます。**コードを書くのが初めての方は**、[はじめてのコード](docs/beginner/first_code.ja.md)で、スケッチの読み方と書き方が分かります。

<a name="1-インストール"></a><a name="11-用意するもの"></a><a name="12-arduino-ideの入手"></a><a name="13-linuxでは-ボードに書き込めるようにする"></a><a name="14-どちらのusbコネクタを使うか"></a><a name="15-ボードパッケージのインストール"></a><a name="16-arduino-ideツールバーの基本"></a><a name="17-ほかのボードで使う"></a><a name="2-動作確認"></a><a name="21-最初のスケッチ-オンボードledを点滅させる"></a><a name="22-シリアル出力"></a>
## 用意するもの

- **ボード**: FRDM-MCXA153、FRDM-MCXA156、FRDM-MCXN947、FRDM-MCXN236、FRDM-MCXC444のどれか1枚（[どれを選ぶ？](docs/beginner/parts_and_wiring.ja.md#どのボードを選ぶ)）
- **USB-Cケーブル**: **データ通信対応**のもの。充電専用のケーブルでは動きません
- **パソコン**（macOS、Windows、Linux）
- **Arduino IDE 2.x**: まだ入っていなければ、[arduino.cc/en/software](https://www.arduino.cc/en/software)から、お使いのOS用のものをダウンロードしてインストールします。無料です。すでに入っている方は、2.x系ならそのままで使えます（古い1.8.x系では、このページの手順どおりに進めません）

## 1. IDEにボードを追加する

最初に一度だけ行います。

1. Arduino IDEの**Preferences**を開きます（macOSは**Arduino IDE → Preferences**、WindowsとLinuxは**File → Preferences**）。
2. **Additional boards manager URLs**に次の行を貼り付け、**OK**を押します。

   ```
   https://raw.githubusercontent.com/teddokano/mcx-arduino-core/main/package_nxp_mcx_index.json
   ```

   ほかのURLがすでに入っているときは、**消さずに足します**。欄の右のボタンを押すと、1行に1つずつ書けます。

   <img src="img/tutorial_preference_dialog.png" alt="Preferencesの画面で、Additional boards manager URLsに貼り付けたところ" width="450">
3. **Boards Manager**でボードを入れます。番号は図と同じです。

   <img src="img/wiring/install.svg" alt="Arduino IDEのBoards Manager。1は左の上から2番目の基板のアイコン、2は検索の欄、3はby Tedd OKANOと書かれたNXP FRDM MCX Series" width="700">

   - **1**: 左の上から2番目の、基板のアイコンを押します（メニューの**Tools → Board → Boards Manager**でも開けます）。
   - **2**: 検索の欄に`nxp mcx`と入れます。
   - **3**: **by Tedd OKANO**と書かれた**NXP FRDM MCX Series**の**INSTALL**を押します。左のバージョンは、**一番新しいものがはじめから選ばれている**ので、そのままにします。

   300〜350MBをダウンロードするので、数分かかることがあります。入れたあとは、約1GBを使います。**installed**と出たら完了です。

検索しても出てこないときや、途中で失敗したときは、[Boards Managerに出てこない、インストールに失敗する](docs/troubleshooting.ja.md#boards-managerに出てこないインストールに失敗する)を見てください。

> **FRDM-MCXC444の方は、もう1つ**: このボードへの書き込みには、NXPのLinkServerが要ります。ダウンロードには、**NXPのアカウント**が要ります。[LinkServerのインストール](README.ja.md#linkserverのインストール)のとおりに入れてください。ほかのボードには要りません。

<details>
<summary><b>Linuxの方</b>: ボードに書き込めるようにする</summary>

次の2つを一度だけ実行します。

```bash
curl -fsSL https://probe.rs/files/69-probe-rs.rules | sudo tee /etc/udev/rules.d/69-probe-rs.rules > /dev/null
```

```bash
sudo udevadm control --reload && sudo udevadm trigger
```

</details>

## 2. ボードをつなぐ

ボードにはUSBコネクタが2つあります。**USBコネクタを上にして置き、右側**（MCU-Link）につなぎます。

<img src="img/wiring/usb_connectors.svg" alt="MCU-Linkのコネクタにケーブルを挿した5つのボード。FRDM-MCXA153はJ15、FRDM-MCXA156はJ21、FRDM-MCXN947はJ17、FRDM-MCXN236はJ10、FRDM-MCXC444はJ13" width="1000">

つなぐと、ボードの小さなLEDがいくつか点きます。緑は電源とMCU-Linkのもの、赤はMCU-Linkのものです。**赤いLEDが明るくなったり暗くなったりしても、故障ではありません**。

IDEのメニューで、次の2つを選びます。番号は図と同じです。

<img src="img/wiring/board_and_port.svg" alt="Arduino IDEのToolsメニュー。1はBoardからNXP FRDM MCX Seriesへ進んでボードを選ぶところ、2はPortでポートを選ぶところ" width="700">

1. **Tools → Board → NXP FRDM MCX Series**: お使いのボード。名前が<b>(mcx-arduino-core)</b>で終わります
2. **Tools → Port**: つないだボードのポート。macOSは`/dev/cu.usbmodem...`、Windowsは`COM3`など、Linuxは`/dev/ttyACM0`など。ボードの名前が付いていないこともあります

ポートが出ないときは、ケーブルを別のものに替え、右側のコネクタに挿してあるかを確かめてください。

## 3. LEDを点滅させる

新しいスケッチ（**File → New Sketch**）を開きます。はじめから入っている文字を**全部消してから**、次のものを貼り付けます。

```cpp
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

このスケッチをボードに書き込みます。番号は図と同じです。

<img src="img/wiring/upload.svg" alt="Arduino IDEの画面。1は左上の2つ目の丸いボタン（右向きの矢印）、2は右下に出るDone uploading.の表示" width="700">

1. 左上の<b>→</b>のボタン（Upload）を押します。
2. 右下に<b>Done uploading.</b>と出るまで待ちます。初めてのときは、少し時間がかかります。この表示は**数秒で消えます**。見逃しても、次のように確かめられます。

**ボードの緑のLEDが1秒に1回点滅します**。場所はボードごとに違います。図の「LED」のところを見てください。いつも点いている小さな緑は電源とMCU-LinkのLEDで、これとは別のものです。

<img src="img/wiring/led_and_buttons.svg" alt="5つのボードの、LEDとRESETボタンとSW2の場所。USBコネクタを上にして、LEDはFRDM-MCXA153では左下、FRDM-MCXA156では右下、FRDM-MCXN947では右の中ほど、FRDM-MCXN236では左下、FRDM-MCXC444では中央の少し左上。RESETはどれも右上。SW2はFRDM-MCXA153だけ左下で、ほかは右下" width="1000">

**新品のボードは、書き込む前からLEDが点滅していることがあります**。はじめから入っている、お試しのプログラムです。自分のスケッチが動いていることは、次のようにすると分かります。2か所の`500`を`100`に変えて、もう一度Uploadします。**点滅が速くなれば、成功です**。

**点滅しない、速くならないときは**、IDEの下の欄に赤い文字が出ていないかを見てください。`redefinition of 'void setup()'`とあれば、前の文字が残っています。全部消してから貼り直します。ほかの文字なら、2で選んだボードとポートを確かめて、もう一度Uploadします。それでもだめなら、[アップロードに失敗する](docs/troubleshooting.ja.md#アップロードに失敗する)を見てください。

これで準備は完了です。次は、少し変えて遊んでみましょう。

- 上の`100`だけを`900`に変えると、長く点いて、短く消えます。
- `LED_BUILTIN`を`LEDR`や`LEDB`に変えると、赤や青で光ります。

このボードのLEDは、`LOW`で点き、`HIGH`で消えます。

## 4. 文字を表示する

ボードからパソコンへ文字を送ります。前のスケッチを**全部消してから**、次のものを貼り付けます。

```cpp
int count = 0;

void setup() {
  Serial.begin(115200);
}

void loop() {
  Serial.print("Hello! ");
  Serial.println(count);
  count++;
  delay(1000);
}
```

届いた文字は、IDEの**シリアルモニタ**（Serial Monitor）に出ます。番号は図と同じです。

<img src="img/wiring/serial_monitor.svg" alt="Arduino IDEの画面。1は右上の端のボタン、2は開いた欄の右端の速度、3はボードから届いた文字" width="700">

まず、LEDのときと同じようにUploadします。終わったら、

1. **右上の端のボタン**を押します。画面の下に、シリアルモニタが開きます。見つからなければ、メニューの**Tools → Serial Monitor**でも開けます。
2. 開いた欄の右端の速度を、**115200 baud**にします。スケッチの`Serial.begin(115200)`と同じ値です。違っていると、`�`のような読めない文字が出ます。
3. `Hello! 0`、`Hello! 1`、`Hello! 2`…と、**1秒ごとに1行ずつ増えていきます**。

- **数字が途中から始まっていても、問題ありません**。モニタを開く前から、スケッチが動いていたためです。`Hello! 0`から見たいときは、ボードの<b>SW1（RESET）</b>を押します。スケッチがはじめから動き直します（場所は[3の図](#3-ledを点滅させる)）。
- **前に出た読めない文字は、速度を直しても残ります**。新しい行が読めれば大丈夫です。
- **何も出ないとき**も、まず2の速度を確かめてください。

## 5. ボタンで光らせる

ボードのボタン**SW2**を押している間だけ、LEDを点けます。SW2は、USBコネクタを上にして、**FRDM-MCXA153では左下、ほかのボードでは右下**にあります（[3の図](#3-ledを点滅させる)）。

前のスケッチを**全部消してから**、次のものを貼り付けて、Uploadします。

```cpp
void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(SW2, INPUT_PULLUP);
}

void loop() {
  digitalWrite(LED_BUILTIN, digitalRead(SW2));
}
```

ボタンは、押すと`LOW`、離すと`HIGH`になります。LEDは`LOW`で点くので、読んだ値をそのまま渡せば、押している間だけ光ります。

**やってみよう**: SW3で、別の色を光らせてみましょう。`SW3`と`LEDR`の`pinMode`を1行ずつと、`digitalWrite`をもう1行足します。

## 6. 温度を測る

ボードに載っている温度センサーを読みます。**FRDM-MCXA153、FRDM-MCXA156、FRDM-MCXN947**で試せます。FRDM-MCXN236とFRDM-MCXC444には温度センサーがないので、飛ばしてください。

ここでも、前のスケッチを**全部消してから**貼り付けて、Uploadします。

```cpp
#include <Wire.h>

// センサーがつながっているところは、ボードで違う
#ifdef FRDM_MCXA156
#define SENSOR Wire
#else
#define SENSOR Wire1
#endif

void setup() {
  Serial.begin(115200);
  SENSOR.begin();
}

void loop() {
  SENSOR.beginTransmission(0x48);  // センサーのアドレス
  SENSOR.write(0x00);              // 温度のレジスタ
  SENSOR.endTransmission(false);

  SENSOR.requestFrom(0x48, 2);
  int high = SENSOR.read();
  int low = SENSOR.read();
  int16_t raw = (high << 8) | low;

  Serial.println(raw / 256.0);  // ℃
  delay(1000);
}
```

シリアルモニタに、1秒ごとに温度が出ます（開き方は[4](#4-文字を表示する)と同じです）。センサーに指を当てると上がります。センサーは、`P1755`と書かれた小さな黒い部品です。そばに、FRDM-MCXA153では`U8`、FRDM-MCXA156では`U5`、FRDM-MCXN947では`U6`と印刷してあります。

**やってみよう**: **Tools → Serial Plotter**を開いて、センサーに指を当ててみましょう。数字が、グラフになります。

## うまくいかないときは

[困ったとき](docs/troubleshooting.ja.md)に、症状ごとの直し方があります。ビルドの途中で`error:`と出たら、[スケッチの書き間違い](docs/troubleshooting.ja.md#スケッチの書き間違いでエラーになる)を見てください。ポートが出ないときは、まずケーブルを別のものに替え、右側のコネクタに挿してあるかを確かめてください。

## 次に何をする？

部品をつなぐ前に1つだけ。**ピンは3.3Vです。5Vの信号をつながないでください。**

| やりたいこと | 見るところ |
|---|---|
| 遊びながら覚える（小さなミッション。ボードは無くてもよい） | [MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja) |
| 何か作ってみる（少しずつ、ヒント付き） | [小さな作品集](docs/beginner/projects.ja.md) |
| 部品を買って、つなぐ | [ボードと部品の選び方、配線の基本](docs/beginner/parts_and_wiring.ja.md) |
| つまみやセンサーの値を読む | [`analogRead`](docs/more_sketches.ja.md#アナログ入力-analogread) |
| LEDの明るさを変える | [`analogWrite`](docs/more_sketches.ja.md#pwm出力-analogwrite) |
| 音を鳴らす | [`tone`](docs/more_sketches.ja.md#音-tone--notone) |
| ネットワークにつなぐ | [Ethernet](docs/more_sketches.ja.md#ethernet) |
| ほかの作例を見る | [作例集](docs/more_sketches.ja.md)。9つは[動画](https://youtu.be/opG_TXLK_rw)（3分）でも |
| キーボード・MIDI機器・USBドライブにする | [USBガイド](docs/usb_guide.ja.md) |
| サーボやタイマーのライブラリを使う | [同梱ライブラリ](docs/bundled_libraries.ja.md) |
| UNO向けのスケッチやシールドを使う | [Arduino UNOから来た方へ](docs/coming_from_uno.ja.md) |
| 止めながら動きを調べる | [デバッグ](README.ja.md#デバッグ) |
| 使える関数を調べる | [API_COMPATIBILITY.md](API_COMPATIBILITY.md)（英語） |

**AIにスケッチを書いてもらうときは**、次の文も一緒に渡してください。AIはこのボードをよく知らないので、これが無いと、違うピンや、もう無い名前を使うことがよくあります（ボード名は、お使いのものに直してください）。

```
先に https://teddokano.github.io/mcx-arduino-core/llms.txt を読んでください。ボードはFRDM-MCXA153です。
```

## 移した節

このページにあった節は、次の文書に移りました。

- <a name="23-シリアル入力"></a><a name="24-文字列string"></a><a name="25-デジタル入力と割り込み"></a><a name="26-アナログ入力-analogread"></a><a name="27-pwm出力-analogwrite"></a><a name="28-時間計測-millis--micros"></a><a name="29-音-tone--notone"></a><a name="210-i2c-wireとオンボードセンサーwire1"></a><a name="211-spi"></a><a name="212-2つ目のシリアルポート-serial1"></a><a name="213-unoと同じに使えるほかの関数"></a><a name="214-リセットしても消えないデータ-eeprom"></a><a name="215-2枚のボードを1本のi2cバスで-ターゲットモード"></a><a name="216-ethernet"></a>機能ごとのスケッチ（2.3〜2.16） → [作例集](docs/more_sketches.ja.md)
- <a name="3-トラブルシューティング"></a><a name="31-tools--portに何も表示されない"></a><a name="32-アップロードに失敗する"></a><a name="33-シリアルモニタの表示がおかしい"></a><a name="34-赤ledがsosで点滅する"></a><a name="35-ポートにボード名が出ない"></a><a name="36-前はビルドできたスケッチがzephyrのエラーで失敗する"></a><a name="37-前の版向けのスケッチでredなどが見つからない"></a><a name="38-windowsで更新がaccess-is-deniedで失敗する"></a>トラブルシューティング（3章） → [困ったとき](docs/troubleshooting.ja.md)
