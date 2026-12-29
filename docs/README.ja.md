# どこに何があるか

[English](README.md)

初めての方は、最初の表だけで十分です。ほかは、必要になったときに見てください。

## 🌱 はじめての方へ: [`beginner/`](beginner)

| | |
|---|---|
| [MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja) | ボードがなくても、ブラウザーで試せます |
| 動画 | [紹介](https://youtu.be/xpF3iPea3Yk)（1分）、[入門](https://youtu.be/ByjYE5n3A0k)（6分）、[9つの作例](https://youtu.be/opG_TXLK_rw)（3分） |
| [はじめてのコード](beginner/first_code.ja.md) | スケッチの読み方と書き方 |
| [ボードと部品の選び方、配線の基本](beginner/parts_and_wiring.ja.md) | 何を買うか、ブレッドボードのしくみ、最初のLED |
| [入門チュートリアル](../TUTORIAL.ja.md) | インストールから、本物のボードで動かすまで |
| [小さな作品集](beginner/projects.ja.md) | 少しずつ作る、5つの課題 |

## 🔧 ふだん使う

| | |
|---|---|
| [作例集](more_sketches.ja.md) | 機能ごとのスケッチと配線図 |
| [USBガイド](usb_guide.ja.md) | キーボード・MIDI機器・USBドライブにする。ドライブの詳しい説明は[UsbDriveガイド](usb_drive_guide.ja.md) |
| [同梱ライブラリ](bundled_libraries.ja.md) | サーボ、タイマー、`EEPROM`など |
| [Arduino UNOから来た方へ](coming_from_uno.ja.md) | UNOと違う所 |
| [困ったとき](troubleshooting.ja.md) | 症状ごとの直し方 |

関数ごとの対応は[API_COMPATIBILITY.md](../API_COMPATIBILITY.md)、クラスの説明は[APIリファレンス](https://teddokano.github.io/mcx-arduino-core/api/)にあります（どちらも英語）。

## 🚀 標準のArduino APIの先へ: [`advanced/`](advanced)

どれも英語です。

| | |
|---|---|
| [MCUXpresso SDKを直接呼び出す](advanced/advanced_sdk_tuning.md) | 周辺機能を自分で設定する |
| [r01libによるネイティブI3C](advanced/advanced_r01lib_i3c.md) | I3Cのセンサーと通信する |
| [ピン所有状況のデバッグ](advanced/mcxpinstate_guide.md) | どの機能がどのピンを使っているかを見る |
| [新しいボードの移植](advanced/porting_a_new_board.md) | このコアに、FRDM-MCXボードを追加する |

## 📁 そのほかのファイル

このコアを開発するためのものです。使うだけなら、見なくて大丈夫です。

- [`dev_notes/`](dev_notes)と[DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md): 開発のメモと記録
- [Let the Elves See the Shoes](let_the_elves_see_the_shoes.md): AIのコーディングエージェントとの開発についての記事（英語。[日本語版](https://qiita.com/teddokano/items/1631cc3176f9f8328ad1)はQiita）
- [`play/`](play)、`api/`、`img/`、`llms.txt`、`midi_check.html`: Webページの部品
