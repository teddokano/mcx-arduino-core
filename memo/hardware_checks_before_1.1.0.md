# 1.1.0のリリース前に、基板とPCでする確認（2026-12-27に作成）

基板とWindows・LinuxのPCが揃う日に、まとめて流すための手順。リリース候補での`release_check`の全項目と、ステージングの確認は別（`docs/dev_notes/release_checklist.md`）。`release_check`と合わせて流す順番は[hardware_run_order_1.1.0.md](hardware_run_order_1.1.0.md)。

## 何が残っているか

**2026-12-29に全部終わった**（`527f188`）。USBの番号を替えたら、`31`と`33`はmacOSで流し直す。WindowsとLinuxは、リリースチェックで流す（[段取り表](hardware_run_order_1.1.0.md)の4）。

| 確認 | macOS | Windows | Linux | 理由 |
|---|---|---|---|---|
| `31`（`SerialUSB`） | 済み（4枚は12-25に抜き差しを除いて、A153は12-27に抜き差しも） | 済み（12-29、5枚） | 済み（12-29、5枚） | 12-25に、USBへの渡し方を変えた |
| `33`（`UsbDrive`） | 済み（5枚とも`ALL OK`。4枚は2026-12-28、A153は2026-12-29） | 済み（12-29、5枚） | 済み（12-29、5枚） | 12-24に3つのOSで通ったあと、12-27に8件を直した |
| `test_analogWrite_any_pin`・`release_check/01`・`13` | 済み（2026-12-28、`6c5f6ba`、5枚とも`ALL OK`） | — | — | 12-27に、PWMの無いピンのタイマーの割り込みの受け方を変えた |
| `upload_probe-rs.bat` | — | 済み（12-29、A153・A156・N947・N236） | — | プローブを3回まで探す直しを、Windowsで動かしていない |

## 用意するもの

- 基板5枚と、USB-Cのデータ用ケーブル。1枚に2本（MCU-Link USBとMCU USB）
- A153だけ: `release_check/23`のシールドと、FAT16かFAT32のmicroSDカード（`check33`フォルダーだけを書く）
- 3つのOSに、Python 3とpyserial（`python3 -m pip install pyserial`）と、このリポジトリの`1.1.0-dev`
- Windowsに、Boards Managerで入れた1.0.1（probe-rs 0.32.0が付いてくる）。C444を書くならLinkServerも
- 同時につなぐのは2〜3枚まで。5枚をつなぐと、USBの帯域が足りずにポートの出ない基板があった

## 配線

ジャンパは全部外す。`31`と`33`は同じ配線。

| 基板 | MCU USBのコネクタ | ほかに付けるもの | `33`で要る空き |
|---|---|---|---|
| A153 | J8 | `33`だけ、シールドとSDカード（CSはD5） | カードに約200KB |
| A156 | J23 | なし | 約200KB |
| N947 | J11 | なし | 約200KB |
| N236 | J11 | なし | 約200KB |
| C444 | J12 | なし | 約70KB |

`33`はEEPROMを上書きする。空きが足りないときは`--format`を付ける（ドライブの中身を全部消す。A153ではSDカード全体）。

## 手順

### 0. Macで、PWMの無いピンの`analogWrite()`

MCU-Link USBだけをつなぐ。どれも`hw.py run <スケッチ> <基板>`が`ALL OK`まで見る。

1. 配線なしで`examples/Arduino_compatible_API/test_analogWrite_any_pin`と`examples/release_check/01_no_wiring_checks`を5枚に
2. `examples/release_check/13_shiftout_pulsein_loopback`を5枚に（ジャンパは`release_check/README.md`の表の`13`。終わったら外す）

### 1. Macで`33`

1. 基板をつなぎ、`hw.py boards`とポートの数で、つないだ枚数が出ているかを見る。A156は`unknown`と出るので`--port`で渡す
2. 書き込む: `.github/scripts/hw.py run examples/release_check/33_usb_drive a153 --no-verdict`
3. `python3 examples/release_check/33_usb_drive/pc_check.py <SerialUSBのポート>`が`ALL OK`になるのを見る

### 2. `31`と`33`をWindowsとLinuxへ

基板への書き込みはMacで済ませ、ケーブルを移すだけにする（WindowsとLinuxに開発版のコアは要らない）。

1. Macで5枚に`31_usb_serial_pc`を書く
2. 2〜3枚ずつWindowsにつなぎ、`31_usb_serial_pc`のフォルダーで`python pc_check.py <COM番号>`。最後に、青のLEDが点滅したらMCU USBのケーブルを抜き、点灯に変わったら挿す
3. Linuxでも同じ
4. Macで5枚に`33_usb_drive`を書き、2と3と同じように`33_usb_drive/pc_check.py`を流す。Windowsでは、4枚の書き込みを下の3で兼ねられる

### 3. Windowsで`upload_probe-rs.bat`

Macで`33_usb_drive`を4枚分ビルドし、`.elf`をWindowsへ写す。基板を1枚だけつなぎ、リポジトリの`hardware\nxp\mcx\tools`で流す。引数は、`.elf`、チップ名、プローブのシリアル番号、VID、PID、probe-rsのフォルダー、`verify`。

| 基板 | チップ名 |
|---|---|
| A153 | `MCXA153` |
| A156 | `MCXA156` |
| N947 | `MCXN947` |
| N236 | `MCXN236VDF` |

シリアル番号とPIDは`arduino-cli board list --json`に出る。probe-rsのフォルダーは`%LOCALAPPDATA%\Arduino15\packages\nxp\tools\probe-rs\0.32.0`。

例（コマンドプロンプト、A153）:

```bat
upload_probe-rs.bat C:\check\a153\33_usb_drive.ino.elf MCXA153 <シリアル番号> 0x1FC9 0x0143 %LOCALAPPDATA%\Arduino15\packages\nxp\tools\probe-rs\0.32.0 verify
```

| 試すこと | 期待すること |
|---|---|
| 正しいシリアル番号（4枚とも） | `Probe: 1fc9:...`が出て、書き込める |
| 存在しないシリアル番号（1枚で） | 約2秒探してから`... is not among probe-rs's probes; uploading without --probe`が出て、書き込める |
| 空のシリアル番号`""`（1枚で） | `The port gave no serial number; uploading without --probe`が出て、書き込める |
| 2枚つないで、片方の正しいシリアル番号 | 選んだほうだけに書かれる |

## 記録

結果は`docs/dev_notes/pending_tasks.md`の13・14・17に書く。

OpenmokoのPIDが決まったら、`docs/dev_notes/usb_study.md`の「番号が決まったら」のとおりに替える。先に替えておけば、`31`・`33`を流し直さずに済む。
