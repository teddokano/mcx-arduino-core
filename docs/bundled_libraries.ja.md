# 同梱ライブラリ

[English](bundled_libraries.md) | 日本語

mcx-arduino-coreには14個のライブラリが付いています。ボードのパッケージと一緒に入るので、
ライブラリマネージャーで足すものはありません。ヘッダーを`#include`すれば使えます。この
案内は[チュートリアル](../TUTORIAL.ja.md)の続きです。それぞれのライブラリが何のためのもの
かと、短いスケッチ、このボードで知っておくことを書きます。APIの全体は
[API_COMPATIBILITY.md](../API_COMPATIBILITY.md)と各ライブラリのREADMEにあり、作例はどれも
IDEの**File → Examples**の、ライブラリの名前の下にあります（そこに並ぶ`mcxBoardCheck`は、
[ボードを試すスケッチ](troubleshooting.ja.md#ボードが動くか確かめる)だけのものです）。

`Servo`・`SoftwareSerial`・`OneWire`・`MsTimer2`・`TimerOne`・`WDT`は、UNO R3・R4向けのスケッチが使っているライブラリと同じ名前・
同じインターフェースなので、そのスケッチはそのままビルドできます。同じ名前のライブラリを
ライブラリマネージャーで入れていても、ビルドはこのボード向けに書いた同梱のほうを選びます。

## どれを使うか

| したいこと | ライブラリ | ヘッダー |
|---|---|---|
| 一定時間ごとに関数を呼ぶ（いくつでも）、または一定時間のあとに1回呼ぶ | `mcxTicker` | `<mcxTicker.h>` |
| AVRのMsTimer2のスケッチのように、1つの関数を数ミリ秒ごとに呼ぶ | `MsTimer2` | `<MsTimer2.h>` |
| 1つの関数を1ミリ秒より細かい周期で呼ぶ | `TimerOne` | `<TimerOne.h>` |
| ホビー用のRCサーボを、どのデジタルピンからでも動かす | `Servo` | `<Servo.h>` |
| SG90や連続回転のFS90Rを、角度や速さで動かす | `mcxRCServo` | `<SG90.h>`、`<FS90R.h>` |
| 設定や回数を、リセットや書き込みをまたいで残す | `EEPROM` | `<EEPROM.h>` |
| シリアルの機器を、好きな2本のピンでつなぐ（UNO R3と同じ） | `SoftwareSerial` | `<SoftwareSerial.h>` |
| 温度センサーのDS18B20など、1-Wireの部品を読む | `OneWire` | `<OneWire.h>` |
| FRDM-MCXN947のオンボードのEthernetを使う | `MCXEthernet` | `<MCXEthernet.h>` |
| スケッチが止まったらボードをリセットする（UNO R4のWDTライブラリと同じ） | `WDT` | `<WDT.h>` |
| ボードをUSBのキーボードやマウスにする（公式の`Keyboard`・`Mouse`ライブラリで） | `HID` | `<Keyboard.h>`、`<Mouse.h>` |
| ボードをUSBのMIDI機器にする | `MIDIUSB` | `<MIDIUSB.h>` |
| ファイルを置き、USBドライブとしてパソコンに渡す | `UsbDrive` | `<UsbDrive.h>` |
| 2つの機能が1本のピンを取り合うとき、何がピンを持っているかを調べる | `mcxPinState` | `<PinState.h>` |

## タイマーで関数を呼ぶ

3つのタイマーのライブラリは、スケッチの関数を割り込みから呼びます。その関数は`loop()`の
どこにでも割り込むので、短くしておきます。フラグを立てる、数える、ピンを切り替える、
くらいにして、時間のかかること（たくさんの表示、`delay()`、センサーとのやりとり）は
`loop()`に任せます。両方から使う変数は`volatile`にします。関数はいちばん低い割り込みの
優先度で動くので、その間も`Serial`やほかの割り込みは動きます。

### `mcxTicker`: いくつでも

`mcxTicker`のオブジェクトは、それぞれ自分の関数を、一定時間ごと（`attach()`は秒、
`attach_ms()`はミリ秒）か、一定時間のあとに1回（`once()`、`once_ms()`）呼びます。
オブジェクトは必要なだけ作れます:

```cpp
#include <Arduino.h>
#include <mcxTicker.h>

mcxTicker blinker;
mcxTicker reporter;
volatile bool report_due = false;

void blink() {
  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
}

void report() {
  report_due = true;  // printing is left to loop()
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  blinker.attach_ms(250, blink);
  reporter.attach(2.0, report);
}

void loop() {
  if (report_due) {
    report_due = false;
    Serial.println(millis());
  }
}
```

コアの1msの刻み（`millis()`が数えるもの）で動くので、タイマーもピンも使わず、時間は
ミリ秒単位です。`detach()`で止め、`active()`でまだ呼ぶかが分かります。どのメソッドにも、
関数に引数を1つ渡す形があります（`blinker.attach_ms(250, toggle, LEDR)`は`toggle(LEDR)`を
呼ぶ）。ESP32・ESP8266のコアの`Ticker`と同じインターフェースで、クラスの名前が
`mcxTicker`です。それらのスケッチは、`#include`とクラスの名前を替えれば動きます。
作例: `Blink`、`ArgumentAndOnce`。

### `MsTimer2`: 1つの関数を、決まったミリ秒ごとに

```cpp
#include <Arduino.h>
#include <MsTimer2.h>

void blink() {
  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  MsTimer2::set(500, blink);  // every 500 ms
  MsTimer2::start();
}

void loop() {
}
```

AVRのMsTimer2ライブラリと同じインターフェースで、`mcxTicker`と同じ1msの刻みで動くので、
これもタイマーもピンも使いません。UNO向けのスケッチが使っているときに使います。新しく
書くスケッチなら、`mcxTicker`が同じことをもっと自由にできます。作例: `BlinkEvery500ms`と、
1つのタイマーでいくつもの周期を作る`MultipleTickers`。

### `TimerOne`: 1つの関数を、決まったマイクロ秒ごとに

```cpp
#include <Arduino.h>
#include <TimerOne.h>

void blink() {
  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Timer1.initialize(150000);  // every 150000 us
  Timer1.attachInterrupt(blink);
}

void loop() {
}
```

AVRのTimerOneライブラリと同じインターフェースで、1ミリ秒より細かい周期や、ミリ秒の
整数でない周期に使います。MCXのボードではCTIMER1、FRDM-MCXC444ではPITのチャネル1を
使います。PWMの関数（`pwm()`、`setPwmDuty()`、`disablePwm()`）は無く、使うとビルドが
止まります。代わりに`analogWrite()`と`analogWriteFrequency()`を使います。作例:
`BlinkEvery150ms`。

## サーボ

### `Servo`: 公式のライブラリと同じインターフェース

```cpp
#include <Arduino.h>
#include <Servo.h>

Servo servo;

void setup() {
  servo.attach(D9);
}

void loop() {
  servo.write(0);    // degrees, 0 to 180
  delay(1000);
  servo.write(180);
  delay(1000);
}
```

どのデジタルピンでも使え、サーボは12個まで。PWMのピンではPWMのハードウェアがパルスを
作るので、クロックどおりにぶれません。ほかのピンでは、公式のライブラリがUNOでするように
タイマーの割り込みがピンを上げ下げするので、ほかの割り込みでパルスの端が数マイクロ秒
ずれることがあります。どのピンにPWMがあるかは、ボードごとのピン配置
（`PIN_MAPPING_*.md`）にあります。PWMのピンの、同じFlexPWMのサブモジュールの相方のピンは、
`analogWrite()`するとサーボと同じ50Hzになります。ほかのピンに使うタイマーはCTIMER2
（FRDM-MCXN947では`MCXEthernet`がCTIMER2を使うのでCTIMER3）、FRDM-MCXC444ではTPM2で、
同じようなピンの`analogWrite()`も使います。両方を同時に使えます。作例: `Sweep`と、`A2`の
ポテンショメータに合わせて動く`Knob`。

SG90より大きいサーボや、いくつも同時に動かすときは、サーボを別の5Vの電源から動かし、
GNDをボードとつなぎます。動き出すサーボは、ボードのUSBが出せるより多くの電流を引くことが
あります。

### `mcxRCServo`: SG90とFS90R

```cpp
#include <Arduino.h>
#include <SG90.h>

#if defined(FRDM_MCXC444)
#define SERVO_PIN D3  // FRDM-MCXC444 has no PWM0
#else
#define SERVO_PIN PWM0
#endif

SG90 servo(SERVO_PIN);

void setup() {
  servo.range(-90, 90);  // work in degrees, centered on 0
}

void loop() {
  servo.position(90);
  delay(500);
  servo.position(-90);
  delay(500);
}
```

2種類のサーボのクラスで、それぞれデータシートのパルスの幅を持っています。`SG90`
（角度）と`FS90R`（連続回転。`speed(-1.0 ... 1.0)`と`stop()`）。PWMのピンが要り、そのピンの
FlexPWMのサブモジュール（FRDM-MCXC444ではTPM）を50Hzにします。ボードごとのピンは
[README](../hardware/nxp/mcx/libraries/mcxRCServo/README.ja.md)にあります。作例:
`SG90_basic`、`SG90_moves`、`FS90R_rotate`。

## `EEPROM`: リセットしても消えないデータ

AVRのEEPROMライブラリと同じインターフェース（`read()`、`write()`、`update()`、`get()`、
`put()`、`EEPROM[i]`）の1024バイトで、オンチップのフラッシュの最後に置かれ、リセット・
電源の入れ直し・書き込みをまたいで残ります。
[作例集](more_sketches.ja.md#リセットしても消えないデータ-eeprom)に、ボードが起動した回数を
数えるスケッチがあります。書き込みにかかる時間は
[API_COMPATIBILITY](../API_COMPATIBILITY.md#eeprom)（英語）にあります。書くのは何かが変わったときにして、
`loop()`のたびには書きません。作例: `EEPROM_settings`。

## `SoftwareSerial`: 好きな2本のピンでシリアル通信

AVRのボードに付いてくるライブラリと同じインターフェースです。それを使って書かれたスケッチを
動かすときや、シリアルの機器をボードのポートの数より多くつなぐときに使います。`Serial1`が
空いていれば、そちらを使ってください。ハードウェアなので、スケッチが忙しくても取りこぼしません。

```cpp
#include <Arduino.h>
#include <SoftwareSerial.h>

SoftwareSerial device(10, 11);  // RX, TX

void setup() {
  Serial.begin(115200);
  device.begin(9600);
}

void loop() {
  if (device.available())
    Serial.write(device.read());
  if (Serial.available())
    device.write(Serial.read());
}
```

機器のTXを`D10`に、RXを`D11`に、GNDをGNDにつなぎます。**ピンに入れてよいのは3.3Vまで**です。
5Vで送ってくる機器には、`D10`にレベル変換か分圧が要ります。

- **速さ**: 19200までは、どのボードでも、`Servo`、`tone()`、PWMの無いピンの`analogWrite()`と同時に使えます。
  38400も、それらを同時に使わなければ使えます。それより速いときは`Serial1`を使ってください
- **RXのピン**: どのデジタルピンでも使えます。ただしFRDM-MCXC444の`D6`・`D7`・`D18`・`D19`・`A0`〜`A3`には
  割り込みが無く、`begin()`がメッセージを出してスケッチを止めます
- UNO R3と同じく、受信できるのは一度に1つの`SoftwareSerial`だけで、最後に`begin()`か`listen()`を
  呼んだものです。読むまでに63バイトまでたまり、それより多く来たことは`overflow()`で分かります
- UNO R3と違い、送信中も割り込みは止まりません。`millis()`は遅れず、送りながら受信もできます
- 割り込みが止まっている間に届いたものは、消えたり化けたりします。`EEPROM`や`UsbDrive`に書いている間、
  NeoPixelのテープに送っている間などです
- データ8ビット、パリティなし、ストップ1ビットだけです

作例: `SoftwareSerialExample`。

## `OneWire`: DS18B20などの1-Wireの部品

Paul StoffregenさんたちのOneWireライブラリに、このボード向けのコードを足したものです。ライブラリ
マネージャーのものは、ビルドはできても、このボードではビットを読むのが1-Wireの規格より遅く、読めるか
どうかがセンサーしだいになります。
DallasTemperatureなど、OneWireを使うライブラリも、この同梱のほうを使います。

センサーのVDDは`3V3`（5Vではありません。ピンは3.3Vです）、GNDはGND、DQはデジタルピンにつなぎ、DQと
`3V3`の間に4.7kΩの抵抗を入れます。次のスケッチは、線につながっている部品のROMコードを表示します:

```cpp
#include <Arduino.h>
#include <OneWire.h>

OneWire line(2);

void setup() {
  Serial.begin(115200);
}

void loop() {
  uint8_t rom[8];

  while (line.search(rom)) {
    for (int i = 0; i < 8; i++)
      Serial.printf("%02X ", rom[i]);
    Serial.println();
  }
  line.reset_search();
  delay(1000);
}
```

1ビットごとに、最長で約70µsのあいだ割り込みを止めます。

作例: `DS18x20_Temperature`（ピンは10番なので、つないだピンに直す）。

## `MCXEthernet`: FRDM-MCXN947のオンボードのEthernet

公式のEthernetライブラリのクラス（`Ethernet`、`EthernetClient`、`EthernetServer`、
`EthernetUDP`）を、ボードのRJ45のコネクタでlwIPを通して使います。`<Ethernet.h>`の代わりに
`#include <MCXEthernet.h>`と書けば、公式のライブラリ向けのスケッチの残りはそのままです。
FRDM-MCXN947だけです。5つのどのボードでも、公式のEthernetライブラリとWIZnetのW5500の
モジュールでもEthernetを使えます。
[作例集](more_sketches.ja.md#ethernet)から始め、対応していること・いないこと（TLS、IPv6、
Wi-Fiは無い）はライブラリの[README](../hardware/nxp/mcx/libraries/MCXEthernet/README.md)
（英語）にあります。作例: `DhcpAddress_N947`、`WebServerLed_N947`、`UdpEcho_N947`、
`HttpGet_N947`、`NtpClock_N947`、`WebTemperature_N947`、`WebButtonsRgb_N947`、
`WebTemperatureGraph_N947`、`WebColorPicker_N947`。

## `WDT`: スケッチが止まったらボードをリセットする

ウォッチドッグです。UNO R4のWDTライブラリと同じインターフェースで、`WDT.begin(ms)`で始め、
スケッチはそれより短い間隔で`WDT.refresh()`を呼びます。呼ばれなくなると、ボードがリセット
されます。UNO R3向けのスケッチが使うavr-libcの`<avr/wdt.h>`（`wdt_enable(WDTO_2S)`、
`wdt_reset()`、`MCUSR & _BV(WDRF)`）もコアにあり、同じウォッチドッグで動きます。

```cpp
#include <Arduino.h>
#include <WDT.h>

void setup() {
  WDT.begin(2000);  // 2秒
}

void loop() {
  WDT.refresh();
  // ... 2秒かかってはいけない処理 ...
}
```

UNO R4と同じく、一度始めると止められません。動いている間は、`panic()`（とHardFault）は
メッセージを出したあとウォッチドッグのリセットで終わります。デバッガでボードを止めている間は
数えません。FRDM-MCXC444では、これを使うスケッチが割り込みを1秒以上止めると、リセット
されます。詳しくは[API_COMPATIBILITY.md](../API_COMPATIBILITY.md#watchdog)にあります。
作例: `WatchdogRefresh`。

## `mcxPinState`: このピンを持っているのは何か

2つの機能が同じピンを使おうとしたときや、設定したとおりにピンが動かなくなったときに、
ピンごとの設定とピンを持っているオブジェクトの種類、それに`Serial`・`Wire`・`SPI`の
それぞれがどのピンにいるかを表示します:

```cpp
#include <Arduino.h>
#include <PinState.h>

PinState pins;  // tracking starts when this is made

void setup() {
  Serial.begin(115200);
  while (!Serial)
    ;
  pinMode(LED_BUILTIN, OUTPUT);
  Wire.begin();
  pins.print();  // the pins, then the instances
}

void loop() {
}
```

デバッグのための道具で、仕上げたスケッチに残すものではありません。表と取り合いの
読み方は[mcxPinStateのガイド](advanced/mcxpinstate_guide.md)（英語）にあります。作例:
`BasicPinDump`、`ConflictDemo`、`PullModeCheck`、`MultiPeripheralDump`、
`CombinedPeripheralsAudit`。

## `HID`: KeyboardとMouseのライブラリのために

Arduinoの`Keyboard`・`Mouse`ライブラリが、コアに必要とするものです。これを`#include`する
必要はありません。ライブラリマネージャーで`Keyboard`か`Mouse`を入れれば、ビルドのときに
自動で使われます。ボードは、MCU USBのコネクタで、`SerialUSB`と同時にキーボードやマウスに
なります。スケッチと知っておくことは
[USBガイド](usb_guide.ja.md#usbのキーボードやマウスにする)にあります。

## `MIDIUSB`: USBのMIDI

Arduinoの`MIDIUSB`ライブラリと同じインターフェースで、音やコントロールの情報を、パソコンの
ソフトウェアとやり取りします。ボードは、MCU USBのコネクタで、`SerialUSB`と同時にMIDI機器に
なります（`Keyboard`・`Mouse`も同じスケッチで使えます）。公式のライブラリを入れる必要は
ありません。入っていても、ビルドではこちらが使われます。スケッチは
[USBガイド](usb_guide.ja.md#usbのmidi機器にする)にあります。作例: `PlayScale`、
`ReceiveNotes`。

## `UsbDrive`: ファイルと、USBドライブ

ボードのフラッシュ（114〜912 KB）に置くファイルです。スケッチが読み書きし
（`UsbDrive.open("/log.csv", "a")`で`Stream`が返ります）、`UsbDrive.begin()`を呼ぶと、MCU USBの
コネクタで、`SerialUSB`と同時にUSBドライブとしてパソコンに見えます。書けるのは片方ずつで、
パソコンが取り出すまではパソコンのものです。FRDM-MCXA153には場所が無いので、SDカードを使います。
最初のスケッチは[USBガイド](usb_guide.ja.md#スケッチのファイルをusbドライブで渡す)に、
残りは全部[UsbDriveガイド](usb_drive_guide.ja.md)にあります。SDカードと自作のメディアは実験的な
機能です。作例: `FileForPC`、`LogAndShow`、`SDCard`、`OwnMedium`。

## どの機能がどのタイマーを使うか

同じタイマーを使う2つの機能は、同時には動きません。同梱のライブラリとコアは、どれも
タイマーがぶつからないようにしてあります:

| 機能 | MCXのボード | FRDM-MCXC444 |
|---|---|---|
| `millis()`、`delay()`、`MsTimer2`、`mcxTicker`、`UsbDrive`、`SoftwareSerial` | SysTick | SysTick |
| `tone()` | CTIMER0 | PITのチャネル0 |
| `TimerOne` | CTIMER1 | PITのチャネル1 |
| PWMの無いピンの`analogWrite()`と`Servo`（同時に使える） | CTIMER2（FRDM-MCXN947はCTIMER3） | TPM2 |
| `MCXEthernet`（FRDM-MCXN947） | CTIMER2 | — |
| `analogWrite()`、PWMのピンの`Servo`・`mcxRCServo` | FlexPWM | TPM0、TPM1 |

## 関連する文書

- [API_COMPATIBILITY.md](../API_COMPATIBILITY.md): これらのライブラリのすべての関数と対応状況
- [作例集](more_sketches.ja.md): このボードでのArduinoの関数を、機能ごとの短いスケッチで
- リポジトリの直下の`PIN_MAPPING_*.md`: ボードごとのピンと、PWMのあるピン
