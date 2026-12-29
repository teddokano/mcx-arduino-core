# 1.1.0の実機確認の段取り表（2026-12-27に作成）

`release_check`の全項目と、[hardware_checks_before_1.1.0.md](hardware_checks_before_1.1.0.md)の追加の確認を、配線の付け替えが少ない順に並べたもの。配線と判定の元は[release_check/README.md](../examples/release_check/README.md)の表で、食い違ったらそちらが正しい。

- **★**: リリース候補を待たずに、基板が手に入ったら先に流すもの（1.0.1のあとに直したところ）
- 先に流した項目も、そのあとでコアを変えたら、リリース候補で流し直す
- まとめた配線（組1）は、2026-12-28に5枚で流して`ALL OK`だった（`6c5f6ba`）

始める前に`.github/scripts/hw.py boards`で、つないだ枚数が出ているかを見る。A156は`unknown`と出るので、`--port a156=<ポート>`を付ける。

## 1. 配線なし（MCU-Link USBだけ。5枚）

自動のもの。この順に`hw.py run <スケッチ>`を流す。

| 順 | スケッチ | 注意 |
|---|---|---|
| 1 ★ | `Arduino_compatible_API/test_analogWrite_any_pin` | |
| 2 ★ | `release_check/01_no_wiring_checks` | |
| 3 | `08_pin_modes_with_interrupts_and_analog` | 何もつながない |
| 4 | `09_no_wiring_software_checks` | |
| 5 | `0A_watchdog` | 自分で2回リセットする |
| 6 | `06_eeprom`を2回 | 2回目は、1回目のデータが残っているかを見る |
| 7 | `07_eeprom_reset` | 約6分（C444は約1分半）。`--timeout 600`を付ける。`06`の2回のあと |
| 8 | `16_wire_setpins_A4A5`をA153とN947だけ | この2枚は配線なし |

目で見るもの: `02`（波形・音）、`03`（SW2を押す）、`04`（表に`CONFLICT`・`MISMATCH`が無い）、`05`（N947だけ、ロジックアナライザ）。

## 2. ジャンパ（MCU-Link USBだけ）

### 組1: `13`★ → `12` → `11`

| 基板 | ジャンパ |
|---|---|
| A153・A156 | D0-D1、D2-D3、D4-D5、D6-D7、PWM0-D8、D11-D12、MikroBusのMOSI-MISO |
| N947 | 上と同じ7本 ＋ MB_TX-MB_RX |
| N236 | D0-D1、D2-D3、D4-D5、D6-D7、D11-D12 |
| C444 | **D8-D9**、D2-D3、D4-D5、D6-D7、D11-D12（D0/D1は`Serial`なので付けない） |

### 組2: `17`

組1を全部外してから。`17`はD11とD12を両方とも出力にするので、D11-D12を残すとぶつかる。

| 基板 | ジャンパ |
|---|---|
| A153・A156・N236 | D1-D2、D0-D3 |
| N947 | MB_TX-D2、MB_RX-D3 |
| C444 | D2-D3 |

### 組3: `14`

| 基板 | ジャンパ |
|---|---|
| A153・C444 | D19-D8、D18-D7 |
| N947・A156・N236 | 上の2本 ＋ MB_SCL-MB_PWM、MB_SDA-MB_INT |

### 組4: `16`（A156・N236・C444）→ `15`（A156だけ）

| 基板 | ジャンパ |
|---|---|
| A156・N236 | A4-D18、A5-D19（組3を外してから） |
| C444 | A5-D8、A4-D7 |
| A156の`15` | MB_SDA-D18、MB_SCL-D19（`16`のものを外してから） |

終わったら全部外す。

## 3. 部品やもう1枚の基板

`hw.py`にはライブラリを渡す引数が無いので、`21`〜`23`は`arduino-cli compile -u`か、IDEで流す。

| スケッチ | 基板 | 用意するもの |
|---|---|---|
| `24` | N947と、A153・A156・N236・C444を順に | D18-D18、D19-D19、GND-GND。両方に書く |
| `21` | 5枚 | `TempSensor_NXP_Arduino`。A153はD1-D0とMikroBusのMOSI-MISO、A156はそれにMB_TX-MB_RX。N947はMikroBusのMOSI-MISOだけ。N236とC444はN947のセンサーにつなぐ |
| `22` | 5枚 | LM75系のセンサー（D18・D19・3V3・GND） |
| `23` | 5枚 | WaveshareのシールドとSDカード。A153は最後にして、そのまま4へ |
| `25` | N947 | RJ45とDHCPのあるネットワーク |
| `26` | （任意） | W5500 |
| `test_OneWire`・`test_DallasTemperature` | 済み（2026-12-29、5枚とも`ALL OK`） | DS18B20を2個と4.7kΩ |

## 4. MCU USBのケーブルも（2〜3枚ずつ）

ジャンパは全部外す。USBの番号が決まっていれば、先に替えてから流す（番号が変わると流し直しになる）。12-29に`31`と`33`は3つのOSで5枚とも通っているので、リリース候補では、WindowsとLinuxは2枚だけにする（ステージングでPCを使うときに一緒に流す）。

| スケッチ | macOS | Windows | Linux |
|---|---|---|---|
| `33` | 5枚 | N947・C444 | N947・C444 |
| `31` | 5枚 | N947・C444 | N947・C444 |
| `32` | 5枚 | N947・C444 | N947・C444 |

A153の`33`だけ、`23`のシールドとSDカードを付ける。手順は[hardware_checks_before_1.1.0.md](hardware_checks_before_1.1.0.md)の1と2。

## 5. 書き込みとデバッグ（ステージングのzipで、3つのOS）

- 5枚をつないだまま、ポートを切り替えてそれぞれに書き込む
- IDEのDebugで、5枚それぞれを起動する
- 済み（2026-12-29）: Windowsで、`upload_probe-rs.bat`を実機で（A153・A156・N947・N236）。引数の渡し方、探し直し、3回までの書き直しは、偽のprobe-rsを使ってGitHubのWindowsで確かめた（`.github/windows/test_upload_bat.py`）。本物のprobe-rsと基板でも、4枚とも書き込めた
- Windows ★: LinkServerで、ふつうに1回書く。書き込みスクリプトの起動の仕方を変えた（`cmd /c call`経由）。ユーザー名に空白のあるPCがあれば、そこでビルド・書き込み・Debugも見る（1.0.1まではビルドもできなかった）
