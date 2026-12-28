# 人気のライブラリのビルド調査（2026-12-27）

ライブラリマネージャーの人気のライブラリが、このコアでビルドできるかを調べ、コアの不足を直した記録。**確かめたのはビルドだけ**で、部品をつないで動かしてはいない（コアに足したものは、実機の5枚で`test_library_headers`を流した）。

## やり方
- 72本を選んだ: 索引でほかのライブラリから依存されている数の多いものと、入門の作例によく出るもの。依存先も入れ、`--no-deps`で最新版を入れた
- 例は1本につき最大8個、パスの名前がほかのチップ向け（ESP・AVR・SAMDなど）のものを除いて、377個。N947（M33）とC444（M0+）で流した
- 失敗した173個を、同じようにUNO R4 Minima（コア1.6.0）でもビルドした。**R4で通る72個が、コアかライブラリの対応の不足**。残りは、別のライブラリ・設定・部品の選択が要る例で、R4でも通らない
- 例のままでは何も分からないもの（表示器を選ぶ`U8g2`・`GxEPD2`、Wi-Fi前提の`ArduinoHttpClient`・`NTPClient`・`WebSockets`、例の無いCMSIS-DSP）は、使い方を写した短いスケッチを書いた。`timedRead()`と`PRIu32`の不足は、これで初めて見つかった

## 結果

| | 直す前 | 直したあと |
|---|---|---|
| N947 | 210 / 377 | 264 / 377 |
| C444 | 211 / 377 | 257 / 377（失敗した173個だけを流し直した） |
| A153 | 流していない | 261 / 377 |

直す前に通っていて通らなくなったものは無い（N947の全部で確かめた）。全サンプル×5ボード（671件）とCIのライブラリも、5枚とも予定どおり。

### コアで直したもの
| 不足 | 止まっていたもの |
|---|---|
| `B0`〜`B11111111` | LoRa、LedControl、LiquidCrystal I2C |
| `pins_arduino.h`・`wiring_private.h` | Adafruit ILI9341・ST7735/ST7789・TouchScreen |
| `HardwareSerial.h`・`WString.h`・`avr/interrupt.h`（`cli()`・`sei()`だけ） | Firmata・Encoderの途中まで（どちらもほかの理由でまだ通らない） |
| `SPI_HAS_TRANSACTION` | TFT_eSPI。RF24・SSD1306（SPI）は、通ってはいたが、自分のSPIの速さとモードを設定していなかった |
| `StringSumHelper` | Simple FOC |
| `Stream`の`timedRead()`・`timedPeek()` | ArduinoHttpClient |
| `<inttypes.h>`（`PRIu32`） | GxEPD2 |
| `CAN0`・`CAN1`（チップのヘッダーのマクロ）を外す | mcp_can（A156・N947・N236） |
| `compiler.libraries.ldflags`（`precompiled=true`） | bsec2。A153は、FPUもDSP命令も無いM33用の`.a`が無い |
| `.c`から`Arduino.h` | ArduinoModbusのlibmodbus（ほかの理由でまだ通らない） |

### ライブラリの側の対応が要るもの（まだ通らない）
| ライブラリ | 理由 | R4 |
|---|---|---|
| FastLED 3.10.10 | チップごとの送り出しのコードが要る | 通る |
| IRremote 4.7.1 | `IRTimer.hpp`にタイマーのコードが要る | 通る |
| ArduinoRS485 1.1.1 | 既定のDEピンが`A6`。ライブラリは`RS485_DEFAULT_DE_PIN`があればそれを使うので、スケッチでなくコアかビルドの設定で決める必要がある | 通る |
| ArduinoModbus 1.0.9 | 上のRS485と、`fd_set`（`-std=c++20`でnewlibが隠す） | 通らない |
| Encoder 1.4.4、CapacitiveSensor 0.5.1 | ピンを直接読むマクロと、割り込みのピンの一覧に、このコアが無い | 通らない |
| Firmata 2.5.9 | `Boards.h`にボードの定義が要る | 通らない |
| Preferences 2.4.0 | ファイルシステムが要る | 1つは別の理由で失敗 |
| EloquentTinyML 3.0.1 | ESP32用の`tflm_esp32`が要る | 通らない |

### 設定か部品の選択をすれば通るもの
- U8g2、GxEPD2、NTPClient・ArduinoHttpClient・MQTT・WebSockets（公式のEthernetの上）、TFT_eSPI、mcp_can、Simple FOC: 短いスケッチが通った（U8g2・GxEPD2・ArduinoHttpClientは5枚、ほかはN947・C444・A153）
- CMSIS-DSP 5.7.0（128点のFFT）: N947では通る。A153はフラッシュに入らない（54KBあふれる）。C444も通らない（ライブラリのアセンブラのファイルが、M0+に無い命令を使う）
- lvgl 9.6.1: `lv_conf.h`が要る。設定しては試していない
- NewPing: タイマーを使う例は、AVRとTeensyだけ（R4も同じ）

