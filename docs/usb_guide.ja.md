# USBガイド: キーボード・MIDI・USBドライブになる

ボードには、書き込みに使うMCU-Link USBのほかに、もう1つUSBコネクタがあります。MCU自身のUSBで、ボードをシリアルポート・キーボード・マウス・MIDI機器・USBドライブとしてパソコンに見せられます。[入門チュートリアル](../TUTORIAL.ja.md)を終えていれば、どれからでも試せます。

English version → [usb_guide.md](usb_guide.md)

| やりたいこと | 節 |
|---|---|
| シリアルポートをもう1つ使う | [`SerialUSB`](#mcu自身のusbのシリアルポート-serialusb) |
| ボタンで文字を打つ、マウスを動かす | [キーボードとマウス](#usbのキーボードやマウスにする) |
| 楽器アプリを鳴らす | [MIDI](#usbのmidi機器にする) |
| 測った値をファイルにして、パソコンで開く | [USBドライブ](#スケッチのファイルをusbドライブで渡す) |

**どれにも、データ通信対応のUSB-Cケーブルがもう1本要ります。** つなぐのは<b>"MCU USB"</b>と書いてあるコネクタで、USBコネクタを上にして置くと左側です。

| ボード | MCU USBのコネクタ |
|---|---|
| FRDM-MCXA153 | J8 |
| FRDM-MCXA156 | J23 |
| FRDM-MCXN947 | J11 |
| FRDM-MCXN236 | J11 |
| FRDM-MCXC444 | J12 |

書き込みはこれまでどおりMCU-Link USBから行うので、そちらのケーブルも挿したままにします。うまくいかないときは、[困ったとき](troubleshooting.ja.md)を見てください。

## MCU自身のUSBのシリアルポート: `SerialUSB`

**用意するもの**: データ通信対応のUSB-Cケーブルをもう1本。<b>"MCU USB"</b>のコネクタとパソコンをつなぎます。書き込みはこれまでどおりMCU-Link USBから行うので、そちらのケーブルも挿したままにします。

`SerialUSB`は、Arduino Zeroと同じく、MCU自身のUSBに出るもう1つのシリアルポートです。関数は`Serial`と同じです。`Serial`はMCU-Link USBのままなので、データとメッセージを別々のポートに分けられます。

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

## USBのキーボードやマウスにする

**用意するもの**: [`SerialUSB`](#mcu自身のusbのシリアルポート-serialusb)と同じ2本目のケーブル（<b>"MCU USB"</b>のコネクタにつなぎます）と、Arduinoの`Keyboard`ライブラリ。<b>Tools → Manage Libraries...</b>で`Keyboard`を検索して入れます。マウスにするときは`Mouse`を入れます。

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

## USBのMIDI機器にする

**用意するもの**: [`SerialUSB`](#mcu自身のusbのシリアルポート-serialusb)と同じ2本目のケーブル（<b>"MCU USB"</b>のコネクタにつなぎます）。`MIDIUSB`ライブラリはmcx-arduino-coreに付いているので、何も入れる必要はありません。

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
- Arduinoの公式の`MIDIUSB`ライブラリと同じ使い方なので、そのライブラリ向けのスケッチもビルドできます。`SerialUSB`や、上の`Keyboard`・`Mouse`も、同じスケッチで、同じケーブルのまま使えます。

## スケッチのファイルをUSBドライブで渡す

**用意するもの**: [`SerialUSB`](#mcu自身のusbのシリアルポート-serialusb)と同じ2本目のケーブル（<b>"MCU USB"</b>のコネクタにつなぎます）。`UsbDrive`ライブラリはmcx-arduino-coreに付いています。FRDM-MCXA153にはドライブに使えるフラッシュの余りがないので、SDカードのモジュールが要ります。配線と、書き足す2行は、[UsbDriveガイド](usb_drive_guide.ja.md#実験的-sdカード)にあります。

> **FRDM-MCXN236では**: `A2`を使うにはR67を外す必要があります（[PIN_MAPPING_N236.md](../PIN_MAPPING_N236.md)を参照）。外していないときは、下の例の`A2`を`A0`に変えてください。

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
- 残りは[UsbDriveガイド](usb_drive_guide.ja.md)にあります。ボードごとのドライブの大きさ、すべての関数、書き込みの回数の目安、SDカード、困ったときのことを書いています。
