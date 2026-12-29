# mcx-arduino-core

<p align="center">
  <img src="img/FRDM-MCXA153.jpg" alt="FRDM-MCXA153 running an mcx-arduino-core sketch" width="400"><br>
  <em>FRDM-MCXA153</em>
</p>

**NXPのFRDMボードを、Arduinoとして使えます。** Arduino IDEで、いつもの関数でスケッチを書いて、Uploadを押すだけです。5種類のボードに対応し、macOS・Windows・Linuxで使えます。無料のオープンソースです。

🎬 1分で分かる[紹介の動画](https://youtu.be/xpF3iPea3Yk)があります。

English version → [README.md](README.md)

| ボタンを押すと、LEDが光る | つまみを回すと、明るさが変わる |
|---|---|
| <img src="img/motion/button.gif" alt="スケッチと、SW2を押している間だけ緑のLEDが光るボード" width="400"> | <img src="img/motion/analog_write.gif" alt="スケッチと、ブレッドボードのつまみとLED、つまみで変わるPWMの波形" width="400"> |

## どこから始める？

| いまの状況 | ここから |
|---|---|
| ボードをまだ持っていない、まず試してみたい | 🎮 [MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja)：ブラウザーの中のボードで、12の小さなミッション |
| 何を買えばいいか知りたい | 🛒 [ボードと部品の選び方、配線の基本](docs/beginner/parts_and_wiring.ja.md)：どのボードか、どの部品か、ブレッドボードのしくみ |
| ボードが手元にある | 📖 [チュートリアル](TUTORIAL.ja.md)：インストールから、LEDの点滅、ボタン、温度計まで |
| 先に動画で見たい | 🎬 [紹介](https://youtu.be/xpF3iPea3Yk)（1分）、[入門](https://youtu.be/ByjYE5n3A0k)（6分）、[9つの作例](https://youtu.be/opG_TXLK_rw)（3分） |
| チュートリアルが終わった | 🔧 [作例集](docs/more_sketches.ja.md)：つまみ、音、センサー、ネットワーク |
| 何か作ってみたい | 🎲 [小さな作品集](docs/beginner/projects.ja.md)：さいころ、早押し対決、暗証番号の鍵、タイマー、音楽箱 |
| Arduino UNOを使っていた | 🔁 [Arduino UNOから来た方へ](docs/coming_from_uno.ja.md)：UNOと違う所。**ピンは5Vではなく3.3Vです** |
| AIにスケッチを書いてもらう | 🤖 [このリンクも一緒に](#aiにスケッチを書いてもらうとき)渡してください |

## 対応ボード

| ボード | MCU | 追加の準備 | ピン配置 |
|-------|-----|-----------|---------|
| FRDM-MCXA153 | MCXA153 (Cortex-M33) | — | [PIN_MAPPING_A153.md](PIN_MAPPING_A153.md) |
| FRDM-MCXA156 | MCXA156 (Cortex-M33) | `SPI`と`A4`/`A5`を使うときだけ: R59とR60を2-3側へ付け替え、R75とR76を外す | [PIN_MAPPING_A156.md](PIN_MAPPING_A156.md) |
| FRDM-MCXN947 | MCXN947 (Cortex-M33) | — | [PIN_MAPPING_N947.md](PIN_MAPPING_N947.md) |
| FRDM-MCXN236 | MCXN236 (Cortex-M33) | `A1`/`A2`を使うときだけ: R25とR67を外す | [PIN_MAPPING_N236.md](PIN_MAPPING_N236.md) |
| FRDM-MCXC444 | MCXC444 (Cortex-M0+) | NXP LinkServerを入れる | [PIN_MAPPING_C444.md](PIN_MAPPING_C444.md) |

ピン配置の文書には、ボードのピンの図と、Arduinoのピン↔MCUのピンの対応表（オンボードのLED・ボタン・ペリフェラルのピンを含む）があります（英語のみ）。
上の改造が要る理由と、そのボードで動きが違うところも書いてあります。[Fritzing](https://fritzing.org/)用の5つのボードのパーツは[fritzing/](fritzing/)にあります。

抵抗の改造が要るのは一部のピンだけです（FRDM-MCXA156の`SPI`と`A4`/`A5`、FRDM-MCXN236の`A1`/`A2`）。それ以外は、改造しなくても動きます。

**ピンは5Vではなく3.3Vです。** 5Vの部品やUNO用のシールドをつなぐ前に、[Arduino UNOから来た方へ](docs/coming_from_uno.ja.md)を見てください。

### AIにスケッチを書いてもらうとき

次の文も一緒に渡してください。AIはこのボードをよく知らないので、これが無いと、違うピンや、もう無い名前を使うことがよくあります（ボード名は、お使いのものに直してください）。

```
先に https://teddokano.github.io/mcx-arduino-core/llms.txt を読んでください。ボードはFRDM-MCXA153です。
```

## インストール

1. [Arduino IDE](https://docs.arduino.cc/software/ide/) 2.xを開く
2. **Arduino IDE → Preferences**（macOS）または**File → Preferences**（Windows・Linux）を開く
3. **Additional boards manager URLs**に以下のURLを追加:
   ```
   https://raw.githubusercontent.com/teddokano/mcx-arduino-core/main/package_nxp_mcx_index.json
   ```
4. **Tools → Board → Boards Manager**を開く
5. `NXP MCX`を検索して**Install**をクリック
6. **Tools → Board**でボード（名前が「(mcx-arduino-core)」で終わるもの）を選ぶ

これで、FRDM-MCXC444以外のボードには書き込めます。Linuxでは、先に[一度だけの手順](#linuxでは)を済ませてください。FRDM-MCXC444では[NXP LinkServer](#linkserverのインストール)も要ります。

インストール→ビルド→書き込みの流れは、**macOS・Windows 11・Linux**で確かめてあります。

Windowsで、更新が「Access is denied」で失敗するときは、[困ったとき](docs/troubleshooting.ja.md#windowsで更新がaccess-is-deniedで失敗する)を見てください。

## サンプルスケッチ

```cpp
#include <Arduino.h>

void setup() {
    Serial.begin(115200);
    Serial.println("Hello from FRDM-MCXA153!");
    pinMode(LEDR, OUTPUT);
}

void loop() {
    digitalWrite(LEDR, LOW);    // 点灯（LOWで点くLED）
    delay(500);
    digitalWrite(LEDR, HIGH);   // 消灯
    delay(500);
}
```

## 書き込みとデバッグ

スケッチの書き込みと、Arduino IDE 2のデバッガ（ブレークポイント、ステップ実行、変数参照）には、2つの道具が使えます。**Tools → Upload method**でどちらかを選びます。

| ボード | probe-rs（パッケージに同梱） | NXP LinkServer（別にインストール） |
|-------|----------------------------|----------------------------------|
| FRDM-MCXA153 | 書き込み・デバッグ（既定） | なくてもよい |
| FRDM-MCXA156 | 書き込み・デバッグ（既定） | なくてもよい |
| FRDM-MCXN947 | 書き込み・デバッグ（既定） | なくてもよい |
| FRDM-MCXN236 | 書き込み（既定）。デバッグはできない | **デバッグに必要** |
| FRDM-MCXC444 | —（このチップを知らない） | **必要**（これしか選べない） |

つまりFRDM-MCXC444以外のボードでは、パッケージを入れればすぐUploadボタンとDebugボタンが使えます。
例外はFRDM-MCXN236のデバッグです。同梱のprobe-rs 0.32.0ではデバッグできず、DebugボタンはLinkServerを選ぶようにというメッセージを出して止まります。
書き込みで「LinkServer not found」と出たら、このメニューがLinkServerになっています。

probe-rsもLinkServerも、macOS・Windows・Linuxで確かめてあります。

### Linuxでは

probe-rsがボードのMCU-Linkを開けるようにする必要があります。probe-rsのudevのルールを一度入れ、ボードを挿し直してください。

```bash
curl -fsSL https://probe.rs/files/69-probe-rs.rules | sudo tee /etc/udev/rules.d/69-probe-rs.rules > /dev/null
```

```bash
sudo udevadm control --reload && sudo udevadm trigger
```

LinkServerのインストーラーは自分のルールを入れるので、LinkServerを入れてあればこの手順は要りません。

### LinkServerのインストール

LinkServerが要るのは、FRDM-MCXC444と、FRDM-MCXN236のデバッグだけです。それ以外（FRDM-MCXN236への書き込みも含めて）はprobe-rsでできるので、LinkServerは入れなくてもかまいません（代わりに使うこともできます）。

👉 ダウンロード: https://www.nxp.com/linkserver （**NXPのアカウント**が要ります。サインインを求められたら、アカウントを作ってください）

| OS | インストーラー |
|----|-----------|
| macOS | `.pkg`ファイル、ダブルクリックでインストール |
| Windows | `.exe`インストーラー |
| Linux | `.deb.bin`ファイル |

アップロードスクリプトがLinkServerを自分で見つけるので、パスの設定は要りません。
入れたら、**Tools → Upload method → LinkServer**を選びます（arduino-cliでは`-b`に`:upload_method=linkserver`を付けます）。FRDM-MCXC444にはこのメニューが無く、いつもLinkServerを使います。
本家のOpenOCDはまだMCXのチップに対応していないので、デバッガにはLinkServer自身のgdbserverを使います。

> **FRDM-MCXA153とLinkServer 26.9について:** LinkServer 26.9.130はFRDM-MCXA153のフラッシュを32KBと読むため、
> それより大きいスケッチは書き込めません（「Attempt to load into missing flash area」）。26.12.162以降をインストールしてください。
> 書き込みとデバッグには、インストールされている中で一番新しいLinkServerが使われます。既定のprobe-rsなら、大きさにかかわらず書き込めます。

### デバッグ

書き込む前に**Sketch → Optimize for Debugging**にチェックを入れてください。`-Og`でビルドされ、
変数やソースの行の順番がデバッガから見えるまま残ります。ふだんの`-O2`（**Tools → Optimize**で選べる`-Os`も）では、これらが入れ替わります。

## 対応Arduino API

- **ピン**: `pinMode`/`digitalWrite`/`digitalRead`、`attachInterrupt`、`analogRead`、`analogWrite`（PWM）、`shiftOut`/`shiftIn`/`pulseIn`
- **シリアル**: MCU-LinkのUSBシリアル経由の`Serial`と、ハードウェアのUART（`Serial1`など）。MCU自身のUSBコネクタに出る`SerialUSB`も使えます（[使い方](docs/usb_guide.ja.md#mcu自身のusbのシリアルポート-serialusb)）。公式の`Keyboard`・`Mouse`ライブラリも、同じコネクタで使えます（[使い方](docs/usb_guide.ja.md#usbのキーボードやマウスにする)）。USBのMIDIも使えます（[使い方](docs/usb_guide.ja.md#usbのmidi機器にする)）
- **I2CとSPI**: `Wire`（コントローラとターゲット）、`SPI`、`Wire1`のオンボードのセンサー
- **時間と音**: `millis`/`micros`/`delay`、`tone`/`noTone`
- **文字列と出力**: `String`、`Print`/`Stream`/`Printable`の基底クラス、`F()`/`PROGMEM`、UNO R3/R4の関数とマクロ
- **同梱ライブラリ**: `EEPROM`、`Servo`、`SoftwareSerial`、`OneWire`、タイマー割り込みの`MsTimer2`・`TimerOne`・`mcxTicker`、ウォッチドッグ（`<avr/wdt.h>`と`WDT`）、`Keyboard`・`Mouse`のための`HID`、`MIDIUSB`、`UsbDrive`（ファイルとUSBドライブ）、`mcxRCServo`と`mcxPinState`（[それぞれ何のためのものか](docs/bundled_libraries.ja.md)）
- **Ethernet**: どのボードでも公式のEthernetライブラリとWIZnetのW5500のモジュールで、FRDM-MCXN947ではオンボードのEthernetを同梱の`MCXEthernet`で（TLS・IPv6・Wi-Fiは非対応）
- **サードパーティのライブラリ**: `Print`・`Stream`・`Wire`を使うもの（ArduinoJson、LiquidCrystal、Adafruitのセンサーのライブラリ、I2CのOLEDのAdafruit SSD1306とU8g2など）

ボードごとに何が使えるか、関数ごとの細かい点と制限は、[API_COMPATIBILITY.md](API_COMPATIBILITY.md)にあります（英語のみ）。

## ドキュメント

### はじめての方へ

- [MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja) — ブラウザーの中のFRDM-MCXA153で学ぶArduino。12の小さなミッション（[docs/play/](docs/play)）
- [はじめてのコード](docs/beginner/first_code.ja.md) — コードを書いたことがない方へ。スケッチの読み方と書き方を、Playgroundで試しながら
- [ボードと部品の選び方、配線の基本](docs/beginner/parts_and_wiring.ja.md) — 電子工作が初めての方へ
- [チュートリアル](TUTORIAL.ja.md)（[英語版](TUTORIAL.md)）— インストールから最初のスケッチまで。ボードとUSBケーブル1本で。1〜4節は[![youtube](img/youtube.png) 動画](https://youtu.be/ByjYE5n3A0k)（[英語版](https://youtu.be/LaySKRQh7mo)）もあります
- [小さな作品集](docs/beginner/projects.ja.md) — ヒントを見ながら少しずつ作る5つの課題。4つはボードだけでできます

### 使う

- [作例集](docs/more_sketches.ja.md) — 機能ごとの短いスケッチと配線図
- [USBガイド](docs/usb_guide.ja.md) — ボードをシリアルポート・キーボード・MIDI機器・USBドライブにする
- [同梱ライブラリ](docs/bundled_libraries.ja.md) — 同梱ライブラリそれぞれが何のためのものかと、短いスケッチ
- [Arduino UNOから来た方へ](docs/coming_from_uno.ja.md) — UNOと違う所と、UNO向けのシールドやスケッチを使う前に確かめること
- [困ったとき](docs/troubleshooting.ja.md) — 症状ごとの直し方

### 調べる

- [API_COMPATIBILITY.md](API_COMPATIBILITY.md) — APIの対応表。ボードごとの違いと制限も（英語のみ）
- ピン配置: [FRDM-MCXA153](PIN_MAPPING_A153.md)、[FRDM-MCXA156](PIN_MAPPING_A156.md)、[FRDM-MCXN947](PIN_MAPPING_N947.md)、[FRDM-MCXN236](PIN_MAPPING_N236.md)、[FRDM-MCXC444](PIN_MAPPING_C444.md)（英語のみ）
- [APIリファレンス](https://teddokano.github.io/mcx-arduino-core/api/) — Doxygenのクラスリファレンス（[docs/api/](docs/api/index.html)にも同じもの。英語のみ）
- [`examples/Arduino_compatible_API/`](examples/Arduino_compatible_API) — 機能ごとの単体のサンプル（作例集より多くあります）。少ない書き込み回数でひと通り確かめるなら[`examples/release_check/`](examples/release_check)
- [CHANGELOG.md](CHANGELOG.md) — リリースごとの変更点（英語のみ）
- [llms.txt](https://teddokano.github.io/mcx-arduino-core/llms.txt) — LLMやAIのコーディングツール向けに、これらの文書と、このコアでスケッチを書く前に知っておくことをまとめたもの（英語）

### もっと深く

- 標準Arduino APIの先にある上級者向けガイド（英語のみ）:
  [MCUXpresso SDKを直接呼び出す](docs/advanced/advanced_sdk_tuning.md)、
  [r01libによるネイティブI3C](docs/advanced/advanced_r01lib_i3c.md)、
  [mcxPinStateによるピン所有状況のデバッグ](docs/advanced/mcxpinstate_guide.md)
- [新しいボードの移植](docs/advanced/porting_a_new_board.md) — このコアにFRDM-MCXボードを追加する手順（英語のみ）
- [小人に靴を見せよう：AIが実機の結果を自分で確かめられるようにする](https://qiita.com/teddokano/items/1631cc3176f9f8328ad1) — このプロジェクトをAIのコーディングエージェントとどう開発しているか、実機の結果をどうエージェントに返しているかの記事（Qiita。[英語版](docs/let_the_elves_see_the_shoes.md)）

## アーキテクチャ

このパッケージはプリビルドのライブラリを使わず、ほかのArduinoコア（AVR、SAMD、renesas_unoなど）と同じ方式で、ソースをすべて配布しています。
そのため、Arduino IDEの「Go to Definition」もふつうに使えます。`pinMode()`や`Serial`などの関数へジャンプすると、ヘッダの宣言ではなく、実装している`.cpp`に飛びます。

<details>
<summary>ソースの構成</summary>

```
mcx-arduino-core/
├── hardware/nxp/mcx/
│   ├── platform.txt          # コンパイラ/リンカ/デバッガの設定
│   ├── boards.txt            # ボード定義
│   ├── cores/arduino/        # 全ボード共有のソース（core.aにビルドされる）、出自ごとに分割:
│   │   ├── arduino_api/      #   Arduino互換APIレイヤー（digitalWrite、Wire、SPI、
│   │   │                     #   Serial.print、String、Print/Stream等）
│   │   ├── r01lib/           #   r01libハードウェアドライバコア（Serial、I2C/I3C、SPI、GPIO、
│   │   │                     #   AnalogIn、PwmOut、InterruptIn、Ticker等）
│   │   ├── sdk/               #   対応する全チップ共通のNXP MCX SDKドライバファイル
│   │   └── usb/               #   TinyUSB。SerialUSBとUSBのライブラリが使う
│   ├── libraries/            # 同梱ライブラリ
│   │   ├── EEPROM/            #   AVR互換のEEPROM、オンチップのフラッシュに1KB（本体はここ）
│   │   ├── HID/               #   公式のKeyboard・Mouseライブラリの受け口、TinyUSBの上にある（本体はここ）
│   │   ├── MIDIUSB/           #   公式のMIDIUSBライブラリと同じAPIのUSB MIDI、TinyUSBの上にある（本体はここ）
│   │   ├── MCXEthernet/       #   FRDM-MCXN947のオンボードのEthernet、公式のEthernetと同じAPI（本体はここ）
│   │   ├── MsTimer2/          #   MsTimer2と同じAPI、1msの割り込みでNミリ秒ごとに関数を呼ぶ（本体はここ）
│   │   ├── OneWire/           #   OneWire 2.3.8に、このコア向けのコードを足したもの。DS18B20などの1-Wireの部品
│   │   ├── Servo/             #   公式のServoライブラリと同じAPI、どのピンでも（本体はここ）
│   │   ├── SoftwareSerial/    #   AVRのコアのSoftwareSerialと同じAPI、好きな2本のピンでシリアル通信（本体はここ）
│   │   ├── TimerOne/          #   TimerOneと同じAPI、Nマイクロ秒ごとに関数を呼ぶ。PWMの関数は無し（本体はここ）
│   │   ├── UsbDrive/          #   フラッシュに置くファイル、PCにはUSBドライブ。TinyUSBとFatFsの上にある（本体はここ）
│   │   ├── WDT/               #   UNO R4のWDTと同じAPI、ウォッチドッグ（本体はここ。<avr/wdt.h>はコアにある）
│   │   ├── mcxTicker/         #   ESP32・ESP8266のコアのTickerと同じAPI、いくつもの関数をそれぞれNミリ秒ごとに（本体はここ）
│   │   ├── mcxBoardCheck/     #   ボードの自己診断のスケッチ（BoardCheck）だけ（本体はここ）
│   │   ├── mcxPinState/       #   ピン所有状況のデバッグ（docs/advanced/mcxpinstate_guide.md参照）。
│   │   │                      #   開発は専用リポジトリで行い、リリース時にここへ同期
│   │   └── mcxRCServo/        #   PWMのピンからRCサーボを駆動。同じく同期
│   ├── tools/
│   │   ├── upload.sh         # アップロードスクリプト（LinkServer自動検出）、Windows用はupload.bat
│   │   ├── upload_probe-rs.sh # probe-rsで書き込む（Tools → Upload method）、Windows用は.bat
│   │   └── gdb-bridge/       # Arduino IDE 2のcortex-debug（OpenOCDを想定）をLinkServerか
│   │                         #   probe-rsのgdbserverへ橋渡しし、IDE内デバッグを実現
│   └── variants/
│       └── frdm_mcxa153/     # 対応ボードごとにこのようなディレクトリが1つずつ
│           ├── include/      # ボード固有のヘッダ
│           ├── linker/       # リンカスクリプト
│           ├── svd/          # CMSIS-SVDペリフェラルレジスタ記述子（IDEデバッガの
│           │                 #   Cortex Peripheralsレジスタビュー用）
│           └── src/          # ボード固有のソース: pin_mux、clock_config、board、
│                              #   デバイス起動処理、チップごとに異なるSDKドライバ
├── tools/mcx-discovery/      # MCU-LINKのUSBの製品名にあるボード名から、ポートのボードを
│                             #   IDEに知らせる。Boards Managerがコアと別のツールとして
│                             #   入れる（1.0.1から）
└── package_nxp_mcx_index.json
```

</details>

## ブランチとリリース

- `main`は最新のリリースです。Boards Managerは、ここにある索引（`package_nxp_mcx_index.json`）を読みます
- 開発は`<version>-dev`ブランチ（[ブランチの一覧](https://github.com/teddokano/mcx-arduino-core/branches)の一番新しいもの）で進め、次のリリースのときに`main`へ入れます
- リリースは、先にタグを打ち、索引のステージング用の写しを使ってmacOS・Windows・Linuxで確かめます。
  そのあとで`main`の索引にリリースのエントリを入れるので、`main`はリリースのタグより少し先（索引のエントリと、文書の直しの分）にあります

## ライセンス

MIT License — [LICENSE](LICENSE)を参照。ほかのプロジェクトから取り込んだコードと、インターフェースを合わせたプロジェクトは
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)にまとめてあります。

## ArduinoCore-zephyrとの関係

mcx-arduino-coreは独立したコミュニティのプロジェクトで、ArduinoやNXPの製品ではありません。Arduino公式の[ArduinoCore-zephyr](https://github.com/arduino/ArduinoCore-zephyr)は、FRDM-MCXN947を含む一部のNXP MCXボードに対応していますが、FRDM-MCXA153には対応していません。
その作りには、FRDM-MCXA153の24KBよりずっと多くのRAMが要るためです。mcx-arduino-coreは、FRDM-MCXA153のようなボードをカバーするためにあります。

2つのコアは1つのArduino IDEに一緒に入れられます。ただし、ArduinoCore-zephyrのZephyr Community BoardsのボードはUSBのIDだけでどのMCU-Linkのポートにも当てはまるので、入っているとIDEがボードを自動で選びません。[困ったとき](docs/troubleshooting.ja.md)を参照してください。

<details>
<summary>ArduinoCore-zephyrがFRDM-MCXA153に収まらない理由</summary>

ArduinoCore-zephyrは、Zephyrベースの「ローダー」をあらかじめ一度だけ書き込んでおき、
各スケッチは実行時にその上へZephyrの**LLEXT**（Loadable Extension、動的にロードできる
拡張モジュール）として読み込む方式を取っています。つまり、1つの自己完結したバイナリを
ビルドしているわけではありません。このアーキテクチャでは、Zephyrカーネル・LLEXT
ランタイム・シンボルテーブルが常にRAMに常駐し続けるうえ、アップロード中のスケッチを
受け取るためのバッファも別途必要です。ローダーのソースコードを見ると、このバッファは
`SKETCH_RAM_BUFFER_LEN 131072`（128KB）と定義されています。ところがFRDM-MCXA153の
**RAMは合計でも24KB**しかなく、このバッファひとつだけでチップの全RAMの5倍以上を
占めてしまう計算になります。RAMに余裕のあるFRDM-MCXN947であれば、このアーキテクチャでも
問題なく収まります。

mcx-arduino-coreはこれとは逆のアプローチを取っています。各スケッチをr01libコアと
一緒に1つのモノリシックなバイナリへコンパイル・静的リンクする方式で、ローダーも
動的リンクも存在せず、LLEXTに相当するものがRAMに常駐することもありません。この
仕組みのおかげで、FRDM-MCXA153の実際のリソース（RAM 24KB／フラッシュ128KB）に
無理なく収まっています（ビルド出力がスケッチ用として報告するのはこのうち112KBで、
上位16KBは`EEPROM`ライブラリのデータ用です）。

（Zephyr RTOS自体はFRDM-MCXA153上でも問題なく動作します——LinkServerはmainline
Zephyrのデフォルトのフラッシュランナーとしても使われています。収まらないのは
LLEXTベースのArduinoレイヤーに固有の制約であって、Zephyr自体の限界ではありません。）

</details>
