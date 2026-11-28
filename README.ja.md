# mcx-arduino-core

<p align="center">
  <img src="img/FRDM-MCXA153.jpg" alt="FRDM-MCXA153 running an mcx-arduino-core sketch" width="400"><br>
  <em>FRDM-MCXA153</em>
</p>

NXP FRDM MCXシリーズボード向けのArduinoボードサポートパッケージです。Arduino IDEで、いつものArduino APIを使ってスケッチを書けます。

English version → [README.md](README.md)

**初めての方は**[チュートリアル日本語版](TUTORIAL.ja.md)（[英語版もあります](TUTORIAL.md)）から始めてください。[![youtube](img/youtube.png) セットアップガイド動画](https://youtu.be/g_rDAxnVnro)もあります。

> **注**: mcx-arduino-coreは独立したコミュニティプロジェクトであり、Arduino公式の
> [ArduinoCore-zephyr](https://github.com/arduino/ArduinoCore-zephyr)の一部でも
> 関連プロジェクトでもありません。このプロジェクトが（ArduinoCore-zephyrと並行して）
> 存在する理由は、本ドキュメント末尾の
> [ArduinoCore-zephyrとの関係](#arduinocore-zephyrとの関係)を参照してください。

## 対応ボード

| ボード | MCU | ピン配置 |
|-------|-----|---------|
| FRDM-MCXA153 | MCXA153 (Cortex-M33) | [PIN_MAPPING_A153.md](PIN_MAPPING_A153.md) |
| FRDM-MCXA156 | MCXA156 (Cortex-M33) | [PIN_MAPPING_A156.md](PIN_MAPPING_A156.md) |
| FRDM-MCXN947 | MCXN947 (Cortex-M33) | [PIN_MAPPING_N947.md](PIN_MAPPING_N947.md) |
| FRDM-MCXN236 | MCXN236 (Cortex-M33) | [PIN_MAPPING_N236.md](PIN_MAPPING_N236.md) |
| FRDM-MCXC444 | MCXC444 (Cortex-M0+) | [PIN_MAPPING_C444.md](PIN_MAPPING_C444.md) |

ピン配置の文書には、ボードのピンの図と、Arduinoのピン↔MCUのピンの対応表（オンボードのLED・ボタン・ペリフェラルのピンを含む）があります（英語のみ）。[Fritzing](https://fritzing.org/)用の5つのボードのパーツは[fritzing/](fritzing/)にあります。

> **FRDM-MCXA156はボードの抵抗を2か所変える前提です**。R59とR60を2-3側へ付け替えないと、
> `SPI`のCSとMOSIが`D10`/`D11`に出ません。R75とR76を外さないと、オンボードのCANトランシーバが`A4`を駆動します。
> 詳しくは[PIN_MAPPING_A156.md](PIN_MAPPING_A156.md)を参照してください。

> **FRDM-MCXN236はR25とR67を外す前提です**。外さないと、オンボードのCANトランシーバが`A1`/`A2`を駆動し、
> アナログ入力として使えません。`A3`は青色LEDと共用なので、`analogRead(A3)`は`-1`を返します。
> 詳しくは[PIN_MAPPING_N236.md](PIN_MAPPING_N236.md)を参照してください。

> **FRDM-MCXC444はUNO R3と同じ並びです**。`Serial`は`D0`/`D1`（USBのシリアルポートも同じ）で、`Serial1`はありません。
> `analogWrite`は`D3`・`D5`・`D6`・`D9`・`D10`で使えます（`PWM0`〜`PWM5`のピンはありません。`D5`・`D6`・`D9`は1つのPWMのチャネルを共有します）。
> FPUの無いCortex-M0+です。I2Cは自分のターゲットを呼べず、`Wire.setWireTimeout`はSCLだけを見ます。
> 詳しくは[PIN_MAPPING_C444.md](PIN_MAPPING_C444.md)と[API_COMPATIBILITY.md](API_COMPATIBILITY.md)を参照してください。

## インストール

1. [Arduino IDE](https://docs.arduino.cc/software/ide/) 2.xを開く
2. **Arduino IDE → Preferences**（macOS）または**File → Preferences**（Windows・Linux）を開く
3. **Additional boards manager URLs**に以下のURLを追加:
   ```
   https://raw.githubusercontent.com/teddokano/mcx-arduino-core/main/package_nxp_mcx_index.json
   ```
4. **Tools → Board → Boards Manager**を開く
5. `NXP MCX`を検索して**Install**をクリック
6. **Tools → Board**でボードを選ぶ

これで、FRDM-MCXA153・FRDM-MCXA156・FRDM-MCXN947には書き込めます。FRDM-MCXN236とFRDM-MCXC444ではNXP LinkServerも要ります。また、Linuxではどのボードでも、最初に一度だけの手順があります。[書き込みとデバッグ](#書き込みとデバッグ)を参照してください。

インストール→ビルド→書き込みの流れは、**macOS・Windows 11・Linux**で確かめてあります。

## サンプルスケッチ

```cpp
#include <Arduino.h>

void setup() {
    Serial.begin(115200);
    Serial.println("Hello from FRDM-MCXA153!");
    pinMode(LEDR, OUTPUT);
}

void loop() {
    digitalWrite(LEDR, LOW);
    delay(500);
    digitalWrite(LEDR, HIGH);
    delay(500);
}
```

## 書き込みとデバッグ

スケッチの書き込みと、Arduino IDE 2の内蔵デバッガ（ブレークポイント、ステップ実行、変数参照）には、
2つの道具が使えます。ボードごとに**Tools → Upload method**でどちらかを選びます。

- **[probe-rs](https://probe.rs)**はボードパッケージに同梱されています。ほかに入れるものはありません。FRDM-MCXA153・FRDM-MCXA156・FRDM-MCXN947ではメニューの既定です
- **NXP LinkServer**は別にインストールします。FRDM-MCXN236ではメニューの既定で、FRDM-MCXC444ではこれしか選べません

| ボード | probe-rs | NXP LinkServer |
|-------|----------|----------------|
| FRDM-MCXA153 | 書き込み・デバッグ | なくてもよい |
| FRDM-MCXA156 | 書き込み・デバッグ | なくてもよい |
| FRDM-MCXN947 | 書き込み・デバッグ | なくてもよい |
| FRDM-MCXN236 | 書き込みだけ（同梱のprobe-rs 0.32.0ではデバッグできない） | 書き込みにはなくてもよい。**デバッグには必要** |
| FRDM-MCXC444 | —（probe-rsがこのチップを知らない） | **必要** |

probe-rsもLinkServerも、macOS・Windows・Linuxで確かめてあります。

### probe-rsで

FRDM-MCXA153・FRDM-MCXA156・FRDM-MCXN947では、**Tools → Upload method**は最初から**probe-rs**になっています。
パッケージを入れればすぐ、UploadボタンとDebugボタンが使えます。
FRDM-MCXN236でLinkServerなしに書き込むときは、メニューで**probe-rs**を選びます（arduino-cliでは`-b nxp:mcx:frdm_mcxn236:upload_method=probe_rs`）。
書き込みで「LinkServer not found」と出たら、このメニューがLinkServerになっています。

Linuxでは、probe-rsがボードのMCU-Linkを開けるようにする必要があります。probe-rsのudevのルールを一度入れ、
ボードを挿し直してください（LinkServerのインストーラーは自分のルールを入れるので、LinkServerを使わないときだけ要ります）。

```bash
curl -fsSL https://probe.rs/files/69-probe-rs.rules | sudo tee /etc/udev/rules.d/69-probe-rs.rules > /dev/null
```

```bash
sudo udevadm control --reload && sudo udevadm trigger
```

### LinkServerで（FRDM-MCXC444と、FRDM-MCXN236のデバッグ）

LinkServerはスケッチを書き込み、デバッガにはLinkServer自身のgdbserverを使います——本家OpenOCDはMCXチップファミリにまだ対応していないためです。
**Tools → Upload method → LinkServer**でUpload/Debugボタンを使う前に、インストールしておいてください
（FRDM-MCXN236ではメニューの既定です。ほかのボードでは、メニューで選ぶか、arduino-cliの`-b`に`:upload_method=linkserver`を付けます）。

👉 ダウンロード: https://www.nxp.com/linkserver

| OS | インストーラー |
|----|-----------|
| macOS | `.pkg`ファイル、ダブルクリックでインストール |
| Windows | `.exe`インストーラー |
| Linux | `.deb.bin`ファイル |

インストール後、アップロードスクリプトが自動的にLinkServerを見つけます——パス設定は不要です。

> **FRDM-MCXA153とLinkServer 26.9について:** LinkServer 26.9.130はFRDM-MCXA153のフラッシュを32KBと読むため、
> それより大きいスケッチは書き込めません（「Attempt to load into missing flash area」）。
> 以前の版（26.6以前）もインストールしておいてください。両方がインストールされていても問題ありません。書き込みとデバッグは、どのボードでも自動で26.9を避けてそちらを使います
> （FRDM-MCXN947・FRDM-MCXA156・FRDM-MCXN236は26.9でも動きますが、ボードごとに違う版を使うと、後から書き込んだほうが失敗します。
> FRDM-MCXC444は26.6.137でだけ確かめています）。probe-rsなら、FRDM-MCXA153でも大きさにかかわらず書き込めます。
>
> NXPのLinkServerのページには最新版しか載っていません。26.6.137は次のURLから直接ダウンロードできます。
>
> | OS | LinkServer 26.6.137 |
> |----|---------------------|
> | Windows | [LinkServer_26.6.137.exe](https://www.nxp.com/lgfiles/updates/mcuxpresso/LinkServer_26.6.137.exe) |
> | macOS（Apple silicon） | [LinkServer_26.6.137.aarch64.pkg](https://www.nxp.com/lgfiles/updates/mcuxpresso/LinkServer_26.6.137.aarch64.pkg) |
> | macOS（Intel） | [LinkServer_26.6.137.x86-64.pkg](https://www.nxp.com/lgfiles/updates/mcuxpresso/LinkServer_26.6.137.x86-64.pkg) |
> | Linux（x86_64） | [LinkServer_26.6.137.x86_64.deb.bin](https://www.nxp.com/lgfiles/updates/mcuxpresso/LinkServer_26.6.137.x86_64.deb.bin) |
> | Linux（arm64） | [LinkServer_26.6.137.aarch64.deb.bin](https://www.nxp.com/lgfiles/updates/mcuxpresso/LinkServer_26.6.137.aarch64.deb.bin) |
>
> ダウンロードページから入手する場合と同じく、ダウンロードするとNXPのソフトウェア使用許諾に同意したことになります。

### デバッグ

書き込む前に**Sketch → Optimize for Debugging**にチェックを入れてください。`-Og`でビルドされ、
変数やソースの行の順番がデバッガから見えるまま残ります。ふだんの`-O2`（**Tools → Optimize**で選べる`-Os`も）では、これらが入れ替わります。

## 対応Arduino API

- **ピン**: `pinMode`/`digitalWrite`/`digitalRead`、`attachInterrupt`、`analogRead`、`analogWrite`（PWM）、`shiftOut`/`shiftIn`/`pulseIn`
- **シリアル**: USB経由の`Serial`と、ハードウェアのUART（`Serial1`など）
- **I2CとSPI**: `Wire`（コントローラとターゲット）、`SPI`、`Wire1`のオンボードのセンサー
- **時間と音**: `millis`/`micros`/`delay`、`tone`/`noTone`
- **文字列と出力**: `String`、`Print`/`Stream`/`Printable`の基底クラス、`F()`/`PROGMEM`、UNO R3/R4の関数とマクロ
- **同梱ライブラリ**: `EEPROM`、`Servo`、タイマー割り込みの`MsTimer2`・`TimerOne`・`mcxTicker`、ウォッチドッグ（`<avr/wdt.h>`と`WDT`）、`mcxRCServo`と`mcxPinState`（[それぞれ何のためのものか](docs/bundled_libraries.ja.md)）
- **Ethernet**: どのボードでも公式のEthernetライブラリとWIZnetのW5500のモジュールで、FRDM-MCXN947ではオンボードのEthernetを同梱の`MCXEthernet`で（TLS・IPv6・Wi-Fiは非対応）
- **サードパーティのライブラリ**: `Print`・`Stream`・`Wire`を使うもの（ArduinoJson、LiquidCrystal、Adafruitのセンサーのライブラリなど）

ボードごとに何が使えるか、関数ごとの細かい点と制限は、[API_COMPATIBILITY.md](API_COMPATIBILITY.md)にあります（英語のみ）。

## ドキュメント

- [チュートリアル](TUTORIAL.ja.md)（[英語版](TUTORIAL.md)）— インストールから各ペリフェラルまで、1つずつスケッチで
- [API_COMPATIBILITY.md](API_COMPATIBILITY.md) — APIの対応表。ボードごとの違いと制限も（英語のみ）
- [同梱ライブラリ](docs/bundled_libraries.ja.md) — 同梱ライブラリそれぞれが何のためのものかと、短いスケッチ
- ピン配置: [FRDM-MCXA153](PIN_MAPPING_A153.md)、[FRDM-MCXA156](PIN_MAPPING_A156.md)、[FRDM-MCXN947](PIN_MAPPING_N947.md)、[FRDM-MCXN236](PIN_MAPPING_N236.md)、[FRDM-MCXC444](PIN_MAPPING_C444.md)（英語のみ）
- [APIリファレンス](https://teddokano.github.io/mcx-arduino-core/api/) — Doxygenのクラスリファレンス（[docs/api/](docs/api/index.html)にも同じもの。英語のみ）
- [CHANGELOG.md](CHANGELOG.md) — リリースごとの変更点（英語のみ）
- [llms.txt](https://teddokano.github.io/mcx-arduino-core/llms.txt) — LLMやAIのコーディングツール向けに、これらの文書と、このコアでスケッチを書く前に知っておくことをまとめたもの（英語）
- 標準Arduino APIの先にある上級者向けガイド（英語のみ）:
  [MCUXpresso SDKを直接呼び出す](docs/advanced_sdk_tuning.md)、
  [r01libによるネイティブI3C](docs/advanced_r01lib_i3c.md)、
  [mcxPinStateによるピン所有状況のデバッグ](docs/mcxpinstate_guide.md)
- [新しいボードの移植](docs/porting_a_new_board.md) — このコアにFRDM-MCXボードを追加する手順（英語のみ）

## アーキテクチャ

このパッケージはプリビルドライブラリを使わず、他のArduinoコア（AVR、SAMD、renesas_uno等）と
同じ方式で完全なソースを配布しています:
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
│   │   └── sdk/               #   対応する全チップ共通のNXP MCX SDKドライバファイル
│   ├── libraries/            # 同梱ライブラリ
│   │   ├── EEPROM/            #   AVR互換のEEPROM、オンチップのフラッシュに1KB（本体はここ）
│   │   ├── MCXEthernet/       #   FRDM-MCXN947のオンボードのEthernet、公式のEthernetと同じAPI（本体はここ）
│   │   ├── MsTimer2/          #   MsTimer2と同じAPI、1msの割り込みでNミリ秒ごとに関数を呼ぶ（本体はここ）
│   │   ├── Servo/             #   公式のServoライブラリと同じAPI、どのピンでも（本体はここ）
│   │   ├── TimerOne/          #   TimerOneと同じAPI、Nマイクロ秒ごとに関数を呼ぶ。PWMの関数は無し（本体はここ）
│   │   ├── WDT/               #   UNO R4のWDTと同じAPI、ウォッチドッグ（本体はここ。<avr/wdt.h>はコアにある）
│   │   ├── mcxTicker/         #   ESP32・ESP8266のコアのTickerと同じAPI、いくつもの関数をそれぞれNミリ秒ごとに（本体はここ）
│   │   ├── mcxPinState/       #   ピン所有状況のデバッグ（docs/mcxpinstate_guide.md参照）。
│   │   │                      #   開発は専用リポジトリで行い、リリース時にここへ同期
│   │   └── mcxRCServo/        #   PWMのピンからRCサーボを駆動。同じく同期
│   ├── tools/
│   │   ├── upload.sh         # アップロードスクリプト（LinkServer自動検出）、Windows用はupload.bat
│   │   ├── upload_probe-rs.sh # probe-rsで書き込む（Tools → Upload method）、Windows用は.bat
│   │   ├── gdb-bridge/       # Arduino IDE 2のcortex-debug（OpenOCDを想定）をLinkServerか
│   │   │                     #   probe-rsのgdbserverへ橋渡しし、IDE内デバッグを実現
│   │   └── mcx-discovery/    # MCU-LINKのUSBの製品名にあるボード名から、ポートのボードを
│   │                         #   IDEに知らせる
│   └── variants/
│       └── frdm_mcxa153/     # 対応ボードごとにこのようなディレクトリが1つずつ
│           ├── include/      # ボード固有のヘッダ
│           ├── linker/       # リンカスクリプト
│           ├── svd/          # CMSIS-SVDペリフェラルレジスタ記述子（IDEデバッガの
│           │                 #   Cortex Peripheralsレジスタビュー用）
│           └── src/          # ボード固有のソース: pin_mux、clock_config、board、
│                              #   デバイス起動処理、チップごとに異なるSDKドライバ
└── package_nxp_mcx_index.json
```

全てソース含まれているので、Arduino IDEの「Go to Definition」も通常通り機能します——
`pinMode()`や`Serial`など任意の関数にジャンプすると、ヘッダの宣言だけでなく
実装している実際の`.cpp`に飛びます。

`examples/Arduino_compatible_API/`には機能ごとの単体サンプル（[TUTORIAL.ja.md](TUTORIAL.ja.md)で
辿るもの）が揃っています。少ない書き込み回数でひと通り確認したい場合は
[`examples/release_check/`](examples/release_check)を参照してください。

## ライセンス

MIT License — [LICENSE](LICENSE)を参照。ほかのプロジェクトから取り込んだコードと、インターフェースを合わせたプロジェクトは
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)にまとめてある。

## ArduinoCore-zephyrとの関係

Arduino公式の[ArduinoCore-zephyr](https://github.com/arduino/ArduinoCore-zephyr)は、
FRDM-MCXN947を含む一部のNXP MCXボードに、すでに公式のArduino対応を提供しています。
ただしFRDM-MCXA153だけは対象外で、これは見落としではなく意図的なものです。
mcx-arduino-coreはArduinoとは無関係の独立プロジェクトで、ArduinoCore-zephyrの
アーキテクチャではどうしても収まらないFRDM-MCXA153をカバーする目的で作られました。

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

2つのコアは1つのArduino IDEに一緒に入れられます。ただし、ArduinoCore-zephyrのZephyr Community BoardsのボードはUSBのIDだけでどのMCU-Linkのポートにも当てはまるので、入っているとIDEがボードを自動で選びません。[TUTORIAL.ja.mdのトラブルシューティング](TUTORIAL.ja.md#3-トラブルシューティング)を参照してください。
