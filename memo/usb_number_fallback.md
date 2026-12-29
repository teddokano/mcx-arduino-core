# USBの番号が来なかったときの手順（2026-12-27に作成。案で、何も決めていない）

1.1.0の`SerialUSB`・`HID`・`MIDIUSB`・`UsbDrive`は、Openmokoに申請中の番号（openmoko/openmoko-usb-oui#93）を待っている。今の`0x1FC9`/`0x0094`はSDKの例の値なので、このままでは公開しない。来ないまま出すと決めたときのために、道を比べておく。

## 選べる道

| 道 | 利用者から見ると | 手間 | 気になる点 |
|---|---|---|---|
| **A. 待つ** | 変わらない | なし | ほかの機能と直し（`EEPROM`のあとで遅くなる不具合など）の公開も遅れる |
| **B. USBを外して1.1.0を出し、USBは1.2.0へ** | USBの項目だけ無い | 下の手順。半日くらいの確認が要る | 文書の直しが多い。1.2.0で戻す作業も要る |
| **C. USBは入れるが、番号は利用者が書く** | `USB_IDENTITY()`の無いスケッチではUSBが始まらない | コードは小さい | 番号を持っている人しか使えない。あとで番号が来れば、書かなくても動くようにできる |
| **D. ほかの配布元に申請する** | 変わらない | 申請文は流用できる | pid.codesは中央値43日（`usb_study.md`）。Openmokoより遅い見込み |

**おすすめ**: 1月中旬まではA。来なければB。`EEPROM`の不具合の直しを待たせ続けないため。Cは「入っているのに動かない」という問い合わせを生みやすいので勧めない。

`EEPROM`などの直しだけを急ぐなら、Bの前に、1.0.2に直しだけを足した1.0.3を出す道もある。候補は`CHANGELOG.md`の`[Unreleased]`のFixedの6件で、どれもUSBに頼らない（`EEPROM`のあとで遅くなる、`micros()`、`SPI.transfer(buffer, size)`、`Wire.setClock()`、書き込みのときのプローブの探し直し、IDEのDebugの待ち時間）。1.0.2は2026-12-29に、空白のあるパスの直しだけで出した。

## Bの手順

作業は別のブランチで行い、`1.1.0-dev`のUSBのコードは残す（1.2.0でそのまま使う）。

### コード

1. 消す:
   - `cores/arduino/usb/`
   - `cores/arduino/arduino_api/arduino_usb_serial.{h,cpp}`・`arduino_usb_hooks.{h,cpp}`
   - `libraries/HID/`・`libraries/MIDIUSB/`・`libraries/UsbDrive/`
2. 直す:
   - `Arduino.h`: `arduino_usb_serial.h`の`#include`を消す
   - `arduino_main.cpp`: `arduino_usb_hooks.h`の`#include`と、`usb_start_hook`の2行を消す
   - `platform.txt`: `compiler.includes`から`usb`と`usb/tinyusb`の2つを消す
3. そのままでよい:
   - C444のリンカスクリプトの`.usb_ram`（中身が無ければ0バイト）
   - `platform.txt`の`.usb_ram`のサイズの数え方
   - `SoftwareSerial`のUSBの割り込みを待つところ（使われていなければ何もしない）

**確かめた範囲**: 2026-12-27に、コアの写しで上の1と2をして、`release_check/01`・`06`・`17`と`BoardCheck`が5ボードともビルドできた。実機と、残りのサンプルでは試していない。

### サンプル・CI・文書

| 場所 | すること |
|---|---|
| `examples/release_check/31`・`32`・`33`と`README.md`の行 | 外す |
| `.github/third_party/libraries.txt`・`.github/sizes/` | `Keyboard`・`Mouse`と、USBのサンプルの行を外す |
| `docs/usb_guide`・`docs/usb_drive_guide`（英日）、`docs/midi_check.html` | 外す |
| `README`・`TUTORIAL`・`more_sketches`・`troubleshooting`・`bundled_libraries`（英日）、`docs/llms.txt`・`docs/porting_a_new_board.md` | USBの記述とリンクを外す。同梱ライブラリの数も直す |
| `API_COMPATIBILITY.md`・`PIN_MAPPING_*.md` | USBの行を外す |
| `THIRD_PARTY_NOTICES.md`と`hardware/nxp/mcx/`の写し | TinyUSB・FatFs・MIDIUSB・SAMDの項目を外す |
| `CHANGELOG.md` | Highlightsの1つ目と、Addedの5項目（`SerialUSB`・`Keyboard`/`Mouse`・`MIDIUSB`・`UsbDrive`・`USB_IDENTITY()`）を外し、ほかの項目に出るUSBの名前も直す |
| `Doxyfile` | USBの入力と除外を外してから、`docs/api/`を作り直す |

終わりに`git grep -niE 'SerialUSB|UsbDrive|MIDIUSB|tinyusb|USB_IDENTITY|usb_guide'`で残りを探し、hygieneと全ボードのスイープを流す。

### 実機

`release_check`から`31`〜`33`が減る。`01`〜`26`はそのまま要る。
