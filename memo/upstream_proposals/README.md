# ほかのライブラリへの提案の下書き（2026-12-27）

[ビルド調査](../library_survey.md)で「ライブラリの側の対応が要る」と分かったものへの、PRとIssueの下書き。**OneWireだけ出した**（2026-12-29、PaulStoffregen/OneWire#169）。ほかは出していない。出すかどうかと、出す文は、ユーザーが決める。

## まとめ

| 相手 | 形 | 用意したもの | 出す前に要ること | おすすめ |
|---|---|---|---|---|
| OneWire 2.3.8 | PR | 同梱のコピーの分岐 | — | **出した**（2026-12-29、PaulStoffregen/OneWire#169） |
| Encoder 1.4.4 | PR | [Encoder.patch](Encoder.patch) | ロータリーエンコーダーでの確認 | 部品があれば出す |
| CapacitiveSensor 0.5.1 | PR | [CapacitiveSensor.patch](CapacitiveSensor.patch) | 1MΩ前後の抵抗と電極での確認 | 部品があれば出す |
| IRremote 4.7.1 | PR | [IRremote.patch](IRremote.patch) | 赤外線の受信モジュールでの確認 | 部品があれば出す |
| FastLED 3.10.10 | Issue | 文だけ | — | 1.1.0のあとで、受け入れるかを先に聞く |
| Firmata 2.5.9 | — | — | — | 今は出さない |
| ArduinoRS485 1.1.1 | — | — | — | 今は出さない |

- **確かめたのはビルドだけ**。Encoder・CapacitiveSensor・IRremoteは、パッチを当てると、例の11個が5ボードとも通る（55件）。実物では動かしていない。動くかを確かめずに出すと、相手に壊れたコードを渡すことになるので、部品での確認を先にする
- パッチは、ライブラリマネージャーの版に当てたもの。4つとも、`master`にそのあとの変更がある（2026-12-27: OneWire 4、Encoder 3、CapacitiveSensor 25、IRremote 7コミット）。出すときに当て直す
- 判定には`ARDUINO_ARCH_MCX`を使う。ボードが増えても直さなくてよい
- 使う人が`mcx-arduino-core`の1.0.1でも動くかは、出す前に確かめる（下のパッチが使う`digitalPinToPort()`などと`TimerOne`は、1.0.1にもある）
- Paul Stoffregen氏の3つは、開いたままのPRが多い（OneWire 26、Encoder 16、CapacitiveSensor 4）。取り込まれるまで長くかかると見ておく

## OneWire

`hardware/nxp/mcx/libraries/OneWire/util/`の2ファイルにある`ARDUINO_ARCH_MCX`の分岐を、そのまま出す。取り込まれて版が出たら、同梱の中身をその版に置き換える（同梱は続ける。2026-12-29にユーザーが決定）。下は出した文。