## 残っていること
- [ ] 上流への提案をするか。外に出す作業なので、ユーザーが決める。下書きとパッチは[upstream_proposals/](upstream_proposals/README.md)（2026-12-27。IRremote・Encoder・CapacitiveSensorは、パッチを当てると例が5ボードでビルドできる）
- [x] 直ったライブラリをCI（`.github/third_party/libraries.txt`）に足す。**4本を足した**（2026-12-27、ユーザーが決定）: `LoRa@0.8.0`・`LedControl@1.0.6`（`B101`などの定数）、`mcp_can@1.5.1`（`CAN0`を外したこと）、`DallasTemperature@4.1.0`（同梱の`OneWire`）
  - 例は44個で、今の164個から27%増える。CIでは、外部ライブラリの段（1.0.1の`main`で、ボードごとに96〜218秒）が30〜60秒ほど延びると見込んだ。**手動で流した結果**（2026-12-27、`1da930a`）: 全部成功。この段は173〜409秒、全体は7分16秒（1.0.1の`main`は4〜5分）。見込みより長いのは、このブランチに外部ライブラリの段のccacheがまだ無く、`examples`の段のもので始まったことと、1.0.1のあとにコアと`Keyboard`などの例も増えたことを含むため。4本だけの分は分けて測っていない。この段が走るのは`main`・タグ・手動のときだけで、普段のpushは変わらない
  - 5ボードで流して、通らないのは`ESP-WebServer`（ESP8266用）と`CAN_sleep`（`avr/sleep.h`）の2つ。`expected_failures.txt`に書き、`.github/sizes/`に残りの42個の基準を入れた
  - 表示器のもの（Adafruit GFX・SSD1306・ST7735、24個）は、1個に時間がかかるわりに、守りたいヘッダーは`test_library_headers`が毎回見ているので外した
- [ ] RS485の既定のピンをコアで決めるか
- [x] I2Cの表示器での確認（2026-12-29、秋月の112031、0.96インチ128×64、SSD1315、`0x3C`、`D18`・`D19`、3.3V）。Adafruit SSD1306 2.5.18（GFX 2.0.1、BusIO 1.17.4）とU8g2 2.36.19が、5枚とも正しく表示した（ユーザーの目視）。1画面を送る時間（400kHz）:

  | 基板 | Adafruit SSD1306 | U8g2 | U8g2、`setClock()`を直したあと |
  |---|---|---|---|
  | A153 | 26.6ms | 36.1ms | 測っていない |
  | A156 | 26.6ms | 36.2ms | 測っていない |
  | N236 | 26.9ms | 51.0ms | 測っていない |
  | N947 | 26.8ms | 50.9ms | 28.2ms |
  | C444 | 28.4ms | 61.9ms | 30.3ms |

  - U8g2は1画面で64回`Wire.setClock()`を呼ぶ。C444はSDKが毎回すべての分周を試す（495us）。N947は、AdafruitのBusIOが`setWireTimeout()`を入れたあと、`wait_bus_idle()`の待ちが入る（約0.35ms。タイムアウトなしなら2.4usで、U8g2の1画面も28.3ms）。同じ速さなら何もせず戻るようにした（`TwoWire::setClock()`。I3Cの`Wire1`は除く）
  - 直したあと、速さの切り替え（`begin()`のやり直し、`end()`、タイムアウトのオンオフを挟む13項目）がN947とC444で、`test_Wire_target_self`がN947で`ALL OK`。タイムアウトのあとの復帰は`release_check/14`（ジャンパが要る）で見る
  - ビルドの警告`"pgm_read_byte" redefined`は、Adafruitの`.cpp`が`Arduino.h`より先に自分で定義するため。意味は同じで、害はない
  - 上の表は1.1.0-dev。**リリース版の1.0.1でも、5枚とも実機で両方とも正しく表示した**（2026-12-29、ユーザーの目視）。1画面を送る時間（Adafruit／U8g2）は、A153 26.6／36.0ms、A156 26.6／36.2ms、N947 26.8／50.9ms、N236 26.9／51.0ms、C444 28.4／61.9msで、`setClock()`を直す前の1.1.0-devと同じ
- [ ] SPIの表示器での確認（`SPI_HAS_TRANSACTION`の確認を兼ねる）