> **Add support for NXP FRDM-MCX boards (mcx-arduino-core)**
>
> This adds direct GPIO access for five NXP boards: FRDM-MCXA153, FRDM-MCXA156, FRDM-MCXN236, FRDM-MCXN947 (Cortex-M33) and FRDM-MCXC444 (Cortex-M0+), on the [mcx-arduino-core](https://github.com/teddokano/mcx-arduino-core) board package, which I maintain.
>
> The library builds without this, through `pinMode()` and `digitalWrite()`, but `pinMode()` is slow on this core: a bit is sampled 17 to 32us after the start of the read slot, depending on the board, and a slave only has to hold it for 15us. Parts that hold it longer still work (my two DS18B20 do, even on the slowest of the boards), but that is outside the specification. With this change it is sampled 13.4 to 14.8us after the start on all five boards (the longest of 1000 reads, interrupts off).
>
> `delayMicroseconds()` is replaced inside the library for this architecture only, as is already done for the RP2040: its call overhead alone took the Cortex-M0+ board past 15us.
>
> Everything is inside `#elif defined(ARDUINO_ARCH_MCX)`, so nothing changes for other boards.
>
> Tested on each of the five boards with two DS18B20 on one line (3.3V, one 4.7kohm pull-up, external power): search, ROM and scratchpad CRCs, and 20 readings of each sensor. Also with DallasTemperature 4.1.0, at 9 and 12 bits. Those runs used this code on 2.3.8 with the development version of the core. This branch, on the current master, was run with the released core (1.0.1) and both sensors on FRDM-MCXC444, which has the least time to spare, and the library's three examples and the tests build for all five boards. Parasite power was not tested.

## Encoder

> **Add support for NXP FRDM-MCX boards (mcx-arduino-core)**
>
> This adds the NXP FRDM-MCXA153, MCXA156, MCXN236, MCXN947 and MCXC444 boards, on the [mcx-arduino-core](https://github.com/teddokano/mcx-arduino-core) board package. Without it the library stops at "Interrupts are unknown for this board".
>
> All of D0-D13, D18, D19 and A0-A5 (pins 0-21) have an interrupt, but for eight pins on FRDM-MCXC444, whose ports have none. Those are left out of the list, so `Encoder` polls them, as it does on other boards.
>
> Tested with: （エンコーダーでの結果をここに書く）

確かめること: 割り込みのあるピン2本、C444で割り込みの無いピンを1本混ぜた場合、速く回したときの数え落とし。

## CapacitiveSensor

> **Add support for NXP FRDM-MCX boards (mcx-arduino-core)**
>
> This adds the register access macros for the NXP FRDM-MCXA153, MCXA156, MCXN236, MCXN947 and MCXC444 boards, on the [mcx-arduino-core](https://github.com/teddokano/mcx-arduino-core) board package. The five have the same GPIO register layout.
>
> Tested with: （電極での結果をここに書く）

確かめること: 触ったときと離したときの値の差。このコアの`pinMode()`のあと、向きをレジスタで切り替えても入力が読めるか（A156は入力バッファが切れていることがある）。IDEの`p13_TouchSensorLamp`が使うライブラリでもある。

## IRremote

> **Add support for NXP FRDM-MCX boards (mcx-arduino-core)**
>
> This adds receiving, and sending with the software PWM, on the NXP FRDM-MCXA153, MCXA156, MCXN236, MCXN947 and MCXC444 boards, on the [mcx-arduino-core](https://github.com/teddokano/mcx-arduino-core) board package. Without it the build stops at "no timer functions implemented for this CPU / board".
>
> The 50us interrupt comes from the `TimerOne` library that is part of that board package, so nothing else has to be installed. A sketch that uses `TimerOne` itself can't receive at the same time. `SEND_PWM_BY_TIMER` is not implemented.
>
> Tested with: （受信・送信の結果をここに書く）

確かめること: 受信（`SimpleReceiver`）、送信のキャリアの周波数（ソフトウェアのPWM。C444が一番きびしい）、受信中の`Serial`の出力。

## FastLED

PRではなく、先に聞く。チップごとのディレクトリ（`src/platforms/arm/`の下。UNO R4の分は780行）が要り、LEDの信号の幅を5ボードで測る作業もあるため。このコアの利用者は、今は`Adafruit NeoPixel`でWS2812を光らせられる。

> **Would you take a port to the NXP MCX microcontrollers (FRDM-MCXA153, MCXN947, ...)?**
>
> I maintain [mcx-arduino-core](https://github.com/teddokano/mcx-arduino-core), an Arduino board package for five NXP boards: FRDM-MCXA153, MCXA156, MCXN236, MCXN947 (Cortex-M33, 96 to 150MHz) and MCXC444 (Cortex-M0+, 48MHz). FastLED 3.10.10 doesn't build there yet, as the platform is unknown to it.
>
> Before writing one: would you take such a port, and would you rather have the four Cortex-M33 boards first? I would start from the `renesas` port (bit-banged with the DWT cycle counter) and check the waveforms with a logic analyzer. The package defines `ARDUINO_ARCH_MCX`.

## 出さないもの
- **Firmata**: ボードの定義は書けるが、`analogRead()`のできるピンがボードごとに違い、5つの定義が要る。使う人（ScratchやJohnny-Fiveなど）からの要望が来てからでよい
- **ArduinoRS485**: ライブラリの側に、`RS485_DEFAULT_DE_PIN`をコアで決める道がもうある。直すとしたらこのコアで、既定のピンをどうするかはユーザーが決める
- **ArduinoModbus**: 上のRS485と、`fd_set`の2つで止まる。UNO R4でも通らない
