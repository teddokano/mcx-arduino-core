# mcx-arduino-core 開発履歴（バージョンごとの作業記録）

このファイルは`CLAUDE.md`から切り出した**過去の作業記録のアーカイブ**です。
v0.1.5からv0.7.1までの各リリースで「何を作り、どこで詰まり、なぜそう決めたか」を
当時の記述のまま残してあります。

**読み方**:

- 普段は読む必要がありません。`CLAUDE.md`が自動で読み込まれるのに対し、
  こちらは**必要になったときだけ開く**運用です（`CLAUDE.md`を軽く保つための分割）。
- 再発防止の教訓は`CLAUDE.md`の「繰り返し踏んだ罠と教訓」に要約済みです。
  まずそちらを見て、背景・当時の切り分け手順を知りたいときにこのファイルの該当節へ。
- 動画とMCX Playgroundの記録は、ここではなく[dev_notes/playground_and_videos.md](dev_notes/playground_and_videos.md)にあります。
- 過去のセッションが作った記述なので、**後から訂正された箇所があります**。
  該当箇所には`【<日付>訂正】`と明記してあるので、訂正注記を必ず一緒に読むこと。
- `examples/release_check/`の番号は0.5.0で振り直しています。それより前の記録に出てくる
  旧番号（`04`/`05`/`06`/`09`/`0A`/`0B`/`0C`）は、v0.5.0の節にある新旧対応表で読み替えること。

---

## v0.1.x〜v0.3.2 期の概要記録（元は`CLAUDE.md`冒頭の「プロジェクト概要」節）

`CLAUDE.md`を軽くするため、当時の経緯を述べたこの塊をこちらへ移した。
**「現在のバージョン」は移設時点で既にv0.3.2のまま5リリース分古かった**ので、
現状は`CLAUDE.md`側の新しい「プロジェクト概要」を見ること。ここは当時の記録として読む。

### プロジェクト概要
- **リポジトリ**: https://github.com/teddokano/mcx-arduino-core
- **現在のバージョン**: v0.3.2（`package_nxp_mcx_index.json` 上の最新リリース。`analogWriteFrequency(pin, hz)`（Teensy互換の非標準拡張、両ボードで実機ロジアナ検証済み）、`FRDM_MCXA153`/`FRDM_MCXN947`ボード識別マクロ新設、`r01lib_I3C`サンプルのSOSパニック修正が主な内容。**このバージョンから「`<version>-dev`ブランチで開発、ドキュメント含め全ての変更をそのブランチ上で進め、リリース時に`main`へまとめてマージする」運用を採用**（詳細は「開発ブランチ運用方針（v0.3.2から採用）」セクション参照）。`0.3.2-dev`→`main`マージ・GitHub Release作成、ステージングブランチ方式でmacOS/Windows/Linux全て検証後`main`のchecksum確定（`bb34ab0`）。2026-08-20リリース。詳細は後述の「v0.3.2 で作業中の内容」セクション参照
- **旧バージョン**: v0.3.1（2026-08-19リリース。SDライブラリの`-Waddress-of-packed-member`警告抑制、MCUXpresso SDK直呼びサンプル、ライブラリ不要のI3C/Wire1生レジスタアクセス例。このリリースから「ステージングブランチ方式」を採用）、v0.3.0（2026-08-16リリース。FRDM-MCXN947ボード対応の追加が主目的。Issue #1/#2/#3はこのリリースで解消）、v0.2.2（2026-08-13リリース。Linux実機での`#include <Arduino.h>`/`<SPI.h>`のファイル名大文字小文字ミスマッチによるビルド失敗を修正するパッチリリース）
- **完了**: `prepare0.3.0`ブランチでのFRDM-MCXN947ボード対応は完了し、v0.3.0としてリリース済み。GPIO/Serial(USB)/Wire1(オンボードI3Cセンサー)/Wire(プレーンI2C、外部LM75系センサーとの実通信も確認済み)/SPI/analogRead/analogWrite(全6チャンネル・独立性込み)/tone・noTone(圧電サウンダで実音確認)は実機検証済み、String/UNO互換マクロはコンパイル確認済み。これでN947の主要機能は一通り実機検証済み（任意項目のanalogRead精度確認も定電圧源で完了、D0-D19/A2-A5/MikroBusヘッダの全GPIO出力も実機確認済み）。**MikroBusヘッダにSPI/I2C/UARTの追加インスタンス`SPI1`/`Wire2`/`Serial1`を新規実装・実機確認済み**（`MB_RX`/`MB_TX`は`Wire1`(I3C)・GPIO・`Serial1`(UART)の3モードを排他切り替え可能）。D0/D1自体は引き続きSerial1に意図的に未対応（FlexComm2資源競合のため、`Wire`と同時に使えない）。**重要な実機バグ4件を修正済み**: (1) `analogWrite`の物理ピンが当初A153流用のP3_6-P3_11（実際は未配線のテストポイント）のままだった → 回路図でP2_2-P2_7/FlexPWM1が正しいピンと判明・修正、(2) その修正時のALT値導出（pin_mux.cのコメント内位置カウント方式）がP2_2/P2_3の2ピンだけ誤っていた → Zephyrのpinctrlヘッダ（シリコン正確）で全ピンAlt5と確定・修正、(3) `pinMode()`がPORT MUXを一切変更しない実装だったため、起動時にI3C用ALT10へ固定されている`MB_RX`/`MB_TX`だけ`digitalWrite`が効かなかった → `pinMode()`で常にALT0(GPIO)へ明示的に再設定するよう修正、(4) MikroBus向け`Serial1`追加時、`arduino_serial.cpp`が`arduino_io.h`をincludeしていたため`MB_TX`/`MB_RX`がArduinoリナンバリング後の値にすり替わりSOSパニックが発生 → include前に生の値を退避するよう修正、(5) A153にもMikroBus対応（`SPI1`のみ、`Wire2`/新規`Serial1`はチップの物理制約——I2Cペリフェラルが1系統のみ・既存Serial1とMikroBus UARTが同じLPUART2——により不可能と判明し見送り）を追加した際、新規使用の`LPSPI0`にクロックが供給されておらずCS以外無反応だった → `mcu.cpp`にクロック設定を追加。方針: 未実装が残っていてもN947が一通り完成した段階でリリースする。詳細は「v0.3.0 で作業中の内容」セクション参照
- **v0.2.1**（前バージョン）: `prepare0.2.1`→`main`fast-forwardマージ・GitHub Release作成済み、2026-08-12リリース
- **重要な学び（リリースzipの構造要件）**: v0.2.1の初回リリース作業で`git archive --format=zip -o ... HEAD:hardware/nxp/mcx`を使ってzipを作成したところ、Arduino IDE経由の実インストールで`Failed to install platform: ... no unique root dir in archive, found '.../cores' and '.../tools'`エラーで失敗。Arduino Boards Managerのインストーラーは**zip直下に単一のラッパーディレクトリが1つだけ**存在することを要求する（インストーラーがそのディレクトリを剥がして`packages/<vendor>/hardware/<arch>/<version>/`に配置する仕組み）。`git archive HEAD:hardware/nxp/mcx`はサブディレクトリの中身を直接展開するため、`boards.txt`/`cores/`/`tools/`/`variants/`等がzip直下に並ぶ「フラットな」構造になってしまい、この要件を満たしていなかった。実際に公開済みのv0.2.0のzipを確認したところ、そちらは`mcx/`という単一のラッパーディレクトリを持つ正しい構造になっており問題なし（0.2.1作成時のみのミス）。**今後リリースzipを作る際は、必ず単一のトップレベルディレクトリ（名前は任意、例: `mcx-arduino-core-<version>/`）でラップすること** — `git archive`で作る場合は一旦別ディレクトリに展開してからラッパーディレクトリごと`zip -r`するか、`--prefix=<name>/`オプションを使う
- **内容**: NXP FRDM-MCXA153 (Cortex-M33) 向けArduino IDEボードサポートパッケージ
- v0.2.1の主な内容: `String`クラス独自実装、`Print`/`Stream`/`Printable`抽象基底クラス新設（サードパーティライブラリ互換性向上）、Serial/Stream系ヘルパー一式、複数の実バグ修正（SPI bitOrder、Serial BIN基数、Serial.writeオーバーロード、attachInterrupt LOW、Wire.end() BusFault）。詳細は本ファイル内の「v0.2.1 で作業中の内容」セクションおよび[CHANGELOG.md](../CHANGELOG.md)を参照
- **Linux対応の扱い**: v0.2.1にxPack GCC（Linux x86_64/arm64）・`upload.sh`のLinux分岐を含めたが、実機（実Linux環境）でのBoards Managerインストール〜ビルド〜書き込みは未検証（README.mdに明記済み）。ユーザー方針: このリリース版を使って実際にLinuxマシンで検証し、確認できた時点で正式サポート確定とする（残りのPendingタスク#1）
- **v0.2.1のBoards Managerインストール実機検証**: macOS・Windowsともに実機でインストール・動作確認済み（Windowsはユーザーが別マシンで実施、インストール成功・実行確認まで完了と報告）。Linuxのみ未検証で残っている
- **重要な変更（`package_nxp_mcx_index.json`の構造・過去バージョン対応）**: v0.2.1インストール検証中、Boards Managerで過去バージョン（0.2.0等）を選択できないことが判明。原因は`package_nxp_mcx_index.json`の`platforms`配列が**常にエントリ1つだけ**で、リリースのたびに`version`/`url`/`checksum`等を上書きする方式だったため（0.1.0リリース以来ずっとこの方式）。ユーザー指示で過去バージョンも選択可能にする方針に変更し、以下を実施:
  - `platforms`配列を11エントリ（0.1.0〜0.2.1）に拡張。各バージョンの正しいchecksum/sizeはgit履歴から機械的に抽出（各バージョンが「最新」だった期間の最終コミット時点のスナップショットを採用、手打ちでの転記ミスを回避）し、実際にGitHub Releaseからダウンロードして全11バージョンのchecksum一致を検証済み
  - ツールチェーンは2種類混在（0.1.0〜0.1.4は`arm-none-eabi-gcc 14.2.rel1`＝ARM公式配布、0.1.5〜0.2.1は`14.2.1-1.1`＝xPack）。`tools`配列に両方を保持するよう変更
  - 過去バージョンのzip自体（0.1.0/0.1.5/0.1.8/0.2.0で個別確認）は全て単一トップレベルディレクトリ（`mcx/`）を持つ正しい構造で問題なし——構造バグはv0.2.1の初回zipのみの一過性のミスだったと確定
  - **`.github/workflows/update_package_index.yml`の重大な設計ミスを修正**: 「Download platform ZIP and compute checksum」「Update platform checksum」の2ステップが`platforms[0]`を決め打ちで参照・上書きしていた（エントリが1つしかない前提のコード）。`hardware/nxp/mcx/platform.txt`の`version=`行を読み、`platforms[]`の中から**そのバージョンに一致するエントリだけ**を検索して更新するよう変更。シェル変数をpythonのヒアドキュメントに未クォートで埋め込む脆い書き方だった箇所も、`VERSION="$VERSION" python3 << 'PYEOF'`（環境変数経由・quotedヒアドキュメント）に修正し安全性も向上
  - **今後のリリース手順の変更点**: 新バージョンをリリースする際は、`package_nxp_mcx_index.json`の既存エントリを上書きするのではなく、**`platforms`配列に新しいエントリを追加**すること（`checksum`/`size`は他バージョンと同様に一旦古い値のまま、または適当なプレースホルダーで良い——`update_package_index.yml`のworkflow_dispatch実行時に`platform.txt`のバージョンと一致するエントリを見つけて自動的に正しい値へ更新される）
  - **実機確認済み**: ローカルキャッシュ（`~/Library/Arduino15/package_nxp_mcx_index.json`）削除・Arduino IDE再起動後、Boards Managerのバージョンドロップダウンに0.1.0〜0.2.1の全11バージョンが表示されることを確認

---

### 現在の作業状況（完了済み）

### MacでのGCCインストール ✅
- GCCツールチェーンをARM公式からxPack（`https://github.com/xpack-dev-tools/arm-none-eabi-gcc-xpack`）に切り替え
- `package_nxp_mcx_index.json` のxPack GCC checksumを全OS分正しく設定
- macOS / Windows ともにボードマネージャーからのインストール・基板動作確認済み


---

## v0.1.5 で修正した内容（完了済み）

### arduino_i2c.cpp
- グローバル `I2C i2c(...)` を `begin()` 内の遅延初期化（`new I2C()`）に変更
- Arduino IDEの `--no-whole-archive` リンク方式での初期化順序問題を解消

### arduino_spi.cpp
- グローバル `r01libSPI spi(...)` を `begin()` 内の遅延初期化に変更
- `beginTransaction()` で設定変更があったときのみ `frequency()` / `mode()` を呼ぶよう変更
  → 毎回呼ぶとLPSPI再初期化時にPCSが誤ってアサートされる問題を解消

### arduino_serial.cpp / arduino_serial.h
- `print(double)` を整数演算ベースの実装に変更（`nano.specs`環境での`snprintf`浮動小数点非対応問題を解消）
- `printf()` を自前パーサーに変更（`%f`/`%g`/`%e`を整数演算で処理）
- `print(double, digits=2)` / `println(double, digits=2)` に桁数引数を追加

### arduino_i2c.h
- `begin(int baud=100000)` / `requestFrom(..., size_t, ...)` シグネチャ更新

---

## v0.1.6〜v0.1.8 で修正した内容（完了済み・リリース済み）

### v0.1.6（`rel/v0.1.6`）
- Arduino API命名・互換性の修正（`58f4951 fix: correct Arduino API naming and compatibility issues for v0.1.6`）

### v0.1.7（`prepare0.1.7`, ディレクトリ構成変更含む）
- `db3b01d` Wire動作の修正、`af4c690` NAKによるハングアップ修正
- `e77651f` SPI動作修正（CSアサートがマルチバイト転送終了まで継続するよう修正）
- `a9a2126` Serialインスタンスをstaticインスタンスに変更
- `e9dcc81` ヒープサイズ調整
- `directory_structure_change2` ブランチをマージ：`arduino_serial.cpp/.h` を大幅整理（145行→大幅削減）、`arduino_i2c.cpp`・リンカスクリプト等のパス構成見直し

### v0.1.8（`b1edd25 for 0.1.8 release`）
- `6abc09e fix: return value of "TwoWire::requestFrom"` — 戻り値の不具合修正
- `package_nxp_mcx_index.json` のchecksum更新（GitHub Actionsによる自動更新）

---

## v0.2.0 で作業中の内容（`prepare0.1.9` ブランチ・未リリース・すべてコミット済み）

analogRead/analogWrite/millis/micros/tone/noToneが揃い、基本的なArduino APIが一通り使えるようになった（マイナーバージョンを0.1.9ではなく0.2.0とする判断の理由）。

### I3C/Wire1対応（P3T1755温度センサー、`09b3a5d`）
- オンボードのP3T1755温度センサーをI3Cバス経由でI2Cモードとして使えるように対応
- `TwoWire Wire1( I3C_SDA, I3C_SCL );` を新規追加、`TwoWire::begin()` でSDA/SCLピンが `I3C_SDA`/`I3C_SCL` と一致する場合は `I3C` インスタンスを生成し `mode( I3C::MODE::I2C_MODE )` に設定
- 使用例: `examples/Arduino_compatible_API/onboard_temperature_sensor/onboard_temperature_sensor.ino`（`2206dd2`。旧`test_Wire_P3T1755`はデバッグ経緯の記録として残置）

### analogRead / analogWrite 実装（LPADC・FlexPWM0、`e476f36`）
`/Users/tedd/dev/mcuxpresso/r01lib_prj_generator/` で生成されたFRDM-MCXA153向け `AnalogIn`（LPADC）/ `PwmOut`（FlexPWM0）クラスを移植し、Arduino API化。
- **r01lib本体**: `AnalogIn.h/.cpp`（12bit LPADC、A0-A3対応）、`PwmOut.h/.cpp`（FlexPWM0 sm0-2、PWM0-PWM5対応）を新規追加。`io.h` に `PWM0`〜`PWM5`（P3_6〜P3_11、既存のD0-D19とは物理的に重複しない新規ピン）を追加。依存する `fsl_lpadc.c/h` SDKドライバを `drivers/` に追加
- **Arduinoレイヤー**: `arduino_layer/arduino_analog.cpp/.h` 新規。`analogRead(pin)` は16bit値を10bit（0-1023）に変換、ピンごとに `AnalogIn` を遅延生成。`analogWrite(pin, value)` は0-255のduty値を `PwmOut` に反映、初回生成時に周期1kHzを設定
- PWM0-PWM5の物理コネクタ位置は `examples/Arduino_compatible_API/test_PWM_pin_identify/` で実機確認済み、問題なし

### millis() / micros() 実装（SysTick + DWT、`cef7f8b`）
- DWT->CYCCNTは`wait()`/`delay()`が既に有効化しているが、単体では96MHz時に約45秒でオーバーフローするため、SysTickを1msティックに設定してカウントを32bit ms全体（~49日、本家Arduino相当）まで拡張
- `arduino_main.cpp`（`cores/arduino/`・`arduino_layer/`の両方）に `SysTick_Handler()` をオーバーライドして実装、`millis()`/`micros()`は初回呼び出し時に遅延初期化
- 実機バグ: 初回`micros()`呼び出し時、SysTickの初回ティックがまだ発火していないと`ms_tick_dwt`基準値が0のままで、起動からの生DWTカウントがそのまま返っていた（`while(!Serial)`待ち時間が丸ごと出るなど）。`millis_init()`でDWT有効化直後に基準値を明示的にスナップショットするよう修正（`ddb3714`）

### tone() / noTone() 実装（CTIMER0、`7bb5615` + `ddb3714`）
- analogWriteのFlexPWM0はPWM0-5専用ピンに限定されるため、tone()は任意のデジタルピンに対応する必要があり、未使用だったCTIMER0（このMCUに3系統ある）のMatch割り込みでGPIOをソフトウェアトグルする方式で実装
- 依存ドライバ `fsl_ctimer.c/h` を別プロジェクト(`IchigoJamMcx_GPIO`)から移植。コピー元のSDKバージョンが新しく`MSDK_REG_SECURE_ADDR`マクロ未定義エラーが出たため、非TrustZoneビルドではno-opになるフォールバック定義を追加
- 実機バグ1: CTIMER0のクロックmuxが未アタッチで`CLOCK_GetCTimerClkFreq()`が0を返し、match値がオーバーフローして割り込みが一切発火しなかった → `CLOCK_AttachClk(kFRO12M_to_CTIMER0)`を追加
- 実機バグ2: `CTIMER_StopTimer()`はカウンタ値をリセットしないため、周波数を下げて次のtone()を呼ぶとカウンタが新しいmatch値に到達するまで（最大数分）止まったままになる → `CTIMER_StartTimer()`前に`CTIMER_Reset()`を追加

### 重大バグ: I3C使用時のBusFault（`ddb3714`）
`I2C(sda, scl, no_hw=true)` — I3Cのコンストラクタが委譲するベースクラスコンストラクタ — は `if (no_hw) return;` でハードウェア初期化を完全にスキップするため、`I2C::unit_base` が未初期化のまま残る。I3C自身の `frequency(uint32_t,uint32_t,uint32_t)` はシグネチャが異なるため `I2C::frequency(uint32_t)` を**オーバーライドではなく隠蔽**するだけで、`TwoWire::begin()`内の汎用的な `i2c->frequency(baudrate)` 呼び出しは（`i2c`がI3Cインスタンスでも）`I2C::frequency(uint32_t)`にディスパッチされ、未初期化の`unit_base`経由でBusFaultを起こしていた。
- 発覚経緯: `test_combined_peripherals.ino`でI3C・millis・ADC・PWM・toneを同時使用するスケッチが特定の組み合わせ（I3C + tone）でのみ無応答になる不具合を、フォールトハンドラ（`HardFault_Handler`等）を仕込んでCFSR/BFARレジスタを直接UART経由でダンプして特定（`I3C_ENABLE=1, TONE_ENABLE=1`のみで再現、BFAR=0x0000000F付近＝ほぼNULLポインタ経由のアクセス）
- 修正: `TwoWire::begin()`でI3Cインスタンスの場合は`i3c->frequency(baudrate, 0, 0)`をI3C自身の3引数オーバーロードとして直接呼ぶよう変更
- 実機の`test_combined_peripherals.ino`で全機能同時動作を確認済み

### その他の修正
- **`-lm`リンク漏れ**（`ddb3714`）: `platform.txt`のリンクレシピに`libm`が含まれておらず、`ceilf`/`floorf`等の標準数学関数を使うライブラリが必ずリンクエラーになっていた。`-lc -lm -lgcc`に修正
- **ビルドツールチェーンの不一致**: ここまでの`.a`再ビルドはローカルのARM公式配布ツールチェーンを使っていたが、実際にエンドユーザーへ配布されるのはxPack版14.2.1-1.1。xPack版（`~/.xpacktools/`に展開、チェックサム一致確認済み）でクリーンリビルドし直し、全サンプルの回帰・実機動作を再確認済み
- **README.md**（`d99973f`）: API対応表でanalogRead/analogWrite/millis/micros/tone/noToneを✅に更新
- **`examples/tests/`の扱い**（`0d2daf9`）: 4つの外部ライブラリ（`I2C_device_Arduino`, `LCDDriver_NXP_Arduino`, `LEDDriver_NXP_Arduino`, `TempSensor_NXP_Arduino`、いずれも`github.com/teddokano/...`の独立リポジトリ）を`.gitignore`に追加し、このリポジトリの管理対象外に

### バージョン0.2.0への引き上げ（`ec7d3f4`）
- `package_nxp_mcx_index.json`（`version`/`url`/`archiveFileName`）と`platform.txt`（`version=0.2.0`）を`0.1.8`→`0.2.0`に更新
- checksum/sizeは意図的に古いまま（実際のリリースタグpush時に`update_package_index.yml`が自動計算・上書きする運用のため、この時点では未修正で問題ない）
- ブランチ名`prepare0.1.9`はリネームしない方針を確認済み（当初`0.1.9`予定だったが機能追加量から`0.2.0`が妥当と判断）

### UNO R3/R4互換性の調査・対応（`a0a0bb7`, `2ae1983`）
UNO R3（`ArduinoCore-avr`、ローカルインストール済み）・UNO R4（`ArduinoCore-API`/`ArduinoCore-renesas`、`gh api`で取得）を参照元に、本ボードでスケッチ互換性が壊れる箇所を洗い出して対応。ベースはいずれもLGPL 2.1だが、対応内容はArduino標準APIの定型的な再実装（数学定数の`#define`、`min`/`max`テンプレート等）にとどまるため、ユーザー判断によりMITライセンスの本リポジトリへの追加を許容（「問題ないと判断した」）。
- **`time_t`のあいまいなオーバーロード**（`a0a0bb7`）: `Serial.print(time_t)`が`SerialClass::print`のどのオーバーロードにも一意に決まらずコンパイルエラー（newlib-nanoの`time_t`は32bit ARMでも`__int_least64_t`＝64bit定義のため）。`print`/`println(long long)`・`(unsigned long long)`オーバーロードと`_print_num64`/`_print_unum64`を追加して解消
- **数学定数・互換マクロ一式**（`2ae1983`、`arduino.h`に追加）: `#include <math.h>`・`<cstdlib>`、`PI`/`HALF_PI`/`TWO_PI`/`DEG_TO_RAD`/`RAD_TO_DEG`/`EULER`、`radians()`/`degrees()`、`LSBFIRST`/`MSBFIRST`/`SERIAL`/`DISPLAY`、`boolean`/`byte`/`word`型、`min()`/`max()`テンプレート、`abs()`/`constrain()`/`sq()`、`lowByte()`/`highByte()`/`bitRead()`/`bitSet()`/`bitClear()`/`bitToggle()`/`bitWrite()`/`bit()`、`interrupts()`/`noInterrupts()`（`cpsie`/`cpsid`インラインアセンブラ）、`map()`
- 確認用スケッチ: `examples/Arduino_compatible_API/test_Serial_print_time_t/`, `test_math_constants/`, `test_arduino_compat_macros/`

### shiftOut/shiftIn, pulseIn/pulseInLong, random/randomSeed 実装（`7d7d334`）
- `arduino_io.cpp/.h`（`digitalWrite`/`digitalRead`/`micros()`ベースのソフトウェア実装）に`shiftOut`/`shiftIn`/`pulseIn`/`pulseInLong`を追加
- `random(long)`/`random(long,long)`/`randomSeed(unsigned long)`は`arduino.h`にインライン実装として追加（標準`rand()`/`srand()`ベース）
- shiftInの検証はshiftOutの実出力と組み合わせる方式を採用（物理的に同一ピンを同時にshiftOut/shiftInできない制約があるため、割り込みでクロックエッジを捕捉してデータを再構成するアプローチに合意して実装）
- 確認用スケッチ: `examples/Arduino_compatible_API/test_shiftOut_pulseIn_random/`

### Serial1（D0/D1ハードウェアUART）追加と関連バグ修正（`b215e5a`）
これまで`Serial`はUSBブリッジ経由のみで、D0/D1に直結したハードウェアUART出力が使えなかった。Wire/Wire1の前例に倣い`Serial1`を新規追加（`SerialClass Serial1(arduino_pin_by_number[D1], arduino_pin_by_number[D0]);`）。実装過程で実機テストにより2件の既存バグが判明・修正された。

- **`SerialClass`のコンストラクタをtx/rx pin引数対応に変更**: 従来は引数なし（`USBTX`/`USBRX`固定）だったのを`SerialClass(int tx_pin, int rx_pin)`に変更し、`Serial`/`Serial1`両方をこのクラスで表現できるように
- **バグ1（誤った当初仮説として一旦Alt4に変更→リバート）**: `pin_mux.c`のYAMLコメント順を「リスト位置＝ALT番号」と誤読し、D0/D1のmux値を`kPORT_MuxAlt3`→`kPORT_MuxAlt4`に変更したが改善せず。Zephyrプロジェクトのpinctrlヘッダ（`MCXA344VLH-pinctrl.h`、NXPリファレンスマニュアル同等のシリコン検証済み情報源）で両ピンとも実際は`Alt3`であることを確認し、`Alt3`/`Alt3`に戻して確定。他のCPUターゲット（MCXC444VLH/MCXA156VLL/MCXN236VDF/MCXN947VDF）は、`lpuart_pin_map_t`の`mux`フィールドを`tx_mux`/`rx_mux`に分割する機械的なリファクタのみで、値は一切変更していないことを確認済み
- **バグ2（真因）**: `pin_mux.c`の`BOARD_InitPins()`はUSBTX/USBRXの入力バッファは明示的に有効化しているが、D0/D1は未設定のままリセットデフォルト（入力バッファ無効）だった。`Serial::pin_mux()`はMUXフィールドしか設定していなかったため、`DigitalInOut::input_buffer(bool)`を新設し（`io.h/.cpp`、`PORT_PCR_IBE_MASK`を操作）、`Serial`コンストラクタで`rx_io.input_buffer(true)`を呼ぶよう修正
- **バグ3**: 入力バッファ修正後もRXが大半のバイトを取りこぼす問題が残存。`SerialClass`が`Serial::attach()`を一度も呼んでいなかったため、RX割り込みが有効化されず`readable()`/`getc()`が常に1バイトのハードウェアレジスタを直接ポーリングする方式（`delay()`等のブロッキング処理下でオーバーランしやすい）のままだった。`SerialClass::begin()`内で`attach([]{}, RxIrq)`を呼ぶよう修正
- **`available()`が0/1しか返さない問題**: `Serial::available()`をベースクラスに新設し、RXリングバッファの占有バイト数（`(_rx_head - _rx_tail) & (RX_RING_BUF_SIZE - 1)`）を返すよう実装。`SerialClass::available()`はこれに委譲
- 3件とも実機での逐次検証により確定（ユーザーがシリアルモニタ出力を都度報告、空文字列→部分受信→全文受信の順で切り分け）
- 確認用スケッチ: `examples/Arduino_compatible_API/test_Serial1/`（D1-D0ジャンパでのループバックテスト）

### ドキュメント整備（`LICENSE`/`CHANGELOG.md`新規作成、README拡充）
- **`LICENSE`ファイルが存在しないままREADMEからリンクされていた**（リンク切れ）ことが判明し、新規作成（MIT License, Copyright (c) 2026 Tedd OKANO）
- `LICENSE`に「Third-Party Notices」セクションを追加：UNO R3/R4互換マクロ群（数学定数・`min`/`max`・ビット操作マクロ・`map`・`random`等）がArduinoCore-avr/ArduinoCore-API（いずれもLGPL 2.1）のインターフェースに合わせた独自再実装であり、コードのコピーではない旨を明記。同内容の帰属コメントを`arduino.h`の3箇所の同期コピーにも追加
- **`CHANGELOG.md`を新規作成**（Keep a Changelog形式）。既存のGitHub Releases（v0.1.0〜v0.1.8、`gh release list`で確認・全リリースタグ作成済みと判明）の内容と`CLAUDE.md`の技術詳細を突き合わせて過去分を整理し、v0.2.0をUnreleasedセクションとして記載。README冒頭からリンク
- **README.mdに「Pin Mapping (FRDM-MCXA153)」セクションを新規追加**：`io.h`のピンマクロ定義を実際に確認し、D0-D19/A0-A5/PWM0-PWM5と各ペリフェラル（Serial/Serial1/Wire/Wire1/SPI）の物理ピン対応表を作成。A4/A5はマクロとしては存在するがLPADCチャンネル未配線のため`analogRead`非対応である点も明記
- **`Wire1`が「I3Cペリフェラルを使っているがI2Cモードで動作している」ことの明確化**：README・API対応表の記述だけでは伝わりにくいと判断し、ピン対応表の下に注記を追加（I3C固有機能（動的アドレッシング、IBI、高速クロック等）は一切使用・公開していない旨を明記）
- API対応表に`analogWrite`のPWM周期が1kHz固定（変更不可）である旨のNotesを追加
- Pendingタスクから「IchigoJam-firm GPIO/PWMサポート」を削除（ユーザー指示）。tone/noTone実装セクション内の移植元プロジェクト名（`IchigoJamMcx_GPIO`）への言及は技術的な出典情報として残置

### 複合動作確認（Serial1込み、最終リリース前検証）
`test_combined_peripherals.ino`にSerial1のループバック検証（D1→D0送信、次ループ冒頭で受信・欠落チェック）を追加し、Serial1・I3C(Wire1)・analogRead・analogWrite・tone・millis/microsを同時に動かす実機テストを実施。WARNINGなし、`serial1`ループバック（`hb0`〜`hb5`等）の欠落なし、`temp`/`adc`とも安定、`pwmDuty`も規則通り変化することを確認 — Serial1追加後としては初めての全機能同時動作確認

### v0.2.0リリース完了（`main`マージ・GitHub Release作成・checksum確定）
- `prepare0.1.9`（`cea0e94`）→`main`へfast-forwardマージ・push（分岐なし、18コミット）
- リリースzip（`mcx-arduino-core-0.2.0.zip`、`hardware/nxp/mcx/`をgit archiveしビルド済み`.a`を追加したもの、13,020,412 bytes）を作成し、GitHub Release `0.2.0`（`main`のHEAD `cea0e94`をtarget）にアップロード: https://github.com/teddokano/mcx-arduino-core/releases/tag/0.2.0
- **判明した既知の問題**: タグpushで自動起動する`update_package_index.yml`は、`actions/checkout`がタグをdetached HEADでチェックアウトするため`git push`が失敗する（exit code 128）。過去のv0.1.6〜v0.1.8のタグpush時も同様に全て失敗しており、実際のchecksum確定は毎回リリース後に手動で`workflow_dispatch`を`main`ブランチに対して実行することで行われていたと判明（`gh run list`で過去の成功/失敗パターンを確認して特定）。v0.2.0でも同じ手順（タグpush→失敗を確認→`gh workflow run update_package_index.yml --ref main`で手動実行）でchecksum/sizeを確定（`f393132`、SHA-256:`4beef79ec0def9aff3c9d878336b650ffc758cf9ce8ab1a0b6c3a8f5571f96f7`、ローカルで計算した値と一致確認済み）
- 副次的に判明した軽微な問題（未対応・低優先度）: workflowの`Post Checkout`クリーンアップ時に警告が出る（`fatal: No url found for submodule path 'examples/tests/GPIO_NXP_Arduino' in .gitmodules`）。原因はリポジトリのツリーに`examples/tests/GPIO_NXP_Arduino`へのgitlink（`git ls-files --stage`で`160000`エントリ、コミット`db3b01d`由来）が残っているのに`.gitmodules`ファイル自体が存在しないこと（外部クローンを誤ってそのまま`git add`した名残と推測）。ジョブ自体は成功扱いで実害はないが、いずれ`git rm --cached examples/tests/GPIO_NXP_Arduino`等で整理してもよい

### チュートリアル新規作成（`837d202`）
- `TUTORIAL.md`（英語）・`TUTORIAL.ja.md`（日本語）を新規作成。インストール→オンボードLED点滅→Serial→デジタル入力/割り込み→analogRead→analogWrite→millis/micros→tone/noTone→Wire1（オンボードP3T1755）→SPI→Serial1→shiftOut/shiftIn/pulseIn/random→UNO R3/R4互換マクロ、の順に、それぞれ単体で書き込んで動くスケッチとして構成
- 新規に書き起こしたスニペット（`LED_BUILTIN`点滅、`SPI.endTransaction()`込みの例、`Serial1`単体例）は`arduino-cli compile`で実際にコンパイル確認してから掲載。既存の`examples/`のスケッチをベースにしたセクションはそのまま流用
- README.mdの冒頭からリンク（英語版をメイン、日本語版へのリンクも併記）

---

## v0.2.2: Linux実機ビルドがファイル名の大文字小文字違いで失敗する問題を修正（`main`上で直接作業・2026-08-13リリース済み）
ユーザーがLinux実機（Ubuntu系、`nxl76485`ユーザー）でv0.2.1をBoards Manager経由インストール→Blinkスケッチのビルドを試したところ「Failed to install platform」は解消していたが、コンパイル自体が`#include <Arduino.h>` の時点で`compilation terminated`エラーで失敗。

- **原因**: このリポジトリの実ファイル名は`arduino.h`（小文字）だが、Arduino IDE/arduino-cliが全スケッチに自動挿入する行は`#include <Arduino.h>`（大文字A）。macOS・Windowsは既定でファイルシステムが大文字小文字を区別しないため今まで気づかれなかったが、Linuxは区別するため、実際に該当ファイルが見つからずビルド不能だった。これはv0.1.0リリース以来ずっと存在していた潜在バグで、今回が初めての実Linux環境でのビルド試行だったため今になって発覚した
- **同種の問題をコードベース全体で機械的に洗い出し**: 全`#include`文とその参照先ファイルの実際の大文字小文字を突き合わせるPythonスクリプトを書いて検査。もう1件、`#include <SPI.h>`（多くのサンプルスケッチが使用）に対し、実ファイルはr01lib低レベルSPIクラスの`spi.h`（小文字、`arduino_spi.h`とは別物）しか存在しないことが判明——macOS/Windowsでは`SPI.h`が（本来意図しない）`spi.h`にたまたま解決されて実害なく動いていたが、Linuxでは同様に見つからず失敗するはずだった
- **修正方針**: 大文字小文字違いの2ファイルを同一ディレクトリに共存させる方式は、macOS等の大文字小文字を区別しないファイルシステム上で開発する際にファイル内容が衝突・破壊されるリスクがある（実際に本セッション中、`SPI.h`を書き込んだ際に既存の`spi.h`の内容を上書きしてしまう事故が発生し、要復旧）ため、この方式は避けた:
  - `arduino.h` → `Arduino.h`にリネーム（真の実体ファイル。内部の`#include "arduino.h"`参照5箇所・サンプルスケッチ7本の`#include "arduino.h"`/`<arduino.h>`もすべて`Arduino.h`表記に統一）
  - r01libの低レベルSPIクラス`source/r01lib/spi.h`/`.cpp` → `r01lib_spi.h`/`.cpp`にリネーム（`r01lib.h`の参照も更新、自己参照していた無意味な`#include "spi.h"`行も削除）してファイル名を空け、そこに新規`SPI.h`（`#include "arduino_spi.h"`一行だけの薄いラッパー）を追加。既存の`arduino_spi.h`（本体）自体はリネームせず、参照箇所を増やさない
  - MCUXpressoのビルド設定（`Debug/source/r01lib/subdir.mk`）も`spi.cpp`→`r01lib_spi.cpp`に追従、`.a`をクリーンビルドし直し（リネーム前の`.o`が`ar`アーカイブに残留し重複していたため一度`.a`ファイル自体を削除してからリビルド）
  - **git側の注意点**: `git config core.ignorecase`がmacOSでは既定で`true`のため、`git mv`ではなく手動コピーで大文字小文字だけ違うパスをリネームすると、`git status`/`git add -A`がリネームとして認識せず「変更」としか見えず、実際には元の小文字パスのままcommitされてしまう罠があった。`git rm --cached`→`mv`（実ファイルをcase-preservingで大文字化）→`git add`で正しく大文字パスとしてindexに反映されることを確認
- **検証**: 通常のmacOS開発機（大文字小文字を区別しない）でのビルド確認だけでは同じ見落としを再現できないため、`hdiutil create -fs "Case-sensitive APFS"`で一時的にcase-sensitiveなAPFSボリュームを作成し、`hardware/nxp/mcx/`一式をコピーした上でxPack GCCで直接`#include <Arduino.h>`/`<SPI.h>`/`<Wire.h>`を使うテストコードをコンパイル、エラーゼロで通ることを実機Linux相当の条件で確認
- 全examples（Arduino_compatible_API・Arduino_incompatible_API）の回帰コンパイルも実施、問題なし
- **v0.2.2としてリリース済み**: ユーザー判断で即パッチリリース。`main`にfast-forward（別ブランチなし、直接main上で作業）、`platforms`配列に0.2.2エントリを新規追加（既存の0.2.1エントリ上書きではなく、CLAUDE.md記載の新方式どおり）、リリースzip作成→GitHub Release作成→タグpush（`gh release create`が自動でタグ作成・push、ローカルの重複annotatedタグは削除して整理）→`update_package_index.yml`手動実行でchecksum確定（`c63ffd4`、SHA-256:`52880c626303ee3deb89da26dcec694ada19eb79f042d7da16445ff904991b47`、ローカル計算値と一致確認済み、全12バージョンのエントリが正しく保持されていることも確認）。2026-08-13リリース。ローカル開発用symlinkも`0.2.2-dev`に更新
- **v0.2.2のBoards Managerインストール実機検証（macOS）**: 開発用symlinkを`packages/`外へ完全退避・ローカルインデックスキャッシュ削除の上でBoards Manager経由インストール実施。`hello_world`(Blink)・`test_combined_peripherals.ino`とも実機で正常動作を確認済み
- **v0.2.2のLinux実機検証: 成功**（今回の修正の本来の目的）。Boards Manager上で0.2.2が表示されない問題が発生したが、ローカルキャッシュのクリアがうまくいっていなかっただけと判明（ユーザー側で再度クリアして解決）。0.2.2をインストールし、Blinkスケッチのビルド〜実機書き込み〜実行まで成功を確認。**これでLinux対応が実機検証済みとなり正式サポート確定**（残りのPendingタスク#1が解消）
- **v0.2.2のWindows実機検証: 成功**。初回試行時はBoards Manager経由のダウンロードがネットワークタイムアウト（`Client.Timeout exceeded while awaiting headers`、GitHub側のURLは`curl`で200確認済みだったためWindows機側の一時的なネットワーク問題と判断）で失敗したが、時間を置いての再試行で解消し、動作確認完了と報告。**これでv0.2.2はmacOS・Windows・Linuxの3プラットフォームすべてで実機検証済み**
- **方針変更: TUTORIAL.md/TUTORIAL.ja.mdからバージョン番号を削除**: ユーザー指示で、タイトル・本文中の「(v0.2.1)」等のバージョン表記をすべて削除（英日両方）。**今後もチュートリアルにバージョン番号を含めない方針** — リリースのたびにタイトルを更新し忘れて古いバージョン表記のまま放置される問題（このセッションで実際に2回発生: 「チュートリアルが(v0.2.0)になってた」の指摘、その後v0.2.1→v0.2.2の際も同じ表記が残っていた）を構造的に無くすための判断。バージョン間の変更点を知りたい場合はCHANGELOG.mdへ誘導する形は維持

## v0.2.1 で作業中の内容（`prepare0.2.1` ブランチ→`main`マージ済み・2026-08-12リリース済み）

### リリース後: TUTORIAL.md/TUTORIAL.ja.mdの更新
ユーザーから「チュートリアルが(v0.2.0)になってた」と指摘。タイトルのバージョン表記だけでなく、本文もv0.2.0時点の内容のままで、v0.2.1で追加された機能のセクションが無いことが判明。「追加された機能はチュートリアルとして必要か」との問いに対し、このチュートリアルは「ペリフェラルを動かしてみる」実践ガイドでAPI網羅が目的のAPI_COMPATIBILITY.mdとは役割が違う、という観点で選別を提案:
- **`String`クラス**: 初心者が最初に書く実用的なスケッチで頻繁に使う基礎的な型のため、新規セクション「2.3. Strings」として追加（Serial出力セクションの直後、以降のセクション番号を2.4〜2.13に振り直し）
- **`INPUT_PULLDOWN`**: 既存の「Digital input and interrupts」セクションに一言追記のみ
- **Serial入力（`parseInt`等）**: 既存の「Serial output」セクションに`Serial.available()`/`parseInt()`の短い例を追記
- **`Print`/`Stream`抽象基底クラス、fast-GPIOレジスタ、`Wire.end()`、`PROGMEM`/`F()`、`Printable`**: ライブラリ作者向け・上級者向け機能のため追加しないと判断（API_COMPATIBILITY.mdで十分カバー済み）

ユーザー承認のうえ実施。英語版・日本語版の両方に同じ変更を反映（セクション番号・TOCアンカーとも整合性確認済み）。新規に書き起こしたStringスニペットは実際に`arduino-cli compile`でコンパイル確認してから掲載（ローカル開発用symlinkをBoards Manager実機検証のため一時退避していたため、`0.2.1-dev`として復元してから実施）。

また、Linux対応に関する古い記述（「Linuxはまだ未対応」「将来のリリースで予定」）も、v0.2.1で実際にLinux対応をリリースに含めた（実機未検証）という現状に合わせて両言語とも修正。

### delayMicroseconds() 実装
- v0.2.0公開後に`delayMicroseconds()`が未対応であることが判明。`delay()`と同じパターンで、r01libに既存の`wait_us()`（`mcu.h`/`mcu.cpp`、SDKの`SDK_DelayAtLeastUs()`ベース）を呼ぶだけの実装として追加
- `arduino.h`（3箇所の同期コピー）に宣言追加、`arduino_main.cpp`（2箇所の同期コピー）に実装追加
- 確認用スケッチ: `examples/Arduino_compatible_API/test_delayMicroseconds/`（`micros()`で前後を計測し、要求値との比較・WARNING表示付き）。実機確認済み
- README.mdのAPI対応表にも追加

### Arduino APIギャップ調査と`String`クラス新規実装
- v0.2.0公開後、Arduinoで標準的とされるAPIのうち未対応のものがないか総点検（Explore agentに依頼して網羅的に調査）。抜けていたもの: `detachInterrupt()`、`yield()`、ctype.h系ラッパー（`isAlpha`等）、`analogReference()`、`analogReadResolution`/`analogWriteResolution`、`String`クラス、`Serial.flush()`/`peek()`/`setTimeout()`/`readBytes()`/`parseInt()`等のStream系ヘルパー。`pow`/`sqrt`/`sin`/`cos`/`tan`は`arduino.h`が`<math.h>`を読み込み済みのため対応不要と判明
- 上記のうち`String`クラスをまず実装。本家ArduinoCore-avr/ArduinoCore-APIの`WString`（LGPL 2.1）を移植する案と、独自にゼロから書く案をユーザーに提示し、**独自実装（MITのまま統一）を選択**（本家移植だとその1ファイルだけLGPL表記を残す必要が出るため）
- 新規ファイル `arduino_string.h`/`arduino_string.cpp`（`arduino_layer/`に新規、`variants/frdm_mcxa153/include/`にはヘッダのみ同期 — `.cpp`実装は元々`hardware/`側には置かない構成のため）
- コンストラクタ（`const char*`, `std::string`, `char`, 数値各種＋基数/小数桁指定）、`+`/`+=`/`concat`、比較演算子、`c_str`/`length`/`isEmpty`、`charAt`/`operator[]`、`indexOf`/`lastIndexOf`/`substring`/`startsWith`/`endsWith`、`replace`/`remove`、`toUpperCase`/`toLowerCase`/`trim`、`toInt`/`toFloat`/`toDouble`を実装。ヒープ確保は`new`＋`_alloc_copy()`で毎回exact-fit再確保する単純な方式（本家のcapacity先読み最適化はなし、実用上は問題ない想定）
- double→文字列変換は`SerialClass::_print_double()`と同じ整数演算ベースの手法（nano.specsの`snprintf`が`%f`非対応のため）をローカルに複製して実装（`dtoa()`ヘルパー）
- `SerialClass::print(const String&)` / `println(const String&)` オーバーロードを追加
- ビルド設定: `MCUXpresso_project/.../Debug/arduino_layer/subdir.mk`に`arduino_string.cpp`をCPP_SRCS/CPP_DEPS/OBJS/cleanターゲットへ追加
- 確認用スケッチ: `examples/Arduino_compatible_API/test_String/`（連結・数値変換・検索・置換・大小文字変換・trim等を`OK`/`FAIL`判定付きで一通り検証）。実機確認済み、全項目OK
- README.mdのAPI対応表にも追加（WStringの移植ではなく独自実装である旨を明記）

### detachInterrupt() 実装
- ギャップ調査で判明した2件目。既存の`attachInterrupt()`はピンごとの管理テーブルを持たず、呼ぶたびに新しい`InterruptIn`をnewしてリークする作りだった（`digitalWrite`/`pinMode`用の`digital_pins[]`に相当するものが割り込み側にはなかった）ため、`detachInterrupt()`の実装にはまずこの管理テーブル追加が前提として必要だった
- `arduino_io.cpp`に`interrupt_pins[]`テーブルを新設（`digital_pins[]`と同じ`MAX_DIGITAL_PINS`サイズ）。`attachInterrupt()`は既存インスタンスがあれば再利用するよう修正（副次的にリークも解消）、`detachInterrupt()`はテーブルから該当ピンの`InterruptIn`を引いて新設の`disable()`を呼ぶ
- r01lib側: `InterruptIn`クラスに`disable()`メソッドを新設（`InterruptIn.h/.cpp`）。`PORT_SetPinInterruptConfig(..., kPORT_InterruptOrDMADisabled)`（`FSL_FEATURE_PORT_HAS_NO_INTERRUPT`環境では`GPIO_SetPinInterruptConfig(..., kGPIO_InterruptStatusFlagDisabled)`）でハードウェアの割り込み設定を無効化し、IRQディスパッチ用の`cb_table[][]`エントリもクリア
- 確認用スケッチ: `examples/Arduino_compatible_API/test_detachInterrupt/`（SW2を3回押すとdetach→3秒後に自動re-attach、という流れ）。実機確認済み — detach中の押下は無反応、re-attach後は正常に再開することを確認
- README.mdのAPI対応表にも追加

### Serial.flush() 実装
- ギャップ調査で判明した3件目。r01libの`Serial`クラスにTXリングバッファ（`_tx_head`/`_tx_tail`、256バイト）はあったが、送信完了を待つ手段がなかった
- `Serial::flush()`をr01lib側に新設（`Serial.h/.cpp`）。まずTXリングバッファが空になるまでスピンウェイトし、その後LPUARTの`kLPUART_TransmissionCompleteFlag`（ソフトウェアバッファではなくハードウェアのシフトレジスタが実際に送信完了したか）が立つまで待つ、という2段階の待ち合わせ。バッファが空でも直近の1バイトはまだ物理的に送信中の可能性があるため
- `SerialClass::flush()`は単純なパススルー
- 確認用スケッチ: `examples/Arduino_compatible_API/test_Serial_flush/`（Serial1を9600bpsで使い、`flush()`が実際にブロックした時間を計測してビット数から計算した理論値と比較）。実機確認済み — 実測24799/24002/23914µs、理論値23958µsとほぼ一致し、ソフトウェアバッファの空きだけでなくハードウェア送信完了まで正しく待っていることを確認
- README.mdのAPI対応表にも追加

### Serial.peek() 実装
- ギャップ調査で判明した4件目。RXリングバッファ（`_rx_head`/`_rx_tail`）から`_rx_tail`を進めずに次の1バイトを覗き見るだけの実装。`SerialClass::begin()`が常に`attach([]{}, RxIrq)`を呼ぶため、`Serial`/`Serial1`では常にリングバッファモードが有効で問題なく使える。コールバック未登録時（このプロジェクトでは実質発生しない経路）は-1を返す
- 確認用スケッチ: `examples/Arduino_compatible_API/test_Serial_peek/`（Serial1ループバックで"AB"を送信し、`peek()`を2回呼んでも`available()`が変化しないこと、`read()`後は次のバイトが見えることを検証）。実機確認済み、全項目OK
- README.mdのAPI対応表にも追加

### Serial Stream系ヘルパー実装（setTimeout/readBytes/readBytesUntil/parseInt/parseFloat/find）
- ギャップ調査で判明した5件目、これでリストの中〜高優先度項目が一通り完了
- Arduino層（`arduino_serial.h/.cpp`）のみで完結する実装。r01lib側の変更は不要 — 既存の`read()`/`peek()`/`millis()`を組み合わせたポーリングベース
- `_timed_read()`/`_timed_peek()`という共通ヘルパーを新設（`millis()`基準のタイムアウト付きでデータを待つ）。`parseInt()`/`parseFloat()`は共通の`_parseNumber(bool allow_decimal)`ヘルパーに集約し重複を回避（先頭の非数字をスキップ→符号→整数部→小数点（許可時）→小数部、という状態遷移）
- `find()`は素朴な逐次一致（KMP等の最適化はなし、実用上問題ない想定）
- ビルド時に`arduino_serial.cpp`で`millis()`が未宣言というエラーが発生 — 従来`arduino_serial.cpp`は`arduino_serial.h`/`arduino_io.h`のみincludeしており`millis()`宣言元の`arduino.h`を直接includeしていなかったため。`arduino_serial.cpp`に`#include "arduino.h"`を追加して解消（include guardがあるため循環includeにはならない）
- 確認用スケッチ: `examples/Arduino_compatible_API/test_Serial_stream_helpers/`（Serial1ループバックで各関数を検証、最後にタイムアウトパス（`setTimeout(500)`未達時の待ち時間）も実測）。実機確認済み、全項目OK — タイムアウト実測値は設定通り500ms
- README.mdのAPI対応表にも追加

### 残りの低優先度ギャップ対応（analogReference / analogRead・WriteResolution / yield / ctype.h系）
- ギャップ調査リストの最後の項目群。これで洗い出した抜けはすべて対応完了
- `analogReference(uint8_t mode)`: no-opスタブ（`arduino_analog.h/.cpp`）。このボードのLPADCリファレンス電圧はハードウェアで固定（`AnalogIn.cpp`で`kLPADC_ReferenceVoltageAlt3`固定）でユーザー切り替え不可のため、互換性のための宣言のみ
- `analogReadResolution(int bits)` / `analogWriteResolution(int bits)`: no-opではなく実際にスケーリングする実装。`adc_resolution_bits`（デフォルト10）/`pwm_resolution_bits`（デフォルト8）を静的変数として保持し、`analogRead()`は`read_u16() >> (16 - adc_resolution_bits)`、`analogWrite()`は`(1 << pwm_resolution_bits) - 1`を上限にスケーリングするよう変更。1-16の範囲にクランプ
- `yield()`: `arduino.h`にinline no-opスタブとして追加。本コアはRTOSなしの単純ループ構成で協調スケジューラが存在しないため、譲る先がない
- ctype.h系ラッパー: `arduino.h`に`<cctype>`をinclude追加し、`isAlpha`/`isAlphaNumeric`/`isAscii`/`isWhitespace`/`isControl`/`isDigit`/`isGraph`/`isLowerCase`/`isPrintable`/`isPunct`/`isSpace`/`isUpperCase`/`isHexadecimalDigit`をinline関数として追加（標準`<cctype>`関数の薄いラッパー、`isAscii`のみ`newlib`の`isascii()`に依存せず`(unsigned)c < 128`で自前実装）
- 確認用スケッチ: `examples/Arduino_compatible_API/test_analog_resolution_and_misc/`（A0の同一信号を10bit/12bitで読み比べ約4倍の関係を確認、ctype.h系は既知の文字で網羅的に検証）。実機確認済み、全項目OK
- README.mdのAPI対応表にも追加

### Linux対応: upload.shのLinkServer探索ロジック強化
- ローカルにクローン済みの`ArduinoCore-zephyr`（`/Users/tedd/dev/ArduinoCore/ArduinoCore-zephyr/`, Apache License 2.0）の`tools/upload_pyocd_or_linkserver.sh`を参照し、`upload.sh`のLinux分岐を強化
- 旧実装: `which LinkServer`を先に試し、無ければ固定パス`/usr/local/LinkServer/LinkServer`にフォールバックするだけだった
- 新実装: 固定パス`/usr/local/LinkServer/LinkServer`を最優先、次にバージョン付きインストールディレクトリ`/usr/local/LinkServer_<version>`（LinkServerのインストーラが実際に使う命名規則、`sort -V`で最新版を選択）、最後に`PATH`（`command -v`）にフォールバック。存在確認も`-f`（ファイル存在）から`-x`（実行可能）に強化
- macOS分岐は変更なし。ローカルの実LinkServerインストール（`/Applications/LinkServer_26.6.137/LinkServer`）で探索ロジックの回帰がないことをdry-runで確認済み
- `LICENSE`のThird-Party Noticesに、この探索ロジックがArduinoCore-zephyrから移植したものである旨を追記
- **注意**: これはコードの改善であり、実際にLinux環境上でBoards Managerインストール〜ビルド〜書き込みまでの一連の流れを検証したわけではない。実機（実OS）での検証は引き続き未実施（残りのPendingタスク#1のまま）

### 2周目のAPI互換性精査と「すぐ対応するもの」実装（Wire/SPI/String/Serial）
- 1周目のギャップ調査（言語リファレンスの関数群）が完了したのを受け、Wire/TwoWire・SPI・Stringクラス・Print系の完成度を2周目として精査（Explore agentに依頼）
- **バグ発見・修正**: `SPI.beginTransaction()`は`SPISettings`の`clock`/`dataMode`はハードウェアに反映していたが、`bitOrder`（MSBFIRST/LSBFIRST）は保存されるだけで一切適用されていなかった。r01lib側の`SPI`クラスに`bit_order()`メソッドを新設（`spi.h/.cpp`、`masterConfig.direction`を書き換えて`LPSPI_MasterInit`し直す、`mode()`と同じパターン）し、`beginTransaction()`から呼ぶよう修正
- **副次的に発見したもう1つの不整合**: `arduino_spi.h`が独自定義していた`enum endian { MSBFIRST=0, LSBFIRST=1 }`が、`arduino.h`側の`#define LSBFIRST 0 / #define MSBFIRST 1`（本家Arduino標準値）と**値が逆**だった。マクロは`arduino.h`内で`arduino_spi.h`のinclude後に定義されるため、スケッチ側で`MSBFIRST`と書くとマクロ経由で値1になる一方、`SPISettings`のデフォルトコンストラクタ内（`arduino_spi.h`自身、マクロ未定義の時点で解決）ではenum経由で値0になる、という食い違いがあった。enumの値を`LSBFIRST=0, MSBFIRST=1`に修正して整合させた
- **SPI**: `end()`（`spi`インスタンスを`delete`）、`transfer16()`（現在の`bitOrder`に応じてMSB/LSBどちらのバイトを先に送るか切り替え）、`usingInterrupt()`/`notUsingInterrupt()`（no-opスタブ）を追加。`beginTransaction()`内の`static`ローカル変数だった`last_clock`/`last_mode`を`SPIClass`のメンバ変数に変更（`transfer16()`から現在の設定を参照する必要があったため）
- **Wire**: `setClock(uint32_t)`を追加。`begin()`内のI3C/I2C分岐ロジック（BusFault修正時に確立したI3Cの3引数`frequency()`呼び出し）をそのまま再利用
- **Serial**: `readString()`/`readStringUntil(char)`を追加（`String`クラスと`_timed_read()`を組み合わせるだけ）
- **String**: `reserve()`（no-op、常にtrue。このクラスはconcat/assign毎にexact-fit再確保する設計のため予約する容量という概念がそもそもない）、`getBytes()`/`toCharArray()`、`startsWith(s, offset)`オーバーロードを追加
- 確認用スケッチ: `test_SPI_bitorder_end_transfer16`（MOSI-MISOループバック配線要）、`test_Wire_setClock`（オンボードP3T1755、配線不要）、`test_Serial_readString`（Serial1 D1-D0ジャンパ要）。3本とも実機確認済み、全項目OK
- README.mdのAPI対応表を全項目更新。**I2Cスレーブモード**（`Wire.begin(address)`, `onReceive`, `onRequest`）は未対応であることを❌付きで明記 — r01lib側にスレーブ用I2C/LPI2Cドライバが一切存在せず、Arduino層だけでは実装不可能で新規の低レベルドライバ開発が必要という規模の大きさから、既知の制限事項として記録

### 中優先度ギャップ対応（SPIレガシーAPI、Stringの64bit対応）
- 2周目の精査で「中優先度」に分類していた残り項目
- **SPI**: `setBitOrder()`/`setDataMode()`/`setClockDivider()`（pre-1.6世代のレガシーAPI、`SPISettings`/`beginTransaction()`を使わず即座にハードウェアへ反映する方式）を追加。`setClockDivider()`はAVRの`SPI_CLOCK_DIVn`定数（レジスタエンコーディングが非線形なので、定数値をそのまま除数として使わずlookup table的にswitch文で分周値へ変換）をサポートするが、除算対象はAVRの`F_CPU`ではなくr01lib SPIの`master_clk_freq`（このボードのSPIペリフェラル入力クロック、新設した`clock_freq()`アクセサ経由で取得）。この違いはREADMEにも明記
- **String**: `long long`/`unsigned long long`のコンストラクタ・`concat`・`operator+=`を追加。実装は既存の`long`/`unsigned long`版と同じパターン（`snprintf`の`%lld`/`%llu`/`%llx`/`%llo`、整数フォーマットなのでnano.specsの浮動小数点非対応制約とは無関係で問題なし）
- 確認用スケッチ: `test_SPI_legacy_api`（MOSI-MISOループバック配線要、legacy API切り替え後もtransferが正常動作することを確認）、`test_String_64bit`（配線不要、32bit longをオーバーフローする値で64bit経路が実際に使われていることを確認）。実機確認済み、全項目OK

### 3周目のAPI互換性精査と3件のバグ修正（BIN基数、Serial.write、attachInterrupt LOW）
- 2周目で見つけたSPIバグの修正パターンに味を占め、3周目としてSerial print系・write系・PROGMEM・attachInterruptモード・`ARDUINO`系マクロを精査（Explore agentに依頼）。3件の実バグと3件の未対応機能ギャップ（PROGMEM/F()、`#define ARDUINO`、`ARDUINO_ARCH_*`系マクロ、いずれもCortex-M機種では実害が小さいと判断し今回は見送り）が判明
- **バグ1: `Serial.print(x, BIN)`が無言で10進数を返す**。`_print_num`/`_print_unum`/`_print_num64`/`_print_unum64`（`arduino_serial.cpp`）はいずれも`DEC`/`HEX`/`OCT`だけをsnprintfの書式指定で分岐し、それ以外（`BIN`含む）は`else`で10進フォーマットにフォールバックしていた（snprintfに`%b`相当がないため）。任意基数（2〜36）対応の`_utoa_radix()`ヘルパーを新設し、この`else`分岐を置き換えて解消
- **同じバグが`String`クラスの数値コンストラクタにも独立して存在**（`arduino_string.cpp`、`String::String(long, base)`等の4つの整数コンストラクタ）。ユーザーの実機テストで`Serial.print(255, BIN)`は直っているのに`String(255, BIN) == "11111111"`が`FAIL`する、という形で発覚 — Serial側だけ直して見落としていた。同じ`_utoa_radix`ヘルパーを`arduino_string.cpp`側にも複製し（別の翻訳単位なので共有不可、既存の`dtoa()`と同じ扱い）、4つのコンストラクタすべてを修正
- **バグ2: `Serial.write()`のオーバーロード不足＋r01lib実装の隠蔽**。`SerialClass`は`write(uint8_t c)`（戻り値`void`）しか宣言しておらず、C++の名前隠蔽ルールにより基底クラス`Serial`の`write(const uint8_t*, size_t)`（一括書き込み）が完全に不可視化されていた。`write(uint8_t)`（戻り値を本家準拠の`size_t`に変更）、`write(const uint8_t*, size_t)`、`write(const char*, size_t)`、`write(const char*)`の4オーバーロードをすべて`SerialClass`自身に明示的に宣言する形で解消（`using`宣言だと基底の`status_t`返り値がそのまま漏れて`size_t`として誤解釈される問題があるため、ラッパーとして書き直した）
- **バグ3: `attachInterrupt(pin, isr, LOW)`が無言でRISING扱いになる**。このプロジェクト独自の定数番号`RISING=0/FALLING=1/CHANGE=2`が、デジタルレベル定数`LOW`（`false`=0）と数値衝突していた（本家Arduinoは`CHANGE=1/FALLING=2/RISING=3`で`LOW=0`を意図的に空けてある）。定数を本家と同じ番号体系に振り直し、r01libに`InterruptIn::low()`（`kPORT_InterruptLogicZero`によるレベルトリガー割り込み）を新設して`case LOW:`を正式サポート
- 確認用スケッチ: `test_Serial_BIN_and_write`（Serial1 D1-D0ジャンパ要、BIN基数の期待値比較＋write系の往復確認、null バイトを含むバッファでcount-basedであることも確認）、`test_Interrupt_LOW`（配線不要、SW2長押しでカウンタが数十万回増えることを確認 — エッジトリガーなら数回で止まるはずが374,533回増加し、レベルトリガーとして機能していることを実証）。実機確認済み、全項目OK
- README.mdのAPI対応表を更新（`attachInterrupt`にLOW追加、`Serial.write`の4オーバーロード明記、BINバグ修正済みである旨明記）

### 4周目のAPI互換性精査と5項目実装（Wire.end、find/findUntil、availableForWrite、INPUT_PULLDOWN、OUTPUT_OPENDRAIN）
- 3周目までで見つかったバグ・機能ギャップがすべて解消したのを受け、4周目としてWire.end/Serial.availableForWrite/Stream系findの拡張オーバーロード/INPUT_PULLDOWN・OUTPUT_OPENDRAIN pinModeを精査（Explore agentに依頼）。EEPROM・Stream::flush()のRXクリア相当は「本家にも存在しない・対応不要」と判明、5項目を実装
- **`Wire.end()`**: `TwoWire`に新設（`arduino_i2c.h/.cpp`）。直近実装した`SPIClass::end()`と同じパターンで`delete i2c; i2c = nullptr;`。r01libの`I2C::~I2C()`/`I3C::~I3C()`は既に`LPI2C_MasterDeinit`/`I3C_MasterDeinit`を呼ぶ実装済みのデストラクタを持っていたため、Arduino層に配線するだけで済んだ
- **`Serial.find(target, length)` / `findUntil(target, terminator)`**: 既存の`find(const char*)`と同じ素朴な逐次一致方式（KMP等の最適化なし）で追加。`findUntil`はtarget側とterminator側の2本のマッチャーを並行して回し、terminatorが先に完成したら`false`で早期終了
- **`Serial.availableForWrite()`**: これまでr01lib `Serial`クラスにはTXバッファの空き状況を返すAPIとして`bool writable()`（1バイト分の空きがあるか）しかなかった。`available()`のRXリングバッファ残量計算（`(_rx_head - _rx_tail) & (RX_RING_BUF_SIZE - 1)`）と同じパターンで`size_t Serial::availableForWrite()`を新設し、使用中バイト数からバッファ容量（255＝256バイトのリングバッファの実効容量、満杯検出のため1バイト分予約）を引いて返すよう実装。`SerialClass`側に`int availableForWrite()`として露出
- **`INPUT_PULLDOWN` / `OUTPUT_OPENDRAIN`**: r01libの`DigitalInOut::PinMode`には元々`PullDown`（0x2）・`OpenDrain`（0x8）が存在していたが、Arduino層の`pinMode()`が`INPUT_PULLUP`しか見ておらず、他のモードは`DigitalInOut::mode()`実装（`PORT_SetPinPullUpDown`/`PORT_SetPinOpenDrain`をビットマスクとして独立に見る作り）まで到達できなかった。`arduino_io.h`に`INPUT_PULLDOWN = 0x20`・`OUTPUT_OPENDRAIN = 0x30`を追加（既存の`INPUT_PULLUP = 0x10`と同様、`OUTPUT=1`と衝突しない値）、`pinMode()`のモード判定を拡張。既存ピン再利用パス（`digital_pins[pin_num] != nullptr`のとき）でも`->mode(pin_mode)`を呼ぶよう変更し、同一ピンに対して`pinMode()`を呼び直した際にpull/open-drain設定も更新されるようにした（従来は方向切り替えのみでpull設定が反映されなかった）
- 確認用スケッチ: `examples/Arduino_compatible_API/test_Wire_end_find_availForWrite_pullmodes/`（オンボードP3T1755でWire1.end()前後の読み取りを比較、Serial1ループバックでfind/findUntilを検証、availableForWriteをバースト書き込み前後で比較、D4フローティングピンでPULLDOWN/PULLUP切り替えを検証、D2-D3ジャンパでOUTPUT_OPENDRAINの真のオープンドレイン特性——D3をPULLDOWNにした状態でD2をHIGHにしても押し上げられずLOWのまま、という push-pull出力とは区別できる挙動——を検証）

### 実機バグ発見・修正: `Wire.end()`（I3C使用時）でBusFault/ハング
上記5項目の実機確認1発目で判明。`Wire1.end()`を呼ぶと「Wire1.end() called」の出力直前で無応答になる不具合が発生
- **原因**: `TwoWire::end()`の`delete i2c`は仮想デストラクタ経由で正しく`I3C::~I3C()`（`I3C_MasterDeinit`）→`I2C::~I2C()`の順にチェーンされるが、`I2C::~I2C()`は無条件に`LPI2C_MasterDeinit( unit_base )`を呼んでいた。I3C経由でI2Cモードとして使う場合、ベースクラス委譲コンストラクタ`I2C(sda, scl, no_hw=true)`は`if (no_hw) return;`でハードウェア初期化を完全にスキップし`unit_base`を未初期化のまま残す（v0.2.0で発覚した`TwoWire::begin()`のBusFaultバグと全く同じ未初期化`unit_base`が根本原因）。今回は仮想デストラクタなので`frequency()`のような隠蔽では回避できず、`I2C::~I2C()`が必ず呼ばれてしまう構造的な問題。これまで`I2C`/`I3C`インスタンスを`delete`するコードパスがコードベース中に一つも存在しなかったため、`Wire.end()`の追加で初めて顕在化した
- **修正**: `I2C`クラスに`bool _no_hw`メンバを新設（`i2c.h`）、コンストラクタで`no_hw`引数の値を保持（`i2c.cpp`）。デストラクタで`_no_hw`が立っていれば`LPI2C_MasterDeinit`/`I2C_MasterDeinit`呼び出しをスキップするよう修正（I3Cの場合は`I3C::~I3C()`が既に`I3C_MasterDeinit`で正しく後始末しているため、ベースクラス側で何もすることがない）
- ヘッダ同期・ライブラリ再ビルド・`test_Wire_end_find_availForWrite_pullmodes`/`test_combined_peripherals`/`test_Wire_setClock`のコンパイル確認済み。実機再検証済み — `Wire1.end()`後もハングせず、`begin()`し直して正常読み取り継続を確認

### 4周目5項目、実機確認完了
`test_Wire_end_find_availForWrite_pullmodes.ino`を実機で実行、全項目OK（`Wire1.end()`前後の温度読み取り、`availableForWrite`のバースト/flush前後の増減、`find(target,length)`/`findUntil()`の早期終了、`INPUT_PULLDOWN`/`INPUT_PULLUP`のフローティングピン読み取り、`OUTPUT_OPENDRAIN`の真のオープンドレイン特性）
- README.mdのAPI対応表を更新（`pinMode`にPULLDOWN/OPENDRAIN追記、`Serial.find(len)`/`findUntil`/`availableForWrite`/`Wire.end`を新規追加）

### 5周目のAPI互換性精査と4項目実装（String operator+数値版、Printable、NOT_AN_INTERRUPT、fast GPIOレジスタアクセス）
- 4周目までの傾向（見つかる項目の優先度が徐々に下がってきている）についてユーザーから「優先度の低いものまで出てきたということか、それとも高優先度の取りこぼしがあったということか」と問われ、1〜3周目は実バグ・Stringクラス丸ごと欠落等の高優先度、4〜5周目はニッチな項目に移ってきている旨を回答。Explore agentへの監査はチェックリスト式で聞いた観点にしか答えないため高優先度の見落としを完全には否定できないとも説明し、次の一手としてサードパーティArduinoライブラリの実地コンパイルテストを提案、ユーザーが承認
- 5周目監査で見つかった6項目のうち、`SPI.transfer(void*,size_t)`は既に実装済みと判明。残り5項目のうち4項目を実装（`Wire.setWireTimeout`系は後述の理由で見送り）
- **`String`の free `operator+`数値版**: `concat()`/`operator+=`は`int`/`unsigned int`/`long`/`unsigned long`/`long long`/`unsigned long long`/`float`/`double`/`F()`まで揃っていたが、対応する free `operator+`（`String + int`等）が`String`/`const char*`/`char`の3種類しかなく、`String s = "x=" + someInt;`のような一般的なイディオムがコンパイルできなかった。既存の`operator+(String lhs, char rhs) { lhs += rhs; return lhs; }`と同じワンライナーパターンで9個追加（数値8種＋`F()`版）
- **`Printable`インターフェース**: このプロジェクトには元々`Print`という抽象基底クラスが存在せず（`SerialClass`が直接の具象クラス）、実質`Print`を名乗れるクラスは`SerialClass`のみだったため、`using Print = SerialClass;`という型エイリアスとして`Print`を新設（`arduino_serial.h`）。`class Printable { virtual size_t printTo(Print&) const = 0; };`を本家と同じ形で追加し、`SerialClass::print`/`println(const Printable&)`を実装（`p.printTo(*this)`を呼ぶだけ）
  - **判明した制約**: 本家ArduinoのPrint系クラスは`print()`/`println()`が全て`size_t`（書き込みバイト数）を返す設計で、サードパーティライブラリの`printTo()`実装は`size_t n = 0; n += p.print(x); ...; return n;`という累算イディオムを多用する。しかしこのプロジェクトの`SerialClass::print()`/`println()`はほぼ全て`void`を返す設計（`write()`のみ`size_t`）のため、このイディオムを使う`printTo()`実装はそのままではコンパイルが通らない。全`print()`/`println()`オーバーロード（约26個）を`size_t`返却に作り直すのは影響範囲が大きすぎるため今回は見送り、既知の制約としてREADMEに明記
- **`NOT_AN_INTERRUPT`**: 定数を`-1`として追加（`arduino_io.h`）。このMCUは有効なGPIOピンなら基本的にどれでも割り込み対応可能なため、`digitalPinToInterrupt()`の実装（`return pin_num;`）自体は変更せず、定数だけ追加（この定数をチェックするスケッチがコンパイルは通るように、という互換性目的）
- **`digitalPinToPort`/`digitalPinToBitMask`/`portOutputRegister`/`portInputRegister`/`portModeRegister`**: NeoPixel系の高速ビットバングライブラリ向け。r01libの`DigitalInOut`が既に内部で保持している`gpio_n`（`GPIO_Type*`）・`gpio_pin`（ビット番号）に`public`アクセサ`gpio_base()`/`gpio_bit()`を新設（`io.h`）。Arduino層は`pinMode()`で既に生成済みの`digital_pins[]`エントリからこれを読み出すだけ（`pinMode()`未実行のピンは`nullptr`/`0`を返す——このプロジェクトは元々`digitalWrite`/`digitalRead`自体が`pinMode()`未実行だと無反応になる設計のため、既存の制約と整合）。レジスタは`GPIO_Type`の`PDOR`（出力、R/W）/`PDIR`（入力、読み取り専用）/`PDDR`（方向、1=OUTPUT）を採用——AVRの`PORTx`/`PINx`/`DDRx`と同じ「単一R/Wレジスタ」方式に対応する自然な選択（`PSOR`/`PCOR`のような書き込み専用atomicセット/クリアレジスタも存在するが、AVR互換の意味論に合わせて`PDOR`を採用）
- **見送った項目**: `Wire.setWireTimeout()`/`clearWireTimeoutFlag()`/`getWireTimeoutFlag()`はユーザーに実装せず見送ることを提案予定（このメッセージ作成時点では未提示）。理由: r01libの`I2C::write_core()`/`read_core()`はSDKの`LPI2C_MasterStart`/`Send`/`Receive`/`Stop`という完全にブロッキングなSDK関数を直接呼んでおり、実際のバス ハング（スレーブがクロックストレッチし続ける等）はほぼ確実にこれらSDK関数の内部ポーリングでスタックする。Arduino層だけでタイムアウト値とフラグを保持する「見せかけの」実装は、ユーザーに「タイムアウトで守られている」という誤った安心感を与えるだけで実際のハングを防げないため、正直な実装のためにはr01libのブロッキング呼び出し自体にデッドライン機構を組み込む必要があり、今回のスコープを超える規模と判断
- 確認用スケッチ: `examples/Arduino_compatible_API/test_String_plus_numeric_Printable_fastGPIO/`（`String + int/long/long long/unsigned long/float/F()`の連結確認、`Printable`を実装したカスタムクラス`Point`を`Serial.println()`に直接渡して視覚確認、`NOT_AN_INTERRUPT`の値と実ピンとの非衝突確認、D2-D3ジャンパでfast GPIOレジスタ直接操作がdigitalWrite相当に振る舞うか——`portOutputRegister`への書き込みが実際にD3で観測できるか、`portInputRegister`が自分自身の状態を正しく反映するか、`portModeRegister`がOUTPUT方向を正しく示すか——を検証）。全examplesの回帰コンパイルも実施、問題なし
- README.mdのAPI対応表を更新（`digitalPinToInterrupt`/`NOT_AN_INTERRUPT`、fast GPIOレジスタ系、`String`の`operator+`数値版、`Printable`インターフェース（`print()`がvoidを返す制約を明記）を追加）

### サードパーティArduinoライブラリの実地コンパイルテスト → Print/Stream抽象基底クラス新設
5周目完了後、チェックリスト式監査の限界（聞いた観点にしか答えない）を補うため、ユーザー提案で実際に有名なサードパーティライブラリを`arduino-cli compile`してみる方針に転換。Adafruit NeoPixel/ArduinoJson/OneWire/Adafruit BusIO/Adafruit Unified Sensor/LiquidCrystal/Servo/DHT sensor libraryをインストールし最小スケッチでコンパイルテストした結果、NeoPixel・OneWireは成功したが、**ArduinoJson・LiquidCrystal・DHT（Adafruit_Sensor経由）が同一の根本原因で失敗**することが判明: `fatal error: Print.h: No such file or directory` / `'Stream' was not declared in this scope`。このプロジェクトには本家Arduinoにある抽象基底クラス`Print`/`Stream`が実在せず、`Printable`実装時（前回セッション）に`using Print = SerialClass;`という型エイリアスで済ませていたため、`class Foo : public Print`という一般的なパターン（`LiquidCrystal`、ArduinoJson内部の`StringBuilderPrint`、`Adafruit_Sensor`等）がSerialClassの「TX/RXピン必須コンストラクタ」に阻まれてコンパイルできなかった

- **LGPL移植 vs 独自実装の再検討**: ユーザーから「Print/Streamはハードウェアから独立した層なので本家から持ってこられないか」と提案。本家`Print.cpp`/`Stream.h`はArduinoCore-avr/API由来のLGPL 2.1で、`String`のとき（WString移植 vs 独自実装）と同じ論点だったため、LGPL 2.1の実際の義務（コピー・改変した該当ファイル自体はLGPL 2.1でライセンスし直す必要があり「明示するだけ」では済まない、一方それを使う側はMITのままでよい）を説明。その上で「独自実装では中身の互換性が担保できないのでは」との質問に対し、サードパーティ側が依存するのはクラス階層の形（メソッド名・シグネチャ・virtual dispatch）であって著作権保護される「中身」ではなく、かつ実際の振る舞い（数値print・parseInt等）は既にこのプロジェクトが独自実装済み・実機検証済みのコードであるため、移すだけで互換性は担保できると回答。ユーザー了承のうえ独自実装（MIT継続）で新設する方針に決定

- **新規ファイル**: `arduino_layer/Printable.h`（`Print`前方宣言のみ）、`Print.h`/`Print.cpp`（抽象`Print`基底クラス。`write(uint8_t)`のみ純粋仮想、`write(const uint8_t*,size_t)`はデフォルト実装ありの仮想関数、`print()`/`println()`群・`_print_num`系・`_utoa_radix`ヘルパーは全て旧`SerialClass`から移設し`size_t`返却に変更、DEC/HEX/OCT/BINマクロもここに集約）、`Stream.h`/`Stream.cpp`（`Print`を継承する抽象`Stream`基底クラス。`available()`/`read()`/`peek()`が純粋仮想、`find`/`findUntil`/`parseInt`/`parseFloat`/`readBytes`/`readString`等の`_timed_read`ベース実装も旧`SerialClass`から移設）
- **`arduino_serial.h`/`.cpp`の縮小**: `SerialClass`を`class SerialClass : public Serial, public Stream`に変更。旧来あった`print`/`println`/`find`/`parseInt`等の宣言・実装を全削除し、Stream/Printの必須オーバーライド（`write(uint8_t)`/`write(bulk)`/`available()`/`read()`/`peek()`/`availableForWrite()`、いずれもr01lib `Serial`のハードウェアプリミティブを呼ぶだけ）と`begin()`/`operator bool()`のみに削減。`write()`をオーバーライド宣言すると名前隠蔽でPrintの`write(const char*)`等も隠れてしまうため`using Print::write;`を追加（過去の「Serial.write()オーバーロード欠落バグ」と同じ名前隠蔽パターンだが、今回は戻り値型が両者ともsize_tで一致するため`using`で正しく解決できる）
- **ビルド設定**: `MCUXpresso_project/.../Debug/arduino_layer/subdir.mk`に`Print.cpp`/`Stream.cpp`をCPP_SRCS/CPP_DEPS/OBJS/cleanターゲットへ追加
- **`arduino.h`**: `#include "Printable.h"`/`"Print.h"`/`"Stream.h"`を`arduino_string.h`の直後・`arduino_serial.h`の直前に追加
- **副次的に見つかった2件の小さな互換性ギャップ**（DHT sensor library・Adafruit BusIOの再テストで判明、Print/Stream本体とは無関係）:
  - `microsecondsToClockCycles`未定義（DHTのタイムアウト計算で使用）→ `F_CPU`（このボードは96MHz固定、`board/clock_config.h`の`BOARD_BOOTCLOCKFRO96M_CORE_CLOCK`と一致）と`clockCyclesPerMicrosecond()`/`clockCyclesToMicroseconds()`/`microsecondsToClockCycles()`マクロを`arduino.h`に追加
  - `BitOrder`型が存在しない（Adafruit BusIOの`typedef BitOrder BusIOBitOrder;`で使用）→ 本家は`LSBFIRST`/`MSBFIRST`を`enum BitOrder`の列挙子として定義するが、このプロジェクトは既に`#define LSBFIRST 0`/`#define MSBFIRST 1`マクロを採用済み（`arduino_spi.h`の`enum endian`バグ修正の経緯参照）のため、同名の列挙子を持つ本物のenumは宣言できない（プリプロセッサがトークン置換してしまう）。`typedef uint8_t BitOrder;`という素朴な型エイリアスで対応——ライブラリ側は型名の存在だけを必要としており、列挙子名までは参照していないため実用上問題なし
- **再テスト結果**: ArduinoJson・LiquidCrystal・DHT sensor library・Adafruit BusIOすべてコンパイル成功に転換。NeoPixel・OneWireは引き続き成功。Servoのみ、ライブラリ側が対応アーキテクチャをソース内`#error`でハードコード管理しており`mcx`が入っていないため引き続き失敗——これはAPI不足ではなくライブラリ側の明示的な非対応で、こちら側の修正では直せない既知の限界として記録
- 全examplesの回帰コンパイル（既存test_Serial_BIN_and_write/test_PROGMEM_F_ARDUINO_macros/test_String_plus_numeric_Printable_fastGPIO等、旧`Printable`実装に依存していたスケッチ含む）も問題なし
- 確認用スケッチ: `examples/Arduino_compatible_API/test_Print_Stream_hierarchy/`（`class Foo : public Print`をハードウェア非依存で実装できることを`BufferPrint`で確認、`Stream&`への真の多態性を`Serial1`をベースクラス参照経由で`find()`する形で確認、`print()`/`println()`が実際のバイト数を返すようになったこと確認、`Printable::printTo()`内の`n += p.print(x)`累算イディオムが——以前はvoid返却のため無意味だったが——今回`size_t`化により正しく機能することを確認）。D0-D1ジャンパ要、実機確認はこのあと実施予定
- README.md/API_COMPATIBILITY.mdを更新（`Printable`の「`print()`がvoidを返す」という制約説明を削除し、`Print`/`Stream`の新規行を追加）

### v0.2.1リリース前の最終複合動作確認
タグ`0.2.1`をpush済み・GitHub Release作成前の段階で、ユーザーから「全体の動作テストをやっておいたほうがいいか」との提案。直近のPrint/Streamリファクタ（`SerialClass`の継承階層を作り直す大きな変更）は`test_Print_Stream_hierarchy.ino`単体では実機確認済みだったが、Serial1・I3C・ADC・PWM・tone・millisを同時に動かす`test_combined_peripherals.ino`はこのリファクタ後に未再実行だったため、最終確認として実機で再実行。`millis`/`micros`同期進行、`temp`安定（~25.8℃）、`adc`変動、`pwmDuty`5刻み増加、`serial1`ループバック（`hb0`〜`hb5`）欠落なし——全て正常、Print/Streamリファクタ後も複合動作に回帰なしと確認

### README.md「Supported Arduino APIs」表をAPI_COMPATIBILITY.mdへ分離
5周目完了後、ユーザーから「表が長くなりすぎていないか」との指摘。46行のフラットな1枚表になっており、Notes列には「v0.2.1で修正」的な経緯説明や`Printable`/`Wire.setWireTimeout`の数文にわたる理由説明まで混在し一覧性が低下していた。`CHANGELOG.md`/`TUTORIAL.md`（`.ja.md`）を既に別ファイルに切り出している本プロジェクトの慣習に合わせ、`API_COMPATIBILITY.md`を新規作成して全表を移設（GPIO/割り込み、Serial、Wire、SPI、タイミング、アナログ、その他デジタルI/O、String/Print、互換マクロの9カテゴリに見出しで分割、内容自体は変更なし）。README.md側は数行の要約＋リンクに圧縮、冒頭のTUTORIAL/CHANGELOGへのリンク行にも同様に追加

### 機能ギャップ埋め（PROGMEM/F()、ARDUINO/ARDUINO_ARCH_*マクロ）
- 3周目で「未対応（バグではなく機能ギャップ）」として見送っていた3項目に対応
- **`ARDUINO`バージョンマクロ・`ARDUINO_ARCH_*`系マクロ**: ソースコード側ではなく`platform.txt`の`compiler.defines`に追加（`-DARDUINO=10819 -DARDUINO_ARCH_MCX -DARDUINO_{build.board}`）。`{build.board}`はarduino-cliが`boards.txt`の`frdm_mcxa153.build.board=FRDM_MCXA153`から自動展開する組み込みプロパティで、`ARDUINO_FRDM_MCXA153`として正しく定義されることを実際にビルドして確認済み。従来これらのマクロが本当に未定義かどうか自体、テストスケッチで`#ifdef`/`#pragma message`を使って実証してから着手した
- **`PROGMEM`/`pgm_read_byte`等/`PSTR`**: `arduino.h`にno-opマクロとして追加。Cortex-Mはvon Neumann構成でフラッシュとRAMが同一アドレス空間のため、AVRのようなpgm_read系の特殊アクセスは本来不要 — ソース互換性のためだけの宣言
- **`F("...")`/`__FlashStringHelper`**: `arduino.h`に`class __FlashStringHelper;`（前方宣言のみ、実体は定義しない、本家と同じ流儀）と`F()`マクロを追加。`arduino_string.h`と`arduino_serial.h`にも同じ前方宣言を重複させて自己完結させ（`arduino.h`が`arduino_string.h`をincludeする順序に依存しないように）、`String(const __FlashStringHelper*)`コンストラクタ・`concat`/`operator+=`、`SerialClass::print`/`println(const __FlashStringHelper*)`を実装。中身は単に`const char*`へreinterpret_castして通常経路に渡すだけ
- 確認用スケッチ: `test_PROGMEM_F_ARDUINO_macros`（配線不要、`pgm_read_byte`の値確認、`F()`をSerial/Stringの両方で使用、`#if ARDUINO >= 100`・`ARDUINO_ARCH_MCX`・`ARDUINO_FRDM_MCXA153`の`#ifdef`確認）。実機確認済み、全項目OK
- README.mdのAPI対応表にも追加。これで3周にわたるAPI互換性精査で見つかった項目はすべて対応完了（唯一の例外はI2Cスレーブモード、既知の制限として明記済み）

---

## v0.3.0 で作業中の内容（`prepare0.3.0` ブランチ・未リリース）

FRDM-MCXN947のボード追加。ユーザー方針: 「C444とN947のどちらか」でN947を選択（既存スキャフォールディングの多さで判断）、「両方ある」（物理的にA153/N947双方所有）とのことだが技術的な理由でN947から着手。ブランチ名は`prepare0.3.0`とし、以前`prepare0.1.9`が最終的に0.2.0としてリリースされた前例に倣い、ブランチ名の数字は最終リリース番号を縛らない（他ボードが追加で乗ることもあり得る）。**リリース方針: 未実装が残っていてもN947が一通り完成した段階でリリースする**（ユーザー確認済み）。

### ソース取り込み
`/Users/tedd/dev/mcuxpresso/r01lib_prj_generator/general_tests_FRDM_MCXN947.zip`（2026-08-11付）の`_r01lib_frdm_mcxn947/source/r01lib/`を、リポジトリに既にあった約107コミット分古いコピーへ丸ごと上書き。

### A153から移植したr01libレベルのバックポート
新しいr01libコピーには以下がまだ無かったため、A153側で確立済みの実装をそのまま移植:
- `Serial::peek()`/`available()`/`availableForWrite()`/`flush()`（リングバッファ状態＋`LPUART_GetStatusFlags`ベース、チップ非依存でそのままコピー可）
- `InterruptIn::low()`/`disable()`（`InterruptIn.cpp`はA153版がN947の`#ifdef CPU_MCXN947VDF`分岐を既に含む上位互換だったため丸ごと差し替え）
- `SPI::bit_order()`・`clock_freq()`アクセサ（`r01lib_spi.h/.cpp`、N947固有の`cs_manual_control()`等は維持したまま追記）
- `DigitalInOut::input_buffer()`/`gpio_base()`/`gpio_bit()`（fast-GPIO、`io.h/.cpp`）

### ファイル名の大文字小文字統一（v0.2.2の教訓を先取り適用）
r01libの`spi.h/.cpp`→`r01lib_spi.h/.cpp`にリネーム（自己参照する無意味な`#include "spi.h"`も削除）、新規`arduino_layer/SPI.h`（`#include "arduino_spi.h"`一行のラッパー）を追加。`arduino_layer/arduino.h`→`Arduino.h`もリネーム。**リネーム作業中、macOSの大文字小文字非区別ファイルシステム上で`cp .../Arduino.h`streaming後に`rm -f arduino.h`を実行し、同一inodeのため直前にコピーしたファイルを消してしまう事故が発生**（`core.ignorecase=true`の既知の罠、v0.2.2作業時と同じパターン）。`git rm --cached`→大文字小文字を保持した`mv`/`cp`→`git add`の順で正しくインデックスに反映されることを再確認。

### NXP SDKドライバファイルの調達（重要な教訓）
`fsl_ctimer`/`fsl_inputmux`（tone/detachInterrupt等で将来必要)が新しいr01libコピーのdriversフォルダに無かったため、**最初A153の同ファイルをそのまま流用しようとしたが、ユーザーから明示的に危険と指摘された**（「driverファイル（fsl_ctimer/fsl_inputmux/fsl_lpadc）をA153からコピーは危険．N947用があるので，それを探して持ってきてください」）。正しい調達手順を確立:
1. ローカルの実N947プロジェクト（`/Users/tedd/dev/mcuxpresso/shasta_demo_prototypes/__n947/`等）から`fsl_inputmux.c`の実物を発見、デバイスヘッダの型（`INPUTMUX_Type`）と一致することを確認
2. `/Users/tedd/dev/mcuxpresso/mcuxide_sdk_mac/`に複数バージョンのNXP SDK zipが存在すると判明。既に正しく存在していた`fsl_gpio.c`とのMD5チェックサム一致で候補7個から`SDK_2_16_000_FRDM-MCXN947.zip`を厳密に特定し、そこから`fsl_ctimer.c/h`・`fsl_inputmux.c/h`を抽出
3. **N947にはLPADCペリフェラルが存在しないと判明**（`MCXN947_cm33_core0.h`に"LPADC"の出現数0、代わりに`ADC0`/`ADC1`＝`ADC_Type`を持つ）。誤って一度A153から`fsl_lpadc.c/h`をコピーしたが、この事実を受けて削除。正しいADCドライバ（`fsl_adc*.c`）はこのSDK zipにも含まれておらず、**未取得のまま**（analogRead/analogWrite/tone/noTone実装は次フェーズへ持ち越し）

### MCUXpresso Debugビルド設定の新規構築
`_r01lib_frdm_mcxn947`にはDebug設定が一度も存在しなかった（IDEでビルドされたことがなかった）。ユーザーが実際にビルド成功済みの`/Users/tedd/dev/mcuxpresso/__a_p_n947/_r01lib_frdm_mcxn947/Debug/`を教示、これをコピーしてベースに採用（絶対パスを`sed`で書き換え）。`arduino_layer/`用の`subdir.mk`は元々存在しなかったため新規作成（A153のものをモデルに、`-DCPU_MCXN947VDF`系defineと`-mfpu=fpv5-sp-d16 -mfloat-abi=hard`を設定、`arduino_analog.cpp`/`arduino_tone.cpp`はCPP_SRCSから除外）。`makefile`/`sources.mk`に`arduino_layer`を追加。最終ビルド: `lib_r01lib_frdm_mcxn947.a`、コンパイルエラーゼロ。

### リンカスクリプト（手書き）
MCUXpresso生成の`app_template_FRDM_MCXN947`プロジェクトの`.ld`断片から実メモリマップを確認: `PROGRAM_FLASH0`(1M, 0x0)+`PROGRAM_FLASH1`(1M, 0x100000, 連続)、`SRAM`(384K, 0x20000000)、`SRAMX`(96K, 0x4000000)、`SRAMH`(32K, 0x20060000, SRAMと連続)、`USB_RAM`(4K)。A153の`MCXA153.ld`のセクション配置ロジック（`SRAMX0`/`SRAMX1`という2つの補助高速RAM領域の枠組み）を踏襲しつつ、PROGRAM_FLASH0/1を単一の2M領域に統合、SRAMX→SRAMX0相当、SRAMH→SRAMX1相当としてマッピング。`USB_RAM`は未使用のため省略。ヒープ/スタックはA153よりRAM余裕があるため`_HeapSize=0x4000`/`_StackSize=0x1000`とやや大きめに設定。`hardware/nxp/mcx/variants/frdm_mcxn947/linker/MCXN947.ld`として新規作成。

### boards.txt/platform.txt: マルチボード対応のための構造変更
1点目、共有ファイル`cores/arduino/Arduino.h`（両ボード共通、`build.core=arduino`）に`F_CPU`が96MHz固定でハードコードされていることが判明（N947は150MHz、`BOARD_BootClockPLL150M()`）。`platform.txt`の`compiler.defines`に`-DF_CPU={build.f_cpu}`を追加し、`#ifndef F_CPU`ガード化。boards.txt側でボードごとに`build.f_cpu`（A153=96000000UL、N947=150000000UL）を設定。同期コピーされている3箇所のArduino.h全てに同じガードを反映。
2点目、`tools/upload.sh`/`upload.bat`が**LinkServerのターゲット文字列`MCXA153:FRDM-MCXA153`を決め打ち**していたと判明（ボードに依らず常にこの文字列でflashしようとしていた——N947書き込み時に見つかっていなければ誤動作していたバグ）。コマンドライン引数化し、`platform.txt`の`tools.linkserver.upload.pattern`から`{build.linkserver_target}`を渡すよう変更。boards.txtに`frdm_mcxn947.build.linkserver_target=MCXN947:FRDM-MCXN947`を追加（ローカルLinkServerの`devices`一覧で実在確認済み）。
3点目、`compiler.cpu_flags`に`{build.fpu_flags}`を追加（N947は`-mfpu=fpv5-sp-d16 -mfloat-abi=hard`、A153は空文字列）。
`frdm_mcxn947.vid.0`/`pid.0`はA153と同じ`0x1FC9`/`0x0143`を仮設定（同系統のMCU-Linkオンボードプローブという推測）→ **実機接続時に`arduino-cli board list`が正しく`nxp:mcx:frdm_mcxn947`を候補に挙げたため、この値で正しいと確認済み**。

### ヘッダ・ライブラリのhardware/側への同期
`variants/frdm_mcxn947/include/`にr01lib・arduino_layer・board・CMSIS・device・drivers・utilities・componentの各ヘッダを集約（A153のパターンを踏襲）。`AnalogIn.h`/`PwmOut.h`は当初「N947未対応だから」と除外したが、これは誤りと判明——`r01lib.h`がCPU無関係に無条件でこの2つをincludeする作りで、実体は`#if defined(CPU_MCXA153VLH)`で丸ごとガードされ他チップでは空ファイルになる安全設計だったため、除外するとビルドが壊れる（実際に`arduino-cli compile`で`AnalogIn.h: No such file`エラーが発生し発覚）。同様に共有`cores/arduino/Arduino.h`が`arduino_analog.h`/`arduino_tone.h`を無条件includeしており、これも中身が関数プロトタイプ宣言のみ（CPUガードなし、実際に呼ぶスケッチだけがリンクエラーになる設計）と判明したためコピーで対応。`lib_r01lib_frdm_mcxn947.a`を`variants/frdm_mcxn947/lib/`へ配置、リンカスクリプトを`linker/`へ配置。

### arduino-cliコンパイルテスト
ローカルにローカル開発用symlink（`~/Library/Arduino15/packages/nxp/hardware/mcx/0.2.2-dev`）を再作成。ただし実インストール済みの`0.2.2`が`packages/`配下に共存していると、semverの事前リリースタグ比較で`0.2.2-dev`が`0.2.2`より低優先度と判定され`arduino-cli`から見えなくなる問題が新たに判明（過去バージョンでは実インストール版を毎回退避していたため気づいていなかった罠）。実インストール版をscratchpadへ完全退避してから`0.2.2-dev`のみが見える状態にして検証。`hello_world`/`test_String`/`test_Serial1`/`test_SPI_bitorder_end_transfer16`/`test_arduino_compat_macros`がコンパイル成功（A153側の回帰もなし）。

### 実機バグ発見・修正: `Serial1`のグローバルコンストラクタがstatic初期化時にpanic()
`hello_world.ino`を実機フラッシュしたところ、setup()の中身に無関係にSOSのモールス信号でLEDが点滅し続ける不具合が発生（panic()自体はRED/GREEN/BLUEを直接操作してSOSを表示する仕組み）。
- **切り分け**: (1)GPIOのみのスケッチ→正常, (2)`Serial.begin()`のみ追加→SOS再現、という2段階の実機テストでSerial関連と特定
- **根本原因特定**: LinkServerの`gdbserver`モードで実機に接続し、`arm-none-eabi-gdb`から`Serial::Serial(int,int,int)`と`panic()`両方にブレークポイントを設定してライブ確認。グローバル`Serial`（USBTX/USBRX、tx=42/rx=41）は正常に`_base`が解決される一方、`arduino_serial.cpp`がA153から丸ごと移植された際に残っていたグローバル`Serial1`（D0/D1、tx=97/rx=98）が`panic("Serial: unsupported TX/RX pin combination")`を呼んでいることを直接確認。N947のr01lib `Serial.cpp`の`s_pinMap[]`はUSBTX/USBRX→LPUART4の1エントリのみで、D0/D1に対応するエントリが存在しないため
- **修正**: `arduino_serial.cpp`のグローバル`Serial1`インスタンス定義と、`arduino_serial.h`の`extern`宣言を削除。`Serial1`を参照するスケッチはコンパイルエラー（`'Serial1' was not declared in this scope`）になるよう変更——以前の「実行時panicで気づく」より診断しやすい失敗モードに変更
- D0/D1（ARD_D0/ARD_D1、物理P4_3/P4_2）は`FC2_P2`/`FC2_P3`のalt機能を持ちLPUART2として使える可能性があるが、クロックアタッチ/リセットのシンボル特定と実機検証が必要な別作業として`variants/frdm_mcxn947/README.md`に記録、Serial1実装は保留（ユーザー確認: 「Serial1は必要なのであとで実装する事にする」）
- **後日、Serial1実装に着手しようとしたところ、根本的な資源競合が判明**: `mcu.cpp`の`init_mcu()`を確認したところ、`Wire`（I2C_SDA/SCL=D18/D19）は既に`LPI2C2`＝FlexComm2を使用していると判明（`/* I2C */ CLOCK_AttachClk(kFRO12M_to_FLEXCOMM2)`）。schematicで確認したD0/D1のFlexCommとしてのalt機能は`FC2_P2`/`FC2_P3`のみ——つまりD0/D1をUARTとして使うにも同じFlexComm2が必要で、`Wire`と`Serial1`は同時に使えない（LP_FLEXCOMMは1インスタンスにつき同時にひとつのモードしか持てないため）。ユーザーに提示し（AskUserQuestionで3択: 排他利用として実装/別ピン再検討/見送り）、**「Serial1は見送る」と決定**。`variants/frdm_mcxn947/README.md`の記述を「未特定・検証中」から「意図的に未対応（FlexComm2資源競合のため）」に更新
- 修正後、`test_Serial1`がN947向けに正しくコンパイルエラーになること、他の全examplesに回帰がないことを再確認

### 実機検証状況（v0.3.0時点、正確に記録）
- **実機フラッシュして動作確認済み**: GPIO（`pinMode`/`digitalWrite`/`delay`）、Serial（USB経由、`Serial.begin()`/`println()`、RGB LED制御と組み合わせた`hello_world.ino`で確認）、SPI・Wire・Wire1・analogRead・analogWrite・tone/noTone（後述の各専用セクション参照）
- **`arduino-cli compile`のみ確認済み（実機フラッシュはまだ）**: `String`、UNO互換マクロ（`test_arduino_compat_macros`）
- **意図的に未対応**: `Serial1`（上記参照）

### 実機バグ発見・修正: Wire/Wire1（I2C/I3C）動作確認とI3C2件の実機バグ
`Serial1`修正後、ユーザーからI2C/Wire実機検証の依頼。ユーザー方針: 「ArduinoコネクタのI2CピンをWireとして，こちらに繋がってる方をWire1とする」（P3T1755オンボードセンサー側＝Wire1）。既存の`arduino_i2c.cpp`（`Wire(I2C_SDA,I2C_SCL)`=D18/D19、`Wire1(I3C_SDA,I3C_SCL)`=MB_RX/MB_TX、I3CをI2C_MODEで使用）はA153から丸ごと移植済みで、コード上は既にこの意図通りだった。schematic（`FRDM-MCXN947SH.pdf`、ユーザー提供）でP3T1755のI2Cアドレスが`0x48`、I3C1_SDA/SCLがP1_16/P1_17（=MB_RX/MB_TX）であることを確認し、外部ライブラリ`P3T1755.h`が無かったため生レジスタアクセスのテストスケッチを新規作成して検証開始。

- **実機バグ1: I3C1のIBE（入力バッファ）が有効化されていない**: `Wire1`で温度センサーのレジスタ読み取りを試すと`requestFrom`が常に失敗（write成功、read失敗）。GDB（LinkServerのgdbserverモード）で`I3C_MasterTransferBlocking()`にブレークポイントを張り、write時は`status=0`、read時は`status=7902`(`kStatus_I3C_Nak`、アドレスフェーズでNAK)であることを直接確認。`pin_mux.c`を調査したところ、I3C1_SDA/SCL(P1_16/P1_17)を扱うコードは`BOARD_InitDEBUG_UARTPins()`という関数内にあった。**【2026-09-10訂正】当時ここに「この関数はコードベースのどこからも呼ばれていない」と記録したが、これは誤り**——`init_mcu()`→`BOARD_InitBootPins()`→`BOARD_InitDEBUG_UARTPins()`と実際に呼ばれている（0.6のALT監査中に判明）。**真の理由は「この関数はMUXしか設定していない」**——I3Cの3ピンには`PORT_SetPinMux()`しか適用されておらず、`PORT_SetPinConfig()`が一切無い（ファイル全体をgrepして確認）。`PORT_SetPinMux()`はMUXフィールドしか触らないため、IBEはリセット後デフォルト（無効）のまま——A153のSerial1 D0/D1バグと全く同じ問題パターン。`I3C::I3C()`コンストラクタに`_scl.input_buffer(true)`/`_sda.input_buffer(true)`を追加して解消
- **実機バグ2: I2C_MODEに切り替える前に一度も実I3Cバス動作をしていないと、以降の読み取りが常にNAKする**: バグ1修正後も読み取り失敗が継続。ユーザーが実機のプルアップ回路をschematicで確認し「R51/R52（標準4.7kプルアップ）がDNP、I3C1_PUR(P1_11)というI3Cペリフェラル駆動の動的プルアップに依存」という設計を指摘。この時点でユーザーから「プルアップはチップ内部で自動的に有効化される．外部プルアップは電流ブースト用のオプション．I2Cモードで動いていれば問題ないはず」との指摘があり、内部弱プルアップ（`DigitalInOut::mode(PullUp)`、PORT_PCR_PS/PE経由）を試したが効果なし（ロールバック）。ユーザー提供のNXP公式デモ（`ref/dm-i3c-temperature-sensor-main.zip`内`P3T1755_FRDM_MCXN947_demo_DAA`、同バスでLM75Bへの I2Cアクセス例も含む）を精査したところ、I2C_MODEへの切り替え前に必ず`ccc_broadcast(CCC::BROADCAST_RSTDAA, ...)`を実行していることを発見。GDBのライブ関数呼び出し（`Wire1`の内部`i2c`ポインタを`I3C*`にキャストして`reg_read()`/`ccc_broadcast()`を直接呼ぶ）でA/Bテストを実施——RSTDAA無し:確実にNAK、RSTDAA有り（それ自体は`kStatus_I3C_WriteAbort`で失敗するのが正常、動的アドレス未割当のため）:確実に成功、を複数回再現。ユーザーからのさらなる指摘「A153で必要なかったのなら，これはN947だけで実行されるようにしておいて」を受け、`#ifdef CPU_MCXN947VDF`でN947限定にガード（A153のI3C_SDA/SCLは実プルアップのある汎用I2Cコネクタと共有ピンのため元々不要）。根本原因は未特定（コード内コメントに明記——I3C仕様上はプルアップアシストが常時有効なはずで、`I3C_MasterInit()`だけではステートマシンが起動せず実際のSTART/STOPサイクルを一度経験する必要がある、というSDK/シリコン初期化順序の問題ではないかという推測にとどまる）
- ユーザーからの検証依頼で、RSTDAA行を一時的に削除して再ビルド・再フラッシュ→失敗再現、復元して再ビルド・再フラッシュ→成功再現、という**制御されたA/Bテストを実機で2往復実施**し再現性を確定させてから最終版として確定
- `Wire`（プレーンI2C、D18/D19）はバススキャンスケッチで実機確認済み（ハング・クラッシュなし、外部デバイス未接続のため0件検出）。実デバイスとの実通信は後日ロジアナ入手後に確認予定としていた（後日実施・確認済み、下記「Wireの実機検証: 外部LM75系センサーとの実通信確認完了」セクション参照）
- `variants/frdm_mcxn947/README.md`に「Wire / Wire1 の実機検証済み動作（既知の癖あり）」セクションを新設し、上記2件のバグと回避策を詳細に記録
- 参考資料`ref/dm-i3c-temperature-sensor-main.zip`（NXP公式、ユーザー提供）を`ref/`に配置、`.gitignore`に`ref/`を追加（リポジトリ管理対象外）。ユーザーはさらに`ref/r01lib_pin_table.xlsx`（各ピンのavailability一覧）も配置、今後のピン確認作業で参照する

### SPI実機検証（MOSI-MISOループバック、暫定）
`transfer()`/`transfer16()`/`setBitOrder(LSBFIRST)`/`end()`→`begin()`再初期化まで一通り往復確認OK。ただしテスト設計時に1件つまずいた: 合否表示にLED `GREEN`を使ったところ「何も点灯していない」ように見えた実機報告があり、GDBで停止位置を確認したところ実際には正常に`ok==true`のGREEN点滅ループ内で動作していた（矛盾）。ユーザーの指摘で判明: `GREEN`はD10で、SPIのデフォルトChip Select（`SPI_CS`/`ARD_CS`）と同じ物理ピンだったため、SPIトランザクション中のCS制御とLED表示用`digitalWrite`が同じピンを取り合っていた。`BLUE`に変更して解消、以後BLUE点滅で正常動作を確認。N947のLED定義（`RED=D9`, `GREEN=D10`, `BLUE=D6`）のうちGREENだけがデフォルトSPI CSと重複するため、SPI関連のテストスケッチではLED表示にGREENを使わないことを`variants/frdm_mcxn947/README.md`に記録。**ユーザー方針: この結果も暫定とし、Wireと同様に後日改めて実機で再確認する**

### Serial（USB経由）モニター出力の取得——最終的に解決（原因はこちらのツール側）
SPI検証中、LEDベースの判定に頼らずシリアルモニターで結果を読みたいというユーザー要望から調査。`/dev/cu.usbmodemUENBVJCYVDM5J3`（LinkServerのデバッグポートと同じノード）に対し`stty`でボーレート設定後`cat`で2秒間読み取りを試みたが、`Serial.println()`を300ms間隔で連続出力するテストスケッチを実行してもASCIIテキストは得られず、毎回同じ6バイトのゴミデータのみ取得。
- ユーザー仮説: 「このコードの元にしたr01libのプロジェクトはSemihost設定になっていたため」→ `board.h`を確認したところ`BOARD_DEBUG_UART_TYPE=kSerialPort_Uart`で既にUART指定（semihostではない）と判明
- 別仮説として、`board.c`の`BOARD_InitDebugConsole()`が`DbgConsole_Init()`経由でLPUART4（r01lib `Serial`クラスがUSBTX/USBRX用に既に初期化済みの同一ペリフェラル）を`init_mcu()`内で再初期化しており、グローバルコンストラクタ（`Serial`のハードウェア初期化はここで走る）より後に実行されるため、Serialの設定を上書き・破壊しているのではと推測。`BOARD_INIT_DEBUG_CONSOLE_PERIPHERAL`（既存のオプトアウト用ガード）を定義して`BOARD_InitDebugConsole()`をスキップし実機再テストしたが、**結果は変化せず同じ6バイトのゴミデータ**——この仮説は否定された（A153も同一パターン（`BOARD_InitDebugConsole()`が同じLPUART0をSerialと共有）だが実績上問題が起きていない点とも整合）
- 上記2件とも実機テストの上で棄却。同じ6バイトが再現性高く得られる点から、USB列挙時のノイズかCMSIS-DAPプロトコルの混線であり、そもそもこのプローブがLPUART4のCDCブリッジを別ttyとしてこの環境に公開していない可能性が高いと判断。`mcu.cpp`の変更はロールバック（コミットなし）
- ユーザーから「r01libのprintfを呼んだら出力は出る？」との質問。`fsl_debug_console.h`で`DEBUGCONSOLE_REDIRECT_TO_SDK=1`と確認、`platform.txt`の`-DSDK_DEBUGCONSOLE=0`（0≠1）によりr01lib.hの分岐で`SEMIHOST_OPERATION`が有効になっている（＝`printf`は素のnewlib実装、ARMセミホスティング経由でデバッガ接続時のみ出力される）ことをソースから確認。LinkServerのgdbserverをセミホストポート付き（`--semihost-port 4444`）で起動し`nc`でtelnet接続を試行——ポートバインディングがtarget実行開始後の遅延ありのタイミングでしか有効にならずrace conditionが強く、1回だけ接続成功（セミホスト機構自体は生きている証拠）したが実際の出力バイトは取得できず、以後は接続拒否やハングが再発。ツールチェーン起因の不安定さと判断しこの経路は断念（`crt_emu_cm_redlink`の残存プロセスをkill -9で強制クリーンアップする一幕もあった）
- ユーザーから「A153では`-DSDK_DEBUGCONSOLE=0`になってる？」との確認質問に対し、`platform.txt`は両ボード共有ファイルなので**A153も同一設定**であると回答。ただしここで重要な整理: `printf`/`PRINTF`（セミホスティング分岐の対象）とArduinoの`Serial.println()`（`SerialClass`/`Print`経由、r01lib `Serial`クラス独自実装がLPUART4レジスタを直接操作、`printf`とは完全に別経路）は無関係——A153の`Serial`出力はこの設定下でも長年実機で安定して確認されてきている実績があり、`SDK_DEBUGCONSOLE`/セミホスティングの話は「N947のSerial出力が読めない」という元々の謎の説明には**ならない**と判明
- ユーザーから「N947ではUSBTX, USBRXクラスを指定して入出力が得られていた．このr01libのクラスをそのまま使って出力を確認したい」との指摘を受け、Arduinoの`Print`/`Stream`層を完全にバイパスしてr01lib `Serial`クラス自身の`printf()`メンバメソッド（`Serial.printf(...)`、`SerialClass`が`public Serial`を継承しているため直接呼び出し可能）を使うテストスケッチを作成。実機書き込み後、ユーザーに**実際のシリアルターミナルアプリで確認してもらったところ、正常に読めることが判明**（`=== raw r01lib Serial::printf test ===`に続き`raw hello 0/1/2...`が正しく表示）——**ハードウェア・ファームウェアは最初から一貫して正常だった**
- 原因はこちらの検証環境（sandboxed bashからの`stty`/`cat`）側にあると判明。`stty -f <port> 115200`でボーレートを設定しても、直後に`stty -f <port> -a`で確認すると**常に`9600`のまま変化しない**ことを発見（このUSB CDCデバイスのmacOSドライバがtermios経由のボーレート変更を反映しない挙動があると推測）。これまでの「6バイトのゴミデータ」「ボーレートを変えても同じ崩れ方」は、実際には常に9600固定で読んでいたことによる典型的なボーレート不一致の症状だったと解釈するのが最も整合的。`screen`コマンド（`-Logfile`オプション未対応の古いバージョン）・`arduino-cli monitor`もこの環境では出力を取得できず、同根の問題と推測
- **結論・今後の方針**: Serial出力自体は完全に正常に動作している。この session環境（sandboxed bash）からの自動読み取りは技術的制限で断念し、Serial出力の確認が必要な場面は引き続きユーザーに実際のターミナルアプリで見てもらう運用とする。自動化された検証は引き続きLED/GDBベースを基本とする

### analogWrite実装（PWM0/FlexPWM、実機検証待ち）
残りの作業候補「6. analogRead/analogWrite」の後半に着手。A153の`PwmOut`クラス（FlexPWM0ベース）を参考にN947版を新規実装。

- **重大な名前衝突バグを発見・修正**: N947のSDKは`PWM0`というマクロをFlexPWMペリフェラルのインスタンス自体（`(PWM_Type*)PWM0_BASE`）として既に定義している。当初io.hの論理ピン名も`PWM0`-`PWM5`（A153と同じ命名）にしたところ、`PwmOut.cpp`内の`PWM_Init(PWM0,...)`等のSDK呼び出しがことごとく「ピン番号→`PWM_Type*`への変換不可」でコンパイルエラーになった（マクロ展開でピン番号の`PWM0`が優先されてしまうため）。A153はSDKのインスタンスマクロが`FLEXPWM0`だったためこの衝突が起きなかった、というN947固有の落とし穴。論理ピン名を`PWM_0`-`PWM_5`（アンダースコア区切り）にリネームして解消。io.h・arduino_io.h・PwmOut.h/.cppの該当箇所を機械的に置換（Python正規表現で単語境界`\bPWM([0-5])\b`のみを対象にし、`PWM0_A1`等のSDK側alt-function名は巻き込まないよう注意）
- **NXP公式のFRDM-MCXN947 FlexPWM driver example**（同SDK zip内）を参照して確認: 特別なクロックアタッチは不要（`CLOCK_EnableClock(kCLOCK_Pwm0_SmX)`のみで足り、A153と同様`CLOCK_GetFreq(kCLOCK_MainClk)`を周波数ソースとして使う）。インスタンス名は`FLEXPWM0`ではなく`PWM0`/`PWM1`（`PWM_Type*`）、リセットシンボルは`kPWM0_RST_SHIFT_RSTn`
- **ピン・サブモジュール・ALT値の導出**: A153と同じ6物理ピン（P3_6..P3_11、モーターコントロール/PWM専用コネクタ由来と見られる、D/A番号と重複しない専用ピン群）を採用したが、サブモジュール番号がA153と異なる（A153=sm0/1/2、N947=sm1/2/3——`pin_mux.c`のpin_signal文字列、例えばP3_6の`.../CT4_MAT2/PWM0_A1/...`のA/B後の数字がサブモジュール番号というNXPの命名規則から確認）。ALT mux値も6ピンで不均一（Alt4とAlt5が混在）——各ピンのalt-function列内でPWM0_Ax/Bxが出現する位置が異なるため（`WUU0_INxx`等が途中に挟まるピンとそうでないピンがある）、I3C1_SDAのAlt10確認で確立した「pin_signal文字列内の位置を数える」方式で個別に導出
- `arduino_analog.cpp`の`analogWrite()`をA153と同じロジック（`PwmOut`をpin単位でnew、`period_us(1000)`で1kHz固定、`write(duty)`で0.0-1.0のduty設定）に差し替え、`panic()`スタブを置き換え
- ビルド設定: `Debug/drivers/subdir.mk`は変更不要（fsl_pwm.cは既存の共通ドライバとして既にビルド対象済み）
- `arduino-cli compile`で確認、hello_world/A153側の回帰なしも確認。実機フラッシュ・動作確認スケッチ（PWM_0のduty比を0→255→0でランプさせ、テスターかLEDで確認する想定）も用意したが、**ユーザー方針でこの実機検証は後日に持ち越し**（Wire/SPIと同様、実装は完了しているが未検証の状態として記録）

### tone/noTone実装（CTIMER0、実機検証待ち）
残りの作業候補「7」に着手。A153の`arduino_tone.cpp`を確認したところ、この1ファイルはCPU依存の`#ifdef`分岐が一切ない完全にチップ非依存な実装だった（`DigitalInOut`/`CTIMER0`/`CLOCK_AttachClk`など全て汎用r01lib API経由）。そのままN947にコピーして試したところ、クロック分周設定の1行だけがコンパイルエラーになった。

- **N947固有のシンボル差異**: 分周器のマクロ名がA153（`kCLOCK_DivCTIMER0`、全て大文字）とN947（`kCLOCK_DivCtimer0Clk`、大文字小文字混在＋"Clk"サフィックス付き）で異なる。さらに分周設定関数自体の名前も違う（A153=`CLOCK_SetClockDiv`、N947=`CLOCK_SetClkDiv`）。NXP公式のFRDM-MCXN947 CTIMER driver example（`boards/frdmmcxn947/driver_examples/ctimer/simple_match_interrupt`、同SDK zip内）で実際の呼び出し方を確認して修正。`CTIMER0`インスタンス・`CTIMER0_IRQn`・`kFRO12M_to_CTIMER0`・`CLOCK_GetCTimerClkFreq()`はA153と共通の名前でそのまま使えた
- 以前この作業の準備として`drivers/`に`fsl_ctimer.c/h`をコピー済みだった（version-matched SDK由来）が、Debugビルド設定（`drivers/subdir.mk`）には未登録のままだったと判明——今回追加してビルド対象に含めた。`arduino_layer/subdir.mk`にも`arduino_tone.cpp`を追加
- `Arduino.h`の`#include "arduino_tone.h"`を有効化（これまでコメントアウトしていた最後の未対応機能）
- `arduino-cli compile`で確認、hello_world/A153の回帰なしも確認。特筆すべき点: これまでtone()依存でN947向けにリンクエラーになっていた既存example（`test_tone`、`test_shiftOut_pulseIn_random`）が、この実装により両方ともコンパイル成功に転じたことを確認——地味だが「後方互換的に既存exampleが直る」というポジティブな副作用
- 確認用スケッチ（D3で440Hz→880Hzを繰り返す、ピエゾブザー/スコープ想定）を実機フラッシュまで実施したが、**ユーザー方針でこの実機検証も後日に持ち越し**（Wire/SPI/analogWriteと同じ扱い）

### ドキュメント整備
残りの作業候補「13〜15」＋ライセンスチェックに着手。
- **`CHANGELOG.md`**: `[Unreleased]`セクションを新設し、N947ボード対応・`Serial1`非対応の理由・`boards.txt`のper-board化・`upload.sh`/`upload.bat`のLinkServerターゲット決め打ちバグ修正を記載
- **`API_COMPATIBILITY.md`**: これまでA153単独の記述だったのを両ボード対応に更新。差分がある行（`Serial1`＝N947非対応、`Wire1`＝ボードごとに物理ピンが違う、`analogRead`＝A153はA0-A3・N947はA2-A5、`analogWrite`＝ピン名が`PWM0-5`(A153)/`PWM_0-5`(N947)で異なる、`ARDUINO_FRDM_MCXA153`/`ARDUINO_FRDM_MCXN947`）に個別に注記
- **`README.md`の"Supported Boards"表**: N947のステータス表示（🔜→✅）についてユーザーに確認したところ、**「🔜のままにする」と回答**——基本機能は実装済みだが一部（Wire実デバイス・SPI再確認・analogWrite・tone実機検証）が未検証のため、正式リリースまでは据え置く判断。ピンマッピング等のN947詳細情報は引き続き`variants/frdm_mcxn947/README.md`側にのみ記載し、トップレベルREADME/TUTORIALには今回は追加しない方針
- **`boards.txt`最終レビュー**: `build.pyocd_target`プロパティが実は`platform.txt`のどのレシピからも参照されていない（LinkServerのみ実装済みでpyOCDアップロードは未実装）ことに気づき、ユーザーに確認。**「コメントを追加」を選択**——A153・N947両方に「現在未使用、将来pyOCD対応する際のための先行メタデータ」という趣旨のコメントを追加（プロパティ自体は削除せず維持）。VID/PID（`0x1FC9`/`0x0143`）は実機接続時の`arduino-cli board list`自動検出で確認済みである旨のコメントも追加
- **ライセンスチェック**（ユーザーからの明示的なリマインダー対応）: `LICENSE`のThird-Party Noticesセクションで`hardware/nxp/mcx/cores/arduino/arduino.h`という**古いパス参照**（v0.2.2で`Arduino.h`にリネーム済みだが未追従だった）を発見・修正。また、今回追加したNXP SDKドライバファイル（`fsl_lpadc.c/h`等）のcopyrightヘッダーが正しく保持されていることを確認した上で、**NXP MCUXpresso SDK由来のdriverファイル群についてLICENSEに一切言及がない**（A153の頃からの既存ギャップ）ことをユーザーに提示。**「LICENSEに追記」を選択**——BSD-3-Clauseである旨とリポジトリURLをThird-Party Noticesに新規追加

### push時に発覚: `.a`肥大化によるGitHub拒否と履歴の一本化
ドキュメント整備完了後、ユーザーから「まだpushしてない？」との確認を受けpushを試行したところ、GitHubに**reject**された——`hardware/nxp/mcx/variants/frdm_mcxn947/lib/lib_r01lib_frdm_mcxn947.a`が複数コミットで100MB超（最大224MB）になっており、GitHubのファイルサイズ上限（100MB）に抵触。

- **原因調査**: A153の`.a`（約50MB）と比較したところ、N947は(1) オブジェクト数がA153の54個に対し84個と多く、(2) 同じ`AnalogIn.cpp`ファイルでもN947のオブジェクトがA153の約2.6倍のサイズ（3.06MB vs 1.16MB）——2点の原因を特定
  1. **`r01device`配下の無関係なドライバがビルドに紛れ込んでいた**: `Debug/sources.mk`/`makefile`が、セッション冒頭でコピー元にした`__a_p_n947`プロジェクト（このN947 Debugビルド設定の取得元）のフル機能テストスイート設定をそのまま引き継いでおり、RTC（PCF2131等）・LCD・LEDドライバ・ADC（NAFE33352）・EEPROM等、Arduino層が一切使わない約27個の`source/r01device/*`オブジェクトがアーカイブに含まれていた。A153の`sources.mk`/`makefile`と比較して該当サブディレクトリを完全に除外
  2. **デバッグシンボル（`-g3 -gdwarf-4`）がN947のSDKヘッダの複雑さで異常に肥大化**: 上記1を修正した後も142MBと依然超過。個別オブジェクトを調査したところ、どのファイルも一律約3MBというデバッグ情報由来と思われる肥大化を確認。`arm-none-eabi-strip --strip-debug`で配布用`.a`のデバッグシンボルを除去したところ**142MB→約500KB**まで縮小。リンク・動作に必要なコード/シンボルテーブルは無傷（実際に複数のテストスケッチで再コンパイル・リンク確認済み）。プレビルドライブラリはリンク用途のみで、エンドユーザーがソースレベルデバッグする用途はそもそも想定していないため、デバッグシンボルの同梱自体が無意味だったと判断
- **履歴の一本化**: この時点で`.a`を含む問題のあるコミットが5つ（初期ポート・Wire/I3Cバグ修正・analogRead・analogWrite・tone実装）に渡って存在し、pushはまだ一度も成功していなかった（originに`prepare0.3.0`は未作成）ため、履歴を書き換えても安全と判断。ユーザーに「各コミットを個別修正」か「履歴を一本化」かを確認し、**「履歴を一本化」を選択**——`git reset --soft`でmainとの分岐点（`17b4959`）まで戻し、修正済みの軽量`.a`を含む全体を単一コミット`23846ce`として再コミット。分岐点からのブロブサイズを全チェックし50MB超のオブジェクトが皆無であることを確認してからpush、成功
- A153側の`.a`（既にリリース済み、50MBで問題なし）はこのブランチでは触れず、スコープを最小限に維持
- 今後の教訓としてCLAUDE.mdに記録: プレビルド`.a`は配布前に必ず`--strip-debug`すること、他プロジェクトのDebug設定をコピーする際は`sources.mk`/`makefile`のSUBDIRSがArduino層に本当に必要なものだけかを確認すること

### `PIN_MAPPING.md`の新設 → ボードごとに`PIN_MAPPING_A153.md`/`PIN_MAPPING_N947.md`に分割
ユーザーから「READMEのpin mappingの項、A153だけしかない。N947も入れないといけない。でもそれでは大きくなりすぎるので、別ファイルにする？」との提案。`API_COMPATIBILITY.md`/`CHANGELOG.md`/`TUTORIAL.md`も同じ理由（README肥大化）で過去に分離した前例があり、同じパターンを踏襲することで合意・実施。まず単一の`PIN_MAPPING.md`にA153（既存表を移設）＋N947（新規表、`io.h`から機械的に抽出: D0-D19、A0/A1非対応・A2-A5対応、`PWM_0`-`PWM_5`、`USBTX`/`USBRX`、`I3C_SDA`/`I3C_SCL`(`MB_RX`/`MB_TX`)、`SW2`/`SW3`——`SW2`が`A5`とピン共有している点、`Serial1`非対応の理由も注記）の2セクションを同居させる形で作成。
- 直後にユーザーから「PIN_MAPPING.mdはボードで分けるべきではない？」と再提案。API_COMPATIBILITY.mdは「共通部分＋一部差分」の性質でまとめる合理性があったが、ピンマッピングは物理ピンがボード間でほぼ完全に別物（比較のメリットが薄い）で、かつ実ユーザーは通常どちらか一方のボードしか持たないため、1ファイルにまとめるより探しやすいという判断で分割に合意
- ユーザーから「`variants/*/README.md`は深いところにあって見つけにくくないか」との確認があり、分割後のファイルは`variants/`配下ではなくリポジトリ直下（`README.md`と同階層）に置く方針であることを明確化してから実施
- `PIN_MAPPING.md`を削除し、`PIN_MAPPING_A153.md`/`PIN_MAPPING_N947.md`をリポジトリ直下に新設（各ファイル末尾に相互リンク）。`README.md`冒頭のリンク一覧と「## Pin Mapping」セクションの参照を両ファイルへのリンクに更新

### コミット
`prepare0.3.0`ブランチは`git reset --soft`による履歴一本化後、単一コミット`23846ce`（"Add FRDM-MCXN947 board support"）としてpush済み（`origin/prepare0.3.0`）。以降の作業（`PIN_MAPPING.md`新設→ボード別分割等）は別途追加コミットとして重ねている。

### Serial1: FlexComm2の資源競合により見送り決定
`Serial1`実装に着手しようとしたところ、D0/D1のFlexCommとしてのalt機能はFC2_P2/FC2_P3のみで、これは`Wire`（I2C_SDA/SCL=D18/D19、`LPI2C2`＝FlexComm2）が既に専用で使っているのと同じFlexComm2インスタンスだと判明。LP_FLEXCOMMは1インスタンスにつき同時にひとつのモード（UART/I2C/SPI）しか持てないため、`Wire`と`Serial1`は同じスケッチで同時に使えない。AskUserQuestionで3択（排他利用として実装/別ピン再検討/見送り）を提示し、「Serial1は見送る」と決定。`variants/frdm_mcxn947/README.md`を「未特定・検証中」から「意図的に未対応（FlexComm2資源競合のため）」に更新

### analogRead実装（LPADC/ADC0、実機検証済み）
残りの作業候補リストから「6. analogRead/analogWrite」に着手。**重大な訂正が判明**: 以前「N947にはLPADCが存在せず`ADC0`/`ADC1`(`ADC_Type`)を持つため正しいADCドライバが未取得」と誤って判断し`fsl_lpadc.c/h`を削除していたが、これは誤りだった。version-matched SDK zip（`SDK_2_16_000_FRDM-MCXN947.zip`）を再確認したところ、`devices/MCXN947/drivers/`には`fsl_lpadc.c/h`しか存在せず、しかもその関数群（`LPADC_Init(ADC_Type *base, ...)`等）は`ADC_Type*`を引数に取ると判明。A153の`fsl_lpadc.h`も同様に`ADC_Type*`を使っており（A153の`ADC0`マクロも`(ADC_Type*)ADC0_BASE`）——NXPは両チップともこのペリフェラルの構造体型名を`ADC_Type`と呼んでいるだけで、ドライバ自体（LPADC API）は共通。「device headerに"LPADC"という文字列がない」＝「LPADCが存在しない」という以前の判断が誤りだったと確定し、`fsl_lpadc.c/h`をSDK zipから復元した

- **NXP公式のFRDM-MCXN947 LPADC pollingサンプル**（同SDK zip内）と突き合わせてA153との相違点を特定:
  1. **VREF初期化が追加で必要**: `SPC_EnableActiveModeAnalogModules(SPC0, kSPC_controlVref)` → `VREF_Init(VREF0, ...)`（LPADCのバイアス電流供給用、A153では不要だったステップ）。`fsl_vref.c/h`を同SDK zipから新規取得
  2. **FIFOインデックス引数が必要**: `FSL_FEATURE_LPADC_FIFO_COUNT`がN947では`2`（A153は`1`）のため、`LPADC_GetConvResult()`/`LPADC_DoResetFIFO()`はFIFO index引数付きの版（`LPADC_DoResetFIFO0()`、`LPADC_GetConvResult(base,&result,0U)`）が必要
  3. **A/B面の明示指定が必要**: N947のA2-A5はpin_mux.cのschematicコメントから channel_id が重複するペア構成と判明（A2=ch14/Bside, A3=ch14/Aside, A4=ch15/Bside, A5=ch15/Aside）。A153は各A-pinが別々のチャンネル番号だったため意識せずに済んでいた差異。`lpadc_conv_command_config_t.sampleChannelMode`に`kLPADC_SampleChannelSingleEndSideA`/`SideB`を明示
  4. **`port_pin_config_t`の位置指定初期化がコンパイルエラー**: A153のコードは`{val1, val2, ...}`という位置指定の集成体初期化を使っていたが、この構造体はビットフィールドで、実際に存在するフィールドは`FSL_FEATURE_PORT_HAS_*`マクロの組み合わせでチップごとに変わる（N947には`driveStrength1`フィールドが存在せず`FSL_FEATURE_PORT_HAS_DRIVE_STRENGTH1=(0)`）。フィールド名を明示する初期化（`cfg.pullSelect = ...`等）に書き換えて解消——今後同種の構造体を他チップに移植する際は位置指定初期化を避けるべき教訓
- io.hのA0/A1はN947では`DISABLED_PIN`（配線なし）と確認済み、A2-A5のみ対応
- ビルド設定: `Debug/drivers/subdir.mk`に`fsl_lpadc.c`/`fsl_vref.c`を追加、`Debug/arduino_layer/subdir.mk`に`arduino_analog.cpp`を追加。`arduino_analog.h`はA153から無変更でコピー、`arduino_analog.cpp`は新規作成（`analogRead()`は実装、`analogWrite()`は宣言のみで呼ぶと`panic()`——FlexPWMのピンマッピングという別作業が必要なため未実装であることを明示）。`Arduino.h`に`#include "arduino_analog.h"`を追加（`arduino_tone.h`は引き続き未追加）
- 確認用スケッチ: A3をLEDのBLINK回数（読み取り値/100）に変換するテストをArduino-cli経由で実機フラッシュ。**ユーザーがA3をGND/3.3Vにショートさせ、点滅回数が実際に変化することを確認** — analogRead()が実機で正しく動作することを確認済み
- ユーザーからのリマインダー: リリース前にライセンス関連のチェックを行うこと（後日実施、下記参照）

### analogRead関連の追加コードのライセンスチェック（実施済み）
上記のTODOへの対応。ユーザーから「これらのコードはどこかからのコピーだったりして、ライセンスに触れることはないか」と確認があり、`analogRead`実装で新規追加・復元した以下2種類のコードを実際に確認した:
- **ドライバファイル自体**（`fsl_vref.c/h`、復元した`fsl_lpadc.c/h`、および先行して取り込み済みの`fsl_ctimer.c/h`/`fsl_inputmux.c/h`）: 全ファイルでNXP/Freescaleのオリジナル`SPDX-License-Identifier: BSD-3-Clause`ヘッダーが無改変で残っていることを確認。`drivers/`配下・`fsl_*`接頭辞というLICENSEの既存の包括的な記述（「NXP MCUXpresso SDK由来、BSD-3-Clause」）でそのままカバーされており、追記不要と判断
- **Arduino層のコード**（`AnalogIn.cpp`/`PwmOut.cpp`のN947分岐、`arduino_tone.cpp`のクロック設定）: 実際の中身を確認したところ、ピンテーブル（`s_pins[]`等）はschematicから独自導出した独自データ、初期化の呼び出し順序はNXP公式サンプル（LPADC polling example、CTIMER example）を参照して「正しいAPI呼び出し順序・シンボル名」を確認しただけと判明。これはAPIの標準的な使用パターン（関数呼び出し順序）であって著作権保護される創作的表現のコピーではなく、コード中のコメントにも参照元サンプル名を明記済み（透明性確保）。仮に厳しく解釈しても参照元サンプル自体が同じSDK内のBSD-3-Clauseのため問題にならない
- 結論: LICENSE追記不要、問題なしと確定

### SPIの実機検証: ロジックアナライザによる最終確認完了
ユーザーが「ロジアナと定電圧源を用意した」と報告、実機検証フェーズを開始。まずSPIから着手（選択肢として analogWrite/SPI再検証/tone/analogRead精度確認をAskUserQuestionで提示し、ユーザーが直接「SPI」と指定）。

- `test_SPI_bitorder_end_transfer16.ino`をコンパイル→N947実機（`arduino-cli upload`、LinkServer経由、ポート`/dev/cu.usbmodemUENBVJCYVDM5J3`）に書き込み。arduino-cliの`board list`はA153/N947がVID/PID共通のため区別できず候補が複数出るが、`--fqbn nxp:mcx:frdm_mcxn947`を明示すれば正しいボードプロファイルで書き込める（ユーザーに接続中のボードがN947であることは口頭で確認）
- ユーザー要望で「ロジアナでの波形を見やすくするため、各テストごとにprint/printlnせず、先に全SPIトランザクションを連続実行してから結果をまとめて表示する」構成に変更。判定用の`bool`/`uint16_t`変数にいったん結果を保持し、4回のトランザクションを`Serial`呼び出しなしで連続実行、最後に`check()`をまとめて呼ぶ形にリファクタ（`examples/Arduino_compatible_API/test_SPI_bitorder_end_transfer16/test_SPI_bitorder_end_transfer16.ino`）
- MOSI(D11)-MISO(D12)ループバック配線＋ロジアナをD10(CS)/D11(MOSI)/D12(MISO)/D13(SCLK)にプローブしてキャプチャ。`transfer(0xA5)`・`transfer16(0x1234, MSBFIRST)`は素直に期待値どおりの波形（16bit転送はCSが2バイト分LOWを維持する1トランザクションとして見える）
- `transfer16(0x5678, LSBFIRST)`の波形で、ロジアナのSPIデコーダ（デフォルトMSBファースト解釈）が`0x1E`→`0x6A`という一見不可解な値を表示し、ユーザーから確認依頼。計算で説明: `0x78`（下位バイト）をビット反転すると`0x1E`、`0x56`（上位バイト）をビット反転すると`0x6A`——`LSBFIRST`時は(1)バイト内のビット順がハードウェアレベルで反転され、(2)`transfer16()`実装が下位バイトを先に送る、という2つの仕様がそのまま波形に表れていると判明。ユーザーがロジアナ側のデコーダ設定を「Bit order: LSB first」に切り替えて再キャプチャしたところ`0x78`→`0x56`と正しい値・順序で表示され、実装が正しいことを実機で最終確認
- `variants/frdm_mcxn947/README.md`の「SPI の実機検証（暫定・要再確認）」を「SPI の実機検証済み動作」に更新し、上記ロジアナ確認の詳細を追記

### Wireの実機検証: 外部LM75系センサーとの実通信確認完了
SPI検証完了後、ユーザーから次の対象として「Wire実デバイス通信。Arduino I²C端子にLM75B温度センサを接続。アドレス0x48に対して温度データを読んでこれるか」と指定。

- プロジェクトに既存のI2C温度センサー用サンプルは`P3T1755.h`（外部ライブラリ、`.gitignore`対象）に依存する高レベルAPIのみだったため、レジスタに直接アクセスする新規テストスケッチ`examples/Arduino_compatible_API/test_Wire_LM75B/test_Wire_LM75B.ino`を作成。`Wire.beginTransmission`→レジスタポインタ0x00へ`write`→`endTransmission(false)`（リピートスタート）→`requestFrom(addr, 2)`→2バイトread、という素朴な実装。LM75/P3T1755系の温度レジスタフォーマット（2バイトMSBファースト、11-bit二の補数値が16bit中の上位11bit(bit15:5)に左詰め、bit5が0.125℃刻み）に基づき、`(int16_t)((msb<<8)|lsb) >> 5`のシフト＋`×0.125`で℃に変換
- N947実機へ`arduino-cli upload --fqbn nxp:mcx:frdm_mcxn947`で書き込み（SPI検証と同じ手順、ボードは口頭確認）
- ユーザーは手元のLM75Bの代わりに**P3T1035xUK-ARD**（NXP製、同じ温度レジスタフォーマット系列）を使用、実機のアドレスに合わせてスケッチ内の定数を`0x48`→`0x72`に変更（ユーザー自身が直接編集）。この変更を尊重し、コメント・定数名（`LM75B_ADDR`→`SENSOR_ADDR`）をLM75B固定ではなく「LM75系センサー全般、テストはP3T1035xUK-ARD@0x72で実施」という表現に更新
- ロジアナでD0(SDA)/D1(SCL)相当のI2Cバスをキャプチャし、`Write[0x72]+ACK`→レジスタポインタ`0x00+ACK`→リピートスタート`Read[0x72]+ACK`→データ2バイト（最終バイトはI2Cの作法どおりNAK）という正しい読み出しシーケンスを確認。Serial出力は`raw = 0x1b70  temp = 27.375 degC`を安定して3回連続出力——室温として妥当な値
- これで`Wire`（プレーンI2C、D18/D19）はバススキャンだけでなく実デバイスとの実通信（write/read）まで実機確認完了。`variants/frdm_mcxn947/README.md`の該当セクションを更新

### analogWriteの実機検証: 物理ピン・ALT値の2件の実機バグを発見・修正して確認完了
Wire検証完了後、ユーザーから「analogWrite」を指定。「どのピンが対象になる？」との質問に対し、当初io.hに実装済みだった`PWM_0`=`P3_11`（A153と同じ物理ピン番号を流用）と回答し、確認用スケッチ`test_analogWrite_duty_N947.ino`（`PWM_0`のduty比を0/25/50/75/100%で3秒ごとに変化）を新規作成・実機書き込みまで進めたところ、ユーザーから**「P3_11はA153．N947なのでP2_2からP2_7まで？」**と根本的な疑問が提示され、これが実機バグの発見につながった。

- **実機バグ1: 物理ピンが誤り（未配線のテストポイント）**: `pin_mux.c`のラベルを確認したところ、`P3_6`-`P3_11`はいずれも`TPxx`（テストポイント）としか繋がっておらず、`J3`/`J12`のような実コネクタには出ていないと判明——コンパイル・リンクは通り、チップの端子自体には正しい波形が出ていたはずだが、基板上のどこからも触れられないピンだった。ユーザーが自ら回路図を確認して疑問を提示してくれたおかげで、実機での「無反応」を待たずに事前に気づけた形
- ユーザーが`ref/FRDM-MCXN947SH.pdf`（回路図PDF、既に`ref/`に配置済み・`.gitignore`対象）を提供。`pdftotext`でのテキスト抽出はNXPの2カラムレイアウトの回路図では信頼できないと判明（無関係な項目が同じ行に混在して読める）ため、`Read`ツールでページを直接画像として開いて視認する方式に切り替え。12ページ目の"ARDUINO SHIELD COMPATIBLE HEADERS"シートで、`P2_2`-`P2_7`が実際のPWM対応ヘッダピンであり、ペリフェラルも`FlexPWM0`ではなく`FlexPWM1`であることを確認・提示
- ユーザーから直接、物理ピンとPWM_0-PWM_5の対応指定があった: `P2_3=PWM0, P2_2=PWM1, P2_5=PWM2, P2_4=PWM3, P2_7=PWM4, P2_6=PWM5`——これは回路図のヘッダに直接印字された"PWM0"-"PWM5"のシルク印刷ラベルをそのまま反映したもので、物理ピン順にはなっていない
- `io.h`（`PWM_0`-`PWM_5`マクロ）、`PwmOut.cpp`（ピンテーブル、`PWM0`→`PWM1`インスタンス、クロック`kCLOCK_Pwm0_SmX`→`kCLOCK_Pwm1_SmX`、リセット`kPWM0_RST_SHIFT_RSTn`→`kPWM1_RST_SHIFT_RSTn`）、`PwmOut.h`（ドキュメント表・経緯コメント）を修正。`PWM1`もSDK側でペリフェラルインスタンスマクロと衝突するため（`PWM0`と同じ問題）、論理ピン名は既存の`PWM_0`-`PWM_5`のまま流用できた
- サブモジュール/チャンネル/ALT値は、まず既存の「pin_mux.cのpin_signal文字列内での位置カウント」方式（I3C1_SDAのAlt10確認で確立済み、`P3_6`/`P3_11`の旧テーブルでも検証再現できていた）で導出（`P2_2`=Alt6, `P2_3`=Alt4, `P2_4`-`P2_7`=Alt5）
- ライブラリ再ビルド（`arm-none-eabi-strip --strip-debug`込み、`.a`肥大化の教訓を最初から適用）・実機書き込みまで完了させ、ユーザーに再検証を依頼

- **実機バグ2: ALT値の誤り（`P2_2`/`P2_3`のみ）**: ロジアナを全6ピンに接続した状態で確認したところ、ユーザーから**「どのピンにも何も出てない」**と報告——`PWM_0`（修正後のはずの`P2_3`）single動作ですら無反応。位置カウント方式の結果を疑い、ローカルにクローン済みのZephyrプロジェクト内`modules/hal/nxp/dts/nxp/mcx/MCXN947VDF-pinctrl.h`（NXP公式データから生成されたシリコン正確なpinctrlヘッダ、`N9X_MUX(port,pin,mux)`マクロ形式）で全6ピンを突き合わせたところ、**全ピン共通でAlt5**という単純な答えが判明——`P2_2`のAlt6、`P2_3`のAlt4は誤りだった。原因は`P2_2`のalt-function一覧に他ピンには無い`CLKOUT`という項目が余分に挟まっており、これがマルチプレクサのスロットを消費しない特殊項目だったため位置カウントが1つずれていたこと（`P2_3`も同様の理由でずれ）。`PwmOut.cpp`のALT値を全て5に統一・`PwmOut.h`のドキュメントに教訓（「位置カウント方式は便利だが単独では信頼しきれない、可能なら権威あるpinctrlソースと突き合わせ、最終的には必ず実機確認」）を追記し、再ビルド・再書き込み
- ユーザーが再度ロジアナで確認し**「10msごとの変化とした．正常」**（`delay(3000)`を`delay(10)`にユーザー自身が編集して確認速度を上げた）と報告、`PWM_0`単体の動作を確認
- 追加でユーザーから「全チャンネルの出力と，独立性が保たれているかを検証」との依頼。新規テストスケッチ`test_analogWrite_all_channels_N947.ino`を作成——(A) 6チャンネル同時に異なる固定duty比（`PWM_0`≈10%〜`PWM_4`≈90%）を8秒間出力し全チャンネルの個別動作を確認、(B) `PWM_0`/`PWM_1`（sm2共有）・`PWM_2`/`PWM_3`（sm1共有）・`PWM_4`/`PWM_5`（sm0共有）の3ペアそれぞれで片方を50%固定しもう片方を0→25→50→75→100%で掃引し、周期共有・duty独立というFlexPWMサブモジュールの設計どおり固定側が影響を受けないことを検証する2フェーズ構成。実機書き込み後、ユーザーが**「確認できた」**と報告——全6チャンネルの出力とチャンネル間の独立性を実機で確認完了
- `PIN_MAPPING_N947.md`・`variants/frdm_mcxn947/README.md`の`analogWrite`セクションを、正しい`P2_2`-`P2_7`/`FlexPWM1`ベースの情報および2件の実機バグの経緯に全面更新

### tone/noToneの実機検証: 圧電サウンダで実音確認完了
analogWrite検証完了後、ユーザーから「tone/noTone」を指定。既存の`examples/Arduino_compatible_API/test_tone`（D13、"Twinkle Twinkle Little Star"のメロディを262Hz-440Hzの範囲で演奏、`tone()`/`noTone()`の呼び出しペアも含む）をそのままN947向けにコンパイル・実機書き込み。`tone()`はanalogWriteのような固定ピンテーブルを持たず、任意のデジタルピンを汎用GPIOトグルで駆動する完全にチップ非依存な実装（CTIMER0の周波数分周設定のみN947固有のシンボル名に対応済み）だったため、analogWriteで発生したような「ピン自体が間違っている」「ALT値が違う」という類のバグが起こりうる構造ではなく、一度の書き込みでユーザーが圧電サウンダを接続し**「圧電サウンダでメロディがなっていることを確認できた」**と実機確認完了を報告——音として実際に聞こえる形での確認のため、ロジアナのキャプチャよりもさらに直接的な実機検証となった。`variants/frdm_mcxn947/README.md`の該当セクションを実機検証済みに更新。これでN947の主要ペリフェラル（GPIO/Serial/Wire/Wire1/SPI/analogRead/analogWrite/tone・noTone）は全て実機検証済みとなり、残るのは任意項目のanalogRead精度確認のみ

### analogReadの実機検証: 定電圧源による精度確認完了
tone/noTone検証完了後、ユーザーから最後の任意項目「analogRead」を指定。新規テストスケッチ`examples/Arduino_compatible_API/test_analogRead_precision_N947/test_analogRead_precision_N947.ino`を作成——`A2`-`A5`の4チャンネルを毎ループ読み取り、10bit生値と`raw*3.3/1023`で計算した電圧をSerialに出力する単純な実装。ユーザーが`A2`（`P0_14`）に定電圧源を接続できることを確認したうえで実機書き込み。

- ユーザーが`A2`-`A5`の4チャンネル全てに既知の電圧（0-3.3V範囲）を順に与え、**「それぞれに与えた電圧を正確に測定できた」**と報告——全チャンネルの精度を確認完了
- `variants/frdm_mcxn947/README.md`の`analogRead`セクションに、当初のGND/3.3Vショート確認（A3のみ、変化の有無だけ確認）に加えて、この定電圧源による4チャンネル精度確認（実際の電圧値との一致）を追記

### 全GPIOピンの出力確認と`pinMode()`のバグ発見・修正
analogRead精度確認完了後、ユーザーから「サポートしてる全てのGPIOで出力が出ることを確認したい」との依頼。`D0`-`D19`（16本、A0/A1は`DISABLED_PIN`のため対象外）を1本ずつ200msのHIGHパルスで順番に光らせる「歩くビット」パターンのテストスケッチ`test_digitalWrite_all_pins_N947`を新規作成・実機確認——**正常動作**。

- ユーザーから「MicroBusのピンはどう？A153ではサポートしてなかった？」と追加の指摘。調査したところ、`io.h`/`arduino_io.h`に`MB_AN`/`MB_RST`/`MB_CS`/`MB_SCK`/`MB_MISO`/`MB_MOSI`/`MB_PWM`/`MB_INT`/`MB_RX`/`MB_TX`/`MB_SCL`/`MB_SDA`というMikroBusピンマクロがA153・N947両方に既に存在していたが、**どちらのボードでも一度もテスト・ドキュメント化されていない**（`PIN_MAPPING_*.md`未掲載）ことが判明。`pin_mux.c`で実配線を確認したところ（`P3_6`-`P3_11`のときのようなテストポイントではなく）`J5`/`J6`（Mikro Busコネクタ）に実際に配線されていることを確認——回路図の"Mikro Bus"セクションのラベルとも一致。ユーザー承認のうえ、同じ「歩くビット」パターンのテストスケッチ`test_digitalWrite_mikrobus_pins_N947`（`MB_AN`除く11本）を新規作成・実機確認
- **実機バグ発見: `MB_RX`/`MB_TX`だけ出力が出ない**: 全11本のうち`MB_RX`/`MB_TX`（`P1_16`/`P1_17`）だけロジアナに何も出ないとユーザーから報告。ユーザー自身が「ああ、I2C(I3C)になってるのか」とほぼ即座に原因を言い当てた——`pin_mux.c`の`BOARD_InitPins()`がオンボードP3T1755センサー用にこの2ピンを起動時にALT10（I3C1_SDA/SCL）へ固定しており、`DigitalInOut`の`pinMode()`実装がPORT MUXフィールドを一切触らず（ピンが既にGPIOである前提でGPIOレジスタのみ操作）、ALT10のまま残っていたことが根本原因
- ユーザーから「D18, D19がI²CとGPIOで切り替えれるように，MB_RX, MB_TXも切り替えできるように」と修正依頼。調査の結果、`I2C`/`I3C`クラスの`begin()`は`pin_mux()`を明示的に呼んでALT変更する一方、GPIO側に戻す経路がコード上どこにも存在しないと判明——`D18`/`D19`も含め全ピンが本来同じ欠陥を抱えていたが、他のピンはブート時デフォルトが偶然ALT0（GPIO）だったため今まで表面化していなかっただけ、と特定
- `arduino_layer/arduino_io.cpp`の`pinMode()`を修正——新規ピン生成時・既存ピン再設定時のどちらでも`->pin_mux( 0 )`（ALT0=GPIO）を明示的に呼ぶよう変更。これにより`pinMode()`は直前にどの周辺機能で使われていたかに関わらず、確実にGPIOとして再取得するようになった。ライブラリ再ビルド（strip込み）・関連スケッチの回帰コンパイル確認（`onboard_temperature_sensor`は外部ライブラリ`P3T1755.h`未インストールによる無関係な既存エラーのみ、回帰なしと確認）・実機書き込み
- **双方向切り替えの実機確認完了**: ユーザーが`onboard_temperature_sensor.ino`（`Wire1`経由でI3Cモードのオンボードセンサーにアクセス）→`test_digitalWrite_mikrobus_pins_N947.ino`（同じ`MB_RX`/`MB_TX`をプレーンGPIOとして駆動）の順に実機で連続実行し、**「GPIOとI²Cのどちらでも切り替えて動かせることを確認できた」**と報告
- 最後にユーザーから「A2〜A5は使える？」との質問。`arduino_io.h`でA2-A5がD-pin/MikroBusピンと同じenumに属することを確認して「使える」と回答、同じ「歩くビット」パターンのテストスケッチ`test_digitalWrite_analog_pins_N947`を新規作成・実機確認——**正常動作**
- `PIN_MAPPING_N947.md`にMikroBusピン表を新規追加、`variants/frdm_mcxn947/README.md`に「全GPIOピンの出力確認と`pinMode()`のバグ修正」セクションを新設し、上記の経緯・バグ・修正内容を記録

### MikroBusのSPI/I2C/UART追加: `Wire2`/`SPI1`/`Serial1`
全GPIO出力確認完了後、ユーザーから「MikroBus上のSPIとI²C(MB_SCL/MB_SDA)を使えるようにできる？」と依頼。調査の結果、`I2C`/`SPI`クラスのコンストラクタは渡されたピンに関わらず`unit_base`（実際に叩くLPI2C/LPSPIレジスタ）がコンパイル時に単一マクロへ固定されている作りで（`Wire`は常に`LPI2C2`、`SPI`は常に`LPSPI1`）、そのままMikroBusピンを渡してもMUXだけ切り替わり中身は既存ペリフェラルのままという不整合になると判明。`i2c.cpp`/`r01lib_spi.cpp`を確認したところ、**A156向けの分岐には既にMikroBus対応コードが存在していた**（N947だけ未実装）ため、既存パターンを移植する方針でユーザー承認のうえ着手。

- ピン・ペリフェラルの特定はZephyrの`MCXN947VDF-pinctrl.h`を最初から採用（位置カウント方式の過去の失敗を教訓化）——`MB_SDA`(`P1_0`)/`MB_SCL`(`P1_1`)は`FlexComm3`(`LPI2C3`)・Alt2、`MB_MOSI`/`MB_MISO`/`MB_SCK`/`MB_CS`(`P3_20`/`22`/`21`/`23`)は`FlexComm6`(`LPSPI6`)・Alt3、4ピンとも統一
- `mcu.cpp`にFlexComm3/6のクロック供給を追加、`i2c.cpp`の`I2C`コンストラクタに`MB_SDA`/`MB_SCL`分岐、`r01lib_spi.cpp`の`SPI`コンストラクタに`MB_MOSI`/`MB_MISO`/`MB_SCK`/`MB_CS`分岐を追加（`RESET_ReleasePeripheralReset`は`kFC3_RST_SHIFT_RSTn`/`kFC6_RST_SHIFT_RSTn`——FlexCommインターフェース単位のリセットシンボル、LPI2Cn/LPSPIn単位の専用シンボルは存在しないと判明）
- **`SPIClass`の構造変更**: 従来引数なしの単一インスタンス固定（`D10`-`D13`決め打ち、内部の`r01libSPI*`もファイルstatic変数で全インスタンス共有）だったのを、`TwoWire`と同じ設計（コンストラクタでピンを受け取る、`spi`ポインタもインスタンスメンバ化）に変更。既存の`SPI`（デフォルト引数で後方互換）はそのまま、新規`SPI1(MB_MOSI, MB_MISO, MB_SCK, MB_CS)`を追加。`TwoWire`側は元々コンストラクタがピンを受け取る設計だったため、`Wire2(MB_SDA, MB_SCL)`をそのまま追加するだけで済んだ
- ライブラリ再ビルド・回帰コンパイル確認（無問題）を経て、新規テストスケッチ`test_Wire2_MikroBus_N947`（バススキャン）・`test_SPI1_MikroBus_N947`（`MB_MOSI`-`MB_MISO`ループバック）を作成・実機確認——**両方とも実機確認済み**（ロジアナ波形・Serial出力とも問題なし）。ユーザーが独自にGPIOへの切り替えも試し、`pinMode()`修正が新ペリフェラルにも一貫して効くことを確認

### `Serial1`をMikroBusヘッダ（`MB_TX`/`MB_RX`）向けに追加
ユーザーから「MB_RX/MB_TXをSerial1にできる？」と質問。D0/D1の`Serial1`はFlexComm2競合で既に見送り済みだったが、`MB_RX`/`MB_TX`は事情が異なると判明——`pin_mux.c`のalt-function一覧に`FC5_P0`/`FC5_P1`（`FlexComm5`、Zephyrのpinctrlヘッダで両ピンAlt2と確認）という、`Wire2`が使う`FlexComm3`とも`I3C1`（専用ペリフェラルでFlexCommを消費しない）とも別の**未使用のFlexCommインスタンス**が使えることを発見。つまりこの2物理ピンはGPIO・`Wire1`(I3C1)・`Serial1`(FlexComm5/LPUART5)の3用途を排他的に切り替えて使える、D0/D1とは根本的に異なる状況だと判明し、ユーザー承認のうえ実装に着手。

- `mcu.cpp`にFlexComm5クロック分周設定を追加。`Serial.cpp`の`s_pinMap[]`（従来USBTX/USBRX→LPUART4の1エントリのみ）に`MB_TX`/`MB_RX`→`LPUART5`のエントリと`LP_FLEXCOMM5_IRQHandler`を追加。`arduino_serial.cpp`/`.h`に、以前D0/D1向けに一度削除した`Serial1`グローバルインスタンスを、今度は`MB_TX`/`MB_RX`向けとして復活
- **実機バグ発見・修正: SOSパニック**: 実装直後の実機フラッシュでSOSモールス信号のLED点滅が発生——過去のA153移植時のD0/D1バグと全く同じ症状。原因を調査したところ、`arduino_serial.cpp`が`arduino_io.h`をincludeしており、`arduino_io.h`は`MB_TX`/`MB_RX`をArduinoピン番号リナンバリングの対象に含んでいた（`#undef`後に小さな連番の`enum`値として再定義）ため、`SerialClass Serial1( MB_TX, MB_RX )`宣言の時点で`MB_TX`/`MB_RX`が生のr01lib物理ピン値ではなく再番号化された値にすり替わっていたと判明。`Serial.cpp`の`s_pinMap[]`は生のr01lib値と比較する作りのため不一致となり、`Serial::resolve_pins()`が`_base`を`nullptr`のままにして`panic()`が`static`初期化時（`setup()`実行前）に発火していた。`arduino_io.h`のinclude・リナンバリングが効く**前**に`constexpr int SERIAL1_TX_PIN = MB_TX;`等で生の値を退避し、`Serial1`の構築にはその退避値を使うよう修正
- ライブラリ再ビルド・回帰コンパイル確認（無問題）を経て再フラッシュ、新規テストスケッチ`test_Serial1_MikroBus_N947`（`MB_TX`-`MB_RX`ループバック）で**実機確認済み**（波形・Serial出力とも問題なし、とユーザー報告）
- **3モード排他切り替えの実機確認完了**: ユーザーが`onboard_temperature_sensor`（`Wire1`でI3Cアクセス）→`test_digitalWrite_mikrobus_pins_N947`（プレーンGPIO）→`test_Serial1_MikroBus_N947`（UART）→再度GPIO、の順に実機で連続実行し、同じ2物理ピンがI3C・GPIO・UARTの3モードを正しく切り替えられることを確認
- `PIN_MAPPING_N947.md`・`variants/frdm_mcxn947/README.md`を更新（セクション名を「MikroBusのSPI/I2C/UART」に拡張、D0/D1の`Serial1`見送り注記にもMikroBus側で実現した旨を追記）

### GitHub Issue対応: #1「標準MOSI/MISO/SCKマクロが未定義」
ユーザーから「githubに来ているIssueを確認して」と依頼。`gh issue list`で2件のオープンIssue（両方ともリポジトリオーナー本人が、別プロジェクト`Waveshare_TFT_Touch_Arduino`のCI設定中に発見・報告したもの）を確認・要約して提示し、ユーザーが「#1に対応する」と指定。

- **Issue #1の内容**: 各ボードの`arduino_io.h`は`SPI_MOSI`/`ARD_MOSI`/`MB_MOSI`等の接頭辞付き名前しか定義しておらず、AVR/SAMD/ESP32/Renesas UNO R4など他の全Arduinoコアが標準で提供する裸の`MOSI`/`MISO`/`SCK`が無いため、それらを直接参照するサードパーティライブラリ（例: 公式`SD`ライブラリ）のコンパイルが`'MOSI' was not declared in this scope`等で失敗する、という報告
- **対応**: A153・N947（このリポジトリで実際に配布している2ボードのみ、A156/N236/C444はまだ未配布のため対象外）の`arduino_io.h`に、`ARDUINO_PIN_RENUMBERING`のenum定義が閉じた直後（`LED_BUILTIN`と同様の「既存ピンへのエイリアス」パターン）に`#define MOSI ARD_MOSI` / `#define MISO ARD_MISO` / `#define SCK ARD_SCK`を追加。`ARD_MOSI`等は既に`SPI`グローバルインスタンスが使うデフォルトSPIピン（A153/N947ともD11/D12/D13）なので、素直なエイリアスとして機能する
- 両ボードのライブラリを再ビルド・再配置。**ついでにA153の配布用`.a`も初めてstrip-debugした**（従来49.5MBのunstrippedのままだったが、GitHub制限内で問題にならなかったため手つかずだった。今回コード変更に伴いどのみち差し替えが必要だったため、N947で確立した教訓を適用し440KBまで圧縮）
- 実際にIssue記載の再現手順（`arduino-cli lib install SD`→`#include <SD.h>`するスケッチをビルド）で検証——**両ボードとも`MOSI`/`MISO`/`SCK`関連のエラーは解消したことを確認**。ただし`SD`ライブラリ自体は`setWriteError`/`clearWriteError`/`getWriteError`という別の未実装API（`Print`/`Stream`周りのギャップ、Issue #1の範囲外）でコンパイルが通らない状態は残る——これは新規Issueとして別途起票すべき事項だが、今回はスコープ外として深追いせず
- 確認用スケッチ`test_MOSI_MISO_SCK_macros`（`MOSI==ARD_MOSI`等を検証、配線不要）を新規作成、両ボードでコンパイル確認。`API_COMPATIBILITY.md`のSPIセクション・`CHANGELOG.md`のUnreleasedセクションに追記

### N947版`test_combined_peripherals`の新規作成
ユーザーから「N947版のtest_combined_peripheralsを作って」と依頼。既存のA153版（`Wire1`のI3Cセンサー・`analogRead`・`analogWrite`・`tone`・`millis`/`micros`・`Serial1`ループバックを1ループ内で同時に回す最終統合確認スケッチ）を参考に、`examples/Arduino_compatible_API/test_combined_peripherals_N947`を新規作成。

- **A153版との構成上の違い**: `Serial1`を含めなかった。N947では`Serial1`（`MB_TX`/`MB_RX`）が`Wire1`のI3Cと全く同じ物理ピンを共有しており（MikroBusのSPI/I2C/UART追加作業で確立済みの制約）、両方を同一ループ内で同時使用するテストは「独立ペリフェラルの同時ストレステスト」にならないため除外——コメントで理由を明記し、代わりに`Wire2`/`SPI1`（こちらは物理的に独立、競合なし）を将来追加する余地があることも記載
- ピン名の差し替え: `PWM0`→`PWM_0`、`ADC_PIN`を`A0`→`A2`（N947はA0/A1非対応）
- 依存する`P3T1755.h`（外部ライブラリ、この開発環境には未インストール）のためこちらの環境ではコンパイル確認不可——ユーザー環境でのビルド・実機確認を依頼し、**「動作してる」と実機確認完了の報告あり**

### A153のMikroBus対応: `SPI1`とGPIO（実機検証済み）
N947のMikroBus対応が一段落したところで、ユーザーから「A153のMikroBus対応も行う」と依頼。着手前にA153の物理ペリフェラル構成を調査したところ、N947とは大きく事情が異なると判明。

- **調査結果**: A153のデバイスヘッダを確認したところ、`LPI2C0`が**チップ全体で1系統のみ**（独立した`Wire2`は物理的に不可能——MikroBusの`MB_SDA`/`MB_SCL`もこの唯一のI2Cペリフェラルへの別ピンルートに過ぎない）。UARTは3系統（`LPUART0`-`2`）あるが、既存の`Serial1`（D0/D1）が`Serial.cpp`の`s_pinMap[]`で既に`LPUART2`を使用しており、Zephyrの`MCXA153VLH-pinctrl.h`で確認したところMikroBusの`MB_TX`/`MB_RX`も同じ`LPUART2`にしか接続されていない（独立した新規`Serial1`も不可能）。SPIのみ`LPSPI0`/`LPSPI1`の2系統があり、`SPI`（Arduinoヘッダ）は`LPSPI1`のみ使用中——**未使用の`LPSPI0`を使った本物の独立`SPI1`は実現可能**と判明。この分析結果をユーザーに提示し、「SPI1とGPIOだけ対応にする」との回答を得た
- **実装**: `arduino_io.cpp`の`pinMode()`にN947と同じALT0再取得の修正を適用（A153ではI3Cのような起動時ALT10固定ピンは無いため未発覚の潜在バグだったが、予防的に適用）。`r01lib_spi.cpp`の`SPI`コンストラクタに`MB_MOSI`/`MB_MISO`/`MB_SCK`/`MB_CS`分岐を追加（`unit_base=LPSPI0`）。ALT値はZephyrのpinctrlヘッダで確認したところ、MikroBus用`LPSPI0`・既存`SPI`用`LPSPI1`ともに偶然Alt2で一致していたため分岐不要だった。`arduino_spi.h`/`.cpp`の`SPIClass`もN947と同じ構造変更（コンストラクタでピンを受け取る、`spi`ポインタをインスタンスメンバ化）を適用し、新規`SPI1(MB_MOSI, MB_MISO, MB_SCK, MB_CS)`を追加
- **実機バグ発見・修正: `LPSPI0`にクロックが供給されていなかった**: 確認用スケッチ`test_SPI1_MikroBus_A153`（`test_SPI1_MikroBus_N947`と同構成）を実機フラッシュしたところ、ユーザーから「CS以外出てない」と報告。`mcu.cpp`を確認したところ、既存の`SPI`用`LPSPI1`にはクロック分周・アタッチの設定があったが、新規`LPSPI0`向けの設定が丸ごと漏れていた——`LPSPI0`は元々このコードベースで一度も使われたことがないペリフェラルだったため、誰も配線したことがなかった。`CLOCK_SetClockDiv(kCLOCK_DivLPSPI0,1u)`＋`CLOCK_AttachClk(kFRO12M_to_LPSPI0)`を追加して解消。ライブラリ再ビルド・回帰コンパイル確認（無問題）を経て再フラッシュ、ユーザーが**「ループバック，波形ともにOK」**と実機確認完了
- GPIO側は`test_digitalWrite_mikrobus_pins_A153`（全12ピン、`MB_AN`はN947と違い`DISABLED_PIN`ではなく実ピンのため含む）で実機確認済み——**「完璧」**とユーザー報告
- `PIN_MAPPING_A153.md`・`variants/frdm_mcxa153/README.md`を更新（MikroBusピン表・`SPI1`の技術詳細・Wire2/Serial1が物理的に不可能である理由を記録）
- ユーザーから「test_combined_peripheralsを更新してtest_combined_peripherals_A153とする」と依頼。既存の`test_combined_peripherals`（N947版作成時にA153版の存在に気づき参考にしていたもの）を`test_combined_peripherals_A153`へリネームし、新規`SPI1`（`MB_MOSI`-`MB_MISO`ループバック、`transfer16()`を毎ループ実行）を追加——`Wire1`(I3C0)・`Serial1`(LPUART2)・`analogRead`(ADC)・`analogWrite`(FlexPWM0)・`tone`(CTIMER0)のどれとも衝突しない独立ペリフェラルのため、既存のストレステストにそのまま統合できた。`P3T1755.h`依存のためこの環境では直接コンパイルできず、一時的にセンサー呼び出しをスタブ化したスクラッチコピーで構文面のみ確認（本番ファイルは変更せず）。ユーザー環境でのビルド・実機確認を依頼し「OK」の報告あり
- コミット時、複数ファイルを1回の`git add`にまとめた際、存在しないパスが1つ混じっていたためコマンド全体が失敗し、他の正当なファイルも巻き込まれて未ステージのまま最初のコミット（`2cb3783`）に含まれていなかったことが判明（push後に`git status`で発覚）。フォローアップコミット（`3e9d6e1`）で残りのファイルを追加して解消——教訓として、`git add`に複数パスを渡す際は個々の存在を事前確認するか、コミット直後に`git status`で漏れがないか確認する習慣が必要

### GitHub Issue対応: #3「Printクラスにwrite error追跡APIが無い」
Issue #1対応時に見つかっていた`SD`ライブラリの別の未解決エラー（`setWriteError`/`clearWriteError`/`getWriteError`）について、ユーザーが正式にIssueとして起票し（本人がIssue #1と同じ経緯・別プロジェクトのCI設定中に発見）、「issue #3に対応する」と依頼。

- **Issue #3の内容**: `Print`クラスに標準Arduino APIの`setWriteError()`（`protected`、派生クラスが内部で呼ぶ）・`getWriteError()`/`clearWriteError()`（`public`）が無く、これらを使う`SD`ライブラリの`SdFile`/`File`クラスがコンパイルできない、という報告。Issue本文に実装方針まで具体的に記載されていた（`private: int write_error = 0;` / `protected: void setWriteError(int err=1)` / `public: int getWriteError()` / `void clearWriteError()`）
- **対応**: A153・N947両方の`Print.h`（`arduino_layer/`と`hardware/variants/*/include/`の計4箇所）に、Issue記載のシグネチャ・アクセス指定子どおりに追加。`getWriteError()`/`clearWriteError()`は既存の`availableForWrite()`の直後（`public`セクション）に、`setWriteError()`は既存の`private:`セクション直前に新規`protected:`セクションとして追加し、`_write_error`メンバは既存の`private:`ヘルパー群と一緒に配置
- ライブラリ再ビルド・両ボードの回帰コンパイル確認（無問題）を経て、実際にIssue記載の再現手順（`SD`ライブラリをインストールし`#include <SD.h>`するスケッチをビルド）で検証——**両ボードとも完全にコンパイル成功**（`-Waddress-of-packed-member`警告のみ残るが、Issue本文に「これは無関係・無害なので無視してよい」と明記済みのもの）。これでIssue #1・#3両方が原因だった`SD`ライブラリのビルド不能が解消
- 確認用スケッチ`test_Print_writeError`（`FlakyPrint`という`Print`派生クラスを自作し、`setWriteError()`呼び出し前後で`getWriteError()`/`clearWriteError()`が正しく追跡・リセットされるかを検証、配線不要）を新規作成、A153実機で4項目とも「全てOK」の実機確認済み。`API_COMPATIBILITY.md`・`CHANGELOG.md`のUnreleasedセクションに追記

### 実プロジェクト（Waveshare_TFT_Touch_Arduino）での動作確認と、実機バグ2件・Issue #2の発見・修正
Issue #1・#3が対応済みになったことを受け、これらのIssueの発端となった実プロジェクト`Waveshare_TFT_Touch_Arduino`（ユーザー自身のリポジトリ、ローカルに`~/dev/Arduino/libraries/Waveshare_TFT_Touch/`としてクローン済み）で実際にexampleがコンパイル・動作するかを検証する依頼。当初`examples/SDBitmapViewer/`のみを指定されたが、ユーザー自身が「間違い」と訂正し、ライブラリ全体（親ディレクトリ）を指定し直した。`arduino-cli compile --library <path> ...`（サンプルが標準ライブラリ検索パス外にある場合の正しい指定方法、`upload`単体では`--library`フラグが存在せず`compile --upload`と組み合わせる必要があると判明）で`SDBitmapViewer`（LCD+SDカード、SPIバス共有・別CS）が両ボードともコンパイル成功——Issue #1・#3が実際にこのプロジェクトのビルド不能を解消したことを確認

#### 実機バグ発見1: LCD画像の乱れ（SPIのCSピンがハードウェアPCS機能に強制mux）
ユーザーが実機（A153）で`SDBitmapViewer`を実行したところ、「R3, Minimaでは正常に表示できたbmpファイルの画像が乱れて表示される．しかも描画が非常に遅い」と報告（写真添付、NXPロゴが斜めの帯状ノイズで乱れる）。ユーザーから「以前の検討ではissue #2は描画速度との直接の関係はなさそうという結論になった．そのため保留にしてある．それよりも画像の乱れを優先してfix」との明確な優先順位指示。

- **切り分け**: SDの読み取り(`f.read`)とLCDへの書き込み(`tft.startWrite/writePixels/endWrite`)を完全に分離した診断スケッチ（Phase A: SD読み取りのみでチェックサム比較、Phase B: `tft.*`を使った合成カラーバーパターンのみ）を作成し実機確認。Phase Aは2回とも同一チェックサムで安定・SHORT READ皆無（SD読み取り自体は正しい）、Phase Bはカラーバーが正しく表示（LCD書き込み自体も正しい）——にも関わらず**Phase A（`tft.*`を一切呼んでいない）実行中に画面に斜めの黒い点が走る**という一見矛盾した結果が得られ、これが決定的な手がかりとなった
- **根本原因特定**: `r01lib_spi.cpp`の`SPI`コンストラクタが、渡された`cs`引数のピンを無条件で`_cs.pin_mux(2)`によりLPSPIハードウェアのPCS（Peripheral Chip Select）機能へmuxしていた。これにより(1) `ST7789`ライブラリが`pinMode`/`digitalWrite`で行う手動CS制御が`SPI.begin()`実行後は完全に無効化される（ピンがGPIOでなくなるため）、(2) **さらに深刻なのは、同じSPIバスを共有する別デバイス（SDカード、CS=D5）の`SPI.transfer()`呼び出しのたびに、LPSPIハードウェアがLCDのCS(D10)を自動でパルスしていた**ため、SD向けの意味のないデータがLCDのコマンド/データレジスタに誤って取り込まれていた。`chip_select`メンバをコンストラクタ内で確認したところ、N947側には既に未使用の`cs_manual_control()`という手動CS切り替えメソッドが存在していた（A153には存在せず）ことも判明——おそらく過去のIssue #2調査時の未完成の対策と推測
- **修正**: A153・N947とも、コンストラクタでCSピンをLPSPIハードウェアPCS機能へmuxするのをやめ、常にGPIO（スケッチ側の`digitalWrite`制御下）のままにするよう変更。これは本家Arduinoの標準的なSPI流儀（CSは常にスケッチ側の責任）と一致する。N947は既存の`cs_manual_control(true)`をコンストラクタから呼ぶ形に、A153は該当ピンのmux呼び出し自体を削除する形で対応。両ボードともライブラリ再ビルド・strip・配置、回帰コンパイル、実プロジェクトの`SDBitmapViewer`のコンパイル確認を経て、実機A153に書き込み直し——**ユーザーが画像乱れの解消を確認**（「画像の乱れは解消された．でもまだ遅い」）

#### Issue #2の修正（画像の乱れとは無関係と判明も、Issueとしては正当な修正）
画像乱れ解消後、ユーザーから「まだ遅い．Issue #2の可能性が高いのでこれもfix」との依頼。`gh issue view 2`で内容確認: `SPI::frequency()`/`mode()`が設定変更のたびに`LPSPI_Deinit()`（クロックゲート停止＋全レジスタリセット）+`LPSPI_MasterInit()`（CFGR1・FIFOウォーターマーク・ダミーデータまで含めた全再構築）という重い処理を行っており、2台のSPIデバイスが毎ループ異なる`SPISettings`で交互動作する構成（例: タッチ+LCD）で無駄なコストを払うという指摘

- **修正**: NXP SDK（`fsl_lpspi.c`）のソースを精査し、`LPSPI_MasterInit()`内部で実際に何が行われているかを確認。`LPSPI_MasterSetBaudRate()`（ボーレート、モジュール無効化のみ必要）・TCRレジスタへの直接書き込み（CPOL/CPHA/LSBF/PRESCALE、`LPSPI_MasterTransferBlocking()`自身がCONT/CONTC/RXMSK/PCS/WIDTH以外のTCRフィールドをtransfer毎に触らないことを確認済み）・`LPSPI_MasterSetDelayTimes()`を使い、「無効化→変更が必要なレジスタだけ直接書き換え→再有効化」という軽量な方式に`frequency()`/`mode()`/`bit_order()`を置き換え（`LPSPI_Deinit()`/`LPSPI_MasterInit()`を使わない）。両ボードとも`-Wall`警告ゼロでビルド確認、実機書き込みして確認を依頼したが、**ユーザーから「速度は変わらない」と報告**——Issue #2のメカニズム自体は正しく修正されたが、このワークロード（`SDBitmapViewer`）における実際のボトルネックではなかったと判明

#### 実機バグ発見2: SDライブラリのスカラーバイト転送が真のボトルネックと判明
ユーザーから追加情報「R3で3秒の描画にA153では11秒」（約3.7倍遅い）。単発の再初期化コストでは説明しきれない規模のため、実際の`drawBmp()`と同じチャンク単位でSD読み取り/LCD書き込みを別々に`micros()`計測する診断スケッチを新規作成・実機書き込み。結果:
```
chunkCount=2400  totalUs=10467071
sdTotalUs=8998921 (85.9%)  avg SD read per chunk(us)=3749
lcdTotalUs=1280173 (12.2%)  avg LCD write per chunk(us)=533
```
SD読み取りが全体の85.9%を占め、96バイトのチャンク読み取りに平均3749µsもかかっている（同程度のバイト数を送るLCD書き込みの7倍以上）ことが判明。

- **原因**: 標準`SD`ライブラリの`spiRec()`は`SPI.transfer(0xFF)`という**1バイトずつのスカラー転送**をループで呼ぶ実装（`Sd2Card.cpp`で確認）。このプロジェクトの`SPIClass::transfer(uint8_t)`は、LCDの一括転送（`SPI.transfer(buf,size)`）と全く同じ`spi->write()`→`LPSPI_MasterTransferBlocking()`という重い汎用パスを1バイトのためだけに通っていた。`fsl_lpspi.c`のソースを精査したところ、この関数は毎回「無効化→引数チェック→FIFOフラッシュ→ステータスフラグクリア→再有効化→TCR書き込み(TX FIFO空待ち込み)→もう一度TCR書き込み→FIFO経由でのバイト転送」という、大量バイト・複雑な転送を安全に扱うための防御的な処理を1バイトのためだけに毎回フルで行っており、実際のビットクロック時間（4MHzで約2µs）に対し約37µsもの固定オーバーヘッドが乗っていた
- **修正**: `SPI`クラスに`transfer_byte(uint8_t)`という軽量パスを新設（A153/N947両方の`r01lib_spi.h/.cpp`）。TCRの動的フィールド（PCS/CONT/CONTC/RXMSK/TXMSK）を「単発・非continuous・TX+RX有効」の固定値へ都度書き込み（FIFO空待ち不要——このパスでは呼び出し間で必ずモジュールがアイドル状態に戻っていることを利用）、あとはSDKの`LPSPI_WriteData()`/`LPSPI_ReadData()`とステータスフラグ（`kLPSPI_TxDataRequestFlag`/`kLPSPI_RxDataReadyFlag`、SDK自身が内部で待っているのと同じフラグ）を直接ポーリングしてTDR/RDRを操作するだけの実装に置き換え、`LPSPI_MasterTransferBlocking()`の防御的な毎回リセットを完全にバイパス。CPOL/CPHA/PRESCALE/LSBF/FRAMESZは`frequency()`/`mode()`/`bit_order()`が既に正しく維持している値をそのまま使うため触れない。`SPIClass::transfer(uint8_t)`（Arduino層）をこの新パスに接続
- 両ボードとも`-Wall`警告ゼロでビルド確認、回帰コンパイル問題なし。診断スケッチを再書き込みしてユーザーが確認、**「良くなりました」**と改善を確認（正確な計測値・R3比の最終確認は今後のフォローアップ）

### ボード表示名の変更、ピン配置図の追加、リリース前チェック
- **ボード表示名の変更**: Arduino IDEのボード選択ダイアログで両ボードとも`(NXP Cortex-M33)`と表示され、Zephyr版など同名ボードを提供する他のパッケージと区別が付かないという指摘。`boards.txt`の`frdm_mcxa153.name`/`frdm_mcxn947.name`を`FRDM-MCXA153 (mcx-arduino-core)`/`FRDM-MCXN947 (mcx-arduino-core)`に変更（`arduino-cli board listall`で反映確認済み）。`TUTORIAL.md`/`.ja.md`のボード選択手順の記載も追従
- **ピン配置図の追加**: ユーザーがN947向けの手書きピン配置図（`img/pins-FRDM-MCXN947.png`）を新規作成、`PIN_MAPPING_N947.md`から参照。A153の既存図（`img/pins-FRDM-MCXA153.png`、単一ファイル）もArduinoヘッダ用（`-ard.png`）とMikroBusヘッダ用（`-mb.png`）の2枚に分割し、`PIN_MAPPING_A153.md`が両方参照、`TUTORIAL.md`/`.ja.md`はArduinoヘッダ図のみ参照。README.mdの単一図埋め込みは削除（各ボードの図は各`PIN_MAPPING_*.md`側に集約する方針に統一）。ユーザーが図の中身を確認・修正した後、`PIN_MAPPING_N947.md`のalt text誤り（`![pins-FRDM-MCXA153](../img/pins-FRDM-MCXN947.png)`——N947の画像なのにalt textがA153のままだった）を発見・修正
- **チュートリアルにボード限定の注記を追加**: N947対応が増えたことで「このチュートリアルはどのボード向けか」が曖昧になりうるため、`TUTORIAL.md`/`.ja.md`冒頭に「このチュートリアルの例はFRDM-MCXA153を使用しています」という注記を追加
- **リリース前チェック依頼への対応**: ユーザーから「リリース前に確認しておくことは？」と依頼を受け、作業ツリーの未コミット差分（なし）・`.DS_Store`混入（なし）・`ref/`のgitignore状態（正常）・GitHub Issue #1/#2/#3のopen状態（方針通り）・全50サンプルスケッチの両ボード回帰コンパイルを実施。既知の制約（外部ライブラリ`P3T1755.h`未インストール、6本）を除き、**3本のサンプル（`test_Analog_read_write`/`test_PWM_pin_identify`/`test_analog_resolution_and_misc`）がN947でのみコンパイルエラー**になることを新規発見——これらはA153向けの古い汎用サンプルで、素の`PWM0`-`PWM5`（アンダースコアなし）を使っており、当時N947側は名前衝突回避のため`PWM_0`-`PWM_5`（アンダースコア付き）という別名にしていたため
- また、git追跡外のローカル空ディレクトリ`examples/Arduino_compatible_API/test_String_reserve_getBytes/`（`.ino`ファイルが存在しない）も発見したが、リポジトリに一切影響しないためユーザー判断で放置可とした

### N947の`analogWrite`ピン名を`PWM_0`-`PWM_5`から`PWM0`-`PWM5`に統一（A153と共通化）
上記チェックで見つかったPWM0/PWM_0問題について、ユーザーから「マクロは共通でPWM0が使えるようにしたい」と依頼。「A153ではどう解決したか」との質問に対し、**A153はこの問題自体が発生していない**（A153のSDKはFlexPWMインスタンス名を`FLEXPWM0`という別文字列で定義しており、`PWM0`というマクロ自体を定義しないため、最初から素の`PWM0`-`PWM5`が自由に使えていた）と回答。N947だけがSDK自体が`PWM0`/`PWM1`をFlexPWMペリフェラルインスタンス（`(PWM_Type*)PWM0_BASE`等）として定義しているため、本物の名前衝突が存在すると説明。

- **既存の前例を発見**: `source/r01device/led/LEDDriver.h`（別のLEDドライバコード、PCA995x系）が、全く同じ「SDKの`PWM0`と自前の`PWM0`（LED enum用）が衝突する」問題を`#undef PWM0`で解決していることを発見——同じ技法をio.hに適用できると判断
- **PWM1固有の制約**: `PwmOut.cpp`のN947実装は、SDKの`PWM1`（`FlexPWM1`インスタンスへのポインタ）をドライバ呼び出し内で直接使用（`PWM_Init(PWM1,...)`等、計9箇所）。単純に`io.h`で`PWM1`を`#undef`+再定義すると、同じ翻訳単位内で`PwmOut.cpp`自身がSDKの意味を失いビルドが壊れる。`PWM2`-`PWM5`はSDKが定義していないため無条件に安全、`PWM0`はSDKの意味をどこも使っていないため安全、`PWM1`だけがこの制約を受けると特定
- **実装**:
  - `io.h`: `PWM0`/`PWM1`を`#undef`してから、6ピン全てを`PWM0`-`PWM5`（アンダースコアなし）として再定義
  - `PwmOut.cpp`（N947分岐）: `#include "PwmOut.h"`（io.hを間接include）の**前**に`static PWM_Type * const FLEXPWM1 = PWM1;`でSDKの元の意味を退避してから使うよう変更、ドライバ呼び出し9箇所を全て`FLEXPWM1`に置き換え。`s_pins[]`テーブル自体は`PwmOut.h`include**後**に評価されるため、`{ PWM0, ... }`等の記述はio.hが再定義したArduinoピン値を正しく指す（A153の`s_pins[]`と同じ挙動）
  - `arduino_layer/arduino_io.h`: Arduinoピンリナンバリング機構（生のr01lib値を捕捉する配列→`#undef`→小さい連番へ再定義する`enum`という毎ピン共通の仕組み）内の`PWM_0`-`PWM_5`を`PWM0`-`PWM5`に統一
  - `PwmOut.h`のドキュメント表・経緯コメント、`examples/Arduino_compatible_API/test_analogWrite_*_N947`/`test_combined_peripherals_N947`の3スケッチ、`PIN_MAPPING_N947.md`・`API_COMPATIBILITY.md`・`variants/frdm_mcxn947/README.md`も全て新しい命名に追従（`variants/frdm_mcxn947/README.md`は一括置換で「以前は`PWM_0`という名前にしていた」という過去形の説明文まで書き換わってしまう事故が一瞬発生し、手動で修正）
- ライブラリ再ビルド（`-Wall`警告ゼロ）・ヘッダ同期・全50サンプルの両ボード回帰コンパイルを実施、チェックで見つかった3本を含め問題なくコンパイル成功することを確認
- **実機検証済み**: `test_analogWrite_all_channels_N947`（リネーム後の`PWM0`-`PWM5`で書き直し）をN947実機に書き込み、ロジックアナライザで動作確認——SDKマクロ衝突回避の核心部分である`PWM0`/`PWM1`ペア（sm2共有）を含む全6チャンネルの出力、およびペアごとの独立性（片方固定・片方掃引）が正常動作することを確認

### リリース前最終チェックとv0.3.0リリース完了
ユーザーから「リリース前に他にやっておくべきことは？」との依頼を受け、作業ツリーのクリーンさ・全50サンプルの両ボード回帰コンパイル・md間の内部リンク切れ・variant READMEの古い「暫定」表記の有無を確認、いずれも問題なし。CHANGELOG.mdの`[Unreleased]`→`[0.3.0]`変換とリリース実作業自体は「実際にリリースする際に判断」として一旦保留を提案したところ、ユーザーから「リリース作業を行う」と明確な指示。

- **`prepare0.3.0`→`main`マージ**: `main`が分岐なしの祖先だったため`git merge --ff-only`でfast-forward（`17b4959`→`3137057`、24コミット）。push成功
- **CHANGELOG.md確定**: `[Unreleased]`を`[0.3.0] - 2026-08-16`に変更してコミット（`ce7c648`）
- **リリースzip作成**: `git archive --format=zip --prefix=mcx/ HEAD:hardware/nxp/mcx`で単一トップレベルディレクトリ構造を確保。**A153の`.a`は`.gitignore`対象のため`git archive`に含まれない**ことを確認し、直近ビルド済みのstrip済み`.a`を手動でzipに追加（N947の`.a`は`hardware/`配下にコミット済みのため`git archive`だけで含まれる——A153/N947で扱いが違う点に注意）
- **リリース前ローカル検証（今回新規に実施）**: 過去のv0.2.1（zip構造バグ）・v0.2.2（Linux大文字小文字バグ）がいずれも「ローカル開発用symlink環境では再現せず、実際に公開されたzipをインストールして初めて発覚」した教訓を踏まえ、今回は**実際に作成したリリースzipをローカルで展開し、開発用symlinkを一時退避した上で本物のBoards Manager相当のインストール状態を再現**（`~/Library/Arduino15/packages/nxp/hardware/mcx/0.3.0`に実ファイルとしてコピー）。この状態で`hello_world`・SPI CS修正回帰・PWM0/PWM1修正回帰を含む4スケッチを両ボードでコンパイル確認——全て成功。検証後、開発用symlinkを復元
- **GitHub Release作成**: `gh release create 0.3.0`でzip添付・CHANGELOG該当セクションをリリースノートとして使用。タグpush時の自動`update_package_index.yml`実行は既知のdetached HEAD問題で失敗することを確認（想定通り）、`gh workflow run update_package_index.yml --ref main`で手動実行しchecksum確定（`de9c8bd`、SHA-256:`f253a06284b78a41f5709dc2dd7d6abf75d56ea9905c8d4d8c1f2eff54510772`、ローカルで計算した値と完全一致確認済み）
- **Issue #1/#2/#3**: `main`マージ時、各コミットメッセージの`fixes #N`表記によりGitHubが自動的にclose——手動でcloseする前に気づき、代わりに各Issueへ「Shipped in 0.3.0」コメントを追加してリリースへのリンクを残した
- **Arduino IDE Boards Manager経由インストールの実機検証**: ユーザー依頼で開発用symlink（`0.3.0-dev`）を一時退避し、ローカルのpackage indexキャッシュ（0.2.2時点のまま古かった）も削除した上でユーザー自身がArduino IDEを再起動しBoards Manager経由でインストール。**macOSでインストール〜ビルド〜アップロード〜動作までN947で確認完了**と報告。検証後、開発用symlinkを復元
- **Windows/Linuxでも実機検証完了**: 後日、ユーザーから「WindowsとLinuxの両方で正常に動作．インストールからビルド，アップロード，動作までをN947で確認した」と報告。**これでv0.3.0はmacOS・Windows・Linuxの3プラットフォームすべてでBoards Manager経由インストール〜実機動作まで検証済み**（v0.2.2までの前例と同じ検証範囲）

---

## v0.3.1 で作業中の内容（未リリース）

### MCUXpresso SDK APIを直接呼ぶサンプルの追加: `test_GPIO_toggle_speed_SDK_API`
v0.3.0リリース後、`platform.txt`を`0.3.1`に更新しローカル開発用symlinkも`0.3.1-dev`に改名して次の開発サイクルを開始（ユーザー指示）。最初の作業として、ユーザーから「MCUXpresso SDKのAPIをスケッチから呼んで使う例を作って。GPIO出力のHIGHとLOWを交互に繰り返すIO速度計測のためのテストで、GPIOの設定までをArduino SDKで、HIGH/LOW出力をMCUXpresso SDKのAPIでやる」という依頼。

- **構成**: `pinMode()`（Arduino API）でGPIOの方向・PORT muxを設定した後、`digitalPinToPort()`/`digitalPinToBitMask()`（この プロジェクト独自のarduino_layer——fast-GPIO/ビットバンギング用に元々用意されていたヘルパー）で生の`GPIO_Type*`とビットマスクを取得し、それをMCUXpresso SDK純正の`GPIO_PortSet()`/`GPIO_PortClear()`（`fsl_gpio.h`）に直接渡してHIGH/LOW出力を行う、という3層（arduino_layer→r01lib→SDK）を跨ぐ構成。`digitalWrite()`ベースのループと速度比較する形にした
- **実装時のミス**: Doxygen風コメント内で`GPIO_Type*/bitmask`と書いたところ、`*/`がブロックコメントの終端として解釈されコンパイルエラーになった——コメント内で`*/`という文字列を書く際の典型的な罠。「GPIO_Type pointer and bitmask」と書き換えて解消
- **ループアンロールの追加**: ユーザーから「ループのオーバーヘッドが大きくなるので、アンロールしてその影響を軽減」との指摘。特にSDK直接呼び出し側は1回のトグルがインライン展開されたレジスタ書き込み2命令程度で終わるため、ループのcompare/increment/branchオーバーヘッドが相対的に無視できなくなる。`DW_TOGGLE`/`SDK_TOGGLE`マクロを定義し、ループ本体に10個ずつ並べる形（UNROLL=10）で対応
- **実機検証済み（A153・N947両方）**:

| | A153 (96MHz) | N947 (150MHz) | 比率 |
|---|---|---|---|
| `digitalWrite()` | 784.7ns/toggle (1.274MHz) | 488.8ns/toggle (2.045MHz) | 1.61x |
| SDK直接 (`GPIO_PortSet`/`Clear`) | 22.9ns/toggle (43.620MHz) | 14.67ns/toggle (68.166MHz) | 1.56x |
| Speedup | 34.23x | 33.32x | — |

  両ボードの速度差比率（1.56〜1.61x）が、クロック周波数比（150MHz/96MHz = 1.5625x）にほぼ一致——両パスとも実行サイクル数自体はボード間でほぼ同じで、実測時間の差は純粋にクロック周波数の違いで説明できることが確認でき、ベンチマークとして筋が通っている結果と判断
- サンプルは`examples/Arduino_compatible_API/test_GPIO_toggle_speed_SDK_API/`としてコミット・push済み

### 調査: Arduino IDEの「Go to Definition」が効かない問題（対処は見送り、既知の問題として記録）
ユーザーからv0.3.1に入れたい機能としてもう1件、「Arduino IDEでマクロ文字列をハイライトしてGo to Definitionを選んでも定義元ファイルにジャンプできない」という報告。

- **切り分け1（マクロの種類）**: AskUserQuestionで具体的にどのシンボルで試したか確認。「D2/A0等のピン名（`#define`→`#undef`→`enum`の2段階リナンバリング）」「`LED_BUILTIN`等の単純な1回きりの`#define`」「`DEC`/`HEX`/`BIN`等Print.h内の定数マクロ」の3つすべてで発生、との回答——2段階リナンバリング特有の問題ではなく、マクロというシンボル種別全般の問題らしいと推測
- **切り分け2（決定的な手がかり）**: ユーザーが実際にArduino IDEで`pinMode`（マクロではなく実在する関数）にGo to Definitionを試したスクリーンショットを提供。**"No definition found for 'pinMode'"** — マクロだけでなく関数もダメだと判明し、仮説が根本から変わった
- **根本原因の特定**: このプロジェクトは「プリビルド`.a`配布方式」を採用しており、配布物（`hardware/nxp/mcx/variants/*/include/`）に含まれるのはヘッダ（宣言）のみ。`pinMode()`等の実装本体（`arduino_layer/*.cpp`）はエンドユーザーの手元に一切配布されておらず、コンパイル済み`.a`（デバッグシンボルもstrip済み）に固められているだけ。ジャンプ先のソース自体が存在しないため、これは実装バグではなく配布方式そのものに起因する構造的な制約
- **比較検証**: ユーザーの依頼で、ローカルにインストール済みの純正`arduino:renesas_uno`コア（`~/Library/Arduino15/packages/arduino/hardware/renesas_uno/`）の実際のディレクトリ構成を調査。`cores/arduino/`配下に`digital.cpp`等114個の`.h`・31個の`.c`・30個の`.cpp`という**実装ソースそのもの**が配置されており、プリビルドの`.a`は各variant配下の`libfsp.a`（Renesas純正SDK＝FSPのみ）だけだと確認。つまり純正コアは「Arduino層はソース配布、下位のベンダーSDKだけプリビルド」という構成で、これがGo to Definitionが機能する理由だと確定
- **対処方針の検討**: 理屈上は`arduino_layer/*.cpp`を`cores/arduino/`配下にソースのまま配置し、`platform.txt`のビルドレシピを標準的な逐次コンパイル方式に変更すれば（NXP SDKドライバ部分はrenesas_unoの`libfsp.a`同様プリビルドのまま残す想定）、同様にGo to Definitionが機能するようになるはずと判明。ただしこれはビルドレシピの構造自体の変更・ボード共通/固有コードの再整理・ビルド時間への影響・パイプライン変更に伴う実機再検証の必要性を伴う、v0.3.1のパッチ規模を明らかに超える独立したアーキテクチャ変更と判断し、**今回は対処を見送り**
- ユーザー指示で、CLAUDE.md（このセクション）とREADME.mdの両方に既知の問題として記録。当初README.mdに独立した「## Known Issues」セクションを新設したが、ユーザーから「それほど大きな問題ではないのでもう少し柔らかい注意点として書いておけないか、編集前に案を出して」と指摘。案A（見出しをやわらかく変更）・案B（独立見出しを作らず`## Architecture`セクションの説明に溶け込ませる）・案C（最小限の1〜2文）の3案を提示し、ユーザーが案Bを選択。独立見出しを削除し、`## Architecture`のプリビルドライブラリ説明の直後に「副作用として...」という一文＋実装ソースの参照先（`MCUXpresso_project/*/arduino_layer/`等）を追記する形に変更

### SDライブラリの`-Waddress-of-packed-member`警告を抑制（v0.3.1）
前セッションで「次のリリースで解決する」と約束していた件に対応。`platform.txt`の`compiler.cpp.flags`に`-Wno-address-of-packed-member`を追加。この変更は純粋な診断（警告）抑制フラグで、コード生成には一切影響しないこと（`-W`系フラグは`-O`/`-f`系と違いコードを変えない）、かつ`SD`ライブラリはスケッチビルド時にのみコンパイルされ、プリビルド`.a`（r01lib/arduino_layer/drivers）には一切関与しないことを確認済みだったため、対応前にユーザーへ「全機能の実機確認は不要なレベル」と説明し合意を得た上で着手。両ボードで`hello_world`のコンパイル確認と、`SD`ライブラリを使う`SDBitmapViewer`のコンパイルで警告が完全に消えたことを確認（修正前は複数の`-Waddress-of-packed-member`警告が出ていた）

### `Arduino_incompatible_API`カテゴリのI3Cサンプルで発覚したSOSパニックを修正
`examples/Arduino_incompatible_API/r01lib_I3C/`（未コミットのローカルファイル、以前から存在）を実行するとSOSパニックになるとユーザーから報告。原因はMikroBus向け`Serial1`実装時に確立済みの「Arduinoリナンバリングと生のr01lib値の食い違い」バグと全く同じパターン——`I3C i3c(I3C_SDA, I3C_SCL)`は`<Arduino.h>`をincludeしているため`I3C_SDA`/`I3C_SCL`がArduinoリナンバリング後の小さい整数に解決される一方、`I3C`クラスのコンストラクタ内部（`i3c.cpp`、生のr01lib値の世界）のピン検証`panic()`ガードはそれと一致せず落ちていた。既存の姉妹サンプル`r01lib_API.ino`が確立している「シンボル名ではなく生の物理ピン名（`P3_13`等）を使う」という規約に倣い、`I3C_SDA`/`I3C_SCL`をA153での生のr01lib値`P0_16`/`P0_17`に置き換えて解消。`arduino-cli compile`で確認済み（このサンプル自体は元々gitで未追跡のローカルファイルのため、コミットは未実施）

### v0.3.1リリース完了
- **リリースzip作成**: `git archive --format=zip --prefix=mcx/ HEAD:hardware/nxp/mcx`で単一トップレベル構造を確保した上で、A153の`.a`（`.gitignore`対象のため`git archive`に含まれない）を正しい相対パス（`mcx/variants/frdm_mcxa153/lib/`）に手動追加——一度`zip -j0`で誤ってトップレベル直下に追加してしまうミスをした後、展開→ファイル追加→再zipという安全な手順に切り替えて修正。最終zip: SHA-256 `909cfa2c29be58bad21465caf5773d113bf545d716849adef8ea507a78066e69`、1519992 bytes
- **GitHub Release作成**: `gh release create 0.3.1`でzip添付・CHANGELOG該当セクションをリリースノートとして使用。ダウンロード後のchecksum再計算でも同じ値と一致することを確認
- **ステージングブランチ方式を初適用**: `staging-0.3.1`ブランチを作成し、`package_nxp_mcx_index.json`の0.3.1エントリだけを検証済みchecksumで上書きしてpush。ユーザーがこのブランチのraw URLをArduino IDEのAdditional Boards Manager URLsに一時設定し、開発用symlink（`0.3.1-dev`）を`packages/`外へ完全退避・ローカルインデックスキャッシュ削除の上でBoards Manager経由インストールを実施
- **macOS・Windows・Linuxの3プラットフォームすべてでインストール〜動作確認完了**とユーザー報告
- 検証完了後、`main`に対して`update_package_index.yml`を`gh workflow run --ref main`で手動実行しchecksum確定（`e74604c`、ステージングブランチで検証済みの値と完全一致）。ステージングブランチは役目を終えたためリモート・ローカルとも削除（ローカル削除は`git branch -D`——ステージング用コミット自体は`main`にマージされておらず、内容はworkflow生成のコミットで実質的に置き換えられているため強制削除で問題ない）
- 開発用symlinkは検証後に復元（このセッションの一時ディレクトリがターン間でクリアされ、退避先のsymlinkファイル自体は失われたが、シンボリックリンク自体は`ln -s`で再作成するだけで実害なし）

---

## v0.3.2 で作業中の内容（`0.3.2-dev` ブランチ・未リリース）

v0.3.1リリース完了後、次バージョンから「`<version>-dev`ブランチで開発、リリース時に`main`へマージ」という運用に変更（詳細は「開発ブランチ運用方針（v0.3.2から採用）」セクション参照）。`platform.txt`のバージョンを`0.3.2`に、ローカル開発用symlinkも`0.3.2-dev`に更新して開発サイクル開始。

### `r01lib_I3C`サンプルのSOSパニック修正をコミット、N947対応も追加
v0.3.1セッション末で修正済みだった（未コミットのまま残っていた）`examples/Arduino_incompatible_API/r01lib_I3C/r01lib_I3C.ino`のSOSパニック修正を`0.3.2-dev`にコミット。続けてユーザーから「A153とN947ではピン指定を変えないといけない」との指摘を受け、N947向けの生のr01lib I3Cピン値（`I3C_SDA`/`I3C_SCL` → `MB_RX`/`MB_TX` → `P1_16`/`P1_17`、A153の`P0_16`/`P0_17`と同じ導出パターン）を調べ、`#if defined(...)`でボードごとに分岐するよう拡張。両ボードでコンパイル確認済み

### `FRDM_MCXA153`/`FRDM_MCXN947`ボード識別マクロを新設
ユーザーから「ターゲットの種別を検出するマクロに`CPU_MCXN947VDF`と`CPU_MCXA153VLH`を使うようになってる。これを`FRDM_MCXN947`と`FRDM_MCXA153`でも使えるようにして、I3Cのサンプルにも反映させる」と依頼。`boards.txt`の`build.board_defines`に`-DFRDM_MCXA153`/`-DFRDM_MCXN947`を追加（既存の`ARDUINO_FRDM_MCXA153`/`ARDUINO_FRDM_MCXN947`——`platform.txt`の`-DARDUINO_{build.board}`由来——とは別に、`ARDUINO_`プレフィックスなしのボード名マクロとして新設）。`r01lib_I3C`サンプルの`CPU_MCXxxx`分岐を`FRDM_MCXxxx`に置き換え。`boards.txt`は共有ファイルのため全examplesの回帰コンパイル（両ボード、計112ケース）を実施——失敗13件は全て既知の想定内失敗（外部ライブラリ`P3T1755.h`未インストール、または`_A153`/`_N947`専用サンプルを別ボードでコンパイルした際の想定内エラー）で新規リグレッションなしと確認

### `analogWriteFrequency(pin, hz)`を追加（実機検証済み）
残作業候補として提示していた「`analogWrite`のPWM周期を可変にする」に対応。

- **設計方針の検討**: 公式Arduino APIには存在しない拡張機能（AVR系ボードのタイマー制約により、公式は周波数設定APIを標準化していない）と説明した上で、TeensyのAPI（`analogWriteFrequency(pin, frequency)`、ピン単位）とRaspberry Pi Pico/arduino-picoのAPI（`analogWriteFreq(freq)`、グローバル）のどちらに寄せるか相談。Teensy方式を推奨——このプロジェクトの`analogWrite(pin, value)`と一貫性がある、かつFlexPWMは全ピン共有ではなくサブモジュール単位（`PWM0`/`PWM1`, `PWM2`/`PWM3`, `PWM4`/`PWM5`が各ペアで周期共有）という中間的な構造のため、むしろTeensy方式の方が実態に近いと判断。ペア共有の制約はドキュメントに明記する方針で合意
- **実現可能な周波数範囲の検討**: 既存の`PwmOut::apply()`（プリスケーラ0-7自動選択＋16bitカウンタ）がそのまま使える設計だったため新規ロジックは不要と判明。下限はプリスケーラ÷128・カウンタ最大65535の組み合わせで決まるハード上の下限（A153で約11.4Hz、N947で約17.9Hz）、上限は明確なハード上限はなくduty分解能とのトレードオフ（8bit相当の分解能なら A153で約375kHz、N947で約586kHz程度が目安）
- **実装**: `arduino_analog.h`/`.cpp`（両ボード）に`analogWriteFrequency(pin_num, frequency)`を追加。`analogWrite()`と同じ遅延生成パターン（`pwm_out_pins[]`に無ければ`new PwmOut`）で、既存の`PwmOut::period_us()`を呼ぶだけ。duty比ではなく絶対パルス幅が周期変更をまたいで保持される既存の`PwmOut::period()`の仕様をそのまま踏襲するため、「`analogWriteFrequency()`を先に呼んでから`analogWrite()`でdutyを設定する」が正しい呼び出し順であることをコメント・ドキュメントに明記
- 両ボードのプリビルド`.a`を再ビルド・strip・再配置。確認用サンプル`test_analogWriteFrequency`（`PWM0`を1kHz/50Hz/20Hz/5kHzで巡回、都度Serialへ周期を出力）を新規作成、両ボードでコンパイル確認、PWM関連サンプルの回帰コンパイルも問題なし
- **実機検証完了**: ユーザーがロジックアナライザで確認し、**A153・N947の両方で指定通りの周波数となることを確認**したと報告

### ドキュメント運用方針の訂正（同セッション内）
上記`analogWriteFrequency()`関連のドキュメント更新（`PIN_MAPPING_A153.md`/`PIN_MAPPING_N947.md`/`API_COMPATIBILITY.md`/`CHANGELOG.md`）を、当初の方針どおり`main`に直接コミット・pushしたが、ユーザーから訂正: 「今後は作業中のブランチでやる。そうでないとリリース版との整合が取れないから」。`main`にコミット済みだった該当ドキュメント更新は`git revert`で取り消し（`9c0f9ad`）、同じ内容を`0.3.2-dev`へ`git cherry-pick`で移設（`7e20c89`）。詳細・訂正後の方針は「開発ブランチ運用方針（v0.3.2から採用）」セクション参照

### v0.3.2リリース完了
- `0.3.2-dev`（`b504ae4`）→`main`へ通常マージ（`main`が分岐点の祖先ではなくなっていたため`--ff-only`不可、`git merge`でマージコミット`56c83f9`を作成。ドキュメントのrevert/cherry-pick分は内容的に打ち消し合っていたため無衝突）
- `CHANGELOG.md`の`[Unreleased]`を`[0.3.2] - 2026-08-20`に確定、`package_nxp_mcx_index.json`に新規0.3.2エントリを追加してコミット（`609e984`、「リリース作業」コミット）
- リリースzip作成: `git archive --format=zip --prefix=mcx/ HEAD:hardware/nxp/mcx`＋A153の`.a`（gitignore対象）を正しい相対パスへ手動追加。SHA-256 `b9b63d87a199bcf47b116fde60aebfbd4956ffaaf15e09c43a8ddedad23feaad`、1521162 bytes。ダウンロード後の再計算でも一致確認済み
- `gh release create 0.3.2`でGitHub Release作成
- **ステージングブランチ方式を継続適用**: `staging-0.3.2`ブランチで検証済みchecksumを一時push→macOS/Windows/Linuxの3プラットフォームすべてでBoards Manager経由インストール〜動作確認完了とユーザー報告→`main`に対し`update_package_index.yml`を手動実行してchecksum確定（`bb34ab0`、ステージングブランチの値と完全一致）
- ステージングブランチ・`0.3.2-dev`ブランチともマージ済み・役目終了のためリモート・ローカルとも削除

---

## v0.4.0 で作業中の内容（`0.4.0-dev` ブランチ・未リリース）

### ソース配布方式への移行（着手中）
ユーザーから「Arduino IDEのGo to Definitionを使えるようにしたい」という要望を受け、現在のプリビルド`.a`配布方式（`arduino_layer`/`r01lib`の実装ソースがエンドユーザーに一切配布されない）が原因と特定。対処法として「`arduino_layer`だけソース化・NXP SDKドライバはプリビルド維持」という部分案と、「全部ソース化し標準的なArduinoのcoreビルドキャッシュ機構に任せる」という全部案を比較検討。

- Arduinoのビルドシステムは`cores/`配下のソースをFQBN（ボード＋オプション）単位でキャッシュする（renesas_uno等、ソース配布している他コアと同じ挙動）ため、「初回ビルドだけ時間がかかり以降は速い」「A153↔N947を行き来してもそれぞれのキャッシュが独立して保持される」ことを確認済み。デバッガ対応（Arduino IDE 2のデバッグ機能）は今回の範囲外——別途`platform.txt`への`debug.*`設定追加が必要（LinkServerのgdbserverモードが土台になりそう）と整理し、後回しにする方針
- ユーザー判断: 「全部ソース化を進める」。`0.4.0-dev`ブランチを`main`から作成、`platform.txt`のバージョンを`0.4.0`に更新

### r01libソースの重複・ドリフト監査と統合（進行中）
`arduino_layer`/`source/r01lib`配下のファイルは、A153用・N947用としてMCUXpressoプロジェクトディレクトリに別々にコピーされ手動同期されてきた（多くはCPUマクロで分岐する単一ソースとして設計されているにも関わらず）。`cores/arduino/`への一本化に先立ち、両ボードの同名ファイルを全diffし、コメント/typoの差分か、実際の機能的ドリフトかを仕分け。

- **ほぼ全ファイルがコメント修正程度のトリビアルな差分**（N947側が後から整理されており、そちらが正しい版）と判明。`AnalogIn.cpp/h`、`PwmOut.cpp/h`、`i3c.cpp/h`、`io.h`、`mcu.cpp/h`、`Ticker.h`、`InterruptIn.h`、`BusInOut.h`、`irq.h`、`r01lib.h`はこのパターン
- **`Serial.cpp/h`**: 両ボードが独立して別々の改良を積んでいたことが判明。A153側は`tx_mux`/`rx_mux`フィールド分割＋全ボード共通の`rx_io.input_buffer(true)`修正、N947側はMikroBus Serial1（LPUART5）対応——を統合。A153ベースにN947のLPUART5対応を追加する形でマージ
- **`i2c.cpp/h`**: 統合作業中に**実際に稼働中のバグを発見**——N947の`i2c.cpp`には、以前A153の`Wire.end()`BusFault修正で追加した`_no_hw`デストラクタガードが入っておらず、N947で`Wire1.end()`を呼ぶと同種のクラッシュが起きる状態だったと判明。N947のMikroBus/Wire2対応をA153ベース（`_no_hw`修正込み）に統合する形で解消
- **`r01lib_spi.cpp/h`**: 単なる差分ではなく、CS制御の設計そのものが両ボードで異なっていた——A153は「CSピンのmuxを一切触らない」、N947は「`cs_manual_control()`で明示的にGPIO/PCS切り替え」という別アプローチ。ユーザーに相談し、**N947方式（`cs_manual_control()`）に統一**する方針で合意。A153の独自MikroBus SPI1（LPSPI0）対応もこの統合後の構造に追加
- 統合後、両ボードの`.a`を再ビルド・strip・配置。全114サンプルの回帰スイープで新規リグレッションなし（既知の13件のみ）を確認

### ピンリナンバリングとr01libの生ピン値の食い違いを解消
ユーザーから「r01libとArduino.hで違っているピン番号を統一できないか」という提案。調査の結果、`arduino_i2c.cpp`自体は`arduino_io.h`をincludeしないため`Wire`/`Wire1`の内部動作自体は元々安全で、問題は**スケッチ側**が`<Arduino.h>`経由でリナンバリングされた名前を使って直接r01libクラスを構築する場合（`r01lib_I3C.ino`のケース）に限られると特定。

- 完全統一（r01lib自身の生ピンエンコーディングをArduinoの連番に合わせる）は、全ペリフェラルクラスの書き換えを要し、かつ`Arduino_incompatible_API`が売りにする物理ピン透明性（`P3_13`等）を損なうため見送り。ユーザーが提案した「r01libのio.cpp/hの配列順を入れ替える」も同様の理由で根本解決にならないと判断
- 代わりに**「除外リスト方式」**を採用: `I3C_SDA`/`I3C_SCL`/`I2C_SDA`/`I2C_SCL`/`SPI_CS`/`SPI_MOSI`/`SPI_MISO`/`SPI_SCLK`/`ARD_CS`/`ARD_MOSI`/`ARD_MISO`/`ARD_SCK`の12個を`arduino_io.h`のリナンバリング対象から除外（`USBTX`/`USBRX`が元々受けていたのと同じ扱い）。全examplesを検索し、これらが`pinMode`/`digitalWrite`等の裸引数として使われていないことを確認してから実施——安全に「r01lib内部でもArduino層でも常に同じ値」にできた
- 検証として`r01lib_I3C.ino`を、回避策だった生の物理ピン名（`P0_16`等）指定から、素直な`I3C_SDA`/`I3C_SCL`直書きに戻し、両ボードでコンパイル成功・全114サンプルの回帰スイープで新規リグレッションなしを確認
- **実機バグ再発見の顛末**: この一連の統合作業中、一時的に`hardware/nxp/mcx/cores/arduino/r01lib/`にマージ中間ファイルを置いていたところ、`platform.txt`を一切変更していないにも関わらずArduinoのデフォルトcoreビルド機構がこのディレクトリを自動検出してコンパイルしてしまい、`variants/*/include/`の未更新ヘッダとの不整合で大量のビルド失敗（N947側64件）を引き起こす事故が発生。原因究明後、作業用ファイルを`_migration_staging/`（`hardware/nxp/mcx/`の外）に退避して解消——今後cores/への本格移行を進める際は、この「置いた瞬間からビルドに巻き込まれる」という挙動を踏まえて進める必要がある

### 実機検証: `Wire1.end()`修正（N947）
`test_Wire1_onboard_sensor_raw.ino`に`Wire1.end(); delay(100); Wire1.begin();`を一時的に追加してN947実機で確認依頼。**ユーザーが「問題ないことを確認」と報告**——`i2c.cpp`統合で見つけた実バグ（N947の`Wire1.end()`が`_no_hw`修正漏れでクラッシュしうる状態だった件）が正しく解消されたことを実機で確認できた

### 実機検証: SPI（A153）
`test_SPI_bitorder_end_transfer16`をA153実機で確認依頼——`r01lib_spi.cpp/h`統合でCS制御方式を「一切触らない」から`cs_manual_control()`ベースに変更した箇所。**ユーザーが「OK」と報告**、問題なし

### 実機検証: 一度壊れて直った「除外リスト方式」の完成
`r01lib_I3C.ino`実機検証（項目3）で、最初の除外リスト実装（`I3C_SDA`等をリナンバリングテーブルの自分のスロットから外すだけ）に不備が見つかった——A153ではOKだったがN947ではSOSパニックが再発。

- **原因**: `I3C_SDA`はN947では`#define I3C_SDA MB_RX`という**別名（トークン置換）**であって独立した値ではない。自分のスロットだけをリナンバリング対象から外しても、参照先の`MB_RX`自体は依然リナンバリングされるため、`I3C_SDA`は`MB_RX`の新しい（リナンバリング後の）値を暗黙に引き継いでしまう。A153では`I3C_SDA`が生の物理ピンマクロ`P0_16`を直接指すため問題が表面化しなかっただけ（たまたま安全だった）
- **修正**: `arduino_io.h`の他の`#undef`が走る**前**に`constexpr`で現在の値（＝生の値）を退避し、他の名前が全部リナンバリングされた**後**で、退避した生の値に固定的に再定義する方式に変更。これで別名チェーンを断ち切った
- **副次的な誤り発覚**: 同じ最初の実装で`SPI_CS`/`SPI_MOSI`/`SPI_MISO`/`SPI_SCLK`/`ARD_CS`/`ARD_MOSI`/`ARD_MISO`/`ARD_SCK`も除外リストに入れてしまっていたが、これらは`MOSI`/`MISO`/`SCK`裸マクロ（Issue #1、SDライブラリ互換性）の土台であり、スケッチから`pinMode`/`digitalWrite`の通常の引数として使われる必要があるため、リナンバリング対象から外してはいけないものだった。両方とも修正しリナンバリングテーブルに復元
- **もう1件のケアレスミス**: 修正時に書いたコメント文字列`D0-D19/MB_*/SPI_*/ARD_*`自体に`*/`という部分文字列が含まれており、ブロックコメントを予定より早く閉じてしまうバグ（`test_GPIO_toggle_speed_SDK_API`の時と同じパターン）も併発、これも修正
- 修正後、両ボードで`r01lib_I3C.ino`が`I3C_SDA`/`I3C_SCL`直書きでコンパイル成功、全114サンプルの回帰スイープもクリーン

### 実機検証: `r01lib_I3C.ino`のI3C通信そのもの（ピン修正とは別件の発見）
ピン修正確認のため`r01lib_I3C.ino`を両ボードで実機フラッシュしたところ、ピンの問題ではない別の発見があった。

- SOSパニックは解消したが、N947では温度が常に0.00——`P1_16`/`P1_17`直書きでも同じ結果で、ピン定義の問題ではないと確定
- ステータスコード出力を追加して調査した結果、N947では**最初のRSTDAAブロードキャストから一貫して`kStatus_I3C_Nak`(7902)**——アドレスフェーズでNAK、実際にMicroBusピンにも信号が出ていないとユーザーが実機で確認
- ユーザーの指摘で「A153はなぜ動いてる？」と問われ、実際にA153で試したところ**A153は完全に正常動作**（RSTDAA/SETDASA/write/read全てstatus=0、実温度27℃前後）——これによりネイティブI3C SDR経路自体が壊れているわけではなく、N947固有の何かだと判明
- 「I2C_MODEに切り替えてから通信すれば動くのでは」という仮説を試したところ、**A153側が逆に壊れた**（write status=7903 WriteAbort、read status=0だがraw=0xFFFFという実質壊れた値）——実験を戻して確認したところA153は元通り正常動作。この実験自体が誤りだったと確定
- 続けてユーザーが`test_Wire1_onboard_sensor_raw.ino`（`Wire1`経由のI2C_MODE、静的アドレス0x48）をA153で試したところ**endTransmission failed, error=222**——一見新しいバグに見えたが、222は7902(kStatus_I3C_Nak)をuint8_tに切り詰めた値と一致し、**I3Cの仕様通りの正しい挙動**と判明: 直前の`r01lib_I3C.ino`実行でSETDASAにより動的アドレス0x08が割り当てられたため、センサーは静的アドレス0x48では応答しなくなっていた。ユーザーが電源再投入（センサーのリセット）したところ`test_Wire1_onboard_sensor_raw.ino`は正常動作に復帰、この理解が正しいと確認された
- **現状の整理**:
  - A153: `r01lib_I3C.ino`（ネイティブI3C SDR + SETDASA動的アドレス割り当て）は完全に実機検証済み・正常動作
  - N947: `Wire1`（I2C_MODE、静的アドレス）は正常動作するが、`r01lib_I3C.ino`のネイティブI3C SDRでのCCCブロードキャスト（RSTDAA）自体が、最初の1回から一貫してNAKし、物理ピンに信号すら出ない。原因未特定
- **今回のセッションの本題（ピンリナンバリング修正）としては、A153側で完全に実証されたことで検証完了**——N947のネイティブI3C SDR不具合は、今回のピン修正とは無関係の別問題と切り分け済み。ユーザー判断で**既知の課題として保留**し、ソース化作業（`cores/arduino/`一本化）に戻ることに決定（**後日、根本原因を特定して修正・実機確認済み——真因は`Serial`コンストラクタとの静的初期化順序の競合。下記「保留していたN947ネイティブI3C SDR不具合の原因特定」セクション参照**）

### 実機検証: N947のSerial1、両ボードの複合動作
- `test_Serial1_MikroBus_N947`（MB_TX-MB_RXループバック）をN947実機で確認——**正常動作**（送信した文字列を`Serial1.available()`/受信内容とも正しく取得）。`Serial.cpp`統合で新たに無条件適用されるようになった`rx_io.input_buffer(true)`が、N947でも問題なく動作することを確認
- `test_combined_peripherals_A153`/`test_combined_peripherals_N947`を両ボード実機で確認——**両方とも問題なし**

これでr01libソース統合・ピンリナンバリング修正に関する実機確認チェックリスト（5項目）が全て完了

### `cores/arduino/`一本化・`platform.txt`書き換え完了（プリビルド`.a`配布方式の廃止）
実機確認完了を受けてソース化の本題に復帰。事前の統合作業（`Serial.cpp`/`i2c.cpp`/`r01lib_spi.cpp`統合、ピンリナンバリング修正）で両ボードのファイルはほぼ全て一致していたので、残りの「確認済み・コピー待ち」ファイル（`AnalogIn`/`PwmOut`/`i3c`/`io.h`/`mcu`/`Ticker`/`InterruptIn`/`BusInOut`/`irq`/`r01lib.h`）を実際にN947側からA153へコピーし、`arduino_tone.cpp`（CLOCK_SetClockDiv/CLOCK_SetClkDivのシンボル名差異、どちらのコピーも分岐すらしていなかった）・`arduino_analog.h`/`Arduino.h`（ボード名を直書きしたコメント）を`#if defined`ガード付きで統合。`component/*`・`utilities/*`・`drivers/`の7ペア（fsl_common/fsl_common_arm/fsl_gpio/fsl_i3c/fsl_pwm/fsl_spc/fsl_utick）が両ボードで完全に同一内容であることも確認。これで`arduino_layer`/`r01lib`配下の全20ファイルが両ボードでbyte-for-byte同一に。

- **構成**: `cores/arduino/`（両ボード共有、フラット構成——`variants/*/include/`が元々`#include`をサブディレクトリ修飾なしのフラット参照前提で書かれているため、同じ慣習を踏襲）に、統合済みの`arduino_layer`/`r01lib`ソース＋`component`/`utilities`＋共有driver 9ペア（上記7つ＋`fsl_ctimer.h`/`fsl_inputmux.c/h`、後から見落としに気づき追加）を配置。`variants/<board>/src/`（新設）にボード固有ソース（`board/`・`device/`・`startup/`・チップごとに実際に内容が異なるdriver、`fsl_clock`/`fsl_ctimer.c`/`fsl_lpadc`/`fsl_lpi2c`/`fsl_lpspi`/`fsl_lpuart`/`fsl_reset`＋N947固有の`fsl_lpflexcomm`/`fsl_vref`）を配置
- **`cores/arduino/irq.c`の重複削除**: 従来この場所には「`--whole-archive`でcore.aに強制リンクさせ、startup fileの弱いシンボルを確実に上書きするため」という理由で作られた**独自の重複ファイル**が置かれていた（本物は`source/r01lib/irq.c`としてプリビルド`.a`側にあった）。今回の移行で本物の`irq.c`自体が`cores/arduino/`（＝常に`--whole-archive`の対象）に入るため、この重複ワークアラウンドは不要になり削除
- **`platform.txt`の変更は最小限で済んだ**: Arduinoの標準ビルド機構は`cores/arduino/`配下を最初から自動検出・コンパイルしてcore.aへアーカイブする仕組み（`recipe.ar.pattern`）が既に有効になっていた（従来は`arduino_main.cpp`等ごく少数のファイルしか対象がなかっただけ）ため、ファイルをそこに置くだけで自動的にビルド対象になった。実際に変更したのは`recipe.c.combine.pattern`から`-L{build.variant.path}/lib`と`-l{build.variant_lib}`（プリビルド`.a`のリンク）を削除しただけ。`-Wl,--whole-archive "{archive_file_path}" -Wl,--no-whole-archive`（core.a全体を強制リンク）はそのまま維持——弱いシンボルの上書きが引き続き機能する
- **`boards.txt`**: 両ボードの`build.variant_lib=...`プロパティを削除（もう参照されない）
- **`variants/*/lib/`ディレクトリごと削除**: N947の`.a`は`git rm`、A153の`.a`（gitignore対象）はディスクから削除、`.gitignore`の該当行も削除
- **移行中に発見した実機コンパイルエラー**: `cores/arduino/`へのフラット化作業中、統合済みのつもりだった`arduino_i2c.cpp/h`・`arduino_serial.cpp/h`（Arduino層の`Wire`/`Serial`グローバル宣言）が、実は一度も統合されていなかったことが判明——以前統合したのは同名だが別物の`r01lib`側`i2c.cpp`/`Serial.cpp`だけだった。回帰スイープで`test_Wire2_MikroBus_N947`がN947自身でも失敗するという形で発覚（`Wire2`が存在しないというエラー——A153のコピーがそのまま両ボードに使われていたため）。`Wire2`宣言・定義とN947のRSTDAA priming処理を`#ifdef CPU_MCXN947VDF`で正しく統合、`Serial1`のD0/D1 vs MikroBusルーティングの差異も同様に統合して解消
- **検証**: `hello_world`が両ボードとも一発でコンパイル成功（A153: 43636 bytes、プリビルド`.a`時代の45816 bytesより小さい——プリビルド`.a`のアーカイブメンバ単位のリンクよりも、フルソースの関数単位リンク(`-ffunction-sections`+`--gc-sections`)の方が不要コードをより細かく削れるため）。全114サンプルの回帰スイープも両ボードでクリーン（既知の13件のみ）
- **`MCUXpresso_project/`ディレクトリの扱い**: ユーザーに確認したところ「必要ないなら消す」と回答。`git rm -r`でリポジトリから削除（`_r01lib_frdm_mcxa153`/`_r01lib_frdm_mcxn947`の他、未着手ボード用の`_r01lib_frdm_mcxa156`/`_r01lib_frdm_mcxn236`、各種テスト/トライアルプロジェクトも含め約632MB分）。さらにgit未追跡だったMCUXpresso IDEのワークスペースメタデータ（`.metadata/`等）もディスクから削除。README.mdの「Architecture」節（プリビルドライブラリ前提の説明、Go to Definitionが効かないという注記——今回のソース化で解消済みのため）と「Building the Prebuilt Library」節（丸ごと削除）を、新しいソース配布構成に合わせて更新
- まだ未実施: 実機での書き込み・動作確認（今回はコンパイルレベルの検証のみ）、Arduino IDEでの実際のGo to Definition動作確認

### 実機検証: A153でLPSPI0クロック未供給の実バグを発見・修正、N947は問題なし
上記のコンパイルレベル検証（114サンプル×2ボード）を経て、ユーザーが実際に`test_combined_peripherals_A153`/`_N947`を実機フラッシュ。**`hello_world`は両ボードとも正常動作**を確認した一方、`test_combined_peripherals_A153`は`setup()`終了時のバナー行を1行出力した直後に停止（`loop()`内のどこかでハング）、`test_combined_peripherals_N947`はSOSパニックという、コンパイル検証だけでは検出できない実行時のみのリグレッションが発覚——ソースコード配布方式への移行という大規模なビルドシステム変更が、実機での動作を保証しないことを示す教訓となった。

- **切り分け**: `loop()`内の各ステップ直後に`Serial.println()`+`Serial.flush()`のチェックポイントを挿入して再フラッシュ・再確認する方式で二分探索。当初「I3C(`sensor.temp()`)が怪しい」という仮説を立てコメントアウトを依頼したが、ユーザーが「1行だけで止まる」と報告し否定——的外れな仮説だったと判明。改めて全ステップにチェックポイントを入れ直したところ、**`cp4`（`analogWrite`後）は出力されるが`cp5`（`SPI1.transfer16()`後）が出ない**ことが判明——`SPI1`（MikroBusのSPI、A153では`LPSPI0`）のブロッキング転送内で無限待ちしていると特定
- **根本原因**: `cores/arduino/mcu.cpp`の`init_mcu()`内、実際にA153でビルドされる`#elif CPU_MCXA153VLH`分岐に、`LPSPI0`（MikroBus SPI1用）のクロックアタッチ（`CLOCK_SetClockDiv(kCLOCK_DivLPSPI0,1u); CLOCK_AttachClk(kFRO12M_to_LPSPI0);`）が存在しなかった——このコードはA153のMikroBus SPI1対応作業時に実機バグとして発見・追加されたはずのものだが（このドキュメントの「A153のMikroBus対応: `SPI1`とGPIO」セクション参照）、r01libソース統合作業中に、なぜかA153の実ビルドには使われない`#elif CPU_MCXA156VLL`分岐（未リリースの別チップ向け）の方にだけこのクロック設定が残り、A153自身の分岐からは消えてしまっていた。クロック未供給のペリフェラルに対して`LPSPI_MasterTransferBlocking()`（SDK関数、内部でTX/RXステータスフラグをポーリング）を呼ぶと、そのフラグが永久に立たないため無限ループ＝ハングする、という典型的な症状と完全に一致
- **修正**: `CPU_MCXA153VLH`分岐に`LPSPI0`のクロックアタッチを追加し直した（[mcu.cpp](../hardware/nxp/mcx/cores/arduino/r01lib/mcu.cpp)）。ソース配布方式になったため、`.a`の再ビルド・再配置は不要——ソースを直すだけで次回ビルドに反映される
- ユーザーが再フラッシュし、**A153で正常動作を確認**（`test_combined_peripherals_A153`が全ステップ完走）。チェックポイント計装は削除しスケッチを元の内容に復元
- N947についても同様にチェックポイント計装を入れて確認を依頼したところ、ユーザーから「A153のスケッチを動かしていた」という誤操作の訂正があり、**改めてN947でも問題なく動作することを確認**——N947側には実機バグは無かった（チェックポイント計装も削除・復元済み）

### Go to Definitionの実機（IDE）検証: ローカル開発環境固有の症状と判明、原因究明・解消
実機検証完了を受けてもう一つの検証項目に着手。ユーザーがArduino IDE再起動後・実際にVerifyも実行した上で`Serial.println`/`analogWrite`にGo to Definitionを試したが、**"No definition found"** のまま——ソース化そのものは成功しているはずなのに、当初の目的（Go to Definitionを効かせる）が達成できていない状態だった。

- **調査**: `ps aux`でArduino IDEが実際に起動しているclangdプロセスの引数を確認したところ、`-query-driver=/Users/tedd/Library/Arduino15/packages/**` というフラグが付いていた——clangdはクロスコンパイラ（`arm-none-eabi-c++`）の実体を問い合わせてターゲット情報（system include path等）を取得する際、このglobに一致するパスのドライバしか信頼しない仕組み。Arduino IDEのバックグラウンドclangdバイナリを直接`--check`モードで実行し、実際に使われている`compile_commands.json`（`/var/folders/.../arduino-language-server*/build/compile_commands.json`）を読ませたところ、`the clang compiler does not support '-mcpu=cortex-m33'` → `CreateTargetInfo() return null` → プリアンブル（AST）構築が完全に失敗、という状態を直接再現
- **原因特定**: `compile_commands.json`内のコンパイラパスが `/Users/tedd/.xpacktools/xpack-arm-none-eabi-gcc-14.2.1-1.1/...` という**シンボリックリンクの解決後の実体パス**になっており、これは`-query-driver`のglob（`.../Library/Arduino15/packages/**`）に一致しないため「信頼できないドライバ」としてクロスターゲット情報の取得が拒否され、clangdはmacOSネイティブ（arm64-apple-macosx）としてこのファイルをパースしようとして`-mcpu=cortex-m33`を理解できず失敗していた。このシンボリックリンクは、このプロジェクトのローカル開発環境で「ツールチェーンを二重に持たずに済ませる」ために`~/Library/Arduino15/packages/nxp/tools/arm-none-eabi-gcc/14.2.1-1.1`から`~/.xpacktools/xpack-arm-none-eabi-gcc-14.2.1-1.1`へ張っていたもの（本プロジェクトのCLAUDE.mdの「ローカル開発環境」セクションに記載の運用）
- **ビルド用と言語サーバ用で挙動が異なっていた理由**: 実際に「検証(Verify)」を実行した際に生成される`compile_commands.json`（`.../fullbuild/`）はシンボリックリンクのパスをそのまま保持しておりglobに一致していたため、ビルド自体は問題なく成功していた。一方、Go to Definition等の対話的機能が参照する常駐clangdプロセス用の`compile_commands.json`（`.../build/`）は同じツールチェーンパスをシンボリックリンクの実体まで解決した状態で書き込まれており、この2つの生成経路の違いが「ビルドは通るのにGo to Definitionだけ動かない」という一見矛盾した症状を生んでいた
- **重要な判断**: これは`mcx-arduino-core`パッケージ自体のバグではなく、**このユーザーのローカル開発環境固有のシンボリックリンク運用に起因する症状**と判断——実際にBoards Manager経由でインストールするエンドユーザーの環境ではツールチェーンはシンボリックリンクではなく実ファイルとして配置されるため、この問題自体が発生しない
- **検証**: ユーザーの了承を得て、ローカルの`~/Library/Arduino15/packages/nxp/tools/arm-none-eabi-gcc/14.2.1-1.1`シンボリックリンクを`~/.xpacktools/xpack-arm-none-eabi-gcc-14.2.1-1.1`の実体コピー（`cp -R`、約1GB）に置き換え。Arduino IDEのバックグラウンドプロセスを再起動させて`compile_commands.json`を再生成させたところ、`build`用・`fullbuild`用の両方が同一の（実ファイルの）パスを指すようになり、clangdの`--check`モードでプリアンブル構築が成功することを確認。その後ユーザー自身がArduino IDEで実際にGo to Definitionを試し、**「動作に問題ないことが確認できた」**と報告——ソース化によるGo to Definition対応が設計通り機能することが実証された
- これでv0.4.0のソース化移行に関する実機検証（両ボードのコンパイル・実行・Go to Definition）がすべて完了

### Arduino IDE内蔵デバッガ対応（`gdb-bridge`、実機検証済み）
ユーザーから「Arduino IDE内でデバッガを使えるようにしたい」と依頼。

- **調査で判明した構造的な壁**: Arduino IDE 2 / `arduino-cli`のデバッグ機能は`debug.server`プロパティが`openocd`の場合しかサポートしていない（`arduino-cli`本体のソース——`commands/service_debug_config.go`・`commands/service_debug.go`——を直接確認、`switch server { case "openocd": ... default: return error }`とハードコードされており、他のgdbserver名を直接指定する余地がない）。一方、本家OpenOCD（0.12.0、GitHub上のmasterブランチも確認）にはNXP MCXシリーズ（MCXA153/MCXN947）のtarget定義（フラッシュ書き込みアルゴリズム込み）が一切存在しない——新しいチップファミリのため誰もupstreamしていない状態
- **突破口**: `debug.server`の値そのものは`"openocd"`固定だが、実際に呼び出す実行ファイルのパス（`debug.server.openocd.path`）は`boards.txt`/`platform.txt`側で完全に自由に指定できる。つまり「`openocd`を名乗るが中身はLinkServer自身のgdbserverを起動してgdbとの通信を中継するだけの小さな橋渡しプログラム」を用意すれば、`arduino-cli`は本物のOpenOCDだと思って呼び出すが、実際のデバッグはLinkServer（このチップに対して確実にサポートが効いている本物のツール、README.mdでも必須要件として案内済み）が担当する
- **`arduino-cli`が実際にどう起動するかを実機のgdbで検証**: `getDebugCommandLine()`のソースを読み、`target extended-remote | "<ServerPath>" -c "gdb_port pipe" -c "telnet_port 0"`という1本のgdb `-ex`コマンド文字列を組み立てていることを確認。実際に`arm-none-eabi-gdb`でこの文字列を試験的なプローブスクリプト相手に実行し、gdbが本当にシェル経由でこの文字列を正しくクォート解釈し、`["-c", "gdb_port pipe", "-c", "telnet_port 0"]`という素直なargvでサブプロセスを起動することを確認してから実装に着手（推測で進めず、まず機構を実証）
- **`gdb-bridge`の実装**（`hardware/nxp/mcx/tools/gdb-bridge/`）: Go製の小さなプログラム（`src/main.go`）。`LinkServer gdbserver <DEVICE> --gdb-port <port> --semihost-port -1`をバックグラウンドで起動（このコアのI/OはSerial経由でありセミホスティングは使わないため無効化）、そのTCPポートへの接続を確立できるまでリトライで待機し、確立後は自分自身の標準入出力（gdbがパイプしている側）とそのTCP接続の間で双方向にバイトを中継するだけ。LinkServer自身の標準出力・標準エラーは自分の標準エラーへ逃がす（gdbは標準出力の全バイトをGDB Remote Serial Protocolの一部として解釈するため、混ぜると通信が壊れる）。LinkServer実行ファイルの探索ロジックは`tools/upload.sh`/`upload.bat`と同じ規則（macOS: `/Applications/LinkServer*`最新版、Linux: `/usr/local/LinkServer/`優先→`/usr/local/LinkServer_*`最新版→PATH、Windows: `C:\NXP\LinkServer*`最新版）を独自に複製し常に同じインストールを見つけるようにした（バージョン比較は`sort -V`相当を自前実装、単純な文字列比較だと桁数の違うバージョン番号を誤って比較してしまうため）
- **ビルド・配布**: ローカルにGoツールチェーンが無かったため`brew install go`で導入。`GOOS`/`GOARCH`のクロスコンパイルで、このプロジェクトが既に配布しているツールチェーンと同じ5構成（darwin-arm64/amd64, linux-amd64/arm64, windows-amd64）向けに静的バイナリをビルド（`-ldflags="-s -w" -trimpath`、各2.6〜2.9MB）。ボードごとに接続先デバイス文字列（`MCXA153:FRDM-MCXA153` / `MCXN947:FRDM-MCXN947`、`boards.txt`の`build.linkserver_target`と同じ値）が異なるため、共有の`gdb-bridge-<os>-<arch>`バイナリをOSごとに選んで起動し、ボード別のデバイス文字列を第1引数として渡すだけの薄いランチャースクリプト（`launch-a153.sh`/`.bat`、`launch-n947.sh`/`.bat`）を新設。`boards.txt`にボードごとの`debug.server.openocd.path`（base=Unix向け`.sh`、`.windows`サフィックス=`.bat`）としてこのランチャーを指定、`platform.txt`に共通の`debug.executable`/`debug.toolchain=gcc`/`debug.toolchain.path`/`debug.toolchain.prefix=arm-none-eabi-`/`debug.server=openocd`を追加
- **実機での初回end-to-endテスト**: `arduino-cli debug --info`でプロパティ解決が意図通りであることを確認後、実機接続中のFRDM-MCXN947に対し`arduino-cli debug`をgdbコマンドスクリプトのstdinパイプ経由で実行。1回目は`monitor reset halt`が`Failed to reset to initial execution state - Ec(06). No image address available for soft reset.`で失敗し`continue`がブレークポイントに到達せずハング——LinkServerのgdbserverは素のアタッチ状態だと「どのイメージにリセットすべきか」を知らないため。gdbの`load`コマンド（ELFをターゲットへ転送＝GDB標準のフラッシュ書き込み手順）を先に実行する構成に変更したところ、`load`がLinkServerのフラッシュドライバ経由で正しく書き込み（46608 bytes, 60KB/sec）・PCがリセットベクタ（`0x318 <ResetISR>`）に正しく着地・`break loop`→`continue`で実際に`loop()`のブレークポイントにヒット・`pc`が期待通り`0x38bc <loop()>`を指すことを確認——ソースレベルデバッグ（`.ino`のファイル名・行番号解決込み）が実機で完全に機能することを実証。この結果から、Arduino IDE 2側の「デバッグ開始」操作は通常（他のCortex-M系ボード同様）内部で`load`相当の操作を自動的に行うはずと判断
- **Arduino IDE 2の「デバッグ」ボタンから実際に試したところ2段階のエラーが判明・解消**（`arduino-cli debug`のCLI直接実行とは別の、IDE組み込みのcortex-debug拡張機能——Arduino IDE 2にバンドルされている実体を`/Applications/Arduino IDE.app/.../plugins/cortex-debug/`で直接確認、`Marus/cortex-debug`のフォーク、実際にインストールされているバージョンで検証——を経由する、全く別の起動経路だったため）:
  1. **「At least one OpenOCD Configuration File must be specified.」**: IDEの起動前チェック（`arduino-cli`側ではなくIDEのフロントエンド側の検証）で、`debug.server.openocd.script`（またはscripts）が最低1つ設定されていないと弾かれる。`gdb-bridge`は引数を全く読まないため中身は無意味だが、プレースホルダーファイル`dummy-openocd.cfg`を新設し`platform.txt`の`debug.server.openocd.scripts_dir`/`.script`に設定して解消
  2. **「Failed to launch OpenOCD GDB Server: Timeout.」**: 実際にIDE組み込みのcortex-debug（バンドルされた`dist/debugadapter.js`を直接grep調査）のソースを読んで判明——`arduino-cli debug`のCLIコマンドが使うgdbのパイプ起動（`target extended-remote | "<path>" ...`）とは全く別の起動方式で、IDEは`serverArguments()`で本物のOpenOCD形式の引数（`-c "gdb_port <IDE が選んだポート番号>" -c "tcl_port ..." -c "telnet_port ..." -s <dir> -f <script>...`）を構築して`<ServerPath>`をサーバーとして直接起動し、その標準出力が`initMatch()`の正規表現`/Info\s:[^\n]*Listening on port \d+ for gdb connection/i`（実際の値も直接grepで確認）にマッチするまで待ってから、別途gdbをそのポートへTCP接続する、という設計だった。当初の実装（gdbのパイプ経由の中継のみ）はこの起動方式に非対応だったため、`gdb-bridge`を書き直し: 引数から`-c "gdb_port N"`を検出したら「サーバーモード」に切り替え、指定されたポート番号で自分自身がリッスンし、`Info : Listening on port N for gdb connections`という一致する行を出力してから、以降に来る接続をLinkServerの実際のgdbserverへ中継する
  - **書き直し中に発見した実機バグ**: サーバーモード実装の初期案では、LinkServerのgdbserverの起動確認を「一度TCP接続してすぐ切断する」プローブ方式で行っていたが、これを実機で試したところ**LinkServerのgdbserverは最初のTCPクライアントが切断した時点で（プローブによる切断であっても）デバッグセッション全体を終了してしまう**ことが判明（実機ログで`Wc: GDB stub ... terminating - GDB protocol problem: Pipe has been closed by GDB.` / `Gdbserver on port ... has closed`を確認）——その後IDE役の本物のgdbが接続しようとした時にはLinkServerは既に終了しており失敗する、という形で発覚。起動確認の方式をTCPプローブから「LinkServer自身の標準出力を監視し`GDB server listening on port`という行を検出する」方式に変更して解消（`cmd.StdoutPipe()`＋`bufio.Scanner`で行ごとに監視、検出後もログ行は継続して自分の標準エラーへ転送）
  - 修正後、`arm-none-eabi-gdb`から`target extended-remote localhost:<port>`でTCP接続する実機テスト（cortex-debugが実際に行うのと同じ接続方式）を実施——`load`（フラッシュ書き込み）→リセットベクタ着地→`break loop`→`continue`→実際にブレークポイントヒットまで完全動作を確認
  - 両起動経路（`arduino-cli debug`のパイプ方式、Arduino IDE 2 / cortex-debugのTCPサーバー方式）とも同一の`gdb-bridge`バイナリが自動判別（`-c "gdb_port N"`の有無で分岐）して両対応することを実機で確認済み
- **実機確認完了**: 上記2件のエラー解消後、ユーザーがArduino IDE 2の「デバッグ」ボタンから実際にフルセッション（ビルド→書き込み→ブレークポイント→ステップ実行等、UIを通した一連の操作）を試し、**A153・N947両方で動作することを確認**。これでArduino IDE内蔵デバッガ対応は完了
- **重要: この実機確認は全てmacOS上でのみ実施**。`gdb-bridge`はWindows/Linux向けにもクロスコンパイル済み（5構成: darwin-arm64/amd64, linux-amd64/arm64, windows-amd64）で、LinkServer探索ロジックも`upload.sh`/`upload.bat`と同じ検証済みパターンを踏襲しているが、`gdb-bridge`固有の挙動（標準出力監視によるLinkServer起動同期、TCPサーバーモード/パイプモードの自動判別）自体はWindows/Linuxで一度も実機テストしていない。**0.4.0のステージング検証（`staging-0.4.0`）では、従来の「インストール→ビルド→アップロード」確認に加えて、Windows/Linuxでもデバッガ（IDEの「デバッグ」ボタン→ブレークポイント→ステップ実行）を必ず試すこと**——デバッガはこのバージョンで新規追加した機能のため、過去のステージング検証チェックリストにはこの項目が無かった

### Doxygenドキュメント整備（r01lib・Arduino互換APIレイヤー、23ファイル）
ユーザーから「mcx-arduino-coreで作成したコードにDoxygenドキュメントは入ってる？」と質問。r01lib由来のクラス（`I2C`/`I3C`等）には部分的にDoxygenが入っているが、新しく書いたArduino互換APIレイヤー（`arduino_*.h`等）にはほぼ無いと調査結果を報告したところ、「r01libと新しく書いたArduino互換API部分にDoxygenコメントをつける．r01libで元からあるものは，内容を確認し，必要なら追加・修正する」と依頼された。

- r01lib側（`i2c.h`/`i3c.h`/`io.h`/`AnalogIn.h`/`PwmOut.h`/`BusInOut.h`/`InterruptIn.h`/`Ticker.h`/`r01lib_spi.h`/`Serial.h`/`obj.h`/`mcu.h`/`irq.h`/`r01lib.h`）は既存コメントを`.cpp`の実装と突き合わせて逐一検証し、複数の実際の誤りを発見・修正した——`@param`名が実引数名と不一致（`I2C::write`/`read`）、読み取り用バッファの説明が「書き込むデータ」になっていた（`I2C::reg_read`/`read`、`I3C::ccc_get`）、`I2C::scan`の`result`引数や`I3C::ccc_broadcast`の`first_time`等の未記載、`I3C::set_IBI_callback`のドキュメントが`check_IBI()`の説明をコピペしたままだった（voidを返す関数なのに`@return`が書いてある）、`I3C::reg_write`/`reg_read`の`stop`引数が実装上無視されるという未記載の癖、など。`AnalogIn.h`/`PwmOut.h`はA153側だけ既存ドキュメントがありN947側の分岐が無かったので追加
- Arduino互換APIレイヤー（`arduino_io`/`arduino_serial`/`arduino_i2c`/`arduino_spi`/`arduino_analog`/`arduino_string`/`arduino_tone`、`Print`/`Stream`/`Printable`、`Arduino.h`）はほぼゼロから追加。既存のWHY中心のプレーンコメント（経緯説明）は活かしたまま、Doxygenタグを併記する形で追加
- **`dummy.cpp`のヘッダーコメントが「実コードはプリビルドライブラリ側」という、v0.4.0のソース化移行で嘘になっていた記述だったため修正**
- **自分自身の`*/`コメント早期終了バグを発見・即修正**: `io.h`冒頭に新設した説明コメント内で「ARD_D*/ARD_A*」という表記が`*/`として誤ってブロックコメントを終了させてしまい、実機ビルドで`P3_6`/`P2_6`が未宣言というエラーが発生。このプロジェクトの過去のセッションで同じパターンのバグが複数回発生していたのと全く同じ種類のミスを今回も踏んでしまった形——ビルド確認で即座に検出・修正。以後、編集した全ファイルを`*/`の誤爆パターンで機械的に再チェックしてから最終確認ビルドを実施
- 57サンプル×2ボードの全回帰コンパイルで新規リグレッションなし（既知の13件のみ）を確認

### `Wire.h`のインクルードガード衝突バグを発見・修正
ドキュメント整備の副産物として、ユーザーから「`Wire.h`は削除するとどうなる？」と質問。調査の結果、`Wire.h`が`Arduino.h`と全く同じインクルードガード（`R01LIB_ARDUINO_H`）を再利用しており、`setup()`/`loop()`/`delay()`宣言や古いinclude群を含む、`Arduino.h`の古い断片のような内容を持っていたと判明。全ての`.ino`は`arduino-cli`が自動的に`#include <Arduino.h>`を先頭に挿入するため実害なく動いていた（`Wire.h`の中身は常にスキップされるだけ）が、これはこのリポジトリ自身が使っている`#include <Wire.h>`（8ファイル）が、`Arduino.h`を経由せず単独でインクルードされた場合には`"Wire.h: No such file or directory"`で確実に壊れる、というサードパーティI2Cライブラリでよくあるパターンに対する落とし穴だった。ユーザーに削除の影響を説明したところ「削除するとどうなる？」→「修正する」と依頼され対応。

- `Wire.h`を独自のインクルードガード（`R01LIB_WIRE_WRAPPER_H`）を持つ、`arduino_i2c.h`一行だけの薄いラッパーに変更——既存の`SPI.h`/`arduino_spi.h`と全く同じパターン
- この過程で`arduino_i2c.h`自体が`uint32_t`/`size_t`や`I2C`型を自己完結して宣言していない（`<cstdint>`/`<cstddef>`のincludeも`class I2C;`前方宣言も無い）ことが判明——単体で`#include`すると実際にはコンパイルが通らないことを発見。`arduino_spi.h`にも全く同じ問題があり、さらに`ARD_MOSI`等のピンマクロ（`io.h`側）にも依存していたため、両方に`#include <cstdint>`/`<cstddef>`（と`arduino_spi.h`には`#include "io.h"`）を追加して真に自己完結させた
- `arm-none-eabi-g++ -fsyntax-only`で`#include "Wire.h"`/`#include "SPI.h"`だけの単独ファイルを両CPU向けに直接コンパイルし、エラーゼロで通ることを実証。57サンプル×2ボードの全回帰コンパイルも実施、新規リグレッションなし

### `cores/arduino/`を3つのサブディレクトリに分割（`sdk/`・`r01lib/`・`arduino_api/`）
ユーザーから「`cores/arduino/`の中身が全てフラットに収められていて分かりにくい。MCUXpresso-SDK由来のもの・r01lib由来のもの・arduino-APIを作るためのものの3つのフォルダに分ける」と依頼。

- 84ファイル全てを出自ごとに分類——`sdk/`（`fsl_*.c/.h`全32ファイル＋NXP製`semihost_hardfault.c`、計33）、`r01lib/`（`i2c`/`i3c`/`io`/`AnalogIn`/`PwmOut`/`BusInOut`/`InterruptIn`/`Ticker`/`r01lib_spi`/`Serial`/`obj`/`mcu`/`irq`/`r01lib.h`、計27）、`arduino_api/`（`Arduino.h`/`Print`/`Stream`/`Printable`/`SPI.h`/`Wire.h`/`arduino_*`各種/`dummy.cpp`、計24）。`git mv`で移動し履歴を保持
- 個々のファイル内の`#include "foo.h"`は一切書き換えなかった（サブディレクトリ修飾なしのフラット参照という、`variants/*/include/`から続くこのプロジェクト全体の慣習をそのまま踏襲——書き換えるとなると全ファイルの大量のinclude文に手を入れることになり、リスクとメリットが見合わないと判断）。代わりに`platform.txt`の`compiler.includes`に新設した3ディレクトリを追加（`-I{build.core.path}/sdk -I{build.core.path}/r01lib -I{build.core.path}/arduino_api`）——ソースの発見自体はArduinoの標準ビルド機構が`{build.core.path}`配下を最初から再帰的に走査する仕組みのため、サブディレクトリに置くだけで自動的にビルド対象になる（今回変更が必要だったのはinclude検索パスだけ）
- 実機ビルドサイズがA153・N947とも+16バイトとわずかに増加（`43652`→`43668`、`46600`→`46616`）——両ボードで全く同じ増分だったため、`__FILE__`等に埋め込まれるパス文字列がサブディレクトリ分だけ長くなったことによる無害な副作用と判断（機能的な変化ではない）
- 57サンプル×2ボードの全回帰コンパイルで新規リグレッションなし（既知の13件のみ）を確認。README.mdの「Architecture」節のディレクトリツリーも新しい3分割構成に更新

### Doxygen HTML出力を`docs/api/`に整備（設定はr01lib本家に倣う）
ユーザーから「リリース前にはmcx-arduino-core/docs/api/にDoxygenの結果を置いておくようにする．フォーマットはHTML．Doxygenの設定はr01libに倣う」と依頼。

- ローカルにクローン済みの本家r01libリポジトリ（`/Users/tedd/dev/mcuxpresso/r01lib/`、`github.com/teddokano/r01lib`）の`Doxyfile`（Doxygen 1.10.0生成、2854行）を精査し、デフォルト値から実際に変更されている設定だけを抽出——`EXTRACT_ALL`/`EXTRACT_PRIVATE`/`EXTRACT_PRIV_VIRTUAL`/`EXTRACT_PACKAGE`/`EXTRACT_STATIC`/`EXTRACT_LOCAL_CLASSES`/`RESOLVE_UNNAMED_PARAMS`/`HIDE_UNDOC_MEMBERS=NO`/`SHOW_HEADERFILE`/`SHOW_INCLUDE_FILES`/`SOURCE_BROWSER`/`QUIET=YES`/`WARNINGS=NO`/`RECURSIVE`/`GENERATE_HTML`/`HTML_COLORSTYLE=AUTO_LIGHT`/`GENERATE_LATEX=NO`/`HAVE_DOT=NO`等
- 2854行を手で書き写すのではなく、ローカルにインストール済みのDoxygen 1.17.0（`brew`で導入済み）で`doxygen -g`により最新版の完全なデフォルトDoxyfileを新規生成し、その上に上記の差分だけをPythonスクリプトで機械的に適用する方式を採用（バージョン差によるタグの過不足を避けるため）
- **作業中に踏んだ正規表現バグ**: 値の置換に`\s*`（空白類、改行も含む）を使ったところ、`PROJECT_NUMBER`等の空欄デフォルト値の行で`=`の後の改行を飛び越えて次のタグのコメントブロックまで巻き込んでしまい、値が見えない場所に迷子になる事故が発生。`[ \t]*`（同一行内の空白のみ）に変更して解消——正規表現で「行内だけの空白」のつもりで`\s`を使うと改行も巻き込むという典型的な罠
- このプロジェクト独自の設定: `PROJECT_NAME="mcx-arduino-core"`、`OUTPUT_DIRECTORY=docs`、`HTML_OUTPUT=api`（合わせて`docs/api/`に出力）、`INPUT`は`cores/arduino/r01lib`と`cores/arduino/arduino_api`の2つのみ（`sdk/`＝NXPベンダーコードは対象外——今回Doxygen整備を依頼された「r01libと新しく書いたArduino互換API部分」と厳密に一致させた）
- **実際に生成して判明した問題**: 初回生成時、`AnalogIn`/`PwmOut`クラスが丸ごと出力から欠落。原因は`AnalogIn.h`/`PwmOut.h`がボードごとに完全に別のクラス定義を`#if defined(CPU_MCXA153VLH) ... #elif defined(CPU_MCXN947VDF) ... #endif`で丸ごと分岐している構造で、Doxygenの`PREDEFINED`にどちらのマクロも定義していなかったため、どちらの分岐も「未定義」と評価され両方スキップされていた（`I2C`/`I3C`等、関数の中身だけが分岐する他のファイルはクラス宣言自体は分岐外にあるため無事だった）。`PREDEFINED = CPU_MCXA153VLH CPU_MCXN947VDF`を追加して解消（`#elif`なので実際にはA153側の定義が採用される——N947側の同名クラスの重複ドキュメント化はDoxygenの静的単一パス処理の性質上、今回は割り切って対応せず）
- 生成結果を確認: `I2C`/`I3C`/`AnalogIn`/`PwmOut`/`BusInOut`系3クラス/`InterruptIn`/`Obj`/`Print`/`Printable`/`Stream`/`Ticker`/`Serial`系2クラス/`SPI`系3クラス/`String`/`TwoWire`の計22クラス全てが正しくドキュメント化されていることを確認（268ファイル、6.7MB）
- Doxyfileはr01lib同様リポジトリ直下に配置。リリース前に`doxygen Doxyfile`を実行して`docs/api/`を最新化しておく、という運用（バージョン番号`PROJECT_NUMBER`も他のバージョン番号更新箇所と合わせて手動更新が必要）

### リリース前チェック中に発見・修正した積み残し2件、およびCMSIS-SVDファイルの追加
ユーザーから「他に用意しておくべきものは？」と聞かれ、リリース前監査を実施。作業ツリー・`.DS_Store`混入・オープンIssue・全57サンプル回帰は問題なしだったが、2件の実際のドキュメント不整合を発見・修正:

- **`variants/frdm_mcxa153/README.md`・`variants/frdm_mcxn947/README.md`が、v0.4.0で廃止したはずのプリビルド`.a`セットアップ手順（「生成された`.a`ファイルをここにコピー」等）をそのまま残していた**。冒頭のセットアップ手順部分だけを現在の構成（`include/`/`linker/`/`src/`）を説明する短い記述に差し替え、その下に続く実機検証・実機バグ修正の記録（MikroBus対応、Wire/SPI/analogRead/analogWrite/tone検証等、いずれも今も正確な内容）はそのまま維持
- **`LICENSE`のThird-Party Noticesが`MCUXpresso_project/_r01lib_*/drivers/`という、同じくv0.4.0で削除済みの古いパスを参照していた**。現在の実際の配置（`cores/arduino/sdk/`＋各ボードの`variants/<board>/src/`）に更新

続けてユーザーから、実機デバッグ中のArduino IDE 2画面で「CORTEX PERIPHERALS」パネルが「SVD: No active debug sessions or no SVD files specified」と表示される件について、SDKから持ってくる必要があるか質問。調査の結果:
- ローカルにMCUXpresso IDEやNXP Config Toolsが生成した各種`.xml`（`.nxp/mcu_data_*/processors/MCXA153/...`等）は存在するが、いずれもNXP独自の`swtools.freescale.net/XSD/registers/6.0`スキーマであり、cortex-debugが要求する標準CMSIS-SVDスキーマ（`<device schemaVersion="..." xs:noNamespaceSchemaLocation="CMSIS-SVD.xsd">`）とは別物で使えないと判明
- ローカルに保存済みのMCUXpresso SDK配布zip（`SDK_26_06_00_FRDM-MCXA153.zip`／`SDK_2_16_000_FRDM-MCXN947.zip`）を`unzip -l`で調査したところ、`devices/<チップ>/`配下に**本物のCMSIS-SVDファイル**（`MCXA153.xml`＝4.0MB・55ペリフェラル、`MCXN947_cm33_core0.xml`＝14MB・176ペリフェラル、いずれも`SPDX-License-Identifier: BSD-3-Clause`のNXP著作権ヘッダ付き）を発見・抽出
- `hardware/nxp/mcx/variants/<board>/svd/`（新設）に配置（`.xml`から拡張子だけ`.svd`に変更、既存の`include/`/`linker/`/`src/`と並ぶカテゴリディレクトリとして）、`boards.txt`に`debug.svd_file={runtime.platform.path}/variants/<board>/svd/<ファイル名>`をボードごとに追加。`arduino-cli debug --info`で両ボードとも正しく解決すること、Python `xml.etree`でwell-formed XMLとしてパースできることを確認。実ビルドサイズは変化なし（デバッグ設定のみで実際のビルドには一切関与しないファイルのため）
- `LICENSE`のThird-Party Noticesにこの新規SVDファイルの言及も追加（既存のNXP MCUXpresso SDK BSD-3-Clause表記の対象範囲に含める形）
- **実機確認完了**: ユーザーがArduino IDE 2のデバッグセッションでCORTEX PERIPHERALSパネルにレジスタ値が実際に表示されることを確認。これでSVD対応も完了

**追記（ライセンス確認）**: ユーザーから「SVDファイルはライセンス的に問題ないか」と確認依頼。ファイル自体のヘッダーコメント（`SPDX-License-Identifier: BSD-3-Clause`）だけでなく、SDK配布zip自体に同梱されている公式マニフェスト`SW-Content-Register.txt`を両チップ分（A153: SDK 26.06.00、N947: SDK 2.16.000）確認したところ、いずれも`SDK_Device`カテゴリ（`Location: devices/<device>/`——今回抽出したSVDファイルの実際の格納パスと一致）が明示的に`Outgoing License: BSD-3-Clause`と記載されていることを確認。SDKパッケージ全体のデフォルトライセンスは制限の強い`LA_OPT_NXP_Software_License`だが、このカテゴリは明示的にBSD-3-Clauseとして切り出されており、このプロジェクトが既存のfsl_*ドライバファイル等（同じく`devices/<device>/`配下）に適用してきたのと全く同じカテゴリ・同じ扱いであることを、ヘッダーコメントの自己申告だけでなくNXP公式マニフェストで二重に確認済み。問題なしと判断。

### リポジトリ全体のドキュメント・コメント・潜在バグ監査（未対応分含む）
ユーザーから、ここまでの`cores/arduino/`ソース化・3分割・Doxygen整備という大きな構造変更を踏まえ「実機での確認作業はリリース前に行う．リポジトリ内をスキャンして更新の漏れているドキュメント，コメント，潜在的な問題点を洗い出す」と依頼。Explore agent 3件（ドキュメント整合性／コード内コメントの陳腐化／潜在的なコードバグ）を並列実行して監査した。**この監査で見つかった項目のうち、以下は未対応のまま残っている**（対応方針をユーザーに確認してから着手する想定）:

- **実バグ2件**（修正済み、下記「監査で見つかった実バグ2件の修正」セクション参照）: (1) `arduino_spi.cpp`のバルク`transfer(buf, size)`が128バイトのスタックバッファへ`alloca`的にコピーする実装になっており、それを超えるサイズの転送でスタックオーバーフローの恐れ。(2) `arduino_i2c.cpp`の`TwoWire::requestFrom()`が`stop`引数を受け取りながら実装内で無視しており、リピートスタート制御ができない
- **優先度低のコード指摘**（修正済み、下記「優先度低のコード指摘3件の修正」セクション参照）: `I2C::scan()`の`start`引数が無視されている＋走査範囲のoff-by-one疑い、`BusIn`/`BusOut::config()`内の`static_assert`が実質no-opになっている、`I3C`コンストラクタ内で`_scl`/`_sda`のローカル変数名が入れ替わっている（値の代入自体は正しいが可読性上の罠）
- **ドキュメント陳腐化**（未対応）: `TUTORIAL.md`/`TUTORIAL.ja.md`の目次アンカーリンク切れ（v0.2.1のセクション振り直し時の残骸）、`LICENSE`にまだ残っている別の（今回修正した`cores/arduino/sdk/`パスとは別の）`cores/arduino/Arduino.h`という古いパス参照、`CLAUDE.md`自身の`mcu.cpp`へのリンク切れ、`README.md`のArchitectureツリー図が`tools/gdb-bridge/`・`upload.bat`・`variants/*/svd/`を反映していない、`PwmOut.h`/`io.h`/`SPI.h`内のコメントに残る`source/r01device/`・`source/r01lib/`という旧`MCUXpresso_project/`時代のパス参照

この監査が実行中だった間に、ユーザーから別の作業指示（examples/の整理、下記参照）が入ったため、上記の対応は一旦保留されている。

### examples/内のA153/N947別サンプルを条件コンパイルで統合
ユーザーから「examples内のコードが多くなってる．まずA153用とN947用で別になっているものを条件コンパイルで分岐できるようにして統合」と依頼。`_A153`/`_N947`という接尾辞を持つサンプルを洗い出したところ13本あり、うち両ボード版が揃っている真のペアは3組（`test_SPI1_MikroBus`、`test_digitalWrite_mikrobus_pins`、`test_combined_peripherals`）、残り10本はN947専用でA153版が存在しない（統合対象外、`boards.txt`で確立済みの`FRDM_MCXA153`/`FRDM_MCXN947`マクロで分岐できるペアがそもそも無い）。

- 3組を`#if defined(FRDM_MCXA153) ... #elif defined(FRDM_MCXN947) ... #endif`で分岐する単一サンプルへ統合（接尾辞なしの新ディレクトリ名）。`test_SPI1_MikroBus`は両ボードでコード完全一致（ドキュメントコメントのピン番号記述のみ差異）だったため分岐不要、`test_digitalWrite_mikrobus_pins`はA153のみ実在する`MB_AN`ピンの有無、`test_combined_peripherals`が最も差分が大きく、A153のみ`Serial1`（D0/D1ループバック）・`SPI1`（MikroBusループバック）も同時に回す構成（N947はこの2つが物理的にI3Cピンと衝突するため元々除外——この理由をコメントに保持）
- 両ボードで`arduino-cli compile`確認。`test_combined_peripherals`のみ、この開発環境にインストールされていない外部ライブラリ`P3T1755.h`の欠落という既知の無関係な原因でコンパイル不可だったため、`/tmp/stublib/P3T1755/`に最小限のスタブライブラリ（`library.properties`＋`P3T1755(TwoWire&, uint8_t)`/`float temp()`のみのヘッダ）を一時的に作成し`--library`オプションで分岐ロジックの正しさだけを検証（両ボードで成功、A153/N947とも別ボードのシンボルが紛れ込んでいないことを確認）、検証後スタブは削除
- 旧6ディレクトリ（`_A153`/`_N947`各3組）を`git rm`。全55本→54本（-6+3）への統合後、既存の全サンプル×両ボード回帰スイープを実施——新規失敗なし（既知の`P3T1755.h`欠落系・ボード不一致系のみ、件数もこれまでと同様の傾向）を確認してコミット
- **前セクションの監査で見つかった未対応分（実バグ2件・ドキュメント陳腐化）は、この統合作業とは独立した課題として引き続き保留**

### 監査で見つかった実バグ2件の修正（実機検証待ち）
ユーザーから「2件の実バグを直す」と依頼。

- **`arduino_spi.cpp`のスタックオーバーフロー**: `SPIClass::txrx()`が固定128バイトのスタック配列`r_data`へ、呼び出し側の`size`（上限なし）をそのまま`spi->write()`/`memcpy()`に渡しており、128バイトを超える転送でオーバーフローする実装だった。128バイトずつのチャンクに分割してループする実装に修正——v0.4.0でCS制御をスケッチ側の`digitalWrite()`責任に変更済み（r01lib側は自動でCSをトグルしない設計）のため、`SPI.transfer(buf, count)`一回の呼び出し中にCSがHIGHのまま保持されている前提で、内部で複数回の`spi->write()`（＝複数回の`LPSPI_MasterTransferBlocking()`）に分割してもバス上は連続した一続きの転送に見える——チャンク分割による副作用はない
- **`TwoWire::requestFrom()`の`stop`引数無視**: `stop`引数を受け取りながら`i2c->read(address, data_buf, length)`へ渡しておらず常時無視されていた（`I2C::read()`自体は`stop`引数に対応済み、デフォルト`STOP`）。単純に`stop`を渡すよう修正
- 両ボードで`hello_world`・`test_SPI1_MikroBus`のコンパイル確認、全54サンプル×両ボード回帰スイープも実施——新規失敗なし（既知の11件のみ、`test_combined_peripherals_A153`/`_N947`削除に伴い件数が13→11に減少しているのも想定通り）
- **`test_Wire_LM75B`を拡張して`stop`修正の実機検証用に変更**: 従来は`requestFrom(addr, 2)`（`stop`省略＝デフォルトtrue）のみだったスケッチを、`stop=false`（バスを開放しない、次の転送へリピートスタートで直結するはず）と`stop=true`（通常、バスを閉じる）の2回のreadを毎ループ連続実行する構成に変更。ユーザーが実機（D18/D19に接続したP3T1035xUK-ARD）とロジックアナライザで検証

### 実機検証で発覚: `I2C::read_core()`自体が`stop`引数を無視する、より根深いr01libバグ
上記`test_Wire_LM75B`をユーザーが実機・ロジアナで確認したところ、「STOPコンディションが出せてない」と報告——`stop=false`/`stop=true`どちらのreadの後も、NAKで終わる最後のバイトの直後に約50usのアイドルギャップ（両線High、クロックなし）が見え、2回のread境界で違いが全く出ていなかった。

- **根本原因**: `TwoWire::requestFrom()`の修正で`stop`引数は`I2C::read()`まで正しく届くようになっていたが、その先の`I2C::read_core()`（`hardware/nxp/mcx/cores/arduino/r01lib/i2c.cpp`、LPI2Cを直接叩くA153/N947向け分岐）が、受け取った`stop`引数を一切見ずに、受信成功後は無条件で`LPI2C_MasterStop( unit_base )`を呼んでいた——すぐ上にある`write_core()`が同じパターンで`if ( stop ) { LPI2C_MasterStop(...); }`と正しくガードしているのと対照的な抜け。このバグは今回`TwoWire::requestFrom()`を直すまで一度も`stop=false`で`read()`/`read_core()`を呼ぶコードパスが存在しなかったため、これまで一切露見していなかった（`NO_STOP`を使う既存コードは全て`write()`側のみ）
- `read_core()`の`LPI2C_MasterStop()`呼び出しを`write_core()`と同じ`if ( stop )`ガードで囲んで修正。I3C側（`i3c.cpp`の`xfer()`→`reg_xfer()`）はSDKのflags方式（`kI3C_TransferNoStopFlag`）で元から`stop`を正しく反映しており、この種のバグはなかったことも確認済み
- 両ボードで`test_Wire_LM75B`・`test_SPI_large_transfer`のコンパイル確認、全55サンプル×両ボード回帰スイープも実施——新規失敗なし（既知の11件のみ）
- **`test_SPI_large_transfer`を新規作成**: もう1件の監査バグ（`arduino_spi.cpp`の128バイトチャンク分割）の実機検証用。MOSI-MISOループバックで、128バイト境界を跨ぐ複数サイズ（1/127/128/129/255/256/257/383/384）を連続転送し、往復一致とバイト単位のずれ検出を行う
- **実機・ロジアナでの再確認**: ユーザーが再フラッシュ後のロジアナ波形を提示、「2回目はSTOPを期待しているが，Write転送の最後にSTOPが出ていない」と再度指摘。`read_core()`のコードを疑い、`LPI2C_MasterReceive()`が読み出し末尾のマスター自身の終端NAKを`kLPI2C_MasterNackDetectFlag`と誤検出して`if (stop)`より前の早期リターン経路を通ってしまっている可能性を提示したが、ユーザーから「r01libでこの扱いは正しく動いていた．もう一度よく見て」と訂正——r01lib側のロジックを疑う前に、まず**このテストスケッチ自身の作りを再点検すべき**という指摘だった
- **再点検で判明**: `test_Wire_LM75B.ino`の`loop()`が、`readTemp(false, t1)`と`readTemp(true, t2)`の**間**に`Serial.println("--- requestFrom(..., stop=true) ---")`を挟んでおり、他のSPI/I2Cテストスケッチが徹底している「全トランザクションをSerial呼び出し無しで連続実行してから最後にまとめて表示する」という規約をこのスケッチだけ破っていた。USB CDC経由の`Serial.println()`のオーバーヘッドが2回のread境界に混入し、ロジアナ上で「本物のSTOPによるアイドルギャップ」と「単なるソフトウェア処理時間によるギャップ」が区別できない状態になっていた——つまりr01lib側のコードではなく、検証用スケッチの設計不備が原因で波形から結論を出せなかった
- ユーザーが「リード転送の後のSTOPコンディションがないということで合ってるなら，この波形は正しいです．問題ありません」と確認——使用しているロジアナのデコーダ設定では明示的な「Stop」ラベルがそもそも描画されない前提を踏まえた上で、現状の波形で問題ないと判断。**`read_core()`の`stop`修正、実機検証完了**
- `test_Wire_LM75B.ino`のSerial呼び出しをread間に挟む設計自体は残っている（ユーザーが「問題ありません」としたため今回は変更せず）——将来同種の検証をやり直す際は、他のテストと同じ「連続実行後にまとめて表示」パターンへ直しておくと波形の解釈がより明確になる
- **`test_SPI_large_transfer`の実機検証完了**。ユーザーから「データを連番にして何バイト目かをわかりやすくして」と改善依頼があったため着手しかけたが、直後に「問題なかった．ロジアナのGNDが外れていて，データがおかしかっただけ」と訂正——見えていた異常はスケッチ側の問題ではなく、ロジアナのGND未接続によるプローブ側の計測不良だった。GND接続し直した上で129バイト転送（内部チャンク境界がインデックス127/128をまたぐケース）の波形を確認——`0x7F`(127バイト目)→`0x80`(128バイト目)というチャンク境界をSCLKが途切れずクロックし続け、CSも一切動かないこと（＝内部で`spi->write()`を2回に分けていてもバス上は一続きの転送に見える）、CSが実際にHIGHになるのは129バイト転送そのものの終わり（`0x80`の直後、次のサイズ=255バイトテストとの境目）だけであることを確認。**ユーザーが「では確認は終了．問題なし」と確認——これで監査由来の実バグ2件（SPIチャンク分割・`I2C::read_core()`の`stop`無視）とも実機検証完了**

### 優先度低のコード指摘3件の修正
ユーザーから「優先度低のコード指摘をfix」と依頼。

- **`I2C::scan()`の`start`無視＋off-by-one**（`i2c.cpp`）: 3引数版`scan(start, last, result)`が`start`引数を一切見ずに常にアドレス0からpingしていた。さらに2引数版`scan(start, last)`の表示ループが`i < last`（`last`未満）でループしており、要求した上限アドレス自体が表として出力されず黙って欠落していた（3引数版は元々`i <= last`でresultを埋めていたので、計算はされているのに表示だけされない不整合）。`start`未満のアドレスは実際にpingせず`false`（未検出）扱いにする形で`start`を反映、表示ループも`i <= last`に修正して欠落を解消。ヘッダのタイトル行がスキャン開始アドレスを常に`0x00`と決め打ちしていたのも実際の`start`を表示するよう修正
- **`BusIn`/`BusOut::config()`の`static_assert(true, ...)`が実質no-op**（`BusInOut.cpp`）: 条件が常にtrueなので発火せず、かつ非テンプレートの通常メンバ関数のため`static_assert(false, ...)`に変えても「呼び出し時だけ」失敗させることはできない（そのファイルをコンパイルする全ビルドが常に失敗する）と判断し、このコードベースの既存の慣習である`panic()`（`AnalogIn`/`PwmOut`/`Serial`/`I2C`/`I3C`の不正ピン検出と同じパターン）に置き換え。`BusInOut.h`のドキュメントコメント（「コンパイルエラーになる」という誤った説明）も実際の挙動（実行時panic）に合わせて修正
- **`I3C`コンストラクタの`_scl`/`_sda`ローカル変数名入れ替わり**（`i3c.cpp`）: `DigitalInOut _scl(sda); DigitalInOut _sda(scl);`と、変数名と実際に渡しているピン引数が逆になっていた。直後の`pin_mux()`/`input_buffer()`はどちらの変数にも同じ処理をしているため機能的な実害はなかったが、可読性上の罠だったため名前を実際のピンに合わせて入れ替え
- 両ボードで`hello_world`のコンパイル確認、全55サンプル×両ボード回帰スイープも実施——新規失敗なし（既知の11件のみ）

### ドキュメント陳腐化5件の修正
ユーザーから「続ける」と依頼、監査で見つかったドキュメント陳腐化に着手。

- **`LICENSE`**: Third-Party Noticesが`cores/arduino/Arduino.h`を参照していたが、3分割（sdk/r01lib/arduino_api）後の実際のパスは`cores/arduino/arduino_api/Arduino.h`——別バージョンの修正時（`cores/arduino/sdk/`パス）に見落としていたもう1箇所
- **`CLAUDE.md`自身**: `mcu.cpp`へのリンクが`cores/arduino/mcu.cpp`のままだったのを`cores/arduino/r01lib/mcu.cpp`に修正
- **`README.md`のArchitectureツリー図**: gdb-bridgeデバッガ対応・CMSIS-SVD追加より前に書かれたままで、`tools/gdb-bridge/`・`upload.bat`・`variants/<board>/svd/`が反映されていなかった。ツリー図と説明コメントを更新
- **`PwmOut.h`/`io.h`（r01lib）・`SPI.h`（arduino_api）・`variants/frdm_mcxn947/README.md`のコメント**: 削除済みの`MCUXpresso_project/`ツリー時代のパス（`source/r01device/led/LEDDriver.h`、`source/r01lib/r01lib_spi.h`）を参照していた。`r01lib_spi.h`は現在の実パス（`cores/arduino/r01lib/r01lib_spi.h`）に修正、`LEDDriver.h`は別プロジェクト`LEDDriver_NXP_Arduino`（このリポジトリの管理外、ディレクトリ構成を保証できない）のファイルなので、具体的な内部パスを決め打ちせず「別プロジェクトのLEDDriver.h」という参照に変更（実際に確認したところ、その外部リポジトリの実パスも`source/r01device/led/`ではなく`src/`だった——どのみち誤りだった）
- **`TUTORIAL.md`/`TUTORIAL.ja.md`の目次アンカーリンク切れ**: 監査で指摘されていたが、全TOCリンク・見出しを機械的に突き合わせて確認したところ実際には壊れていなかった（v0.2.1時点で既に整合性確認済みだったものと判断）。修正不要と判定、変更なし
- **新たに発見、ユーザー指示で削除完了**: `variants/<board>/include/`配下に、`cores/arduino/{r01lib,arduino_api}/`の一部ファイル（`PwmOut.h`/`io.h`/`SPI.h`/`Arduino.h`等）の**古い重複コピー**が残っていることが判明。`platform.txt`の`compiler.includes`で`-I{build.core.path}/r01lib`等が`-I{build.variant.path}/include`より先に並んでいるため、実際のビルドはcores/arduino側の最新版を常に解決し、この重複コピーは事実上デッドコード（到達しない）と判断。ユーザーに提示したところ「削除する」と即断——`cores/arduino/{sdk,r01lib,arduino_api}/`のいずれかと同名のファイルだけを対象に機械的に洗い出し（両ボード計87ファイル）、`git rm`で削除。CMSIS device header・`pin_mux.h`/`board.h`/`clock_config.h`・チップごとに内容が異なるSDKドライバヘッダ等、`cores/arduino/`側に同名ファイルが存在しないボード固有ファイル（A153=23個、N947=24個）はそのまま残置（これらは今も`-I{build.variant.path}/include`経由で実際に使われている）。全55サンプル×両ボード回帰スイープで新規失敗なし（既知の11件のみ）を確認してコミット

### examples/内に残っていた`_N947`サフィックス付きサンプルの整理
ユーザーから「examples/Arduino_compatible_API/の下にまだ`*_N947.ino`の名前のテストコードが残っている．本当にN947だけでしか動かないもの以外は，「_N947」は削除．さらにその.inoファイルを含むフォルダ名との整合も確認し，問題があればfix」と依頼（examples/の条件コンパイル統合作業とは別件、`_A153`/`_N947`の両方が揃うペアはその時点で統合済みだったが、N947専用として残っていた単独サンプル10本が未整理のまま残っていた）。7本を洗い出し、各々のコードが実際にA153の`io.h`定義（両ボードのピンマクロを直接突き合わせ）でも問題なく動くかを個別に検証:

- **サフィックス削除（4本）**: `test_analogWrite_all_channels`・`test_analogWrite_duty`（`PWM0`-`PWM5`のみ使用、両ボードでサブモジュール共有ペアの構造も同一と確認済み）・`test_digitalWrite_analog_pins`・`test_digitalWrite_all_pins`（`D0`-`D19`は両ボードで同一のピン名セット）。ヘッダコメントに埋め込まれていたN947固有の物理ピン番号（`P2_2..P2_7`、`FlexPWM1`、`P2_3`）や、**A153では誤りになる情報**（`D9/D10=RED/GREEN LED`——A153のLED実ピンは`D5/D6/D3`で全く別、`io.h`を実際に突き合わせて発覚）をボード非依存の表現に修正
- **`test_digitalWrite_analog_pins`は単なるリネームで済まず、実際にA153で機能が欠けることが判明**: `io.h`を確認したところ、N947は`A0`/`A1`が`DISABLED_PIN`（未配線）のため元のコードは`A2`-`A5`のみ歩かせる作りだったが、A153は`A0`-`A5`全6本が実配線されている（`DISABLED_PIN`ではない）。そのままリネームするとA153で本来テストできる`A0`/`A1`が抜け落ちたテストになってしまうため、`#if defined(FRDM_MCXA153)`で`A0`/`A1`を追加する分岐を新設——examples/統合作業（`test_digitalWrite_mikrobus_pins`の`MB_AN`）で確立した同じパターンを踏襲
- **サフィックスを残した3本（実機構成が真にN947固有）**: `test_analogRead_precision_N947`（N947のADC対応チャンネルは`A2`-`A5`固定で、A153のADC対応チャンネル`A0`-`A3`とは別の集合——そのままA153で動かすと`A4`/`A5`で`panic()`する）、`test_Wire2_MikroBus_N947`（`Wire2`はA153に物理的に存在しない、I2Cペリフェラルが1系統のみのため）、`test_Serial1_MikroBus_N947`（MikroBus経由の`Serial1`はA153では別のFlexComm配線のため未実装）
- 全55サンプル×両ボード回帰スイープで新規失敗なし（既知の11件のみ）、リネームした4本は個別にも両ボードでコンパイル確認（従来N947でしかコンパイルできなかったものがA153でも通るようになったことを確認）

### 保留していたN947ネイティブI3C SDR不具合の原因特定: `Serial`コンストラクタと静的初期化順序の競合（本題は実機検証済み）
ユーザーから「`r01lib_I3C.ino`がN947で動作しない理由を考える」と依頼。長らく「原因未特定」として保留していた課題（上記「実機検証: `r01lib_I3C.ino`のI3C通信そのもの」セクション参照）に、コードリーディングだけで根本原因を特定できた。

- **調査の経路**: まずグローバル`I3C i3c(I3C_SDA, I3C_SCL)`の静的初期化順序と、このスケッチが`main()`を自前定義している点（`arduino_main.cpp`の`main()`は`__attribute__((weak))`なので上書きされる）を疑ったが、`init_mcu()`は`Obj`基底クラスのコンストラクタから最初のペリフェラル構築時に呼ばれる設計のため順序は担保されており、シロと判明。次にI3C1のクロック（`mcu.cpp`で`kPLL0_to_I3C1FCLK`／div6＝25MHz、attach済み）とSDRのボーレート設定（`OD_FREQ=4MHz`/`PP_FREQ=12.5MHz`）を確認したが、ここも両ボード共通で決定打にならず。最終的に`pin_mux.c`を`PUR`で検索して発見
- **根本原因**: `pin_mux.c`の778行目に`/* PORT1_11 (pin D3) is configured as I3C1_PUR */ PORT_SetPinMux(PORT1, 11U, kPORT_MuxAlt10);`があるが、これは`BOARD_InitDEBUG_UARTPins()`の中にある。**【2026-09-10訂正】当時「この関数はどこからも呼ばれていない」を前提にしていたが誤り**——実際は`BOARD_InitBootPins()`経由で呼ばれており、**P1_11は既にALT10へmuxされていた**。つまりこの仮説で追加したコードは最初から冗長で、これが「実機で症状が全く変わらなかった」ことの直接的な説明になる（下記のI3C仕様上の理由と合わせて二重に不要だった）
- **なぜこれで症状が説明できるか**: FRDM-MCXN947のオンボードI3Cバスは固定プルアップ抵抗R51/R52がschematic上DNPで、`I3C1_PUR`(P1_11)駆動のダイナミックプルアップに完全依存する設計（ユーザーが回路図から確認済み、`variants/frdm_mcxn947/README.md`に記録済み）。PURピンがmuxされていない＝プルアップイネーブル信号がピンまで届かない＝**バス上に実質プルアップが存在しない**。プッシュプル区間は両レベルを能動駆動するので無影響だが、**オープンドレイン区間はHIGHに復帰できない**——I3C SDRのCCCは必ず`0x7E`ブロードキャストアドレスヘッダから始まり、これはオープンドレインで送出されるため、最初のアドレスフェーズで必ずNAK、かつロジアナに有効なエッジが出ない、という観測と完全に一致
- **なぜA153では問題が出ないか**: A153の`I3C_SDA`/`I3C_SCL`は実プルアップ抵抗が実装された汎用Arduino I2Cコネクタと同じ物理ピン（この事実自体は既に`i3c.cpp`のコメントに記録済み）。ボード設計の差であってコードの差ではない
- **第1の仮説（`I3C1_PUR`のmux漏れ）——結果的にハズレ**: `i3c.cpp`のコンストラクタに`#ifdef CPU_MCXN947VDF`で`DigitalInOut _pur( P1_11 ); _pur.pin_mux( kPORT_MuxAlt10 );`を追加（コミット`fde63fb`）したが、**実機では症状が全く変わらず**（`RSTDAA status=7902`のまま）。理屈としては筋が通っていたが、真因ではなかった。**このコミットは「効いているかもしれないが未証明」の状態で今も残してある**——本題が解決した後に、外して挙動が変わるか確認して要否を判定する必要がある（下記の残タスク参照）
- **決定打になったユーザーの観測**: 「ロジアナで見る限り，SDAとSCLはHIGHのまま動かない」——これで一気に絞れた。ラインがHIGHで安定している＝プルアップは効いている（PUR仮説が的外れだった裏付けでもある）、にもかかわらず**マスターがSTARTすら生成していない**。つまり「I3Cペリフェラルがピンに繋がっていない」以外にありえない、という切り分けになった
- **真の根本原因（静的初期化順序の競合）**: `Serial`のコンストラクタが、構築時点で無条件に`tx_io.pin_mux()`/`rx_io.pin_mux()`を実行してTX/RXピンを占有していた。そして`arduino_serial.cpp`の**グローバル**`SerialClass Serial1( MB_TX, MB_RX )`は、スケッチが`Serial1.begin()`を一度も呼ばなくても`main()`前の静的初期化で必ず構築される。N947では`MB_TX`/`MB_RX` = P1_17/P1_16 = **`I3C_SCL`/`I3C_SDA`と同じ物理ピン**。スケッチ側の`I3C i3c(I3C_SDA, I3C_SCL)`もグローバルなので、**翻訳単位をまたぐ静的初期化順序は未規定**——後に構築された方がピンを取る。`Serial1`が後だった場合、ALT10(I3C1)がALT2(LPUART5)に上書きされ、I3Cペリフェラルがバスから物理的に切り離される。LPUART5のTXはアイドルHIGH、RXはプルアップされた入力なので、**観測された「SDA/SCLがHIGHのまま動かない」と完全に一致**し、ACKが返るはずもなく全転送が`kStatus_I3C_Nak`
- **なぜ`Wire1`だけ無事だったか**: `TwoWire::begin()`は`new I3C(...)`を`setup()`の中で実行する（遅延生成）。静的初期化が全て終わった後なのでALT10のmuxが必ず最後に勝つ
- **なぜA153では起きないか**: A153の`Serial1`はD0/D1(P1_4/P1_5)、`I3C_SDA`/`I3C_SCL`はP0_16/P0_17で物理ピンが重ならない
- **コアに手を入れる前にゼロリスクで仮説を確定させた**: スケッチのグローバル`I3C`を`main()`内のローカルに移すだけの診断版を作って実機確認 → **動作**。これで静的初期化順序の競合だと確定してから本修正に着手した（推測のまま大きな変更をしない、という進め方）
- **本修正（案A、ユーザー選択）**: `Serial`のピンmuxをコンストラクタから`begin()`へ遅延させる。新設した`Serial::apply_pin_mux()`に3行（tx mux/rx mux/rx input_buffer）を移し、`SerialClass::begin()`から呼ぶ。LPUARTのクロック設定・リセット解除・`LPUART_Init()`はコンストラクタに残す（ペリフェラルは完全に初期化済み、ただしパッドに未接続なだけの状態）。副産物として、`SerialClass`のdocstringが元々主張していた「Hardware isn't touched until begin()」が**やっと事実になった**（それまでは嘘だった）。全exampleが`Serial.begin()`を使用前に呼んでいることを機械的に確認済みなので、旧来の構築時muxに依存しているコードは存在しない
- **選択肢の提示**: 案A（根本修正、`Serial`という全スケッチが通るコアパスに触るので実機再検証が必要）と案B（スケッチ側の回避に留め、既知の制約としてドキュメント化）を、影響範囲を明示した上で提示し、ユーザーが案Aを選択
- **実機検証完了**:
  1. `r01lib_I3C.ino`（グローバル`I3C`のまま）がN947で動作——本題解決
  2. `Serial`回帰: 両ボードの`hello_world`、N947の`test_Serial1_MikroBus_N947`、A153の`test_combined_peripherals`すべてOK。`Serial`のピン取得タイミングを全ボード・全スケッチで変えた影響がないことを確認
  3. MB_TX/MB_RXの3モード排他切り替え（I3C→GPIO→UART）を**2周**して全て正常動作
- **検証中に一度ハマった件（コード側は無罪）**: 3の途中で`onboard_temperature_sensor`が「1回目だけ正常値、以降おかしな値」、`test_Wire1_onboard_sensor_raw`が`endTransmission failed, error = 220`を返した。SETDASA（項目1で初めてN947でも動的アドレス`0x08`が割り当たった）の後遺症か、`Serial`変更の回帰かを疑ったが、**実際は`MB_TX`-`MB_RX`のシリアルループバック用ジャンパが挿さったまま＝SCLとSDAが短絡していた**という配線ミスだった。`error = 220`のデコード（`MAKE_STATUS(group,code) = group*100+code`、`kStatusGroup_I3C = 79`なので`kStatus_I3C_Busy` = 7900 → uint8_tで220。ちなみに`kStatus_I3C_Nak` = 7902 → 222）が「NAKですらなくバスがビジー判定」を示しており、短絡と完全に整合。**エラーコードを最後の1バイトまで突き合わせると、コードを疑う前に配線を疑うべき場面が判別できる**という好例
- **PUR修正(`fde63fb`)は不要と確定・revert済み(`db1f4fa`)**: `#if 0`で無効化したビルドを実機で試したところ`r01lib_I3C.ino`は問題なく動作。ユーザーから理由の説明もあった——**I3Cはバスフリー状態からアドレスヘッダ送出までプルアップが接続されていることが保証される**ので、あのmuxが救済しようとしたオープンドレイン区間は最初からプルアップが効いており、問題になりようがなかった。`i3c.cpp`を`fde63fb`直前の状態にバイト単位で復元（`352f86c`の`_sda`/`_scl`命名修正は保持）
- **この過程でやらかした作業ミス**: `#if 0`の挿入とブロック削除をPythonのテキストモード書き込みで行ったところ、**CRLFだった`i3c.cpp`全317行がLFに変換され、ファイル全体が差分になっていた**。`git diff --stat`が317 insertions/317 deletionsを示したことで気づき、`git checkout fde63fb^ -- <path>`で完全復元。**既存ファイルをPythonで書き換える際は行末コードを確認すること**（`open(p, newline='')`で読み書きするか、そもそもEditツールを使う）

### ピン所有状況のデバッグユーティリティ: `mcxPinState`（独立ライブラリ、着手）
ユーザーから「ペリフェラルやGPIOのインスタンスが存在しているかどうか、さらにそれらがどのピンを掴んでいるかをリストするデバッグ用のユーティリティはArduinoに用意されているか、無いなら作ると便利か」と質問。標準Arduino APIにも主要サードパーティコアにもこの種のツールは存在しないと回答した上で、このプロジェクトが今回のセッションで実際に複数回踏んだ「同じ物理ピンを複数ペリフェラルが取り合う」バグ（`Serial1`と`I3C`のピン競合、IBEバグ、PUR仮説の顛末）を踏まえると有用と判断、ユーザーも同意し設計・実装に着手。

- **モックアップの反復**: まずArduino層の7つのグローバル（`Wire`/`Wire1`/`Wire2`/`SPI`/`SPI1`/`Serial`/`Serial1`）だけを対象にした「ピンMUX状態表」＋「ペリフェラルインスタンス表」の2枚構成を提示。ユーザーから複数回フィードバック:
  - 列の冗長性指摘（`Raw pin`と`Port/Bit`が同じ情報）→ `Pin`1列に統合
  - 「シンボル名→期待ALT」の静的対応表は手間がどれくらいか問われ、検討の結果**この設計自体を撤回**——`MB_RX`/`MB_TX`のような多目的ピンには「唯一の正解ALT」が静的には存在しない（今どのペリフェラルが`begin()`されているかで変わる）ため、静的テーブルは共有ピンほど誤検知する構造的な欠陥があると判明。代案として、**ペリフェラルインスタンス表自体を期待値の情報源にする**方式（各クラスが既に持っている「自分が要求するALT値」を覗き見るgetterを足すだけ、新規データ入力ゼロ）を提案し合意
  - r01lib層の任意インスタンス（スケッチが直接`I2C`/`I3C`等をグローバル宣言するケース、まさに`r01lib_I3C.ino`のパターン）も含められないかと聞かれ、**自己登録レジストリ方式**（`Obj`派生クラスがコンストラクタ/デストラクタから共有レジストリに自分で登録/解除する）に設計を拡張。`DigitalInOut`が既に`I2C`/`I3C`の`_sda`/`_scl`、`SPI`の`chip_select`の**永続的な**メンバとして使われているため、`DigitalInOut`1箇所をフックするだけでGPIO・`InterruptIn`・I2C/I3Cのデータピン・SPIのCSまで「タダで」拾えると判明（`SPI`のMOSI/MISO/SCLKと`Serial`のTX/RXは、対応する`DigitalInOut`が**コンストラクタ内の一時変数**——I3Cの`_sda`/`_scl`/`_pur`と同じパターン——なので拾えず、明示的な登録呼び出しが別途必要と判明）
- **メモリ増加見積もりを提示**: レジストリ配列（RAM、32エントリ×16 bytes≈512 bytes、A153のRAM総量の約2%）、登録/解除フック自体（flash、常時リンクされる、+400〜600 bytes見積もり）、一覧表示関数（flash、呼ばれなければ`--gc-sections`で落ちる、1〜2KB）の3つに分けて説明
- **ユーザーからの決定的な指摘**: 「動的なピン切り替えなどはしない、出来上がったアプリケーションでもそのリソースを消費するのは理想的ではない。でも`#ifdef DEBUG`的なものは可読性を犠牲にする。代替案として、この機能を使う際には`PinState`クラスのインスタンスを作るというのはどうか——インスタンスがあれば登録を行う」——**weak/strongシンボルの仕組み**（このプロジェクト自身が`main()`で既に使っている`__attribute__((weak))`パターン）で実現できると回答し設計を確定:
  - `cores/arduino/`側に空のweakデフォルト関数`pin_registry_note()`/`pin_registry_forget()`を置く（常時存在、ほぼゼロコスト）
  - 本物のレジストリ・登録ロジック・一覧表示は`cores/arduino/`の**外**に置く——理由は`platform.txt`の`recipe.c.combine.pattern`が`-Wl,--whole-archive`で`core.a`（`cores/arduino/`全体）を強制リンクしているため（`main()`のweak/strong切り替えが機能する前提そのもの）、もし本体を`cores/arduino/`内に置くと**インスタンスの有無に関わらず常に強制リンクされてしまい**、狙った「使わなければゼロコスト」が成立しないと判明。この制約はモックアップ段階では気づいておらず、実装直前に`platform.txt`を確認して発覚
- **独立ライブラリとして切り出し**: 既存の`_NXP_Arduino`系関連ライブラリ（`LEDDriver_NXP_Arduino`等、汎用・他コアでも動く）とは性質が違う（`mcx-arduino-core`のr01lib内部実装に直接依存、他コアでは動作しない）とユーザーから指摘があり、命名は`_NXP_Arduino`系の規則に倣わず`mcxPinState`に決定。`/Users/tedd/dev/Arduino/mcxPinState/`（既存の関連ライブラリ群と同じ階層）に新規`git init`、`library.properties`/`README.md`を作成しコミット
- **フェーズ1実装（`DigitalInOut`のみ）**: `mcx-arduino-core`側に`pin_registry.h`/`.cpp`を新規作成（weakデフォルト2関数）、`DigitalInOut`のコンストラクタ末尾（`_pn`が有効なピンだった場合のみ、`DISABLED_PIN`の早期returnより後）で`pin_registry_note(this, "GPIO", &_pn, 1)`、デストラクタで`pin_registry_forget(this)`を呼ぶよう変更。`mcxPinState`側に`PinState`クラス（`print(Print &out = Serial)`のみ）＋固定長32エントリのレジストリ配列＋強い実装の`pin_registry_note`/`forget`を実装
- **weak/strong切り替えの実機前（リンク時）検証**: `arm-none-eabi-nm`でビルド済み`.elf`のシンボル種別を直接確認——`PinState`を使わない`hello_world`では`pin_registry_note`/`forget`が`W`（weak）のまま、`mcxPinState`の`PinState pins;`をグローバル宣言した`examples/BasicPinDump`では同じシンボルが`T`（strong、`mcxPinState`側の実装で上書き）になっていることを両ボードで確認——設計通りの挙動が実証できた
- **サイズ実測**: `DigitalInOut`のフック追加後、`hello_world`のサイズ増加は両ボードで+80〜88 bytesのみ（見積もりの「常時コスト」レンジと整合、`DigitalInOut`だけなので全クラス対応時よりまだ小さい）。全55サンプル×両ボード回帰スイープも新規失敗なし（既知の11件のみ）
### フェーズ2実装: `Serial`/`SPI`/`AnalogIn`/`PwmOut`への明示的な登録呼び出し追加
ユーザーから「実装を進める」と依頼、フェーズ1で拾えなかった4クラスに対応。

- **`Serial`**: `apply_pin_mux()`の末尾（`tx_pin`/`rx_pin`が実際にmuxされた直後）で`pin_registry_note(this, "Serial", pins, 2)`、`~Serial()`で無条件に`pin_registry_forget(this)`（`_base`が`nullptr`でも安全、未登録なら単に見つからずno-op）
- **`SPI`**（r01lib）: 非C444（実際にA153/N947がビルドする）コンストラクタで、MOSI/MISO/SCLKのローカル`DigitalInOut`が`pin_mux()`した直後に`pin_registry_note(this, "SPI", spi_pins, 3)`、`~SPI()`で`forget`。CSは`chip_select`が**永続的な**`DigitalInOut`メンバなので、フェーズ1の`DigitalInOut`フックで既に拾えている（明示対応不要）。C444向けの別コンストラクタ/デストラクタ（現在どちらのボードもビルドしない、レガシー分岐）にも構造上の対称性のため同様に追加
- **`AnalogIn`/`PwmOut`**: それぞれA153/N947向けに完全に別クラス定義（`#if defined(CPU_MCXA153VLH) ... #elif defined(CPU_MCXN947VDF)`）を持つため、両方の構築子末尾・デストラクタ先頭に追加。`_pin`が`int`型なので`uint8_t pin8 = (uint8_t)_pin;`で明示的に変換してから渡す（`(uint8_t*)&_pin`のようなポインタキャストはリトルエンディアン依存で壊れやすいため避けた）
- **AnalogIn.cppでの機械的置換時の注意**: A153/N947の2ブロックに同じ`#include "AnalogIn.h"\n#include "mcu.h"`という行が存在するため、Editツールでの単発置換は非一意でエラーになる箇所があった——Pythonで`count()`を先に確認してから2箇所とも機械的に置換（`PwmOut.cpp`も同様）
- **サイズ実測**: `hello_world`はフェーズ1の43748→43796 bytes（+48 bytes、`Serial.begin()`経由で`apply_pin_mux()`がリンクされるため）。`SPI`/`AnalogIn`/`PwmOut`を使わない`hello_world`ではそれらのフック追加コストはゼロ——`--gc-sections`が関数単位で効いている証拠
- 両ボードで`hello_world`・`test_analogWriteFrequency`（PwmOut経由）・`test_SPI1_MikroBus`（SPI経由）のコンパイル確認、全55サンプル×両ボード回帰スイープも新規失敗なし（既知の11件のみ）
- `mcxPinState`側に`examples/MultiPeripheralDump`（GPIO・`Wire`・`SPI`を同時に立ち上げて一覧を出す、より実践的な例）を追加、両ボードでコンパイル確認
- 両リポジトリともコミット・**`mcx-arduino-core`はpush済み**（`b04a21f`）。**`mcxPinState`はローカルrepoのみ、GitHubへのpushは未実施**
- **残作業**: `mcxPinState`側の「MUX期待値との突き合わせ」（各クラスが要求するALT値を覗き見るgetter）は未実装、現状は「同じ物理ピンを複数の生きているオブジェクトが主張していないか」の検出のみ

### `mcxPinState`実機検証: `SPI::chip_select`の誤検出を発見・修正
ユーザーに実機確認を依頼。事前に、ライブラリ置き場が`~/Documents/Arduino/libraries/`ではなく`~/dev/Arduino/libraries/`（このプロジェクトの他の関連ライブラリと同じ階層）だとユーザーから指摘があり、シンボリックリンクを作り直した。`mcxPinState`側に`examples/ConflictDemo`（同一ピンに`DigitalInOut`を2つ意図的に生かす、配線不要の衝突デモ）も追加してからユーザーに`MultiPeripheralDump`と`ConflictDemo`の実機確認を依頼。

- **`MultiPeripheralDump`の実機出力**: GPIO×4・`Serial`×2・`SPI`×3に加え、`Pin 31: GPIO, GPIO *** CONFLICT ***`が出現——`ConflictDemo`の意図した衝突ではなく、意図せぬ本物の二重所有だった（出力の生ピン数を数えて`MultiPeripheralDump`由来と特定）
- **原因調査**: `MultiPeripheralDump.ino`の`pinMode(SS, OUTPUT); digitalWrite(SS, HIGH); SPI.begin();`という書き方——このプロジェクトのSPIサンプル全部（`test_SPI_bitorder_end_transfer16.ino`等）が使っている標準パターン——が原因と判明。`pinMode(SS,...)`が`digital_pins[SS] = new DigitalInOut(...)`という永続オブジェクトを1つ作り、続く`SPI.begin()`がr01lib`SPI`内部の`chip_select`という**別の**永続`DigitalInOut`を同じ物理ピンに対してもう1つ作る（`cs_manual_control()`用の内部実装）。両方が`DigitalInOut`のフェーズ1フックで自動的に`"GPIO"`として自己登録するため、CSピンには常に2つのオーナーが存在する状態になっていた——このプロジェクトのSPIサンプル全部で毎回起きていたはずだが、今回`mcxPinState`で初めて可視化された
- **実害の有無**: 実害なし。どちらの`DigitalInOut`も同じハードウェアGPIOレジスタを読み書きするだけなので、電気的にも機能的にも矛盾は起きない。v0.4.0のCS再設計（CS制御をスケッチ側の責任にした変更）の意図通りの状態であり、`chip_select`は`cs_manual_control()`用の内部簿記のためだけに存在する
- **除外するか維持するかユーザーに相談**: 「実際に2つ生きているという事実をそのまま見せる」か「ノイズになるので除外する」かを提示、ユーザーが「除外」を選択
- **修正**: `DigitalInOut`側のフック自体（プロジェクト全体で共有される仕組み）には一切手を入れず、`SPI`のコンストラクタ側で`chip_select`の初期化直後に`pin_registry_forget(&chip_select)`を呼んで自己登録を打ち消す方式を採用——`DigitalInOut`にopt-outパラメータを追加する案より局所的で、他の利用箇所に影響しない。実際にビルドされる非C444コンストラクタと、現在どちらのボードもビルドしないレガシーC444コンストラクタの両方に適用（構造上の対称性のため）
- 両ボードで`MultiPeripheralDump`・`ConflictDemo`のコンパイル確認、全55サンプル×両ボード回帰スイープも新規失敗なし（既知の11件のみ）
- `mcx-arduino-core`側push済み（`89212cb`）
- **実機で再確認完了**: `MultiPeripheralDump`はCSピンが`GPIO`単独（`CONFLICT`消滅）になったことを確認。同時に`ConflictDemo`（D2への意図的な二重`DigitalInOut`）は引き続き`GPIO, GPIO *** CONFLICT ***`と正しく検出されることも確認——誤検出の修正と、本物の衝突検出能力の両方が実機で裏付けられた

### `mcxPinState`: MUX期待値との突き合わせを実装（コンパイル確認のみ、実機未検証）
ユーザーから「残っているのはmcxPinState側の『MUX期待値との突き合わせ』をやる」と依頼。設計当初から意図的に後回しにしていた最後の項目——「ピンの実際のPORT MUXレジスタと、そのピンの所有者が本来要求しているALT値を突き合わせる」機能に着手。

- **設計**: `pin_registry_note()`に`wanted_mux`引数（呼び出し時点でそのピン群に設定した/されているはずのALT値、0-15）を追加。既存の8箇所の呼び出し元それぞれが**既に知っている実際の値**をそのまま渡すだけで済んだ（新規データ入力なし）——`DigitalInOut`/GPIO＝ALT0、`AnalogIn`＝ALT0（両ボードともADC機能は共通）、`PwmOut`＝ALT5（両ボードとも、実際のピンテーブルの値と突き合わせ済み）、`Serial`＝解決済みの`_tx_mux`、`SPI`＝ローカル変数`mux_setting`（実ビルド対象の非C444コンストラクタ・現在どちらのボードもビルドしないレガシーC444コンストラクタの両方に適用、構造上の対称性のため）
- **`pin_registry_read_mux(raw_pin)`を新設**: 生ピン番号からそのピンの現在のPCRレジスタのMUXフィールドだけを読んで返す。`io.cpp`に定義（`pins[]`/`port_type[]`という、その実装に必要なボードごとのテーブルにアクセスできる唯一の場所のため）。weakフックの対とは違い、上書きの必要がない素の読み取り関数なのでweak化していない——これまでの他の追加関数と同様、呼ばれなければ`--gc-sections`で自動的に落ちるため、`PinState`を使わないビルドへのコスト増はゼロ
- **`mcxPinState`側**: `Entry`に`wanted_mux`を追加、`print()`が`pin_registry_read_mux()`で実測ALTを読み、単独オーナーの場合はその要求値と比較して食い違えば`*** MISMATCH (wanted ALTn) ***`を表示。複数オーナー（`CONFLICT`）の場合はそちらを優先表示（個別のMISMATCH詳細より重大な異常のため）
- 両ボードで`MultiPeripheralDump`/`ConflictDemo`/`BasicPinDump`のコンパイル確認、全55サンプル×両ボード回帰スイープも新規失敗なし（既知の11件のみ）。`mcx-arduino-core`側push済み（`50c614c`）、`mcxPinState`側もコミット済み（ローカルrepoのみ）
### 実機検証で発覚: `DigitalInOut::pin_mux()`未更新による誤MISMATCH検出、修正
`MultiPeripheralDump`を実機で確認したところ、`Wire`のSDA/SCL（pin 16/17）が両方とも`[ALT3]: GPIO *** MISMATCH (wanted ALT0) ***`と表示された。実際には`Wire`は正常に動作しており、ALT3はI2C機能として正しい値——つまり誤検出。

- **原因**: `I2C`のコンストラクタは`_sda(sda), _scl(scl)`という初期化子リストで永続的な`DigitalInOut`メンバを構築する。この時点で各`DigitalInOut`自身のコンストラクタが`pin_registry_note(this, "GPIO", &_pn, 1, 0)`を呼び、`wanted_mux=0`として登録してしまう（`DigitalInOut`の生成時登録は「プレーンGPIOとして使われ、以後muxを変えられない」ことを前提にしていたが、これは`pinMode()`経由の場合にしか成り立たない）。続けて`I2C`のコンストラクタ本体が`_scl.pin_mux(mux_setting); _sda.pin_mux(mux_setting);`で本来のI2C用ALTに変更するが、`DigitalInOut::pin_mux()`はレジストリを一切更新していなかったため、生成時点の古い`wanted_mux=0`が実測値と食い違ったまま残っていた——ハードウェア上の問題ではなく、単なる記録の更新漏れ
- **同種の問題は`SPI`の`chip_select`等、「`DigitalInOut`として構築された後に外部から`pin_mux()`で用途を変更される」全パターンで起きうる潜在バグだった**
- **修正**: `DigitalInOut::pin_mux()`自体が、`PORT_SetPinMux()`の直後に`pin_registry_note(this, "GPIO", &_pn, 1, (uint8_t)mux)`を呼ぶよう変更。`pin_registry_note()`は同一ownerの再登録を「既存スロットの更新」として扱う設計だったので、これだけで「直近に実際に設定されたALT」を正しく追跡するようになった（`pinMode()`のGPIO再取得パス`pin_mux(0)`にも同じ経路で正しく効く）
- 両ボードで`hello_world`のコンパイル確認、全55サンプル×両ボード回帰スイープも新規失敗なし（既知の11件のみ）。`mcx-arduino-core`側push済み（`4af93b2`）
- **`ConflictDemo`（D2への意図的な二重`DigitalInOut`）は複数オーナーの場合`CONFLICT`表示が優先され`MISMATCH`は出ない設計のため、今回のバグの影響を受けず正しく動作していた**——実機出力でも矛盾なし
- **再度の実機確認**: `Wire`のSDA/SCLの`MISMATCH`は解消を確認。しかし**CSピン（pin 31）に`*** CONFLICT ***`が再発**

### 実機再検証で発覚: 直前の`pin_mux()`修正が`chip_select`除外を打ち消していた、修正
上の`pin_mux()`修正を入れたことで、以前直したはずの`SPI::chip_select`の誤`CONFLICT`除外（`pin_registry_forget(&chip_select)`）が無効化されてしまっていた。

- **原因**: `SPI`のコンストラクタは`chip_select`構築直後に`pin_registry_forget(&chip_select)`を呼んでいたが、その**後**に`cs_manual_control(true)`（CSを手動GPIO制御に切り替えるための呼び出し、コンストラクタの一部として実行される）が`chip_select.pin_mux(...)`を呼んでいた。今回の`pin_mux()`修正により、この呼び出しが`chip_select`を**再登録**してしまい、直前の`forget()`が意味をなさなくなっていた——2つの正しい修正が組み合わさると壊れる、という典型的な相互作用のバグ
- **修正**: `pin_registry_forget(&chip_select)`を、コンストラクタ内で`chip_select`に対して`pin_mux()`を呼ぶ最後の箇所（`cs_manual_control(true)`）より**後**、コンストラクタの末尾に移動。「これ以降`chip_select.pin_mux()`を呼ぶコードを足したら同じ問題が再発する」という注意コメントも追加
- 両ボードで`test_SPI1_MikroBus`・`MultiPeripheralDump`のコンパイル確認、全55サンプル×両ボード回帰スイープも新規失敗なし（既知の11件のみ）。push済み（`98840bb`）
- **再々の実機確認完了**: `MultiPeripheralDump`が全ピン`MISMATCH`/`CONFLICT`なしの正常表示に、`ConflictDemo`は引き続きPin 2で`CONFLICT`を正しく検出——**MUX期待値クロスチェック機能、実機検証完了**。`mcxPinState`のREADMEも更新（「実機未検証」を解消）

### `mcxPinState`: IBE/ODE/Pull情報の復元
ユーザーから、以前のモックアップ画像を示され「IBEの情報などはどうなった？」と指摘。最初のモックアップ設計にはIBE/ODE/Pull列が含まれていたが、実装段階でMUXだけのクロスチェックに絞った際、明示的に「削る」と決めた記憶もないまま単純に落ちていたと判明——ピン名表示の省略（意図的に決定済み）とは違い、こちらは決定なき欠落だった。

- **`pin_registry_read_mux()`を`pin_registry_read_pcr()`に置き換え**: 単なる`uint8_t`ではなく`PinPcrInfo{mux, ibe, ode, pull}`構造体を返す形に変更。`io.cpp`側で`PORT_PCR_IBE_MASK`/`ODE_MASK`/`PE_MASK`/`PS_MASK`をデコード。`ODE`は既存の`PORT_SetPinOpenDrain()`と同じ`#ifndef CPU_MCXC444VLH`ガードを踏襲
- **実装中に既存の別バグを発見（今回は未修正）**: `PORT_SetPinPullUpDown()`のドキュメントコメント（`enable`→PE、`logic`→PS）と実装（`enable`→PS、`logic`→PE、逆）が食い違っている。呼び出し側の実際の引数の組み合わせから判断すると、`INPUT_PULLDOWN`指定時に実際にはプル自体が無効化される可能性がある（`enable=1,logic=0`→書き込まれるのは`PS=1,PE=0`→PE=0なのでプル無効）。今回作業中に偶然見つけたもので、今回のスコープ外として修正はせず、読み取り側のコード中にコメントで記録するに留めた
- `mcxPinState`側`print()`を更新、`[ALTx IBE OD PD/PU]`の形でPCRの主要フラグを表示するように
- 両ボードで`MultiPeripheralDump`/`ConflictDemo`/`BasicPinDump`のコンパイル確認、全55サンプル×両ボード回帰スイープも新規失敗なし（既知の11件のみ）。`mcx-arduino-core`側push済み（`9738871`）、`mcxPinState`側もコミット済み（ローカルrepoのみ）
- **実機での検証完了、`PORT_SetPinPullUpDown()`の実バグを確認・即修正**: ユーザーの依頼で`PullModeCheck`（D4=`INPUT_PULLUP`、D5=`INPUT_PULLDOWN`）を新規作成し実機確認。結果、D4は正しく`PU`と表示された一方、**D5は`PD`も`PU`も付かず、プルが一切有効になっていないことが確定**——以前コードを読んで立てていた懸念が実機で裏付けられた。`PORT_SetPinPullUpDown()`の`enable`/`logic`引数とPE/PSフィールドの対応を、ドキュメントコメント通り（`enable`→PE、`logic`→PS）に修正。`PULLUP`は`enable=1,logic=1`という対称な組み合わせだったため偶然正しく動いていただけで、`PULLDOWN`（`enable=1,logic=0`）だけが実害を受けていた。両ボードでコンパイル確認、全55サンプル×両ボード回帰スイープも新規失敗なし（既知の11件のみ）。バイナリサイズは不変（フィールドの対応を入れ替えただけ）。push済み（`d099565`）。**修正後、`PullModeCheck`を再度実機確認——D4=`PU`、D5=`PD`と両方とも正しく表示され、修正を実証**

### 判明: 過去の実機検証（v0.2.1）はこのバグを見逃していた——原因はテストの甘さ
ユーザーから「これは実際のピンの出力にも影響してた？」と質問。実際に影響していた（診断表示だけでなく本物のPCRレジスタなので、プル抵抗が本当に有効にならない実害）と回答した上で、CLAUDE.md自身に「v0.2.1で`test_Wire_end_find_availForWrite_pullmodes.ino`を実機実行、`INPUT_PULLDOWN`/`INPUT_PULLUP`のフローティングピン読み取りを含め全項目OK」という記録が残っていることに気づき、矛盾を調査。

- **原因**: 該当テストは`pinMode(D4, INPUT_PULLDOWN); check(digitalRead(D4) == LOW)`——D4を配線なしでフローティングにしたまま、ただ`digitalRead()`の値を見るだけの検証だった。このチップのフローティング入力ピンは（リーク電流か寄生容量の影響で）たまたまLOWを読む性質があり、**プルダウンが全く効いていなくても偶然「OK」になる**構造だった。`INPUT_PULLDOWN`はv0.2.1での実装以来、今回直すまで一度も本当に機能していなかった可能性が高い
- **ユーザー指示で即座に検証コードを修正**: 既存の`D2-D3`ジャンパ（`OUTPUT_OPENDRAIN`検証で既に必須配線）を流用し、「D2をpush-pull OUTPUTとして意図的に逆方向へ強制駆動→Hi-Zへ解放→D3の内部プルが本当に引き戻すか」という、フローティングピンでは原理的に再現不可能な検証に置き換えた。これにより`D4`（配線なしの独立ピン）が不要になり、配線要件からも削除
- `OUTPUT_OPENDRAIN`検証セクションはこの新しい厳密なプルダウン/プルアップ検証の**直後**に配置し直し、「D3のプルモードは直前で本物と実証済みなので、open-drain側の観測用ツールとして信頼できる」という構造に整理
- 実機環境にない外部ライブラリ`P3T1755.h`依存のため直接コンパイルできず、一時的なスタブライブラリ（`/tmp/stublib/P3T1755/`）を作って構文面のみ検証（他のP3T1755依存サンプルと同じ既知の制約）、両ボードで成功確認。全55サンプル×両ボード回帰スイープも新規失敗なし（既知の11件のみ、このサンプル自身のP3T1755.h欠落による失敗も含めて想定通り）。push済み（`5d2b6c3`）
- **実機での最終確認完了**: ユーザーがD0-D1・D2-D3のジャンパを配線した実機で`test_Wire_end_find_availForWrite_pullmodes.ino`を実行。新設した2件（`INPUT_PULLDOWN pulls the line back low after an external HIGH drive releases`／`INPUT_PULLUP pulls the line back high after an external LOW drive releases`）を含む全16項目が`OK`。`PORT_SetPinPullUpDown()`修正・新テスト設計とも実機で実証完了

### 「ピン競合チェックリスト」再開、mcxPinStateで発見: I3CのSDA/SCLが`I2C::_sda`/`_scl`をシャドウイングしていた設計上の欠陥（修正・実機検証済み）
ユーザーから「ではピン競合のチェックリストの作業に戻る」と依頼、`AskUserQuestion`で「mcxPinStateを使って他の例もチェック」を選択。mcx-arduino-core自身の`test_combined_peripherals.ino`が使うペリフェラル一式（`Wire1`/`analogRead`/`analogWrite`/`tone`、A153のみ`Serial1`/`SPI1`も）を、外部ライブラリ`P3T1755.h`依存なしで再現する新規`mcxPinState`サンプル`examples/CombinedPeripheralsAudit/`を作成し、両ボードで実機確認を依頼したところ、両ボードともI3CのSDA/SCLピン（A153: Pin 6/7、N947: Pin 49/50）だけに`*** MISMATCH (wanted ALT0) ***`が新規発見された（実際のPCRレジスタは正しく`ALT10`——ハードウェア自体は正常、レジストリの期待値記録だけが食い違っていた）。

- **原因調査**: `i3c.cpp`の`I3C::I3C(...)`コンストラクタを精読。`I2C`クラスは`_sda`/`_scl`という`DigitalInOut`メンバを持つが、これは`private`。`I3C`は`: I2C(sda, scl, true)`で`no_hw=true`委譲するため、`I2C::I2C()`は`if (no_hw) return;`で早期リターンし、自身の`_scl.pin_mux(mux_setting); _sda.pin_mux(mux_setting);`（実ハードウェア設定）を一切実行しない。`I3C`はこの継承メンバに`private`のためアクセスできず、代わりに**同名のローカル**`DigitalInOut _sda(sda); DigitalInOut _scl(scl);`を新規宣言し、それらに対して`.pin_mux(kPORT_MuxAlt10)`/`.input_buffer(true)`を呼んでいた——C++の名前シャドウイングそのもの
- **なぜハードウェアは正常に動いていたか**: PORT_PCRは物理ピン単位のレジスタでC++オブジェクト単位ではないため、ローカルの使い捨てオブジェクトが実行した`.pin_mux()`/`.input_buffer()`は正しく実ピンに反映される。そのため今回の全セッションで実施したI3Cの広範な実機検証（A153でのSETDASA/RSTDAA、Serial1競合修正後のN947等）はすべて正しく動作していた——**電気的・機能的なバグではなかった**
- **実害**: ローカルの使い捨てオブジェクトは`DigitalInOut`自身のフック（フェーズ1実装）により一瞬`pin_registry_note(..., wanted_mux=ALT10)`で登録されるが、コンストラクタ終了時に破棄され`pin_registry_forget()`される。一方、継承された**永続的な**`I2C::_sda`/`_scl`（コンストラクタの初期化子リストで構築済み、生きている間ずっと存在）は、構築時の`wanted_mux=0`のまま一度も更新されず、これが`mcxPinState`のレジストリに残り続けてMISMATCHとして検出されていた——設計上の欠陥（無駄な使い捨てオブジェクトの生成、継承メンバの空アクセス不能）が、たまたま新設したツールによって可視化された形
- **修正**: `i2c.h`で`_sda`/`_scl`を`private`から`protected`に変更（`I3C`が本物の継承メンバへ直接アクセスできるように）。`i3c.cpp`のコンストラクタからローカル`DigitalInOut _sda(sda); DigitalInOut _scl(scl);`宣言を削除し、継承された`_sda`/`_scl`に直接`.pin_mux()`/`.input_buffer()`を呼ぶよう変更。副次的に、無駄な2つの使い捨てオブジェクトの構築・破棄も無くなった
- 両ボードで`r01lib_I3C.ino`・`hello_world`・`CombinedPeripheralsAudit`のコンパイル確認、全55サンプル×両ボード回帰スイープも新規失敗なし（既知の11件のみ）
- **実機確認完了**: ユーザーがA153・N947両方で`CombinedPeripheralsAudit`を再実行、両ボードとも`*** CONFLICT ***`/`*** MISMATCH ***`が完全に消えたことを確認（I3CのSDA/SCLは`[ALT10 IBE]: GPIO`のみと正しく表示）

### `mcxPinState`: ピン番号を物理名（P1_17等）・Arduino別名（D2等）で表示
ユーザーから「やはりP1_17やD2のような表示がほしい」と依頼。raw pin番号のままでは読みにくいという指摘。設計を検討し、以下の分担で実装:

- **物理名（`P1_17`）— `mcx-arduino-core`側に実装**: `io.h`のenum定義は各ポート内で歯抜け（未配線ピンは単に列挙から省かれる）のため、raw pin値から算術的に物理名を導出できず、本来なら文字列テーブルが必要になる（N947は121エントリ、A153は52エントリ）。ただし`io.cpp`は既に`pins[]`（raw_pin→`{port, pin番号}`）というテーブルを`pin_registry_read_pcr()`用に持っていたため、新規`pin_registry_pin_name()`はこの既存データから`snprintf("P%d_%lu", ...)`でその場生成するだけにし、追加の文字列データは一切持たせなかった。実測コスト: `CombinedPeripheralsAudit`で+92B（A153）/+100B（N947）、`PinState`未使用時（`hello_world`）は完全にゼロ
- **Arduino別名（`D2`/`MB_SDA`等）— `mcxPinState`側に実装**: ユーザーから「サイズを大きくしたくないので別名テーブルは`mcx-arduino-core`に持ちたくない。`mcx-arduino-core`のデータを元にライブラリ側に持たせられないか」と方針の指定があった。`arduino_io.h`が既に持つ`arduino_pin_by_number[]`（`ArduinoPinNum`enum値→raw pin値の変換テーブル、Arduinoリナンバリング機構自体のために元から存在する）に着目——これを`<Arduino.h>`経由でそのまま参照すれば、**値は`mcx-arduino-core`自身の定義から取得**でき、ズレが原理的に起こらない。`mcxPinState`側で用意するのは名前の文字列リスト（`arduino_io.h`の配列と同じ順序で`"D0","D1",...,"PWM5"`）だけとし、`static_assert(sizeof(ALIAS_NAMES)/sizeof(...) == sizeof(arduino_pin_by_number)/sizeof(...), ...)`で項目数の食い違い（別名の追加・削除漏れ）をコンパイル時に検出——リリースのたびの手動突き合わせは、`static_assert`では拾えない稀な「同じ項目数のまま順序だけ入れ替わる」ケースの保険という位置づけに縮小できた
- 実測コスト（別名テーブル分、`mcx-arduino-core`側は無変更）: `CombinedPeripheralsAudit`で追加+876B（A153）/+868B（N947）、物理名分と合わせて合計+968B（両ボードとも同一——固定54エントリの同一文字列データのため）。`PinState`未使用ビルドへの影響は引き続きゼロ
- 両ボードで`hello_world`（無変化を確認）・`CombinedPeripheralsAudit`のコンパイル確認、全55サンプル×両ボード回帰スイープも新規失敗なし（既知の11件のみ、並列化した`xargs -P 4`版で実施——逐次実行より大幅に高速）
- **実機確認完了**: ユーザーがA153・N947両方で`CombinedPeripheralsAudit`を再実行、`Pin P0_29 (D2)`のような物理名＋別名表示を確認。`Serial`（USBTX/USBRX）には別名が付かない（`ArduinoPinNum`に含まれないピンのため）ことも含め正しい挙動

### `mcxPinState`: 表示を「named pinsテーブル + Peripheral instance stateテーブル」の2段構成に刷新
ユーザーから初期モックアップ（セッション序盤で提示した2テーブル構成のイメージ）を再度示され「このフォーマットにできる？」と依頼。4つの要素（1. 全named pin列挙、2. 同一物理ピンの複数別名グルーピング、3. Peripheral instance stateテーブル、4. CONFLICT時の自然言語説明）に分解して提示し、ユーザーが「まず1・2だけ」→動作確認後「2番で」（3番の実装方針として、`mcx-arduino-core`側は変更せず`mcxPinState`側だけでピン存在チェックにより`begun()?`を推定する方式）と段階的に進行。4番は未着手のまま。

- **1・2（全named pin列挙＋グルーピング）**: `print()`を全面刷新。従来の「現在クレームされているピンだけを1行ずつ列挙」する方式から、`ALIAS_NAMES`/`arduino_pin_by_number[]`にある名前付きピン全部（未クレームでも`-`表示）を対象にする表形式に変更。同一物理ピンを指す複数の別名（`D10, SPI_CS, ARD_CS`等）は1行にカンマ結合してグルーピング
- **実機で発見: `DISABLED_PIN`（raw pin=0）が無関係な複数別名を1行にまとめてしまう誤表示**: N947の`A0`/`A1`/`MB_AN`（いずれも未配線のため`io.h`の`DISABLED_PIN`センチネル値0に揃って割り当てられている）が「同じ物理ピンを共有している」かのように1行にグルーピングされ、`Pin ?0`という紛らわしい表示になっていた。`AskUserQuestion`で対応方針をユーザーに確認し「テーブルから除外」を選択——raw_pin==0の別名はテーブルから丸ごと除外するよう修正
- **3（Peripheral instance stateテーブル）**: 新規`KNOWN_INSTANCES`テーブル（`Wire`/`Wire1`/`Wire2`(N947のみ)/`SPI`/`SPI1`/`Serial`/`Serial1`、各々が使う既知ピンを保持）を`mcxPinState`側に新設。各インスタンスの`begun()?`は、そのインスタンスの既知ピンが現在レジストリに（正しいオーナーとして）登録されているかで推定——`mcx-arduino-core`側は無変更。既知ピンの値自体は`arduino_pin_by_number[]`・`I2C_SDA`等の固定値マクロから取得するため値のドリフトはなく、`Wire2`/`Serial1`の存在有無・ピン差異はボードごとに`#if defined(FRDM_MCXA153)`/`#elif defined(FRDM_MCXN947)`で分岐
- **実機で発見: `SPI`が`tone()`のD13使用を誤って「SPIの一部が生きている」と判定するバグ（PARTIAL誤表示）**: `SPI`のデフォルトSCLKピンはD13の物理ピンと同一だが、このサンプルの`tone(BUZZER_PIN=D13, ...)`が同じピンをGPIOとして掴んでいるだけなのに、「そのピンに何らかのオーナーが存在するか」だけを見る初期実装では区別できず`SPI: PARTIAL`と誤表示されていた。オーナー名（`SPI`/`Serial`はクラス単位で固有のラベル、`Wire`系はDigitalInOut由来で常に`"GPIO"`）に加えて`wanted_mux != 0`（ALT0=プレーンGPIOではないこと）も条件に加える`owned_by()`ヘルパーを新設して修正——`Wire`系の"GPIO"ラベルの曖昧さは、素の`pinMode()`では`wanted_mux`が常に0のまま（`DigitalInOut`のデフォルト登録）だが、I2C/I3Cの`begin()`は実際に非ゼロの周辺機能ALTへ再ムクスするため、この条件で正しく区別できる
- 実測コスト（item3分、item1+2ベースラインとの差分）: `CombinedPeripheralsAudit`で+720B（A153）/+748B（N947）。`hello_world`は引き続き無変化
- 両ボードで`hello_world`・全既存`mcxPinState`サンプル（`BasicPinDump`/`MultiPeripheralDump`/`ConflictDemo`/`PullModeCheck`）・`CombinedPeripheralsAudit`のコンパイル確認、いずれも回帰なし
- **実機確認完了**: ユーザーがA153・N947両方で`CombinedPeripheralsAudit`を再実行。`DISABLED_PIN`グループの除外・`Peripheral instance state`テーブルの`begun()?`/`Holds pins`/`Status`（`SPI`の誤`PARTIAL`解消含む）とも正しく表示されることを確認

### `MCX_ARDUINO_CORE_VERSION`系マクロを新設（`mcxPinState`のテーブル整合チェック用）
ユーザーから「今のmcx-arduino-coreにリリース番号を確認できるマクロはあるか」と質問。既存の`ARDUINO`（Arduino IDE本体のAPIバージョン、固定値10819）・`ARDUINO_ARCH_MCX`・`ARDUINO_FRDM_MCXA153`/`ARDUINO_FRDM_MCXN947`はいずれもこのパッケージ自身のリリース番号（`platform.txt`の`version=`）を反映しないと回答。「他のBSPではどのようなマクロが使われる？」と問われ、`gh api`で実際に確認（推測に頼らず一次情報で検証）:
- **ESP32**（`arduino-esp32`、`cores/esp32/esp_arduino_version.h`）: `ESP_ARDUINO_VERSION_MAJOR`/`_MINOR`/`_PATCH`＋`ESP_ARDUINO_VERSION_VAL(major,minor,patch)`（3つを1つの整数にビットパック）＋結合マクロ`ESP_ARDUINO_VERSION`＋文字列版`ESP_ARDUINO_VERSION_STR`、という作り込まれた構成
- **ESP8266**（`esp8266/Arduino`、`cores/esp8266/core_version.h`）: `ARDUINO_ESP8266_MAJOR`/`_MINOR`/`_REVISION`のみ、結合・比較用マクロなしのより簡素な構成
- **STM32duino**（`Arduino_Core_STM32`）: 該当マクロが**存在しない**ことを確認（`platform.txt`に`version=`はあるが、そこから生成されるマクロは無し）。ArduinoCore-renesas/samdも同様に専用マクロ見当たらず——「バージョンマクロを持つコア」自体が少数派

「ESPのようにmajor/minor/patchに分けるメリットは？」との質問に、プリプロセッサの`#if`は整数定数式しか評価できないため文字列マクロでは大小比較ができないこと、ビットパックする理由は3値タプル比較の連鎖条件を避けるためであることを説明。ただし「現状mcx-arduino-core自身のバージョンを見て分岐するような外部ライブラリ連携は想定されていない、将来への投資」と留保も伝えた。

ユーザーから「`mcxPinState`ライブラリのため（`ALIAS_NAMES`/`KNOWN_INSTANCES`テーブルとの整合確認用）に用意しておきたい」と具体的な用途の指定があり、ESP32方式（MAJOR/MINOR/PATCH＋`_VAL()`＋結合＋文字列）で実装に着手。

- **新規ファイル**: `cores/arduino/arduino_api/mcx_arduino_core_version.h`。ESP32の`esp_arduino_version.h`と同じ構成（設計パターンの参考であってコードのコピーではない——`String`/`Print`/`Stream`実装時に確立した同じ判断基準）
- **`platform.txt`**: `version=0.4.0`の直後に`version.major=0`/`version.minor=4`/`version.patch=0`を追加（`{version}`をドット分割する手段がplatform.txtの変数展開に無いため、手動で並べて保守——今後のリリースで`version=`を更新する際にこの3行も一緒に更新する運用が必要）。`compiler.defines`に`-DMCX_ARDUINO_CORE_VERSION_MAJOR={version.major}`等を追加し、`Arduino.h`冒頭で新規ヘッダをinclude
- 実機確認用に一時テストスケッチ（`static_assert`でMAJOR/MINOR/PATCH各値・`VAL()`のビットパック結果・大小比較演算子・文字列マクロの型を検証）を作成し両ボードでコンパイル確認、`--verbose`ビルドで実際の`-D`展開値も確認してから削除。`hello_world`のサイズは完全に無変化（プリプロセッサマクロのみのため、未使用なら本当にゼロコスト）を確認。全55サンプル×両ボード回帰スイープも新規失敗なし（既知の11件のみ）
- `API_COMPATIBILITY.md`・`CHANGELOG.md`の`[Unreleased]`セクションに追記

### 標準的なピン/ボードマクロ4種を追加（`NUM_DIGITAL_PINS`/`NUM_ANALOG_INPUTS`/`digitalPinHasPWM`/`PIN_WIRE_*`・`PIN_SPI_*`）
ユーザーから「他に持たせておくと良いマクロを提案して」と依頼。`gh api`でAVR公式コア（`pins_arduino.h`）・SAMD公式コア（`variant.h`）を実際に確認したところ（推測に頼らず一次情報で検証）、両コアとも`NUM_DIGITAL_PINS`/`NUM_ANALOG_INPUTS`/`digitalPinHasPWM(p)`/`PIN_WIRE_SDA`等の標準的な慣習を持つが、`mcx-arduino-core`には1件も存在しないと確認。Issue #1/#3と同じ「サードパーティライブラリ互換性」カテゴリの実利があるものとして提案し、ユーザーが採用（`HAS_WIRE2`のようなボード機能フラグ案は「そのようなボードが出てきた時に考える」と保留）。

- 「マクロ定義はコストを意識する必要があるか」との質問に、プリプロセッサ定数マクロは未使用なら実行バイナリに一切残らない（`MCX_ARDUINO_CORE_VERSION`系で実証済み）ため、優先度分けはコストではなく「標準的で確実に有用」対「既存マクロと役割が被る」という価値判断だったと説明
- 「`HAS_WIRE2`があるなら`Serial`/`SPI`にも要る？」との質問には、`Wire2`が特別な理由（A153では**シンボル自体が存在せず**無条件参照でコンパイルが通らない）を説明——`Serial`/`Serial1`/`SPI`/`SPI1`/`Wire`/`Wire1`は現行両ボードともシンボルが存在するため、今`HAS_*`を足しても常に`1`で無意味、CLAUDE.mdの既存方針（仮定の将来要件のために先回りしない）にも反すると回答し、ユーザーが同意
- **実装**（`arduino_io.h`、`MOSI`/`MISO`/`SCK`のすぐ下——Issue #1と同じ場所）:
  - `NUM_DIGITAL_PINS=16`（D0-D13, D18, D19。`ArduinoPinNum`は両ボード共有の単一enumなので値も共通）
  - `NUM_ANALOG_INPUTS`は`#if defined(FRDM_MCXA153)`で`6`、`#elif defined(FRDM_MCXN947)`で`4`（N947はA0/A1が`DISABLED_PIN`のため実際に動くチャンネル数のみを正直に報告——「A0起点で`NUM_ANALOG_INPUTS`個ループ」という定番イディオムはN947ではA0自体が動かないため結局破綻するが、少なくとも「6と嘘をつく」よりは正しい情報だとコメントに明記）
  - `digitalPinHasPWM(p)`は`(p) >= PWM0 && (p) <= PWM5`という単純な範囲チェック（PWM対応ピンはD-pinとは別名前空間の専用ピンのため、ボード分岐不要で両ボード共通の1マクロで済む）
  - `PIN_WIRE_SDA`/`PIN_WIRE_SCL`→`I2C_SDA`/`I2C_SCL`、`PIN_SPI_SS`/`PIN_SPI_MOSI`/`PIN_SPI_MISO`/`PIN_SPI_SCK`→`ARD_CS`/`ARD_MOSI`/`ARD_MISO`/`ARD_SCK`の単純エイリアス
- 実機確認用に一時テストスケッチ（`static_assert`で`NUM_DIGITAL_PINS`・`PIN_WIRE_*`/`PIN_SPI_*`の値一致・`digitalPinHasPWM(PWM0/PWM5)`が真かつ`digitalPinHasPWM(D13/A0)`が偽・ボード別`NUM_ANALOG_INPUTS`を検証）を作成し両ボードでコンパイル確認してから削除。`hello_world`のサイズは完全に無変化を確認。全55サンプル×両ボード回帰スイープも新規失敗なし（既知の11件のみ）
- `API_COMPATIBILITY.md`・`CHANGELOG.md`の`[Unreleased]`セクションに追記

### `SERIAL_PORT_MONITOR`/`SERIAL_PORT_HARDWARE`/`SERIAL_PORT_HARDWARE_OPEN`を追加
ユーザーから「他に0.4.0で入れておいた方がいいものは？」と続けて依頼。`gh api`でAVR・SAMD両公式コアの`pins_arduino.h`/`variant.h`をさらに確認し、`SERIAL_PORT_MONITOR`/`SERIAL_PORT_HARDWARE`/`SERIAL_PORT_HARDWARE_OPEN`（GPS/Bridge系ライブラリ・サンプルが慣習的に参照する「モニター用」「衝突しない予備のハードウェアシリアル」の役割エイリアス）が両コアにあり`mcx-arduino-core`には無いと確認、提案してユーザーが採用。`SERIAL_PORT_USBVIRTUAL`（SAMDのネイティブUSB CDC向け慣習、このボードの`Serial`は外付けUSB-CDCブリッジチップ経由のハードウェアUARTで該当しない——AVR側の非ネイティブUSBボードも同じ理由で未定義）は意図的に対象外とした

- `arduino_serial.h`（`extern SerialClass Serial1;`の直後）に`SERIAL_PORT_MONITOR=Serial`/`SERIAL_PORT_HARDWARE=Serial1`/`SERIAL_PORT_HARDWARE_OPEN=Serial1`を追加。グローバル変数へのマクロエイリアスなので`arduino_io.h`（ピンマクロ専用）ではなくこちらに配置
- 実機確認用の一時テストスケッチ（`SERIAL_PORT_MONITOR.begin()`/`SERIAL_PORT_HARDWARE.begin()`呼び出し＋`static_assert(&SERIAL_PORT_MONITOR==&Serial, ...)`等でアドレス一致を検証）を作成し両ボードでコンパイル確認してから削除。`hello_world`のサイズは完全に無変化、全55サンプル×両ボード回帰スイープも新規失敗なし（既知の11件のみ）
- `API_COMPATIBILITY.md`・`CHANGELOG.md`の`[Unreleased]`セクションに追記

### ドキュメントのルート直下配置についての方針確認、`docs/`配下に上級者向けガイド3本を新設
ユーザーから「repoルートに.mdファイルが多いが見やすいか？チュートリアルを`docs/`配下に移すべきか」と質問。過去に`PIN_MAPPING_A153.md`/`PIN_MAPPING_N947.md`を分割した際「`variants/`配下のような深い場所は見つけにくいのでルート直下に置く」と決めた前例があり、それと逆方向の提案になると指摘——既存5点（README/TUTORIAL/CHANGELOG/API_COMPATIBILITY/PIN_MAPPING）は現状維持を推奨し、ユーザーも同意

続けてユーザーから「チュートリアルのアドバンスト版（MCUXpresso-SDK速度チューニング、Arduino API非対応のI3Cをr01libクラスで実行、mcxPinStateの使い方）を作りたい、これらは`docs/`配下がいいのでは」と提案。今度は「上級者向け・低頻度アクセスの補足資料」という性質の違い（`docs/api/`のDoxygen出力という前例も既にある）から、前回の判断と矛盾しないと回答し合意——「基本５点はルート直下、上級者向け補足は`docs/`」という切り分けを確立

- **`docs/advanced_sdk_tuning.md`**: 既存の`test_GPIO_toggle_speed_SDK_API`サンプルと、CLAUDE.mdに記録済みの実測ベンチマーク（A153: digitalWrite 784.7ns vs SDK直接22.9ns、34.23倍高速化／N947: 488.8ns vs 14.67ns、33.32倍）を基に作成。ループアンロールの必要性の説明も含む
- **`docs/advanced_r01lib_i3c.md`**: `examples/Arduino_incompatible_API/r01lib_I3C/r01lib_I3C.ino`（このセッション全体で何度も実機バグを見つけ・直してきた実績のあるサンプル）を基に、`i3c.h`の実APIを直接確認しながら作成。CCCコマンド一覧表、`NO_STOP`によるリピートスタート、`int main(void)`直接定義（weak `main()`の仕組み）、`Serial.printf()`がr01lib独自メソッドである点などを解説。N947でのSerial1/Wire1ピン共有の注意も明記
- **`docs/mcxpinstate_guide.md`**: 作成前に「`mcxPinState`がまだGitHubにpushされていない」ことに気づきユーザーに確認、`AskUserQuestion`で「今pushする」を選択。`LICENSE`（MIT、`mcx-arduino-core`と同一文面）・`.gitignore`（`.DS_Store`）を新規追加し、`library.properties`に`license=MIT`を追記してから`gh repo create teddokano/mcxPinState --public --source=. --push`で公開: https://github.com/teddokano/mcxPinState 。ガイド執筆中に`mcxPinState`側の3サンプル（`ConflictDemo`/`MultiPeripheralDump`/`CombinedPeripheralsAudit`）のコメントが、`print()`をテーブル形式に刷新する前の古い`"*** CONFLICT ***"`インライン表記のまま陳腐化していたのを発見・修正（コメントのみ、機能に影響なし）——`mcxPinState`側もコミット・push済み
- 3本とも`README.md`冒頭・`TUTORIAL.md`/`TUTORIAL.ja.md`の「Where to go next」セクションからリンク

### `README.ja.md`を新設
ユーザーから「`docs/`配下の3ガイドは日本語版を用意するか、それとも自動翻訳の普及に期待して英語のみにするか」と質問。`TUTORIAL.md`だけが意図的にバイリンガル（他のCHANGELOG/API_COMPATIBILITY/PIN_MAPPING_*は英語のみ）という既存の使い分けと、上級者向け・低頻度参照という3ガイドの性質、`TUTORIAL.ja.md`の同期漏れが過去に複数回発生した実績（このCLAUDE.md記載）を踏まえ、英語のみを推奨しユーザーも同意

続けてユーザーから「`docs/`内で一部だけ日本語版があるのはユーザーに理由が伝わりにくいので避けたい。ただし`README.md`はチュートリアル以前の最初の接点なので日本語版があってもよいのでは」と提案。実際`README.md`は`TUTORIAL.md`よりさらに手前の接点であり、`TUTORIAL.ja.md`と同じパターン（冒頭に日本語版へのリンク）を踏襲すれば同期の手間も`TUTORIAL.ja.md`ほど大きくないと回答し、「最初の接点（README/TUTORIAL）はバイリンガル、それ以降の参照系（CHANGELOG/API_COMPATIBILITY/PIN_MAPPING/docs/配下）は英語のみ」という一本の方針で合意——ユーザーが作成を依頼

- `README.ja.md`を新規作成（英語版と全10見出し1:1対応するよう翻訳、`TUTORIAL.ja.md`と同じ「English version → README.md」リンクを冒頭に配置）。`README.md`側にも「日本語版はこちら → README.ja.md」を追加し相互リンク
- 参照リンク先（`docs/api/`・`API_COMPATIBILITY.md`・`PIN_MAPPING_*.md`・`CHANGELOG.md`・`docs/advanced_*.md`等）は方針通り英語版のまま、日本語版からもそのまま参照する形にした

### 「他にリリース前に整備しておいた方がいいものは？」チェック → `docs/api/`再生成・Doxygenコメント2件の実修正
ユーザーから改めてリリース前の点検依頼。`git status`（クリーン）・GitHub Issues（オープンなし）・`TODO`/`FIXME`/`XXX`（ベンダーSDK内のみ、自コードには無し）・`LICENSE`のパス参照（現行構成と一致）は問題なしと確認した一方、`docs/api/index.html`のタイムスタンプ（2026-08-20）がこのセッション中に追加した`pin_registry.h`/`mcx_arduino_core_version.h`・I2C/I3Cの`protected`メンバ化・新規マクロ群より古く、生成済みDoxygen出力が実ソースに対して陳腐化していると判明——確立済みの運用（「リリース前に`doxygen Doxyfile`を実行して`docs/api/`を最新化」）をここで実施

- 再生成時に実際のDoxygenコメント不備2件を発見・修正（`WARNINGS=NO`設定下でも`WARN_IF_DOC_ERROR`系の警告は別枠で出ることを確認）:
  - `mcx_arduino_core_version.h`自身のファイルコメント内にあるコード例（`#if MCX_ARDUINO_CORE_VERSION >= ...` / `#endif`）と`io.h`の地の文中の「`#defines`below it」という言及が、Doxygenのautolink機能に`#if`/`#endif`/`defines`という名前のシンボルへのリンク要求と誤解釈されていた。前者は`@code`/`@endcode`で囲み、後者は`\#defines`とバックスラッシュエスケープして解消
  - `AnalogIn.cpp/h`・`PwmOut.cpp/h`・`Serial.h`（5周目のDoxygen整備セッション由来）が`@license MIT`という**実在しないDoxygenコマンド**を使っていた（正しくは`@copyright`）。全5箇所を`@copyright MIT License`に置換
- `doxygen Doxyfile`が警告ゼロで完走することを確認してから最終生成。コメントのみの変更のため`hello_world`のサイズは無変化、全55サンプル×両ボード回帰スイープも新規失敗なし（既知の11件のみ）

### 実機バグ発見・修正: N947のデフォルト`SPI`が要求クロックを大幅に下回る実クロックで動作（実機確認済み）
ユーザーが実機での基本動作確認中、`/Users/tedd/dev/Arduino/libraries/Waveshare_TFT_Touch/examples/`の全サンプル（LCD＋タッチ）がN947でだけ「非常に遅い」と報告（A153は問題なし）。ロジアナで実際にSCKを測定してもらったところ、**N947は約31kHz、A153は約24MHz**（`ST7789`ドライバのデフォルト`SPISettings`要求値と一致）と判明——2桁以上の差。

- **原因調査**: `mcu.cpp`を確認したところ、N947のデフォルト`SPI`（Flexcomm1経由のLPSPI1）は`kFRO12M_to_FLEXCOMM1`（12MHz固定オシレータ）にアタッチされたままだった。SPIは物理的にソースクロックの半分程度を超える速度を出せないため、12MHzソースから24MHz要求は本来不可能——測定された31kHzは、要求値に遠く及ばない場合の分周探索が異常な（ほぼ最大分周の）値にフォールバックしていた結果と考えられる
- A153の同等の`SPI`（LPSPI1）がこの問題を持たない理由も特定: A153の`clock_config.c`（`BOARD_InitBootClocks()`経由で呼ばれる）が、`mcu.cpp`の初期`FRO12M`アタッチを**後から`FRO_HF_DIV`（48MHz）へ上書き**していた。N947の`clock_config.c`はFlexComm1のクロックに一切触れておらず、`mcu.cpp`の`FRO12M`設定がそのまま残っていたことが非対称の原因。N947のSDKにも同じ48MHzソースへの選択肢（`kFRO_HF_DIV_to_FLEXCOMM1`）自体は存在していた（`BOARD_BootClockPLL150M()`が`CLOCK_SetupFROHFClocking(48000000U)`でFRO_HFを48MHzに設定済み）
- **修正**: N947の`mcu.cpp`でSPIのクロックアタッチを`kFRO12M_to_FLEXCOMM1`→`kFRO_HF_DIV_to_FLEXCOMM1`に変更（A153と同じ48MHz系統）。純粋なクロックMUX定数の変更のためコードサイズは無変化、両ボードの回帰スイープも新規失敗なし
- **実機確認完了**: ユーザーが再フラッシュし「問題ない動作となった」と確認
- **未検証の関連課題（今回は対象外）**: `SPI1`（MikroBusのFlexComm6）も`clock_config.c`が一切触れておらず、`mcu.cpp`は`kFRO12M_to_FLEXCOMM6`のまま——同じ非対称パターンが潜在している可能性が高いが、今回のバグ報告は既定の`SPI`のみだったため未修正・未実測のまま。`SPI1`を高速用途で使う場面が出てきたら要確認

### 実機バグ発見・修正: `test_Analog_read_write`がN947でSOS（A0がDISABLED_PIN）
ユーザーが実機の基本動作確認を継続中、`test_Analog_read_write`がA153ではOKだがN947ではSOSパニックになると報告。調べたところ`analogRead(A0)`を使っており、A0はA153では有効（`AnalogIn`対応範囲A0-A3）だがN947では未配線の`DISABLED_PIN`（対応範囲A2-A5）——`AnalogIn`自身のピン検証`panic()`が発火していた。`mcx-arduino-core`本体のバグではなく、ボード対応が追いついていない古いA153限定サンプルが原因。

- A153・N947の対応範囲の共通部分`A2`に変更（ボード分岐不要、両対応範囲に含まれるため）。両ボードでコンパイル確認・全55サンプル回帰スイープ新規失敗なし
- **実機確認完了**: ユーザーが再フラッシュし「問題ない動作となった」と確認
- **横展開**: 以前のリリース前チェックで同じ「3本セット」として発見されていた`test_analog_resolution_and_misc`（`test_PWM_pin_identify`と並んで、当時はPWM0命名衝突でN947コンパイル不可だったが、その後の命名統一で今はコンパイルは通る）も同一パターンで`analogRead(A0)`を使っており、実行時に同じSOSが起きるはずと判断——ユーザーからの報告を待たず先回りして同じ`A2`への変更で修正。`test_PWM_pin_identify`は`PWM0`-`PWM5`のみ使用（両ボード対応済み）でこの種のクラッシュはないため対象外（Serial出力の物理ピンラベルがA153限定の値のままという軽微な表示上の不正確さはあるが、クラッシュしないので今回は据え置き）

### 実機バグ発見・修正: `delayMicroseconds()`/`delay()`が系統的に約26〜28%長く待機（`SDK_DELAY_USE_DWT`未定義）
ユーザーが`test_delayMicroseconds`を実機で確認したところ、A153・N947とも要求値に対し系統的な超過を報告（例: 要求1000us→実測1278us(A153)/1265us(N947)、要求10000us→実測12582us/12557us——いずれも比率にして約26〜28%）。「DWTがちゃんとdefineされてる？」との指摘があり、実際に`wait()`（`delayMicroseconds()`/`delay()`双方の実体）が呼ぶMCUXpresso SDKの`SDK_DelayAtLeastUs()`のソースを確認したところ、DWTサイクルカウンタを使う精密パスは`SDK_DELAY_USE_DWT`マクロが定義されている場合のみ有効で、未定義時は「1ループ4サイクル」という決め打ちの汎用ソフトウェアループにフォールバックする設計だと判明——このプロジェクトは`SDK_DELAY_USE_DWT`を一度も定義しておらず、常に不正確な汎用フォールバック経路を通っていた。DWT自体はこのプロジェクトの`micros()`/`millis()`が既に前提として有効化・使用しているのと同じ`DWT->CYCCNT`レジスタで、`MSDK_EnableCpuCycleCounter()`は多重呼び出しに対して安全（既に有効なら何もしない）と確認済み

- **修正**: `platform.txt`の`compiler.defines`に`-DSDK_DELAY_USE_DWT`を追加（全ビルド共通、チップ/ボード固有の変更ではない）。両ボードでコンパイル確認、`hello_world`は+156バイト（ソフトウェアループの代わりにDWTコードパスがリンクされる分、想定内）、全55サンプル×両ボード回帰スイープも新規失敗なし
- 副次的に`delay()`も内部で同じ`wait()`を呼んでいるため、`delayMicroseconds()`よりもはるかに広く使われている`delay()`の精度も同時に改善されることを確認
- **実機確認完了**: ユーザーが`test_delayMicroseconds`を再実行し、要求1000us→実測1013us（誤差1.3%）、要求10000us→実測10015us（誤差0.15%）と、修正前（26〜28%誤差）から劇的に改善したことを確認。小さい要求値（10us→23us）に残る誤差は関数呼び出し自体の固定オーバーヘッドで正常範囲

### `test_PROGMEM_F_ARDUINO_macros`がN947で常にFAILしていた問題の修正
ユーザーから「`test_PROGMEM_F_ARDUINO_macros`にN947の項がない」と指摘。ボード識別マクロのチェックが`ARDUINO_FRDM_MCXA153`のみを見ており、N947でビルドすると（実際には`ARDUINO_FRDM_MCXN947`が正しく定義されているにも関わらず）この項目が必ずFAILになる作りだった——これも古いA153限定サンプルが未更新のまま残っていたパターン。`#if defined(ARDUINO_FRDM_MCXA153) #elif defined(ARDUINO_FRDM_MCXN947)`でボード分岐するよう修正、両ボードでコンパイル確認・回帰スイープ新規失敗なし。同種の問題が他に残っていないか全examples横断で確認（`ARDUINO_FRDM_MCXA153`の無条件参照・`analogRead(A0/A1)`の直書きとも、他に該当なし）

### 副産物: `test_Print_Stream_hierarchy`の一時的な実機FAILは配線ミスと判明
ユーザーから`test_Print_Stream_hierarchy`実行結果で`Stream& polymorphism`・`Stream::parseInt()`の2項目がFAILしたと報告。両方とも`Serial1`ループバック（D0-D1ジャンパ必須、ヘッダコメントに明記済み）に依存する項目だったため配線を確認してもらったところ「ピンを間違っていた」と判明——`mcx-arduino-core`側のバグではなく、修正不要と確定

### 実機検証まとめ: 19本のサンプルで動作確認完了
上記の一連の修正（N947 SPIクロック、`delayMicroseconds`のDWT化、analogRead関連のSOSパニック2件、`ARDUINO_FRDM_MCXN947`マクロチェック）を踏まえ、ユーザーが以下19本のサンプルで実機動作に問題がないことを確認（`test_analogRead_precision_N947`はN947専用、他は両ボードまたは該当ボードで確認）:
`~/dev/Arduino/libraries/Waveshare_TFT_Touch/examples/SDBitmapViewer/`、`hello_world`、`onboard_temperature_sensor`、`test_Interrupt_SW2`、`test_analogWrite_all_channels`、`test_Analog_read_write`、`test_analogRead_precision_N947`、`test_delayMicroseconds`、`test_combined_peripherals`、`test_detachInterrupt`、`test_digitalWrite_all_pins`、`test_digitalWrite_analog_pins`、`test_digitalWrite_mikrobus_pins`、`test_math_constants`、`test_millis_micros`、`test_Print_Stream_hierarchy`、`test_PROGMEM_F_ARDUINO_macros`、`test_String_64bit`、`test_tone`、`test_Wire_LM75B`

### 実機バグ発見・修正: N947の`SPI1`（MikroBus）も要求クロックの半分で動作（実機確認済み）
続けてユーザーが`test_SPI1_MikroBus`を実機確認したところ、A153はSCLK 1MHzで正しいが、N947は500kHzと報告——直前に`SPI1`について「同じ非対称パターンが潜在している可能性が高い」とCLAUDE.mdに記録していた予測が的中。

- **原因**: デフォルト`SPI`と全く同じパターン。N947の`SPI1`（Flexcomm6経由のLPSPI6）も`clock_config.c`が一切触れておらず`kFRO12M_to_FLEXCOMM6`（12MHz）のまま——A153の同等の`SPI1`（LPSPI0）は`clock_config.c`が`LPSPI0`/`LPSPI1`両方を`FRO_HF_DIV`（48MHz）へ上書きしているため問題なし
- **修正**: `mcu.cpp`でN947のFlexComm6アタッチを`kFRO12M_to_FLEXCOMM6`→`kFRO_HF_DIV_to_FLEXCOMM6`に変更（デフォルト`SPI`と同じ48MHz系統）。純粋なクロックMUX定数の変更のためコードサイズは無変化、両ボードの回帰スイープも新規失敗なし。MikroBusのI2C（Flexcomm3、`Wire2`）は今回のバグ報告に含まれておらず、I2Cはタイミング要求がSPIより緩いため未確認・未修正のまま据え置き
- **実機確認完了**: ユーザーが再フラッシュし「問題解決」と確認

### Serial/Stream系ヘルパー4本を1本に統合、統合時のミスを実機で発見・修正
ユーザーから「`test_Serial_stream_helpers`/`test_Serial_readString`/`test_Serial_flush`/`test_Serial_peek`——Serial/Stream系ヘルパー一式は全て1本化して確認を楽に」と依頼。4本とも同じ`Serial1`（D0-D1ジャンパ）ループバック配線を必要とし、個別に書き込み・確認する手間があったため、`test_Serial_stream_helpers`に集約（readBytes/readBytesUntil/parseInt/parseFloat/find/タイムアウト経路、readString/readStringUntil＋String系、`flush()`、`peek()`の順）、他3ディレクトリを削除。両ボードでコンパイル確認・全52サンプル回帰スイープ新規失敗なし。

- **実機で発見: `peek()`セクションだけFAIL（A153）**: 統合前は全部OKだったのに、統合後は`peek()`の最終チェックだけFAILしたとの報告。原因は統合作業自体のミスと判明——直前の`flush()`セクションが`Serial1.print(flushMsg)`で24バイト送信するが、これはループバック配線なので同じ24バイトがRX側にも返ってくる。`flush()`はTX側の完了しか待たないため、この24バイトは未読のままRXバッファに残り、直後の`peek()`セクションが新たに送った`"AB"`より前に居座っていた（`peek()`が`'A'`ではなく残っていた`'H'`を返す）。`flush()`セクションの直後に`while (Serial1.available()) Serial1.read();`でRXバッファを明示的にドレインして解消
- **実機確認完了**: ユーザーがA153・N947両方で再確認し「OK」と報告

### `test_shiftOut_pulseIn_random`にOK/FAIL判定を追加
ユーザーから「判断結果(OK/FAIL)を表示するように変更」と依頼。従来は生の値を出力するだけ（`shiftOut`セクションのみMATCH/MISMATCH表示あり）で、`shiftIn`/`pulseIn`/`pulseInLong`/`random`には合否判定が無かった。他examplesと同じ`check()`ヘルパー形式に統一:
- `shiftIn()`: DATA-CLOCK直結ジャンパでの`0xFF`期待値チェック
- `pulseIn()`/`pulseInLong()`: 1kHz方形波に対し`~500us ± 50`の範囲チェック
- `random()`: 特定のlibc実装の乱数列に依存させないよう、正確な値ではなく契約（要求範囲内に収まる・同じ値に固まらない）をチェック
両ボードでコンパイル確認・回帰スイープ新規失敗なし

### 実機検証まとめ: 30本のサンプルで動作確認完了（累積）
これまでの一連の修正（N947 SPIクロック×2件、`delayMicroseconds`のDWT化、analogRead関連SOS×2件、`ARDUINO_FRDM_MCXN947`マクロ、Serial/Streamヘルパー統合）を踏まえ、ユーザーが上記19本に加えて以下を確認（重複含め計30本相当）——以前「優先度高」として提案していた項目（`test_analog_resolution_and_misc`・`r01lib_I3C`・`test_GPIO_toggle_speed_SDK_API`・SPI系・`test_String`・`test_Serial_stream_helpers`・`test_Wire1_onboard_sensor_raw`・`test_Wire2_MikroBus_N947`）がほぼ全てカバーされた:
`test_analog_resolution_and_misc`、`r01lib_I3C`、`test_GPIO_toggle_speed_SDK_API`、`test_SPI1_MikroBus`、`test_SPI_legacy_api`、`test_String`、`test_Serial_stream_helpers`、`test_shiftOut_pulseIn_random`、`test_Wire1_onboard_sensor_raw`、`test_Wire2_MikroBus_N947`

### `examples/release_check/`新設: リリース前チェック用の集約サンプル群
ユーザーから「`Arduino_compatible_API/`は個別のAPIチェック用サンプル集になっているが、リリース前のチェックに実行するのは不便。少ないサンプルコードで効率よく機能をカバーできるように、`examples/`直下に別フォルダを作って集約したサンプルを作って」と依頼。既存の個別サンプル（チュートリアル・ドキュメント用途、ピンポイント診断用途としては引き続き有用）はそのまま残し、`examples/release_check/`を新設して並存させる方針（置き換えではなく追加）。

配線構成でグルーピングするのが効率的と判断（同じジャンパ配線のものをまとめて1回の配線・書き込みで済ませる）:
- **`01_no_wiring_checks`**: 配線不要・自動OK/FAIL判定できるもの13サンプル分を集約（`test_math_constants`/`test_arduino_compat_macros`/`test_MOSI_MISO_SCK_macros`/`test_Print_writeError`/`test_String`/`test_String_64bit`/`test_Serial_print_time_t`/`test_millis_micros`/`test_delayMicroseconds`/`test_analog_resolution_and_misc`/`test_Analog_read_write`/`test_Wire1_onboard_sensor_raw`/N947のみ`test_Wire2_MikroBus_N947`）。生の値を出力するだけだった`test_math_constants`/`test_arduino_compat_macros`等は計算済みの期待値と比較する`check()`形式に変換
- **`02_no_wiring_manual_observe`**: 配線不要だが人間がスコープ/LA/耳で確認する必要があるもの7サンプル分（`test_digitalWrite_all_pins`/`_analog_pins`/`_mikrobus_pins`を1つの結合ピン配列にマージ、`test_analogWrite_all_channels`（3ペア→1ペアに短縮）、`test_analogWriteFrequency`、`test_tone`、`test_GPIO_toggle_speed_SDK_API`——最後はオリジナル通りD2での連続SDKトグル出力に移行してloop()で継続）。`test_GPIO_D0_to_D7`（`test_digitalWrite_all_pins`に完全上位互換）・`test_analogWrite_duty`（`test_analogWrite_all_channels`と重複）は対象外、`test_PWM_pin_identify`（合否判定ではなく「どのピンか探す」リファレンス用途）も対象外とし理由をコメントに明記
- **`03_sw2_interrupts`**: SW2ボタン操作が必要なもの3サンプル分（`test_Interrupt_SW2`＋`test_detachInterrupt`のFALLINGモード+detach/reattachシーケンス、`test_Interrupt_LOW`のLOWレベルトリガーシーケンス）。各フェーズにタイムアウトを設け、SW2が押されなくても永久ハングしないようにした

実装中に2件の実機バグ・警告を自ら発見・修正:
- **このプロジェクトで繰り返し踏んでいる`*/`コメント早期終了バグを`01`のヘッダコメント内で再度踏んだ**（`release_check/NN_*/`という表記の`*/`部分）。コンパイルエラーで即座に発覚・修正。以後、新規ファイルは`*/`パターンをコンパイル前に機械チェックする習慣を継続
- ローカルクラス`FlakyPrint`（`Print`継承、仮想関数オーバーライド持ち）を`setup()`内で定義したところ、GCC 14のツールチェーンで`char_traits<char32_t>`/placement-new関連のコンパイルエラーが発生。原因究明よりも、動作実績のある元のファイルと同じくファイルスコープへ戻す方を選択して解消
- `03`で`volatile`変数への`++`がC++20非推奨警告——元の`test_Interrupt_LOW.ino`が`count = count + 1`という書き方で最初から回避していたのと同じパターンを踏襲して解消

3本とも両ボードでコンパイル確認・全55サンプル回帰スイープ新規失敗なし。**実機確認完了**: ユーザーがA153・N947両方で3本とも動作OKと報告

### `examples/release_check/`残り3グループ（04〜06）を追加、README.md/ja.mdからもリンク
`01`〜`03`の実機確認完了を受け、残り3グループを続けて実装。

- **`04_serial1_and_gpio_loopback`**（D0-D1＋D2-D3ジャンパ）: `test_Print_Stream_hierarchy`/`test_Serial1`/`test_Serial_BIN_and_write`/`test_Serial_stream_helpers`/`test_String_plus_numeric_Printable_fastGPIO`の5本を集約。**実装中に発見**: `Print_Stream_hierarchy`由来の`Stream&`多態性チェック（`find("HELLO")`）は一致箇所までしか消費せず`"yyy"`が未読のまま残る——直前に修正済みの`flush()`→`peek()`と全く同じ「未読バイトが次のセクションに混入する」クラスのバグを、今度は自分でマージしながら事前に察知し、明示的なドレイン処理を挟んで対処（実機確認前にコードレビューで気づけた）
- **`05_spi_loopback`**（D11-D12＋MikroBus MOSI-MISOジャンパ）: `test_SPI_bitorder_end_transfer16`/`test_SPI_large_transfer`/`test_SPI_legacy_api`/`test_SPI1_MikroBus`の4本を集約。`SPI`と`SPI1`は独立ペリフェラルで同一スケッチ内で共存できるため、両方のジャンパを同時装着する前提で1本にまとめた
- **`06_shiftout_pulsein_loopback`**: `test_shiftOut_pulseIn_random`は既にそれ自体が独自の4ジャンパ構成で完結した1本だったため、内容をそのまま`release_check/`側にもコピーして番号を揃えた
- `examples/release_check/README.md`を新設し、6グループの配線・判定方式一覧、および意図的に対象外とした項目（外部ライブラリ/デバイス依存6本、上位互換で不要になった`test_GPIO_D0_to_D7`等3本）を明記
- `README.md`/`README.ja.md`にも`examples/release_check/`へのリンクを追加
- 3本とも両ボードでコンパイル確認、全58サンプル回帰スイープ新規失敗なし

### 実機検証: `04`〜`06`、実機で発見した2件を修正
ユーザーが`04_serial1_and_gpio_loopback`をA153で実機確認したところ、「Serial1 basic loopback」の1項目だけFAIL（他は全てOK、以降のSerial1依存チェックも含め正常）と報告。

- **原因**: `strncmp(buf, "hello from Serial1", 19)`——リテラル`"hello from Serial1"`は18文字なのに長さ引数が19だったため、リテラル側の終端`'\0'`（19バイト目）と、実際に受信した`println()`のCRLFの`'\r'`（19バイト目）を比較してしまい、必ず不一致になっていた。ループバック配線・Serial1自体は正常（直後のBIN/write()往復チェック等が軒並みOKだったことからも裏付けられる）——テストコード自身のオフバイワンだった。`18`に修正
- 両ボードでコンパイル確認（サイズ不変）、ユーザーがA153・N947両方で再フラッシュし「ALL OK」を確認
- **配線コメントのボード間差異を発見**: ユーザーから「コメントのD0-D1ショートはN947では正しくない」と指摘。N947のSerial1はD0/D1ではなくMikroBusヘッダ（`MB_TX`-`MB_RX`、FlexComm5）——D0/D1はN947では`Wire`とのFlexComm2資源競合により意図的に未対応（既にCLAUDE.md記載済みの制約）。ヘッダコメント・`release_check/README.md`の配線列を両ボードの実際の配線（A153=D0-D1、N947=MikroBus MB_TX-MB_RX）が分かるよう修正（コメントのみ、両ボードでコンパイル確認・サイズ不変）
- **`04`〜`06`とも実機確認完了**（A153・N947とも「ALL OK」）。これで`examples/release_check/`全6グループの実機検証が完了

### `0A_wire_lm75b_external_module`を追加: プレーン`Wire`（I2C）のrelease_checkカバレッジの欠落を解消
ユーザーから「Wireのテストはどこにあった？」と質問。`release_check/01`に含まれるのは`Wire1`（オンボードI3C-as-I2C）と（N947限定）`Wire2`（MikroBus）のみで、`Wire`（プレーンI2C、D18/D19）の実デバイス通信テスト`test_Wire_LM75B`は外部LM75系センサーモジュールが必要なため`release_check/`から意図的に除外していたと回答。ユーザーから「`test_Wire_LM75B.ino`を『外部モジュール必要』として`release_check/`にコピー、01からの連番ではなく`0A`として」と依頼。

- `examples/release_check/0A_wire_lm75b_external_module/`を新設、`test_Wire_LM75B.ino`をほぼ verbatim にコピー（ヘッダコメントに「01-06の連番の外、外部モジュールが要るため」という位置付けを追記）
- `release_check/README.md`の表に`0A`行を追加、「Not covered here」リストから`test_Wire_LM75B`の言及を削除（今は`0A`としてカバー済みのため）
- 両ボードでコンパイル確認、全59サンプル×両ボード回帰スイープも新規失敗なし（既知の失敗のみ：`P3T1755.h`依存5本＋`test_Wire2_MikroBus_N947`のN947専用扱い）

### 外部ハードウェア依存の`release_check`エントリを追加（`0B`/`09`/`0C`）、`06`の配線を簡略化
ユーザーから連続で3件の追加依頼。

- **`0B_wire2_mikrobus_scan_N947`**: `test_Wire2_MikroBus_N947`（`Wire2`のバススキャン、N947限定——`Wire2`はA153には物理的に存在しない）をverbatimコピー。判定はSerial出力ではなくロジアナでのI2Cトラフィック確認（デバイス未接続なので毎回「0 device(s) found」が正常）
- **`09_combined_peripherals_external_module`**: `test_combined_peripherals`（A153のみ`Serial1`/`SPI1`込みの複合ペリフェラルストレステスト）をverbatimコピー。`P3T1755.h`依存のため`/tmp/stublib/P3T1755/`の一時スタブライブラリで構文確認（検証後削除、既存の確立済み手法）
- **`0C_waveshare_tft_touch_external_library`**: `.ino`を作らず`README.md`のみ——外部ライブラリ`Waveshare_TFT_Touch`自身のサンプル（`SDBitmapViewer`）を再実行するよう指示する文書のみのエントリ。このライブラリは実際にSPI CS強制PCS化バグ・SPI1バイト単位転送オーバーヘッドバグの発見元だったため、再実行が最も実アプリに近い回帰チェックになるとして追加
- `release_check/README.md`のテーブルに`0B`/`09`/`0C`を追加、「Not covered here」から`test_Wire2_MikroBus_N947`（実質`0B`でカバー済みと同義、元々未記載）・`test_combined_peripherals`の言及を削除
- 3件とも両ボードでコンパイル確認（`0B`はN947限定なのでA153では想定通り失敗）、全61サンプル×両ボード回帰スイープも新規失敗なし。**実機確認完了**: ユーザーが`09`（A153・N947）・`0A`・`0B`（N947）・`0C`（外部ライブラリ`Waveshare_TFT_Touch`再実行）いずれも問題ないことを確認

続けてユーザーから「`06_shiftout_pulsein_loopback`はピンの接続が煩雑。D0〜D7の隣り合うピン同士をショートする仕様に変更できる？」と依頼。従来の配線（D5-D8、D6-D9、D10-D11、D13-D7、いずれもヘッダ上で離れたピン同士）を、D0-D1/D2-D3/D4-D5/D6-D7という隣接ペア4組（各ジャンパがヘッダ上の1ピン分の隙間だけをまたぐ）に再マッピング。ロジック・チェック内容は変更なし、ピン定義のみの変更。両ボードでコンパイル確認（バイナリサイズ完全一致）、全61サンプル×両ボード回帰スイープも直前のベースラインと差分なし。**実機確認完了**: ユーザーがA153・N947両方で新しい配線（D0-D1/D2-D3/D4-D5/D6-D7）でも「ALL OK」と報告

### CHANGELOG.mdの補完・確定、リリース前ドキュメント再監査
リリース作業に入る前に、ユーザーから「CHANGELOG補完から着手」と依頼。それまでの`[Unreleased]`セクションはデバッガ/Doxygen/SVD/バージョンマクロ/標準ピンマクロの8項目のみで、今回のセッション規模（`mcxPinState`、`examples/release_check/`、`docs/`配下の上級者向けガイド、`README.ja.md`、`analogWriteFrequency()`、`FRDM_MCXA153`/`FRDM_MCXN947`マクロ、examplesの条件コンパイル統合、N947 PWM命名統一、そして今回発見・修正した10件超の実バグ）に対して大幅に手薄だったため、全項目を書き起こして追記。ユーザー承認のうえ`[Unreleased]`→`[0.4.0] - 2026-08-22`に確定

続けてユーザーから「その前にドキュメントをもう一度精査」（`main`マージ前）と依頼。Explore agentに全`.md`ファイル（README/README.ja/TUTORIAL/API_COMPATIBILITY/PIN_MAPPING/CHANGELOG/LICENSE/`docs/`配下/`variants/*/README.md`/`release_check/README.md`）を対象にした網羅監査を依頼——古いサンプル名の残存、`PWM_0`系の残存、プリビルド`.a`時代の記述、`cores/arduino/Arduino.h`のフラットパス残存、README/README.ja.mdの見出し対応、内部リンク切れ、`release_check/README.md`とディレクトリ実体の突き合わせ、CHANGELOGとバージョン番号の整合、の8観点

- **実問題15件を発見・修正**（直近の`_A153`/`_N947`サンプル統合、`io.h`の`variants/*/include/`→共有`cores/arduino/r01lib/`への移動、に追従できていなかった箇所）:
  - `TUTORIAL.md`/`TUTORIAL.ja.md`: 削除済み`test_combined_peripherals_A153`へのリンク切れ→`test_combined_peripherals`に修正
  - `PIN_MAPPING_A153.md`/`PIN_MAPPING_N947.md`: `io.h`へのリンク切れ（`variants/*/include/io.h`は既に存在しない）→`cores/arduino/r01lib/io.h`に修正、`test_SPI1_MikroBus_A153`/`_N947`・`test_digitalWrite_mikrobus_pins_N947`の古いサンプル名記述も修正
  - `variants/frdm_mcxa153/README.md`/`variants/frdm_mcxn947/README.md`: 本文中に残っていた`_A153`/`_N947`サフィックス付き旧サンプル名8箇所を現行名に修正
- **他7観点は問題なし**: `PWM_0`系・プリビルド`.a`時代の記述・`cores/arduino/Arduino.h`フラットパスは現行ドキュメントに残存ゼロ（過去の監査で既に一掃済みと確認）、README/README.ja.mdは10見出し完全1:1対応、`release_check/README.md`とディレクトリ実体も完全一致、CHANGELOGのバージョン番号も`platform.txt`と一致
- **CLAUDE.md自身の古いサンプル名言及は対象外と判断**: 開発日誌という性質上、執筆時点で実在した名前への過去形の言及であり、現在のドキュメントとしての誤りではないため修正不要とExplore agentも判定・自分もこれに同意
- 修正はいずれもコメント/リンクのみ（コード変更なし）、コミット・push済み

### `docs/api/`の再生成漏れを発見・修正
ユーザーから「doxygenのアップデートはした？」と確認。`mcu.cpp`（N947のSPIクロック修正2件、コミット`55bcf8f`/`6bba778`）が`docs/api/`生成時点より新しく更新されており、クロスリファレンスの行番号（`panic()`が実際は259行目なのに245行目のまま等）が古い状態だったと判明。`doxygen Doxyfile`を再実行し16ファイルに差分（ソースコード自体の変更はなし、Doxygen出力のみ）、コミット・push済み

### リリース前ライセンスチェック: `gdb-bridge`の帰属記載漏れを発見・修正
ユーザーから「ライセンス関連は？」と確認依頼。`LICENSE`全文を再読、`gdb-bridge`が実際にArduino IDE 2バンドルの`cortex-debug`拡張機能（`Marus/cortex-debug`、実バイナリの`package.json`で`license: MIT`・Copyright 2017-2022 Marcel Ballと確認）とarduino-cliのソース（Apache 2.0）を読んでプロトコル互換の詳細（引数フォーマット・ログ行フォーマット・正規表現）を決定していた（`main.go`冒頭のコード内コメントに経緯明記済み）にも関わらず、`LICENSE`のThird-Party Noticesに一切記載がないと判明。upload.shのArduinoCore-zephyr参照と同じ「コードはコピーしていないが挙動を読んで独立実装した」パターンのため、同水準の透明性を保つべきと判断し新規セクションを追加（`arduino-cli`・`cortex-debug`の2件、あわせて`gdb-bridge`のLinkServer探索ロジックがupload.sh/upload.bat由来の既存記載パターンを再利用している旨も明記）
- ついでに`mcx_arduino_core_version.h`（arduino-esp32の`esp_arduino_version.h`を参考にした設計、Apache-2.0）を確認したところ、ファイル自身のヘッダコメントに既に適切な帰属説明（設計パターン参考であってコード非コピー、Print/Stream/Stringと同じ判断基準）が入っていたため追加対応不要と確認
- `PwmOut.h`/`AnalogIn.h`の"Modeled on"記述もIchigoJam/Mbed API形状への言及で無関係な既存コメントと確認、`Print.h`/`Stream.h`/`arduino_string.h`/`arduino_serial.h`は既に個別に帰属コメント済みと確認——これ以外に抜けは見つからず

### v0.4.0リリース実行: `main`マージ・GitHub Release・ステージング検証で2件の実バグ発見
- `0.4.0-dev`（`7e48434`）→`main`へ`--ff-only`でマージ（134コミット）・push
- リリースzip: v0.4.0はソース配布方式のため`.gitignore`にもう`hardware/nxp/mcx/`配下の除外が無く、`git archive --format=zip --prefix=mcx/ HEAD:hardware/nxp/mcx`だけで完結（過去バージョンのようなA153`.a`の手動追加は不要になった）
- **リリース前ローカル検証**: zipを展開し、開発用symlinkを一時退避したうえで実ディレクトリ`0.4.0`としてBoards Manager相当の設置をして`hello_world`・`05_spi_loopback`・`test_combined_peripherals`（P3T1755スタブ使用）のコンパイル確認、`arduino-cli debug --info`でSVD/gdb-bridgeのパスもすべて新しい設置場所から正しく解決されることを確認
- `gh release create 0.4.0`でGitHub Release作成、ダウンロードして再計算したchecksumがローカルと完全一致することを確認
- **ステージングブランチ`staging-0.4.0`を作成**、`package_nxp_mcx_index.json`に0.4.0エントリを新規追加してpush。ユーザーがこのMacで検証するとのことで開発用symlinkを`packages/`外へ完全退避、ローカルの`package_nxp_mcx_index.json`キャッシュも削除
- **Windows実機検証で発覚した既知の罠が再発**: ステージングURLを追加してもBoards Managerに`0.4.0`が出ない、との報告。過去のv0.2.2 Linux検証時と同じ「ローカルpackage indexキャッシュの残存」パターンと判断し、`%LOCALAPPDATA%\Arduino15\package_nxp_mcx_index.json`の削除→IDE再起動を案内、解決（`0.4.0`を認識）
- **macOS・Linuxでの検証完了**: ユーザーが両OSともA153・N947でインストール〜ビルド〜アップロード〜**IDEデバッガ（ブレークポイント・ステップ実行）**まで確認、問題なしと報告

**Windows実機検証で発見した実バグ1件目: ビルド時のwarning大量発生**
Windowsで`Blink`スケッチをビルドしたところ、`variants/*/src/fsl_*.c`（NXP SDKベンダーコード）由来のcompiler warningが大量に表示されると報告（screenshot添付）。macOS/Linuxでは見えていなかった理由を調査した結果、**プラットフォーム差ではなくArduino IDEの「Compiler warnings」プリファレンス設定の違い**（Windows側が「Default」以上、macOS/Linux側は「None」）と判明——`arduino-cli --warnings all`でクリーンな状態から再現したところ、macOSでも同じ49件のwarningが出ることを確認。ただし「Compiler warnings: Default」はArduino IDEでは一般的な選択肢であり、どのOSでもこの設定のユーザーは同じnoiseに遭遇するため、リリース前に対処する価値ありと判断
- 内訳: 46件がベンダーSDK（`fsl_*.c`、`unused-parameter`/`missing-field-initializers`/`old-style-declaration`）、3件が自コード（`i3c.cpp`のenum/非enum混在の三項演算子、`-Wextra`）
- 修正: `platform.txt`の`compiler.c.flags`に`-Wno-unused-parameter -Wno-missing-field-initializers -Wno-old-style-declaration`を追加（既存の`-Wno-address-of-packed-member`と同じ精神・パターン、ベンダーファイル自体は無改変のまま）。`i3c.cpp`の3箇所は`(uint32_t)`への明示キャストで解消（挙動は不変）。再テストで`compiler.cpp.flags`側にも同種のwarning（`BusInOut.cpp`/`i3c.cpp`/`i2c.cpp`/`obj.cpp`、コールバック/仮想関数オーバーライドの意図的な未使用引数）が23件残っていたと判明し、`compiler.cpp.flags`にも`-Wno-unused-parameter -Wno-missing-field-initializers`を追加
- 両ボードで`--warnings all`（最も厳しいレベル）・クリーンキャッシュから再ビルドしゼロ件を確認、バイナリサイズもほぼ不変（+32/+28バイト、キャストのみに起因）、全61サンプル回帰スイープも新規失敗なし。`main`にコミット・push（`1f9946b`）

**Windows実機検証で発見した実バグ2件目: IDEデバッガが起動しない**
「Request 2 cancelled on connection close」というエラーとともにデバッガが起動しない、と報告（screenshot添付）。タスクマネージャーに`LinkServer.exe`の残留プロセスなし、Debug Consoleにも`gdb-bridge:`メッセージが出ない、という切り分け情報から、コマンドプロンプトで同じ`launch-a153.bat`コマンドを手動実行してもらったところ**正常に「Info : Listening on port 50000 for gdb connections」まで到達**——`gdb-bridge`自体・LinkServer自体は正常、IDEが`.bat`を起動する経路にのみ問題があると特定
- `boards.txt`の実際の呼び出しパス（IDEログのスクリーンショットで確認）が`...\hardware\mcx\0.4.0/tools/gdb-bridge/launch-a153.bat`と**バックスラッシュとスラッシュが混在**していたのに対し、手動実行時（成功）は全てバックスラッシュだった点に着目。`boards.txt`の`debug.server.openocd.path.windows={runtime.platform.path}/tools/gdb-bridge/launch-a153.bat`が原因——`{runtime.platform.path}`はWindowsではバックスラッシュ解決されるのに、後続の静的部分がスラッシュのままだったため混在パスになっていた
- `tools.linkserver.upload.pattern.windows`にも同じ混在パターンがあるが、そちらはarduino-cli自身（Go製）が起動するため問題なく動作済み（実機確認済み）——Arduino IDE 2バンドルの`cortex-debug`（Node.js製）が`.bat`をspawnする際にのみ混在パスに弱いと判断
- 修正: `boards.txt`の`debug.server.openocd.path.windows`（両ボード）を`{runtime.platform.path}\tools\gdb-bridge\launch-a153.bat`（バックスラッシュ）に変更。`.windows`サフィックスはWindows限定の上書きのためmacOS/Linuxには一切影響しない（`arduino-cli debug --info`でmacOSが引き続き`.sh`パスを正しく解決することを確認）。全61サンプル回帰スイープも新規失敗なし。`main`にコミット・push（`74ea2a6`）

**両修正を反映してリリースzipを再構築・GitHub Release差し替え**
`main`から`git archive`で新zip作成（SHA-256 `19cbe0495a515bd855ad9ad21286c23e2aa37d38191172cca5eeda5a8075fd44`、8020507 bytes）、展開して3つの修正（`-Wno-*`フラグ・`i3c.cpp`のキャスト・`boards.txt`のバックスラッシュ）が正しく反映されていることを確認してから`gh release upload 0.4.0 --clobber`で既存アセットを差し替え、ダウンロードして再計算したchecksumが一致することを確認。`staging-0.4.0`ブランチの`package_nxp_mcx_index.json`のchecksum/sizeも新しい値に更新してpush。開発用symlinkを復元

### Windows再検証で判明: `boards.txt`パス修正だけでは不十分、`-Woverloaded-virtual`も新規発見
ユーザーがWindowsで再インストール・PC再起動まで行って再検証したところ、2点報告——「ユーザーからの指示: GitHubでステージング・公開されたファイルが更新されたものかどうかをもう1度チェックして」という慎重な確認依頼もあり、まずサーバー側（GitHub Releaseの実体・`staging-0.4.0`のindex）が確かに最新の修正版であることをダウンロード・展開して直接検証——問題なし、ローカルWindows環境側の状況と特定

**1件目: `i2c.h`/`i3c.h`のwarningが一部残存（`-Woverloaded-virtual`）**
このプロジェクト自身の`--warnings all`（`-Wall -Wextra`）では再現しなかったが、`-Woverloaded-virtual`を一時的に明示追加して検証したところ再現——`I3C`が`I2C`と同名だが異なるシグネチャの仮想関数（`write`/`read`/`reg_write`/`reg_read`/`frequency`）を宣言しているため、C++の名前隠蔽規則により`I2C`側の同名オーバーロード全てが`I3C`経由では不可視になっていた（本物のバグ、Windows側の環境差ではなく実際のC++設計上の問題として確認）。`i3c.h`に`using I2C::write; using I2C::read; using I2C::frequency;`（＋`CUSTOM_REGISTAR_XFER`ガード内に`using I2C::reg_write; using I2C::reg_read;`）を追加し解消。標準的な「隠蔽より継承」修正パターンで、既存呼び出し箇所への挙動影響なし。`-Woverloaded-virtual`を一時追加した検証で両ボードとも`hidden`警告ゼロを確認後、フラグ自体はrevert（`platform.txt`の`warning_flags.all`には追加していない——`-Wall -Wextra`に含まれない拡張警告のため、追加要否は本題と別軸の判断）。`main`にコミット・push（`66f1293`）

**2件目: `boards.txt`のバックスラッシュ修正だけではデバッガ起動失敗が直らなかった**
`74ea2a6`の修正（混在パスをバックスラッシュに統一）を適用した状態で再度Windows実機テストしたところ、**全く同じ`ECONNRESET`エラーが再現**——今度はIDEログのパスも正しく全バックスラッシュになっていることを確認済みだったため、パス区切り文字は原因ではなかったと判明。Arduino IDE 2バンドルの`cortex-debug`（Node.js/Electron）が`.bat`をspawnする際、スペースを含む引用符付き引数（`-f "C:/Program Files/Arduino IDE/.../openocd-helpers.tcl"`）を渡すケースでNode.js側に既知の問題があるという仮説に至った——手動コマンドプロンプト実行・`arduino-cli debug`は問題なく動くのに、IDE経由のspawnだけが即座に失敗する、という切り分け結果と整合
- 対処: Windows向けだけ`.bat`ラッパー自体を廃止し、`boards.txt`の`debug.server.openocd.path.windows`をボードごとのネイティブexeに直接向ける方式に変更。`gdb-bridge`の`main.go`に、ビルド時に`-ldflags "-X main.defaultDevice=..."`で焼き込めるデバイス文字列変数を追加（未指定なら従来通りargv[1]必須、macOS/Linuxの`.sh`ラッパー・既存の汎用バイナリの挙動は完全に不変）。`gdb-bridge-a153-windows-amd64.exe`/`gdb-bridge-n947-windows-amd64.exe`の2つを新規ビルドし、`.bat`を経由しない直接起動に変更
- 不要になった`launch-a153.bat`/`launch-n947.bat`・汎用`gdb-bridge-windows-amd64.exe`は削除（`.bat`経由の手動診断で実際に役立った実績はあるが、将来ボード追加時に同じパターンで作り直せばよく、恒久的に保持する理由はないと判断）
- 全プラットフォームバイナリを`main.go`更新後に再ビルド（`-ldflags "-s -w" -trimpath`、既存と同じ手順）、汎用バイナリ5種のサイズが元と完全一致することを確認（挙動不変の裏付け）。macOSの`arduino-cli debug --info`で`.sh`パス解決に影響がないことも確認。全61サンプル回帰スイープも新規失敗なし。`main`にコミット・push（`2ad8fed`）

**リリースzip再々構築・GitHub Release再差し替え**
`main`から新zip作成（SHA-256 `9cfeeebed842fb9a426c1c2800a0ba16acf35801763bd4f016ba173cf7c0db82`、9264269 bytes——新規exeバイナリ2本分サイズ増）、展開して`boards.txt`の新パス・`i3c.h`の`using`宣言・新規exeの存在を確認してから`gh release upload 0.4.0 --clobber`で差し替え、ダウンロードしたchecksumが一致することを確認。`staging-0.4.0`のchecksum/sizeも更新してpush。開発用symlinkを復元

**Windows再々検証: 完了**。ユーザーが`%LOCALAPPDATA%\Arduino15\staging\packages\`のzipキャッシュ削除→Boards Manager経由で`0.4.0`再インストール後、「warningは全て消え、デバッガも起動した」と報告。これで`examples/release_check/`等ペリフェラル機能の実機検証（macOS・Linux）に加え、ビルドwarningゼロ・IDE内蔵デバッガ動作の3プラットフォーム（macOS・Linux・Windows）検証が全て完了——ステージング検証、実質完了

### v0.4.0リリース作業完了
`main`のchecksum確定作業で`update_package_index.yml`が初回失敗——原因は`package_nxp_mcx_index.json`に`0.4.0`のプレースホルダーエントリを追加し忘れていたこと（このワークフローは既存エントリのchecksum/sizeを書き換えるだけで、新規エントリの作成はしない仕様——過去のリリース手順の記録に明記されていたのに見落としていた）。0.3.2の`checksum`/`size`をコピーしたプレースホルダーエントリを追加してpush（`5b3c094`）、その後`workflow_dispatch`を`main`に対して再実行し成功。確定値（SHA-256 `9cfeeebed842fb9a426c1c2800a0ba16acf35801763bd4f016ba173cf7c0db82`、9264269 bytes）がローカル計算値と完全一致することを確認

- ユーザーから「warningの対応もしたけど、実機で再確認が必要になるような変更はしてないということ？」と確認あり。3種類の修正（`platform.txt`の`-Wno-*`フラグ＝純粋な診断抑制でコード生成に無影響、`i3c.cpp`の`(uint32_t)`キャスト＝既存の暗黙変換と同じ値になる無害な明示化、`i3c.h`の`using`宣言＝既存の呼び出し解決を一切変えず「今までコンパイルエラーだった呼び出し」を新たに使えるようにするだけの追加的変更）を個別に説明し、いずれも実機再検証不要と回答——全61サンプルの修正前後でのコンパイル結果完全一致もその裏付けとして提示
- `staging-0.4.0`ブランチをリモート・ローカルとも削除、役目終了

これでv0.4.0のリリース作業が全て完了。macOS・Windows・Linuxの3プラットフォームで、インストール〜ビルド〜アップロード〜動作確認〜IDE内蔵デバッガまで検証済み

---

## v0.4.1 で作業中の内容（`0.4.1-dev` ブランチ・未リリース）

### GitHub Issue #4対応: `SPI::frequency()`がLPSPIのボーレートを実際には反映していなかった
別プロジェクト`Waveshare_TFT_Touch`側のClaude Codeセッションが実機検証の上でIssue #4を起票、その場で修正案・実機測定結果まで確定させた上で本プロジェクト側へ引き継がれた（申し送り: `~/dev/mcx-arduino-core`に未コミットの修正あり、加えてローカルのインストール済みコア`~/Library/Arduino15/packages/nxp/hardware/mcx/0.4.0/`にも同じ修正を手動適用済み・原本は同ディレクトリに`r01lib_spi.cpp.orig-0.4.0`としてバックアップ済み、という状態で申し送りを受けた）

- **Issueの要旨**: `SPI.beginTransaction()`を呼んでも実際のSPIクロックが変わらない不具合。2000回の`SPI.transfer(uint8_t)`のタイミング測定で、24MHz要求時にN947が7723ms（本来2ms程度のはず）、A153が302ms（同じく2ms程度のはず）と、要求クロックに関わらずほぼ同じ時間がかかっていることが判明——`TCR[PRESCALE]`が全く動いていなかった
- **根本原因1**: `SPI::frequency()`が`LPSPI_Enable(unit_base, false)`直後に`LPSPI_MasterSetBaudRate()`を呼んでいたが、そのSDK関数内部のガード（`CR`レジスタを読んでMEN（モジュール有効化）ビットが立っていないか確認）が、LPSPI自身のクロックドメインをまたぐ書き込みの反映前に読んでしまい、まだMEN=1に見えてしまう競合状態だった。この場合`LPSPI_MasterSetBaudRate()`は`CCR[SCKDIV]`を一切書き込まずに黙って`0`を返す——`CR`をクリア直後に読むと`0x1`、その次の読み出しでは`0x0`になることを実測で直接確認済み
- **根本原因2（複合要因）**: `tcr_prescale`という出力用ローカル変数が未初期化のまま使われており、かつ`LPSPI_MasterSetBaudRate()`の戻り値（成否）を無視して`TCR[PRESCALE]`に書き込んでいたため、原因1で関数が実質失敗しているにも関わらず、スタックに偶然残っていた不定値がプリスケーラとして書き込まれていた——ビルドごとに「たまたま」違うプリスケーラが選ばれ、スケッチの無関係な編集で症状が出たり消えたりする、という非常に紛らわしい挙動の原因だった。N947では実際にSDカード画像ビューアの初回描画に10秒かかる、という形で顕在化
- **修正**: `tcr_prescale`を未初期化のままにせず現在の`TCR`の値で初期化、`LPSPI_Enable(false)`後に`CR[MEN]`が実際にクリアされたと読めるまで（上限1000回）スピンウェイトしてから`LPSPI_MasterSetBaudRate()`を呼び、戻り値が成功の場合のみ`TCR[PRESCALE]`を書き込むよう変更。実機測定（2000回の`transfer()`タイミング）で両ボードとも24MHz要求時に2msまで改善、250kHz/50kHzも要求通りの時間になることを確認済み（Issue本文に詳細な測定表・除外した仮説一覧まで記載済み）
- この修正はmcx-arduino-core側での作業ではなく、Issueに添付された差分をそのまま採用——既にコメント込みで丁寧に説明されており、書き直す理由がないと判断
- `0.4.1-dev`ブランチを新規作成、`platform.txt`を`0.4.1`に更新してこの修正をコミット・push（`0b441b7`）。両ボードで`--warnings all`のクリーンビルド確認、全61サンプル回帰スイープも新規失敗なし（既知の失敗のみ）
- **ユーザーのローカル環境の状態**: `~/Library/Arduino15/packages/nxp/hardware/mcx/0.4.0/`（実インストール済みの0.4.0）に同じ修正が手動適用されたまま残っている——これは意図的な一時措置（`Waveshare_TFT_Touch`側での実機検証を続けるための応急処置）で、0.4.1が正式リリースされてBoards Manager経由で再インストールされるまでこの状態が保持される。触れずにそのままにしておく

### リリース前実機検証: 3項目を計画・実施
ユーザーから「リリース前の実機テストはどの範囲でやるべき？」と相談。今回のパッチは`r01lib_spi.cpp`の`SPI::frequency()`のみが変更対象（他のペリフェラルは無関係）と説明した上で、3段階のテストを提案・ユーザーが全て実施することに決定:
1. Issueと同じ手法（`SPI.transfer(uint8_t)`を2000回ループしたタイミング測定）を両ボードで再現
2. `release_check/05_spi_loopback`（セッション中の複数回のSPISettings切り替え）を両ボードで再実行
3. 発端となった`Waveshare_TFT_Touch`のSDBitmapViewer（LCD+SD共有バス）を実アプリとして再実行

**1のための新規サンプル`test_SPI_frequency_accuracy`を新規作成**（`examples/Arduino_compatible_API/`）。Issueと同じ測定点（デフォルトSPIで24MHz/250kHz/50kHz）に加え、同じコードパスを通る`SPI1`（MikroBus）でも1MHz/100kHzのスポットチェックを追加。バグの症状（要求クロックに関わらずほぼ一定時間だった）を踏まえ、絶対時間の緩い上下限チェックに加えて「50kHz > 250kHz > 24MHzの順で単調に時間が伸びる」という厳密な相関チェックを軸に据えた。`05_spi_loopback`と同じ配線（D11-D12＋MikroBus MOSI-MISO）を再利用できるようにし、連続して実行できるようにした。両ボードで`--warnings all`クリーンビルド、全62サンプル回帰スイープも新規失敗なし。`0.4.1-dev`にコミット・push（`91b6872`）

**実機確認（1）完了**: ユーザーがA153・N947両方で実行、両ボードとも「ALL OK」。実測値もIssue記載の測定値（24MHz≈2ms、250kHz≈69-72ms、50kHz≈360-383ms）とほぼ一致することを確認

**実機確認（2）完了**: `release_check/05_spi_loopback`（同じ配線のまま連続実行）もA153・N947両方で全項目「ALL OK」——セッション中の複数回のSPISettings/legacy API切り替えを含め、今回の修正で回帰が無いことを確認

**実機確認（3）完了**: 発端となった`Waveshare_TFT_Touch`のSDBitmapViewer（LCD+SDカード共有バス）もA153・N947両方で問題なしと確認——これで計画していた3項目すべて完了
- ユーザーが念のため`release_check/01`（配線不要の自動チェック群）・`03`（SW2割り込み）・`09`（複合ペリフェラルストレステスト、外部`P3T1755.h`要）も追加で実行、いずれも問題なしと確認。今回のパッチのスコープ外（SPI以外のペリフェラルは無関係）だが、念のための確認として実施

### v0.4.1リリース準備チェックリスト実施
実機検証完了を受け、確立済みの「リリース準備チェックリスト」（v0.4.0から採用）を実施。

- **CHANGELOG.md**: `[Unreleased]`セクションを新設しIssue #4の修正内容（根本原因2件・修正方法・発見経緯）を記載、ユーザー承認のうえ`[0.4.1] - 2026-08-23`に確定
- **ドキュメント再監査**: Explore agentに軽量監査を依頼（今回はSPI一箇所のみの狭い変更のため、フル監査ではなく新規サンプル`test_SPI_frequency_accuracy`のクロスリファレンス要否・バージョン表記の残存・リンク切れ・CHANGELOG/platform.txtの整合性、の5項目に絞った）。全項目問題なし——新規サンプルは他の単独診断用サンプル（`test_delayMicroseconds`等）と同じく他ドキュメントから参照されないのが通常のパターンと確認、単独のままでOKと判定
- **Doxygen再生成**: `docs/api/`が`r01lib_spi.cpp`（今回の修正、詳細なコメント込み）より古いままだったため再生成が必要と判明。生成時に新規warning（`I3C::frequency()`のDoxygenコメントが誤った宣言に関連付けられている）を検出——`-Woverloaded-virtual`修正（`66f1293`）で追加した`using I2C::frequency;`がコメントブロックと実際の3引数版`frequency()`宣言の間に割り込んでいたため、Doxygenがコメントを1引数版（`using`宣言側）に誤帰属させていた。`using`宣言をコメントブロックより前に移動して解消（他2箇所の`using`宣言は既に空行区切りで正しい位置にあったため無変更）。あわせて`Doxyfile`の`PROJECT_NUMBER`が`0.4.0`のまま更新し忘れていたことにユーザーが気づき指摘、`0.4.1`に修正——「Doxygenに表示されるバージョン番号にも注意」という一言が、リリースのたびに忘れがちなこの項目を思い出すきっかけになった。`i3c.h`のdeclaration順序変更を伴うため念のため両ボードのコンパイル確認（バイナリサイズ完全一致）・全62サンプル回帰スイープも実施、新規失敗なし

### v0.4.1リリース実行
- ライセンスチェック（新規のSDKコードコピーなし、既存記載で十分と判断）・最終`git status`確認・最終回帰スイープを経て、`0.4.1-dev`（`19e84a6`）→`main`へ`--ff-only`でマージ（9コミット）・push
- リリースzip: `git archive --format=zip --prefix=mcx/ HEAD:hardware/nxp/mcx`で作成。SHA-256 `7639ad06e628e82d18d3c3e5a4af1429eb0615ca6743955f2901f214f1fb3d91`、9264830 bytes
- **リリース前ローカル検証**: zipを展開し実ディレクトリ`0.4.1`としてBoards Manager相当の設置をして`test_SPI_frequency_accuracy`（A153）・`05_spi_loopback`（N947）のコンパイル確認——両方成功
- `gh release create 0.4.1`でGitHub Release作成、ダウンロードして再計算したchecksumがローカルと完全一致することを確認
- `staging-0.4.1`ブランチを作成、`package_nxp_mcx_index.json`に0.4.1エントリを新規追加してpush
- **macOS・Windows・Linuxの3プラットフォームでの検証完了**: ユーザーが`staging-0.4.1`URL経由でBoards Managerインストールを試し、全プラットフォームで異常なしと報告
- `main`のchecksum確定作業: 前回（v0.4.0）の教訓を踏まえ、`update_package_index.yml`実行前に`package_nxp_mcx_index.json`へ0.4.1のプレースホルダーエントリを追加してからpush（`cc2d55c`）。`workflow_dispatch`を`main`に対して実行し一発成功、確定値（SHA-256 `7639ad06e628e82d18d3c3e5a4af1429eb0615ca6743955f2901f214f1fb3d91`、9264830 bytes）がローカル計算値と完全一致することを確認
- GitHub Issue #4は`main`マージ時のコミットメッセージ（`Fixes #4`）により既に自動クローズ済み——「Shipped in 0.4.1」コメントを追加してリリースへのリンクを残した
- `staging-0.4.1`・`0.4.1-dev`ブランチともマージ済み・役目終了のためリモート・ローカルとも削除

これでv0.4.1のリリース作業が全て完了。Issue #4（`SPI::frequency()`のLPSPIボーレート設定不具合）を修正し、macOS・Windows・Linuxの3プラットフォームで検証済み

**`main`確定後の最終インストール確認**: checksum確定・Issueクローズ・ブランチ整理が終わった後、ユーザーがこのMacで改めて開発用symlinkを退避し、ステージングではなく本番の`main`ブランチURL経由で`0.4.1`をクリーンインストール——問題ないことを確認

### v0.4.1リリース後: `main`に直接コミットしたドキュメント修正2件
新機能を説明するものではなく、既存の（リリース済みの）挙動・リンクの誤りを正すだけの修正だったため、開発用ブランチを切らず`main`に直接コミット。

- **`Serial.parseInt()`のチュートリアル例で「なぜ`0`がもう1行出るのか」を追記**: ユーザーから「シリアルモニタで数字を送ると、しばらくして別行で`0`も出る？」と質問。`Stream::_parseNumber()`（`_timed_peek()`で数字でない先頭文字を読み捨ててから`_timed_peek()`+`read()`で数字を蓄積し、非数字は未読のまま残す実装）を読み、「シリアルモニタが送る改行`\n`が1回目の`parseInt()`では消費されずに残り、2回目の`loop()`でその改行が読み捨てられた後、`parseInt()`がタイムアウト（デフォルト約1秒）まで数字を待って`0`を返す」という典型的なArduinoの挙動（UNO R3でも同じ）と判明。ユーザーの判断で「コードは変更しない、この`0`が出る理由だけ書いておく」と決定——`TUTORIAL.md`/`TUTORIAL.ja.md`のSerial出力セクションに説明段落を追記
- **「2.5. アナログ入力」の壊れたリンクを修正**: ユーザーが「詳細はピン配置表を参照」のリンク切れを発見。`README.md#pin-mapping-frdm-mcxa153`という、ピン配置表を`PIN_MAPPING_A153.md`/`PIN_MAPPING_N947.md`に分割する前の古いアンカーが両チュートリアルに残っていたと判明。`PIN_MAPPING_A153.md`への直接リンクに修正（他に同じ古いアンカーを参照しているファイルがないことも確認済み）
- `fa8e23d`としてコミット・push

### 「Unofficial list of 3rd party boards support urls」への掲載確認
ユーザーから、Arduino公式の`package_index.json`へのPRでの反映方法を質問——公式バンドルへの掲載は公式パートナーシップが必要でPRの余地はないと回答した一方、コミュニティ運営のGitHub Wikiページ「Unofficial list of 3rd party boards support urls」経由での告知は別枠と説明。ユーザーが「すでに投稿していなかったか」と確認、実際に`teddokano`名義で掲載済みと確認。WebFetchの要約が「120MHz」という実際にはページ上に存在しない詳細を誤って報告した一幕があり（ユーザーの指摘で厳密な逐語確認により訂正）、FRDM-MCXN947の行が未掲載だった点もユーザー自身が追記・確認済み

---

## v0.5.0 で作業中の内容（`0.5.0-dev` ブランチ・未リリース）

**当初`0.4.2`として開始したが、下記「0.5以降のロードマップ方針」の検討を経て0.5.0へ繰り上げた**（ユーザー判断）。理由: (1) 0.4.2は既に「緊急性なし、他の問題を待ってまとめてリリース」という判断になっており単独で出す動機がない、(2) 中身の`mcxPinState`バンドル＝新規同梱コンポーネントはそもそもパッチではなくマイナーバンプが妥当な性質、(3) 積み残していた`Wire2`のクロック実測は0.5のCI作業と同じタイミングで実機を触るため検証を1回にまとめられる。ブランチを`0.4.2-dev`→`0.5.0-dev`にリネーム（リモートも作り直し）、`platform.txt`の`version`/`version.major`/`version.minor`/`version.patch`と`Doxyfile`の`PROJECT_NUMBER`、ローカル開発用symlinkも合わせて0.5.0系に更新。

繰り上げ時に判明した副作用: **バージョンを上げると`mcxPinState`の`#warning`（`MCXPINSTATE_VERIFIED_AGAINST`）が再度発火する**——`MCX_ARDUINO_CORE_VERSION`が上がるたびに「テーブルを再確認せよ」と促す仕組みなので設計通りの挙動。今回は`arduino_io.h`が照合時点（`4ac24ee`）から一切変更されていないことを`git log 4ac24ee..HEAD -- arduino_io.h`が空であることで確認したうえで、定数を`0, 5, 0`へ更新（バンドル側・`mcxPinState`リポジトリ本体の両方）。**今後もリリース番号を動かすたびにこの警告が出るので、そのたびに「`arduino_io.h`が変わっているか」を確認してから定数を上げること**（変わっていなければ照合結果はそのまま有効）。あわせて`docs/mcxpinstate_guide.md`の「Bundled with this core from v0.4.2 onward」も0.5.0に修正

以下、当初`0.4.2`として着手した作業の記録（内容はそのまま0.5.0に含まれる）。開始時に`0.4.2-dev`ブランチを新規作成し`platform.txt`を0.4.1→0.4.2に更新（`4a0df5c`）。

### `mcxPinState`をこのボード用のバンドルライブラリとしてリリースに含める
ユーザーから「別ライブラリとしていたmcxPinStateをこのボード用のライブラリとしてリリースに含める」と依頼。従来は`https://github.com/teddokano/mcxPinState`という別リポジトリで、ユーザーが手動でスケッチブックの`libraries/`にクローンする必要があった。Arduinoのボードパッケージが標準的にバンドルライブラリを配布する慣習（`hardware/<vendor>/<arch>/libraries/<LibName>/`、AVR公式コアがSPI/Wire/EEPROM等を同梱するのと同じ仕組み——ボードパッケージインストール後、スケッチから自動的に使えるようになる）を使って組み込む方針で着手。

- **開発拠点の扱いをAskUserQuestionで確認**: 「mcxPinStateリポジトリを引き続き開発の本拠地とし、mcx-arduino-core側はリリース時に同期するコピー」という選択肢（Recommended）をユーザーが選択——既存のNXP SDKドライバファイル（`cores/arduino/sdk/`）に対して既に採用している「開発は元のプロジェクトで行い、mcx-arduino-core側はリリース時に同期する取り込み済みコピー」というパターンをそのまま踏襲する形
- `mkdir -p hardware/nxp/mcx/libraries && rsync -a --exclude='.git' --exclude='.gitignore' --exclude='.DS_Store' /Users/tedd/dev/Arduino/mcxPinState/ hardware/nxp/mcx/libraries/mcxPinState/`でコピー（コピー時点の`mcxPinState`側は`origin/main`と同期済み、`b2e9182`）。`library.properties`の`architectures=mcx`は元から正しく`hardware/nxp/mcx/`のarch名を指しており変更不要
- **`MCXPINSTATE_VERIFIED_AGAINST`の自己チェック警告に対応**: バンドル後の初回コンパイルで`PinState.cpp`自身が`#warning`（「ALIAS_NAMES/KNOWN_INSTANCESを現在のarduino_io.hと突き合わせて再確認し、MCXPINSTATE_VERIFIED_AGAINSTを上げること」、`#error`ではなく`#warning`——ピン命名を一切変えないリリースの方がむしろ多いため、というコメントが元々`PinState.cpp`に付いている）を発した（それまで`0, 4, 0`のまま据え置きだったため）。実際に`ALIAS_NAMES[]`（52エントリ）と`arduino_io.h`の`arduino_pin_by_number[]`を全項目突き合わせ——順序・内容とも完全一致、ドリフトなしと確認。`KNOWN_INSTANCES`（`Wire`/`Wire1`/`Wire2`/`SPI`/`SPI1`/`Serial`/`Serial1`の使用ピンを保持するテーブル）も、参照している各マクロ（`I2C_SDA`/`I3C_SDA`/`MB_SDA`/`ARD_MOSI`/`MB_MOSI`/`USBTX`/`D0`/`MB_TX`等）が現在の`arduino_io.h`でも同じ値・同じ意味のまま存在することを確認、N947限定の`Wire2`・A153/N947で異なる`Serial1`のピン分岐（`FRDM_MCXA153`/`FRDM_MCXN947`）も現状のFlexComm資源競合の制約と整合していることを再確認。ドリフトなしと確定したため`MCXPINSTATE_VERIFIED_AGAINST`を`MCX_ARDUINO_CORE_VERSION_VAL(0, 4, 2)`に更新——**バンドルされた側（`hardware/nxp/mcx/libraries/mcxPinState/`）だけでなく、開発本拠地である`mcxPinState`リポジトリ本体（`/Users/tedd/dev/Arduino/mcxPinState/`）側にも同じ修正をコミット**（`d881805`、ローカルのみ、GitHubへの未push）
- 両ボードで5つの同梱サンプル（`BasicPinDump`/`ConflictDemo`/`MultiPeripheralDump`/`PullModeCheck`/`CombinedPeripheralsAudit`）を`--warnings all`でコンパイル確認——警告ゼロ（バンドル前に出ていた`#warning`も解消）。既存`examples/`全体の回帰スイープも実施、新規失敗なし（既知の失敗のみ：`P3T1755.h`依存5本、N947限定サンプルのA153誤コンパイル、gitignore対象の外部ライブラリクローン群`examples/tests/`）
- **ドキュメント更新**: `CHANGELOG.md`に`[Unreleased]`セクションを新設（バンドル化の説明）。`docs/mcxpinstate_guide.md`の「Installing it」セクションを、手動`git clone`手順から「ボードパッケージインストール後は追加手順不要、開発版が欲しい場合のみ本家リポジトリを参照」という説明に更新。`README.md`/`README.ja.md`のmcxPinStateへの言及を「専用ライブラリ」→「同梱の専用ライブラリ」に、Architectureのディレクトリツリーにも`libraries/mcxPinState/`の行を追加
- `4ac24ee`としてコミット（`0.4.2-dev`、未push）
- **IDEでの表示確認**: ユーザーが手元にインストール済みだった同名の`mcxPinState`ライブラリ（スケッチブックの`libraries/`側）を一時退避したうえでArduino IDEを確認、File→Examples以下にボードバンドル版の`mcxPinState`のサンプル一式が正しく表示されることを確認

### 「他にやるべきことは？」→ 次にやる2件を特定、緊急性なしと判断・準備のみ進める
ユーザーから「0.4.2でやっておくべきことを考えて」と依頼。GitHub Issueオープンなし・自コードに`TODO`/`FIXME`なし・ドキュメントに「暫定」「未確認」等の残存なしと確認したうえで、v0.4.1で見つけたパターンの延長線上にある2件を提示——ユーザーが「緊急性はないので、他の問題が上がってくるのを少し待ってからまとめてリリースする。1と2の準備は進める」と方針決定（実機測定が必要な部分はリリースを急がず後回し、コード側の準備は先に済ませる）。

1. **`Wire2`（N947のMikroBus I2C、FlexComm3）のクロック未検証**: v0.4.1で確定した「N947のデフォルト`SPI`（FlexComm1）・`SPI1`（FlexComm6）が`clock_config.c`にクロック未設定のため`mcu.cpp`の初期値`FRO12M`（12MHz）のまま残っていて要求クロックを大幅に下回っていた」というバグと同じパターンが、`mcu.cpp`を確認したところ`Wire2`が使う`FlexComm3`だけ今も`kFRO12M_to_FLEXCOMM3`のまま未修正・未実測と判明（既存のCLAUDE.md記述と一致）。デフォルト`Wire`（FlexComm2、同じくFRO12M・同じLPI2Cドライバ）はLM75B系センサーとの実通信まで広く実機検証済みで一度も速度不整合が報告されていないため、SPIほど深刻な壊れ方（分周探索の破綻）は考えにくいが、実測するまで確証はない
2. **`test_combined_peripherals`のN947分岐に`Wire2`/`SPI1`が含まれていない**: サンプル自身のヘッダコメントに「N947でも資源競合しないので、より広いストレステストが必要になったら追加できる」と明記されたまま未着手だったと判明

**(2)を先に実装・実機検証不要な範囲で完了**: `test_combined_peripherals.ino`（および`release_check/09`のミラー）を更新——`SPI1`ループバックをA153限定から両ボード共通に変更（元々N947でも独立ペリフェラルとして使えるのに理由なくA153限定にされていただけ）、N947分岐に`Wire2`のバスプローブ（固定アドレス0x08への`beginTransmission`/`endTransmission`、デバイス不要・NAKを期待値として扱う、`release_check/0B`のバススキャンと同じ考え方）を追加し、A153限定の`Serial1`枠をN947では`Wire2`が代わりに埋める構成に整理。両ボード`--warnings all`でコンパイル確認（`P3T1755.h`一時スタブ使用）、全examplesの回帰スイープも新規失敗なし
- **(1)の実機測定を容易にする診断サンプルを新規作成**: `examples/Arduino_compatible_API/test_Wire2_frequency_accuracy_N947`（N947限定、`Wire2`がA153に存在しないためA153コンパイルはエラーになる設計——実際にエラーになることも確認）。v0.4.1の`test_SPI_frequency_accuracy`と同じ手法（ロジアナ不要、`micros()`によるソフトウェアタイミング測定、複数速度間の厳密な単調性チェックが主判定）を踏襲し、`Wire2.setClock(10kHz/100kHz/400kHz)`それぞれで500回の`beginTransmission`/`write`/`endTransmission`プローブ（アドレス0x08、デバイス不要・NAK前提）のタイミングを比較。絶対時間の上限チェックはハング検出用に緩め（実測値のキャリブレーションがまだ無いため）、厳密な単調性（10kHz > 100kHz > 400kHz）を主判定とした。実際の周波数の数値的正確性はロジアナでMB_SCLを見る必要があると明記——このサンプル単体では「setClock()が何らかの実効果を持つか」までしか証明できない
- **(2)の実機確認完了**（I2Cバグ3件の修正後に実施したため、最終確認も兼ねた）: N947で`test_combined_peripherals`を実行し、`temp`（Wire1/I3C経由のオンボードセンサー、29.00℃前後で安定）・`adc`（104〜107）・`pwmDuty`（5刻みで増加）・`millis`/`micros`（同期進行）・`wire2Err=134`がすべて正常と確認。`wire2Err=134`は**期待どおりの値**——`Wire2`はデバイス未接続の0x08を叩いており、`MAKE_STATUS(kStatusGroup_LPI2C=9, 2)`＝`kStatus_LPI2C_Nak`(902)を`uint8_t`に切り詰めた値。`SPI1`のループバック警告はジャンパ未配線によるもので想定内。**今回修正したI2Cコード（Wire1のI3C経路・Wire2のLPI2C経路）が他ペリフェラルとの同時稼働下でも安定動作することの確認になった**
- `CHANGELOG.md`の`[Unreleased]`に両方追記


### `examples/release_check/`のナンバリング規則を変更（0.5.0リリース直前）
0.5.0の実機リリースチェック中、ユーザーから「mcxPinStateのCombinedPeripheralsAuditは実行しなくていい？」と指摘を受けて発覚——**同梱ライブラリの目玉機能なのに`release_check/`に入っていなかった**（「Not covered here」リストにも挙がっておらず、単なる見落とし）。追加するにあたり番号をどうするか相談したところ、ユーザーから「ナンバリングルールをここから変えるのもあり。0n系は配線不要、1n系は配線ありなど」と提案があり、採用。

**新しい規則**（`examples/release_check/README.md`に明記）:
- **`0n`** — 配線も外部部品も不要
- **`1n`** — ジャンパ配線のみ、外部部品は不要
- **`2n`** — 外部ライブラリ・モジュール・ボードが必要

**この変更で分類の誤りが1つ表面化した**: `0B_wire2_mikrobus_scan_N947`は「01-06の連番の外」に置かれていたが、実際は**配線不要**（ロジアナを当てるだけ）で、外部ハードウェアも要らない。新体系では`0n`グループ（`05`）に移動した。

**新旧対応表**（CLAUDE.md内の過去の実機検証記録は旧番号で書かれているので、それらを読む際はこの表で読み替えること):

| 新 | 旧 | 内容 |
|---|---|---|
| 01 | 01 | `no_wiring_checks` |
| 02 | 02 | `no_wiring_manual_observe` |
| 03 | 03 | `sw2_interrupts` |
| **04** | — | **`mcxpinstate_audit`（0.5.0で新規追加）** |
| **05** | **0B** | `wire2_mikrobus_scan_N947` |
| **11** | 04 | `serial1_and_gpio_loopback` |
| **12** | 05 | `spi_loopback` |
| **13** | 06 | `shiftout_pulsein_loopback` |
| **21** | 09 | `combined_peripherals_external_module` |
| **22** | 0A | `wire_lm75b_external_module` |
| **23** | 0C | `waveshare_tft_touch_external_library` |

- 番号の付け替えを避けて新規を`07`にする案も検討したが、「配線不要なのに配線グループの後」という並びになるため却下。逆に04に挿入して05-07にずらす案は、過去の記録が壊れるコストが大きいので単独では採らず、**規則ごと変えたうえで対応表を残す**という形に落ち着いた
- `04_mcxpinstate_audit`は同梱ライブラリの`CombinedPeripheralsAudit`のコピー。**編集はライブラリ側で行い、このコピーには手を入れない**旨をヘッダとREADMEに明記した
- ディレクトリ名の`no_wiring_`という接頭辞は新体系では冗長だが、差分を読みやすく保つため今回は変更していない


### `examples/release_check/`実機検証: 両ボードとも`23`を除き完了
新番号体系（`0n`/`1n`/`2n`）確定後、N947→A153の順に実機で通しで実施。

- **N947**: `01`〜`05`（配線不要グループ）・`11`〜`13`（ジャンパのみ）・`21`（複合ペリフェラル、外部`P3T1755.h`＋MikroBus MOSI-MISO配線——A153と違いN947は`Serial1`が使えないため`Wire2`バスプローブで代替、`wire2Err=134`＝デバイス未接続への期待どおりのNAK）・`22`（外部LM75系センサー、`SENSOR_ADDR=0x72`のまま、D18/D19/3V3/GND）まで全て実機確認済み。`21`・`22`ともWARNING行なし、`22`はロジアナで`Write[0x72]→0x00+ACK→Read[0x72]→0x1D+ACK→0x90+NAK`の正しいシーケンスを確認
- **A153**: `01`〜`04`（`05`はN947限定のためスキップ）・`11`〜`13`・`21`（A153はD1-D0＋MikroBus MOSI-MISO配線、`Serial1`ループバック`hb0`〜込みの完全版）・`22`（D18/D19/3V3/GND、ロジアナで`Write[0x72]→0x00+ACK→Read[0x72]→0x1C+ACK→0x50+NAK`を確認）まで全て実機確認済み
- **これで今回のリリースで修正した3件のI2Cバグ（`Wire`/`Wire2`のNAK後STOP欠落・グリッチフィルタ残留、`Wire1`のOD分周スケーリング）が、実デバイス通信・複合ペリフェラル同時稼働・ループバックの全パターンで両ボード実機確認が取れた**
- `21`/`22`は外部`P3T1755.h`ライブラリが必要なため、CIスタブではなく実物（`~/dev/Arduino/libraries/TempSensor_NXP_Arduino`＋依存の`I2C_device_Arduino`）を`--library`指定してコンパイル・書き込み
- **残るのは`23`（Waveshare LCD/SD、両ボード共通）のみ**——ユーザー判断で後日まとめて実施することとし、いったん保留
- **`23`も後日実施し、両ボードとも実機確認完了**: `Waveshare_TFT_Touch`の`SDBitmapViewer`をそのまま両ボードでコンパイル・書き込み（`--library`で外部ライブラリを指定、警告ゼロ）。A153・N947とも「全く問題なし」——ビットマップの表示に斜めノイズ等は無く、描画速度も体感で異常なし。**これで`examples/release_check/`全グループ（`01`〜`05`, `11`〜`13`, `21`〜`23`）の両ボード実機検証が完了**



### 将来構想として調査した「A153ネイティブUSBでSDカードをPCにストレージとして見せるブリッジ」（0.5.0では見送り）
ユーザーから「A153のネイティブUSBを使う手を考える。MCUXpresso SDK内のTinyUSBが使えるか。やろうとしているのはSDカードをPCにストレージとして見せるブリッジ。どの程度の労力でできそうか」と相談。実現可能性を実際に確認したうえで、**このバージョンでは見送り**とユーザーが判断。調査結果は再調査を避けるため以下に記録する。

**ハードウェアは条件を満たしている**（回路図4ページ目を画像で視認確認）:
- MCXA153にネイティブUSB（`USB0`、フルスピードのデバイスコントローラ、オンチップPHY付き）があり、レジスタ定義・クロック供給の仕組み（`kCLK_48M_to_USB0`、`kCLOCK_GateUSB0`）も揃っている
- FRDM-MCXA153基板に**ターゲットMCU用のUSB Type-Cコネクタ（J8）**が実装済みで`USB0_DP`/`USB0_DM`が配線され、VBUS検出は`P2_12`（`USB0_VBUS_DET`）。MCU-Linkのデバッグ用USBとは別系統——**未配線テストポイントではない**ことを確認済み（analogWriteピンの前例があるため必ず視認確認すること）

**SDKの収録状況**（`ref/SDK_2_16_100_FRDM-MCXA153_usb.zip`、ユーザーがUSB込みで再生成して配置）:

| 項目 | 状況 |
|---|---|
| NXP USBミドルウェア | あり（`middleware/usb/`） |
| MSCクラスドライバ | あり（`usb_device_msc.c/.h`、`usb_device_msc_ufi.c/.h`） |
| CDC vcomサンプル（本ボード向け） | あり |
| **MSCサンプル（本ボード向け）** | **無し** |
| TinyUSB | **無し**（使うなら上流から取り込み） |

- **重要**: SDK Builderで生成する際にUSBを選択しないとUSBが一切入らない。最初にユーザーが配置した`SDK_2_16_000_FRDM-MCXA153.zip`は`middleware/bm/`のみで`fsl_usb*`ドライバもUSB例も無かった。26.06.00版を経て、最終的に2.16.100のUSB込み版で確定
- **バージョン整合の確認手法と結果**: リポジトリにvendorされているA153ドライバとSDK zip内のファイルをバイト比較（N947のときにMD5一致で特定したのと同じ手法）。`fsl_clock.c`（チップ・バージョン依存が最も強い）は**完全一致**。`fsl_lpi2c.c`/`fsl_gpio.c`の差分は計3箇所で、いずれも`MSDK_REG_SECURE_ADDR()`によるアドレス正規化の有無のみ——TrustZone対応のためのもので非TrustZoneビルドでは実質no-op。**機能的な非互換ではない**
- **TinyUSBについて**: SDKには入っていないが、**上流のTinyUSBにFRDM-MCXA153のポートが存在**し、マージ済み・コンプライアンステスト通過との情報あり（NXP Community / wavenumber.netの記事）

**前提の訂正2件**（ユーザーの当初の想定と実態が違った点）:
- **`Waveshare_TFT_Touch`にSDドライバは含まれていない**——`src/`にあるのは`ST7789`と`XPT2046`のみ。`SDBitmapViewer`は標準の`SD.h`（Arduino公式SDライブラリ）を使っている。ユーザー確認済み、Arduino公式SDライブラリを使う方針で、CS等の信号はWaveshare_TFT_Touchと同じ配線を流用
- **USB MSCにはセクタ単位のブロックアクセスが必要**で`SD.h`のファイルAPIでは足りない。`Sd2Card::readBlock()`/`writeBlock()`を使うことになる

**リソース余裕は問題なし**（当初の最大の懸念だったが実測で否定）: `SDBitmapViewer`（SD+TFT+タッチ）で70KB/128KB・RAM 5.9KB/24KB。MSCブリッジならTFT/タッチ不要なので、コア43.6KB + SD約15KB + USB/MSC約12KB ≈ 70KB程度、RAMも10KB弱の見込み

**着手する場合の推奨手順**（不確実性の高い順に潰す）:
1. **まずCDC vcomをこのコア上で動かす**——NXPのCDCサンプルをArduinoのビルドに載せ替え、PCから仮想シリアルとして見えるところまで。見積もりで最も不確実とした部分（USB0のクロック供給48MHz・NVIC結線・`usb_device_khci`コントローラドライバの初期化・VBUS検出）はすべてCDCサンプルに動く形で入っているので参照できる
2. **次にMSCへ差し替え**——クラスドライバは公式のものを使い、ディスクリプタと`USB_DeviceMscCallback`等を自力で書く（本ボード向けMSCサンプルが無いため）。ディスク実体は最初RAMディスクで動作確認し、その後`Sd2Card`に繋ぎ替える。段階を分けることで、失敗時にUSB側かSD側かを常に切り分けられる

**残るリスク**: (1) TinyUSBは独自ビルドシステム前提なのでArduinoの「`cores/`配下を全部コンパイル」方式への適合に手間がかかりうる（NXPスタックを使うなら回避可能）、(2) スループット——SD over SPIなのでUSB FSの12Mbpsに対しSPI側が律速になるはず。「PCから見えて読み書きできる」は達成できても実用速度かは実測しないと不明

**規模感**: ボード追加に近い、単独で1バージョン分の作業量。0.5.0のリリースを済ませてから着手するのが安全（USBはコアの構造——`platform.txt`のビルド設定・`mcu.cpp`のクロック初期化——に手を入れるため、検証済みの成果と混ぜない）

### CIの設計: キャッシュ実測を踏まえた構成、GitHub Actions新設
0.5の本題に着手。設計に入る前に「回帰スイープは回るたびに時間がかかるが早くならないか」とユーザーから質問があり、実測ベースで検討した:

- **arduino-cliのcore.aビルドキャッシュ（`~/Library/Caches/arduino/cores/...`）を保持することが最大のレバーと実測で確認**: 同一ボードで、キャッシュが空の状態から1本目をコンパイルすると6.4秒、キャッシュが温まった状態で2本目をコンパイルすると2.0秒——3倍以上の差。これまでのローカルスイープは`~/Library/Caches/arduino/sketches/*`だけを消し`cores/*`は消していなかったため、実は既にこの恩恵の大部分を受けていたと判明
- **ccacheの追加効果は実測したが限定的だった**: ccache masquerade（`arm-none-eabi-gcc`/`g++`をccache経由に差し替え、`--build-property compiler.path=...`で安全に上書き——実ツールチェーンや`platform.txt`自体には一切触れない）を組んで検証。CI runner新規起動を想定した「arduino-cli自身のキャッシュは毎回冷たいがccacheだけ温かい」ケースで6.47秒→5.60秒（13%減）、ローカル反復開発を想定した「両方温かい」ケースでも1.91秒→1.67秒（13%減）と、どちらもcore.aキャッシュの効果（3倍以上）には遠く及ばなかった。理由はccacheがコンパイル工程しかカバーせず、リンク・`ar`によるアーカイブ化・arduino-cli自身の解析オーバーヘッドは変わらないため
- **「内部並列(`-j`)を切って外側の`xargs -P`だけに制御を任せた方が素直にスケールするはず」という当初の仮説は実測で誤りと判明、撤回**: 20本のサンプルで比較したところ、両方とも毎回`cores/*`から作り直す条件で、`-j`デフォルト（自動でCPUコア数を使う）＋`xargs -P4`が23.9秒、`-j 1`に固定＋`xargs -P4`が39.0秒——内部並列を切ると逆に遅くなった。core.aを都度ビルドする状況では、外側の並列4本×内部1本＝実質4コアしか使えなくなるため。同条件で「`cores/*`を保持・`sketches/*`だけクリア」（＝私が既に実践していたやり方）が14.0秒と最速だった
- 実測に基づく結論: **最大のレバーはcore.aキャッシュの永続化**（CIでは`actions/cache`でビルドキャッシュディレクトリを`cores/arduino/`等のハッシュキー付きで永続化）、**内部並列はいじらない**（デフォルトのままが最速）、**ccacheは任意の保険程度**（今回は導入見送り）、**外側の並列（`xargs -P`やCIのmatrix分割）は引き続き有効**

**実装**（`.github/workflows/regression_check.yml`新設）:
- ボードごとにmatrix分割（`frdm_mcxa153`/`frdm_mcxn947`、別ランナーで並列実行）
- ツールチェーンのバージョン・URL・checksumは`package_nxp_mcx_index.json`の`toolsDependencies`/`tools`エントリから`jq`で動的取得——ハードコードしないことで、将来ツールチェーンが変わってもworkflow側の書き換えが不要になる設計
- `actions/cache`を2箇所に設置: (1) ツールチェーン本体（`toolsDependencies`のバージョン文字列がキー、滅多に変わらないのでほぼ常にヒット）、(2) arduino-cliのビルドキャッシュ（`~/.cache/arduino`、`cores/arduino/`・`variants/`・`platform.txt`・`boards.txt`のハッシュがキー——このリポジトリの本体変更が無い限りcore.aをrun間で使い回せる）
- ボード側の実体は`arduino-cli core install`で公開版をダウンロードするのではなく、**チェックアウトした`hardware/nxp/mcx`をそのまま`~/.arduino15/packages/nxp/hardware/mcx/<platform.txtのversion>/`にコピー**——ローカル開発用symlinkと同じ発想で、「今のブランチのソース」を直接テストする
- **速い/フルの2段構成**（ユーザーとの過去の合意通り）: `.github/scripts/compile_examples.sh <board> <fast|full>`という1本のスクリプトで両モードを実装。`fast`は`release_check/`全体＋`hello_world`＋`mcxPinState`サンプル（push/PR毎）、`full`は`examples/`配下全部＋`mcxPinState`サンプル（`main`へのpush・`workflow_dispatch`・タグpushのみ）
- **既知の失敗2パターンへの対処**: (1) 外部ライブラリ`P3T1755.h`依存6本（`onboard_temperature_sensor`/`test_Wire_P3T1755`/`test_Wire_setClock`/`test_Wire_end_find_availForWrite_pullmodes`/`test_combined_peripherals`/`release_check/09`、いずれも`P3T1755(TwoWire&, uint8_t)`コンストラクタと`.temp()`しか使っていないことを全サンプル確認済み）→ `.github/ci-stubs/P3T1755/`に最小スタブライブラリを新設し`--library`で渡す。`.github/`配下なので`git archive --format=zip --prefix=mcx/ HEAD:hardware/nxp/mcx`（`hardware/nxp/mcx`サブツリーのみを対象とするコマンド）には一切含まれないことを確認済み——リリースzipを汚さない。(2) `_N947`サフィックス付きディレクトリ（5個: `test_analogRead_precision_N947`/`test_Wire2_MikroBus_N947`/`test_Serial1_MikroBus_N947`/`test_Wire2_frequency_accuracy_N947`/`release_check/0B`、`_A153`サフィックスは現存しないことも確認済み）はディレクトリ名末尾で判定しA153では自動スキップ
- **実装中のハマりどころ**: 当初`mapfile`（bash 4以降の組み込みコマンド）を使ったが、macOSのデフォルトbashは3.2（GPL理由で長年更新されていない）のためローカル検証が`mapfile: command not found`で落ちた。GitHub Actionsのubuntu runnerならbash 5系で動くはずだが、ローカルで検証できないのは不便なため、`find | sort > 一時ファイル` → `while read` という互換性の高い書き方に変更——これで両方の環境で動作確認できるようにした
- **ローカルでの事前検証**（実際のLinux runner無しでも検証できる範囲を最大化）: `compile_examples.sh`をmacOS上でそのまま実行し、fast/fullの両モード×両ボードで全数OK（fast: A153 15件検出・13件実行・全OK、N947 15件検出・14件実行・全OK／full: 両ボードとも68件検出・全OK、A153が2分1秒）。P3T1755スタブと`_N947`フィルタが意図通り機能することも確認。`jq`によるツールチェーン情報抽出、実際のダウンロード→SHA-256照合→`tar --strip-components=1`展開までの一連の流れもローカルで通しテスト済み（Linux実行バイナリ自体はmacOSで動かせないので、そこだけは実際のGitHub Actions実行で確認が必要）
- YAML構文（`python3 -c "import yaml..."`）・シェル構文（`bash -n`）は確認済み。`permissions: contents: read`を明示（書き込み不要なため最小権限）
- **実装レビュー中に自ら発見・修正したバグ**: `cp -r hardware/nxp/mcx "~/.arduino15/packages/nxp/hardware/mcx/${PLATFORM_VERSION}"`——コピー先パスをダブルクォートで囲んでいたため、シェルの仕様上`~`がホームディレクトリに展開されない（チルダ展開はクォートされていない場合のみ有効）。`"$HOME/.arduino15/..."`に修正し、`HOME=/tmp/...`を差し替えたサンドボックスでローカル再現・修正確認済み

### 実際のGitHub Actions実行での検証（3回、実バグ1件発見・修正）
`0.5.0-dev`にpushして実runnerで検証。

- **1回目: 失敗**。`arduino-cli`のインストールステップ（`curl ... install.sh | sh -s -- -b /usr/local/bin`）が、install.shの引数解釈ミスにより`arduino-cli_-b_Linux_64bit.tar.gz`という壊れたURL（`-b`という文字列がバージョン部分に混入）をダウンロードしようとして404失敗。ローカルではこのインストール手順自体を検証していなかった（ローカルは既にarduino-cliがインストール済みの環境だったため気づけなかった）ため、実runnerで初めて発覚。自前のinstall.sh呼び出しをやめ、GitHub公式の`arduino/setup-arduino-cli@v2`アクションに置き換えて解消
- **2回目: 成功、両ボードとも所要時間が1回目よりむしろ増加**（A153: 1m26s→2m03s、N947: 2m07s→2m18s）。キャッシュヒット自体は両方（ツールチェーン242MB・ビルドキャッシュ58MB）確認できたため、キャッシュ設計自体の不備を疑い、ログのタイムスタンプを解析——原因は`actions/checkout@v4`内部の`git fetch`が52秒かかっていたこと（通常は1〜3秒）。ビルドキャッシュ自体は正しく機能していた（1本目のコンパイルこそ14.8秒だが、2本目以降は2〜4秒台で安定——ローカル計測の「温かい」速度と一致）ことも、各`::group::`のタイムスタンプ差分から確認済み
- **3回目: 成功、1回目相当の速さに復帰**（A153: 1m21s、N947: 2m10s）、`git fetch`も1.5秒/2.9秒に戻った。**2回目の52秒はGitHub側の一過性のジッターであり、CI設計側の問題ではないと確定**——同一コミットからの3回のfetchのうち1回だけ異常値が出たことと、その異常がキャッシュ設計と無関係な`checkout`ステップ単体で完結していたことから判断
- 検証用に作成した空コミット2つ（「Trigger CI: ...」）はそのまま履歴に残置（このプロジェクトはブランチ履歴を詳細に残す運用が通常なので、squashせず）
- **`full`ティアも`gh workflow run regression_check.yml --ref 0.5.0-dev`で手動発火して検証**（push/PRでは`fast`しか動かないため、`workflow_dispatch`を使わないと`main`マージまで一度も実行されないまま埋もれるリスクがあった）。`Compile (fast tier)`ステップが正しく`skipped`、`Compile (full tier)`が実行されることを`conclusion`フィールドで確認——A153 3分3秒・N947 6分24秒、両ボードとも68本全部成功。N947がローカル実測（3分7秒）より遅いのはCI runnerのCPU/IOがローカルMacより非力なためと考えられるが、失敗はゼロ。これで`fast`/`full`の両ティア・両ボード・両キャッシュ・`_N947`フィルタ・P3T1755スタブが実runnerで一通り検証できた

### `Wire2`クロック実測から芋づる式に判明したI2Cの実バグ2件（両方とも修正・実機検証済み）
0.5の残作業だった「`Wire2`（N947 MikroBus I2C、FlexComm3）のクロック未検証」の実測に着手。当初の懸念（`SPI`/`SPI1`と同じくクロック源が遅いまま）は**外れ**（FlexComm2/3とも12MHzと実測で確認）だったが、代わりに**LPI2C共通のより深刻なバグ2件**が見つかった。ユーザーがロジアナ、私がGDB/レジスタダンプ/計測コードを担当する形で切り分けた。

**発端**: `test_Wire2_frequency_accuracy_N947`を実機で走らせると、10kHz・100kHzは正常なのに**400kHzでハングして完走しない**。ただし**400kHzを最初に実行すると正常**——「低速の後に高速へ切り替えたときだけ壊れる」という順序依存だった。

**外れた仮説（記録として残す）**: (1) `i2c.cpp`の`LPI2C_MASTER_CLOCK_FREQUENCY`が`CLOCK_GetLPFlexCommClkFreq(2u)`とFlexComm2決め打ちである点——実測でFlexComm2/3とも12MHzと判明し無関係（決め打ち自体は潜在バグとして残置）。(2) `while(txCount)`ループが無限ループしている——GDBのブレークポイントで通過を確認、実際は最適化で行番号がずれて見えていただけ。(3) ボーレートレジスタに前の設定が残る——レジスタダンプで両順序とも完全に同一（CLKLO=14/CLKHI=12/PRESCALE=0＝計算上ちょうど400kHz）と確認、無関係

**バグ1: アドレスNAK後にSTOPが送出されない**（`I2C::write_core`/`read_core`のLPI2C分岐）。ユーザーがロジアナで「各トランザクション直後にSTOPが来ず、次の周波数の転送開始前にSTOPが出る」と観測したのが端緒。計測コードを仕込んで判明した機序: **`LPI2C_MasterStop()`は冒頭で`LPI2C_MasterWaitForTxReady()`→`LPI2C_MasterCheckAndClearError()`を呼び、NAKを検出するとstopコマンドを書く前にreturnする**。存在しないアドレスへの1バイト書き込みでは、それより手前の2箇所のNAKチェック（アドレスフェーズの`GetStatusFlags`、`MasterSend`）はまだバス応答前で素通りするため、STOPのところで初めてNAKが表面化する——**1500回中1500回**で`LPI2C_MasterStop()`が`kStatus_LPI2C_Nak`(902)を返していた。修正: `stop_with_nak_recovery()`を新設し、NAKで失敗したら再度STOPを発行（`CheckAndClearError`がフラグをクリア済みなので2回目は実際に送出される）。呼び出し元には元のNAKステータスをそのまま返す。他のエラー（arbitration lost/pin-low timeout）はバス自体が異常でリトライが無限ブロックしうるため、NAKのみリトライ

**バグ2（400kHzハングの真因）: `FILTSDA`が高速側へ切り替えても下がらない**。ユーザーの「ではWireではなぜ出ない？」という一言が決め手になった——`Wire`のテストは400kHzを**最初**に、`Wire2`は**最後**に実行していた。レジスタダンプの`FILTSDA`の変遷（`begin()`後3 → 10kHz後10 → 100kHz後も10 → 400kHz後も10）とSDKの実装が一致: `LPI2C_MasterSetBaudRate()`のFILTSDA書き込みは`(sourceClock/baudRate/20) > (divider+2)`でガードされており、**高速側ではこの条件が偽になってブロックごとスキップされ、遅い設定が残す値がそのまま生き残る**。12MHzでの実算とレジスタ実測が完全一致した:
  - `begin()`@100kHz → 12e6/100e3/20 = 6 > 3 → FILTSDA = 6-1-2 = **3**
  - `setClock(10kHz)` → 60 > 18 → FILTSDA = 60-16-2 = 42、4ビット幅に切り詰められ 42&0xF = **10**
  - `setClock(400kHz)` → 1 > 3? 偽 → **スキップ、10のまま**
  FILTSDA=10は12MHzで約833nsのSDAグリッチフィルタ。400kHzの1ビット時間2.5usに対して過大で、ロジアナ上は**アドレスフェーズが3クロックで打ち切られ即Repeated-STARTが発行される**（＝14us/転送という短さの正体）という形で現れていた。修正: `I2C::frequency()`でSDKに委譲する前に`MCFGR2`のFILTSDA/FILTSCLをクリアし、毎回まっさらな状態から再計算させる。`MCFGR2`はMEN=0でないと書けない（SDK自身も無効化区間で書いている）ため、元のenable状態を保存→無効化→クリア→復元、の順で行い、`LPI2C_MasterSetBaudRate()`自身のsave/restoreが正しい状態を見るようにしている
- **実機検証済み**: 修正後、`Wire`（LPI2C2）・`Wire2`（LPI2C3）とも、ロジアナ波形（STOPが各トランザクション直後に出る／アドレスフェーズが最後まで出る）・数値の両方でOK。`max_single_transfer`は両者完全一致の31us(400k)/113us(100k)/1108us(10k)で、3周波数とも要求どおりスケール。400kHzは修正前14us→**31us**と本来の長さに復帰。両ボードで`--warnings all`ビルド確認済み

**副産物として見つかった`Wire1`（I3C in I2C_MODE）の別系統バグ——同セッション内で修正・実機検証済み**。`Wire1.setClock()`が最初の1回しか効かず、400kHz要求→実測416kHz（正常）に対し100kHz要求→2.5MHz、10kHz要求→1.25MHzという無関係な値になっていた。原因は`TwoWire::setClock()`がI3Cに対し`frequency(baudrate, 0, 0)`とオープンドレイン側を据え置いて呼ぶこと——I2Cモードのレートは`I2CBAUD`（3ビット幅、`i2cFreq = odFreq/(I2CBAUD+1)`）でしか作れないため、ODを4MHzに固定したままでは4MHz/8より下が到達不能になり、それ以下を要求すると切り詰めて高い周波数になる。

- **ユーザーからの設計上の指摘が方針を決めた**: 「r01libのI3Cを直接使う例もあるので、I2C/I3Cのモード変更の際に厳密に切替を行う」。これによりArduino層（`TwoWire::setClock()`）ではなく**`I3C::mode()`側**に周波数ポリシーを置く形になった——I2C_MODEへ切り替える際はI2C用の分周を、I3C_MODEへ戻す際はネイティブ用（OD_FREQ=4MHz/PP_FREQ=12.5MHz）を確実に再適用する。`r01lib_I3C.ino`のように直接I3Cを使う経路を壊さないための要点
- **実装**: `I3C::apply_baudrate()`を新設してモード別の分周設定を一箇所に集約（I2C_MODEでは`od = min(i2c_freq * I2C_MODE_OD_RATIO, OD_FREQ)`、`I2C_MODE_OD_RATIO=8`）。`mode()`が双方向でこれを呼ぶ。あわせて`I3C::frequency()`が要求値を`masterConfig`へ記録するよう修正——従来は構築時の値が残り続け、後から`0`（据え置き）で呼ぶと「最後に設定した値」ではなく初期値に戻る挙動だった
- **クランプ範囲は実測ベース**: 当初レジスタ幅（ODBAUDが8ビット）から下限10kHzと見積もったが、**実機では10kHz要求が56kHzで頭打ち**だったため`I2C_MODE_MIN_FREQ = 50kHz`に訂正。レジスタ幅から導いた理論値より実測を信じる、という教訓をコメントにも残した。実測精度: 400kHz→357kHz、100kHz→104kHz、下限→約56kHz
- **修正結果**: 416k/2.5M/1.25M（逆転・破綻）→ 357k/104k/56k（単調・100kHzは正確）。実機で`test_Wire1_frequency_accuracy_N947`・`test_Wire1_onboard_sensor_raw`（実デバイスACK系）・`r01lib_I3C.ino`（ネイティブI3Cモード）の3本とも問題なしを確認

**同時に判明したが今回は見送った既知の制限（NAK後にSTOPが出ない）**。`Wire1`でアドレスフェーズがNAKされると（バススキャン等、存在しないアドレスを叩いたとき）STOPがバスに出ない。`I3C_MasterTransferBlocking()`はデータフェーズのNAKにはSTOPを出すが、アドレスフェーズは手前の`I3C_MasterWaitForCtrlDone()`で検出され、そのパスがSTOPを出さずにbare returnするため——**i2c.cpp側で直したLPI2Cのバグと全く同じ形**。ただし対応は見送った:
- **切り分けの手順として、まず変更を全て`git stash`して素の状態で実機確認し、これが私の変更が引き起こしたものではなく既存バグであることを確定させた**（ベースラインを取らずに修正を重ねていたことへの反省。ユーザー承認のうえ実施）
- `I3C_MasterStop()`を後追いで呼ぶ修正を試したが、**STOPの手前に余計なRepeated-STARTが乗る**波形になり、正しく直せていないと判断してリバート。I3Cコントローラの状態機械の理解が要る領域で、この経路では既に2回外していたため深追いを打ち切った
- **実用上の影響は限定的**: NAKが起きるのは存在しないアドレスを叩くときだけで、`Wire1`本来の用途（オンボードセンサー、ACKが返る）では`test_Wire1_onboard_sensor_raw`でSTOPが正常に出ることを実機確認済み
- **この経路での私の失敗2件も記録**: (1) `xfer()`が`#ifdef CUSTOM_REGISTAR_XFER`で2つ定義されており、実際にビルドされない`#else`側を修正して「効かない」と誤認した（実体は`reg_xfer()`）。(2) `i3c.h`はLF・`i3c.cpp`はCRLFと**同一ディレクトリ内でファイルごとに行末が異なる**ため、Pythonでの置換が一度失敗した
- **後日の再検討で判明した重要な事実**: ユーザーから「Wire1をもう一度検討」と依頼を受けて掘り下げた結果、**NAK後にSTOPを追加する修正は正常系を壊す**と分かった。I2Cのリードは最後のバイトでマスターがNAKを返して終わるのが正常な作法だが、呼び出し側で`I3C_MasterTransferBlocking()`の戻り値だけを見ると**アドレスNAKとリード終端のNAKが区別できない**ため、実デバイスからの正常な読み出し（`test_Wire1_onboard_sensor_raw`、0x48のセンサー）にまで余計なSTOP発行が走り、rSTARTが付いてしまった。**SDKがこの処理を呼び出し側に置いていない理由の説明にもなっている**——SDKが末尾でNAK時にSTOPを出すのは、そこに到達する時点で「データフェーズのNAK」と文脈が確定しているからで、戻り値だけで一律に判断すると文脈を失う。ユーザーの指摘で全面リバート
- **さらに重要**: リバート後もrSTARTが残ったため、**Wire1関連の作業を一切行っていない状態（`7417551`、LPI2C修正のみ）に戻して確認したところ、そこでもrSTARTが出た**——つまり**正常なリード終端にrSTARTが付くのは元からのコントローラ挙動**で、OD連動修正（`5b545fe`）も含め私の変更はどれも原因ではない。長年このバスでオンボードセンサーが正常動作している実績があるので実害はない。**同じ波形を見て再調査しないこと**
- **この件で私が外した仮説5つ**（記録として）: (1) ビルドされない`#else`側の`xfer()`を修正、(2) 残存`MERRWARN`が原因（実測では`MERRWARN=0`、NAKは`MSTATUS.NACKED`に立つ）、(3) `waitIdle`の値、(4) `enableOpenDrainStop`（SDKデフォルトの`true`に変えても不変、検証できなかったので元の`false`に戻した）、(5) `MSTATUS.NACKED`の事前クリア。決定打になったのは毎回レジスタ実測（`MSTATUS=0x1023`→STOP後`0x1000`）とベースライン比較であり、コードリーディングからの推測ではなかった


---

## v0.6.0 で作業中の内容（`0.6.0-dev` ブランチ・未リリース）

v0.5.0リリース完了後、`0.6.0-dev`ブランチを作成して次の開発サイクルを開始。`platform.txt`の`version`/`version.minor`、`Doxyfile`の`PROJECT_NUMBER`、ローカル開発用symlink（`0.5.0-dev`→`0.6.0-dev`）を更新。

**`mcxPinState`の照合警告への対応**（バージョンを上げるたびに必ず出るので毎回この手順を踏む）: `MCXPINSTATE_VERIFIED_AGAINST`を`0, 5, 0`にしたコミット（`d1c63ec`）以降、`arduino_io.h`が一度も変更されていないことを`git log d1c63ec..HEAD -- .../arduino_io.h`が空であることで確認したうえで`0, 6, 0`へ更新。バンドル側と開発本拠地の`mcxPinState`リポジトリ本体（`358112e`、push済み）の両方に反映。両ボードで`--warnings all`ビルド警告ゼロ、バージョンマクロが`MAJOR=0`/`MINOR=6`/`PATCH=0`に展開されることも確認済み。

### 0.6.0で予定している内容（v0.5.0リリース直後に策定）
「0.5以降のロードマップ方針」で決めた0.6の方針（先回りの監査＋ポーティング手順の明文化）に、v0.5.0のリリース作業中に判明した具体的な項目を加えたもの。

**1. 0.5で落ちた「機械的ミスの検出」をCIに追加**: 0.5のCI設計時に予定していたが、I2Cバグの調査に時間を取られて実装されなかった。現状の`regression_check.yml`はコンパイルスイープのみ。追加するチェック:
- `platform.txt`の`version`/`version.major`/`version.minor`/`version.patch`と`Doxyfile`の`PROJECT_NUMBER`・CHANGELOGの最新見出しの整合（v0.4.1でユーザーが気づいて指摘した）
- ブロックコメント内の`*/`による早期終了（4〜5回踏んでいる）
- リリース時に`package_nxp_mcx_index.json`へ対象バージョンのエントリがあるか（v0.4.0・v0.4.1で2回踏んだ）
- `mcxPinState`のテーブルと`arduino_io.h`の乖離（現状は`#warning`＋手作業の突き合わせ）

**2. ペリフェラルのクロック源を全数監査**: 「`clock_config.c`が触れないFlexCommが`mcu.cpp`の初期値のまま残る」という同じパターンが、`SPI`（FlexComm1）・`SPI1`（FlexComm6）で実バグとして出て、`Wire2`（FlexComm3）でも疑われた。0.6.0の起票時点で**さらに2件をコードリーディングで発見済み**（どちらもバグ報告を待たずに見つかったもので、先回り監査という0.6の方針の妥当性を裏づけている）:
- **`i2c.cpp`の`LPI2C_MASTER_CLOCK_FREQUENCY`がFlexComm2決め打ち**（`CLOCK_GetLPFlexCommClkFreq( 2u )`）。`Wire2`はFlexComm3なのにFlexComm2の周波数でボーレートを計算している。現在はFlexComm2/3とも`FRO12M`で**偶然一致しているだけ**で、FlexComm1/6がSPI用に48MHzへ移されたのと同じことがFlexComm3に起きた瞬間に4倍ずれる。インスタンス別に解決するよう直す
- ~~**N947のFlexComm5（`Serial1`）に`CLOCK_AttachClk`が無い**~~ **【2026-09-11訂正: この指摘は誤りだった】** `mcu.cpp`が分周だけ設定しているのは事実だが、**attachは`Serial.cpp`側で行われている**——N947の`s_pinMap[]`の`MB_TX`/`MB_RX`エントリが`kFRO12M_to_FLEXCOMM5`を持ち、`Serial`のコンストラクタが`_setup_clock()`経由で適用する。`mcu.cpp`の該当行のすぐ上のコメントにもそう書いてある。**`mcu.cpp`だけをgrepして「無い」と結論し、隣のコメントを読まなかった**のが原因。実測（12MHz）で確定・下記参照
- 上記2件を含め、両ボードの全ペリフェラルについて「どのクロック源を意図しているか」を洗い出して明文化・修正する

**3. `docs/porting_a_new_board.md`を書く**: N947対応の記憶が新しいうちに。書く過程で「ボード追加時に手で直す箇所」が可視化されるので、それ自体を減らす——`arduino_io.h`のボード分岐（`NUM_ANALOG_INPUTS`等）、`mcxPinState`の`ALIAS_NAMES`/`KNOWN_INSTANCES`、`gdb-bridge`のボード別Windows exe（1ボード1バイナリなので3枚目で破綻する）、`boards.txt`/svd/リンカスクリプト/variant src。

**4.（任意）Logic 2 MCPでrelease_checkの一部を自動化**: v0.5.0リリース後にLogic 2のMCP連携がend-to-endで動くことを実機で確認済み（デバイス検出→キャプチャ→I2Cアナライザ追加→デコード済みCSVエクスポートまで自動実行できた）。目視・ロジアナ判定のグループを機械判定に寄せられる。**ボードが増えるほど効く**投資。詳細は「Logic 2 MCP連携の動作確認」セクション参照。

### 項目1完了: 機械的ミスの検出をCIに追加（`.github/scripts/check_repo_hygiene.py`）
0.5で予定しながら落ちていた項目。実機不要で完結する項目から着手するというユーザー方針で最初に実施。**ツールチェーン不要の独立ジョブ`hygiene`**として`regression_check.yml`に追加（数秒で完了、compileマトリクスとは独立に結果が出る）。

**5つのチェックと、それぞれが実在する再発ミスに対応している根拠**:

| チェック | 過去の実績 |
|---|---|
| `version-fields` | `platform.txt`の`version=`と`version.major`/`minor`/`patch`の齟齬。手で3行並べて保守しているため黙ってずれる（マクロが別バージョンを報告することになる） |
| `doxyfile-version` | `Doxyfile`の`PROJECT_NUMBER`更新忘れ——v0.4.1で実際に発生、生成ドキュメントに古い番号のまま入りかけた |
| `comment-terminator` | ブロックコメント内の`*/`による早期終了。**4回踏んでいる**（`GPIO_Type*/bitmask`・`ARD_D*/ARD_A*`・`D0-D19/MB_*/SPI_*/ARD_*`・`release_check/NN_*/`）。毎回「実際のミスとは似ても似つかない場所で出るビルドエラー」で発見していた |
| `mcxpinstate-aliases` | `ALIAS_NAMES[]`と`arduino_pin_by_number[]`の乖離 |
| `changelog-heading` / `package-index-entry` | CHANGELOG確定忘れ、`package_nxp_mcx_index.json`のプレースホルダー追加忘れ（v0.4.0・v0.4.1で2回） |

**`mcxpinstate-aliases`だけは「手作業をCIに移した」以上の価値がある**: `PinState.cpp`の既存`static_assert`は**両テーブルの長さしか見ていない**——ピンの追加・削除は捕まえるが、**個数が同じままの並べ替え・改名は原理的に捕まえられない**。CLAUDE.mdにも「`static_assert`では拾えない稀なケースの保険としてリリースごとに手で突き合わせる」と書いてあった、その手作業を機械化した。実際に`"MB_RX", "MB_TX"`を入れ替えて検証したところ、`static_assert`は通るがこのチェックは2件とも検出した。

**`comment-terminator`の判定方法**: ブロックコメントの状態を追跡し、**「行の開始時点で既にコメント内だった継続行」で`*/`が現れ、その後ろに非空白が続く**場合のみ検出する。`/* n */ int n;`のような単一行での途中終了は正当で頻出するため対象外にしてある。文字列リテラル内の`*/`も読み飛ばす。過去4件は全てこの形（`/** ... */`の継続行の途中）だった。

**リリース時限定チェックの扱い**: `changelog-heading`と`package-index-entry`は、開発途中のブランチでは**正当に未確定**（サイクル進行中はCHANGELOGが`[Unreleased]`または前リリースの見出しのまま、index エントリもまだ無い）。そのまま適用すると毎pushで落ちるため、`--release`フラグで分離し、**`main`とタグでのみ有効**にした。あわせて`update_package_index.yml`の冒頭にも同じ`--release`実行を追加——**エントリ欠落が実際に問題になるのはこのworkflowを走らせる瞬間**で、v0.4.0・v0.4.1ではここが「真因に一切触れないエラー」で落ちていたため、その地点で明示的に言わせるのが最も的確。

**検証方法**: 5つの不具合を実ファイル上で再現→該当チェックが発火することを確認→`git checkout`で復元、を1件ずつ実施。あわせて**正しい状態（0.5.0——確定済み見出しとindexエントリの両方を持つ）では`--release`が通ることも確認**——「常に落ちるだけのチェック」ではないことの裏付け。現状のリポジトリに対しては誤検出ゼロ（53ピンの照合も一致）。

### 項目3完了: `docs/porting_a_new_board.md`を新設
実機不要で完結する2件目。**書く過程で「ボード追加時に手で触る箇所」を実測で洗い出したことが、手順書本体と同じくらいの成果**になった。

**実測した「手で触る箇所」**（`grep`でボード分岐を全数カウント）:
- **`cores/arduino/`の共有ツリー20ファイルがボードごとに分岐している**——`variants/<board>/`を作るだけでは済まない。内訳は「ピン/インスタンステーブル」（`io.h`/`io.cpp`、`Serial.cpp`——分岐10箇所で最多、`i2c.cpp`/`i3c.cpp`/`r01lib_spi.cpp`、`AnalogIn`/`PwmOut`は**クラス定義丸ごと重複**）、「クロックとシンボル名の差異」（`mcu.cpp`、`arduino_tone.cpp`——分周関数名すら`CLOCK_SetClockDiv`/`CLOCK_SetClkDiv`と違う）、「ペリフェラルの有無」（`arduino_i2c.h`の`Wire2`は`#ifdef CPU_MCXN947VDF`内で**A153ではシンボル自体が存在しない**）の3系統
- `boards.txt`は24プロパティ、`variants/<board>/`は`include`(25)/`linker`(1)/`src`(16)/`svd`(1)
- **`gdb-bridge`はボードごとにWindows exeが1本必要**（デバイス文字列を`-ldflags`で焼き込む方式）——`.bat`ラッパーがIDEのcortex-debugで動かないため。**3〜4枚目で破綻するので、そこで作り直す**必要があると手順書に明記した

**手順書に「罠」の節を設けた**——このプロジェクトが実際に代償を払った項目だけを列挙（ALT値の位置カウント方式が2ピンだけ外れる／ピンがテストポイントにしか出ていない／クロックが`mcu.cpp`と`clock_config.c`の2箇所またはどちらにも無い＝同じバグを3回踏んだ／`port_pin_config_t`の位置指定初期化がチップ間で壊れる／静的初期化順序の競合／SDKマクロ名の衝突／`*/`の早期終了）。**「コンパイルが通ったことを動作の証拠にしない」**——ソース配布移行時に114サンプル×2ボードが通ってから実機初回でハングした件——も立ち上げ順序の節に入れた。

**記述の裏取り**: 手順書に書いた具体的主張（A153のLPI2Cは1系統／A153に`Wire2`シンボルが無い／`io.h`の`PWM0`/`PWM1`の`#undef`／`arduino_tone.cpp`の分周シンボル差異）は、CLAUDE.mdの記憶ではなく**実ファイルをgrepして4件とも確認**してから確定させた。内部リンク4本も実在確認済み。

**READMEからの参照は他3ガイドと別の一文にした**——`docs/`の既存3本はコアの**利用者**向け、この手順書はコアを**拡張する側**向けで読者が違うため、同じ列挙に混ぜていない。`TUTORIAL.md`の「Where to go next」には入れていない（チュートリアル読者の次の一歩ではないため）。

**この手順書の真の検証は0.7（A156追加）**——書いた時点では未検証のまま残る。これは当初の計画どおりで、0.7で漏れが判明したらそこで直す。

### 項目2（監査部分）完了: ペリフェラルのクロック源を全数監査——記録の誤り2件を訂正
方針どおり**洗い出しと明文化まで**を実施。修正コミットは実機が触れるときにまとめる。

**構造的な発見: 2ボードは正反対の設定になっている**。`init_mcu()`は自前のクロック設定の**後**に`BOARD_InitBootClocks()`（＝`clock_config.c`）を呼ぶので、`clock_config.c`が触れたものは全て上書きされる。

| | A153 | N947 |
|---|---|---|
| ブートクロック | `BOARD_BootClockFRO96M()` | `BOARD_BootClockPLL150M()` |
| `clock_config.c`のペリフェラルattach | **全て再アタッチ**（FRO_HF_DIVへ） | **一切触れない** |
| `mcu.cpp`のattach | 全て上書きされる＝**デッドコード** | これだけが効いている |
| per-peripheral分周器 | `mcu.cpp`の値が生き残る（`clock_config.c`は設定しない） | 同じ |

**実効クロック源**（全て実ファイルから導出・検証済み）:

| ペリフェラル | A153 | N947 |
|---|---|---|
| `Wire` | LPI2C0 @ 96MHz | FlexComm2 @ 12MHz |
| `Wire1` | I3C0 @ 48MHz (96/2) | I3C1 @ 25MHz (PLL0 150/6) |
| `Wire2` | — | FlexComm3 @ 12MHz |
| `SPI` | LPSPI1 @ 96MHz | FlexComm1 @ 48MHz |
| `SPI1` | LPSPI0 @ 96MHz | FlexComm6 @ 48MHz |
| `Serial1` | LPUART2 @ 12MHz（**`Serial.cpp`側でattach**、実測確認済み。【2026-09-12訂正】当初96MHzと記載していたが誤り——後述参照） | FlexComm5 @ 12MHz（**`Serial.cpp`側でattach**、実測確認済み） |

**記録の誤り2件を訂正**（どちらも実害は無いが、今後の判断を誤らせるもの）:
1. **CLAUDE.mdの「A153の`clock_config.c`が`FRO_HF_DIV`（48MHz）へ上書き」は誤り——実際は96MHz**。48MHzは実際には呼ばれない`BOARD_BootClockFROHF48M`系の値だった。確定手順: `BOARD_InitBootClocks()`→`BOARD_BootClockFRO96M()`（`CLOCK_SetupFROHFClocking(96000000U)`）、`CLOCK_SetClockDiv(kCLOCK_DivFRO_HF_DIV, 1U)`。**`CLOCK_SetClockDiv(name, value)`は`value - 1`をレジスタに書き、読み出し側は`(field & 0xf) + 1`で割る**ため、`1U`は分周1＝96MHzのまま（この意味論を`fsl_clock.c`の実装で確認してから確定させた）
2. **`mcu.cpp`のA153分岐のコメント`/* Attach clock to I3C 24MHZ */`が陳腐化**——`kCLOCK_DivI3C0_FCLK, 2U`＋FRO_HF_DIV 96MHzなので**実際は48MHz**。FRO_HFが48MHzだった頃に書かれたまま残ったもの

**なぜ実害が出ていないか**: A153のI2Cは`CLOCK_GetLpi2cClkFreq()`と**実行時クエリ**なので、源が96MHzでも正しいボーレートを計算する。**クエリするドライバはこの手の食い違いを生き延び、インスタンスを決め打ちするドライバは生き延びない**——これが下記2件の潜在バグの分かれ目でもある。

**残る2件（修正は実機が必要、未着手）**:
- **`LPI2C_MASTER_CLOCK_FREQUENCY`がFlexComm2決め打ち**（N947）: `Wire2`はFlexComm3。**今は両方12MHzなので数値が一致しており、修正しても値が変わらないことを机上で証明できる**——実機確認は通常の`release_check`スイープに畳み込めば足りる
- ~~N947 FlexComm5に`CLOCK_AttachClk`が無い~~ **【2026-09-11・実機で解決、指摘自体が誤りだった】** 実測すると**12MHz**で、これは`Serial.cpp`の`s_pinMap[]`が持つ`kFRO12M_to_FLEXCOMM5`が効いた値だった。`_setup_clock()`は`Serial`のコンストラクタ（静的初期化時）で走るので、`01`が印字する時点で既に適用済み。**修正は不要**——`mcu.cpp`にattachを足そうとしていたが、それをやると同じクロックの設定が2ファイルに分かれ、移植手順書が罠として挙げているパターンそのものになるところだった。`01`の該当行は`checkClock(..., 12000000)`に変更して固定済み。

  **この誤りから得た教訓**: 監査で「設定が無い」と結論する前に、**そのペリフェラルを実際に使っているドライバ側を見ること**。クロックの設定場所は`mcu.cpp`と`clock_config.c`の2箇所とは限らず、**インスタンス単位の設定はドライバが持っている**ことがある。今回は`mcu.cpp`の該当行の真上に「attach itself is also done lazily by `Serial::_setup_clock()`」と書いてあったのに読み落とした

### 追加項目完了: ALT値の先回り全数監査——A153のI2Cに潜在バグ1件を発見・修正
「0.6でこのほかにやっておくべきことは？」というユーザーの問いに対し、**項目2（クロック源監査）と同じ「先回りで一括して洗う」パターンをALT値に適用する**ことを提案し、「1を実行．ref/MCXA1x2-1x3-RM.pdf参照」と指示を受けて実施。ALT値の誤りはこのプロジェクトが**3回踏んで**いる（N947のPWM `P2_2`/`P2_3`、A153のSerial1 D0/D1、N947のI3C1_SDA）。

**権威ある情報源はZephyrのpinctrlヘッダ**（NXP自身のデータから生成されたシリコン正確な定義、`#define <SIGNAL>_P<port>_<pin>  A15X_MUX('<port>',<pin>,<mux>)`形式）。**これは2つのcheckoutに存在する**——`/Users/tedd/dev/ArduinoCore/modules/hal/nxp/dts/nxp/mcx/`と`/Users/tedd/dev/slint-zephyr/modules/hal/nxp/dts/nxp/mcx/`。**私は片方（slint-zephyr）しか見ずに「A153のヘッダは無い」と結論し、1526ページのリファレンスマニュアルPDFを読む方向へ進みかけた**——ユーザーの「A153もZephyr内でN947と同様の定義があったのでは？」という指摘で誤りと判明。**存在しないと結論する前に、両方のcheckoutを確認すること**。指示されたPDF（`ref/MCXA1x2-1x3-RM.pdf`）は結果的に不要になった（そもそもこれは1044バイトのmacOS Aliasで、記録された参照先パスも失効していた——実体は`/Users/tedd/dev/MicroPython/_hardware_info/MCU/`に名前検索で発見）。

**監査結果**:

| ボード | 対象 | 結果 |
|---|---|---|
| N947 | 26ピン全部（PWM 6・ADC 4・I2C/I3C 6・SPI 4・Serial 6） | **全て正しい**——PWMのサブモジュール対応・ADCのA/B side channelマッピングまで含めて一致 |
| A153 | I2Cコンストラクタの4ピンペア | **実バグ2ペア**（下記） |
| C444 | I2Cの2ピンペア | 正しい（PTE0/PTE1 ALT6、PTC2/PTC1 ALT2、どちらも`I2C1_*`と一致） |
| A156 | I2Cの5ピンペア | 正しい（0.7の先行確認も兼ねた） |

**A153のI2Cコンストラクタの潜在バグ**:

| ピンペア | 正しいALT | 修正前 | |
|---|---|---|---|
| `I2C_SDA/SCL` (D18/D19 = P1_8/P1_9) | 3 | 3 | 正しい——**Wireが実際に通る唯一の経路** |
| `MB_MOSI/MB_SCK` (P1_0/P1_1) | 3 | 3 | 正しい |
| `I3C_SDA/SCL` (P0_16/P0_17) | 2 | 3 | **誤り**——ALT3は`LPSPI0_PCS2/PCS3` |
| `MB_SDA/MB_SCL` (P3_28/P3_27) | 2 | 3 | **誤り**——ALT3には何も割り当てが無い |

**なぜA153だけがこの形だったのか（上流の履歴を追って確定）**: **このコードはこのリポジトリで書かれたものではない**。上流r01lib（`/Users/tedd/dev/mcuxpresso/r01lib`）の**最初のコミット`6481a96`（2024-04-03「1st commit」）**に既にこの形で存在し、`717da18`で丸ごと取り込まれたもの。そのコミットでは**N947側も全く同じ形**（`if (...) ; else panic(...)` ＋ `constexpr int mux_setting = 2;`）——つまり**当時の設計そのもの**で、if/elseチェーンは「使えるピンの組み合わせのホワイトリスト（不正なら`panic`）」、ALTは別途1つの定数、という役割分担だった。**ペアごとのALT値が存在したのを畳み込んだのではなく、最初から存在しなかった**。

ペアごとの形に変わったのは`b832404`（2024-12-08「FRDM-MCXA156 support added」）で、理由は差分に明確に出ている——**A156は`LPI2C0`/`LPI2C1`/`LPI2C3`と複数インスタンスを持つため`unit_base`をペアごとに変える必要があり**、枝に中身ができたのでALTも一緒に入った（同じコミットで`LPI2C_MasterInit(EXAMPLE_I2C_MASTER,...)`→`(unit_base,...)`にも変わっている）。**A153はLPI2Cが1系統しかないので、枝の中身を開ける動機が構造的に一度も発生しなかった**——これが取り残された理由。

したがって真の欠陥は「潰したこと」ではなく、**4ペアをホワイトリストに載せた時点で「この4つは全部同じALTか」を確認しなかったこと**。当時実際に使われていたのはD18/D19だけで、そこはALT3で正しかったため、検証する機会が来なかった。

**修正**: ペアごとに`mux_setting`を代入する形（他ボードと同じ）に書き換え。**`mux_setting`を初期化子なしで宣言すると`-Wmaybe-uninitialized`が出る**——`panic()`が`noreturn`でないためelse枝のfall-throughをコンパイラが排除できない。既存のA156分岐が既にそうしているのと同じく、宣言時に初期化して解消した。ついでにC444分岐のpanicメッセージがA153からのコピペのままだったのも訂正（**文字列のみ、機能値は一切触れていない**）。

**この監査で何が実証されたか**: 「ALT値の位置カウント方式は信用しない」という教訓が既にドキュメント化されていても、**過去に書かれたコードを遡って洗い直さない限り、既に入っている誤りは残り続ける**。今回のバグは3件の既知ALTバグより古い時期の書き方で、Wireの経路が1本しか使われていないために5バージョン以上気づかれずに残っていた。

### ALT監査の完了（A153の残り全数）と、同型の潜在バグ1件の修正
「このほか0.6でやっておくべきことは？」への回答として、まず**A153で未監査だった残り**をZephyrヘッダで洗った。結果は**全て正しい**:

| 対象 | 結果 |
|---|---|
| PWM `P3_6`〜`P3_11` | ALT5 ✓。**サブモジュール/チャンネル対応も6本全て一致**（`P3_6=PWM0_A0`→sm0/chA … `P3_11=PWM0_B2`→sm2/chB） |
| `Serial` D0/D1 (`P1_4`/`P1_5`) | LPUART2 ALT3 ✓ |
| `Serial` MB_TX/MB_RX (`P3_15`/`P3_14`) | LPUART2 ALT2 ✓ |
| ADC ALT0 / I3C ALT10 | 実機検証済みの経路（`r01lib_I3C.ino`・analogRead精度確認） |

副産物として`MB_SDA`/`MB_SCL`=`P3_28`/`P3_27`=`LPI2C0` **ALT2**、`P0_16`/`P0_17`=`LPSPI0_PCS2/PCS3` **ALT3**も独立に再確認——直前のi2c.cpp修正の裏付けになった。

**記録の訂正**: CLAUDE.mdは「A153のMikroBus `Serial1`はLPUART2競合のため**物理的に不可能**」と書いてきたが、`Serial.cpp`のA153 `s_pinMap[]`には`{ MB_TX, MB_RX, LPUART2, ALT2 }`エントリが**実在**し、`Serial(MB_TX, MB_RX)`は解決する。正しくは「**構築はできるが、D0/D1の`Serial1`と同じLPUART2なので共存できない**」——だから`arduino_serial.cpp`がD0/D1側だけをグローバルに置いている。値自体は上表のとおり正しい。

**見つかった潜在バグ（修正済み）**: `r01lib_spi.cpp`の`cs_manual_control()`が、CSをLPSPIのハードウェアPCS機能へ渡す際のALTを**`2`決め打ち**にしていた。`mux_setting`はN947のMikroBusで**3**になる（`P3_23`=`FC6_P3`=ALT3）のに追従していない——**A153のI2Cと全く同じ「ペアごとに違う値を定数1つで済ませた」形**。

- **今日は到達不能**: `cs_manual_control()`の呼び出し元はコンストラクタ1箇所のみで、常に`true`（＝ALT0、プレーンGPIO）を渡す。`false`を渡すコードはリポジトリ全体に存在しない（`grep`で確認）。つまり誤った定数が実際に使われたことは一度もない
- **修正**: コンストラクタが実際に使ったALTを`peripheral_mux`メンバに記録し、`cs_manual_control()`はそれを復元する。C444分岐の`cs_manual_control()`は元から`pin_mux()`を触らない（C444はCSをハードウェアPCSにしない）ため変更不要——ただし対称性のためC444コンストラクタでも`peripheral_mux`は初期化した
- 両ボードで`--warnings all`警告ゼロ、`hello_world`のサイズは**完全に不変**。SPIを通す全13サンプル×両ボードをコンパイル確認（失敗は既知の3件のみ: `test_Wire2_frequency_accuracy_N947`のA153＝N947専用の設計どおり、`test_combined_peripherals`と`release_check/21`の外部`P3T1755.h`欠落＝CIスタブを与えれば両ボードとも警告ゼロで通ることを確認）

**この2件で言えること**: 「ペアごとに違う値を1つの定数に畳む」形は、**その定数が実際に使われる経路が1本しかないときに生き残る**。A153のI2CはWireがD18/D19しか通らないため、`cs_manual_control`はそもそも`false`が呼ばれないため。**到達不能なパスは、動かして見つかることが原理的にない**——先回りの全数監査でしか出てこない。

### 追加項目完了: `docs/api/`の陳腐化をCIで検出（6つ目のhygieneチェック）
リリース準備チェックリストの項目3（Doxygen再生成）を**忘れて2回踏んだ**（v0.4.0＝mcxPinState/バージョンマクロ追加分が丸ごと欠落、v0.4.1＝`mcu.cpp`のクロスリファレンス行番号がずれたまま）ので、機械化した。

**タイムスタンプではなくコミットで比較する**——`git clone`直後は全ファイルのmtimeが同一になるため、mtimeでは何も分からない。判定は既存の`mcxPinState`照合と同じイディオム:

```
docs_commit = git log -1 --format=%H -- docs/api
git log --oneline <docs_commit>..HEAD -- <DoxygenのINPUT> Doxyfile
```

空でなければ「docs/apiを最後に生成した後にソースが動いた」＝陳腐化。**再生成とソース変更を同じコミットに入れる通常の運用では`docs_commit`がそのコミット自身になり、`docs_commit..HEAD`から除外されるので誤検出しない**。

- **監視対象は`Doxyfile`の`INPUT`タグから読む**（ハードコードしない）——Doxygenの入力先を変えたときにチェックだけ古いディレクトリを見続ける事故を防ぐ。`Doxyfile`自身も監視対象に含めた（設定を変えれば出力も変わるため）
- **`--release`ゲート**: 開発サイクル中は生成物が遅れているのが正常なので、`changelog-heading`/`package-index-entry`と同じく`main`とタグでのみ有効
- **`SOURCE_BROWSER=YES`なのでコメントだけの編集でも出力が動く**——だから「ソースが変わった＝要再生成」で正しい

**CIのcheckout深さ**: コミット比較はshallow cloneでは答えが出ない。かといってこのリポジトリの履歴は**約145MB**（`variants/frdm_mcxa153/lib/*.a`の66MBが今も履歴に残っている）ので、毎pushで全取得するのは割に合わない。`hygiene`ジョブのcheckoutを**リリースセットが走るときだけ`fetch-depth: 0`**にする条件式を入れた。`update_package_index.yml`は元から`--release`を無条件実行するので`fetch-depth: 0`固定。

- **GitHub式の罠**: `cond && 0 || 1`は**常に1**になる（式評価で裸の`0`はfalsy）。`'0'`/`'1'`と文字列にして回避——ワークフローにもコメントで明記した
- shallow cloneで`--release`を走らせた場合は**黙ってスキップせず`fail`**にした（「検証できなかった」ことこそ、このチェックが防ごうとしている見落としそのものなので）

**検証（両方向を確認）**:
- 現在の`0.6.0-dev`（i2c.cpp/r01lib_spi.cppを触った後、Doxygen未再生成）→ **正しく落ち**、原因コミット4件を名前付きで表示
- **`0.5.0`タグの状態をworktreeに出して現行スクリプトを実行→`doxygen-freshness`は通る**——「常に落ちるだけのチェック」ではないことの裏付け
- `--depth 1`のcloneでshallowガードが発火、通常セット（非release）はshallowでも通ることも確認

### 追加項目完了: `gdb-bridge`のボード別バイナリ・ボード別ランチャーを廃止
移植手順書に「**1ボード1バイナリなので3〜4枚目で破綻する**」と書いた項目。0.7でA156が3枚目になるので、その前に片付けた。

**鍵になった一次情報**: arduino-cliの`service_debug.go`を実際に読み、pipeモードのコマンド組み立てが

```go
fmt.Fprintf(&serverCmd, ` -s "%s"`, cfg)          // scripts_dir
fmt.Fprintf(&serverCmd, ` --file "%s"`, script)   // 各script
serverCmd.WriteString(` -c "gdb_port pipe"`)
```

と、**`-s`と`--file`も渡している**ことを確認した——CLAUDE.mdの過去の記録（v0.4.0のgdb-bridge実装時）はこの2つを書き落としており、「pipeモードにはスクリプト引数が来ない」と読める状態だった。cortex-debug側は`-s <dir> -f <script>`。つまり**両経路ともスクリプトのパスを持っている**ので、そこにデバイス文字列を置けば1バイナリで足りる。

**新しい構成**:
- `tools/gdb-bridge/<board>.cfg`（`a153.cfg`/`n947.cfg`）に`# gdb-bridge-device: MCXxxxx:FRDM-MCXxxxx`の1行。`boards.txt`が`debug.server.openocd.script`でボードごとに指す（従来は`platform.txt`で共有の`dummy-openocd.cfg`）
- `main.go`は`-s`/`-f`/`--file`（cortex-debugとarduino-cliで綴りが違うので**両方受ける**）を拾ってそのファイルを読む。`-ldflags -X main.defaultDevice=...`の焼き込み機構は廃止
- ランチャーも**ボード非依存の`launch.sh`1本**に（`launch-a153.sh`/`launch-n947.sh`を廃止）。`boards.txt`のWindowsは共有の`gdb-bridge-windows-amd64.exe`を直接指す（`.bat`を経由しない理由＝cortex-debugのspawn問題は従来どおり有効）
- 先頭引数が`-`で始まらなければ**デバイス指定の明示的な上書き**として扱う——手動でのコマンドプロンプト診断（Windowsのデバッガ不具合を切り分けたときに実際に役立った手段）を残すため

**これで、ボード追加時に触るのは`.cfg`1つと`boards.txt`2行だけ**。クロスコンパイルもスクリプト追加も不要になった。移植手順書の該当節も書き換えた。

**踏みかけた罠（今後のために）**: ユーザーのグローバル`~/.config/git/ignore`に`*.exe`があり、新しい`gdb-bridge-windows-amd64.exe`が**黙って追跡対象外**になっていた（旧exeは`git add -f`で入れられていたと推測）。気づかなければ**リリースzipからWindowsバイナリだけが消える**。リポジトリの`.gitignore`に`!hardware/nxp/mcx/tools/gdb-bridge/*.exe`を追加して打ち消した——**リポジトリの`.gitignore`はグローバルの`core.excludesFile`より優先される**ので、これで誰の環境でも取りこぼさない。

**検証（実機なしで確認できる範囲）**:
- `arduino-cli debug --info`が両ボードとも`launch.sh` + 正しい`<board>.cfg`を解決
- バイナリを**arduino-cli形式**（`-s DIR --file a153.cfg -c "gdb_port pipe"`）・**cortex-debug形式**（`-c "gdb_port 50000" ... -s DIR -f n947.cfg`）の両方で起動し、LinkServer自身が`Selected device MCXA153:FRDM-MCXA153`/`MCXN947:FRDM-MCXN947`と正しいボードを選ぶことを確認（実機未接続なのでその先で停止するのは想定どおり）
- スクリプト引数なしでは明示的なエラー、先頭引数での上書きも動作
- 5構成すべて再ビルド（`gofmt`差分なし・`go vet`クリーン）

**未実施＝実機が要る**: IDEの「デバッグ」ボタンからのフルセッションを**macOS・Linux・Windowsで1回ずつ**。ここは起動経路そのものを変えたので、リリース前に必ず通すこと。

**【2026-09-10訂正】当初ここに「macOSとWindowsで1回ずつ」と書いたが誤り——Linuxも要る**。`boards.txt`に`.linux`の上書きが無いためmacOSとLinuxは同じ`launch.sh`を起動するが、**共通なのはその1層だけ**で、`launch.sh`は`uname -s`で別バイナリ（`gdb-bridge-linux-amd64`）を選び、`findLinkServer()`の探索も別分岐（macOS=`/Applications/LinkServer*`最新版、Linux=`/usr/local/LinkServer/LinkServer`→`/usr/local/LinkServer_<ver>`→PATHの3段）を通る。**分かれているのは、いちばん外しやすいファイルシステム配置依存の部分**。0.4.0でLinuxのデバッガ確認は取れているが、あれは`launch-a153.sh`/`launch-n947.sh`（現在は削除済み）時代のものなので持ち越せない。

### 機能追加: `analogWrite()` を非PWMピンでSOSにしない（AVR流フォールバック）
「0.6で機能追加をするなら何が候補か」という問いから、対応表と実コードを洗って出てきた項目。**互換性の実バグ**だった。

**症状**: `analogWrite(D9, 128)` は `PwmOut` のコンストラクタに入り、`resolve_pin()` が `s_pins[]` に無いピンで `_pin = -1` を返し、`panic( "PwmOut: unsupported PWM pin" )` ——**SOS点滅でスケッチが死ぬ**。`analogWriteFrequency()` も同じ経路。

**影響範囲が広い理由**（ALT監査の副産物として確定した事実）:

| ボード | D0〜D13 でFlexPWMに繋がるピン |
|---|---|
| A153 | **D3(P3_0)・D7(P3_1) のみ**。しかも`PWM0_A0`/`PWM0_B0`＝既存`PWM5`/`PWM4`(P3_6/P3_7)と**同じチャンネルの別ルート**で併用不可 |
| N947 | **ゼロ**（D0〜D13のどれにもFlexPWM代替が存在しない） |

つまり`analogWrite(9, ...)`のような**古典的Arduinoの書き方は、このボードでは原理的にPWMになりえない**。にもかかわらず、それが「無反応」ではなく「起動即SOS」だった。

**本家2実装を一次情報で確認**（どちらも致命的にはしない、が挙動は違う）:
- **AVR** (`wiring_analog.c`): `pinMode(pin, OUTPUT)`のうえ、タイマーの無いピンは`case NOT_ON_TIMER: if (val < 128) digitalWrite(LOW) else HIGH`
- **UNO R4 / renesas** (`analog.cpp`): `PwmOut::begin()`失敗時に`ptr = nullptr`とし、`if (ptr != nullptr)`で**黙って何もしない**

**採用したのはAVR流**——観測可能な方が「PWMになっていない」と即座に分かるため。

**実装で外しやすかった点**:
1. **`pinMode()`/`digitalWrite()`は自分でリナンバリングする**。`analogWrite()`内では既に生ピン値なので、そのまま渡すと**二重変換**になる。変換前の引数を`arduino_pin`に退避して渡すようにした
2. **このコアは`pinMode()`を呼ばないと`digitalWrite()`が効かない**（起動時ALT固定ピン対策でALT0へ再muxする実装）ので、AVRと同じくフォールバック時に`pinMode(OUTPUT)`が必須
3. **しきい値は128固定ではなく`(max_value + 1) / 2`**。`analogWriteResolution()`で1〜16bitに変わるため、12bitで`analogWrite(pin, 2000)`が消灯扱いになるのは誤り
4. **`value == 0` / `max` をdigitalWriteへ短絡させるAVRの最適化は採用しない**——`PWM0`〜`PWM5`の既存挙動（FlexPWMでduty 0.0/1.0）を変えてしまい、実機検証済みの部分に回帰リスクが出る。**変更は非PWMピンの経路だけに閉じた**
5. 判定には`PwmOut::is_pwm_pin()`を新設（`s_pins[]`を引くだけの静的関数、両ボードのクラス定義に各1つ）。既存の`digitalPinHasPWM()`マクロは**リナンバリング後**の番号で判定するため、この位置では使えない

**`analogWriteFrequency()`は panic のまま残す**——ここは一度「黙って戻る」にしたが、**誤りだったので直した**（下記）。

### 続き: `mcx_RCServo` との干渉が判明し、`analogWriteFrequency()` を panic に戻した
ユーザーから「Servoは現在の名前は `mcx_RCServo` だと思ったが？」と指摘され、**`/Users/tedd/dev/Arduino/libraries/mcx_RCServo/` に既に存在する**ことが判明（v1.0.0、`teddokano/mcx_RCServo`として公開済み、MIT、`architectures=mcx`、`SG90`/`FS90R`を`PositionServo`/`RotationServo`経由で提供、READMEに`PWM0`〜`PWM5`制約も明記済み）。**私が「ゼロから作る候補」として扱っていたのが誤り**——同梱の検討だけが残っている状態だった。

**そして上の変更がこのライブラリを壊す方向に効くと分かった**。このライブラリは`analogWriteFrequency()`→`analogWrite()`で駆動している:

```c
mcx_RCServo::mcx_RCServo(...) {
    analogWriteFrequency( pin, pwm_frequency_hz );   // 50Hz
    analogWriteResolution( resolution );             // 既定16bit
}
void mcx_RCServo::position( double p ) {
    analogWrite( pin, lround( pos * pwm_duty_range + pwm_duty_min ) );
}
```

`SG90 servo(D9);`のようにPWM非対応ピンを渡すと、**変更前はpanic（SOS）で即座に分かった**のが、**変更後は`analogWriteFrequency`が黙って無視され、`analogWrite`のduty値（16bitで50Hz・パルス0.5〜2.4msなら1600〜7900程度）が中点32768を大きく下回るため常にLOW**——サーボが何も言わずに一切動かない状態になる。**「即座に原因が分かるSOS」を「無言で動かない」に置き換えてしまっていた。**

**修正**: `analogWriteFrequency()`だけpanicに戻した。判断の分かれ目は:
- `analogWrite()`は**標準API**で、AVRに「タイマーが無ければ`digitalWrite`」という確立した挙動がある。移植スケッチは任意のピンを渡してくるのでフォールバックが正しい
- `analogWriteFrequency()`は**このコア独自の拡張**（Teensy由来）。移植コードが偶然呼ぶことはなく、呼ぶ人は明確にPWMを要求している。しかもこのコアの既存の作法（`AnalogIn`/`PwmOut`/`Serial`/`I2C`/`I3C`はいずれも非対応ピンでpanic）とも一致する

**「フォールバックしない」ことは「黙る」ことを要求しない**——ここを混同していた。

**あわせてファイル構造を整理した**（ユーザー指示「ツギハギのコードにならないように」）。同じ「リナンバリング→範囲チェック→遅延生成」が3関数に散らばっていたのを、`raw_pin()`（Arduino番号→生ピン、範囲外は`-1`）と`pwm_for()`（PwmOutを取得、FlexPWMが届かなければ`nullptr`）の2つに集約。結果:
- `analogWrite()`の`arduino_pin`退避用シャドウ変数が不要になった——**二重リナンバリングの罠が構造的に消えた**（生の値を同じ変数に入れ直さないため）
- `raw_pin()`に範囲チェックを入れたことで、`arduino_pin_by_number[]`への**範囲外読み出し（既存のUB）も解消**
- 154行→144行

**`mcx_RCServo`側にはガードを足していない**。コアのpanicメッセージが`"analogWriteFrequency: pin has no PWM -- use PWM0-PWM5"`と既に具体的で、ライブラリ側に二重の検査を置くのはまさに避けたい継ぎ足しになるため。

**回帰スイープの方法について（重要な訂正）**: この作業中、`xargs -P 4`による並列スイープが**偽の失敗を出す**と判明した。コアのソースを変えた直後に走らせると、4プロセスが同じ`core.a`ビルドキャッシュを同時に作り合って競合する——`hello_world`のような確実に通るスケッチまでFAILになり、**実行のたびに失敗する顔ぶれが変わる**（1回目3件→2回目9件→3回目11件、しかも全てA153側）。キャッシュを温めてから再実行しても解消しなかった。**単体で実行すれば全て通る**ことを個別に確認して切り分けた。

CLAUDE.mdには以前「並列化した`xargs -P 4`版で実施——逐次実行より大幅に高速」と記録していたが、**結果を信用してはいけない**。CI の`compile_examples.sh`が逐次なのは正しい。逐次で走らせ直したところ**129 OK / 3 FAIL**（既知の`_N947`専用サンプルをA153でコンパイルした分のみ）と、期待どおりの結果になった。**今後の回帰スイープは逐次で行うこと。**

**検証**: `release_check/01`（配線不要・自動判定）に7項目を追加。**そこへ到達できること自体がpanicしない証明**になり、さらにD2を出力に駆動して`digitalRead()`で読み戻すことで「本当に駆動されたか」まで自動で確認する。12bit時のしきい値追随も含む。両ボード`--warnings all`で警告ゼロ。

`API_COMPATIBILITY.md`も更新——従来「専用ピン`PWM0`-`PWM5`」としか書いておらず、**他のピンに渡したときどうなるかを一切述べていなかった**。フォールバックは黙って効くので、明記しないと「動いているつもりでPWMになっていない」という別種の混乱を生む。

### `mcx_RCServo` を `mcxRCServo` にリネームして同梱
ユーザーの指摘で**既存ライブラリの存在を見落としていた**ことが判明した経緯（上記`analogWrite`の項参照）を受け、「クラス名も一緒に変える．同梱する」との判断で実施。

**リネーム（上流リポジトリ側の作業）**: `mcx_RCServo` → `mcxRCServo`。**今が最も安いタイミング**だった:
- `arduino/library-registry`の`repositories.txt`を確認したところ、**`mcx_RCServo`も`mcxPinState`もArduino Library Managerに未登録**——登録が壊れる心配が無い
- GitHubは旧URLのリダイレクトを維持する。v1.0.0のみで利用者も実質いない

方向は「`mcxPinState`が既に同梱・公開済みで動かしにくいので、動かしやすい方を揃える」。**基底クラス名`mcx_RCServo`自体**も一緒に変えた（ライブラリ名だけ変えてクラスを残すと不整合が移動するだけなので）。波及: リポジトリ名・ディレクトリ名・`library.properties`の`name=`/`url=`・`src/mcx_RCServo.h`/`.cpp`のファイル名・インクルードガード`MCX_RCSERVO_H`・README×2・`keywords.txt`。全ファイルLFであることを確認してから一括置換、残存0件。上流リポジトリで`5feea29`としてコミット（**push・GitHubリポジトリ名変更は未実施**）。

**同梱**: `mcxPinState`と同じ前例に従い、`.gitignore`以外の追跡ファイル全部を`hardware/nxp/mcx/libraries/mcxRCServo/`へrsync（996KB、うち912KBは`img/`——`wiring.png`は配線図なので実用的価値が高いと判断して除外しなかった）。上流と一致することをdiffで確認済み。`--library`指定なしで両ボードともコンパイルできることを確認＝**プラットフォーム同梱ライブラリとして正しく解決されている**。

**同梱の最大の理由は配布ではなくCIの回帰検出**。このライブラリは`analogWriteFrequency()`→`analogWrite()`で駆動しているので、同梱すれば`examples/`（`SG90_basic`/`SG90_moves`/`FS90R_rotate`）が毎pushでコンパイルされる。**今回の干渉を見つけたのはユーザーの指摘であってCIではなかった**——同じことが二度起きないようにする投資。

**`compile_examples.sh`を一般化した**: 従来`libraries/mcxPinState/examples`を名指ししていたのを`libraries/*/examples`のglobに変更。**同梱ライブラリを増やすだけでCIに載る**ようになり、名前の追加漏れという新しい失敗経路を作らずに済む。fast tierの検出数15→19本を確認。

**リネーム・同梱とも完了**: GitHubリポジトリを`teddokano/mcxRCServo`へリネーム（旧URLは301でリダイレクトすることを確認）、上流コミット`5feea29`をpush、同梱側`library.properties`の`url=`が200を返すことを確認。**ユーザーがArduino IDEで同梱版のサンプルが表示されることも確認済み**（`mcxPinState`同梱時と同じ確認）。

**リリース前チェックには入れない**（実物のサーボが要る）。`examples/release_check/README.md`の「Not covered here」に理由付きで記載——「CIは毎pushでコンパイルするが、軸が回るのを見ることはできない」。

### hygieneチェックを2件追加（`platform-paths`・`mcxpinstate-verified`）
0.6のCI候補として残っていた2件。どちらも実機不要。

**`platform-paths`（毎push）**: `boards.txt`/`platform.txt`がプラットフォーム内に名指ししているファイルが**実在し、かつgit追跡下にある**ことを確認する。

**追跡下であることが本題**。リリースzipは`git archive HEAD:hardware/nxp/mcx`なので、**追跡外のファイルは黙ってzipから消える**。しかもローカル開発用symlinkは作業ツリーを指しているのでファイルはそこにあり、**ローカル検証は全部通る**——壊れているのは配布物だけ、という気づきにくい形になる。gdb-bridgeのボード非依存化のときに実際にこれが起きかけた（新しい`gdb-bridge-windows-amd64.exe`がユーザーのグローバル`~/.config/git/ignore`の`*.exe`で追跡外になっていた）。気づかなければ**Windowsユーザーだけデバッガが起動しないzip**が出ていた。

**パスの集め方はハードコードしていない**——各プロパティ値をビルドシステムと同じようにトークン分割し、`{runtime.platform.path}`/`{build.variant.path}`/`{build.core.path}`を解決して、**プラットフォームディレクトリ配下に着地したトークンだけ**を拾う。`{build.path}`や`{compiler.path}`のようにビルド時にしか決まらないものは**未解決の`{`が残るので自動的に落ちる**——除外リストを持たずに済んでいる。実際に11件を検出:

| 出どころ | 拾ったパス |
|---|---|
| `debug.server.openocd.path` / `.windows` | `tools/gdb-bridge/launch.sh` / `gdb-bridge-windows-amd64.exe` |
| `scripts_dir` ＋ `.script` | `tools/gdb-bridge/`・`a153.cfg`・`n947.cfg` |
| `debug.svd_file` | `variants/<board>/svd/*.svd` |
| `tools.linkserver.upload.pattern` / `.windows` | `tools/upload.sh` / `upload.bat` |
| `recipe.c.combine.pattern`の`-T`引数 | `variants/<board>/linker/MCXxxx.ld` |

最後の1件は**名指ししていないのに拾えた**——リンカスクリプトはレシピ文字列の中に埋まっているが、トークン分割方式なので自然に出てくる。ボードを増やしても`frdm_*.`プレフィックスで自動追随する。

**`scripts_dir`＋`script`だけは特別扱い**（cortex-debugもarduino-cliも`-s DIR -f FILE`と別々に渡すので、どちらのプロパティ単体でも完全なパスにならないため、明示的に結合している）。

**`mcxpinstate-verified`（リリース時のみ）**: `PinState.cpp`の`MCXPINSTATE_VERIFIED_AGAINST`が`platform.txt`のバージョンと一致することを要求する。効く理由が2つある:
1. **この`#warning`はユーザーのビルドでも出る**。定数が古いまま出荷すると、mcxPinStateのサンプルをコンパイルした全員に警告が見える。CIは`--warnings all`なのでログには出るが、**警告なのでジョブは緑のまま**通ってしまう
2. **`KNOWN_INSTANCES`はどこからも機械チェックされていない**。既存の`mcxpinstate-aliases`が毎push照合しているのは`ALIAS_NAMES`だけで、各ペリフェラルのピン集合を持つ`KNOWN_INSTANCES`は対象外——**定数を上げた記録が「人が見た」唯一の証拠**になる

**検証（4件とも実際に壊して確認）**: (1) `a153.cfg`を一時退避→「存在しない」で発火、(2) `.exe`を`git rm --cached`（実際に踏んだケースの再現）→「存在するが追跡外」で発火、(3) 定数を`0.5.0`に戻す→発火、(4) 正しい状態では両方とも通る。**workflowの変更は不要**——既存の`check_repo_hygiene.py`／`--release`の呼び出しにそのまま乗る。`platform-paths`は`git ls-files`（indexを読むだけ）なので`doxygen-freshness`と違い**shallow cloneでも動く**ことも確認済み。

### gdb-bridge board-agnostic化の実機検証（macOS、両起動経路とも完了）
ボード非依存化のあと未検証だった項目。**macOSはIDEのボタンを押す前の部分まで、実機A153で両経路とも通した**（開発用symlink`0.6.0-dev`が作業ツリーを指しているので、リリースzipを作らずにそのまま検証できる）。

- **プロパティ解決**: `arduino-cli debug --info`が`tools/gdb-bridge/launch.sh` ＋ Script `a153.cfg` ＋ SVDを正しく解決（新方式のボード別`.cfg`が効いている）
- **pipeモード**（`arduino-cli debug`の経路）: `load`で44000バイト書き込み→リセット→`break loop`→`continue`→**`loop()`のブレークポイントに到達、`hello_world.ino:18`とソース行まで解決**
- **TCPサーバーモード**: `-c "gdb_port 50077" ... -s DIR -f a153.cfg`で起動→**cortex-debugの正規表現が待つ`Info : Listening on port 50077 for gdb connections`を出力**→gdbを`target extended-remote localhost:50077`で接続→`load`→ブレークポイント到達まで確認。**【訂正】ここに当初「IDEと同じ引数の並び」と書いたが誤り**——`-s`に渡す値が実物と違っており、それが下記のバグを隠していた

**同一の共有バイナリが両経路を自動判別し、デバイス文字列は`a153.cfg`から読めている**——ボード別exe・ボード別ランチャーを廃止した設計が実機で成立していることの確認になった。

**残り**: **Windowsは`0.6.0-rc2`のステージングで実機確認完了**（下記参照）。**Linuxも2026-09-12にA153・N947両方で確認完了**——`findLinkServer()`のLinux分岐（`/usr/local/LinkServer/LinkServer`→`/usr/local/LinkServer_<ver>`→PATHの3段）が実機を通った初回。これで**macOS・Windows・Linuxの3プラットフォームすべてでIDE内蔵デバッガの動作確認が完了**。

**手動でgdb-bridgeを起動したあとはプロセスを掃除すること**: `crt_emu_cm_redlink`（セッションごと）と`redlinkserv`（LinkServerの常駐デーモン）が残る。0.4.0でも`crt_emu_cm_redlink`の残留に詰まった記録がある。`pkill -f crt_emu_cm_redlink; pkill -f redlinkserv`で戻せる。

**Linux向けの事前チェック（インストール不要）**: `gdb-bridge-linux-amd64`と`a153.cfg`を同じフォルダに置いて`./gdb-bridge-linux-amd64 -c "gdb_port 50055" -c "telnet_port 0" -s "$PWD" -f a153.cfg`を実行するだけで、**一度も実行されていない`findLinkServer()`のLinux分岐**（`/usr/local/LinkServer/LinkServer`→`/usr/local/LinkServer_<ver>`→PATHの3段）が通るかを、IDEもzipも使わずに確認できる。見つからなければ`gdb-bridge: LinkServer not found`と明示的に言う。ただし**IDEがspawnできるかまでは分からない**——Windowsで壊れたのはまさにそこ（ECONNRESET）だった。

### 実機バグ発見・修正: IDEからは`.cfg`を見つけられなかった（board-agnostic化の詰め）
上記の検証を通した直後、ユーザーがArduino IDEの「デバッグ」ボタンを押したところ**起動に失敗**（`OpenOCD: GDB Server Quit Unexpectedly`）。gdb-serverタブのログに`gdb-bridge: could not determine which board to debug`が出ていた。

**IDEが実際に渡してくる引数が、こちらの想定と違っていた**（ログから逐語で判明）:

```
launch.sh -c "gdb_port 50000" -c "tcl_port 50001" -c "telnet_port 50002"
  -s /private/var/.../Blink                                   ← スケッチのビルドディレクトリ
  -f ".../cortex-debug/extension/support/openocd-helpers.tcl" ← IDE自身のヘルパーが先頭に入る
  -f a153.cfg                                                 ← 裸のファイル名
```

つまり**cortex-debugは`-s`を自分のスケッチビルドディレクトリで上書きし、自前のヘルパースクリプトを先頭に差し込む**。`boards.txt`側の`debug.server.openocd.scripts_dir`は**そのまま渡ってこない**。`deviceFromScripts()`は`-s`とだけ結合していたので、`a153.cfg`に永遠に辿り着けなかった。

**修正**: スクリプトの探索先を3段にした——(1)`-s`との結合（arduino-cliはここで当たる）、(2)そのまま（絶対パス・cwd相対）、(3)**このバイナリ自身のディレクトリ**。`.cfg`はバイナリと同じ場所に置くと決めてある＝**このリポジトリが管理しているレイアウト**なので、IDEが`-s`に何を入れてこようと影響を受けない。エラーメッセージにも探索したディレクトリを出すようにした。

**なぜ私の検証をすり抜けたか（testing gapとして記録）**: 私は`-s`に**gdb-bridgeのディレクトリ**を渡して試していた。CLAUDE.mdに記録されていた引数の形（0.4.0時点の調査メモ）をなぞったもので、**実物のIDEが送る形ではなかった**。当時のgdb-bridgeは引数を一切読まなかったので`-s`が何であっても動き、記録が実物とずれていても誰も困らなかった——**引数を読むように変えた瞬間に、その古いメモが有害になった**。決定打はユーザーが貼ったIDEのログそのもので、そこに答えが全部書いてあった。**再現用の引数はドキュメントの記憶からではなく、実物のログから取ること。**

**検証（5経路、実機A153接続下）**: IDE形式（`-s`=一時ディレクトリ・helper先頭）でa153/n947とも`Selected device`まで到達、arduino-cli形式も従来どおり、手動診断用の明示的上書きも、スクリプト無しのエラーも期待どおり。**修正後、ユーザーがArduino IDEの「デバッグ」ボタンからA153・N947の両方で実際に動作することを確認**——`main.go`にボード固有の分岐は一切無く（grepで0件）、ボード差は`boards.txt`の`script=<board>.cfg`と`.cfg`内のデバイス文字列だけなので、これで**macOSはIDE経由のフルセッションまで両ボード検証済み**。

### Debug Consoleに出る4つのメッセージは全て無害と確定（実機で再現・切り分け済み）
ユーザーがmacOSのIDEデバッグセッションのDebug Consoleにエラーが出ているのを見つけ、「見逃していた」と報告（N947、`0.6.0-dev` symlink経由）。**セッション自体は正常**と実機で確定させた。

**切り分け方法**: cortex-debugと同じ引数形・同じコマンド順（**load より前に`monitor reset halt`**）をヘッドレスで再現:

```
STEP1 monitor reset halt (load前) → Failed to reset ... Ec(06)   ← 報告と同じ
STEP2 load                        → Start address 0x00000318, 46956 bytes 書き込み成功
STEP3 monitor reset halt (load後) → Processor connection reset    ← 今度は成功
STEP4 info symbol $pc             → ResetISR in section .text     ← リセットベクタに着地
STEP5 break loop + continue       → Breakpoint 1, loop () at hello_world.ino:18
```

| 表示 | 正体 |
|---|---|
| `0x20018040 in ?? ()` | **load前のアタッチ時点のPC**。ELFを一切指定せずに実行しても同じ行が出るので、プログラムとは無関係 |
| `Failed to reset to initial execution state - Ec(06)` | **cortex-debugがloadより前に`monitor reset halt`を送る**（OpenOCDの作法）。LinkServerはイメージアドレスを知らないのでsoft resetできない。**load後の同じコマンドは成功する** |
| `warning: (Internal error: pc 0x318 in read in CU, but not in symtab.)` | **0x318は`ResetISR`**（`info symbol $pc`で確認）。PCがリセットベクタに居る間gdbのDWARF参照が毎回出す。**A153でも`pc 0x1d4`で同じものが出ており、そのときもブレークポイントは正常に当たっていた** |
| `Processor connection reset` | **load後のリセットが成功した**ときのLinkServerのメッセージ。失敗ではない |

**つまりcortex-debugが「相手はOpenOCDだ」と思って喋っている順序の副作用**で、実害はない。Debug Consoleの色（青/赤）は重要度と対応していないため、見た目では判断できない。

**本物の失敗との見分け方**——このノイズが実際の障害を隠しうるので明記しておく: **load後のリセットまで失敗していればPCは`ResetISR`にならず、ブレークポイントも当たらない**。`Processor connection reset`が出て、その後ブレークポイントで止まっていれば正常。

**`monitor reset halt`側の修正は入れない**。gdb-bridgeで握り潰すことは理屈上できるが、**現に動いている経路にバイト中継以上の介入を入れるリスクに見合わない**。

**ただし`warning: pc 0x318 ...`だけは後日ユーザーの「ステップ実行ごとに出るのは気持ちが悪い．潰しておけない？」を受けて根治した**——下記「DWARF 5に切り替えて…」節参照。**上の「無害だが消せない」という当初の結論は、消せる方を調べ切っていなかった**という点で不十分だった。

**この調査中に再確認した既知の挙動**: LinkServerのgdbserverは**最初のTCPクライアントが切断した時点でセッションごと終了する**（0.4.0で記録済み）。失敗したgdb接続のあとは`gdb-bridge`から起動し直す必要がある。

### ステージング: Windows/Linuxのデバッガ確認用に`0.6.0-rc1`をプレリリース
ユーザーから「Windowsでのデバッガ確認を行うのでステージングを行なって」と依頼。**サイクル途中でのステージングは初めて**なので、通常のリリース手順と1点だけ変えた。

**タグは`0.6.0`ではなく`0.6.0-rc1`、prereleaseとして作成**——0.6.0はまだ未完成（CHANGELOGは`[Unreleased]`、実機残り2件）で、`0.6.0`タグを今切ると未完成の状態にそのタグが恒久的に固定され、GitHub上でLatestとして出てしまうため。`staging-0.6.0`ブランチのindexはこのrcのzipを指し、**version表記は`0.6.0`のまま**（IDE上は本番と同じ見え方で検証できる）。`main`のindexは無傷。

**公開前に確認したこと**: zipに**Windows exeが入っている**こと（`.gitignore`の否定が効いている＝`platform-paths`が守っている箇所そのもの）、`launch.sh`/`upload.sh`の実行ビット保持、実インストール相当での`debug --info`解決、設置済みコピーの`.cfg`からデバイス文字列が読めること、両ボードのコンパイル（`--warnings all`警告ゼロ）、ダウンロード後のchecksum再計算一致（`57e3c0a5…`、9018936 bytes）。

**タグpushでCIが1つ赤くなるのは想定内**: `regression_check.yml`は`push:`にフィルタが無くタグでも走り、hygieneはタグrefなら無条件に`--release`。0.6.0は未確定なので`changelog-heading`/`package-index-entry`/`doxygen-freshness`の3件が落ちる——**内容としては正しい報告**（「まだリリースできる状態ではない」）。ローカルで`--release`を再現して**この3件だけが落ちる**ことも確認済み。`update_package_index.yml`はタグパターン`[0-9]+.[0-9]+.[0-9]+`が`-rc1`に一致しないため発火しない。

**確認が済んだらrcリリースと`staging-0.6.0`ブランチは削除する。**

### DWARF 5に切り替えて、ステップ実行ごとの`warning: pc 0x318 ...`を根治
ユーザーから「ステップ実行ごとに出るのは気持ちが悪い．潰しておけない？」、続けて「デバッガ側でwarningを出さない方法はない？」と依頼。**デバッガ側では消せない**が、**出させない**ことはできた。

**まずデバッガ側を潰した**: gdbの`set complaints`は既に`0`。それでも出るのは、この行が`find_pc_sect_compunit_symtab()`の**条件なしの`warning()`**だから——設定で黙らせる余地は無い。

**原因の特定（実測の連鎖）**:

| 調べたこと | 結果 |
|---|---|
| `nm` と `addr2line` が同じアドレスに何と答えるか | **食い違う**。`nm`=`ResetISR`、`addr2line`=`CLOCK_SetupPLLData (fsl_clock.c:2849)` |
| `--gc-sections`を外すと？ | **`addr2line`が正しく`ResetISR`を返す**——原因が確定（ただし46,948→165,116バイトなので外せない） |
| `.debug_ranges`の残骸 | `start == end == 1`の**空レンジに正しく畳まれている**（1,512個） |
| `.debug_aranges`の残骸 | **アドレスだけ0にされ長さが残る**——`[0x0, 0x414)`等が`0x318`を覆う |
| `.debug_aranges`を`objcopy`で落とすと？ | **変化なし**（gdb 15はこれを見ていない） |
| `-gdwarf-5`にすると？ | **警告が消える** |

**修正**: `platform.txt`の`compiler.opt_flags`を`-gdwarf-4`→**`-gdwarf-5`**（1語）。`-gdwarf-4`は**初期コミット由来で理由の記録なし**（MCUXpressoのプロジェクト既定`-g3 -gdwarf-4`をそのまま引き継いだもの）で、**GCC 14の既定はそもそもDWARF 5**——独自の値を選んだのではなくコンパイラの既定に戻した形。

**DWARF 4と5で何が違うか（この実ELFで確認）**:
- セクションが変わる: `.debug_ranges`→**`.debug_rnglists`**、`.debug_loc`→**`.debug_loclists`**
- DWARF 4は**絶対アドレスの対を並べた平坦なリスト**。DWARF 5は**基準アドレス＋オフセット**の型付きエントリ（`base address` / `start == end` / offset pair）で、捨てられた分が絶対0番地に落ちてこない
- gdbにとっての違いは**正しさではなく整合性**: DWARF 4では「索引はこのCUだと言うのに行テーブルには無い」という自己矛盾を検出して警告する。DWARF 5では両者が一致するので警告しない

**正直に記録しておくべき点——DWARF 5は行テーブルを正しくしたわけではない**。`addr2line`は**どちらでも**`0x318`を`fsl_clock.c:2849`と誤答する（本当は`ResetISR`）。`--gc-sections`が残す古いデバッグ情報という根本は両方に残っていて、消えたのはgdbが検出していた矛盾の方。実用上は表に出ない——**backtraceは`main()`で止まり`ResetISR`を参照しない**（実機で確認）。起動直後（`main`到達前）で止めた場合だけ誤ったファイル/行が出うる。

**なぜ毎ステップ出ていたか**: 停止のたびにcortex-debugがbacktraceを取り、それが`ResetISR`まで巻き戻って`0x318`を引くため。

**検証**: 両ボードで**text/data/bssがバイト単位で同一**（フラッシュに載る内容は不変）、`.debug_rnglists`使用を確認、fast tier回帰スイープ両ボードAll OK、**実機N947でload→reset→ブレークポイント→backtrace→ステップ5回が警告ゼロ**。**その後ユーザーがmacOSのArduino IDEで改善を確認、続いてWindowsでも「解決済み」と確認**（`0.6.0-rc2`のステージング経由）。

### ステージング: `0.6.0-rc1`→`0.6.0-rc2`に作り直し
Windows/Linuxのデバッガ確認用に**サイクル途中でステージングを行った初めての回**。通常のリリース手順と1点だけ変え、**タグは`0.6.0`ではなく`0.6.0-rc*`のprerelease**とした——0.6.0は未完成（CHANGELOGは`[Unreleased]`、実機残り2件）で、`0.6.0`タグを今切ると未完成の状態にそのタグが恒久的に固定されGitHub上でLatestとして出てしまうため。`staging-0.6.0`ブランチのindexはrcのzipを指し、**version表記は`0.6.0`のまま**（IDE上は本番と同じ見え方で検証できる）。`main`のindexは無傷。

**rc1はDWARF 5修正の前に切ったため、rc2に作り直した**（rc1のままだとWindowsで「毎ステップ警告が出るビルド」を検証してしまう）。rc1はzipと中身がずれて紛らわしいので削除。**タグとzipの中身を一致させるため、タグを強制移動せず別タグを切る形にした**。

**毎回の公開前チェック**: zipに**Windows exeが入っている**こと（`.gitignore`の否定が効いている＝`platform-paths`が守っている箇所そのもの）、実行ビット保持、実インストール相当での`debug --info`解決とコンパイル、**zip内の`compiler.opt_flags`が実際に`-gdwarf-5`であること**（コメント中に履歴として`-gdwarf-4`の語が出るので、grepは実際に効く行に対して行う）、ダウンロード後のchecksum再計算一致。

**タグpushでCIが1つ赤くなるのは想定内**: `regression_check.yml`は`push:`にフィルタが無くタグでも走り、hygieneはタグrefなら無条件に`--release`。`changelog-heading`/`package-index-entry`/`doxygen-freshness`の3件が落ちる——**内容としては正しい報告**。ローカルで`--release`を再現して**この3件だけ**が落ちることも確認済み。`update_package_index.yml`はタグパターンが`-rc*`に一致しないため発火しない。

**Windows実機確認完了**（`0.6.0-rc2`）: ユーザーから「Windowsで問題なく動作」と報告。見るべき2点とも良好——**(1) IDEがgdb-bridgeをspawnできる**（0.4.0で`ECONNRESET`で壊れたのはまさにここ。ボード別exe・ボード別`.bat`を廃止し共有exeを直接起動する新方式が、壊れた当の経路で通った）、**(2) 毎ステップの`warning: pc 0x318 ...`が解消**。

**これでmacOS・Windowsの2プラットフォームで、IDE経由のフルデバッグセッションが検証済み。** Linuxは後日`0.6.0-rc2`ステージングで確認完了（下記「gdb-bridge board-agnostic化の実機検証」節参照）——これで**0.6.0のIDEデバッガ検証（A153・N947 × macOS・Windows・Linux）が全て完了**。

**確認が済んだらrcリリースと`staging-0.6.0`ブランチは削除する。**

### `release_check/13`にmcxRCServoのパルス幅チェックを追加（実機未確認）
ユーザーから「同梱したmcxRCServoもリリースチェックすべき？サーボ無しで波形だけ見るなど．でもPWM機能のチェックでカバーできていて冗長では？」という問い。**冗長という見立ては8割正しかった**——実ファイルを読んで確定した結論:

| | 既存カバー |
|---|---|
| ピンから波形が出る／50Hzが出せる | `02`が完全にカバー。**目視を足す意味はない** |
| `analogWriteResolution(16)`を**実PWMピン**に掛ける | **どこにも無い** |
| duty 2.5%〜12%という低duty域 | **どこにも無い**（`02`は10〜90%と50%固定だけ） |

`01`の`analogWriteResolution(12)`チェックは**非PWMピンのフォールバック経路**（`digitalWrite`のしきい値判定）で走っており、FlexPWMには一度も届いていない。一方`mcxRCServo`のコンストラクタは`analogWriteFrequency(pin, 50)`＋`analogWriteResolution(16)`で、`position()`が投げるのはSG90なら**1638〜7864 / 65535**（20ms周期の0.5〜2.4ms）。**この組み合わせが壊れても静か**——コンパイルは通りCIも緑、panicも出ず、サーボが違う角度で止まるだけ。同梱した以上ここは本リポジトリの責任範囲になった。

**目視ではなく自動判定にした**。`PWM0`→`D8`をジャンパして**自分の出力を`pulseIn()`で測る**——サーボもロジアナも要らない。`13`は既に`pulseIn`グループ（`tone`の1kHzを測っている）なので道具立てがそのまま使え、**書き込み・確認サイクルを増やさずに済む**のが`13`を選んだ理由。期待値はSG90のデータシート値（0.5/1.45/2.4ms）から直接出るので、コア側のduty換算が変わっても期待値は正しいまま。窓は±50us——8bitのまま解釈されれば duty≥1.0 で全く別の値になるので確実に捕まる。

**ついでに見つけた設計上の注意**: `analogWriteResolution()`は**ピン単位ではなくスケッチ全体のstatic**。つまり`SG90 servo(PWM0);`を構築した時点で、そのスケッチの**以降の全`analogWrite()`が16bit解釈に変わる**。`13`では測定後に`analogWriteResolution(8)`／`analogWriteFrequency(PWM0, 1000)`へ明示的に戻し、その理由もコメントに残した。ライブラリのAPI設計上の性質であってバグではないが、サーボと他のPWMを同居させると後者が黙って壊れる。

**ヘッダの番号ズレも全数直した**: `13`の冒頭が`Release check 6/N`と**旧番号のまま**だった（`0n`/`1n`/`2n`へ振り直したとき、後から書いた`04`/`05`/`21`〜`23`だけが新方式`Release check NN:`で、先に書かれていた分が`N/N`のまま取り残されていた）。**`01`/`02`/`03`/`11`/`12`も同じ状態**だったので、ユーザー指示（「いま直して」）でまとめて新方式に統一——**11本すべてが`Release check NN:`（2桁ゼロ埋め）**になった。ヘッダのコメントと`Serial.println()`のバナー行の両方が対象。

あわせて**本文中の`#N`クロス参照もゼロ埋めに正規化**（`#2`→`#02`、`#1`→`#01`。`#12`/`#13`は既に2桁なのでそのまま）。ディレクトリ名は`01_`/`13_`と2桁なのに参照だけ`#2`と1桁で、**どのスケッチを指しているか一目で結びつかなかった**のを解消したもの。対象は`README.md`と`13`のヘッダ。

**旧番号のまま放置すると何が起きるか**: このリポジトリの実機検証記録は番号で書かれている。CLAUDE.md内には既に「新旧対応表」（`0n`/`1n`/`2n`への振り直し時に作成）があるが、**スケッチ自身が名乗る番号がディレクトリ名と食い違っている**状態だと、実機で走らせたときシリアルに出るバナーとチェックリストの項目が一致せず、「どれを実行したか」の記録が取れない。

**検証**: 両ボード`--warnings all`で警告ゼロ（A153 65004B / N947 67948B）、hygiene全項目パス（新設したコメントブロックの`*/`早期終了チェック含む）。**`--library`指定なしでコンパイルが通った**ことで、同梱プラットフォームライブラリが`release_check/`配下のスケッチからも正しく解決されることも確認できた。

**実機確認完了（2026-09-11、両ボード`ALL OK`）**——`PWM0`-`D8`の5本目のジャンパを足して実行:

| `position()` | 期待 | A153実測 | N947実測 |
|---|---|---|---|
| `0.0` | 500us | 498us | 498us |
| `0.5` | 1450us | 1449us | 1449us |
| `1.0` | 2400us | 2398us | 2398us |

**±50usの窓に対して2us以内**。3点とも同じ約2usの不足なのは`pulseIn()`の検出ループのオーバーヘッド（同じスケッチ内の1kHz toneも498〜499usと同傾向）で、系統誤差。

**両ボードで値が1us単位まで一致した**のが収穫: A153は`PWM0`=`P3_11`/**FlexPWM0**/コア96MHz、N947は`P2_3`/**FlexPWM1**/コア150MHzで、ペリフェラルもサブモジュールもプリスケーラ選択も別物なのに同じパルス幅が出た——`PwmOut::apply()`の分周探索が両チップで正しく一般化していることの裏付けになる。**16bit分解能＋50Hz＋duty 2.5〜12%という、`release_check`の他のどこも踏んでいなかった経路**が実機で通ったことが本題。既存のshiftOut/shiftIn/pulseIn/randomも全てOKで、5本目のジャンパが他の4本に影響しないことも確認。

**再検証（2026-09-12）**: ユーザーから「PWM0とD8のショートって実際にはやっていない気がする」と、上記2026-09-11の検証時に本当にこの5本目のジャンパが挿さっていたかへの疑義が出た。CLAUDE.mdの記録を無条件に信用せず、両ボードともユーザーに明示的にPWM0-D8ジャンパの接続を確認してもらった上で`13`を再度実機フラッシュ・確認——**N947: 499/1449/2399us、A153: 498/1449/2399us**（いずれも期待値500/1450/2400usに対し±2us以内）と、前回の値とほぼ同一の結果を再現。これでジャンパが実際に効いた状態でのパルス幅一致であることが再確認され、疑義は解消（前回の記録も正しかったと確定）。

### 判明: A153はMikroBusとArduinoヘッダが6組のMCUピンを共有している（N947は共有ゼロ）
「`02`のGPIOウォークをロジアナ目視ではなくループバックで自動判定にしたい、配線はシールド基板のジグで用意する」というユーザー提案の設計中に判明。**ジグ自体は0.6.0では見送り**（`02`のウォークをそのまま使う）だが、**ハードウェアの事実としてジグとは独立に効く**ので記録する。

**`io.h`をパースして機械的に確定させた結果**（目視ではなく、名前→生ピンまで別名解決してから重複を数えた）:

| MCUピン | Arduino名 |
|---|---|
| `P2_5` | `D4` = `MB_INT` |
| `P3_12` | `D5` = `MB_PWM` |
| `P3_1` | `D7` = `MB_RST` |
| `P3_15` | `D8` = `MB_TX` |
| `P3_14` | `D9` = `MB_RX` |
| `P3_30` | `A5` = `MB_AN` |

**A153: 34名 → 実体28ピン（別名6組）。N947: 34名 → 31ピン、別名ゼロ**（`A0`/`A1`/`MB_AN`が`DISABLED_PIN`）。**2ボードは電気的トポロジが別物**で、ピン名で書いた配線は同じ結線にならない。

**効いてくる先**:
- **現在の`02`のウォークはA153で6ピンを二度踏んでいる**（実害はないが、カバレッジの数え方が名前ベースだと過大になる）
- ピン同士を短絡するジグは**MCUのネットリストで設計しないと多重ネットになる**。実際、隣接ペア案をA153に当てると`D6-D7`＋`MB_AN-MB_RST`＋`A4-A5`が`D7≡MB_RST`・`MB_AN≡A5`経由で**1本の4ピンネットに融合**し、`D4-D5`と`MB_PWM-MB_INT`・`D8-D9`と`MB_RX-MB_TX`は**同じ2ピンを2度結ぶ冗長配線**になる
- **0.7でA156を足すときは、同じ別名チェックを最初にやること**。`docs/porting_a_new_board.md`が挙げる「手で触る箇所」に、この観点はまだ入っていない

**この過程でやらかした読み違い（再発防止）**: `io.h`のボードブロックを取り違え、**A156のブロックをA153だと思って読んだ**。`CPU_MCXA153VLH`は583行目からで、私が読んでいたのは`CPU_MCXA156VLL`（437行目〜）だった。これを根拠に「A153の`A5`は`P1_13`、`SW2`は`P1_7`で別ピン」「A153は34ピン全部テストできる」とユーザーに報告してしまい、あとで全部訂正することになった。**`io.h`は5ボード分のブロックが1ファイルに並んでいるので、`sed -n 'N,Mp'`で読む前に必ず`#elif CPU_*`の位置を確認して範囲を確定させること。** 正しいA153の値は `A5 = P3_30`（= `MB_AN`）、`SW2 = P3_29`、`SW3 = P1_7`、`A4`/`A5`は`P3_31`/`P3_30`で**ADC非対応（デジタル専用）**。なお`PIN_MAPPING_A153.md`の記述（`D18`=`P1_8`等）は**正しかった**——誤っていたのは私の読み取りの方。

**ジグ設計で未解決のまま止めた点**（再開するときの続き）: (1) A153の`Wire1`(I3C)は`P0_16`/`P0_17`でArduinoヘッダにもウォーク対象にも入っていない独立ピンのため、ロジアナ用コネクタから届くか`ref/FRDM-MCXA153.pdf`で要確認、(2) N947は31ピン＝奇数なので必ず1本余る（どれを余らせるかは自由配線なら選べる）、(3) 共通PCB＋ボード別ソルダージャンパで賄えるか。

**あわせて`img/`のピン図2枚を訂正**（ユーザー作業）: `D18`/`D19`と`I2C_SDA`/`I2C_SCL`の対応が**両図とも逆**だった。`io.h`（`I2C_SDA = D18` / `I2C_SCL = D19`、両ボード共通）と`PIN_MAPPING_*.md`の表が正で、図だけが誤っていた。**配線するとき最初に見るのは図**なので影響が大きい。

### GPIOループバックジグ（設計確定・**実装は0.7.0-devで再開する**）
「`02`のGPIOウォークをロジアナ目視ではなくループバックで自動判定にしたい、配線はシールド基板のジグで用意する」というユーザー提案。**0.6.0は現状の`02`のウォークのまま出す**と決めたうえで、設計だけ先に確定させたもの。

**再開の仕方**: 設計・配線仕様・検証器はすべて`.github/scripts/check_jig_pairing.py`に入っており、**このファイルは`0.6.0-dev`にマージ済み＝作業ツリーにある**。`python3 .github/scripts/check_jig_pairing.py --table`が両ボードの配線仕様（ジグA/B、ロジアナのCH割り当て、載せるデバイス）をそのまま出力する。作業用の`gpio-loopback-jig`ブランチは**固有コミットが無い状態（完全にマージ済み）だったので削除した**——実装は`0.7.0-dev`を作ってからそこで進める。0.7はA156追加のサイクルなので`release_check`側も動く見込みで、`31`や`02`分割はその上で書いた方が整合する。

**なぜウォークより良いか**: 現在のウォークは**出力しか見ていない**（LAで波形が出るのを人が見る）。ループバックなら**全ピンの入力側も同時に検証**され、しかも自動判定になる。GPIOの入力側はいまどのリリースチェックでも踏まれていない。

**`02`のウォークは置き換えるしかない（併存できない）**: ウォークは**全ピンを`OUTPUT LOW`にしてから1本ずつ`HIGH`にする**ので、ショートされた相方は`OUTPUT LOW`のまま。**HIGHドライバとLOWドライバが150ms×34ピン分ぶつかり続ける**。「ウォークを残してジグを付けっぱなし」は選択肢にならない。ただし**ジグが無い環境の代替手段としては残す**（ユーザー判断）。

**決めたこと**:
- **ジグはボード別でよい**（ユーザー判断）。これで共通PCBの制約が外れ、両ボードとも解けた
- **ナンバリング**: `02`を分割して`02_manual_observe`（PWM/analogWriteFrequency/tone/SDKトグル＝ジグと無関係に常に目視）と**`09_gpio_walk_no_jig`**（ウォークのみ、`31`の代替と名前で明示）に。ジグ必須の新グループ**`3n`**を追加し**`31_gpio_loopback`**を新設
- **ロジアナ用コネクタも載せる**（ユーザー追加要望）。Logic16の16chにちょうど収まる: CH0-3 `SPI`、CH4-7 `SPI1`、CH8-9 `Wire`、CH10-11 `Wire2`、CH12-13 `Wire1`、CH14-15予備。**このプロジェクトのバグ履歴と正面から噛み合う**——N947の`SPI`が24MHz要求で実測31kHz、`SPI1`が半分、I2Cの`FILTSDA`残留、いずれもロジアナでしか出なかった

**ペア表は`.github/scripts/check_jig_pairing.py`に置いた**（`hardware/nxp/mcx/`の外なのでリリースzipには入らない）。**別ドキュメントにしなかったのは、仕様とそれを検証するモデルがズレるのを防ぐため**——`--table`で配線仕様として出力できる。A153は14本・余りゼロ、N947は15本＋`MB_SCK`が余り（19本すべてが余り候補として成立するので変更可。`MB_SCK`にしたのは`12`のSPI1ループバックがクロックとして駆動する＝出力としての機能カバーが別途あるため）。

**手作業では2回間違えた。これが検証器を書いた理由**:
1. **`MB_CS`-`A2`を組んでしまった**——`21`は**SPI1（`MB_CS`を駆動）と`analogRead(A2)`を同じループで**やるので、A2がCSの電位を読む。31ネット×10スケッチを目視で追うと確実に取りこぼす
2. **最初のペア表をArduinoのピン名で組んだ**——A153では6組が同じシリコン（上のセクション参照）なので無意味。MCUネット単位でしか設計できない

**モデルが知らないこと（重要）**: 検証器は「誰が駆動し誰が読むか」しか見ておらず、**容量負荷・ドライブ能力・配線長を知らない**。実際、**N947の`A5`（10kΩプルアップ＋100nFがGNDへ）を`MB_RX`（I3C SDA）にぶら下げる解を平気で出した**。`CAP_LOADED`として手で足したが、**同種の未発見のピンがあれば同じように見逃す**——図と`ref/`の回路図が唯一の情報源。

**併せて分かったこと**: `BUZZER_PIN = D13` で、**toneのピンがSPI SCLKと同じ**。`21`はtoneとSPI1とanalogReadを同時に回すので、`D13`の相方は`21`実行中も静かでなければならない。

**ジグは2枚に分ける（ユーザー判断）**——ループバック用（**ジグA**）とI2C/I3Cデバイス用（**ジグB**）で、差し替えて使う。スタックさせない。**デバイスをジグAに載せると上の表が作り直しになる**のが理由: デバイスがバスにぶら下がっていると、そのバスを触るどのスケッチでもラインが生きるので、バスのピンの相方は「そのバスを使わないスケッチでは静か」では足りず**どのスケッチでも駆動されず読まれもしない**ピンでなければならなくなる。この制約で解くと**N947は最低3ピン余る**（`D10`/`D13`/`D18`）。分ければカバレッジを一切落とさずに済む。

**ロジアナのタップも同じ理屈で2枚に分けた**——どちらを挿しているかで走るスケッチが違うので、ジグA＝`SPI`/`SPI1`の8ch（`12`のとき）、ジグB＝`Wire`/`Wire1`/`Wire2`の6ch（`22`/`01`/`05`のとき）。1枚に14ch詰める必要がなくなった。ジグBに載る実デバイスは**LM75系センサー1個（`D18`/`D19`）だけ**——`Wire1`のセンサーは両ボードともオンボード、`Wire2`はデバイス不要のバススキャンなので。

**A153の`Wire1`のタップ位置は解決済み**: `P0_16`/`P0_17`はArduinoヘッダに出ていないが、回路図（`ref/FRDM-MCXA153.pdf` p7のI3Cセンサー部）が**`J20`/`J21`**として引き出している（`P1_11/I3C0_PUR-P3T`も同様）。Arduinoヘッダのフットプリント外なので、**ジグBからは積層ではなく飛び線で取る**。N947は`Wire1`が`MB_RX`/`MB_TX`＝MikroBusコネクタから直接取れる。あわせて**A153には`Wire2`が存在しない**（LPI2Cが1系統）ので、`MB_SDA`/`MB_SCL`のタップはA153では無意味——名前は解決するのにタップとしては死んでいる、という罠。この2点は`--table`が自動で注記する。

**未着手（0.7.0-devで）**:
- `31_gpio_loopback`のスケッチ本体、`02`→`02_manual_observe`＋`09_gpio_walk_no_jig`の分割、`3n`グループの新設、README/チェックリスト更新
- **実機検証は「`31`が通ること」だけでは足りない**——検証器の中心的な主張「どのペアも他のスケッチを乱さない」は机上のもので、実機では一度も確かめていない。**ジグAを装着したまま`11`/`12`/`13`/`21`が通ること**、ジグBで`01`/`05`/`22`が通ることまで含めて確認する
- I2C/I3CラインにつくGPIOスタブ（A153の`D18`-`A0`/`D19`-`A1`、N947の`D13`-`D18`/`D19`-`MB_CS`/`MB_PWM`-`MB_SCL`/`MB_INT`-`MB_SDA`）は、400kHz I2Cなら無視できるがI3Cのプッシュプル12.5MHzでは基板上のスタブ長を短くしておきたい

### クロック監査を実行時検証に変えた（B1）、LPI2Cのクロックをインスタンス単位に（B2）、FlexComm5を実測（A3・実機確認済み）
0.6の項目2は**監査（紙の上での導出）で止まっていた**——`mcu.cpp`と`clock_config.c`を読んで各ペリフェラルの源を割り出しただけで、走っている基板と突き合わせたことは一度もなかった。**それがN947の`SPI`が24MHz要求で実測31kHz、`SPI1`が半速という2件を出荷まで許した構造**そのものなので、読み戻す側を用意した。

**B1**: `01_no_wiring_checks`の**先頭**に`CLOCK_Get*Freq()`の読み戻しを追加。先頭に置いたのは、直下の`delayMicroseconds()`精度チェックも、他スケッチが実機で出す全ビットレートも、この値の下流だから——クロックが壊れていれば下の失敗の**説明**になる。**許容誤差なしの厳密比較**（固定発振器やPLLからの整数分周なので、差があれば設定の差でノイズではない）。A153のフラッシュ増加は+608バイト。

**実機結果（N947、`ALL OK`）——監査は全項目正しかった**:

| | 実測 | 期待（監査由来） |
|---|---|---|
| core | 150MHz | ✓ |
| `Wire`(FlexComm2) / `Wire2`(FlexComm3) | 12MHz | ✓ |
| `Wire1`(I3C1) | 25MHz | ✓ |
| `SPI`(FlexComm1) / `SPI1`(FlexComm6) | 48MHz | ✓ |
| `Serial1`(FlexComm5) | **12MHz** | A3で確定 |

**A3の結論——監査の「FlexComm5にattachが無い」は誤りだった**。実測12MHzは`Serial.cpp`の`s_pinMap[]`が持つ`kFRO12M_to_FLEXCOMM5`が効いた値で、`_setup_clock()`が`Serial`のコンストラクタ（静的初期化時）で走るため`01`の印字時点で既に適用済み。**`mcu.cpp`にattachを足す修正は不要**——やっていたら同じクロックの設定が2ファイルに分かれ、`docs/porting_a_new_board.md`が罠として挙げているパターンを自分で作るところだった。`01`は`checkClock(..., 12000000)`に変更して固定。

**教訓（`docs/porting_a_new_board.md`に反映すべき）**: 監査で「設定が無い」と結論する前に、**そのペリフェラルを実際に使っているドライバ側を見ること**。クロックの設定場所は`mcu.cpp`と`clock_config.c`の2箇所とは限らず、**インスタンス単位の設定はドライバが持っていることがある**。今回は`mcu.cpp`の該当行の**真上のコメントに「attach itself is also done lazily by `Serial::_setup_clock()`」と書いてあったのに読み落とした**——grepで「無い」を示すのは、探す場所を間違えていれば何も示さない。

**B2**: `LPI2C_MASTER_CLOCK_FREQUENCY`（インスタンス番号を埋め込んだマクロ）を`lpi2c_source_clock(unit_base)`に置換。`CLOCK_GetLPFlexCommClkFreq(2u)`固定は`Wire`(LPI2C2)には正しく`Wire2`(LPI2C3)には誤り、**A156はさらに悪く`LPI2C0`/`1`/`3`の3インスタンスに対して`0`固定**だった（0.7のボードなので同時に直したが、`boards.txt`に無いためコンパイル検証はできていない）。知らないインスタンスは`panic()`——別ペリフェラルのもっともらしい数字を返すのが、この修正が消そうとしている故障そのものなので。

**A153でも同型のクロック監査ミスが再発、実機で確認・修正済み**: `01`をA153で実機実行したところ`Serial1 (LPUART2): 12000000 Hz (expect 96000000) -> FAIL`（他は全項目OK）。`mcu.cpp`にLPUART2のattach記述が無いことを確認して「攻略していない」と結論しかけたが、これは**N947のFlexComm5で一度やった誤り（`mcu.cpp`だけを見て「無い」と判断する）と全く同じ形**だと気づき、`Serial.cpp`側を確認——A153の`s_pinMap[]`にも`MB_TX`/`MB_RX`→`LPUART2`エントリと並んで**Arduino D0/D1→`LPUART2`エントリ自体が`kFRO12M_to_LPUART2`（12MHz）を持ち**、`Serial::_setup_clock()`がコンストラクタ（静的初期化時）で適用している。`Serial`/`Serial1`はグローバルインスタンスなので、`01`のprint時点でこの12MHzは既に確定済み。**`clock_config.c`はLPUART2を一切再アタッチしない**（A153のクロックまとめ表の「`clock_config.c`が全て再アタッチ」という説明はLPUART2には当てはまらない、上表に追記が必要）ため、この12MHzが実際の設定値であり監査の期待値（96MHz）の方が誤りだった。`01`のA153分岐を`checkClock("Serial1 (LPUART2)", ..., 12000000u)`に修正、コメントも「clock_config.cが全て再アタッチする」から「LPUART2は例外——`Serial.cpp`が独自にattachする」という説明に更新。**実機再検証: A153の`01`が`ALL OK`に復帰**——これで両ボードとも監査の期待値が実測と一致した。

**この繰り返しから確定した一般原則**: このコードベースでは「`Serial1`（あるいは他の名前付きグローバルペリフェラルインスタンス）のクロックが`mcu.cpp`に見当たらない」は**常に**「そのペリフェラルのドライバファイル自身（`Serial.cpp`の`s_pinMap[]`等）が構築時に自分でattachしている」を意味し、「本当にattachが漏れている」を意味したことは一度もない（N947 FlexComm5・A153 LPUART2の2件とも）。今後同じ状況に遭遇したら、`mcu.cpp`にattachを追加する前に必ず該当ドライバのコンストラクタ／`_setup_clock()`相当を先に確認すること。

**今日は挙動が変わらないが、それが今やる理由**: FlexComm2と3はどちらもFRO12Mなので`Wire2`のボーレートは同じ値になる。**危険性の実例は既にある**——FlexComm1と6はSPIのクロック修正で12MHz→48MHzに動かされ、2と3は据え置かれた。動かされたのがI2C側だったら、`Wire2`の全ボーレートが実クロックと違う数字から計算され、`LPI2C_MasterSetBaudRate()`には気づく手段がない。**そしてB1のおかげで「no-opである」根拠が机上でなくなった**（`01`がFlexComm2/3の両方を12MHzとassertする）。

### 0.6.0 実機検証: IDEデバッガとサンプル追加分は完了、**チェックリスト項目7（release_check全グループ）はまだ**
2026-09-12、Linuxで A153・N947 両ボードともIDE内蔵デバッガの動作を確認（`0.6.0-rc2`ステージング経由）。ここまでで:

- **A1 Linuxデバッガ確認**: `findLinkServer()`のLinux分岐（`/usr/local/LinkServer/LinkServer`→`/usr/local/LinkServer_<ver>`→PATHの3段）が実機を通った初回。macOS（`gdb-bridge board-agnostic化の実機検証`節）・Windows（`0.6.0-rc2`のステージング）と合わせ、**3プラットフォーム×2ボードでIDE内蔵デバッガの動作確認が全て完了**
- **A2 `13`のmcxRCServoパルス幅** / **A3 FlexComm5実測** / **B1クロック監査の実行時検証化** / **B2 LPI2Cインスタンス別クロック**: いずれも完了済み（各節参照）

**【訂正】直後に一度「これで0.6.0の実機検証は全完了」と書いたが誤り**。上の4項目は**今回追加・変更した機能の差分だけ**の確認で、**チェックリスト項目7（`examples/release_check/`を`01`〜`23`全グループ通しで実機スイープする）とは別物**。ユーザーの指摘で気づいた。

**今回0.6.0でコアの共有ファイルに手を入れている**——`i2c.cpp`（B2のLPI2Cインスタンス化、A153のI3C ALT値修正、`I2C::scan()`のstart無視修正等）・`r01lib_spi.cpp`（`cs_manual_control()`のALT値バグ修正）。これらは`Wire`/`Wire1`/`Wire2`/`SPI`/`SPI1`を使う`01`・`05`・`09`・`12`・`21`・`22`に影響し得るが、**今回実機で通したのは`01`のクロック監査部分と`13`のサーボ部分だけ**——`02`〜`05`・`11`・`12`・`21`〜`23`は0.6.0では一度も実機を通していない。

**項目7は未実施のまま**。`main`マージより前に、両ボードで`01`〜`05`（`05`はN947限定）・`11`〜`13`・`21`〜`23`（`21`/`22`は実物のライブラリで、CIスタブではなく）を通すこと。

**進捗（2026-09-12更新）——項目7完了**: **両ボードとも全グループ実機`ALL OK`**。A153: `01`〜`04`・`11`〜`13`・`21`〜`23`（`23`は当初`SDBitmapViewer`で試したが、ユーザーからSDカードの内容が`SDBitmapViewerDemo`向けに用意されていると指摘があり`SDBitmapViewerDemo`に切り替えて確認——`23`のREADMEも古い`0C`表記・`SDBitmapViewer`表記の両方を修正済み）。N947: `01`（A3の際に確認済み）・`02`〜`05`・`11`〜`13`（`13`はmcxRCServo追加時に確認済み）・`21`（`Wire2`バスプローブ経路、`wire2Err=134`は期待どおりのNAK）・`22`（外部LM75系センサー、27.375℃で安定）・`23`（`SDBitmapViewerDemo`）。`22`の書き込み中に一度USB切断でアップロード失敗（`No flash configured at the specified address`）があったが、再接続後の再試行で解消——コード側の問題ではなかった。**これでリリースチェックリスト項目7（`examples/release_check/`の全グループを両ボードで実機通し）が完了**。0.6.0の`main`マージ前提条件がこれで満たされた。

**`23`で一時的にUNO互換性の崩れを疑った件——原因はカード内容とサンプルの不一致、コア側の回帰ではないと確定**: `SDBitmapViewer`（ポータブル版）で画像が出ず、ユーザーから「UNO R3/R4とコンパチが崩れてるということかもしれない」と懸念が出た。両サンプルのソースを読み比べたところ、物理SDカードの`PLAYLIST.JSN`は`SDBitmapViewerDemo`用の入れ子オブジェクト形式（`{"playlist": [...], "saver": [...], "idle_ms": ..., ...}`）だが、`SDBitmapViewer`の`parsePlaylist()`はJSON構造を一切理解せず**ファイル内の全ダブルクォート文字列を順番に拾うだけ**の素朴なパーサーで、キー名（`"playlist"`等）まで`bmpName[]`に積んでしまう。結果`bmpName[0]`が`"playlist"`という文字列になり、`SD.open("playlist")`は当然失敗して意図的な失敗表示（`tft.fillScreen(ST7789_RED)`）に落ちる——コード読解による説明どおり実機でも再現し、**PLAYLIST.JSNを無効化すれば`SDBitmapViewer`でも正常に画像が表示された**ことをユーザーが確認。**これはコアのSPI/SD周りの回帰ではなく、「サンプルが期待するファイル形式」と「カードに置かれている実際の内容」の不一致**——`23`は今後`SDBitmapViewer`ではなく`SDBitmapViewerDemo`を使う方針で確定（上記のREADME修正はこの結論に基づく）。

### 0.7・0.8の方針（同時に策定、0.8は選択が未確定）
- **0.7: FRDM-MCXA156の追加**。A153の兄弟で最も安く追加でき、かつ**0.6で書いた移植手順書の初めての実地テスト**になる——手順書が漏らしていた箇所がここで判明し、修正される
- **0.8: 2枚目、以下2案のどちらか（未決定）**
  - **案A（推奨）: FRDM-MCXN236**。N947の兄弟だがI3C温度センサーが無く**加速度センサ**なので、`Wire1`+`P3T1755`前提のサンプル群（`test_combined_peripherals`、`release_check/01`・`21`）の作り直しが要る。ただしその作り直しは**どのみち必要な一般化**で、移植手順書が新しいうちにやる価値が高い
  - **案B: USB MSCブリッジ（A153ネイティブUSB）**。目に見える目玉機能で調査済み・実現可能性は確認済みだが、`platform.txt`/`mcu.cpp`というビルドの根幹に触るのでボード追加と混ぜない方が安全
- **明示的に後回し**: FRDM-MCXC444（Kinetis系・Cortex-M0+・FPU無し・ADC16/TPM・`fsl_i2c`——兄弟ではなく別物の新規移植、`analogRead`/`analogWrite`/`tone`が全て未実装）、I2Cスレーブモード（r01libにスレーブドライバが存在せず低レベルから新規開発）、`Wire1`のアドレスNAK時にSTOPが出ない件（コントローラ由来の既存挙動と確定済み・ドキュメント化済み）

### Logic 2 MCP連携の動作確認（v0.5.0リリース後）
ユーザーから「MCPのLogic2の動作状況を確認したい。N947にP3T1035xUKを接続、そのI²CをLogic2のD0=SDA, D1=SCLに繋いだ」と依頼。**一通り正常に動作することを確認**。

- **使えた機能**: `get_devices`（Logic16を検出）→`start_capture`→`wait_capture`→`add_analyzer`（I2C、SDA=ch0/SCL=ch1）→`export_data_table_csv`（デコード済み）／`export_raw_data_csv`（生のエッジ遷移リスト）→`close_capture`
- **ハマりどころ**: `digitalThresholdVolts`は`1.2`/`1.8`/`3.3`しか受け付けないとツール側は言うが、Logic16実機は「1.8V〜3.6V」「3.6V〜5.0V」というレンジ選択方式のため、**どの値を渡してもバックエンドエラーになる**。**このフィールドを省略すればアプリ側の現在設定が使われて通る**
- **デコード結果が今回のI2C修正の裏づけになった**: `release_check/22`相当のスケッチ（`stop=false`と`stop=true`のreadを毎ループ連続実行）を走らせたところ、1ループ分が`START→addr[W]→0x00→rSTART→addr[R]→data→data[NAK]`（`stop=false`、**STOPなしで次のSTARTへ直結**）→同じ列がもう1回（`stop=true`）→**そこで初めてSTOP**、という並びで3ループとも完全に一致。`stop`フラグの扱いが実バスで正しいことを、波形ではなくデコード列で確認できた
- **できないこと**: **波形画像そのものは取得できない**（スクリーンショット系のツールが無い）。取れるのはデコード済みテーブルと生のサンプルデータのみ。**アプリの表示ズームを操作するツールも無い**——`export_data_table_csv`から該当区間の時刻を割り出してユーザーに伝え、手動でズームしてもらう形になる
- 生データ（`export_raw_data_csv`は遷移時刻のリスト）から自前でSVGを描いてPNG化すれば波形の見た目は再現できる（`matplotlib`はこの環境に無いので素のSVG生成＋`qlmanage -t`でPNG化した）
- **キャプチャを開いたままにしたい場合は`close_capture`を呼ばない**こと。閉じるとアプリ側からも消える

### v0.6.0リリース完了
- **リリース準備チェックリスト項目1〜7を全て実施**: CHANGELOG補完・`[Unreleased]`→`[0.6.0] - 2026-09-12`確定（DWARF5切替・LPI2Cインスタンス別クロック・A153/N947のクロック期待値修正・`13`のサーボチェック・hygieneチェック2件追加を含め、この開発サイクル後半の分を追記）、ドキュメント全体の再監査（Explore agent、8観点で問題なし）、`docs/api/`のDoxygen再生成（260ファイル差分）、ライセンスチェック（LICENSE参照パス全て実在、`mcxRCServo`は`mcxPinState`と同じ作者自身のMITライブラリなので追記不要）、全サンプル×両ボードのfast/full回帰スイープ（新規失敗なし）、`examples/release_check/`の全グループ（`01`〜`04`・`11`〜`13`・`21`〜`23`）を両ボード実機で確認
- **`13`のmcxRCServoパルス幅チェックはユーザーの疑義で再検証**: 「PWM0とD8のショートを本当にやったか」という指摘を受け、両ボードともPWM0-D8ジャンパの接続をユーザーに明示的に確認してもらった上で再度実機フラッシュ・確認——N947 499/1449/2399us・A153 498/1449/2399usと前回とほぼ同一の値を再現、疑義は解消（前回の記録も正しかったと確定）
- **`0.6.0-dev`→`main`fast-forwardマージ**（`196f686`→`b6da817`、39コミット）・push
- **リリースzip作成**: `git archive --format=zip --prefix=mcx/ HEAD:hardware/nxp/mcx`（v0.4.0以降のソース配布方式のため手動追加は不要）。SHA-256 `16df304dff621f467c2f8b2b26a36574e5a95ff7848e6bef2d43661913727382`、9020111 bytes
- **リリース前ローカル検証**: zipを展開し、開発用symlinkを一時退避したうえで実ディレクトリ`0.6.0`としてBoards Manager相当の設置をして両ボードのコンパイル確認・`arduino-cli debug --info`でSVD/gdb-bridgeのパス解決を確認
- `gh release create 0.6.0`でGitHub Release作成、ダウンロードして再計算したchecksumがローカルと完全一致することを確認
- **ステージングブランチ**: rc1/rc2検証時に作られた古い`staging-0.6.0`ブランチ（削除漏れ）を一度削除してから作り直し、`package_nxp_mcx_index.json`に0.6.0エントリを新規追加してpush
- **macOS・Windows・Linuxの3プラットフォームでの検証完了**: ユーザーが`staging-0.6.0`URL経由でBoards Managerインストールを試し、全プラットフォームで異常なし（macOSは一度「A153が出てこない」というトラブルが出たが、手順の誤りと判明——ローカルキャッシュ・データ自体は正しく`0.6.0`を含んでいた）。**Windows・Linuxはこのタイミングでもう一度IDE内蔵デバッガの動作まで確認済み**（rc2時点で既に確認済みではあったが、追加の確証として）
- **`main`のchecksum確定作業**: 前回（v0.4.0・v0.4.1）の教訓を踏まえ、`update_package_index.yml`実行前に`package_nxp_mcx_index.json`へ0.6.0のプレースホルダーエントリを追加してからpush（`77ebef1`）。`workflow_dispatch`を`main`に対して実行し一発成功、確定値（SHA-256 `16df304dff621f467c2f8b2b26a36574e5a95ff7848e6bef2d43661913727382`、9020111 bytes）がローカル計算値と完全一致することを確認
- `python3 .github/scripts/check_repo_hygiene.py --release`を`main`上で実行、9項目全てpass（`changelog-heading`/`package-index-entry`/`doxygen-freshness`含む）
- `staging-0.6.0`・`0.6.0-dev`ブランチともマージ済み・役目終了のためリモート・ローカルとも削除。ローカル開発用symlinkも復元済み

これでv0.6.0のリリース作業が全て完了。macOS・Windows・Linuxの3プラットフォームで、インストール〜ビルド〜アップロード〜動作確認〜IDE内蔵デバッガまで検証済み

---

## v0.7.0（`0.7.0-dev` ブランチ、2026-09-26リリース）

2026-09-13、`0.7.0-dev`を作成して開発サイクルを開始（`74c1239`）。`platform.txt`の`version`系と`Doxyfile`の`PROJECT_NUMBER`を0.7.0に。`arduino_io.h`は0.6.0での照合以降変わっていなかったので、`MCXPINSTATE_VERIFIED_AGAINST`も同時に上げた（上流の`mcxPinState`リポジトリにも同じ変更）。**ただしこのサイクル中に`arduino_io.h`は`de27445`（`SDA`/`SCL`の追加）で変わっている**ので、リリース前にピン表との照合をやり直す必要がある。

同日、`CLAUDE.md`（579KB、約178kトークンで、毎セッション全文が読み込まれていた）から版ごとの作業記録をこのファイルへ切り出した（`96aea00`）。

### 方針の変更: 0.7.0はA156の追加ではなく、AVR/UNO互換の穴埋めになった
v0.6.0の節の「0.7・0.8の方針」では**0.7=FRDM-MCXA156の追加**としていた。実際の0.7.0の中身は、既存2ボードでArduinoのスケッチやライブラリがそのまま動かない箇所を埋める作業になった。`setWireTimeout()`、I2Cターゲット（スレーブ）モード、`Serial`のフレーム形式・`end()`・`serialEvent`、`Wire`の`Stream`化、AVR時代のヘルパー群、`EEPROM`、2枚同時接続での書き込み・デバッグ、など。

- **I2Cターゲットモードは「明示的に後回し」だったが0.7.0で実装した**。後回しの理由は「r01libにスレーブドライバが無く、低レベルから新規開発になる」だったが、実際にはSDKの`LPI2C_Slave*`割り込みAPIの上に載せられた。SDKが呼び出し側に任せている部分を埋める作業が中心だった（下記）
- **FRDM-MCXA156の対応とGPIOループバックジグは0.8以降**（2026-09-26、ユーザー判断）。ジグの設計は`.github/scripts/check_jig_pairing.py`にあるまま
- **上流`r01lib`への反映も保留**（2026-09-26、ユーザー判断）。コア同梱の`r01lib`は上流と21ファイル・約1,800行ずれている。上流はA156・N236・C444も対象にしており、それらはここでは確かめられない。**このコアで他のボードの対応が揃ってからまとめて反映する**

### `Wire.setWireTimeout()`（`21ac5e9`・`1d17585`・`3820bc9`）
LPI2Cのハードウェアのピン・ロー・タイムアウトの上に実装した。カウンタを有効にするだけでは足りず、実機で3件の追加修正が要った（CHANGELOG参照）: TX FIFO待ちのループがエラーを見ていなかった、バスビジーフラグがSTOPでしか解除されなかった（`BUSIDLE`で解除されるように）、タイムアウト後にマスタ自身がバスを握り続けた（STOPを積むように）。

**あとから見つかったバグ（`3820bc9`）**: `BUSIDLE`を有効にすると、有効化した直後のマスタは両ラインが一定時間（最大約0.34ms）Highなのを見るまでバスをビジーとみなす。そのため`begin()`・`setWireTimeout()`・`setClock()`の直後の転送が`132`で失敗した。**テストが見逃したのは、全転送の前に`Serial.flush()`があり、その待ちが0.34msを覆っていたから**。ターゲットモードとタイムアウトを組み合わせて試している途中で気づいた。テストは「各呼び出しの直後にすぐ転送する」ケースを加え、旧コアで失敗することを確認した。

- **最初の修正はタイムアウトを2.6〜6.9ms延ばしていた**。`wait_us(1)`でポーリングしていたが、`wait_us()`はdouble演算なので1回の呼び出しが1µsよりずっと長く、SCLが保持されている間もループし続けた。`BUSIDLE`の期間から算出した時間を1回`wait_us()`する形に変えた
- 同時に、N947の`Wire2`で同じテスト一式を初めて実機で通した（ジャンパ2本追加）。A153の400kHz・1MHzでの上限（約21.8ms・約10.9ms）も実測した
- CI: `workflow_dispatch`とpushが同じconcurrency groupで互いにキャンセルしていたので、groupに`github.event_name`を加えた

### 2枚同時接続での書き込み・デバッグ（`9678f48`・`f3d234c`）
2枚つなぐと、ポートを選んでいても書き込みが`Multiple probes detected`で失敗していた。書き込みは、ポートのUSBシリアル番号をLinkServerの`--probe`に渡すように直した。デバッグ時はArduino IDE 2がポートを渡さないので、`LinkServer probes`の`Device`列のチップ名でプローブを選ぶ（同じ種類の2枚は区別できず、エラーで止まる）。**macOSでしか確認していない**。Windows/Linuxはリリース前チェックリスト項目7に入れた。

この確認の途中で、ローカル検証の罠を2つ踏んだ（`2d771d2`、`CLAUDE.md`に記録済み）。Boards Managerで入れた`0.6.0`が`-dev`のsymlinkより優先されていたこと、arduino-cliのビルドキャッシュがボードを区別しないこと。

### `Serial`のフレーム形式・`end()`・`serialEvent`、`Wire`の`Stream`化（`3ab2cff`）
**ループバックではフレーム形式の誤りを検出できない**。受信側も自分の送信側と同じ形式を期待するからだ。そこで`test_Serial1_format_end_serialEvent`は、RXピンをGPIO入力レジスタ経由でビット単位に読み、12形式すべてのデータビット・パリティビット・ストップビットを確かめる。パリティの偶奇を入れ替える、2ストップビットを無視する、とわざと`format()`を壊すとテストが失敗することも確認した。

`Wire`の128バイトバッファは、`write()`が境界を確かめておらず、129バイト目が直後の変数（キュー済みバイト数）を上書きしていた。これもこのとき直した。

### `Wire.begin()`のオーバーロードと`panic()`のメッセージ（`1e87ca6`）
このコアの`begin(int)`は周波数を取っていた。そのため、ターゲット用に書かれた`Wire.begin(0x10)`がビルドは通り、16Hzのコントローラとして動いていた。

**これを`panic()`にしたところ、どの`panic()`のメッセージも誰にも届いていなかったことが分かった**。コアは`SDK_DEBUGCONSOLE=0`でビルドされるので`PRINTF`は`printf`になり、その出力はすべて捨てられていた。見えていたのはSOSの点滅だけだった。`panic()`はUARTをポーリングしてUSBシリアルへ直接書くように変えた。

### `SDA`/`SCL`（`de27445`）
`FXLS89xx_Arduino`（`pinMode(SDA, INPUT)`を使う）がビルドできないことから見つかった。**このとき一度、コンパイル結果をログの先頭のgrepで判定し、`SDA`のエラーを見落とした**。以後、コンパイルの成否は終了コードで判定する。

### I2Cターゲット（スレーブ）モード（`30ddc48`）
SDKの`LPI2C_Slave*`割り込みAPIの上に実装した。実機で見つかった、SDKが呼び出し側に任せている部分:

- A153の`fsl_lpi2c` 2.5.4はスレーブを有効にするときマスタを止める（N947の2.2.4は止めない）ので、以後のコントローラ転送が永久に待った
- `onRequest()`の返事より多く読まれると、SDKは何も送らずクロックストレッチでバスを握り続けた（AVRと同じく0xFFを送るようにした）
- ボード自身のターゲットを読むと先頭バイトが失われた（受信データを`requestFrom()`のバッファと分けた）

**N947の`Wire2`（LPI2C3）はターゲットとして一切応答しない。原因は不明**。コントローラとしては動き（`Wire2`をコントローラとして実機で試したのはこれが初めて）、スレーブ関係のレジスタも動作する`Wire`（LPI2C2）と一致した。`begin(address)`はそのバスでは理由を示して`panic()`する。

### `Wire.begin()`で内部プルアップを有効に（`810af15`）
**FRDM-MCXA153のD18/D19には外付けのプルアップ抵抗が無い**（N947にはある）。他に何もつながっていないバスは浮いており、`begin()`直後の転送が`132`になっていた。それまでターゲットモードのテストとサンプルは、PORTのPCRを直接書いてプルアップを有効にしていた。AVRの`twi_init()`とUNO R4の`begin()`がやっているのと同じく、`begin()`で有効にし、`end()`で無効に戻す形にした。

### `EEPROM`ライブラリ（`1f45833`）
**容量は1KB、A153はフラッシュ上位16KBを割く**（ユーザー判断: 「1KBで0.7.0に入れる．A153は16KB削っていい」）。1KBはUNO R3と同じ容量。読み出しをRAM上のコピーから行う設計なので、容量はそのままRAM使用量になる（A153のRAMは24KB）。

フラッシュの消去単位は両チップとも8KBセクタなので、A153は8KBの半分×2＝16KB、N947は第2バンクに64KB。書き込み単位は、A153が16バイトのフレーズ（ページ内の任意位置に書ける）、N947が128バイトのページ（`FLASH_Program`はアドレスが128バイト境界でないと`kStatus_FLASH_AlignmentError`＝status 101）。各フラッシュ操作のあとLPCACをクリアする。

**実機で確かめたこと**:
- `LinkServer flash load`（`upload.sh`が使う）と、`gdb-bridge`経由のgdbの`load`（IDEのDebugボタン）は、使っていないセクタを消去しない。前後でダンプして比較した
- 書き込み時間: 通常0.1〜0.5ms、コンパクション（もう片方の半分への移し替え）を伴う書き込みはA153で最大約5.6ms、N947で最大約10.7ms
- **シリアル受信の欠落**: 115200bpsで連続送信したとき、コンパクション1回あたりA153で約20バイト、N947で約60バイト失われた。A153は、実行中のプログラムと同じフラッシュを消去・書き込みする間は割り込みが待たされるため。**N947は「割り込みが止まらないので影響なし」と見込んでいたが、それは誤りだった**。割り込みは動いていても、書き込みがブロックしている間に64バイトのリングバッファがあふれる。欠落はすべてコンパクションの直後にあり、それ以外の書き込みでは失われていないことを、欠落を1件ずつ突き合わせて確かめた

**テスト自体のバグを3件出した**:
1. パターン領域に`float`の保存先が重なっていた
2. N947では使えない`analogRead(A0)`を呼んで`panic()`した
3. 常に真になる判定（`|| true`）が残っていた

対策として、アドレスの割り当てはスケッチ先頭の定数にまとめ、ボードごとのピンは`PIN_MAPPING_*.md`で確かめてから使う。

**書きすぎた主張を3件訂正した**:
- 「IDEのUploadとDebugで保持される」→ 確かめたのはそれらが実行するコマンドで、IDE自体ではない
  （のちにIDE自体でも確かめた。「`EEPROM`のIDEからの書き込み・デバッグでの保持」の節）
- 「電源断でも無事」→ 設計上そうなるだけで、書き込み中の電源断は試していない
- 「他の書き込みでは失われない」→ 欠落を1件ずつ突き合わせて確かめてから書いた

### サードパーティライブラリの再確認、`BitOrder`のenum化、avr-libcの文字列関数
v0.2.1以来のサードパーティライブラリ確認をやり直した。前回は最小スケッチだったが、今回は7ライブラリ（ArduinoJson・LiquidCrystal・DHT sensor library・Adafruit NeoPixel・OneWire・Adafruit BusIO・Adafruit Unified Sensor）の同梱サンプル全47本を両ボードでビルドした。ライブラリは`ARDUINO_DIRECTORIES_USER`をスクラッチパッドに向けて入れ、ユーザーのスケッチブックには触れていない。

core側の不足が2つ見つかった:
- **`BitOrder`が`uint8_t`のtypedefだった**: Adafruit BusIOの`spi_modetest`で`Adafruit_SPIDevice`のコンストラクタが曖昧になった。`MSBFIRST`が`int`なので、`BitOrder`（=`uint8_t`）を取る版と`int8_t`を4つ取る版が同順位になる。ArduinoCore-APIと同じく本物のenumにした（`arduino_spi.h`の`enum endian`を`enum BitOrder`に改名し、`Arduino.h`の`#define`を削除）。v0.2.1の時点では「マクロと衝突するのでenumは作れない」としてtypedefで済ませていたが、マクロの方をやめれば済む話だった
- **`strlcpy()`が未宣言**: ArduinoJsonの`JsonConfigFile`で出た。原因は`-std=c++20`（厳格ISO）で、newlibのBSD/POSIX部分（`__BSD_VISIBLE`等）が0になる。同じ理由で`strdup`・`strtok_r`・`strnlen`・`strsep`・`memccpy`・`M_PI`なども見えなかった

**最初に`-std=gnu++20`へ切り替えたが、取り下げた**。AVR（`gnu++11`）とUNO R4（`gnu++17`）に揃う形で、リポジトリ全サンプルとライブラリのスイープも通った。ところがCHANGELOGに書いた副作用（「グローバル変数`index`が`index()`と衝突する」）を実際に試すと、そのとおりビルドエラーになった。`<math.h>`の`y0()`/`y1()`でも同じで、`int x0, y0, x1, y1;`というグラフィック系の定番の書き方が壊れる。どちらもAVRでは通る。そこで`-std=c++20`は戻し、avr-libcにある範囲（`strlcpy`・`strlcat`・`strdup`・`strndup`・`strtok_r`・`strnlen`・`strsep`・`memccpy`・`memmem`・`strcasestr`と`M_`定数）だけを`Arduino.h`で宣言した。

**教訓: 回帰スイープは「今あるスケッチが壊れないか」しか見ない**。フラグの変更で新たに予約される名前は、それを使うスケッチがリポジトリに無ければ見えない。副作用は書いた時点で試す。

**実機で確かめたこと**: `test_avr_compat_helpers`に文字列関数・`M_`定数・`BitOrder`のオーバーロード・グローバル`index`/`y0`/`y1`の節を足し、`release_check/01`にも縮約版を入れた。両ボードとも`ALL PASS`／`ALL OK`。N947の1回目の実行はシリアルのキャプチャが途中で切れ、同じ手順での再実行では全出力が取れた。

残る失敗8本の内訳: BLE（NeoPixelの4本）、ADXL343ドライバ（Unified Sensorの1本）、ArduinoJsonのEthernet系3本。Ethernet系はEthernetライブラリを入れても`Client.h`で止まる（coreに`Client`/`Server`/`UDP`/`IPAddress`が無い）。SDとEthernetを指定すると`JsonConfigFile`は通る。

### `EEPROM`の書き込み中リセットのテストと、N947で起動ごとにハングする不具合の修正
それまでCHANGELOGには「書き込み中にリセットされても直前までのデータは残る（設計上。未試験）」と書いていた。これを確かめる`test_EEPROM_reset_during_write`を作った。
- **中身**: 4バイトのカウンタ8個を順に書き、それ以外のバイトは固定パターンにする。WWDT0でボードをリセットし、次の起動でカウンタが連続した8個の値になっているか、パターンが無傷かを確かめる
- **狙い方**: 書き込みの内側のランダムな時点を狙う。WWDTの残りカウント（`TV`）が狙った値になった瞬間に書き込みを始める
- **コンパクションの狙い方**: 半分の試行では、先にログを満杯にしてから狙う。満杯かどうかはテストがフラッシュを直接読んで調べる
- **切られた書き込みの記録**: どの値を書いている途中だったかは、`.noinit`のRAMでリセットをまたいで持ち越す
- **WWDTはレジスタを直接叩く**: coreにSDKドライバが無いため。両チップとも同じIPで、1MHz/4＝4µs刻み

**N947で本物の不具合が見つかった**: コンパクションの消去をリセットで途中で切ると、そのセクタがECC不一致の状態で残り、読むとバスフォールトになる。
- `start()`は両方の半分のヘッダを読むので、次の起動で最初に`EEPROM`へアクセスした時点でHardFaultしてハングした
- アップロードはこの領域を消さないので、以後はEEPROMを使うスケッチが**起動のたびに**ハングする。シリアルには空行1つしか出ない
- LinkServerのgdbで見ると、0x1F8000がデバッガからも読めなかった
- `FAULTMASK`＋`CCR.BFHFNMIGN`でバスフォールトを無視しながら読み、`CFSR`で読めたかを判定するスキャンをしたところ、そのセクタに読めない16バイト単位が67個あった

**修正**: `EEPROM.cpp`の`read_flash()`で、`start()`のフラッシュの読み出し（ヘッダ・イメージ・ログ）をすべてこの方式にした。
- ヘッダが読めない半分は無効として扱う
- 読めないログの記録は、CRC不一致と同じく飛ばす
- 割り込みを止めるのは、1回のコピー（最大128バイト）の間だけ

修正後、ハングした状態のN947にそのまま書き込むと、読めない単位を68個見つけたうえで正しく起動した。続く1000回の試行ではすべてOKで、そのうち245回の起動が読めないフラッシュを見つけ、乗り越えている。A153では修正前後の計2000回で、読めないフラッシュは一度も生じなかった。`release_check/06`も両ボードで2回（2回目はアップロードをまたいで）通った。

**テストハーネス側でも3件つまずいた**:
1. WWDTを起動した直後の`TV`は古い値を返すため、「カウンタが動いていない」と誤判定した。起動後1ms待つようにした
2. リセット要因にWWDTの`WDTOF`を使ったが、WWDTが起こしたリセット自体でこのフラグが消える。CMCの`SRS`（WWDT0ビット）で判定するようにした
3. 乱数の種を「次に書く値」だけから作ったため、ロールバックされると同じ値→同じ時点を狙い続けた（`x=57us`で473回）。試行回数も種に混ぜるようにした

加えて、「書き込み完了」の印をチェックサムの対象にしていたため、完了直後に来たリセットで状態の保存が途中で切れ、状態が失われることがあった。完了の印は1回のストアで書けるよう、チェックサムの外に出した。

**限界**: リセットは電源断ではない。電源断ではセルが書きかけで残りうるので、CHANGELOGの「電源断は未試験」はそのまま残している。1記録（A153は12バイト、N947は124バイト）を超える`put()`は、途中で切られると新旧が混ざる（`EEPROM.h`に記載済み）。

### `docs/porting_a_new_board.md`にEEPROMの節
新しいボードに要るもの4つ（リンカスクリプトの`EEPROM_FLASH`と`__base/__top_EEPROM_FLASH`、`boards.txt`の`upload.maximum_size`、`EEPROM.cpp`のチップ分岐と`UNIT`、SDKのフラッシュドライバ）と、実機で確かめること（`release_check/06`を2回、アップロード前後のダンプ）を書いた。

### HardFaultで`error:`を出す、スタックに上限
上のEEPROMの不具合では、シリアルに空行1つしか出ず、原因にたどり着くのにgdbとスキャン用スケッチが要った。
調べると、coreのHardFaultハンドラ（`sdk/semihost_hardfault.c`、NXPのセミホスティング用）は、セミホスティングの`BKPT 0xAB`でなければ`B .`で無言のループに入っていた。SOS点滅すら出ない。

**変更**:
- **ハンドラ**: セミホスティング以外は`mcu.cpp`の`mcx_fault_report()`へ分岐する。CFSR/HFSRから理由を決め、PC・BFAR/MMFAR・CFSR・HFSRを付けた文を`panic()`に渡す（printfは使わない）。書式は`error: HardFault: <理由> [to <アドレス>] at PC <PC> [in an interrupt] (CFSR ..., HFSR ...)`
- **スタックの付け替え**: MSPが上限（ヒープの終わり）から1KB以内なら、報告の前にMSPをスタックの先頭（`_vStackTop`）へ移す。そうでなければ今のスタックのまま続けるので、デバッガで後から止めてもフォールト箇所まで遡れる
- **ハンドラ自身が起こしうるロックアップ**: 元のハンドラは、どのフォールトでも積まれたPCの命令を読んでいた。不正なアドレスへのジャンプでは、そこを読んだ時点でHardFault中に再びフォールトし、ロックアップする。BKPTは必ずHFSR.DEBUGEVTとして来るので、DEBUGEVTのときだけ読むようにした
- **`MSPLIM`**: スタックはSRAMの末尾からヒープへ向かって下に伸び、間に止めるものが無かった。あふれるとヒープとグローバル変数（`Serial`のオブジェクトも）を壊してから、どこか無関係な所で失敗する。`start_mcu()`（constructor(0)）で`MSPLIM`をヒープの終わり（`_pvHeapLimit`）に設定した。ヒープとスタックの間の空きRAMは従来どおり使える

**実機確認（両ボード）**: 8種類をわざと起こした（`examples/Arduino_compatible_API/test_fault_report`、`FAULT_KIND`で選ぶ）。全ケースで期待どおりの理由とレジスタ値が出た。
1. アドレス0への書き込み
2. 存在しないアドレス（0x2F000000）の読み出し
3. nullの関数ポインタの呼び出し（`INVSTATE`、PC 0x00000000）
4. 無限再帰（`STKOF`）。このときは積まれたフレームが信用できないのでPCを出さない
5. SVCハンドラ内でのフォールト（`in an interrupt`）
6. 静的初期化中のフォールト（`Serial.begin()`より前）
7. 未定義命令
8. デバッガ無しの`BKPT`

どのケースでも、直前に`Serial.println()`した行（まだ送信バッファにあったもの）が先に出た。PCは`arm-none-eabi-addr2line`でスケッチの該当行に戻ることも確認した。
IDEのDebugと同じ経路（gdb-bridgeで`load`して実行）では、LinkServerがHardFaultの入口でコアを止める（ベクタキャッチ）。バックトレースは`<signal handler called>`を挟んで`setup()`のフォールト行まで遡れるので、デバッグ中の挙動は従来と変わらない。

**気づいたこと**: 6.で最初はアドレス0への書き込みを使ったが、A153では静的初期化中だと**フォールトしなかった**（`setup()`内の同じ書き込みはPRECISERRになる）。原因は追っていない。テストは存在しないアドレスの読み出しに変えた。「nullへの書き込みは必ずフォールトする」とは書かないこと。
なお、LinkServerの`gdbserver --attach`はコアを止めない（"No Halt on Attach"）ので、動いているターゲットのレジスタは0に見える。`monitor halt`も使えない。

### IDEのRAM表示にヒープを含める
ビルド後の「ローカル変数で○○バイト使うことができます」は、`platform.txt`の`recipe.size.regex.data`が`.data|.bss`しか数えていなかったため、ヒープ（A153 8KB、N947 16KB）の分だけ多く出ていた。
`MSPLIM`でヒープの終わりがスタックの止まる所になったので、この差がそのまま「表示を信じたら止まる」差になる。
正規表現にSRAM上のスタックより下の区間（`.noinit`・`.uninit_RESERVED`・`.heap`）を足した。`.bss_RAM2`・`.heap2stackfill`は`\s+`が要るので一致しない。
A153の小さいスケッチで、表示は19668→11476バイトになり、`0x6000 − (.data+.bss+.heap)`と一致した。

**実機確認（両ボード）**: `setup()`から呼んだ関数にローカル配列を置き、両端に書き込む。表示の1KB手前（A153 10452、N947 369924バイト）は`survived`まで進み、表示の64バイト先（11540、371012バイト）は`error: HardFault: stack overflow`で止まった。

### mcxPinStateの照合（0.7.0）
`MCXPINSTATE_VERIFIED_AGAINST`は開発の初め（2026-09-13）に、同梱コピーと上流の両方で0.7.0に上げてある。その後`arduino_io.h`が変わったのは`de27445`（`SDA`/`SCL`）だけである。
これは`ArduinoPinNum`の外の`static const uint8_t`で、`PIN_WIRE_SDA`/`PIN_WIRE_SCL`と同じ値の別名にすぎない。
ピン番号も`ALIAS_NAMES`/`KNOWN_INSTANCES`の対応も変わらないので、どちらのコピーも変更不要とした（hygieneチェックでも53個が順に一致）。同梱コピーと上流の中身は同一。

### `EEPROM`のIDEからの書き込み・デバッグでの保持
これまで確かめていたのは、IDEが実行するコマンド（`LinkServer flash load`、gdb-bridge経由の`load`）だけだった。
起動回数を`EEPROM`に数える小さなスケッチ（印が消えていればそう表示）をCLIで両ボードに書き込み、`boot count 1`にしておいた。
そのうえでユーザーがmacOSのArduino IDE 2から、2枚つないだまま、ボードごとに書き込みボタンとDebugボタン（続行まで）を試した。
4回とも`EEPROM kept`で、回数が引き継がれた。

### 書き込みスクリプトの`--probe`に保険
IDEは普段ポートを選んだ状態なので、`upload.sh`/`upload.bat`は**ボード1枚でも**ポートのシリアル番号を`--probe`に渡す。
LinkServerは一覧に無い番号だと`No probes matched`で書き込み自体を拒む（macOSで確認。大文字小文字は区別しない）。
WindowsとLinuxのIDEがLinkServerと同じ形で番号を報告するかは未確認で、違えば**0.6.0で動いていた1枚の書き込みがWindows/Linuxの全員で壊れる**。

**変更**: 先に`LinkServer probes`を実行し、ポートの番号が一覧にあるときだけ`--probe`を渡す。無ければ渡さず（0.6.0と同じ）、その旨を表示する。複数枚で失敗したときは「ポートをプローブに結び付けられなかったので、1枚だけつないで」と案内する。
- デバッグ中（gdbserverが使用中）のプローブも一覧に出ることを確かめた。したがって「一覧に無いから`--probe`を外す」ことで、使用中のボードを飛ばして別のボードに書き込むことは起きない
- `upload.bat`は、Windowsのデバイスインスタンスパス（`6&2ecf2a0a&0&0001`のような形）が来ても行が分割されないように、`set "VAR=..."`で受ける
- `upload.bat`をCRLFにし、`.gitattributes`に`*.bat -text`を置いた。cmd.exeはLFだけのバッチで`goto`のラベルを見失うことがあり、今回ラベルが増えたため。リポジトリにもリリースzipにもCRLFのまま入る

**macOSでの確認（2枚接続）**: `arduino-cli upload -p`でA153・N947それぞれに書き込み（`Probe:`が出る）、小文字の番号でも書き込める、一覧に無い番号（`6&2ecf2a0a&0&0001`）では`--probe`を外して`Multiple probes detected`と案内が出る、ポート未選択は従来どおり。
1枚接続で番号が一覧に無い場合（0.6.0と同じ動き）は、Windows/Linuxの確認で見る。

### ステージング: Windows/Linuxの書き込み・デバッグ確認用に`0.7.0-rc1`をプレリリース
0.6.0-rcと同じ形。タグ`0.7.0-rc1`（`ee3b0dc`）をprereleaseで作り、zipは`mcx-arduino-core-0.7.0.zip`（SHA-256 `f3999eaf…`、9121660 bytes、ダウンロードし直して一致）。
`staging-0.7.0`ブランチ（`main`から）の`package_nxp_mcx_index.json`に、このzipを指す`0.7.0`エントリを末尾に足した。`main`のindexは無傷。

**公開前に確認したこと**: zipにWindows exeがある、`upload.sh`/`launch.sh`/gdb-bridgeの実行ビット、`upload.bat`がCRLF、`platform.txt`が新しい`regex.data`。
開発用symlinkを退避してzipを`0.7.0`として展開し、両ボードのコンパイル（`--warnings all`で警告0）、`debug --info`の解決、ポート指定の書き込み（両ボードで`Probe:`が出て成功）、同梱`EEPROM`のサンプルのコンパイル。symlinkは戻して`-dev`が使われることを確認した。
arduino-cliに`staging-0.7.0`のURLを渡して`0.7.0`が選べることも確認した。

**タグのCIが赤くなるのは想定内**: `--release`で`changelog-heading`・`package-index-entry`・`doxygen-freshness`の3件だけが落ちる（ローカルで再現）。

**気づいたこと**: `package-index-entry`のメッセージが「newest is 0.5.0」と言う。`versions[0]`を最新として出しているが、0.6.0のエントリは配列の末尾にある。判定には影響しない（表示だけ）。

**Windows・Linuxでの結果**: ユーザーが`staging-0.7.0`経由で入れ、A153を1枚つないでポートを選んで書き込んだところ、**両方で`Probe: <番号>`が出た**。
WindowsとLinuxのポート検出も、LinkServerと同じ形のシリアル番号を返している（保険の分岐には入らなかった）。
macOSでは、ユーザーがIDEで2枚つないだまま、各ボードのデバッグをもう一度試して問題なしと報告した（1枚ずつ順番に。2つのウインドウで同時にデバッグするのは試していない）。
Windows・Linuxでも、2枚つないだままの書き込み（ポートを切り替えてそれぞれ）とデバッグが問題なしと報告を受けた。**これでmacOS・Windows・Linuxの全てで、2枚接続での書き込みとデバッグを確認した**。

あわせて、0.6.0のときに削除し忘れていた`0.6.0-rc2`のプレリリースとタグを削除した（`0.6.0-rc1`はタグごと削除済みだった）。

確認が済んだので、`0.7.0-rc1`のプレリリースとタグ、`staging-0.7.0`ブランチを削除した。本番リリースでは改めてステージングを作って3プラットフォームで確かめる。

### CI（`b47c400`）
`actions/checkout`をv7、`actions/cache`をv6に上げた（Node.js 20の廃止対応）。`arduino/setup-arduino-cli`はv2（Node.js 20）より新しいリリースが無いので、arduino-cliはGitHubのリリースから直接入れ、チェックサムファイルで照合する。`workflow_dispatch`に`runner`入力を加えた（2026-10-19に`ubuntu-latest`が切り替わる前に`ubuntu-26.04`を試すため）。2026-09-25に`ubuntu-26.04`で3ジョブとも通った（run 36163631573）。

### リリース準備（F）
**1. CHANGELOG**: 0.6.0以降の全コミットと突き合わせ、抜けていた6項目を足した（チュートリアルの新しい節、移植手順のEEPROMの節、READMEの更新、`upload.bat`のCRLF、CI、開発記録の分離）。見出しの確定は`main`へのマージ直前に行う。

**2. ドキュメント監査**（Exploreエージェント）: リンク・アンカー・パス・スケッチ名・`release_check`の表はすべて正しかった。見つかったもの（1件ずつ実物で確かめてから直した）:
- TUTORIAL（両言語）: `analogWrite`の節が「2.4節のADC」を参照（正しくは2.5節）、「周期は1kHz固定」（`analogWriteFrequency()`で変えられる）、API対応表の案内先がREADME（今は`API_COMPATIBILITY.md`）。英語版に日本語版にある`img/buttons.png`が無かった
- README（両言語）: 構成図の`libraries/`に`EEPROM/`が無く、「どれも別リポジトリで開発」と書いていた。`setWireTimeout`が`Wire2`でも効くことが抜けていた
- CLAUDE.md: 動作確認済み表のA153限定の記述（`A0-A3`・FlexPWM0・`Serial1`=D0/D1）、UNO互換マクロの「コンパイル確認のみ」（`release_check/01`で実行時に確かめている）、symlink名`0.2.0-dev`、ワークフローが1本しか載っていない、`SDBitmapViewer`（正しくは`SDBitmapViewerDemo`）、v0.4.0当時の「macOSでしか確認していない」、N947の「残るはバージョン番号の更新」
- `docs/porting_a_new_board.md`: 時計の表の`Serial1`が0.6.0で実測して直す前の値のまま（A153 96MHz→12MHz、N947「attachが無い」→12MHz）。0.6.0のCHANGELOGは「移植手順に反映した」と書いていたが、入っていなかった。N947のI2Cが常にFlexComm2の時計を使うという注記も、0.6.0で直った後のまま
- N947のvariant README: A153のI3CピンがD18/D19と共有でプルアップ抵抗がある、という誤り（A153のI3Cは`P0_16`/`P0_17`）。0.7.0の分（`Wire2`のターゲット不可、`EEPROM`、書き込み中リセットのバスフォールト、2枚でのデバッグ）の節を足した
- `PIN_MAPPING_N947.md`の`Wire2`の注記、`docs/mcxpinstate_guide.md`の参照先（SDKチューニングのガイドには該当の記述が無い）、`release_check/README.md`（「毎pushで全部コンパイル」は不正確、0.7.0で入れなかったスケッチの理由）
- **コードの誤り**: `NUM_ANALOG_INPUTS`がA153で6だった。ADCがあるのは`A0`-`A3`だけで、`A4`/`A5`の`analogRead()`は`panic()`で止まる。4に直し、「A0-A5すべてADC」と書いていたコメントも直した（`arduino_io.h`の変更だが、ピン番号と`ALIAS_NAMES`には関係しないのでmcxPinStateの照合はやり直し不要）。A153の実機で、`A0`から`NUM_ANALOG_INPUTS`本の`analogRead()`が最後まで通り、`A4`は`error: AnalogIn: unsupported analog pin`で止まることを確かめた
- 残したもの: 同梱`mcxPinState`のREADMEの「three real bugs」（4つ挙げている）は上流で直してから同期する。N947の`Wire1`のRSTDAAの根本原因が未特定なのは事実どおり

**3. Doxygen**: 再生成。warningは0。Homebrewの更新で1.17.0から1.18.0に上がっていたので、差分の大半はその分。同梱ライブラリ（EEPROMなど）は以前から対象外。

**4. ライセンス**: `LICENSE`を2点直した。SDKのファイルは「無改変」と書いていたが、`semihost_hardfault.c`を0.7.0で変えたので例外として明記した。互換実装の注記が`Arduino.h`だけを対象にしていたので、`arduino_api/`全体と同梱`EEPROM`に広げ、0.7.0で参照したUNO R4のコア（ArduinoCore-renesas）とavr-libc（文書）を足した。

**5. 機械チェック**: `git status`・`TODO`/`FIXME`・オープンなIssue（0件）・gdb-bridgeのバイナリとソースが同じコミット（`f3d234c`）で更新されていること・`go test`を確認。どこからも使われていない`variants/frdm_mcxa153/upload.sh`（0.1.2のOpenOCDの試みの名残）を削除した。`package-index-entry`のメッセージが「newest is 0.5.0」と言うのを、最も大きい版を出すよう直した。リリースzipは約9.1MB。

**6. 全サンプルのコンパイル**: 両ボードのfull tierで全部通った（A153 85本、N947 90本。`NUM_ANALOG_INPUTS`を直したあとに流し直した結果）。

**7. `release_check`（実機）**:
- `01`: 両ボード`ALL OK`（A153 110項目、N947 112項目）
- `04`: 両ボード`CONFLICT`/`MISMATCH`なし。ビルドで`mcxPinState`の`#warning`も出ない
- `06`: 1回目は両ボードで「前回のデータがLOST」の`1 FAILED`。前回の`06`のあと、IDE確認用のスケッチが0〜7番地に印を書いていたためで（`06`は0〜999番地の模様を見る）、`EEPROM`の不具合ではない。失敗した実行は完了の印を残さないので、次は通しで`ALL OK`、その次は前回のデータが書き込みをまたいで`kept (OK)`で`ALL OK`（両ボード）
- `07`: 両ボード`ALL OK`。A153は1000回で読めないフラッシュ0回、N947は270回の起動が読めないフラッシュを見つけ、失敗0
- `02`: 両ボードで、ユーザーがロジックアナライザ・スコープ・音で確認してOK（ピンの順番のHIGHはA153 34本・N947 31本、PWMの6チャンネルと周波数変更、`tone`、D2の方形波）。GPIOの切り替えは`digitalWrite()`がA153 1.27MHz・N947 2.05MHz、SDKのAPIがその約34倍
- `03`: 両ボードOK。SW2の3回がすべて数えられ、`detachInterrupt()`後は反応なし、LOWレベルの割り込みは押している間に大きく増えた
- `05`（N947）: ユーザーがロジックアナライザで`Wire2`のSTART・アドレス・STOPを確認してOK
- `11`・`12`・`13`: 両ボード`ALL OK`（配線1: D0-D1・D2-D3・D4-D5・D6-D7・PWM0-D8・D11-D12・MikroBusのMOSI-MISO、N947は加えて`MB_TX`-`MB_RX`。3本まとめて挿したままで流せた）
- `14`: 両ボード`ALL PASS`（A153 42項目、N947は`Wire2`の節を含めて77項目）。配線1を全部外してから挿す。N947の`MB_TX`-`MB_RX`は`Wire1`のピンなので、残すと`Wire1`の節を妨げる
- `24`: 両ボード`ALL OK`（それぞれ9項目）。D18-D18・D19-D19・GND-GNDでつなぎ、ビルドを済ませてから2枚に同時に書き込んだ（RESETの押し直しは不要だった）
- `21`（A153）: 40秒・211ループで`WARNING`0件。`Serial1`（D1-D0）は毎回前のループの`hb<番号>`を受け取り、`SPI1`は`0x1234`が返り、温度は約25.4℃。最初の試行ではジャンパの挿し間違いで`Serial1`が毎回空だった（配線を直して解消）
- `22`（A153）: P3T1035xUK-ARD（0x72）をD18/D19につなぎ、15秒で36回の読み出しがすべてOK（`requestFrom()`の`stop=false`/`true`とも）、25.000〜25.125℃
- `23`（A153）: `SDBitmapViewerDemo`（`Waveshare_TFT_Touch` 1.3.0、SD 1.3.0）で、ユーザーが画像の崩れ・速度とも問題なしと確認。1枚目は765ms
- `21`（N947）: 40秒・210ループで`WARNING`0件。`Wire2`は毎回`134`（NAK）がすぐ返り、`SPI1`は`0x1234`、温度は約26.2℃
- `22`（N947）: 同じモジュールで15秒・36回の読み出しがすべてOK、24.875〜25.250℃
- `23`（N947）: ユーザーが画像の崩れ・速度とも問題なしと確認。1枚約590ms。タッチ（上半分・下半分・長押し）も認識
- 取り込みの注意: 書き込みの前にLinkServerがボードをリセットするので、配線を替えたあとの前のスケッチが一瞬動き、その出力（配線が合わないための`FAIL`）が次の取り込みの先頭に入る。判定は見出しより後の行だけで行う

**これで`release_check`（`0n`・`1n`・`2n`）は両ボードとも全部通った。**

### v0.7.0リリース完了
- CHANGELOGを`[0.7.0] - 2026-09-26`に確定、`0.7.0-dev`を`main`へfast-forwardでマージ（`66980c5`→`c85b61b`、35コミット）
- リリースzip: `git archive --format=zip --prefix=mcx/ main:hardware/nxp/mcx`。SHA-256 `a788643a2ce6374f6a9b3085b2df785693aa90b919ad0571f66850339f3c8cfb`、9122003 bytes。公開前に、Windows exe・実行ビット・`upload.bat`のCRLFを確認し、開発用symlinkを退避してzipを`0.7.0`として展開、両ボードのコンパイル（警告0）・`debug --info`・ポート指定の書き込みを確認
- `gh release create 0.7.0`（Latest、ノートはCHANGELOGの0.7.0の節）。ダウンロードし直したchecksumが一致
- `staging-0.7.0`（`main`から、0.7.0エントリを追加）でmacOS・Windows・Linuxを確認: Boards Managerからのインストール、ビルド、書き込み、IDEのDebug（ブレークポイント・ステップ実行）がすべてOK。macOSは`packages/nxp`をまるごと`packages/`の外へ退避し、ツールチェーンのダウンロードから確かめた
- `main`に0.7.0エントリを追加（`114d8b6`）、`update_package_index.yml`を`main`に対して手動実行して成功。計算値がエントリと一致したので書き換えなし。`--release`付きhygieneは`main`で全項目pass
- タグ`0.7.0`のpushで動いた`update_package_index.yml`と、エントリ追加前の`main`の回帰チェック（`package-index-entry`だけ）が失敗したのは想定どおり
- `staging-0.7.0`・`0.7.0-dev`ブランチは役目を終えたのでリモート・ローカルとも削除。開発環境（`packages/nxp`）を戻した

これでv0.7.0のリリース作業が全て完了。

---

## v0.7.1（`0.7.1-dev` ブランチ、`main`から切ったパッチリリース、2026-09-28リリース）

2026-09-28、0.7.0の`main`から`0.7.1-dev`を切った（`8096795`）。`platform.txt`・`Doxyfile`を0.7.1に。`arduino_io.h`は0.7.0から変わっていないので、同梱`mcxPinState`の`MCXPINSTATE_VERIFIED_AGAINST`も0.7.1に上げた（上流の`mcxPinState`は0.8.0のまま）。
0.8.0（`0.8.0-dev`）と並行するので、ローカルIDE用のsymlinkはそのとき作業ツリーで切り替えたブランチの名前に付け替える。

### LinkServer 26.9.130でFRDM-MCXA153に書き込めない（`077650d`）
**報告**: LinkServerを26.9.130に上げたら、Arduino IDEからA153に書き込めなくなった。N947は問題なく、LinkServerを前の版に戻すと直る。

**症状**: 26.9.130はA153のフラッシュを32KBと判定する（ログに`Flash variant 'MCXA1x3 ...' detected (32KB = 4*8K at 0x0)`）。32KBを超えるスケッチ（46KBの`hello_world`など）はすべて`Attempt to load into missing flash area`で失敗し、32KB以下なら書ける。
同じELFを26.6.137で書くと`128KB = 16*8K`と判定されて成功する。チップを消去した状態でも26.9は32KBと判定したので、動いているスケッチの状態とは関係ない。
LinkServerのデバイス定義（`devices/`のJSON）は両版とも128KBのままで、26.9のリリースノートに「Fixed flash size detection for some MCXAxxx devices」とある。**このコアの不具合ではなく、NXPへの報告はユーザーが行う**。
原因の詳細は、LinkServerの使用許諾（使用結果の報告の公開を制限している）に配慮して、この公開リポジトリには書かない。

**対処**: A153のときだけ、書き込み（`upload.sh`/`upload.bat`）とデバッグ（`gdb-bridge`）が26.9を避ける。
- 入っているLinkServerを新しい順に並べ、A153のときだけ各候補に`--version`を聞いて、26.9.xなら次へ進む。N947では版を聞かず、これまでどおり最新を使う。`--version`は1回0.2〜0.9秒
- 26.9しか無いときはそれを使う（32KB以下は書けるため）。書き込みに失敗したら「26.6以前も並べて入れれば自動でそちらを使う」と案内する。失敗の原因が別（複数ボードなど）のこともあるので、案内は「上のエラーが`missing flash area`なら」という条件付きにした。`gdb-bridge`は26.9を使うときに最初から警告を出す
- 避ける版の一覧は`upload.sh`の`flash_size_bug()`、`upload.bat`の`:consider`、`gdb-bridge`の`flashSizeBug`の3か所。NXPが直した版を出したら、46KBの`hello_world`が書けることを確かめてから揃えて更新する
- LinkServerの`-o /device/memory/0/flash-driver=<ファイル>`で26.6のフラッシュドライバを指せば、26.9本体のままでも書けることは確かめた。ただし旧ドライバをこのコアに同梱することは使用許諾（再配布の禁止）上できず、結局旧版が入っていることが前提になるので、版を選ぶ方式にした
- `gdb-bridge`は`findLinkServer()`が候補を全部並べる形になった（以前は最新の1つだけを見ていて、その中に実行ファイルが無ければ「見つからない」だった）。5つのバイナリを前回と同じ手順（go1.27.1、`-ldflags="-s -w" -trimpath`）でビルドし直した
- `upload.bat`はCRLFを保つためPythonで`newline=''`を指定して書き換えた

**確認（macOS、26.9.130・26.6.137・26.5.59・25.6.131が入った状態）**:
- A153: `upload.sh`・`arduino-cli compile -u`（IDEと同じ経路）・gdb-bridge経由の`load`のすべてで26.6.137が選ばれ、46KBを書けた（2枚接続中でもgdb-bridgeはA153のプローブを選んだ）
- 候補を26.9だけにしたコピーで、書き込みが失敗して案内が出ることを確認
- N947: `upload.sh`・gdb-bridgeとも26.9.130のままで成功
- Windows・Linux: 下のステージングで、ユーザーが問題なしと確認

### 旧版LinkServerのダウンロード先（`cf7a62d`）
NXPの製品ページには最新版しか並ばず、「Download」の先はNXPアカウントでのサインインが必要（その先に旧版の一覧があるかは見ていない）。
ファイル名に版を入れた直接URL（`https://www.nxp.com/lgfiles/updates/mcuxpresso/LinkServer_26.6.137.<拡張子>`）ならサインインなしで取れる。
Windows `.exe`、macOS `.aarch64.pkg`・`.x86-64.pkg`（Intelはハイフン。`x86_64`は404）、Linux `.x86_64.deb.bin`・`.aarch64.deb.bin`の5つがHEADで200を返すことを確かめ、README・TUTORIAL（両言語）の注意書きに載せた。

### ステージング: Windows/Linuxの確認用に`0.7.1-rc1`をプレリリース
0.7.0-rcと同じ形。タグ`0.7.1-rc1`（`077650d`）をprereleaseで作り、zipは`mcx-arduino-core-0.7.1.zip`（SHA-256 `13df362d…`、9134399 bytes、ダウンロードし直して一致）。`staging-0.7.1`ブランチ（`main`から）のindexの末尾に`0.7.1`エントリを足した。`main`のindexは無傷。
公開前に、zipの実行ビット・`upload.bat`のCRLF・`version=0.7.1`を確認し、zipを`0.7.1`として展開して両ボードのコンパイル（警告0）・A153への書き込み（26.9を避けて成功）・`debug --info`の解決を確認した。arduino-cliでstagingのURLから`0.7.1`が選べることも確認。
タグのCIは`--release`の3件（`changelog-heading`・`package-index-entry`・`doxygen-freshness`）だけが落ちた（想定どおり）。

**Windows・Linuxでの結果**: ユーザーが`staging-0.7.1`経由で入れ、26.9と旧版を並べた状態で、A153の書き込みとデバッグが問題なしと確認した。

確認が済んだので、`0.7.1-rc1`のプレリリースとタグ、`staging-0.7.1`ブランチを削除した。本番リリースでは改めてステージングを作って3プラットフォームで確かめる。

### リリース準備
コードの変更がLinkServerの選び方だけなので、**実機の`release_check`（項目7）は省略した**（ユーザー判断）。

**1. CHANGELOG**: `[Unreleased]`に`### Highlights`（2行）と、README・TUTORIALの追記を`### Changed`として足した。見出しの確定は`main`へのマージ直前に行う。

**2. ドキュメント監査**（Exploreエージェント）: 新しい注意書きは英語版・日本語版で事実・5つのURL・アンカーとも一致していた。見つかったもの（実物で確かめてから直した）:
- **`upload.bat`が版を名前順（`sort /r`）で並べていた**。0.7.0からの並べ方だが、26.12が出ると26.9が上に来る。そうなるとA153には26.6、N947には26.9が選ばれ、版を数値で比べるgdb-bridgeとも食い違う。ディレクトリ名`LinkServer_<版>`から版を読んで数値で比べる形に書き直した（版を聞くための`--version`も不要になった）。**Windowsでまだ動かしていないので、本番のステージングで確かめる**
- 書き込み失敗時の案内が、26.6の載っていない`nxp.com/linkserver`を指していた。READMEのダウンロード表（`#nxp-linkserver-required-for-uploading-and-debugging`）を指すように直し、gdb-bridgeの警告にも同じ案内を足した（バイナリを作り直し、macOSのA153で読み込みと案内を再確認）
- 「ダウンロードページには最新版しかない」は言い過ぎだった（確かめたのは製品ページまでで、サインインの先は見ていない）。「NXPのLinkServerのページには最新版しか載っていない」に直した
- TUTORIAL（両言語）の注記で、見出しの行と本文が1段落につながっていた
- `docs/porting_a_new_board.md`の4節に、LinkServerの版の除外がチップ名ごとであること（新しいチップでは32KBを超えるスケッチで判定サイズを確かめる）を足した
- この開発記録の冒頭（対象の版）と、`docs/`からの相対リンク2件（`CHANGELOG.md`・`mcu.cpp`）。v0.7.0の節の最後にはみ出していた「取り込みの注意」を`release_check`の項目の中に戻した。CLAUDE.mdの開発記録の範囲も直した

**3. Doxygen**: 再生成。warningは0件で、差分は版番号（0.7.0→0.7.1）だけ。

**4. ライセンス**: 変更不要。LinkServerの探し方（固定パス→版付きディレクトリ→`PATH`）はArduinoCore-zephyr由来として記載済みで、版を選ぶ処理は他のプロジェクトを参照せずに書いた。LinkServerのファイルは同梱していない。

**5. 機械チェック**: オープンなIssueは0件。追加した行に`TODO`や「未確認」は無い。gdb-bridgeのバイナリとソースは同じコミットで更新、`go test`も通る。

**6. 全サンプルのコンパイル**: 両ボードのfull tierを逐次で流し、全部通った（終了コード0）。

**7. `release_check`（実機）**: 省略（上記）。

### リリース作業中に見つかった不具合: A153の直後にN947へ書くと失敗する
`main`へマージしたあと、リリースzipを`0.7.1`として展開してA153→N947の順に書き込んだところ、**N947が`Ed:02: Failed on connect: Ee(F0). Redlink interface error 240`で失敗した**。同じ順で3回くり返して3回とも失敗し、N947だけを書くと成功する。

**原因**: LinkServerは書き込みのあとも`redlinkserv`（ポート23490）を残し、次の起動はそれに「Reconnected to existing LinkServer process」で再接続する。A153を26.6で書くと26.6の`redlinkserv`が残り、N947を26.9で書くと26.9がそれに再接続して失敗していた。
逆（26.9の`redlinkserv`に26.6がつなぐ）は成功し、同じ版どうしならどちらの順でも成功する。**0.7.0は常に同じ版を使っていたので起きず、A153だけ版を変えたこの修正で入った不具合**。

- 版ごとに`redlinkserv`のポートを分ける案（LinkServerの`--config`で`internal-redlink`を変えられる）は、25.6.131に`--config`が無いので採らなかった
- **対処**: 26.9を避けるのを全ボードに広げ、どのボードも同じ版を使うようにした（`upload.sh`・`upload.bat`・gdb-bridge）。26.9しか無いときはどのボードも26.9を使い、失敗時の案内はA153のときだけ出す
- **確認（macOS）**: A153→N947の書き込みを3回くり返して全部成功（両方26.6を使用）。gdb経由の読み込みをA153→N947の順に行い、続けてA153への書き込みも成功。候補を26.9だけにしたコピーでは、N947は成功して案内なし、A153は失敗して案内あり
- **教訓**: 書き込みを1ボードずつ確かめるだけでは、ボードごとに違うツールの版を使ったときの干渉は見えない。2枚つないで**続けて**書く確認を、今回の本番ステージングでもWindows・Linuxで行う

### v0.7.1リリース完了
- CHANGELOGを`[0.7.1] - 2026-09-28`に確定し、`0.7.1-dev`を`main`へfast-forwardでマージ（`4c95194`→`c03ef81`）。公開前の確認でA153→N947の続けての書き込みが失敗し（上の節）、直して`main`を`2dcf78d`まで進めた
- リリースzip: `git archive --format=zip --prefix=mcx/ main:hardware/nxp/mcx`。SHA-256 `20e6679efd51d35cd380a879f0b60ba983d64fff6b6303e2d3012dd308658823`、9134644 bytes。公開前に、実行ビット・`upload.bat`のCRLF・`version=0.7.1`を確認し、zipを`0.7.1`として展開して両ボードのコンパイル（警告0）・`debug --info`・A153→N947の続けての書き込み（3回とも成功）を確認
- `gh release create 0.7.1`（Latest）。ダウンロードし直したchecksumが一致。**ノートは、CHANGELOGから抜き出すコマンドの誤りで一度空のまま公開され、約1分後にCHANGELOGの0.7.1の節に差し替えた**。以後、ノートのファイルの中身を確かめてから公開する
- `staging-0.7.1`（`main`から、0.7.1エントリを追加）でmacOS・Windows・Linuxを確認: インストール、ビルド、書き込み、IDEのDebug、両ボードで26.9を避けること、2枚つないでA153→N947と続けて書き込めることがすべてOK。Windowsで版を数値で比べる`upload.bat`が動くのもここで初めて確かめた
- `main`に0.7.1エントリを追加（`84a5866`）、`update_package_index.yml`を`main`に対して手動実行して成功。計算値がエントリと一致したので書き換えなし。`--release`付きhygieneは`main`で全項目pass
- タグ`0.7.1`のpushで動いた`update_package_index.yml`と、エントリ追加前の`main`・タグの回帰チェック（`package-index-entry`だけ）が失敗したのは想定どおり
- `staging-0.7.1`・`0.7.1-dev`ブランチはリモート・ローカルとも削除。修正は`0.8.0-dev`へマージ（`520ea4e`）し、ローカルIDEのsymlinkを`0.8.0-dev`に戻した

これでv0.7.1のリリース作業が全て完了。

---

## v0.8.0（`0.8.0-dev` ブランチ、開発開始 2026-09-26、2026-10-05リリース）
`platform.txt`のversion系3行・`Doxyfile`のPROJECT_NUMBER・同梱`mcxPinState`の`MCXPINSTATE_VERIFIED_AGAINST`を0.8.0へ。
`arduino_io.h`は0.7.0の完了（`74c1239`でのバンプ）以降`de27445`（`SDA`/`SCL`追加）・`aed3145`（`NUM_ANALOG_INPUTS`修正）の2回変わっているが、
どちらもピン名・並びには触れておらず、hygieneチェックも53個の一致を保ったまま——0.7.0で行った監査がそのまま有効なので、定数だけ動かした。
上流mcxPinStateリポジトリにも同じバンプをコミット・push（`d8423be`）。
ローカルIDE連携のsymlinkも`0.7.0-dev`→`0.8.0-dev`に付け替え、ブランチ名との対応を保った。

**0.7.0完了時点で保留にした候補**（`CLAUDE.md`の「残りのPendingタスク」参照）:
- 上流`r01lib`への反映（他ボード対応が揃うまで保留）
- GPIO治具（A156対応を含む）
- ネットワーク基底クラス（`Client`/`Server`/`UDP`/`IPAddress`）
- Serial RX バッファの拡張
- マルチボード追加（A156が最も安い、N236はセンサー構成の違いが乗る、C444は新規実装規模）

### 0.8.0の範囲を決定（2026-10-02）
- C444の見積もり（A156の4〜6倍：Cortex-M0+で`DWT`・`MSPLIM`・`CFSR`・`UTICK`が無く、ADC16・TPM・EEPROMは一から）と、
  A156・N236・C444の比較を経て、**0.8.0はA156の対応のみ**、順番はA156 → N236 → C444で合意。
  N236を2番目にするのは、オンボードにI3Cセンサーが無いボードの検証をM33の上で先に解いておくため
- **GPIO治具は作らない**。リリース作業の自動化が進んでいて、治具の効果は小さいというユーザー判断
- 実機は5枚とも手元にある。A156は**R59・R60を付け替え済み**（D10・D11をLPSPI1に）。**R75・R76はまだ付いている**（A4・A5がCANトランシーバにもつながる。後で外す）。
  どちらも`CLAUDE.md`の「0.8.0の方針」節に前提として書いた
- SDKはユーザーがSDK Builderから`SDK_2_16_000_FRDM-MCXA156.zip`を取得し`ref/`に置いた。コアの取り込み元（N947の`fsl_clock.c`のハッシュが`SDK_2_16_000_FRDM-MCXN947.zip`と一致）と同じ版で、
  `cores/arduino/sdk/`の共有ドライバはこのzipのものとすべてバイト一致（`semihost_hardfault.c`はこのリポジトリ独自）。
  手元にあった別のA156プロジェクトはb240627・b250521と版が違い、`fsl_lpadc`・`fsl_pwm`・`fsl_ctimer`・SVDも無かった
- LinkServerは26.5・26.6・26.9のどれも`FRDM-MCXA156`・`FRDM-MCXN236`・`FRDM-MCXC444`を持っている。A156はA153と同じ`MCXA1xx.cfx`を使うので、26.9の不具合が出るかを実機で最初に確かめる

### 「ボードは2枚」と決め打ちした`#if … #else`を明示化
A156を足す前の地ならし。`#if defined(FRDM_MCXN947) … #else …`のように**`#else`が「もう一方のボード」を意味する分岐**が
コア・ライブラリ・サンプルに21か所あった。3枚目を足すと、エラーにならずにもう一方のボードの設定で黙ってビルドされるか、
原因から遠い場所で失敗する（`EEPROM.cpp`は上の`#error`で止まるが、そこにA15x系を足すと中の3か所がN947の`fsl_flash`呼び出しへ流れる）。
- 全部を`#elif`でボード名を明示し、最後を`#else #error`にした。`irq.h`の`#if 0`で殺してあったプロトタイプは削除。
  `r01lib_spi.cpp`の最後の`#else`は上流でN236向けだったので`#elif CPU_MCXN236VDF`として残した。
  `EEPROM.cpp`は中の3か所をチップではなく`EEPROM_ROM_FLASH_API`（ブートROMのフラッシュAPI）で分けるようにし、チップの振り分けは先頭の1か所だけにした。
  `test_PROGMEM_F_ARDUINO_macros`の`ARDUINO_FRDM_<board>`の確認も、実行時の`check(..., false)`から`#error`にした
- **何も変わっていないことを、バイナリの一致で確かめた**: 変更前後で全サンプル（`examples/`の3群と同梱ライブラリのサンプル、92本）を両ボードでビルドし、
  `objcopy -O binary`したイメージのSHA-256を比べて**177件すべて一致**（ビルド先のパスを変えても同じイメージになることも事前に確認）。
  動作が変わり得ないので、実機の再確認は不要と判断
- hygieneチェックに`board-fallback`を追加。ボードやチップのマクロ（`CPU_MCX*`・`FRDM_MCX*`・`ARDUINO_FRDM_MCX*`）を条件に持つ`#if`の連鎖で、
  `#else`の最初の行が`#error`でないものを落とす。C444だけを条件にする連鎖（Kinetis系とLPI2C/LPSPI系の切り分け）は対象外。
  わざと悪い例を置いて検出されること、C444の切り分けが検出されないことを確認した
- `docs/porting_a_new_board.md`の§3に「新しいボードの最初のビルドは各`#error`で止まるので、それを順に潰す」ことを追記

### A156で LinkServer 26.9 を確認、gdb-bridgeのプローブ選択を直した（2026-10-03）
- **26.9の不具合はA156には出ない**。26.9.130は`Flash variant 'MCXA1x6 ...' detected (1MB = 128*8K at 0x0)`と正しく判定し、
  46KBのイメージの書き込みと`verify`が通った。A156のvariantがまだ無いので、A153向けの`hello_world`のELFを`MCXA156:FRDM-MCXA156`として書いた
  （確かめたのは書き込みだけ）。3か所の判定と「A153だけ」という説明文は変えない
- **A156のオンボードMCU-LINKはチップ名を名乗らない**。`LinkServer probes`で`MCU-LINK on-board (r0E7) CMSIS-DAP V3.128`、`Device`・`Board`列が空
  （A153・N947のプローブは`MCU-LINK FRDM-MCXA153 ...`とボード名・チップ名を返す。MCU-LINKのReadmeによると、これはプローブに書き込まれた
  識別文字列の有無で、ファームウェアの版ではない。N947も同じV3.128で名乗る）。gdb-bridgeは2枚以上のとき`Device`列でプローブを選ぶので、
  そのままでは2枚接続でA156をデバッグできなかった
- **変更**: チップ名が一致するプローブが無く、`Device`列が空のプローブがちょうど1つなら、それを選ぶ。他のプローブは別のチップを名乗っているので、
  候補はそれしかない。空のプローブが2つ以上ならシリアル番号を挙げてエラーで止める。単体テストを4件追加し、「空ならエラー」だった1件の期待値を変えた。
  5つのバイナリを同じ手順（go1.27.1、`-ldflags="-s -w" -trimpath`）でビルドし直した
- **実機**: A156＋A153の2枚接続で、gdbから`gdb-bridge`をそれぞれのDEVICEで起動し、正しいプローブが選ばれた。
  `0x20010000`がA156では読め、SRAMが32KBのA153では`Cannot access memory`になることで、つながったチップも確かめた

### A156のピン割り当てを決めて`PIN_MAPPING_A156.md`を下書き（2026-10-03）
回路図（7・8・3ページを300dpiで画像化して読んだ）とZephyrの`MCXA156VLL-pinctrl.h`で割り当てとALTを確かめた。
- **オンボードのP3T1755がArduinoのD18/D19（`P0_16`/`P0_17`、`LPI2C0`）に直結**している（0Ωの抵抗R77/R78経由、2.2kΩのプルアップ付き）。
  A153・N947のような専用ピンが無く、I3C0もセンサーにはこの2本（ALT10）でしか届かない（他の候補の`P1_30`/`P1_31`は48MHz水晶、`P1_8`/`P1_9`はカメラヘッダ）。
  I3Cを`Wire1`にすると`Wire`と同じピンを取り合うので、**`Wire`=D18/D19（センサーも`0x48`でここ）、`Wire1`=MikroBusのI²C（`LPI2C3`）**とし、I3C0は使わない（ユーザー判断）。
  `Wire1`は`MB_SDA`-`D18`・`MB_SCL`-`D19`のジャンパで、センサーの読み出し・`Wire`との間のターゲットモード・タイムアウトを1枚で確かめられる
- **UART**: `Serial`=USB（`LPUART0`）、`Serial1`=D0/D1（`LPUART2`）、**`Serial2`=MikroBus（`LPUART1`）を新設**（ユーザー判断。どのボードにも無かった名前）
- **PWM**: `PWM0`〜`PWM5`はA153と同じ`P3_11`〜`P3_6`（FlexPWM0、モーター制御ヘッダJ3）。D3/D5/D6/D9のFlexPWM1は0.8.0では見送り（ユーザー判断）
- **ADC**: A0〜A5の6本ともADC1（A153はA4/A5がデジタルのみ）。A4/A5はR75/R76を外す前提
- 上流由来の`io.h`のA156ブロックは出荷時のボード（D10=`P3_13`、D11=`P3_15`、`GREEN`=`D10`）を前提にしていて`PWM0`〜`PWM5`も無いので、コア側のコピーを付け替え後のボードに合わせて直す。
  `arduino_i2c.cpp`の「`I3C_SDA`のピンなら`Wire1`」（A156では`I3C_SDA`=`I2C_SDA`）と「`MB_SDA`のピンならN947の`Wire2`」の判定もボードで分ける必要がある

### A156のvariantとコアの分岐を作り、実機で起動・EEPROM・Wire/Wire1を確認（2026-10-03）
**variant**（`variants/frdm_mcxa156/`）は、`include/`・`src/`・`svd/`の全ファイルを`SDK_2_16_000_FRDM-MCXA156.zip`から無改変でコピーした。
A153のvariantがどこから来たかを先に確かめてある: ドライバ・スタートアップ・デバイスヘッダはSDK 2.16.000とバイト一致で、
`clock_config`・`pin_mux`・`peripherals`だけがConfig Toolsの出力（ユーザーのMCUXpressoプロジェクト由来）、`fsl_lpadc`・`fsl_ctimer`は新しいSDKから持ってきたもの。
A156はこの3組もSDKの`devices/MCXA156/project_template/`のものにした（`board.h`をここから取ったA153と揃えた）。
- **リンカスクリプト**: メモリマップはSDKのマニフェストの値（`PROGRAM_FLASH` 1MB、`SRAM` 120KB、`SRAMX` 12KB）。末尾16KBを`EEPROM_FLASH`に。
  A153のスクリプトから`SRAMX1`の分を除いた形で、ヒープ16KB・スタック4KBはN947と同じ
- **`boards.txt`**: FPUありで`-mfpu=fpv5-sp-d16 -mfloat-abi=hard`（SDKのプロジェクトの設定と同じ。A153は`+nodsp`でFPU無し）。
  `upload.maximum_size`=1008KB、`maximum_data_size`=120KB。プローブのVID/PIDはA153・N947と同じ`0x1FC9`/`0x0143`だった。`tools/gdb-bridge/a156.cfg`を追加

**コアの分岐**。最初のビルドで止まった`#error`を順に潰し、A153と同じ作りのものはA153の分岐に`|| defined( CPU_MCXA156VLL )`で入れた:
- `io.h`: 上流由来のA156ブロックを付け替え後のボードに直した（D10=`P2_6`、D11=`P2_13`、`GREEN`=`P3_13`、`PWM0`〜`PWM5`を追加、
  `SPI_*`はA153・N947と同じくD10〜D13（上流ではMikroBus）、`I3C_SDA`/`I3C_SCL`は`D18`/`D19`の別名ではなく`P0_16`/`P0_17`そのもの）。
  `io.cpp`のピン表と列挙の一致は機械的に確かめた（81本）
- `AnalogIn`: A153の分岐を共有し、インスタンス（ADC1）とピン表だけ分けた。チャネルはZephyrのpinctrlとSDKのLPADCポーリング例（ADC1・ch8・VDDA）で確認
- `PwmOut`: ピンもALT（5）もA153と同じで、サブモジュールのクロックゲート名だけ違う（`kCLOCK_GatePWMSM0`→`kCLOCK_GatePWM0SM0`）
- `Serial.cpp`: `LPUART1`（MikroBus）・`LPUART2`（D0/D1）を追加。`arduino_serial`に`Serial2`、`arduino_main.cpp`に`serialEvent2`（いずれもA156の分岐だけ）
- `arduino_i2c.cpp`: `Wire1`を`MB_SDA`/`MB_SCL`（`LPI2C3`）に。「I3Cのピンか」の判定はA156では常に偽。`r01lib_spi.cpp`・`irq.c`・`InterruptIn.cpp`（GPIO0〜4）・`arduino_tone.cpp`・`EEPROM.cpp`（ブートROMのフラッシュAPI、`UNIT`=16）
- `mcu.cpp`: SDKのテンプレートは周辺機能のクロックを付けず、`BOARD_InitPins()`もPORT0しか触らないので、A153の`pin_mux.c`/`clock_config.c`がやっている分
  （PORT0〜4・GPIO0〜4のクロックとリセット解除、LPI2C0/1/3・LPSPI0/1を`FRO_HF_DIV`の96MHzに、I3C0を48MHzに）をここで行う。結果のクロックはA153と同じ
- 上流のA156分岐にあった誤り: `i3c.cpp`のエラーメッセージが「FRDM-MCXA153」、`arduino_io.h`の`NUM_ANALOG_INPUTS`の連鎖に`#else`が無かった（board-fallbackは`#else`の無い連鎖を見ないので素通りしていた）
- サンプルは、A153と同じ設定でよいもの（`Serial1`がD0/D1、EEPROMの`UNIT`、`setWireTimeout`の400kHzでの上限など）に分岐を足した。
  `test_Wire_target_self`は`Wire1`もLPI2Cなので両方で回し、`setWireTimeout`のテストはN947の`Wire2`と同じ配線で`Wire1`も回すようにした

**実機で分かったこと**
- **A156はリセット後、ほぼ全ピンの入力バッファが切れている**（`PCR.IBE`=0。読めたのは`P0_6`（SW3/ISP）と、デバッグUARTとして`pin_mux.c`が設定した`P0_2`だけ）。
  このままだと`digitalRead()`は常に0で、`Wire`は最初の転送で止まった（LPI2CがSCLのHighを見られず待ち続ける）。A153では同じコードで問題が無いので、
  A153はリセット値かConfig Toolsの`pin_mux.c`で入っている。`DigitalInOut`のコンストラクタと`pin_mux()`で、A156に限って入力バッファを入れるようにした
  （`pin_mux()`でも入れるのは、`AnalogIn`がアナログピンで切るため）
- **確認できたこと**: `hello_world`（起動・クロック・`Serial`）。`test_EEPROM`がALL OK（リセットをまたいだ保持も）、もう一度書き込んでも前回のデータが残った。
  `Wire`のスキャンでP3T1755（`0x48`）が見つかり温度が読めた。`Wire1`（MikroBus、何もつないでいない）のスキャンは止まらずに終わる。
  `test_Wire_target_self`が`Wire`・`Wire1`ともALL OK（N947の`LPI2C3`と違い、A156の`LPI2C3`はターゲットとして応答する）
- **A153・N947のバイナリが変わっていないこと**は、前回と同じく全サンプルのイメージのSHA-256で確かめた。途中で`i3c.cpp`の行数を変えたら、
  I3Cを含む49件（177件中）が変わった。1件を比べると違いは4バイトで、`i3c.cpp`の`assert(false)`が埋め込む行番号（363→362）だった。
  A156の分岐の行数を元に戻すと、49件とも一致に戻った。
  **行数の変わる編集は、後ろに`assert()`がある翻訳単位ではバイナリの比較を崩す**

**センサーを読むサンプル**: ボードに依らない名前をコアに置くか、サンプルごとに書き分けるかをユーザーに聞き、**サンプルごとの`#if`**に決まった
（N236・C444のオンボードセンサーは別物の加速度センサーで、共通の名前を置いても効く範囲が狭い）。
各サンプルの先頭で`SENSOR_WIRE`を`Wire1`（A153・N947）か`Wire`（A156）に定義し、コード中の`Wire1`をそれに置き換えた（コメントと文字列は元のまま）。
マクロにしたのは、A153・N947のバイナリを1バイトも変えないため（参照変数だと最適化次第で変わり得る）。
`test_Wire_begin_address`は、A156には`begin(address)`を断るバスが無い（`Wire1`もLPI2C）ので前半だけを`Wire`で行う。
`test_combined_peripherals`・`release_check/21`は、A156では全部が別の周辺機能なので`Serial1`・`Serial2`（MB_TX→MB_RXのジャンパを追加）・`Wire1`のプローブ・`SPI1`を同時に回す。
`release_check/01`にA156のクロック（LPI2C0/3・LPSPI0/1が96MHz、LPUART1/2が12MHz）と`Wire1`のスキャンを足した。
- 編集した29本を含めA156で全85本がビルドでき、A153・N947は全177件のイメージが変更前と一致した
- **実機**: `release_check/01`がA156でALL OK（クロック、`Wire`でのセンサー、Streamと5引数`requestFrom()`、ターゲットモード、`Wire1`のスキャン）

**残り**（0.8.0の残作業）:
- 配線の要る確認: `Serial1`・`Serial2`のループバック、`release_check/11`・`14`・`21`、`MB_SDA`-`D18`・`MB_SCL`-`D19`のジャンパでの`Wire1`、FlexPWM・ADC・tone・SPIの実機確認、`release_check`の全項目
- `mcxPinState`の上流（同梱側は直した）、文書（READMEの対応表、API_COMPATIBILITYなど）

### CIのマトリクスにA156を追加（2026-10-03）
- `regression_check.yml`の`board`に`frdm_mcxa156`を追加。`compile_examples.sh`の「`_N947`で終わるサンプルは他のボードで飛ばす」を、
  末尾がチップ名（`_A153`・`_N947`・`_A156`など）ならそのボード以外で飛ばす形にした。3ボード分のドライランで、`_N947`の7本がA153・A156だけで飛ぶことを確認
- 同じスクリプトでA156のfast tierをローカルで流し、24本すべて通った。`--warnings all`での警告はA153・A156とも0件

### 実機確認と不具合の修正（2026-10-03〜10-05）
開発中は`CLAUDE.md`の「0.8.0の方針」節に書いていたもの。リリース時にここへ移した。

- **ジャンパの要る確認は済んだ**（2026-10-04）: `release_check/11`・`12`・`13`・`21`がALL OK（`21`は`Serial2`のループバックを含めて欠落なし）、`14`がALL PASS（`Wire1`も）。
  `MB_SDA`-D18・`MB_SCL`-D19でつなぐ`test_Wire_Wire1_jumpered_A156`（新規。のちに`release_check/15_wire_wire1_jumpered_A156`へ移した）もALL OK（`Wire1`からのセンサー、`Wire`↔`Wire1`のターゲットモードの両方向、D18・D19をLOWに押さえたときの`Wire1`）。
  `13`のサーボの項目で`PWM0`（J3の5番）の16ビット分解能のパルス幅も確かめた
- **配線の要らない`release_check/04`・`06`・`07`も通った**（2026-10-04）: `04`はCONFLICT・MISMATCHなし、`06`は2回ともALL OK（書き込みをまたいだ保持も）、
  `07`はALL OK（1000回中759回が書き込み中に切られ、読めないフラッシュでの起動は0回）
- **`release_check/03`も通った**（2026-10-04、SW2＝`P1_7`）。1回目はPhase 1が時間切れになったが、押すのが30秒の窓に間に合わなかっただけ
  （エッジ割り込みと`digitalRead()`の監視を並べた切り分けで、取りこぼしが無いことを確かめた）。対話型のスケッチは、書き込み後に**RESETを押してもらってから**操作してもらうと窓に収まる
- **`attachInterrupt()`の2つの不具合を0.8.0で直す**（2026-10-04、ユーザー判断。全ボード共通）:
  (1) 初回に作る`InterruptIn`が`DigitalIn(pin)`＝入力・`PullNone`でピンを設定し直し、`pinMode()`のプルと向きを消していた（A156のSW2で`PCR=0x1000`を見て発覚）。
  `arduino_io.cpp`が`pinMode()`のモードを覚えておき、`InterruptIn`を作った直後にかけ直す。
  (2) `CHANGE`が`rise()`→`fall()`の順に設定していて、ピンの割り込み設定は1つなので立ち下がりだけになっていた。`InterruptIn::change()`（EitherEdge）を足した。
  テストは`test_attachInterrupt_keeps_pinMode`（配線不要）。プルの有無は**ピンを逆に駆動して離し、引き戻されるかで見る**（読むだけだと浮いたピンでも通る。
  最初の版は修正前のコアでも読み取りの項目が通った）。3ボードとも修正前8 FAIL→修正後ALL OK。
  `release_check/03`（SW2を`INPUT_PULLUP`にしてから`attachInterrupt()`）も修正後のコアで3ボードとも通った
- **`analogRead()`のあとのピンがデジタルで読めない不具合を直した**（2026-10-04、全ボード）。`AnalogIn`がIBEを切り、A156以外は誰も入れ直していなかった。
  `io.cpp`の`DigitalInOut`がMCXの3チップでIBEを入れる。テストは`test_digitalRead_after_analogRead`（配線不要、プルアップで読む）。A153・N947で修正前5 FAIL→修正後ALL OK、
  A153の`release_check/01`もALL OK。2つのテストは`release_check/08`にまとめ（`01`はA153のフラッシュを99%使っていて入らない）、3ボードともALL OK
- **N947の`release_check/01`は、SJ14・SJ15が正しい別のN947でALL OK**（2026-10-05、112項目）。1枚目（2026-10-04）でFAILしたのは基板の設定のためで、そのN947は**SJ14・SJ15が1-2-3とも橋渡しされたボード**だった。
  D18/D19が`Wire`（`P4_0`/`P4_1`）とI3C1（`P1_16`/`P1_17`＝`MB_RX`/`MB_TX`、P3T1755）の両方につながっている。
  そのため`Wire`から`0x48`が見え、`Wire1`の直後の`Wire`のターゲットの3項目が調停負け（`137`）でFAILした（0.7.1相当のバイナリでも同じ）。
  コアはSJ14・SJ15がA側（1-2）であることを前提にしている。2枚目では`Wire`のターゲットの3項目も通った
- **`release_check/22`・`24`と、IDE（macOS）での書き込み・Debugボタンも通った**（2026-10-04、ユーザーが実施して問題なし）。
  `22`はA156のD18/D19に外付けのLM75系モジュール（オンボードのP3T1755と同じバス）、`24`はA156とN947の2枚接続。
  IDEは3枚つないだまま、A156への書き込み、ポートを切り替えてA153への書き込み、A156でDebugボタン（`Device`列が空のプローブが選ばれる）
- **A156で`attachInterrupt()`の修正後に配線の要らない`01`・`04`・`06`・`07`を流し直した**（2026-10-05、R75・R76を外したあとの基板）。
  `01`はALL OK（112項目）、`04`はCONFLICT・MISMATCHなし、`06`は2回ともALL OK（2回目で前回のデータが書き込みのあとも残った）、
  `07`はALL OK（1000回中792回が書き込み中に切られ、読めないフラッシュでの起動は0回）
- **`release_check/23`はA156では`SDBitmapViewer`で行い、問題なく表示された**（2026-10-05、ユーザーが確認）。
  `SDBitmapViewerDemo`はライブラリ側がA153・N947だけを対象にしていて、A156では`#error`で止まる。
  カードの`/PLAYLIST.JSN`はDemo用の書式で、`SDBitmapViewer`はキー名をファイル名として読むので、外してからルートのBMPを表示させる
- **A156の`release_check/02`は目視で問題なし**（2026-10-05、ユーザーが確認。ロジアナをMCPから操作するのはプローブの付け替えが手間なのでやめた）。
  全ピンの巡回、`PWM0`〜`PWM5`のduty、`PWM0`を変えても`PWM1`が50%のまま、`analogWriteFrequency()`の4つの周波数、`D13`の`tone()`、`D2`のトグル。
  シリアルに出る速さは`digitalWrite()`が1.274MHz、SDKのAPIが43.619MHz（34.23倍）
- **A156の`release_check`は修正後の流し直しまで済んだ**（2026-10-05、R59・R60付け替え、R75・R76を外した開発用の基板）。
  ジャンパと外部の要るものも流し直した: `11`・`12`・`13`がALL OK、`21`は約62秒・307周でWARNINGなし（`Serial1`・`Serial2`の欠落なし）、
  `14`がALL PASS（400kHzの上限は約22.4ms）、`15`がALL OK、`22`は外付けのモジュールを44回読んで全部成功（23.25℃）、
  `24`はSJ14・SJ15が正しいN947との2枚接続で両方ALL OK
- **N947の`release_check`も修正後の流し直しまで済んだ**（2026-10-05、SJ14・SJ15が正しい基板）。
  `01`〜`08`・`11`〜`14`・`21`〜`24`（`15`はA156だけ）がすべて通った。`01`・`06`（2回）・`08`・`11`〜`13`はALL OK、`04`はCONFLICT・MISMATCHなし、`03`はSW2で3回＋LOWレベルで約553万回、
  `02`・`05`は目視、`07`は1000回中802回が書き込み中に切られ、読めないフラッシュでの起動288回・失敗0、
  `21`は約61秒・303周でWARNINGなし（`MB_TX`-`MB_RX`は外して）、`14`はALL PASS（400kHzの上限は約88ms）、`22`は42回とも成功、
  `23`は`SDBitmapViewerDemo`で問題なし（1枚0.58〜0.86秒）、`24`はA153との2枚接続で両方ALL OK（A153の分も兼ねる）
- **A153の`release_check`も修正後の流し直しまで済んだ**（2026-10-05、プローブ`AM1N3ZFSNDWRL3`の基板。それまで使っていた`VZPF1KW3WACLY3`とは別の1枚）。
  `01`〜`04`・`06`〜`08`・`11`〜`14`・`21`〜`24`（`05`はN947だけ、`15`はA156だけ）がすべて通った。`01`（110項目）・`06`（2回）・`08`・`11`〜`13`はALL OK、
  `04`はCONFLICT・MISMATCHなし、`03`はSW2で3回＋LOWレベルで約211万回、`02`は目視（`digitalWrite()`のトグルは1.274MHz）、
  `07`は1000回中797回が書き込み中に切られ、読めないフラッシュでの起動0回・失敗0、`21`は約62秒・308周でWARNINGなし（`Serial1`の欠落なし）、
  `14`はALL PASS（400kHzの上限は約22.4ms）、`22`は44回とも成功、`23`は`SDBitmapViewerDemo`で問題なし（1枚約0.75秒）、`24`はN947の分と兼ねてALL OK。
  **これで3ボードとも、0.8.0のコードで`release_check`の全項目が通った**
- **`mcxPinState`の照合と上流への反映が済んだ**（2026-10-05）。`arduino_io.h`の0.7.1からの変更は`attachInterrupt()`のコメントとA156の`NUM_ANALOG_INPUTS`だけで、
  どちらも`mcxPinState`は使っていない。A156の`KNOWN_INSTANCES`（c0e3790で入れた）は3ボードの`04`の結果と一致した。
  `MCXPINSTATE_VERIFIED_AGAINST`は0.8.0の開発を始めたとき（23a8d25）に上がっていて、そのままでよい。
  READMEの2ボード前提の書き方を直し、上流（`teddokano/mcxPinState`）にも同じ3ファイルを入れてpushした（8e66c37）。同梱側と上流は同じ内容
- **READMEの対応表でA156を✅にした**（2026-10-03、ユーザー判断。配線の要る実機確認はリリース前に済ませる前提）。
  表の下にR59/R60・R75/R76の改造が前提である旨の注記、ピン配置の文書へのリンク（README・`PIN_MAPPING_A153/N947.md`）も足した

### リリース準備
`CLAUDE.md`のリリース準備チェックリストの1〜6（7の実機確認は上の節で済んでいる）。

**1. CHANGELOG**: `[Unreleased]`を`[0.8.0] - 2026-10-05`に確定。`### Highlights`を4行（A156の追加、A156の`Serial2`・I2C 2本・アナログ6本、`attachInterrupt()`の修正、`analogRead()`のあとのデジタル読みの修正）。
Addedに、A156のフラッシュとRAM・`ARDUINO_FRDM_MCXA156`、同梱`mcxPinState`・`mcxRCServo`のA156、文書の追加、`release_check/23`のA156を足した。

**2. ドキュメントの監査**: Explore agentで全`.md`を監査。A156のピンの値は`io.h`と全文書で一致し、リンク切れ・古い表現は無かった。「2ボード」前提で書かれていた所を直した:
`docs/porting_a_new_board.md`（冒頭、クロックの表にA156の列、`Serial2`、`SENSOR_WIRE`、参照先）、`docs/advanced_r01lib_i3c.md`（`Wire1`＝I3CはA153・N947だけ、A156のI3Cは`D18`/`D19`で`Wire`と共有）、
`TUTORIAL.md`・`TUTORIAL.ja.md`の§2.9（A156ではセンサーが`Wire`）、`docs/advanced_sdk_tuning.md`（トグル速度にA156の列）、`API_COMPATIBILITY.md`・`docs/mcxpinstate_guide.md`の`Serial2`、`release_check/README.md`の`05`、CLAUDE.mdの動作確認表。
同梱`mcxRCServo`のREADME（英・日）にA156のピンを足し、上流にもpush（`81b3cd7`）。A156では実物のサーボを回していないので、「全サンプルで確認」にはA156を含めず、`release_check/13`でパルス幅を測った旨だけを書いた

**3. Doxygen**: 再生成（警告0、287ファイル）

**4. ライセンス**: 変更不要。0.8.0で増えたのはA156のSDKファイルとSVDで、既存のNXP SDKの記載に含まれる。ALT値をZephyrのpinctrlで確かめるのは以前からのやり方

**5. 機械チェック**: `TODO`/`FIXME`は0件、オープンなIssueも0件。リリースzipの見積もりは約9.8MB（0.7.1は9.1MB）。`--release`のhygieneは`package-index-entry`だけが残った（ステージング後に`main`へ足すので想定どおり）

**6. 全サンプルのコンパイル**: 3ボードのfull tierを逐次で流し、全部通った（A153 88本・N947 95本・A156 89本、警告0）

### v0.8.0リリース完了
- `0.8.0-dev`を`main`へfast-forwardでマージ（`8d0ca62`→`b763704`、29コミット）
- リリースzip: `git archive --format=zip --prefix=mcx/ b763704:hardware/nxp/mcx`。SHA-256 `8efdce6b3e525f13138738f061d184d2d916776c2f9818fb821bae363ba742f7`、9804859 bytes。
  公開前に、実行ビット・`upload.bat`のCRLF・`version=0.8.0`を確認し、開発用symlinkを退避してzipを`0.8.0`として展開して、3ボードのコンパイル（警告0）・`debug --info`、
  3枚つないだままA153→N947→A156の書き込みを3周（9回とも成功、すべてLinkServer 26.6.137、`--probe`も正しい番号）、`release_check/01`が3ボードともALL OKを確認
- `gh release create 0.8.0`（Latest）。ノートはCHANGELOGの0.8.0の節で、`PIN_MAPPING_A156.md`への相対リンクだけタグ`0.8.0`の絶対URLにした。公開前にノートのファイルの中身（55行）を確かめ、ダウンロードし直したchecksumが一致
- `staging-0.8.0`（`main`から、0.8.0エントリを追加。ボードの一覧にFRDM-MCXA156を足した）でmacOS・Windows・Linuxを確認: Boards Managerからのインストール、ビルド、書き込み、
  **A153・N947・A156の3枚をつないだまま、3つのボードを同時にデバッガで動かせた**（3つのOSとも）。macOSは`packages/nxp`とダウンロード済みのツールチェーンを退避し、ツールチェーンのダウンロードから確かめた
- `main`を`staging-0.8.0`の`12f9307`までfast-forward、`update_package_index.yml`を`main`に対して手動実行して成功。計算値がエントリと一致したので書き換えなし。`--release`付きhygieneは`main`で全項目pass
- その後、3つのOSで本番の`main`のURLから入れ直し、3枚つないだまま全ボードでデバッガが動くことをユーザーが確認
- タグ`0.8.0`のpushで動いた`update_package_index.yml`と、エントリ追加前の`main`・タグの回帰チェック（`package-index-entry`だけ、3ボードのコンパイルは成功）が失敗したのは想定どおり
- `staging-0.8.0`・`0.8.0-dev`ブランチはリモート・ローカルとも削除。開発環境（`packages/nxp`）を戻し、symlinkを`0.9.0-dev`に付け替えた。
  本番URLから入れた0.8.0は`~/Library/Arduino15/nxp-0.8.0-release-installed`に退避
- ローカルリポジトリに0.7.1のリリース作業のcherry-pickの途中状態（`.git/sequencer`、9月28日）が残っていて、ブランチを切り替えられなかった。残っていた2コミットはすでに`main`に入っていたので`git cherry-pick --quit`で記録だけを消した。cherry-pickのあとは`git status`で終わったことを確かめる

これでv0.8.0のリリース作業が全て完了。

---


## v0.9.0（`0.9.0-dev` ブランチ、開発開始 2026-10-05）
`platform.txt`のversion系3行・`Doxyfile`のPROJECT_NUMBER・同梱`mcxPinState`の`MCXPINSTATE_VERIFIED_AGAINST`を0.9.0へ。
`arduino_io.h`は0.8.0での照合（`afefbff`）以降変わっておらず、hygieneチェックも53個の一致を保っている——0.8.0の照合がそのまま有効なので、定数だけ動かした。
上流mcxPinStateリポジトリにも同じバンプを入れる。
ローカルIDE連携のsymlinkは、0.8.0のリリース作業の最後に`0.9.0-dev`へ付け替え済み。

**0.8.0完了時点で保留にした候補**（`CLAUDE.md`の「残りのPendingタスク」参照）:
- ボード追加はN236（合意済みの順番でA156の次）
- 上流`r01lib`への反映（他ボード対応が揃うまで保留）
- ネットワーク基底クラス（`Client`/`Server`/`UDP`/`IPAddress`）
- A156のD3/D5/D6/D9での`analogWrite`（FlexPWM1）
- Serial RX バッファの拡張

上流mcxPinStateのバンプは`0bef888`。

### A156で`release_check`の外のテストを確認（2026-10-05）
0.8.0では`release_check`に入っていない単体のテストをA156で流していなかったので、3本を確認した。
- `test_fault_report`: `FAULT_KIND`を1〜8に変えたコピーで1つずつ書き込み、8種類とも期待どおりの`error: HardFault: ...`が出た
  （6は`setup()`より前なので`crash kind`・`about to crash`が無いのも期待どおり、4は`stack overflow`でPCなし）。
  PCを`addr2line`にかけると、1・2・7・8は`setup()`の該当行、5は`SVC_Handler`、6は`CrashEarly`のコンストラクタを指した。
  A156はFPUがありハードフロートなので、例外のスタックフレームが拡張形式になりうるが、PCの取り出しは正しかった
- `test_print_float_rounding`: ALL PASS（44項目）
- `test_avr_compat_helpers`: ALL PASS（45項目）

### CLAUDE.mdの手順書の古い記述を修正
ステージングの節の「`platforms[0]`を書き換える」（v0.3.1当時の手順）を「末尾に追加する」へ、
リリース準備チェックリスト7の「A153とN947の2枚同時接続」を「全ボード（0.8.0では3枚）」へ。

### 外部の状況の確認（2026-10-05）
- **LinkServer**: NXPのダウンロードページの最新は26.9.130（2026-09-21）のままで、A153のフラッシュの不具合（Pendingタスク9）を直した版はまだ出ていない。
  `upload.sh`・`upload.bat`・`gdb-bridge`の3か所の回避はそのまま
- **CIのランナー**: `ubuntu-latest`は10月19日〜11月19日に24.04から26.04へ段階的に移る（GitHubの告知）。
  26.04が正式版になったので、`0.9.0-dev`で`regression_check.yml`を`runner=ubuntu-26.04`で手動実行し（run `37273085477`）、
  3ボードともfull tierの96本が通り、hygieneも通った。所要時間はA153 4分45秒・A156 5分00秒・N947 10分37秒で、
  24.04での直前の`main`の実行（5分22秒・4分48秒・8分55秒）と同程度。移行後は最初のpushのCIだけ見ればよく、
  壊れたら`runs-on`を`ubuntu-24.04`に固定して逃げられる

### 0.8.0より前からの小さな片付け（2026-10-05）
- `mcxPinState`のREADMEが「three real bugs」と書いて4つ挙げていたのを「four」に（上流で直して同梱へコピー）
- A153・N947のvariantのREADMEのディレクトリ図に`svd/`が無かったので足した（A156のREADMEと同じ書き方）
- `~/Library/Arduino15/nxp-0.8.0-dev-backup`（ダウンロードのキャッシュと同じxPackのtarballだけ、SHA-256一致）をゴミ箱へ移した

### 0.9.0の範囲とN236の前提を決定（2026-10-05）
**範囲はFRDM-MCXN236の対応と、FRDM-MCXA156のD3/D5/D6/D9での`analogWrite`の2つ**。
ネットワーク基底クラスはボードの移植と無関係で実機の通信確認が別に要るので入れない。Serial RXバッファ（64バイト、Unoと同じ）は具体的な必要が出るまで保留。
A156のD-ピンのPWMは、N236でD3/D5/D6/D9がJ3のPWMと同じピンになり「PWMは`PWM0`〜`PWM5`だけ」という前提をどのみち書き換えるので、同じ版に入れる。

N236の準備として確かめたこと:
- SDK（`ref/SDK_2_16_000_FRDM-MCXN236.zip`、2.16.000）の共有ドライバ32ファイルが`cores/arduino/sdk/`とバイト単位で一致
- オンボードMCU-LINKは`LinkServer probes`の`Device`列に`MCXN236`を返す（A156の空の`Device`列と区別できる）
- 回路図（Rev C、ユーザーの基板もRev C）をページを画像として読み、I²C・UART・SPI・PWM・アナログピンのつながりを洗い出した。結果と決定は`CLAUDE.md`の「FRDM-MCXN236の前提と決定事項（0.9.0、作業中）」節。
  要点は、D0/D1（FC2のLPUART）と加速度センサー・MikroBusのI2C（FC2のLPI2C）が同じLP_FLEXCOMM2を使うこと、
  A1・A3がCANトランシーバ・青色LEDとつながっていること（A0・A4・A5だけを使い、A1〜A3の`analogRead()`は`-1`）、
  `Serial2`と独立した`SPI1`は作れないこと

**2026-10-06にアナログ入力の方針を変更**（ユーザー判断）: A1・A2でも`analogRead()`を使えるようにし、`-1`を返すのはA3だけにする（`NUM_ANALOG_INPUTS`は5）。
あわせて回路図のトランシーバ周りとVBUSスイッチ周りを読み直し、A2と`USB1_OTG_PWR`の間のR92、A3と`USB1_OTG_OC`の間のR88がどちらも未実装であることを確かめた
（10-05の記録で「A2はUSB1_OTG_PWRにもつながる」としていたのは、R92が未実装なので工場出荷時にはつながっていない）。
A1はR25でトランシーバの`RXD`に駆動され（常に電源が入り、ノーマルモード）、A2はR67で`TXD`の内部プルアップがかかるので、
**R25・R67を外すことを前提にした**（A156のR75・R76と同じ扱い。10-05の「外さない」を改めた）

### N236のポートと実機確認（2026-10-06〜10-09、`cd6ede6`・`1b71494`）
variant（SDKのボード用テンプレートを無改変）、`boards.txt`、gdb-bridgeの`n236.cfg`、コアのN236分岐、`EEPROM`、mcxPinStateの表、サンプルの分岐、CIの対象、`PIN_MAPPING_N236.md`・variantのREADMEを書いた。
- 配線なし: `release_check/01`・`04`・`06`（2回）・`07`・`08`、`test_Wire_target_self`（`Wire`と`Wire1`）。確認用のスケッチで`analogRead(A3)`が`-1`、A0・A1・A2・A4・A5の内部プル、`PWM0`〜`PWM5`・`analogWriteFrequency`・`tone`（D2）をPDIRで
- `01`の`isize 0`の項目が最初FAILした: FXLS8974CFは送ったぶんだけレジスタのポインタを進める（P3T1755は進めない）ので、N236だけ直前にポインタを書き直す
- `11`と、`Serial1`・`Wire1`の同時使用（FC2の共有。交互、初期化と`end()`の順番、`begin(baud, config)`のやり直し、400kHz、長い送信中の転送、ターゲット化）
- `12`・`13`・`14`。`13`はD7-D8を挿せなかったので、N236では`PWM0`＝D6のパルスをD6-D7のジャンパ経由でD7で測る形にした
- 既知の電圧での`analogRead`（12ビットでGNDが0〜1、3V3が4083〜4095、ほかのピンは追従しない）、`03`、IDE（macOS）のDebug
- `24`はN947と。最初N236をN947と同じ側に置いたら2枚とも相手を待って進まなかったので、A153と同じ側（`0x42`・先攻）に移した
- LinkServer 26.9.130はN236のフラッシュを`MCXNxxx (1024KB)`と判定し、106KBの`01`を書けた
- `21`はN947のオンボードのP3T1755を、N236の`MB_SDA`-N947の`MB_RX`、`MB_SCL`-`MB_TX`、GND-GNDでセンサーにして確認
- 書き込みが通らなかったときはIDEのデバッグのセッションがプローブを握っていた（止めて解消）

### 組になるPWMの周期の修正と、A156のD-ピンのPWM（2026-10-06〜10-08、`db121b0`）
N236で、`analogWriteFrequency(PWM3, 2500)`のあと相手の`PWM2`に`analogWrite()`すると共有の周期が1kHzに戻り、`PWM2`のデューティ比が崩れる（0.75のはずが0.46）、
周期を短くすると相手のコンペア値が周期を超えてHigh固定になる、と分かった（`PwmOut`が周期をオブジェクトごとに持っていた）。A156のD-ピンのPWMと一緒に直す、とユーザーが決定。
`PwmOut`をチップごとの表と1つの本体にまとめ、周期と両チャネルのパルス幅を組ごとに持たせた。`pinMode()`のあとの`analogWrite()`がPWMに戻らない点も直した。
`test_analogWrite_pairs_and_pinMode`（配線なし）はA156で28項目、A153・N947で21項目、N236で23項目ALL OK。前のコアでは9件FAILし、D9で`panic`した。
`release_check/13`のサーボのパルスも4ボードで確認（499・1448〜1449・2398〜2399µs）。

### `release_check/01`を分けて`09`を作った（2026-10-08、`8efbe44`）
`PwmOut`の書き直しでA153の`01`が残り40バイトになった。周辺機能を使わない確認を`09_no_wiring_software_checks`へ移し、A153の`01`は76%に。
4ボードで`01`と`09`がALL OKで、分ける前の`01`と判定の過不足は無い。

### A4/A5のI²Cの検討（2026-10-08、`7a28026`）
`memo/notes_toward_1.0.0.md`の§5に、ボードごとの事実、`TwoWire`のコンストラクタがスケッチのピン名を受け付けない不具合、`setPins()`の設計、他のコアのAPIをまとめた。
1.0前の、0.9.0とは別の版で入れる（ユーザー判断）

### リリース準備（2026-10-09）
チェックリストの1〜7。
**1. CHANGELOG**: `[0.9.0] - 2026-10-09`。Highlightsは4行（N236の追加、A156のD-ピンのPWM、組の周期の修正、`pinMode()`のあとの`analogWrite()`の修正）。
**2. 文書の監査**: Explore agentで監査し、`release_check/README`の`08`の行（N236はA0/A4）、`porting_a_new_board.md`のN236の行とクロックの表（N236の列）、
`API_COMPATIBILITY.md`の`Wire.begin`のプルアップの行、N236のvariantのREADMEの「実機確認はまだ」を直した。README・TUTORIAL・API_COMPATIBILITY・I3CとSDKのガイドにN236を足した。
mcxRCServoのREADMEの「どのボードでも`PWM0`〜`PWM5`」は、上流で直してpush（`48e6902`）。
`test_analogWrite_pairs_and_pinMode`はどの`release_check`にも入っていなかったので、`08`に入れた（PWMの部分を先に流す。A156・N236ではD5もPWMのピンで、`08`の後半がD5に割り込みをかけるため）。
**3. Doxygen**: 再生成。ただしDoxygenのコミットのあとで`arduino_io.h`のコメントを変えたコミットを作ったので、`--release`のhygieneで古いと出て、もう一度生成し直した。
**4. ライセンス**: 変更不要（N236のvariantは無改変のSDK）。
**5. 機械チェック**: Issue・TODO・古い表現なし。
**6. 全サンプルのコンパイル**: 4ボードのfull tierを逐次で（A153 90本・N947 97本・A156 91本・N236 90本）、すべて通過。
**7. 実機**: 4ボードで`release_check`の表の全番号。N236の`02`の出力から、`advanced_sdk_tuning.md`のトグル速度の表にN236の列を足した（2.046MHz／68.166MHz、N947と同じ）。
`23`は、Waveshare_TFT_Touch 1.3.1で`SDBitmapViewer`の互換性が改善されたので、全ボードで`SDBitmapViewer`を使うことにした（ユーザー判断）。

7の途中で見つかったこと:
- **`21`が読み出しの失敗を見逃していた**: N236で読むN947のP3T1755が`0x48`に応答せず、`temp=0.00`が312周続いてもWARNINGは0件だった（0℃は範囲内）。
  `I2C_device`ライブラリの`read_r16()`は`rx()`の失敗を見ず、初期化していないバッファから値を作るので、失敗の値は0とは限らない（センサーなしのN236では`80.03`）。
  毎周の読み出しの前に`0x48`へ温度レジスタのポインタを書き、NAKなら「sensor not answering」を出すようにした（`test_combined_peripherals`も）。
  A153・N947（I3CのI2Cモード）・A156では警告0件、センサーなしのN236では71周すべてで警告。N947のセンサーは、N947のリセットでは戻らずUSBの抜き差しで戻った
- **4枚つないだままの書き込みで、プローブの一覧からA156が1回だけ抜けた**: A153に`07`を書き込んだ直後、`upload.sh`の`LinkServer probes`にA156が載らず、`--probe`なしになって失敗した（直後のLinkServerの一覧には載っていた）。
  `upload.sh`・`upload.bat`が、無ければ1秒後にもう1回だけ引き直すようにした（ユーザー判断で0.9.0に入れ、各OSはステージングで確認）。`upload.bat`の待ちは`ping -n 2 127.0.0.1`（`timeout`はコンソールが無いと即座に失敗する）
- **ジャンパの付け忘れによるFAIL**: N947の`11`（`MB_TX`-`MB_RX`）、A156の`14`（`MB_SCL`-`MB_PWM`・`MB_SDA`-`MB_INT`）。どちらも同じ形の項目がまとめて落ち、つなぎ直して通った
- **シリアルの取り込み**: 自動判定の確認は、取り込みを先に始めてから書き込めばRESETなしで書き込み直後から読める（書き込みはプローブ経由でシリアルを使わない）。
  ログに文字化けのバイトが混ざると`grep`がバイナリ扱いにするので`grep -a`で読む。取り込みを裏で起こすスクリプトは、標準入出力を切り離し、子の処理まで止めること
  （止め損ねた`sleep`がパイプを開いたままにして待ち続け、止めたつもりのループが後で動いてA156に`11`を1回書き込んだ。判定には影響なし）
- 「7は済んだ」と1度報告したあと、A153・A156・N947の`02`とN947の`05`が残っていたと分かった。済んだと言う前に、表の番号を全部挙げて照らし合わせる

### v0.9.0リリース完了
- `0.9.0-dev`を`main`へfast-forwardでマージ（`5c70a7a`→`9e7968d`）
- リリースzip: `git archive --format=zip --prefix=mcx/ 9e7968d:hardware/nxp/mcx`。SHA-256 `7723034d54bc8f98ed725a57d91d4d167c07f04f276563fac7bf0042168a9e0f`、10861916 bytes（368項目、0.8.0から増えたのはN236のvariantと`n236.cfg`だけ）。
  公開前に、`version=0.9.0`・4ボード・`upload.bat`のCRLF・実行ビットを確認し、開発用symlinkを退避してzipを`0.9.0`として展開、4ボードのコンパイル（警告0）・`debug --info`（N236のSVD・`n236.cfg`も展開先を指す）・4枚つないだままのポート指定の書き込みを確認
- タグ`0.9.0`（`9e7968d`、軽量タグ）と`gh release create 0.9.0`（Latest）。ノートはCHANGELOGの0.9.0の節で、相対リンクはタグの絶対URLにした。ダウンロードし直したchecksumが一致
- `staging-0.9.0`（`main`から、0.9.0エントリを本物のchecksum・sizeで末尾に追加。ボードの一覧にFRDM-MCXN236）でmacOS・Windows・Linuxをユーザーが確認して問題なし
- `main`を`staging-0.9.0`の`dd91e54`までfast-forward、`update_package_index.yml`を`main`に対して手動実行して成功（値が一致したので書き換えなし）。`--release`付きhygieneは`main`で全項目pass
- エントリをタグより前に入れない（`main`には検証済みのものだけを載せる）ので、タグのコミットを`main`にpushした回とタグの回帰チェックは`package-index-entry`で失敗する。0.8.0と同じで想定どおり（コンパイルは4ボードとも成功）
- その後、本番の`main`のURL（`.../main/package_nxp_mcx_index.json`）から、Windows・Linux・macOSで入れ直して動作をユーザーが再確認した。
  macOSで本番URLから入れた0.9.0は`~/Library/Arduino15/nxp-0.9.0-release-installed`に退避
- ステージングから入れたmacOSの0.9.0は`~/Library/Arduino15/nxp-0.9.0-staging-installed`に退避し、開発環境（`packages/nxp`）を戻した

これでv0.9.0のリリース作業が全て完了。

---

## v0.9.1（`0.9.1-dev` ブランチ、2026-10-09に`main`から切った）
パッチリリース。`platform.txt`のversion系3行・`Doxyfile`のPROJECT_NUMBER・同梱`mcxPinState`の`MCXPINSTATE_VERIFIED_AGAINST`を0.9.1へ（`27006b4`）。
`arduino_io.h`は0.9.0から変わっていないので、定数だけ動かした。上流mcxPinStateのバンプは`4fcc12d`。ローカルIDE連携のsymlinkは`0.9.1-dev`。

### `analogRead(0)`〜`analogRead(5)`を`A0`〜`A5`に（2026-10-10、`27006b4`）
ユーザーの`ref/ttbasic`の`randomSeed(analogRead(0))`が`panic("AnalogIn: unsupported analog pin")`で止まって発覚した。
`0`が`D0`として扱われ、`D0`にはADCが無いため。ユーザー判断でコアを直し、0.9.1で出す。
`ARDUINO_PIN_RENUMBERING`のとき、`analogRead()`の入口で`0`〜`5`を`A0 + n`にする（AVRと同じ）。
`D0`〜`D5`はどのボードでも`A0`〜`A5`と別のピンでADCも無いので、前に動いていた呼び出しが別のピンを読むことはない。
`test_analogRead_channel_numbers`（配線なし）を足し、同じ確認を`release_check/08`に入れた（アナログのピンを3本目まで使う）。4ボードで確認。
同じコミットで、同梱のmcxRCServoのREADMEを上流の`8dcf339`（A156のD3/D5/D6/D9で`SG90_basic`が動いた記録）と同期した。

N947は`A0`/`A1`にADCが無いので、`analogRead(0)`は`analogRead(A0)`と同じく今も止まる。
初めCHANGELOGのHighlightsに「`analogRead(0)`で止まらなくなった」と全ボード向けに書いていて、リリース準備の文書監査で見つかった。
「A153・A156・N236で」と限定し、N947では`analogRead(2)`を使うと書いた（`dafa4c3`）。テストと`08`がN947でチャネル2を使っているのはこのため。

### ADCの無いピンへの`analogRead()`をビルド時に検出する案は入れない（2026-10-11、`0449dea`）
A153で`analogRead(A5)`がビルドでき、実行して`panic()`で初めて気づく、という相談（最初は`analogWrite(A5)`と書かれていたが、`analogRead()`の間違いだった）。
`analogWrite()`はPWMの無いピンでAVRと同じく`digitalWrite()`になるのが正しい動きで、A153の`A5`でpanicしないことを実機で確かめた。
`__builtin_constant_p`と`__attribute__((error))`を`always_inline`の包みに入れれば、定数のピンならビルドエラーにできることを試作で確かめた（全ボード常に`-O2`なので確実に効く）。
副作用（実行されない分岐でもビルドが止まりAVRで通るコードが通らなくなる、ループ展開や関数の展開で定数になった呼び出しも引っかかり最適化の判断に左右される）を説明し、ユーザーが入れないと判断した。理由は`CLAUDE.md`の「開発中」に残した。

### 関数内の`static`オブジェクトのリンクエラーを直した（2026-10-11、`c839f4b`）
`r01lib_I3C_demo`を作る途中で、関数内の`static Ticker`が`undefined reference to '__cxa_guard_acquire'`でリンクできなかった（デモは大域変数にして回避）。
実行時に初期化する関数内の`static`（コンストラクタのあるオブジェクト、関数の戻り値で初期化する値）は、スレッドセーフな初期化のために`__cxa_guard_acquire`/`release`を呼ぶ。
コアは`-nostdlib`でlibstdc++をリンクしないので、それが無い。ユーザー判断で0.9.1で直した。
`platform.txt`の`compiler.cpp.flags`に`-fno-threadsafe-statics`を足した（AVRのコアと同じ。スレッドが無いので守る相手がいない。AVRと同じく、作っている途中に割り込みが同じ関数に入ると二重に作られる）。
`test_function_local_static`（配線なし、5項目）を足し、同じ確認を`release_check/09`に入れた。
- 古いフラグではテストがリンクで失敗し、新しいフラグでは4ボードとも警告なしでビルドできる
- A153でテストが5項目、`09`が69項目ALL OK
- このとき12本のバイナリが前と一致することを確かめ、リリース前の全件のバイナリ比較で、前からビルドできたスケッチは1本も変わらないことを確かめた（下の「リリース準備」）

### `r01lib_I3C_demo`（2026-10-11、`d07b935`）
ユーザーの`ref/P3T1755_FRDM_MCX_demo_DAA`（NXPのr01libのデモ）を、`examples/Arduino_incompatible_API/r01lib_I3C_demo`に変換した。
DAA、CCC（`GETPID`/`GETBCR`/`GETDCR`、`DIRECT_ENEC`）、IBI、同じバスのI2Cモードでの`0x4F`のLM75Bの読み出し。
最初はr01libの`I3C`クラスを直接使う形で作ったが、作業の途中でユーザーがフォルダーにArduinoライブラリ版の`P3T1755.h`などを置き、P3T1755クラスを使う形にするよう依頼があった。
置かれたファイルではビルドできなかった（`I2C_device.h`が無い）ので、上流r01libの`r01device`から`I2C_device.h/.cpp`・`TempSensor.h/.cpp`を無改変で写し、`P3T1755.h`は`#include "TempSensor.h"`だけにする形を提案し、ユーザーが了承した。
ユーザーが置いたファイルは`~/.Trash/r01lib_I3C_demo-userfiles-1791657659/`へ移した。
元のデモからの変更（スケッチのヘッダーに列挙）:
- `setup()`/`loop()`と`Serial`
- LEDとD2は`pinMode()`/`digitalWrite()`で（`<Arduino.h>`のもとでは`RED`などがArduinoのピン番号で、r01libの`DigitalOut`は受け付けない）
- 各ターゲットはDAAが返した動的アドレスで
- LEDは最初のターゲットの温度に従う（元は更新されない温度を渡していて、LEDは青のまま）

A153・A156・N947でDAA（1台、`0x1A`、DCR `0x63`）・IBI・LEDをユーザーが確認した（N236はオンボードにI3Cセンサーが無い）。`docs/advanced_r01lib_i3c.md`のDAA・IBIの節からリンクした。
`LICENSE`には、NXPのデモの変換であること（ボードごとの版はNXPのApplication Code Hubの`dm-i3c-temperature-sensor`で公開）と、r01libのドライバの写しであることを書いた（`9c75ae6`）。

### `TwoWire`のコンストラクタの説明（2026-10-11、`c6d852c`）
0.9.0の検討で「スケッチのピン名を受け付けない不具合」としていたものを、「不具合ではなく説明の不足」と整理した（ユーザーとの検討）。
コンストラクタはコアが`Wire`・`Wire1`・`Wire2`を作るためのもので、引数はr01libの生のピン値（`arduino_i2c.cpp`はピンの付け替えを含めない）。
`arduino_i2c.h`の説明にそう書き、スケッチでは`Wire`・`Wire1`・`Wire2`を使うよう案内した。`memo/notes_toward_1.0.0.md`の§5-2と表、`CLAUDE.md`のPendingタスク10も同じ言い方にした。
スケッチ向けの入口は、A4/A5のI²Cで入れる予定の`setPins()`。

### その他
- `5.build`（arduino-cliのエラーメッセージを誤って保存したファイル）を消した（`51bf8cc`）
- N947で`test_Analog_read_write`がビルドできなくなったという報告は、IDEを立ち上げ直したらビルドできた（ボードの選択は正しかった）。コアの問題ではなかった
  【2026-10-11追記】リリースのあと、ユーザーが同じ形のエラーのログを貼った（「'A2' was not declared」、`PWM0`が`PWM_Type *`）。
  1行目が`FQBN: arduino:zephyr_contrib:frdm_mcxn947`で、入れてあるZephyr Community Boardsのボードでビルドしていた。
  MCU-LinkはどのボードもUSBのIDが同じ（`0x1FC9`/`0x0143`）で、ポートから分かるのはIDとシリアル番号だけなので、どのMCU-Linkのポートにも
  `arduino:zephyr_contrib`の2ボードと`nxp:mcx`の4ボードが当てはまり、`arduino-cli board list`ではFQBNの順で`arduino:zephyr_contrib:frdm_mcxn947`が先頭に来る。
  IDEの上部の選択欄からポートを選ぶとそのボードに切り替わる、と見ている（IDEでは確かめていない）。この件も同じ原因だった可能性が高い。
  コアの側では区別できないので、`TUTORIAL.md`/`TUTORIAL.ja.md`のトラブルシューティングに見分け方と避け方を書いた

### パッチリリースの実機確認の範囲（2026-10-11、`3e75dec`）
パッチリリースで`release_check`を実機でどこまで流すかをユーザーと検討し、**前のリリースとのバイナリ比較で決める**ことにした（ユーザー判断。手順は`CLAUDE.md`のリリース準備チェックリスト7）。
バイナリがバイト単位で同じ`release_check`は流さず、違うものは全ボードで流す。ステージングでの3OSの確認は省かない。

比較のやり方で詰まった点:
- 0.9.0のコアを`git archive`で取り出し、スクラッチパッドの`ARDUINO_DIRECTORIES_DATA`の`packages/nxp/hardware/mcx/<版>`に置く。ディレクトリ名を`0.9.x`にしたら「no patch version found」で読まれず、`9.9.9`にした
- 2つのコアを同じパスに置く（`assert()`の`__FILE__`がパスを埋め込むため）。0.9.0の全件のあと、ディレクトリを入れ替えて今のコアで全件
- サンプルは両方とも今のブランチのもの。`.bin`を比べる

結果（全101本×4ボード、0.9.0のタグのコアと`c6d852c`の内容のコア）:
- 同じ: A153 80本、N947 86本、A156 81本、N236 80本
- 違う: 45件（11+12+11+11）。どれも`analogRead()`を使うスケッチで、`analogRead()`を使うスケッチは全部違った。`nm -S`で大きさが変わった関数は、45件とも`analogRead()`だけ
- `mcxPinState`はバージョンが上がっても、`analogRead()`を使わないもの（`BasicPinDump`など）は同じ（`#warning`の判定だけで、バイナリには出ない）
- 0.9.0でビルドできないのは`test_function_local_static`と`09`で、4ボードとも`__cxa_guard_acquire`/`release`のリンクエラー
- `08`は、開発中に4ボードで流した`27006b4`のコアでビルドし直すと、4ボードとも今のバイナリと同じだった
- 書き込みとデバッグの経路（`tools/`・`boards.txt`・`variants/`）は0.9.0から変わっていない

### リリース準備（2026-10-11）
チェックリストの1〜7。
**1. CHANGELOG**: Highlightsは3行（`analogRead(0)`の修正、関数内の`static`のリンクの修正、`r01lib_I3C_demo`）。日付の確定はリリース時。
**2. 文書の監査**: Explore agentで監査。リンク切れ・古い表現は無し。上の`analogRead(0)`の言い過ぎ（N947）を直し、
`API_COMPATIBILITY.md`に関数内の`static`の行、`TUTORIAL.md`/`TUTORIAL.ja.md`の`analogRead`と`randomSeed`の節に`analogRead(0)`のことを足した（`dafa4c3`）。
**3. Doxygen**: 再生成（`bc706fc`）。中身が変わったのは`analogRead()`と`TwoWire`のコンストラクタの説明だけで、あとは全ページの版の表示。
**4. ライセンス**: NXPのデモの帰属を足した（上の`r01lib_I3C_demo`）。
**5. 機械チェック**: Issue・TODOなし。作業ツリーはきれい。版の表示は0.9.1で揃っている。
**6. 全サンプルのコンパイル**: 4ボードのfull tierを逐次で（A153 93本・N947 100本・A156 94本・N236 93本）、すべて通過、警告0件。
**7. 実機**: バイナリ比較で決めた`01`・`04`・`09`・`21`を4ボードで（`09`のA153は`c839f4b`で済み、`08`は上のとおり済み）。すべて通った。

7の途中で見つかったこと:
- **A156の`01`でセンサーの11項目がFAIL**: 直前にA156で`r01lib_I3C_demo`が動いていた（取り込みの先頭にデモの出力が残っていた）。
  デモがDAAで振った動的アドレスをP3T1755は電源が入っている間保ち、書き込みやMCUのリセットでは消えない。A156の`01`は`Wire`（LPI2C）で`0x48`を読むので届かない。
  USBを抜き挿ししたら37項目ALL OK。デモのヘッダーと`release_check/README.md`に書いた（`406e527`）
- **N236の`21`で毎周「sensor not answering」**: 直前にN947で`21`（オンボードのP3T1755をI3Cの`Wire1`で使う）を動かしていた。N947のUSBを抜き挿ししたら警告0件。
  0.9.0の「N947のリセットでは戻らず抜き挿しで戻った」と同じで、`release_check/README.md`に「N947で`21`を動かした直後は抜き挿ししてからN236の`21`」と足した（`406e527`）
- N947の`21`の`wire2Err=134`、A156の`21`の`wire1Err=134`は、MikroBusのI²Cに何もつないでいないためのNAKで、WARNINGの対象ではない

### v0.9.1リリース完了
- `0.9.1-dev`を`main`へfast-forwardでマージ（`e5c6412`→`b0be2c3`）
- リリースzipを`b0be2c3`から作り、公開前に確認した: 368項目、0.9.0とファイルの一覧が同じ、`version=0.9.1`、4ボード、`upload.bat`のCRLF、実行ビット。
  開発用symlinkを退避してzipを`0.9.1`として展開し、`test_function_local_static`で4ボードのコンパイル（警告0）・`debug --info`（SVDが展開先を指す）・4枚つないだままのポート指定の書き込み（4枚とも5項目OK）。
  書き込みは最初4枚とも「No probes detected」で失敗した。ボードがUSBから外れていて（`/dev/cu.usbmodem*`も`LinkServer probes`も空）、つなぎ直して通った
- タグの前に、Releaseのノートにする`CHANGELOG`で、GCCのメッセージの`` `…' ``を写した`` `__cxa_guard_acquire' ``がバッククォートを1つ開けたままにし、次のコードの書式と組になって表示が崩れると気づいた。
  `CHANGELOG`の2か所と`API_COMPATIBILITY.md`の1か所を直した（`45bdcea`、`main`もfast-forward）。`hardware/nxp/mcx`の木は`b0be2c3`と同じ
- リリースzip: `git archive --format=zip --prefix=mcx/ 45bdcea:hardware/nxp/mcx`。SHA-256 `d4ed3ccbaab6bc5ed1da5d6d89e834d8792105796017cf784db2e177f3c4eb34`、10862617 bytes。
  確認したzipと展開した中身・実行ビットが同じ（ファイルの日時だけが違う）
- タグ`0.9.1`（`45bdcea`、軽量タグ）と`gh release create 0.9.1`（Latest）。ノートはCHANGELOGの0.9.1の節（相対リンクなし）。ダウンロードし直したchecksumが一致
- `staging-0.9.1`（`main`から、0.9.1エントリを本物のchecksum・sizeで末尾に追加、`4465506`）でmacOS・Windows・Linuxをユーザーが確認して問題なし
- `main`を`staging-0.9.1`の`4465506`までfast-forward、`update_package_index.yml`を`main`に対して手動実行して成功（run `38099391665`、値が一致したので書き換えなし）。`--release`付きhygieneは`main`で全項目pass
  （`git archive`で取り出した写しで流すと、`.git`が無いので`platform-paths`と`doxygen-freshness`が失敗する。チェックはcheckoutで流す）
- タグのコミットを`main`にpushした回（`b0be2c3`・`45bdcea`）とタグの回帰チェックは、hygieneの`package-index-entry`だけで失敗し、コンパイルは4ボードとも成功。0.8.0・0.9.0と同じで想定どおり
- ステージングから入れたmacOSの0.9.1は`~/Library/Arduino15/nxp-0.9.1-staging-installed`に退避し、開発環境（`packages/nxp`）を戻した
- その後、本番の`main`のURL（`.../main/package_nxp_mcx_index.json`）から、macOS・Windows・Linuxで入れ直して動作をユーザーが再確認した（すべて問題なし）。
  macOSで本番URLから入れた0.9.1は`~/Library/Arduino15/nxp-0.9.1-release-installed`に退避

これでv0.9.1のリリース作業が全て完了。

---

## v0.10.0（`0.10.0-dev` ブランチ、2026-10-15に`0.9.2-dev`として`main`から切り、2026-10-16に名前を変えた。2026-10-18リリース）
範囲は、ネットワーク基底クラス、`Servo.h`の互換ライブラリ、`<avr/pgmspace.h>`、5つ目のボードFRDM-MCXC444、全ボードの`micros()`の修正。
機能の追加だけなのでパッチではなくマイナーの版にした。決めたことと今も効いている前提は`CLAUDE.md`の「v0.10.0の経緯」と「FRDM-MCXC444の前提と決定事項（0.10.0）」の節にある。
ここには、その経緯と、実機で見つけて直したものの流れを残す。

### 0.9.1のあと、`main`で行った文書と環境の作業（2026-10-11〜10-14）
開発ブランチがまだ無かったので、`main`に直接入れた。
- `TUTORIAL.md`/`TUTORIAL.ja.md`のトラブルシューティングに、ボードの選択欄が別のコア（Zephyr Community Boards）のボードに切り替わってビルドが落ちる件（`ea63f42`。0.9.1の節の【追記】）と、インストールの手順の画面写真（`ce4d712`）を足した
- 開発環境の退避と復帰をダブルクリックで行う`script/dev_env_evacuate.command`・`dev_env_restore.command`（`85062f0`）
- 大量にビルドした作業ディレクトリを、作業が終わったらすぐゴミ箱へ移す教訓（`6cea22b`。0.9.1の準備でスクラッチパッドが140GBになり、ディスクの空きが19GBまで減った）
- 1.0に向けたN947のEthernet・`Servo`・タイマーの割り当ての検討（`f107523`、`memo/notes_toward_1.0.0.md`の§6・§7）と、NXPのドキュメントのMCPサーバーChipDocs（`e978c29`）

### 版の割り振りと範囲（2026-10-15〜10-16、`c16ebbd`・`d3b15a5`）
2026-10-15に`0.9.2-dev`を切り、1.0までの版の割り振りをmemoの§9に書いた。そのときの0.9.2の範囲は、ネットワーク基底クラス、`Servo.h`、A4/A5のI²C（`setPins`）。
2026-10-16に、C444の「ビルドが通るだけ」のスパイク（`c444-spike`ブランチ、未push。結果はmemoの§4-5）で既存のボードを壊さないと分かり、C444を同じ版に入れてリリースチェックを1回にまとめることにした（ユーザーが決定）。
機能の追加だけになるので版を0.10.0に変え、N947のEthernetは0.11.0へ送った。スパイクのスタブは持ち込まず、`0.10.0-dev`の上で作り直した。
**A4/A5の`setPins`は2026-10-18に0.10.0から外した**（ユーザーが決定。入れる版は未定）。上流r01libへの反映も0.10.0ではしない（同日、ユーザーが決定）。

### ネットワーク基底クラス（2026-10-15、`2604c1e`）
`Client`・`Server`・`UDP`・`IPAddress`を`cores/arduino/arduino_api/`に書いた。ArduinoCore-APIのソースはLGPLなのでコピーせず、仮想関数のシグネチャだけを一致させた。
`IPAddress`はArduinoCore-APIと同じくIPv4とIPv6を持つ。AVRと同じく`Arduino.h`からは読み込まない。
`test_network_base_classes`（配線なし）がA153・N947の実機でALL PASS（0.10.0のリリース前には5ボード）。
公式`Ethernet`の作例13本・ArduinoJsonのEthernet系3本・PubSubClientの4本が4ボードでビルドできることを確かめた（PubSubClientは次の`<avr/pgmspace.h>`まで`pgm_read_byte_near()`で止まっていた）。
実際に通信できるかの確認（Pendingタスク8の条件）は、**0.11.0のN947のEthernetで行い、それで満たすとみなす**（2026-10-18、ユーザーが決定）。クラスそのものは0.10.0で出した。

### `<avr/pgmspace.h>`（2026-10-15〜10-16、`2c7decb`・`6d4a31d`）
avr-libcのPROGMEMの残り（`_near`/`_far`、`pgm_read_qword()`、`pgm_get_far_address()`、`prog_char`の型、`_P`/`_PF`の文字列・メモリ・`printf`系）を足し、`Arduino.h`にあったPROGMEMのマクロをそこへ移した。`pgm_read_ptr()`はavr-libcと同じく`void *`にした。
2バイト以上の読み出しは`memcpy()`を通す（`6d4a31d`）。AVRのコードはバイトの表の奇数のオフセットから語を読む。Cortex-M33はそろっていない読み出しをそのまま行うが、C444のCortex-M0+ではフォルトになる。
`test_avr_pgmspace`は奇数のアドレスから語・倍語・4倍語を読む。M33ではコンパイラが1回のロードにするので、M33のバイナリは変わらない。

### `Servo`（2026-10-16〜10-18、`fa368f1`・`da24ef7`・`56f0e9a`・`88f0fc7`）
公式のServoライブラリと同じAPIの`Servo`を`libraries/Servo/`に同梱した。公式のライブラリはアーキテクチャが合わずこのコアでは使えない（`#include <Servo.h>`が「No such file」で止まっていた）。
公式のライブラリが入っていても、ビルドは同梱のほうを選ぶ。
コアの`analog_pwm_out()`（`arduino_analog.h`）でピンの`PwmOut`を受け取り、周期20msとパルス幅をマイクロ秒で設定する（`analogWriteResolution()`に触らない）。
PWMの無いピンの`attach()`は`panic()`で止める（`da24ef7`）。公式のライブラリはどのピンも受け付けるのでスケッチは戻り値を見ず、公式の作例の`D9`はA153・N947ではPWMが無い。
`INVALID_SERVO`を返しても、サーボが止まったまま理由が分からない。`INVALID_SERVO`は公式と同じく`MAX_SERVOS`を超えたときだけにした。
PWMの無いピンへ広げる（タイマーの割り込み）のは1.x（memoの§7）。
`test_Servo`（ジャンパ1本。A153・A156・N947は`PWM0`-`D8`、N236とC444は`D6`-`D7`）が5ボードでALL PASS。
作例の`Sweep`と`Knob`（ポテンショメータは`A2`）で、実物のSG90を5ボードとも動かせた（ユーザーが確認。C444は`D9`、MCXの4ボードは`PWM0`）。

### MCXだけのSDKのドライバをvariantへ移した（2026-10-16、`c88ff16`）
`cores/arduino/sdk/`の`.c`は全ボードでビルドされるので、C444に無い周辺回路のドライバ（`fsl_i3c`・`fsl_pwm`・`fsl_spc`・`fsl_utick`・`fsl_inputmux`）は置けない。
ガードで包む案と比べ、MCXの4つのvariantへ無改変の写しを置くことにした（ユーザーが決定）。

### FRDM-MCXC444（2026-10-16〜10-18）
ピン・周辺回路の割り当てと、RM・データシート・実機で確かめた事実は`CLAUDE.md`のC444の節にある。ここでは段階を追って書く。

**ビルドだけの移植（2026-10-16、`ccdbccc`）**: Kinetis系のCortex-M0+（48MHz、FPU無し）で、UNO R3と同じ配置。
コアのCortex-M33を前提にした所は`__ARM_ARCH_6M__`で分けた（`micros()`はSysTick、HardFaultの報告はPCだけ、`semihost_hardfault.c`はThumb-2とHFSRを使わない）。
`tone()`は1つの本体とチップごとのタイマーの関数にした。FOPTは`0x3B`にし、LOWの`D4`（リセット直後のNMIの端子、SW3）で止まらないようにした。
この時点ではI2Cのターゲットモード・`setWireTimeout`・約35本の作例が残っていた。

**RMとデータシートで見つけた3件（2026-10-17、`8001527`）**: 移植はSDKのヘッダだけから組み立てていた。ユーザーが`ref/`にC444のRM（Rev.1）とデータシート（Rev.4）を置き（ChipDocsにはC444の資料が無い）、突き合わせて3件を直した。
- TPMの周期が65536カウントのときMODが`0xFFFF`になり、`analogWrite(pin, 255)`の100%（`CnV` = MOD+1）が16ビットに切り詰められて0%になっていた。上限を65535カウントにした
- ADC16のクロックがSDKの既定（非同期クロックの8分周、0.38〜0.91MHz）で、16ビットの変換の下限2.0MHzを下回っていた。バスクロックの8分周（3MHz）にした
- SPI1はシステムクロックで動くのに、SDKのSPI0の作例のバスクロックを渡していて、SCKが要求の2倍になっていた

**立ち上げのスケッチと作例の分岐（2026-10-17、`53d8379`）**: `test_bringup_C444`（配線なし）は、`docs/porting_a_new_board.md`の立ち上げの順に、クロック・`micros()`・全ピンのプル・割り込み・ADCの内部の基準・TPMのレジスタとピンの読み戻し・加速度センサー・SPI・EEPROM・`Servo`・`Wire`のスキャンを確かめる。
作例30本にC444の分岐を足した（センサーは外付けのP3T1755を`Wire`で、`PWM0`は`D3`に、`Serial1`・`SPI1`・I3Cの要る所は無いと書く）。

**実機で初めて動かして見つけた不具合（2026-10-18、`d45dd7b`）**: ビルドだけでは見えなかったもの。どれもC444の分岐か、MCXでは値の変わらない形で直し、MCXの4ボードの作例はすべてビルドできる。
- SDKのテンプレートはPORTAのクロックしか入れず、ほかのポートの最初の`pinMode()`でHardFaultになった
- KinetisはALT0が「無効」でGPIOはALT1（MCXはALT0がGPIO）。`DigitalInOut`がMUXを設定せず、`pinMode()`と`Serial.end()`は`pin_mux( 0 )`で戻していたので、GPIO・プル・割り込み・`tone()`・`Wire`の内蔵プルアップが全部効かなかった。GPIOに戻す所は`kPORT_MuxAsGpio`にした
- VREFHの端子はJP6が開いていてどこにもつながらず、`analogRead()`が最大値を返した。2026-10-17に「JP6で3.3V」と記録したのは誤りだった。VALTH（VDDA）を基準にした
- `delayMicroseconds()`が倍精度と64ビットの計算をM0+のソフトウェアで行い、10µsが56µsになった。SysTickのカウンタを数える形にした
- `I2C_MasterSetBaudRate()`の引数（ボーレートと元のクロック）が逆で、SCLが2.4MHzになっていた（LPI2Cの関数とは順番が逆）。STOPの無い転送が失敗したあと、次の転送もリピーテッドスタートを求めて失敗した
- `SPI::frequency()`が頼まれた周波数を半分にしていた（`8001527`で直した元のクロックの誤りを打ち消していたもの）
- TPMの`CnV`は、カウンタが動いている間は周期の終わりまでバッファで待ち、その間の2回目の書き込みは捨てられる。TOFが実機で確実に消せなかったので、書いた時点のカウンタから周期の終わりを出し、それより前の書き込みはSysTickが書く

**`Wire`の`setWireTimeout()`とターゲットモード（2026-10-18、`732ac3b`）**: SDKの`I2C_MasterTransferBlocking()`は待ちに上限が無いので、コントローラの転送はr01libの`transfer_kinetis()`で自前に書いた。
タイムアウトはSMBusのSCL low timeoutで、SCLだけを見る（どの速度でも上限は約87ms）。SLTFはIICIFも立てるので、IICIFのあとにSLTFを見る（見ないとタイムアウトが成功として返った）。
Kinetisの1つのI2Cは自分のターゲットを呼べないので、`01`・`14`のターゲットの節と`test_Wire_target_self`はC444でSKIPにし、ターゲットモードは`24`（N947との2枚）だけで確かめた。
コントローラの転送の間に`FLT[SSIE]`が立っていると、自分のSTARTでもIICIFが立ち、`24`でデータを送る項目が全部FAILした。転送の間は`C1[IICIE]`と`FLT[SSIE]`の両方を止める。

**`release_check/08`とTPMの時刻の計算（2026-10-18、`90b382d`）**: 1回目は、TPM0の`analogWrite()`の値が失われた。周期の終わりの時刻を`MOD + 1 - CNT`で出していて、読んだ`CNT`が`MOD`より大きいと負になり、約89秒先になっていた。
`MOD`は読むと書いた値が返るが効くのは次の周期からで、周期を短くした直後と、止めて0にした直後（`CNT`が古い値を返す）に起きた。
いまは上限の見積もりにした。`MOD`も同じバッファで1周期に2回書くと2回目が捨てられるので、`CnV`と同じく覚えてSysTickで書く。
プルダウンは`D8`（`D4`はSW3の10kΩのプルアップ付き）、`analogRead()`のあとの割り込みは`A5`（A0〜A3のポートBはピン割り込みが無い）で確かめる。

**`release_check/07`とCOP（2026-10-18、`c734383`・`201c81c`）**: C444のウォッチドッグのCOPは、設定のレジスタ（`SIM_COPC`）をリセットのあと1回しか書けない。SDKの`SystemInit()`がそこに0を書くので、どのスケッチもCOPを使えなかった。
C444だけ`-DDISABLE_WDOG=0`にして`ResetISR()`で止め、スケッチが`mcx_sketch_sets_cop`を定義したときだけ止めずに任せる。
COPのカウンタは読めないが、最初の書き込みで0から数え始めるので、そこからの時刻で書き込みの途中にリセットを入れる。COPはMCGIRCLK（2MHz）で数え、LPTMRで`micros()`と比べて速さを測る。実機ではリセットの時刻が計算と0.25%以内で合った。
1000回のリセット（900回が書き込みの途中、うち429回が詰め直し。3回は書き込みが済み、897回は戻った）でALL OK、約1分半。
**`mcx_sketch_sets_cop`はテストのための内部の口で、利用者向けには載せない**（`201c81c`、ユーザーが決定）。ウォッチドッグはどのボードでも文書に無い機能で、出すなら`<avr/wdt.h>`の互換などとして、C444の1回だけの`SIM_COPC`と合わせて起動時の扱いから設計し直すことになる（memoの§8）。

**スタックあふれ（2026-10-18、`cc3e6c6`）**: M0+には`MSPLIM`もMPUも無い。前は、あふれるとヒープ・bss・dataを上書きし、RAMの下の予約領域でLOCKUPになってリセットを繰り返し、何も報告されなかった。
スタックをRAMの下端に置き（data・ヒープは上端に詰める）、あふれた最初の書き込みで何も上書きせずにLOCKUPのリセットになる。起動時に`RCM_SRS1[LOCKUP]`を見て`error: HardFault: stack overflow, most likely ...`で止まる。
試して使えなかった案（`-fstack-limit-symbol`はM0+では何も生成しない、SysTickの見張りは遅すぎる）とリンカスクリプトの注意は、`CLAUDE.md`のC444の節。

**ほかの実機確認（2026-10-18）**: `release_check`の`01`・`04`（mcxPinStateのC444対応。上流は`cc472e4`）・`06`・`09`・`11`（D2-D3のジャンパだけ、`Serial1`の節はSKIP）・`12`・`13`（`dd7d886`）・`14`・`21`（`759af94`）・`24`。
`22`・`23`は5ボードとも、ユーザーがIDEで流して問題なし（`8c5bb3a`）。`02`は波形をユーザーが確かめた。
`test_analogRead_precision_C444`で、既知の電圧を読ませた（`f095583`）。テスターで0.97Vの`A2`を0.974Vと読み（3.27V換算）、ADCの内部のバンドギャップは0.994V（データシートは0.97〜1.03V）。

**全作例のビルドとCI（2026-10-18、`0aae031`）**: `compile_examples.sh frdm_mcxc444 full`で落ちたのは同梱のmcxRCServoの作例3本だけで、`PWM0`を使っていた。
上流（`5935f89`）で`D3`（TPM1を独占でき、サーボの50Hzがほかのピンの周期とぶつからない）に変えて同梱のコピーへ同期し、実物のサーボで3本とも動いた。CIのボードの表に`frdm_mcxc444`を足した。

### `micros()`が`noInterrupts()`の中で割り込みを入れていた（2026-10-18、`f4b186a`）
全ボードで、`micros()`がミリ秒のカウントとタイマーを読むのを`__disable_irq()`/`__enable_irq()`で囲んでいて、`noInterrupts()`の中で呼ばれても割り込みを入れていた。PRIMASKを戻す形に直した。
`test_micros_noInterrupts`（配線なし）は、直す前のC444で2項目がFAIL（割り込みを止めた3msの間に`millis()`が0から4へ進んだ）。直したあと5ボードでALL OK。

### リリース準備（2026-10-18）
チェックリストの1〜7。版は`de9c37d`で0.10.0に上げた（`platform.txt`・`Doxyfile`・同梱mcxPinStateの`MCXPINSTATE_VERIFIED_AGAINST`）。
`arduino_io.h`はmcxPinStateをC444に対応させたとき（`cc472e4`）から変わっていない。上流mcxPinStateのバンプは`85ba624`。
**1. CHANGELOG**: Highlightsは4行（C444、`Servo`、ネットワーク基底クラスと`<avr/pgmspace.h>`、`micros()`の修正）。抜けていた項目を足した。日付の確定はリリースの直前（`9cfcf96`）。
**2. 文書の監査**: Explore agentで監査し、C444の抜け（`README.ja.md`、チュートリアルの注など）と、「実機未確認」「ターゲットモード未対応」の古い記述を直した（`abc6edc`）。
**3. Doxygen**: 再生成（`deb3b02`、警告なし）。
**4. ライセンス**: 変更は要らなかった。`LICENSE`は開発中のコミット（`2604c1e`・`2c7decb`・`fa368f1`・`ccdbccc`・`c734383`）で更新済みだった。
**5. 機械チェック**: 自分のコードにTODO/FIXME/XXXは無く、オープンのIssueも0件。
**6. 全サンプルのコンパイル**: 5ボードを逐次で、すべてexit 0。
**7. 実機（macOS）**: 5ボードで、`01`・`04`・`06`（2回）・`07`・`08`・`09`、`11`〜`14`（A156は`15`も）、`24`（4組、いずれもN947が相手）、`03`・`02`・`21`が問題なし。
`test_Servo`・`test_avr_pgmspace`・`test_network_base_classes`・`test_micros_noInterrupts`も5ボードでALL PASS。
`22`・`23`は同じ日の確認を使い、流し直していない。C444の`02`のトグルの速さは0.302MHzと7.484MHz（24.81倍）で、`docs/advanced_sdk_tuning.md`の表に入れた。
5枚をつないだままの書き込みはarduino-cliとIDEの両方で各ボードに入り、IDE内蔵デバッガも問題なし。

7の途中で見つかったこと:
- **A156の`15`**: `Wire1`のジャンパを直して流し直し、ALL OK
- **A156-N947の`24`**: 1回目は相手が答えずFAIL、そのままもう一度流してALL OK。`24`は相手を待つスケッチなので、どちらかが別のスケッチを動かしていた直後はこうなることがある（原因は調べていない）
- **A153の`21`**: D1-D0のジャンパを直して、`Serial1`のWARNINGが消えた
- **USBの脱落**: 確認の間にN236・C444・N947が1回ずつUSBから消えた（`/dev/cu.usbmodem*`と`LinkServer probes`の両方から消える）。挿し直して戻った（原因は調べていない）。
  `24`の件と合わせて、`CLAUDE.md`のチェックリスト7に足した

### v0.10.0リリース完了
- `0.10.0-dev`を`main`へfast-forwardでマージ（`e978c29`→`9cfcf96`。31コミット、645ファイル。うち433ファイルが`docs/api/`）
- リリースzip: `git archive --format=zip --prefix=mcx/ 9cfcf96:hardware/nxp/mcx`。SHA-256 `e2f8b9bf19cbf4ec90cceb02ba655ca5482d1c75821a9093ee4443b59a71e8e3`、11621108 bytes。
  同じ作り方の0.9.1のzipが、公開済みの0.9.1の`size`と1バイトも違わないことを先に確かめた
- タグ`0.10.0`（`9cfcf96`、軽量タグ）と`gh release create 0.10.0`（Latest）。ノートはCHANGELOGの0.10.0の節。GitHub上のchecksumが手元と一致
- `staging-0.10.0`（`main`から、0.10.0エントリを本物のchecksum・sizeで末尾に追加、`49fccaf`。34行の追加だけ。`--release`付きのhygieneは全項目pass）でmacOS・Windows・Linuxをユーザーが確認して問題なし
- `main`を`staging-0.10.0`の`49fccaf`までfast-forward、`update_package_index.yml`を`main`に対して手動実行して成功（run `39113166593`、値が一致したので書き換えなし）。`main`の回帰チェックは5ボードのコンパイルと`--release`付きのhygieneが成功
- タグの回帰チェックは、hygieneの`package-index-entry`で失敗した。0.8.0〜0.9.1と同じで想定どおり
- 本番の`main`のURLから、macOS・Windows・Linuxで入れ直して動作をユーザーが再確認した（すべて問題なし）。
  macOSで本番URLから入れた0.10.0は、`script/dev_env_restore.command`が`~/Library/Arduino15/nxp-boardsmanager-20261018-180908`へ移し、2026-10-19に`nxp-0.10.0-release-installed`へ名前を変えた
- リリースのあと、`img/release-0.10.0.jpg`を`main`に足し（`1c7ab7d`。`0.11.0-dev`には同じ内容の`405aa5e`）、Releaseのノートの`### Highlights`の最後にその画像を入れた
- `main`の`49fccaf`から`0.11.0-dev`を切り、`CLAUDE.md`を0.10.0のリリースに合わせた（`bade5e8`）

これでv0.10.0のリリース作業が全て完了。

---

## v0.11.0（`0.11.0-dev` ブランチ、2026-10-18に`main`の`49fccaf`から切った。2026-10-25にリリース）
範囲の候補はN947のEthernet（memoの§6の段階B〜D、§9）。版の番号は`platform.txt`などでまだ上げていない。

### 0.10.0のあとの片付け（2026-10-19〜10-23）
- 0.10.0の確認で使ったBoards Managerの`packages/nxp`のうち、本番のURLから入れた0.10.0は`~/Library/Arduino15/nxp-0.10.0-release-installed`に名前を変えて残し、ステージングの0.10.0と、0.9.0・0.9.1の本番の分はゴミ箱へ移した（`36961e6`）
- ローカルIDE連携のsymlinkを`0.10.0-dev`から`0.11.0-dev`に付け替えた（2026-10-23）
- `main`には、0.10.0のあと別のセッションでFritzingの部品が入り、タグ`0.10.1`とGitHub Releaseが作られていた（インデックスには0.10.1のエントリは無い）。
  `0.11.0-dev`には最初のコミット（`5bd1778`）しか入っていなかったので、`main`をマージした（`af6db0b`）。A153の部品は`main`が作り直していたので`main`の版を採り、`main`が消した`generate_frdm_mcxa153.py`・`install_to_fritzing.sh`も消した。
  作業ツリーに残っていた追跡されていない`fritzing/*.fzz`（A153の部品を使ったFritzingのスケッチ4本、0.10.1のあとに作られたもの）は、ユーザーが消した
- `docs/DEVELOPMENT_LOG.md`にv0.10.0の節を書いた（`431dc4b`）

### N947のEthernet: SDKとスパイク（2026-10-23）
- `ref/SDK_2_16_000_FRDM-MCXN947.zip`には`fsl_enet`とLAN8741のドライバはあるがlwIPが無い。ユーザーがSDK Builderで`SDK_2_16_000_FRDM-MCXN947_network.zip`を取り直した（lwIP 2.2.1、ENETのport、作例）。コアにあるドライバ21本と`fsl_enet`は、前のzipとバイト単位で一致した
- portはRTOSなしでもENETの送信完了の割り込みでpbufを解放し、`sys_check_core_locking()`は割り込みの中からの呼び出しをassertで止める。§6-3の「ENETの割り込みを使わず1msのタイマーで回す」に合わせ、ENETの割り込みはNVICで止めて、CTIMER2の1msの割り込みから`ETHERNET_DriverIRQHandler()`・`ethernetif_input()`・`sys_check_timeouts()`を呼ぶ形にした
- スクラッチパッドで2つのスパイクをビルドした（実機はUSBにつながっていなかったので流していない）: lwIPなしでPHYのIDとDHCP DISCOVERの生のフレーム、lwIPでDHCP。lwIPを入れるとフラッシュが約60KB、RAMが約50KB増える
- DHCPを試す相手として、家のルーターにブリッジでつなぐ以外に、MacとN947を直結してMacの「インターネット共有」を使う形を確かめた（`tcpdump`かWiresharkでやり取りを見られる）

### 名前とMACアドレスの決定（2026-10-23、`87c481a`）
ユーザーが決めた（memoの§6-4）。ライブラリのフォルダーとヘッダは`MCXEthernet`。`Ethernet`という名前にすると、arduino-cliは`architectures=mcx`のライブラリを`*`の公式`Ethernet`より優先する（0.10.0の`Servo`で確認）ので、5ボードすべてでW5500の公式`Ethernet`を覆い隠す。
クラスとグローバルの名前は公式と同じ。MACアドレスは公式と同じ`begin(mac)`と、引数なしの`begin()`（チップのUUIDからローカル管理のアドレス）の両方。

### `MCXEthernet`（2026-10-23、`37df4bc`・`cb50473`・`9f2b0d6`。ビルドだけ）
- lwIP 2.2.1とSDKのport・ENET・PHYのドライバを`ref/`のzipから無改変で取り込んだ。hygieneの`comment-terminator`がlwIPの`pbuf.h`のマクロに反応したので、取り込んだ6つのフォルダーを走査から外した（`check_repo_hygiene.py`の`SCAN_EXCLUDES`）
- 自前のコードは公式`Ethernet` 2.0.2と同じ宣言の形。lwIPはCTIMER2の割り込みか、その割り込みだけを止めたスケッチからしか呼ばない（`Lock`。lwIPの`LWIP_ASSERT_CORE_LOCKED()`のフックで確かめ、外れたら`panic()`）。受け取ったデータはドライバの受信バッファからヒープへ写す
- portは`LWIP_ALLOW_MEM_FREE_FROM_OTHER_CONTEXT`・ICMPv6のチェックサムの設定・`IP_REASS_MAX_PBUFS`を`#error`で求めた。作例の`lwipopts.h`の値に合わせた
- 公式`Ethernet` 2.0.2の作例13本が、`#include <Ethernet.h>`を`#include <MCXEthernet.h>`に替えるだけでN947でビルドできた（スクラッチパッドに`ARDUINO_DIRECTORIES_USER`で入れた）。`--warnings all`では、取り込んだSDKのportに符号の比較の警告が4件出る（扱いは未決）
- 段階D: LICENSE（自前のコードは公式のインターフェースに合わせて書き、1msの割り込みで回す形は`STM32Ethernet`を読んで決めた。取り込んだものはBSD-3）、ライブラリのREADME、PIN_MAPPING_N947（RMIIのピンと、`D5`がR166を通してMDIOと同じ線になること。R166が実装されているかは未確認）、API_COMPATIBILITY、CHANGELOG、README。
  `release_check/25_ethernet_pc_N947`は、ボードがDHCPと自分の確認をしたあと、PCの`pc_check.py`（標準ライブラリだけ）にping・UDPとTCPのエコー・ボードからPCへの接続・`delay()`中の応答・1msの割り込みの最大の時間を確かめさせる
- 見直し（`9f2b0d6`）で、公式`Ethernet`のソースと比べて9件を直した。重いのは、`stop()`が読み残しのある接続をRSTで切っていたこと（lwIPは`tcp_recved()`していないデータがあると閉じるときにRSTを送る。W5x00はFIN）、
  `write()`が1秒進まないとあきらめ、相手のFINのあと（CLOSE_WAIT）は書けなかったこと（公式は接続が開いている間は待ち続け、CLOSE_WAITでも書ける）、Nagleで小さい書き込みが遅れたこと、DHCPとDNSのpcbでUDPの8本目が開けなかったこと、
  `linkStatus()`と`hardwareStatus()`が`begin()`の前に使えなかったこと（公式の`LinkStatus`の作例は`begin()`を呼ばない）、割り込みの中から呼ぶとlwIPを壊すおそれがあったこと。直さずに残した点はmemoの§6-4
- `test_enet_bringup_N947`: スクラッチパッドのlwIPなしのスパイクを、`MCXEthernet`の取り込んだドライバを使う作例にした（セッションが終わるとスクラッチパッドは消えるため）。関数名がSDKの`fsl_phy.h`の型名（`mdioWrite`/`mdioRead`）とぶつかってビルドできなかったので、`mdio_write`/`mdio_read`に直した
- ライブラリの作例（2026-10-24、ビルドだけ）: `DhcpAddress_N947`（DHCPで得た値とリンクの変化）・`WebServerLed_N947`（緑のLEDを点けたり消したりするページ）・`UdpEcho_N947`（8888番のエコー）・`HttpGet_N947`（DNSで`example.com`を引いてページを取る）。どれも引数なしの`begin()`を使う。公式の作例はコピーしていない

### `MCXEthernet`を実機で（2026-10-24）
N947が1枚。LANはMacの「インターネット共有」（`bridge100`の`192.168.2.1`、USBのEthernetアダプタ`en10`）で、ユーザーは「DHCPルータ」と呼んでいた。
- `release_check/25`: ボード側（PHY・リンク・DHCPは約3秒・MAC・DNSで`example.com`）、PC側（`pc_check.py`: ping、UDPのエコー1〜1472バイトと50個続けて、TCPのエコー10・1460・65536バイト、同時に4本、続けて20本、ボードからPCへ8192バイト、`delay()`中のpingと接続）ともALL OK。1msの割り込みの最長は251µs
- 作例: `DhcpAddress_N947`（`192.168.2.5`）、`WebServerLed_N947`（curlで5回、7〜25msで返り、`/on`・`/off`で緑のLEDが変わる）、`UdpEcho_N947`（6通りの大きさと200個、取りこぼしなし）、`HttpGet_N947`（`example.com`からHTTP 200）
- チップのUUIDからのMACは`02:49:20:7c:08:54`（同じボードで毎回同じ）
- ケーブルの抜き差し（`DhcpAddress_N947`、Macから1秒ごとにping）: 10秒抜いたときも1分抜いたときも、`link down`・`link up`が出て、挿してから1秒ほどでpingが戻った。アドレスは変わらず、戻ったあとのpingは1ms前後。
  抜いている間に送ったpingの一部（約65秒前のもの）が、挿したときにまとめて返ってきた。Mac側で止まっていたものと見ている（調べていない）
- R166は実装されている。Ethernetを使わないスケッチで、`D5`を`LOW`に駆動してから`INPUT_PULLDOWN`にしてもHIGHのまま（R155の1.5kΩ）。比べた`D6`はLOWに落ちた
- `test_enet_bringup_N947`だけOFFERの項目がFAILした。DISCOVERを1回送って5秒待つ形だった。送信の記述子はエラーなしで終わっていて（`tdes3`=`0x30000000`）、写しで1秒ごとに送り直すと、2回目のあとにOFFERが来た。Macの`bootpd`が最初のDISCOVERに答えていないと見ている。1秒ごとに送り直し、10秒待つ形に直した（2回でOFFER、ALL OK）
- 写しが受け取ったフレームには、こちらのDISCOVERと同じ大きさで、送り元がMacのアダプタ（`a8:4a:63:0e:89:80`）のDHCPのフレームも毎回あった（ブリッジが返したものと見ている。調べていない）
- 公式`Ethernet` 2.0.2の作例を実機で（2026-10-24）: arduino-cliのダウンロードの置き場（`~/Library/Arduino15/staging/libraries/Ethernet-2.0.2.zip`）にあった公式のzipをスクラッチパッドに展開し、作例の写しの`#include`を替え、固定のアドレスを`192.168.2.x`にした。シリアルは公式の作例どおり9600。
  `BarometricPressureWebServer`（SCP1000のセンサーが要る）を除く12本が動いた: `DhcpAddressPrinter`・`LinkStatus`・`WebClient`（Googleから94580バイト、HTTP 200、0.95KB/sは9600のシリアルの速さ）・`WebClientRepeating`（10秒ごと。`www.arduino.cc`が403を返すのはサーバー側）・`UdpNtpClient`（時刻が合う）・`UDPSendReceiveString`・`WebServer`・`ChatServer`・`AdvancedChatServer`・`DhcpChatServer`・`PagerServer`・`TelnetClient`（相手をMacにした）。
  チャットの4本は、PCから2本つないで、挨拶と、誰にどのメッセージが届くかが作例の説明どおりだった。
  - **固定のアドレスの`begin(mac, ip, ...)`のすぐあとは`linkStatus()`が`LinkOFF`**で、作例が「Ethernet cable is not connected.」と出す（`WebServer`・`ChatServer`・`AdvancedChatServer`・`TelnetClient`。通信はそのあと普通にできる）。`begin()`がPHYのオートネゴシエーション（約1.7秒）を待たずに返るため。W5x00は電源が入った時点から自分でリンクを張るので、`begin()`のあとにはふつう上がっている
  - **`WebServer`は、ページを作るところの`analogRead(0)`〜`analogRead(5)`で止まる**（N947の`A0`・`A1`にはADCが無く、`panic()`。決めてある動き）。写しで`A2`〜`A5`を読むようにして、5回とも返った。ライブラリのREADMEに、ループを`2`から始めるよう書いた（ユーザーが決定）
  - 固定のアドレスの`begin()`は、リンクが上がるまで最大3秒待つようにした（ユーザーが決定）。lwIPはリンクを1.5秒ごとにしか見ないので、待つ間はポートの`ethernetif_probe_link()`を10msごとに呼び、PHYが上がったらすぐlwIPにも知らせる（PHYだけを待つと、戻った直後の`connect()`が経路なしで失敗しうる）。
    実機で、`begin()`が1694msで戻り、直後の`linkStatus()`が`ON`、直後のMacへの`connect()`が3msで通った。`ChatServer`・`TelnetClient`から「Ethernet cable is not connected.」が消えた
- 作例を2本足した（2026-10-24、ユーザーの依頼）: `WebTemperature_N947`（オンボードのP3T1755を`Wire1`でレジスタから読み、2秒ごとに読み直すページと`/json`。外部のライブラリを使わないのは、CIがライブラリの作例をスタブだけでビルドするため）と、`WebButtonsRgb_N947`（`SW2`・`SW3`と、RGBのLEDの8色。ページのスクリプトが`/state`を1秒に4回聞く）。
  実機で、`WebTemperature_N947`は約23.8℃をページとJSONで返し、`WebButtonsRgb_N947`は`/state`を続けて200回聞いて0.6秒・失敗なし、4分間の約2200回もエラーなし。ブラウザでボタンを押すとページに出て、LEDの色が合うことをユーザーが確かめた
- 作例の6本と`test_enet_bringup_N947`の7本とも、ユーザーがArduino IDEから書き込んで動くことを確かめた（2026-10-24）
- 長時間の動作（2026-10-24、10:16〜12:16の2時間、`WebTemperature_N947`、DHCPはMacのインターネット共有でリース1時間）: Macから、pingを1秒ごと、`GET /json`を2秒ごと、続けて200回の`GET`を10分ごとに送り、`/var/db/dhcpd_leases`のリースを1分ごとに読んだ。
  - `GET /json`は3491回、200回の`GET`は11回（計2200回）で、どれも失敗なし。`uptime_s`は戻らず（再起動なし）、200回にかかる時間は最初の2回が3.1〜3.2秒、そのあとは約2.8秒のままで、接続を繰り返しても遅くならなかった
  - リースは10:46・11:16・11:47に延長され、終わりの時刻がそのつど30分先へ進んだ（lwIPのT1の延長が通っている）
  - pingは7163回のうち7160回が戻った。失ったのは、書き込んだ直後の2回（ボードがアドレスを持つ前）と、12:12:46の1回だけ（前後のGETは通っている。原因は調べていない）。応答は平均1.8ms、最大24.6ms
  - 1回目は、シリアルを読む`arduino-cli monitor`をバックグラウンドで起動したら、入力が閉じていてすぐ終わり、アドレスが取れずに止まった。`sleep`をパイプでつないで入力を開いたままにして流し直した
- `--warnings all`の警告4件を消した（2026-10-24、ユーザーが決定。23日の「手を入れずに残す」から変えた）。ユーザーのIDEの警告の設定が「すべて」で、IDEで見えていたため。`--warnings default`では元から出ない。
  比べた案は、4行に型変換を足す（採用）、ファイルの名前を変えて`#pragma GCC diagnostic`で包むファイルから`#include`する（中身はSDKのままだが、名前と置き方が変わる）、そのまま残してREADMEに書く、の3つ。`platform.txt`に`-Wno-sign-compare`を足すのはスケッチの警告も消えるので外した。
  直したのは`enet_ethernetif.c`の61行（`(int)ARRAY_SIZE(enets)`。83行の同じループはENET_QOSの`#if`の中でN947ではビルドされないので触っていない）、`enet_ethernetif_lpc.c`の614行（`(int)MAX_BUFFERS_PER_FRAME`）、`ethernetif.c`の571行と669行（`LWIP_ASSERT`の`(unsigned long)timeout_ms`。比較の前に暗黙に行われていた変換をそのまま書いたので、意味は変わらない）。
  `WebTemperature_N947`を`--warnings all`でビルドして警告0件。`.bin`は直す前と5バイト違い、`addr2line`と逆アセンブルで見ると`ethernetif_get_enet_base()`の分岐の並びが入れ替わっただけ（どちらも番号0ならENETのアドレス、それ以外は`NULL`）
- pingを打つ機能は入れない（2026-10-24、ユーザーが決定）。公式の`Ethernet`には無く、足すと`Ethernet.ping()`のような独自の関数になる。pingに答えるのはlwIPがしている
- 名前は`MCXEthernet.h`のまま（2026-10-24、ユーザーが決定）。公式の作例が`#include`を替えないとビルドできない件で、名前を`Ethernet`にする案（5ボードとも公式の`Ethernet`を覆う）、さらにW5x00のドライバも同梱する案、`#include`だけ替えた公式の作例を同梱する案と比べた

### 公式`Ethernet`をW5500で（2026-10-24）
ユーザーがW5500 Lite（WIZnetのW5500のモジュール、3.3V）を手に入れ、A153で試した。ライブラリは公式`Ethernet` 2.0.2（arduino-cliのダウンロードの置き場のzipをスクラッチパッドに展開して`--library`で指定）。DHCPはMacのインターネット共有。
- 配線: GND・3.3V、`D11`（MOSI）・`D12`（MISO）・`D13`（SCLK）、CSは`D10`（公式の既定、このコアの`PIN_SPI_SS`）、RSTは`D9`、INTはつながない（公式のライブラリは使わない）
- 自前の確かめ用のスケッチ（RSTを1msLOWにしてから`Ethernet.begin(mac)`）: `hardwareStatus()`が`EthernetW5500`、リンクON、DHCPが4.7秒で`192.168.2.7`。pingは平均0.8ms
- **`stop()`が約200msかかった**。最初のスケッチ（応答を`println()`7回で返す）では1回の応答が平均1.07秒、100回のうち18回が0.5秒を超え、curlの5秒の上限まで待ったものもあった。順に切り分けた:
  - ボードで`stop()`の時間を測ると毎回約203ms、ときどき1000ms。公式の`stop()`は`DISCON`のあとソケットがCLOSEDになるのを最大1秒待ち、過ぎるとFINを送らずにソケットを閉じる（そのときMacは5秒待った）
  - 応答を`write()`1回にすると1000msは消えたが、203msは残った
  - Macの遅延ACKではない: 本文を受け取った直後にMacから1バイト送って（ACKを乗せて）も0.204秒のまま
  - `write()`と`stop()`の間に`delay(5)`を入れると、1回0.012秒（50回とも）。200msはW5500の再送タイマーの既定（RTR=2000×100µs）と同じ。送ったデータのACKが返る前に`DISCON`を受けると、W5500がFINを再送の時間まで送らないように見える（パケットは取っていない）
  - このコアの不具合ではないと見ている（ライブラリの`stop()`はW5500の状態を待つだけで、5msの待ちで消える）。UNO R3など、ほかのボードで同じことが起きるかは確かめていない。API_COMPATIBILITYのEthernetの行に書いた
- 公式の作例（スクラッチパッドの写しで、固定のアドレスを`192.168.2.x`に、`TelnetClient`の相手をMac（`192.168.2.1`）に、`WebServer`の`analogRead()`のループをA153のADCのある`0`〜`3`にした。RSTを動かすコードは足していない）。シリアルは9600。
  `BarometricPressureWebServer`（SCP1000が要る）を除く12本が動いた:
  - `DhcpAddressPrinter`・`LinkStatus`（ONが続く）。RSTの`D9`はリセット後の入力のまま（浮いている）だが、W5500は動いた
  - `WebClient`: Googleから94195バイト、HTTP 200、0.94KB/s（9600のシリアルの速さ。N947と同じ）。`WebClientRepeating`: 10秒ごと、`www.arduino.cc`の403はサーバー側（N947と同じ）。`UdpNtpClient`: 10秒ごとの時刻がMacのUTCと合う
  - `UDPSendReceiveString`: 3つ送って3つとも`acknowledged`。`WebServer`: 5回とも200（約20ms。作例は応答のあとシリアルへ書き、`delay(1)`してから`stop()`するので、200msは出なかった）
  - `ChatServer`・`AdvancedChatServer`・`DhcpChatServer`・`PagerServer`: Macから2本つないで、挨拶と誰にどのメッセージが届くかが作例の説明どおり。`PagerServer`と`DhcpChatServer`はDHCPのアドレス（`.6`）
  - `TelnetClient`: Macの待ち受けにつながり、Macが送った2行がシリアルに出て、切れると`disconnecting.`
  - 固定のアドレスの作例でも「Ethernet cable is not connected.」は出なかった（W5500は電源が入った時点から自分でリンクを張る。N947の`MCXEthernet`で3秒待つようにした件の前提どおり）
- **A156・N236・C444**（同じ日、配線はA153と同じ。A156はR59・R60を付け替えた基板）: 確かめ用のスケッチで、W5500が見つかり、リンクON、DHCPが約4.7秒。`stop()`の約200msと、`delay(5)`で消えることも同じ（0.205〜0.210秒が0.009〜0.013秒に）。
  公式の作例は、`DhcpAddressPrinter`・`WebClient`（94309〜94367バイト、HTTP 200）・`WebServer`（5回とも200）・`ChatServer`（2本つないで作例の説明どおり）が3ボードとも動いた。
  `WebServer`は`analogRead()`のループを書き換えずに流した: A156は`A0`〜`A5`の6本とも読め、N236は`A3`が`-1`（青色LEDと共用、決めてある動き）、C444は`A4`・`A5`が`1023`（ボードのR26・R27の4.7kΩのプルアップ）。
  C444は、つなぎ替えた直後にMacから見えず（シリアルのポートも`LinkServer probes`も空）、ユーザーが挿し直して戻った
- **N947**（同じ日、ユーザーの依頼）: RSTだけ`D8`にした（`D9`は赤のLEDと共用。`D10`のCSも緑のLEDと共用で、通信に合わせてちらつく。`D5`のMDIOは使わない）。オンボードのEthernetは使わない（公式の`Ethernet`と`MCXEthernet`はクラスの名前が同じで、1つのスケッチに入れられない）。
  確かめ用のスケッチはW5500・リンクON・DHCPが4.7秒、pingは平均1.3ms、`stop()`は0.207秒で`delay(5)`なら0.009秒。
  公式の作例の4本も動いた: `DhcpAddressPrinter`、`WebServer`（ループを`2`から。`A5`は`SW2`のプルアップで`1023`）、`ChatServer`、`WebClient`（94207バイト、HTTP 200）
- シリアルを読む前の書き込みの間は、前のスケッチの出力が混ざる（`arduino-cli monitor`を先に始めるため）。作例ごとの結果は、その作例の最初の行から読んだ
- **zshの`path`をループの変数にして`PATH`を壊した**（この版で2回目）。ループの変数には`path`・`status`などzshの特別な名前を使わない

### lwIPの乱数と`millis()`の始まり（2026-10-25）
ネットワークまわりでやっておくことを洗い出した中の1つ（「リセットのたびにlwIPの乱数が同じにならないか」）を確かめて、2つ見つけた。
- **送り元のポートが起動ごとに同じ**: N947で、DHCPのあとMacへ3回つなぎ、`NVIC_SystemReset()`で起動し直すスケッチを24回回すと、Macで見た送り元のポートが24回とも`55640`・`55641`・`55642`。
  lwIPは最初のTCP・UDPのポートを`tcp_init()`・`udp_init()`で`LWIP_RAND()`から1回だけ決め、初期シーケンス番号は既定の`6510 + tcp_ticks`で、どちらも毎回同じになる。
  終わりの4回の起動では接続に失敗した（Macに残っていた前の接続とぶつかったと見ている。確かめていない）
- **`millis()`・`micros()`が最初の呼び出しから数えていた**（全ボード）: 種の`micros()`が0だったので調べると、`delay(500)`のあとの最初の`millis()`も`micros()`も0。
  コアはSysTickを`millis()`・`micros()`の最初の呼び出しで始めていた（`delay()`はDWTで待つので時計を進めない）。AVRは起動から数える。
  `main()`で`setup()`の前に`millis_init()`を呼ぶようにした（2026-10-25、ユーザーが決定）。呼び出しの側の「まだなら始める」は残した（`main()`より前のグローバルのコンストラクタから呼ばれても動くように）。
  N947で`delay(500)`のあとが`millis 500  micros 500181`。`release_check/09`に「`delay(200)`のあとの最初の`millis()`が200以上」を足した。`09`と`01`が5ボードともALL OK（N947のあと、A153・A156・N236・C444を1枚ずつ）
- **ELSのPRNGで種を作った**（案A、2026-10-25、ユーザーが決定）。手順はSDKの`els_pkc/src/platforms/mcxn/mcux_els.c`の`ELS_PowerDownWakeupInit()`と同じで、`els_pkc`は取り込まずレジスタで書いた:
  GDETとTRNGの参照クロック（`SYSCON->REF_CLK_CTRL_SET`）とELSのクロック（`kCLOCK_Css`）を入れ、`ELS_CTRL`の`ELS_EN`、`ELS_STATUS`の`PRNG_RDY`が立っていなければ、`ELS_KS0`〜`ELS_KS19`で`KACT`の無いスロットを探してKDELETE（コマンド11）、`ELS_PRNG_DATOUT`を読み、`ELS_ERR_STATUS`の`PRNG_ERR`を見る。
  ELSが立ち上がらないときは0を返し、前と同じ種（MACと`micros()`）になる。SDKのKDELETEの説明では、鍵の無いスロットを消してもエントロピーの水準が上がりPRNGに種が入る。鍵のあるスロットには触らないので、memoの「ROMと共有するか」の心配は当たらない。
  初期シーケンス番号は`LWIP_HOOK_TCP_ISN`で`mcx_eth_rand()`にした（`lwipopts.h`）
  - 同じスケッチで21回起動し直して、最初のポートが21回とも違い（`51096`〜`65420`）、接続の失敗は無し。`--warnings all`で警告なし。初期シーケンス番号はパケットを取っていないので見ていない
  - `release_check/25`はボード側・PC側ともALL OK（lwIPの割り込みの最長は248µs）
- **lwIPの割り込みとほかの機能の同時使用**（N947、ジャンパは`MB_TX`-`MB_RX`と`PWM0`-`D8`）: TCPのエコーへ64KBを繰り返し送り返させ（約1.8MB/s）、UDPのエコーへ連続して送る負荷をMacからかけながら、10秒ずつ回した。
  - `Serial1`のループバック（115200・1M・2Mbps）は、負荷の有無にかかわらず抜け・化けが0（10秒で最大200万バイト）。受信の割り込みは既定の優先度（最高）なので、最低の優先度のlwIPに割り込める。スケッチは送って戻っていないバイトを48までにして、受信のリング（64バイト）があふれないようにした
  - `PWM0`の1kHzを`D8`の`attachInterrupt()`で数えると、割り込みの回数に漏れは無かった。ところが`micros()`で測った間隔が、負荷なしの995〜1005µsから、負荷ありで873〜1087µs（1万回のうち約300回が5µs以上ずれる）になった
  - 原因は`micros()`: SysTickはlwIPと同じ最低の優先度で、lwIPが動く間（最長約160µs）待たされる。遅れて動いたSysTickの割り込みが、そのときの`DWT->CYCCNT`をミリ秒の始まりとして覚えるので、次の刻みまで`micros()`が遅れた分だけ小さく読めた。`loop()`で見ると`micros()`が前の値より戻ったのも2回（28µs・12µs）
  - 直した（2026-10-25、ユーザーが決定）: SysTickの割り込みで、前の刻みからのサイクル数を1ms分で割った数だけ`ms_ticks`と覚えておく時点を進める。遅れても始まりがずれず、1ms以上止められて取りこぼした刻みも戻る。刻みを数えている間に次の刻みが来ても、その分は次の割り込みで0になる。始まりの時点はSysTickを始める直前に読むので、刻みはいつも1ms単位の数サイクルあと。M0+（C444）は`SysTick->VAL`で読む別の作りで変えていない
  - 直したあと、同じ負荷で間隔は999〜1001µs、`micros()`が戻ることは無し
  - `release_check/09`に「割り込みを700µs止めてSysTickを遅らせても、`micros()`で測った1000µsが1000〜1050µs」の項目を足した（20回、刻みとの位置をずらして）。直す前のコアでは857〜1558µsでFAIL、直したあとは1011〜1013µsでALL OK（N947）
  - ほかの4ボードでも`09`（この項目を含む）と`01`がALL OK（2026-10-25）。この項目の値はC444が1008〜1013µs、N236が1010〜1012µs、A156が1026〜1029µs、A153が1028〜1030µs。A153・A156が大きいのは、1回に2つ呼ぶ`delayMicroseconds()`がそれぞれ約14µs長く待つため（`01`の測定で10µsが24µs、1000µsが1014〜1015µs）で、`micros()`のずれではない。全ボードの全作例のビルド（fast、144本）とhygieneも通った
- 洗い出しの中で「lwIPの割り込み（CTIMER2）の優先度は設定されておらず既定のまま」と報告したのは誤りだった。`NVIC_SetPriority( CTIMER2_IRQn, 最低 )`がある（READMEにもそう書いてある）。`grep`の出力を`head -5`で切って、その先を見ずに「無い」とした。無いと言う前に検索の結果を最後まで見る

### `release_check/26`: 公式`Ethernet`とW5500（2026-10-25、オプション）

ネットワークの残りの2番目（W5500の確認を`release_check`に）。W5500のモジュールを使う人は多くないと考えて、**オプション扱い**にした（ユーザーが決定）。
- `26_ethernet_w5500_external_module`: どのボードでも同じスケッチ。始めにRSTを1msLOWにしてモジュールをリセットし、`Ethernet.begin(mac, 30000)`（MACは公式の作例の`DE:AD:BE:EF:FE:ED`）。
  ボード側はW5500が見つかるか、リンク、リース、`MACAddress()`、アドレス、`DNSClient`で文字のアドレス（公式には`Ethernet.hostByName()`が無い）。そのあと`25`と同じ口（TCPのエコー5000、UDPのエコーと命令5001）で待つ。
  W5500はソケットが8つなので、受け付けたつなぎっぱなしの接続は5本まで（待ち受け・UDP・ボードからの接続で3つ）
- PC側は`25`の`pc_check.py`をそのまま使う。`STATS`（lwIPの1msの割り込みの最長）に`26`は`-`を返し、スクリプトはSKIPと出す
- **RSTは5ボードとも`D8`にした**（ユーザーの提案）。2026-10-24はN947だけ`D8`、ほかは`D9`だった。`D8`はどのボードでもほかの機能と共用していない（A153ではMikroBusの`MB_TX`と同じピン）
- CI: pushごとのビルド（`compile_examples.sh`）には公式`Ethernet`が無いので、`.github/third_party/repo_sketches.txt`に載せたスケッチはそこから外し、`compile_third_party.sh`（`main`・タグ・手動実行）が5ボードともビルドする（ユーザーが決定）。そこでの失敗は想定外としてCIを落とす
- 5ボードとも、ボード側・PC側ともALL OK（W5500 Lite、Macの「インターネット共有」）。DHCPは4.7秒、pingの平均は0.74〜1.3ms。`delay()`の間のpingと接続の受け付けはW5500が自分でする。`pc_check.py`を変えたあとの`25`（N947）もALL OK（lwIPの割り込みの最長は249µs）
- 配線例の画像（`img/W5500-lite_FRDM-MCXA153.png`、ユーザーがFritzingで描いた）を`release_check`のREADMEと`fritzing/W5500_Lite/README.md`に載せた
- ネットワークの残りの4番目: TUTORIAL（英日）に「2.16. Ethernet」を足した。W5500と公式`Ethernet`で小さなWebサーバー（`A2`の値と起動からの秒数。`A2`はどのボードにもADCがある）と、N947の`MCXEthernet`で変える所。
  載せたスケッチと、`MCXEthernet`に変えたものの両方を、N947で書き込んで`curl`で3回ずつ200を確かめた（W5500は約11ms、`MCXEthernet`は約5ms）。
  下書きに「公式の作例は`Ethernet.init(D10)`を足せば動く」と書いたが、CSの既定は`D10`（このコアの`PIN_SPI_SS`）で、作例はそのまま動く（API_COMPATIBILITYに書いてあった）。直してから載せた

### 通信速度の測定（2026-10-25）

ネットワークの残りの作業（通信速度、MQTTなど、lwIPのメモリ、未対応のものの文書）の1番目。
- `examples/Arduino_compatible_API/test_ethernet_throughput`（スケッチとPC側の`pc_throughput.py`）: N947は`MCXEthernet`、ほかのボードは公式`Ethernet`とW5500（`USE_W5500`を1にするとN947でもW5500）。
  TCPはPC→ボード（5002）とボード→PC（5003、1回の`write()`の大きさを1460・512・64バイト）、UDPはボード→PC（1472バイト×1000）とPC→ボード（PCの最高速、1msに1個、2msに1個）。合否は無い。
  公式`Ethernet`が要るので、`.github/third_party/repo_sketches.txt`に載せた。A153は`sscanf()`・`snprintf()`でフラッシュに入らなかった（6388バイト超過）ので、`strtoul()`と`String`にした（67%）
- N947で測った値（lwIPのメモリの調整の前。Macの「インターネット共有」、100Mbit/s、1MBを3回の中央値）:

| | `MCXEthernet` | W5500（公式`Ethernet` 2.0.2） |
|---|---|---|
| TCP、PC→ボード | 23.3 Mbit/s | 7.4 Mbit/s |
| TCP、ボード→PC、1460バイトの`write()` | 40.5 Mbit/s | 4.3 Mbit/s |
| TCP、ボード→PC、512バイトの`write()` | 41.7 Mbit/s | 5.1 Mbit/s |
| TCP、ボード→PC、64バイトの`write()` | 5.5 Mbit/s | 2.7 Mbit/s |
| UDP、ボード→PC、1472バイト×1000 | 1000個届いた、85 Mbit/s | 1000個届いた、5.5 Mbit/s |
| UDP、PC→ボード、PCの最高速 | 494個 | 505個 |
| UDP、PC→ボード、1msに1個・2msに1個 | 1000個 | 1000個 |
| lwIPの1msの割り込みの最長 | 241µs | - |

- `MCXEthernet`のPC→ボードの23.3 Mbit/sは、受信ウィンドウ（`TCP_WND`＝2×MSS＝2920バイト）を1msに1回（lwIPを回す間隔）空ける速さとちょうど同じ。
  UDPを詰めて送ると半分ほど落ちるのは、受信の記述子が5個（`enet_ethernetif_lpc.c`の`ENET_RXBD_NUM`）で、1msの間にそれを超えて届いた分が落ちるためと見ていた。
  **この見立ては違っていた**: lwIPの統計で見ると、記述子を8個にしたあともドライバで落ちた数（`link.drop`）は0で、落ちていたのは`EthernetUDP`の受信の待ち行列（ソケットごとに4個）だった（下の「lwIPのメモリの調整」）
- 64バイトの`write()`が遅いのは、Nagleを切っていて（W5x00に合わせた）1回の`write()`が1つのセグメントになるため

### MQTT（PubSubClient）を実機で（2026-10-25）

ネットワークの残りの2番目。ブローカーはmosquitto 2.1.2（Homebrew、ユーザーの了承を得て入れた。`brew services`で常駐させず、確認の間だけスクラッチパッドの設定で前面に動かした）、PubSubClient 2.8.0はスクラッチパッドに入れた。
- PubSubClientのEthernetの作例4本（`mqtt_basic`・`mqtt_auth`・`mqtt_publish_in_callback`・`mqtt_reconnect_nonblocking`）を、アドレスだけこのネットワーク（Macの「インターネット共有」、192.168.2.0/24）に替えて、N947のW5500（公式`Ethernet` 2.0.2）と`MCXEthernet`（`#include`を替えただけ）の両方で流した。残りの3本はESP8266用（2本）と、外部の`SRAM.h`が要る`mqtt_stream`
- どちらも4本とも動いた: `mqtt_basic`はMacへ`hello world`、Macからの3件が届き、キープアライブ（15秒）が続く。`mqtt_auth`はパスワード付きのブローカーにつながる。
  `mqtt_publish_in_callback`は1・10・100・200・240バイトが往復し、300バイトは戻らない（PubSubClientのバッファの既定が256バイトで、超えたものは捨てる作り）。
  `mqtt_reconnect_nonblocking`はブローカーを15秒止めて立ち上げ直すと、3〜5秒でつなぎ直して`outTopic`へ送った
- **W5500で`mqtt_auth`が3回のうち1回しかつながらなかった**。表示を足した写しで見ると、つながらない回は送り元のポートが49153で、1回目の`connect()`が約1秒で失敗し（`state()`が`-2`）、2回目の49154で通った。
  公式`Ethernet`は送り元のポートを49152から順に使い、`micros()`で混ぜるのはDHCPの`begin()`のときだけ（`socket.cpp`の`socketPortRand()`）。固定アドレスの`begin(mac, ip)`では起動ごとに49153から始まり、前の起動の接続をブローカーがまだ持っていると、同じポートからの接続が通らない。
  `mqtt_auth`は`setup()`で1回しか試さない。ライブラリと作例の性質で、このコアの不具合ではない（AVRでも同じはず。試してはいない）。`MCXEthernet`は乱数のポートから始まるので起きず、`mqtt_auth`を3回続けて書き込んで3回ともつながった。API_COMPATIBILITYのPubSubClientの行に書いた

### lwIPのメモリの調整（2026-10-25）

ネットワークの残りの3番目。メモの§6-4の「大きさは実機で使用量を見て決める」。
- ライブラリの写しをスクラッチパッドに置き（`--library`で指定すると同梱のものより優先される）、lwIPの統計（`MEM_STATS`・`MEMP_STATS`など）を入れ、統計を返す命令を足した`test_ethernet_throughput`の写しで測った。
  負荷は`pc_throughput.py`と、**8本の接続から同時に1MBずつ送り、ボードは1本ずつしか読まない**形（読まれないデータが接続ごとに受信の窓いっぱいまでヒープにたまる）
- 前の設定（ヒープ22KB、受信の窓2×MSS、送信のバッファ6×MSS）: 普通の測定でヒープの最大は約10KB。7本の同時接続で20,996バイト（7×2,920とほぼ同じ）、**8本でヒープが足りず確保の失敗が684回**。それでも8本とも最後まで届いた（7本は2.5秒、8本は3.5秒）。メモの見込みどおり、止まらずに遅くなる
- 比べた形（RAMはスケッチ全体）:

| 形 | RAM | PC→ボード | ボード→PC | UDPを詰めて送る | 8本の同時接続 |
|---|---|---|---|---|---|
| 前の設定 | 79KB | 23 Mbit/s | 41 Mbit/s | 1000個のうち493個 | 確保の失敗684回、3.5秒 |
| ヒープ32KB | 89KB | 23 | 41 | 495個 | 失敗0、2.8秒 |
| ヒープ56KB、受信の窓4×MSS、受信の記述子8 | 123KB | 35〜44 | 41 | 493個（`link.drop`は0） | 失敗0、1.7秒 |
| 上に、UDPの待ち行列16 | 124KB | 37 | 41〜44 | 1000個 | 失敗0、1.9秒 |
| ヒープ104KB、受信の窓8×MSS、受信の記述子12、待ち行列16 | 186KB | 57 | 40〜43 | 1000個 | 失敗0、1.0秒 |
| ヒープ64KB、受信の窓4×MSS、送信のバッファ12×MSS、受信の記述子8、待ち行列16 | 133KB | 47 | 69〜75 | 1000個 | 失敗0、1.6秒 |

- **送信のバッファを12×MSSにすると、lwIPの1msの割り込みの最長が793µsに伸びた**（それまでは241〜249µs）。測定を1つずつ流して割り込みの最長を読むと、512バイトの`write()`のときが787µs。
  SDKのportは、送信の記述子（`ENET_TXBD_NUM`、5個）が全部ふさがっていると、空くまで`ENET_SendFrame()`を回し続ける（`NO_SYS`ではイベントを待たない）。ACKを受けた1回の割り込みで30個ほどの短いフレームを送ろうとし、5個を超えた分は線の上を流れ終わるのを割り込みの中で待っていた。
  **送信の記述子を32個にすると、どの測定でも280µs以下**（512バイトの`write()`は175µs）に戻り、速さは変わらなかった。送信はpbufをそのまま渡すので、増えるRAMは約1KB
- **最後の形（ヒープ64KB、受信の窓4×MSS、送信のバッファ12×MSS、ENETの受信の記述子8・送信の記述子32、UDPの待ち行列16）にした**（ユーザーが決定。RAMは約79KBから約133KB）。
  `ENET_RXBD_NUM`・`ENET_TXBD_NUM`はSDKのportの中で`#ifndef`なので、`lwipopts.h`で決めた（SDKのファイルには手を入れていない）。`MEMP_NUM_TCP_SEG`は`TCP_SND_QUEUELEN + 4`にした（lwIPは`TCP_SND_QUEUELEN`以上を求める）。待ち行列の数は`EthernetUdp.cpp`の`RX_QUEUE`
- 直したライブラリで: `release_check/25`がボード側・PC側ともALL OK（割り込みの最長200µs）。`pc_throughput.py`はPC→ボード35〜47 Mbit/s（回によって35前後か47前後に分かれる。理由は調べていない）、ボード→PC 69〜72 Mbit/s（64バイトの`write()`は約10）、UDPを詰めて送っても1000個、割り込みの最長278µs。8本の同時接続は1.7秒。
  `compile_examples.sh frdm_mcxn947 full`がexit 0、公式`Ethernet`の作例13本（`#include`を替え、`EthernetUdp.h`の行を消す。CIと同じ）もビルドできた。DHCP・TCPのサーバーとクライアント・UDPのスケッチ（`25`）はフラッシュ約129KB、RAM約133KB

### 対応していないものを文書に（2026-10-25）

ネットワークの残りの4番目。
- TLS（HTTPS、TLSの上のMQTT）・IPv6・Wi-Fi・pingを打つことを、API_COMPATIBILITYのEthernetの節（行を4つ）、`MCXEthernet`のREADME（「Not supported」の節）、TUTORIAL（英日、2.16の終わり）、README（英日、1文）に書いた。
  TLSは、lwIPをTLSの層（`altcp_tls`、mbedTLS）なしで作っていて、W5x00にも無い。`Client`を包むTLSのライブラリは試していない。Wi-Fiはどのボードにも無線が無い。外付けのWi-Fiのモジュールは試していない
- **IPv6のアドレスを渡したときの動きをコードで確かめて、1つ直した**: `EthernetClient::connect()`は整数にして0のアドレスで0を返すので、IPv6（整数にすると0）も断る。一方`EthernetUDP::beginPacket()`は宛先を確かめず、0.0.0.0（IPv6も）やポート0でも1を返していた。
  公式のライブラリは0.0.0.0とポート0で0を返す（`socket.cpp`の`socketStartUDP()`）ので、同じ形にした。`release_check/25`のボード側に、0.0.0.0・ポート0・IPv6への`beginPacket()`と、IPv6への`connect()`が断られる項目を足し、ボード側・PC側ともALL OK（割り込みの最長189µs）

### `print(n, HEX)`を大文字に（2026-10-24）
実機の出力（`PHY ID 0x7 0xc121`、MACの`7c`）で、`Print`が16進を小文字で書いていたのに気づいた。AVRの`Print`は大文字で、`String(n, HEX)`はAVRでも小文字。
ユーザーがAVRと同じ大文字にすると決めた。`Print.cpp`の`%lx`/`%llx`を`%lX`/`%llX`に、2〜36進の数字の表を大文字にした。`String`と`IPAddress`（IPv6はArduinoCore-APIでも小文字）は変えていない。
`release_check/09`に「Print in HEX」の節（`FF`・`DEADBEEF`・`-1L`の`FFFFFFFF`・64ビット・36進の`Z`・`String(255, HEX)`は`ff`のまま）を足し、N947でALL OK。小文字の出力を比べている作例は無かった（`itoa`・`String`のものだけ）。
ArduinoCore-APIと比べて、ほかに2つ違いが残っていた: 10進以外の負の数をAVRは2の補数のまま書く（このコアは2・8・16進以外で`-`と絶対値）、`print(n, 0)`をAVRは1バイトとして`write()`する（このコアは10進）。
2026-10-25に、ユーザーが2つともAVRに合わせると決めた（1.0で動きを固めたあとに変えると破壊的変更になるので）。`_print_num()`・`_print_num64()`は10進以外を符号なしの関数に渡し、4つの関数とも基数`0`で`write()`する。`release_check/09`に6項目を足し、5ボードでALL OK。
同じ日のリリース前の確認で、`release_check/11`の「`String(-5, BIN)`が`-101`」の項目から、`String`にも同じ違いがあると気づいた。ArduinoCore-APIの`String(long, base)`は`ltoa()`で、R4のコアとZephyrのコアの`ltoa()`は10進のときだけ符号を付け、ほかの基数は`unsigned long`のまま書く（手元のソースで確かめた）。ユーザーが0.11.0に入れると決め、`String(long)`・`String(long long)`は10進以外を符号なしの形に渡すようにした（16進・8進は前から`%lx`・`%lo`で2の補数だった）。`09`に3項目、`11`と`test_Serial_BIN_and_write`の項目を32ビットの値にし、`09`・`11`が5ボードでALL OK（C444の`11`は、IDEのデバッグの最中に書き込んだあと2回書き込めず、USBを挿し直して通った）

### 回帰スイープを並列に（2026-10-24）
ユーザーの依頼で、ローカルのスイープを並列にした。入口は`.github/scripts/compile_all_boards.sh`（CIはボードごとに別の機械で流すので使わない）。
- 最初の形: ボードごとに`ARDUINO_BUILD_CACHE_PATH`を分けて5ボードを同時に流し、`compile_examples.sh`はスケッチごとに`--build-path`を作って消した。fullは5ボードとも逐次と同じく全部OK（A153 99・A156 100・N236 99・C444 101・N947 112）だったが、2077秒と1960秒かかり、逐次の約23分より遅かった。負荷は90前後（CPUは10個）
- **遅かったのは`--build-path`のせいだった**: `--build-path`を渡すと、arduino-cliはコアをキャッシュに置かず、スケッチごとにコアを丸ごとビルドし直す（`hello_world`を2回ビルドして、2回とも59ファイル・6秒。渡さなければ2回目は1秒）。third_partyの逐次が約1時間かかっていたのも同じ理由。
  いまは`compile_examples.sh`・`compile_third_party.sh`とも、走らせるごとに自分の作業フォルダーにビルドキャッシュを作り（`ARDUINO_BUILD_CACHE_PATH`、設定されていればそれを使う）、スケッチごとに`sketches/`だけを消す。2本目からは`Using precompiled core`になる（variantの`src/`の19ファイルはコアのキャッシュに入らず、毎回コンパイルされる）。
  作業フォルダーの名前は`.noindex`で終わり、Spotlightに索引を作らせない（最初の形のとき、ビルドを止めたあともSpotlightのプロセスが負荷12ほどを使っていた。`.noindex`がどれだけ効いたかは分けて測っていない）。
  `third_party`はライブラリを1回だけ入れ（`compile_third_party.sh --install-only`）、各ボードは`compile_third_party.sh <board> --no-install`で同じものを使う
- 測り直した（負荷が4を切ってから）: fast×5ボードは並列236秒・逐次475秒。fullは並列633秒（C444 379秒〜N947 633秒）。third_partyは並列665秒（ライブラリを入れる時間は除く）。どれも結果は前と同じ（fullは99・112・100・99・101本、third_partyは5ボードとも「All as expected」）。負荷は平均20〜23で、Spotlightは平均数%
- **ボードをまたぐキュー**（`compile_all_boards.sh <fast|full> --queue N`、ユーザーの案）: ボードごとの並列では、早く終わったボードの分のCPUが最後に空く。全ボードの（ボード, スケッチ）を1本ずつ交互に並べた1つの一覧を、N個のworkerが`mkdir`で取り合って流す（macOSにflockが無いため）。
  キャッシュはボードごとの置き場から、空いているものを`mkdir`のロックで取る。一覧は`compile_examples.sh <board> <mode> --list`で、1本のビルドは`compile_examples.sh <board> one <dir>`で行うので、選び方は1か所のまま（引数が2つのとき＝CIの動きは変えていない）。
  fullは10本ずつで499秒、8本ずつで512秒（結果は同じ）。最後まで、topのCPUの空きは0%（10本ずつの回の平均はuser 73%・sys 25%・idle 2%、負荷は平均57）。
  失敗の報告は、存在しないボード名を混ぜて確かめた（`FAIL: <board>  <path>`が並び、exit 1）

### 1.0で固定することの決定（2026-10-23、作業中）
memoの§2の材料をまとめ、ユーザーが3つともおすすめどおりに決めた（`CLAUDE.md`の「1.0で固定することの決定」）。
インスタンス名は付け替えず、ボードごとの表をAPI_COMPATIBILITYの冒頭に置いた。`endTransmission()`はAVRの0〜5を返すようにし、元のSDKのコードは`Wire.lastStatus()`で読めるようにした。
LPI2CはアドレスとデータのNAKを同じコードで返すので、どちらも`2`。C444はr01libの自前の転送が分けて返すので`2`と`3`。今の値を見ていた作例7本を直した。公開APIの範囲はAPI_COMPATIBILITYの冒頭の「What stays compatible」に書いた

**実機で確かめた（2026-10-25、5ボード）**: 直したのは`release_check`の`01`・`14`・`15`・`24`の4本で、ビルドだけだった値を実機で流した。
- `01`: 5ボードともALL OK
- `14`: 5ボードともALL PASS（N947 77項目、A153 42、A156 76、N236 75、C444 35。C444はターゲット自分自身の項目がSKIP＝Kinetisの制限どおり）。C444とA156の途中のFAILはどちらもジャンパで、hold-lowの項目が`code=2`（普通のNAK）を返したのはD19-D8・D18-D7が効いていなかったため
- `15`: A156でALL OK。最初の10 FAILは`MB_SDA`-`D18`と`MB_SCL`-`D19`の挿し違い（scanのスケッチで`D18`↔`MB_SCL`、`D19`↔`MB_SDA`と読めた）
- `24`: N947との4組（A153・A156・N236・C444）とも、両方のボードがALL OK

### サードパーティのライブラリをCIでビルドする（2026-10-23、作業中。memoの§9の⑨）
`.github/scripts/compile_third_party.sh`と`.github/third_party/`（版を固定したライブラリの一覧と、通らないと分かっている作例の一覧）。fullの段と同じとき（`main`・タグ・手動実行）に流す。
ライブラリは0.7.0と0.10.0で手で確かめた9つと、`SD`（ArduinoJsonの`JsonConfigFile`と`release_check/23`が使う）。N947では公式`Ethernet`の作例を`MCXEthernet`でもビルドする。
通らない作例はBLE（4本）、`Adafruit_ADXL343`が要る1本、ESP8266専用の2本、`SRAM.h`が要る1本と、C444だけ`Serial1`を使う`Adafruit_BusIO`の2本。
ローカルで5ボードとも「All as expected」（A153・A156・N236・C444は74本、N947は公式`Ethernet`の作例を足して87本）。同じ日に全作例の回帰ビルド（111本×5ボード）も通した（`test_enet_bringup_N947`は関数名がSDKの`fsl_phy.h`の型名`mdioWrite`/`mdioRead`とぶつかっていたので`mdio_write`/`mdio_read`に直した）。OneWireはこのコアを知らずに`digitalWrite()`などで動く「フォールバック」になる（memoの§3）

### CIの回帰チェックを速く（2026-10-24）
ユーザーの依頼で、`regression_check.yml`の時間を結果を変えずに縮めた。
- 測ってわかったこと（`a6eb27b`より前のrun）: fastのrunは3.5〜5分で、ジョブごとにビルドキャッシュ（`~/.cache/arduino`）の復元に4〜47秒かかっていた（N947は1.6GB）。
  **このキャッシュは使われていなかった**: checkoutしたソースはキャッシュの`core.a`より新しくなるので、arduino-cliは毎回コアを作り直す（最初のスケッチが17〜27秒）。中身の大半は前のスケッチのビルドが溜まったもの。
  スケッチ1本の中央値はA153 3.7秒・C444 2.9秒・N236 5.7秒・N947 6.5秒。variantの`src/`（18〜22ファイル）はコアのキャッシュに入らず、毎回コンパイルされる
- 変えたこと:
  ① ビルドキャッシュの手順を消した（ツールチェーンのキャッシュは残した）。
  ② third_partyをmatrixの`suite`（`examples`/`third_party`）で別のジョブにした。fullが流れるときだけ`third_party`が加わり、同じジョブで順に流していたのが、別のランナーで同時に流れる。
  ③ 1つのジョブの中でスケッチを並列にビルドする。`.github/scripts/run_builds.sh`（`compile_examples.sh`・`compile_third_party.sh`が読み込む）が`SWEEP_JOBS`本（指定が無ければ1）ずつ流す。
  workerごとにビルドキャッシュを分け、最初の1本だけを先に流してコアを作り、そのキャッシュを複製する（複製したキャッシュでもコアは作り直されない。続く1本が2.3秒、作り直すと6.5秒）。
  出力はスケッチの順に、終わったものから出すので、1本ずつのときと同じ形。CIは`SWEEP_JOBS=$(nproc)`
- ローカル（10コア、4並列）: N947でfast 122→59秒、full 386→174秒、third_party 612→201秒。どれもOK/FAILと警告の数が1本ずつのときと同じ。
  1本の中で警告の順番が入れ替わることはある（arduino-cliがライブラリのファイルを並列にコンパイルするので、1本ずつでも決まらない）。`--list`の出力は5ボード×2段で`a6eb27b`と同じ
- CI（ユーザーの承認で、一時ブランチ`ci-timing-before`＝`a6eb27b`と`ci-timing-after`＝`a6eb27b`＋この変更をpushし、それぞれでworkflow_dispatchも流した。測ったあとブランチは消した）:

  | | 変更前 | 変更後 |
  |---|---|---|
  | push（fast） | 4分50秒（N947のジョブ287秒） | 2分47秒（N947のジョブ163秒） |
  | workflow_dispatch（full＋third_party） | 25分32秒（N947のジョブ1528秒＝full 684秒＋third_party 807秒） | 8分13秒（一番長いのはN236のthird_partyの489秒） |

  判定は前後で一致した: ボードごとのOKの数（A153 165・A156 166・C444 165・N236 165・N947 186）と、FAILの一覧（`expected_failures.txt`のものだけ）
- ③の効き目はCIではローカルより小さい: fastのN947は240→146秒で、最初の1本（コアのビルド）27秒のあとは1本あたり4.1秒（前は6.5秒）。
  1本のビルドの中でもvariantのファイルを並列にコンパイルするので、ランナーのCPU（公開リポジトリの標準は4 vCPU。ログでは確かめていない）が先に埋まる
- 入れなかった案: コアのキャッシュをCIの実行をまたいで効かせる（ファイルの時刻をそろえる。ジョブごとに約20秒だが、古いコアを使っても気づけなくなる）。ボードの一覧をさらにmatrixで分ける（分けたジョブごとに準備とコアのビルドで約40秒増える）。
  variantの`src/`をコアのキャッシュに入れる（スケッチ1本の時間を一番減らせそうだが、コアの構成が変わる。効果は測っていない）
- GitHubに残っている`build-cache-*`のキャッシュ（1つ最大1.6GB）は、使われないまま7日たつと消える

### CIにccacheを入れる（2026-10-25）
ユーザーの依頼で、前の節のあとさらに速くできるかを調べて試した。
- スケッチ1本の内訳（N947の`12_spi_loopback`、`--jobs 1`、コアはキャッシュ済み）: 8.2秒のうち、**variantの22ファイルのコンパイルが6.1秒（74%）**。ライブラリの検出・プロトタイプの生成・スケッチのコンパイルが1.6秒、リンクが0.4秒。
  CIの4 vCPUでは並列のworkerでもCPUが先に埋まるので、スケッチごとに同じvariantをコンパイルし直す分を減らすのが効く
- 入れたもの: ccacheをコンパイラの前に置く。インストールしたコアのコピーにだけ`platform.local.txt`を置き、`compiler.path`を、gcc・g++・c++だけを`ccache`に通すフォルダー（ほかのプログラムはツールチェーンへのsymlink）に向ける。スクリプト・`platform.txt`・フラグは変えない。
  ccacheの中身（`~/.cache/ccache-mcx`、上限500MB）はactions/cacheで持ち越す。キーにrun idを入れて毎回保存し、同じボードと`suite`の最新のもの、無ければ同じボードのものから始める
- ローカル（ccache 4.14）: N947のfull全114個の`.bin`が、ccacheなしとバイト単位で同じだった（成否も同じ）。4並列のCPU時間（user＋sys）は1405秒→600秒（空のキャッシュから）→522秒（2回目）。
  ヒットはすべてdirectモード（`-g3`があるのでccacheはカレントディレクトリもハッシュに入れるが、workerはみな同じディレクトリから動く）
- **Ubuntu 24.04のaptで入るccache 4.9.1は効かなかった**: コンパイルの呼び出しの82%を「Bad compiler arguments」として断り、何もキャッシュしなかった（N947のfastはかえって遅くなった）。
  ccacheの公式リリースのv4.14.1（2026-09-27、ローカルと同じ4.14系）を、GitHubがリリースのファイルに出しているSHA-256で確かめて入れる形にした
- CI（一時ブランチ`ci-timing-ccache`をpushし、workflow_dispatchも流した。測ったあとブランチは消した）:

  | | ccacheなし | ccache（空のキャッシュから） | ccache（2回目） |
  |---|---|---|---|
  | push（fast） | 2分47秒〜3分26秒 | 1分46秒 | 一番長いジョブが86秒 |
  | workflow_dispatch（full＋third_party） | 8分13秒・10分31秒 | 3分56秒 | 一番長いジョブが222秒 |

  ccacheなしは、前の節の測定と、同じ時間帯に流した`0.11.0-dev`の`a519eb8`。判定は共通のスケッチで全部一致した（`a519eb8`はthird_partyにリポジトリの作例が2本多く、どちらもOK）。
  ランナーの速さはばらつく（ccacheなしの同じfullが8分13秒の回と10分31秒の回があった）
- 2回目の効き目は小さい: runの中で最初の数本のあとはヒットするので、空のキャッシュからでも速い。runをまたいで効くのは、主にコアのビルド（約27秒）と最初の数本
- 前の節の「variantの`src/`をコアのキャッシュに入れる」案は、CIのためには要らなくなった（ccacheでほぼ同じ効果が出た）。IDEでのビルドを速くする目的なら別の話として残る
- ccacheのキャッシュは1ジョブ約0.1GBで、runのたびに5〜11個増える。リポジトリのキャッシュの上限（10GB）を超えると、GitHubが使われていないものから消す。ローカルのスイープはccacheを使わない（`.bin`が同じなので、CIとローカルの結果は変わらない）

### リリース前の確認（2026-10-25、macOS）
`CLAUDE.md`のリリース準備チェックリストの1〜7。

- **1. CHANGELOG**: 0.10.0のあとのコミットと`[Unreleased]`を突き合わせ、Highlights（3項目）、Fixed（`millis()`・`micros()`の2件を`Changed`から移した）、抜けていた項目（固定アドレスの`begin()`がリンクを待つこと、W5500のFritzingの部品、Doxygenの範囲、回帰チェックの並列化）を足した。
  タグ`0.10.1`（2026-10-20、Fritzingの部品だけ、パッケージのzipは無し）の節も足した（ユーザーが決定）。日付は`main`へのマージの直前に入れる
- その前に決めたこと（どれもユーザーが決定）: A4/A5の`setPins`とN947の`Wire2`のターゲットモードは0.11.0に入れない。`print()`の10進以外の負の数と基数`0`をAVRに合わせた（上の節）。
  API_COMPATIBILITYのEthernetを「N947は✅、ほかのボードは✅（W5500）」の2行にし、TLS・IPv6・pingを打つこと・Wi-Fiは表の下の注記にした。
  Boards Managerのダウンロードのキャッシュ（`staging/packages/`）について、zipを同じ名前で作り直したら3OSとも消すことを`CLAUDE.md`に書いた（issue #6はこのキャッシュの壊れたファイルと見て返信した）
- **2. 文書の見直し**（Explore agent）: 13件。リンク切れと無いファイルへの参照は0件。直したのは、PIN_MAPPING_C444の`endTransmission()`の値（`80`・`76`を`5`・`4`に）、READMEにW5500で全ボード、MCXEthernetのREADMEの「公式の作例は動かしていない」（12本を動かした）と割り込みの最長（251µsを約200µsに）、
  release_checkのREADMEに0.11.0の単独の作例、TUTORIALにA156のR59・R60とJA版のスケッチのコメント、API_COMPATIBILITYのBusIO（C444で2本を除く）と公式の作例12本とW5500のRST、A156のREADMEの`134`に「0.10.0までの値」、mcxPinStateのREADMEの「both boards」（上流も`f840956`）
- **3. Doxygen**: `Doxyfile`の`INPUT`に`EEPROM`・`Servo`と、`MCXEthernet`の自前の5ファイルを名前で足した（フォルダーごとにすると、取り込んだlwIPとSDKのportが混ざる。最初は`mcx_port/`を外し漏れた）。版を0.11.0に上げてから作り直した（警告0、ページは367から432）。
  `docs/.nojekyll`を足し、`main`の`docs/`をGitHub Pagesで公開する準備をした（設定はマージのあとでユーザーが行う）
- **4. LICENSE**: `MCXEthernet`の`lwipopts.h`は、SDKの`lwip_dhcp`の作例から始め、`#define`の行の35行ほどが元のファイルと同じだった。「自前のコード」から外し、NXPの著作権表示（BSD-3-Clause）をファイルに足した。ELSの乱数の種の手順がSDKの`ELS_PowerDownWakeupInit()`を読んで合わせたものであることも書いた（ユーザーが決定）
- **5. 機械的なチェック**: 版を0.11.0に（`platform.txt`・`Doxyfile`・mcxPinStateの`MCXPINSTATE_VERIFIED_AGAINST`、上流は`4f63dce`。`arduino_io.h`と`pin_registry`は0.10.0から変わっていない）。自前のコードの`TODO`/`FIXME`/`XXX`と、文書の古い言い方は0件。`--release`のhygieneは`changelog-heading`と`package-index-entry`の2つだけがFAIL（どちらもこの段階では正しい）
- **6. 回帰コンパイル**（`compile_all_boards.sh full --queue 10`と`third_party`）: fullはA153 99本・N947 114本・A156 100本・N236 99本・C444 101本で失敗0（560秒）。third_partyは5ボードとも「All as expected」（674秒）
- **7. 実機**（5ボード、macOS）: `release_check`の全部の番号が問題なし。
  - `01`・`09`・`14`・`15`・`24`はこの日の早い時間（`endTransmission()`の確認、`print()`の変更の確認）。`26`（オプション）も同じ日にALL OK
  - `02`はユーザーが目で見て問題なし。シリアルのGPIOの切り替えの速さは`advanced_sdk_tuning.md`の表と同じ（C444は0.300MHz・24.97倍で、表の0.302MHz・24.81倍とほぼ同じ）
  - `03`はSW2で3回、`detachInterrupt()`の後は数えず、LOWの長押しで数十万〜百万回。A153は1回目に時間切れになった。A153だけSW2とSW3の位置がほかのボードと逆で、SW3を押していた（ユーザーの指摘。`03`とPIN_MAPPING_A153に注意を書いた）
  - `04`はCONFLICT・MISMATCHなし、`05`はユーザーがロジアナでI2Cの信号を確認、`06`は2回ともALL OK（2回目で書き込みをまたいだ保持も）、`07`は1000回でfailures 0、`08`はALL OK
  - `11`・`12`・`13`はALL OK。流し直したのは3件で、C444の`11`（D2-D3のジャンパ。D2はHIGHを出しD3に届かない形）、A156の`12`（`MB_MOSI`-`MB_MISO`のジャンパ）、A156の`13`（2回続けて`No connection to chip's debug port`で書き込めず、USBを挿し直して通った）。同じ頃にC444がUSBから消え、挿し直して戻った（原因は調べていない）
  - `21`は5ボードとも約60〜97秒でWARNINGなし（N236とC444はN947のオンボードのP3T1755を借りた）。N947の`Wire2`は毎回`2`（AVRの値のNAK）
  - `22`・`23`はユーザーがIDEで5ボードとも確認して問題なし
  - `25`はボード側・PC側ともALL OK（lwIPの1msの割り込みの最長は193µs）
  - IDEで5枚をつないだままの書き込みとデバッグ（各ボード）も、ユーザーが確認して問題なし
- **実機の確認を並行に**: 自動で判定が出るもの（`07`・`13`・`21`）は、書き込みだけを1枚ずつ順に行い、シリアルの記録は書き込みの前に始めて、判定を待たずに次のボードへ進んだ。
  `07`は1枚ずつだと約30分のところ約10分。記録には、書き込む前に動いていたスケッチの出力も入るので、判定はそのスケッチの見出しのあとの出力だけで行う

### リリース（2026-10-25）
- CHANGELOGを`[0.11.0] - 2026-10-25`にし、`package-index-entry`のチェックを回帰チェックの`--release`から`update_package_index.yml`の`--package-index`に移した（ユーザーが決定。0.8.0から、`main`とタグのpushで毎回、問題が無いのにFAILしていた）。`2f8761d`
- `0.11.0-dev`のCIが通ってから、`main`を`366630e`（0.10.1）から`2f8761d`へfast-forward（42コミット）。`main`の回帰チェック（full＋third_party、hygieneは`--release`）が11ジョブとも通った。`main`のhygieneが緑になったのは0.8.0以降で初めて
- タグ`0.11.0`（`2f8761d`、軽量タグ）と`gh release create 0.11.0`（Latest）。zipは`git archive --format=zip --prefix=mcx/ 2f8761d:hardware/nxp/mcx`で、SHA-256 `61a01912d0404551bc0943c4340625e5b2954922afb9c51640712bedf12b7ee3`、12458855 bytes（735項目）。GitHubから取り直して一致。ノートはCHANGELOGの0.11.0の節で、相対リンク5つはタグの絶対URLにした
- タグの回帰チェックは通った。タグの`update_package_index.yml`は、detached HEADで最後のpushができない既知の失敗
- `staging-0.11.0`（`cd46d55`、0.11.0のエントリを末尾に追加）で、ユーザーがmacOS・Windows・Linuxのインストールと動作を確かめて問題なし。`main`を`cd46d55`へfast-forwardし、`update_package_index.yml`を`main`に対して流した（値が同じなので書き換えもコミットも無し）
- ユーザーがリリースの画像（`img/release-0.11.0.jpg`）を足した。手元の作業ツリーが`staging-0.11.0`にいたので、コミット（`29d5b37`）は`staging-0.11.0`に入り、`main`には無かった。`main`を`29d5b37`へfast-forwardしてから、ノートのHighlightsの後に画像を入れた
- 本番の`main`のURLからも、ユーザーが3OSでインストールと動作を確かめて問題なし
- GitHub Pagesを有効にした（ユーザー。`main`の`/docs`）。`https://teddokano.github.io/mcx-arduino-core/api/`が0.11.0で出て、`_`で始まるページも開ける
- `0.12.0-dev`を`main`の`29d5b37`から切った。IDE用のsymlinkは`0.12.0-dev`に付け替えた

### この版で踏んだこと
- **コミットのハッシュを出力を見ずに書いた**: `37df4bc`を`b6f4d68`と報告し、pushのときに気づいて訂正した。報告するハッシュはコマンドの出力から取る
- **ビルドが裏で回っている間に、そのビルドが使うコアを編集した**: ⑨のローカルのスイープの最中に`arduino_i2c.h`へ`lastStatus()`を足し、変数を足すまでの間にビルドが重なって、N947の`Adafruit_BusIO`の`spi_registers`が1本だけ落ちた。スイープの間はコアと作例を編集しない
- **ビルドの終わりを`pgrep -f`で待ったら、待つループが自分自身のコマンド行にマッチして終わらなかった**（CIの高速化の確認で）。ループを止めて片付けた。終わりを待つときは、プロセスの名前ではなく、出力ファイルの結果の行を見る
- **空のログ同士を比べて「一致」と出した**（ccacheの確認で）: CIのログを`gh`でリポジトリの外から取ろうとして失敗し、0バイトのファイル同士の`diff`が一致した。OKの行が1つも出ないことで気づいて取り直した。比べる前に、両方に中身があることを確かめる
- **`07`の途中で記録を付け替えたら、A153の判定を取り損ねた**: 1枚ずつの流し方を並行に切り替えるとき、A153の新しい記録に行が届いているかを確かめずに古い記録を止めた。A153はその間に最後の集計を出し終えて止まっていて、新しい記録は0バイトだった。A153だけ流し直した（約6分）。記録を付け替えるときは、新しい記録に行が届いてから古いほうを止める
- **並行の初回で、前のスケッチの出力を判定に含めかけた**: 書き込む前に記録を始めたので、N947・N236の`13`の記録の頭に、まだ動いていた`12`のFAILが入った。末尾の判定は`13`のものだったが、スクリプトを直し、見出しのあとの出力だけで判定するようにした

## v0.12.0（`0.12.0-dev` ブランチ、2026-10-25に`main`の`29d5b37`から切った。2026-11-01にリリース）

### llms.txt（2026-10-26、ユーザーが決定）
- `docs/llms.txt`を足した（llmstxt.orgの形。Pagesで`https://teddokano.github.io/mcx-arduino-core/llms.txt`）。冒頭に、スケッチを書く前に知っておくこと（Boards ManagerのURLとFQBN、AVRではないこと、`Wire1`などのインスタンス名がボードで違うこと、PWM・ADCのピン、各ボードのEthernet、同梱の`Servo`・`EEPROM`）、続けてDocs・同梱ライブラリ・Optionalのリンク。リンクは`main`のraw（Markdownをそのまま読める）とPagesの絶対URL
- 入れなかったもの: DEVELOPMENT_LOG・CLAUDE.md・memo（開発の記録）、llms-full.txt（生成したものをgitに置くとずれる。要るならリリースのときにスクリプトで作る）、版の番号（古くなる所を作らない）
- READMEとREADME.jaからリンクした。hygieneに`llms-links`を足した（リンクが追跡下のファイルを指すこと、`PIN_MAPPING_*.md`が全部載っていること。わざと壊して3件のFAILが出ることを確かめた）。チェックリストの2（文書の監査）に、冒頭の内容がその版と合っているかを見ることを足した

### MsTimer2とTimerOne（2026-10-27、ユーザーが決定）
- UNO R3にはタイマーのAPIが無いので、よく使われるMsTimer2とTimerOneと同じAPIのライブラリを同梱した（自前で書いた。MsTimer2は手元のコピー、TimerOneはGitHubのソースで動きを確かめた）。TimerOneのPWMの関数は入れない（ユーザーが決定）
- MsTimer2はSysTickの1msの割り込みから（コアに`systick_hook`）。TimerOneはMCXが`CTIMER1`、C444がPITのチャネル1。割り込みはいちばん低い優先度（Serialの送信がバッファいっぱいで割り込みを待つため）
- **C444のPIT**: SDKの`PIT_Init()`が全チャネルの`TEN`・`TIE`を消すので、`tone()`とTimerOneの後から始めたほうが、もう一方を止めるところだった。チャネルに触らない`pit_module_init()`をコアに置き、`PIT_IRQHandler()`は`TIE`の立っているチャネルだけを見る（外している間のTimerOneのフラグを残すため）
- **TimerOneのクロック**: 最初は`tone()`と同じFRO12Mにしたところ、A156で10msの100周期が`micros()`で994761µs（−0.52%、A153は+0.04%）。コアのクロックと別の発振器なので、コアと同じ`FRO_HF`（N947・N236ではPLL0の元のFIRC 48MHz）を12MHzに分周する形にした（ユーザーが決定）。A153・A156とも1000000µsになった
- 本物のMsTimer2（`architectures=*`）をユーザーのライブラリに置いても、arduino-cliは同梱のほう（`architectures=mcx`）を選んだ。本物のTimerOneは`architectures=avr,esp32`
- `test_MsTimer2_TimerOne`と`release_check/09`（項目を足した）がA153・A156でALL OK
- N947・N236もALL OK。C444は「`initialize(1000)`: 0.5秒で498〜502回」だけFAIL（504回、間隔は全部1000µs）。`delay(500)`のほうが長かった: 別のスケッチで`micros()`で測ると、SysTickだけで501.2ms、TimerOneの1kHzで502.5ms、10kHzで514.1ms（N947はどれも500.005ms）。C444はサイクルカウンタが無く、`SDK_DelayAtLeastUs()`が自分のループを数えるので、割り込みの時間が上に足される
- C444の`delay()`を、`delayMicroseconds()`と同じくSysTickのカウンタを1msずつ数える形に直した（ユーザーが決定）。3つとも500.005ms。C444で`01`・`06`・`07`（1000回のリセットで失敗0）・`08`・`09`・`test_MsTimer2_TimerOne`がALL OK
- 気づいたこと（調べていない）: C444の`delayMicroseconds(50000)`は`micros()`で50084µs、N947は50023µs。直す前と同じ値
- 途中で、前のキャプチャの`cat`が残っていて、C444のポートを2つのプロセスが読み合い、出力が欠けた（`pkill -f 'exec cat'`は、`sh`が`cat`に置き換わったあとのプロセスに当たらなかった）。プロセスの番号で止めて流し直した

### r01libの`Ticker`と名前の衝突（2026-10-27、ユーザーが決定）
- ユーザーがチャットでの検討（MsTimer2で複数の周期、mbedの`Ticker`相当）を`memo/arduino_ticker_study.md`に置いた。その§4の`class Ticker`と使用例を1本のスケッチにすると、A153で`redefinition of 'class Ticker'`、C444では通った。`Arduino.h`→`r01lib.h`→`Ticker.h`で、r01libの`Ticker`がどのスケッチからも見えていたため（C444ではr01libの`Ticker`を外してある）
- `r01lib.h`から`Ticker.h`を外し、r01libの`Ticker`を使う唯一の作例`r01lib_I3C_demo`に`#include <Ticker.h>`を足した。`release_check/09`に、自分の`class Ticker`を定義して動かす節を足した（毎pushのfastのビルドに入る）
- 09、`r01lib_I3C_demo`、メモのスケッチが5ボードでビルドできる（メモのスケッチは`--t->remain`に`-Wvolatile`の警告が1つ）
- 複数のインスタンスを持てる`Ticker`を同梱する案（ESP32の`Ticker`のAPIなど）は、sstaubのTicker（`loop()`で回す形でAPIが違う）を入れた人のスケッチで同梱のほうが選ばれて壊れるので、名前の扱いを決めるまで入れない

### `r01lib_I3C_demo`が途中で止まる（2026-10-28、直し方はユーザーが決定）
- ユーザーの報告: N947（I3CのP3T1755が3台（`0x1A`・`0x2B`・`0x3C`）と、I2CのLM75（`0x4F`）が同じバス）で、温度の行が数秒〜数分出たあと止まり、LEDの点滅だけが続く。IBIを出すと止まりやすい
- 止まったボードにLinkServerの`gdbserver --attach`でつなぎ、止めずに`DWT_PCSR`（`0xE000101C`）でPCを、`ICSR`とI3C1のレジスタを読んだ（attachでは汎用レジスタは読めない）。PCはいつも`I3C1_IRQHandler`→`I3C_MasterTransferHandleIRQ()`の中、`ICSR`=`0x0440F870`（実行中はI3C1）、`MSTATUS`=`0x1800`（IDLEで`RXPEND`）、`MDATACTRL`=`0x01000030`（受信FIFOに1バイト）、`MINTMASKED`=`0x800`、SDKのhandleは空き。SysTickは待たされたまま、UTICK（LEDの`Ticker`）だけが割り込みの合間に動いていた
- **0.12.0の変更ではない**: 0.11.0のタグのコアと今のコアを同じパスに置いてデモをビルドすると、大きさが違う関数は`SysTick_Handler`（`systick_hook`の分の16バイト）だけ。0.11.0のコアの版も同じN947で約6分半で同じ状態で止まった。それまでの展示会・ハンズオンで出なかったのは、センサーが1台でIBIもバスのやりとりも少なかったからと見ている（確かめてはいない）
- FIFOの1バイトをデバッガで読み出すと割り込みが鳴り止み、デモはリセットなしで続きを出し始めた。残っていた値は、2回とも`0x1A`の温度の下位バイトと同じ（`0x10`と`0xA0`）
- コアの写し（スクラッチパッド）の`i3c.cpp`に、転送の前後・割り込みの入口・コールバックをRAMの輪のバッファに残す仕掛けを入れて流した: `0x1A`のIBIを普通に受け取った次の`loop()`で、`0x1A`の温度を読む2バイトの読み出しがエラーなしで正しい値（`1A A0`）を返したのに、受信FIFOに`0xA0`がもう1バイト残った。`I3C_MasterTransferBlocking()`は最後に`I3C_MasterClearFlagsAndEnableIRQ()`でFIFOを見ずに`RXPEND`を含めて割り込みを戻し（スタックに積まれた戻り先が`fsl_i3c.c:1997`）、`I3C_RunTransferStateMachine()`はhandleが空きだと何も読まずに戻るので、レベルの`RXPEND`で割り込みが入り続けた。バスに3バイト目が出たのか、コントローラーが同じバイトを2回入れたのかは調べていない（ロジックアナライザーで見れば分かる）
- **直し方**（コア同梱のr01libの`i3c.cpp`だけ。SDKと上流は変えない）: `I3C_MasterTransferCreateHandle()`のあとで、SDKの`s_i3cMasterIsr`（`fsl_i3c.h`で公開）を`master_irq_handler()`に替えた。SDKの`I3C_MasterTransferHandleIRQ()`を呼んだあと、handleが空き・`RXPEND`の割り込みが有効・受信FIFOにデータあり、の3つがそろったら`FLUSHFB`で空ける。待ち合わせ型の転送の間はSDKが`RXPEND`を止めているので、転送中のデータは捨てない
- 確認（N947）: 直した版のデモが15分止まらず、IBIを90回受け取った（このときは余分なバイト自体が一度も起きず、数えた`FLUSHFB`は0回）。そこで、3バイトの読み出しを始めて2バイトだけ読んでSTOPし、`RXPEND`を有効にしてFIFOに1バイト残すスケッチ（スクラッチパッドだけ）で、20回とも`loop()`が続き、5ms後にFIFOが空で、続く読み出しも正しかった。同じスケッチで割り込みの処理をSDKのものに戻すと、1回目で同じ状態（`ICSR`=`0x0440F870`、`MSTATUS`=`0x1800`、FIFOに1バイト）で止まった。I3Cの作例2本が5ボードでビルドできる。A153・A156・N236の実機では流していない
- **確認のスケッチをリポジトリに入れた**（2026-10-28、ユーザーが決定）: `examples/Arduino_incompatible_API/test_r01lib_I3C_rx_leftover`。上のスクラッチパッドのスケッチを、ボードごとにI3Cのインスタンス（A153・A156は`I3C0`、N947・N236は`I3C1`）を選ぶ形にしたもの。配線なし（N236はD18/D19に外付けのI3Cセンサー）、C444はI3Cが無いと出すだけ。直した処理が外れると見出しの行のあと何も出ずに止まるので、最後の`ALL OK`が出なければ失敗。デモでは余分なバイトがたまにしか起きず、直したかどうかを確かめられなかったため。5ボードでビルドでき、N947の実機で`ALL OK`（20回とも1バイト残り、5ms後に空、続く読み出しも正しい）。**A153・A156・N236の実機での確認は、基板の準備ができたときに行う**（2026-10-28、ユーザーが決定）

### A4/A5の`Wire.setPins()`と`WIRE_HAS_END`（2026-10-30、作りはユーザーが決定）
- 0.12.0の範囲として選んでもらった（2026-10-25）うちの1つ目。memoの§5の論点を、おすすめのとおりに決めてもらった: 受け付けるのは元のピンの組とA4/A5だけ、ペリフェラルが空いていればどのインスタンスでも移れる、ぶつかったら`setPins()`は`false`・`begin()`はpanic、判定用のマクロは入れない、`TwoWire`のコンストラクタは今のまま
- 調べたこと: r01libの`i2c.cpp`は、A156（`LPI2C1`、ALT2）とC444（`I2C1`、ALT2）ではA4/A5をもう受け付けていて、N236だけが無かった。N236の`P4_12`/`P4_13`は`FC2_P0`/`FC2_P1`のALT2（Zephyrの`MCXN236VDF-pinctrl.h`）で、`Wire1`の`P4_0`/`P4_1`と同じ`LPI2C2`。r01libのN236の分岐にA4/A5を足した（コア同梱のr01libだけ）
- A4/A5の基板上のプルアップ（回路図のヘッダーのページ）: A156は無し、N236はR298・R299（4.7kΩ）が未実装、C444はR26・R27（4.7kΩ）。どのボードの`pin_mux.c`も、起動時にD18/D19やMikroBusのI2Cのピンを周辺機能にしない
- 作り: `setPins()`はスケッチのピン名を`arduino_pin_raw()`（`arduino_io.cpp`に足した）で生の値にする。`arduino_i2c.cpp`の`s_wire_pins[]`がピンの組とペリフェラルの名前の対応、`s_wires[]`が作られた`TwoWire`（コンストラクタが登録）で、`begin()`は同じペリフェラルを動かしている別の`TwoWire`があればpanicする（`Wire1: begin() on LPI2C2, which Wire is running (setPins()). Call Wire.end() first`の形）。
  `end()`はピンをI2CのALTのまま残すので、`setPins()`で移るときに元のピンをGPIOの入力に戻す（`release_pads()`）。戻すのは、`begin()`のときに記録したALTのままのピンだけ（その後に`pinMode()`で取られたピンには触らない）
- **C444の`Wire1`は移れないようにした**（作っている途中で分かった）: `Wire1`の元のピン`PTE25`/`PTE24`にはArduinoのピン番号が無いので、A4/A5へ移ると`setPins()`で戻せない。提案のときの決まり（「どのインスタンスでも」）とボードごとの表（C444は`Wire`だけ）が食い違っていたのを、表のほうに合わせた
- `WIRE_HAS_END`: 手元のArduinoCore-avr 1.8.8の`Wire.h`は`#define WIRE_HAS_END 1`を持ち、このコアは`end()`があるのに定義していなかった（ユーザーが決定して足した）。同じ`Wire.h`に`WIRE_HAS_TIMEOUT`は無かった（このコアの`arduino_i2c.h`は「ArduinoCore-avrと同じ」と書いている。どこから来た名前かは調べていない）
- 確認: `release_check/16_wire_setpins_A4A5`を足した。A156・N236はA4-D18・A5-D19（最初は`MB_SDA`-D18・`MB_SCL`-D19も足した4本で、D18/D19に2本ずつ挿すのでブレッドボードが要った。ユーザーの指摘で2本にし、ターゲットモードは`Wire1`をA4/A5へ移して`Wire`（D18/D19）と組む形にした。N236の加速度センサーはMikroBus側なので、`Wire1`を戻してから読む）、C444はA5-D8・A4-D7（D18/D19のポートEにはピン割り込みが無い）、A153・N947は配線なし。A5につないだGPIOでSCLの立ち下がりを10kHzで数え、そのGPIOでSCLを押さえて`setWireTimeout()`が効くことを見て、ピンのPCRを読んで元のピンがGPIOに戻ったことを見る（コアの内部の関数を2つ使う）。5ボードで`--warnings all`のビルドが通る。**実機はまだ**
- **mcxPinStateも直した**（2026-10-30、ユーザーが決定）: `Wire`の行（`KNOWN_INSTANCES`）は期待するピンをD18/D19などに決め打ちしていて、`Wire`をA4/A5へ移すと「`begin()`していない」と出た。コアの`TwoWire`に内部用の`raw_sda()`/`raw_scl()`を足し、ライブラリの`wire_pins()`がそれを呼ぶ。呼べるかどうかはテンプレート（`decltype( w.raw_sda(), void() )`）で決め、古いコア（`raw_sda()`の無い0.11.0まで）では表のピンのままにする。コアの版の番号で分けなかったのは、開発中の`platform.txt`がまだ0.11.0で、`0.12.0-dev`では効かないため。テンプレートの両方の場合を`arm-none-eabi-g++ -std=gnu++17`で確かめ、`04`と`16`が5ボードで警告なしにビルドできる。同梱のコピーと上流の両方を直し、上流はまだコミットしていない
- **実機（2026-10-30、A156・C444）**: A156の1回目は6件FAIL。(1) 元のピンがGPIOに戻っていなかった: r01libの`DigitalInOut`のコンストラクタはC444でしかピンをGPIOのALTにしない（MCXはリセット直後がGPIOなので省いている）。`release_pads()`で`pin_mux( kPORT_MuxAsGpio )`も呼ぶよう直した（`pinMode()`と同じ。入力バッファも入る）。C444はこの項目が通っていた。(2) スケッチの誤り: 転送の前からSCLを押さえると、LPI2Cはバスを使用中と見てすぐに`4`を返す（`14`で確かめてある動き。C444は始めてから`5`でタイムアウト）。`14`と同じ判定に直した。直したあとA156はALL OK（A4/A5からSCLの立ち下がり10回、P3T1755、`Wire1`をA4/A5へ移して`Wire`（D18/D19）と両方向にターゲット、`4`を4µs）。
  C444の1回目は2件FAIL（D8でSCLの立ち下がりが0回、押さえても普通にNAK）で、配線がA5-D8・A4-D7になっていなかった。ユーザーが直してALL OK（立ち下がり10回、`5`を25.4ms）。
  mcxPinStateの一覧（スクラッチのスケッチ）: `Wire`を移すと、`Wire`の行がA156で`P1_12, P1_13`、C444で`PTC2, PTC1`を示し、D18/D19は持ち主なし・GPIOのALT・プルなしに戻った。CONFLICT・MISMATCHなし
- **実機（2026-10-30、N236）で見つけた不具合**: `Wire1`が`end()`でMikroBusのピン（`P4_0`/`P4_1`）をLPI2C2のALTのまま残し、そのあと`Wire`がA4/A5から同じLPI2C2で`begin()`すると、LPI2C2が両方の組のピンを駆動していた（A4/A5から、ジャンパでつないでいない加速度センサーが読めた。スケッチがこれを「OK」としていたのも誤り）。`start()`で、同じペリフェラルを別のピンで使っていた`TwoWire`の残したピンを`release_pads()`でGPIOに戻すよう直し、スケッチは「MikroBusのピンがGPIOに戻り、加速度センサーに届かない」を見る形にした。直したあと、この2項目はOK
- N236の残りの6件のFAIL（D19で立ち下がりが4回、ターゲットが両方向とも失敗）は、ジャンパがA4-D19・A5-D18に入れ替わっていた（アドレス`0x50`のSDAの立ち下がりがちょうど4回）。ユーザーが直してALL OK。mcxPinStateの一覧も`Wire`の行が`P4_12, P4_13`を示した。`start()`を直したあとのコアでA156・C444も流し直してALL OK
- A153・N947（配線なし）も`16`がALL OK（`false`の場合だけ）。mcxPinStateの一覧も、`Wire`の行がA153で`P1_8, P1_9`、N947で`P4_0, P4_1`のまま（`setPins(A4, A5)`は`false`）。これで5ボードとも`16`とmcxPinStateの確認が済んだ

### C444の`delayMicroseconds(50000)`が50084µsだった件（2026-10-30、測ると決めたのはユーザー）
- 2026-10-27に「C444の`delayMicroseconds(50000)`は`micros()`で50084µs、N947は50023µs」と気づいて調べていなかった件を、今のコアで測り直した（スクラッチのスケッチ、配線なし、各50回）
- C444: 0µsで3〜8、10µsで14〜18、100µsで104〜107、1000µsで1003〜1008、16383µsで16387〜16390、50000µsで50003〜50005。N947もほぼ同じ（50000µsで50004〜50007）。TimerOneを1kHz・10kHzで動かしても、両方とも50004〜50007で変わらない。`delay(50)`は両方とも50004〜50007
- **50084µsは再現しなかった**。今は長さによらず約4µsが乗るだけ（呼び出しと`micros()`の分）で、割合のずれは無い（`delayMicroseconds()`と`micros()`は同じSysTickを数え、48MHzで1µsが48カウントちょうどなので、仕組みの上でも起きにくい）。2026-10-27にどの条件で測ったかの記録が無いので、なぜ84µsだったかは分からない
- 途中で、C444への書き込みが1回だけ「Multiple probes detected」で失敗した（3枚つないだまま、`-p`を付けて）。そのまま流し直したら通った。原因は調べていない

### `Servo`のPWMの無いピン（2026-10-30、作りとタイマーはユーザーが決定）
- 0.10.0の`Servo`はPWMのピンだけで、ほかのピンの`attach()`はpanicだった（memoの§7-1）。0.12.0の範囲に入れ、AVRと同じタイマーの割り込みでどのピンでも動くようにした。PWMのピンは今までどおりハードウェアのPWM（ユーザーが決定）
- タイマー: memoの§7-2（2026-10-14）は`CTIMER1`だったが、TimerOneが使うことになったので、A153・A156・N236が`CTIMER2`、N947が`CTIMER3`、C444が`TPM2`（ユーザーが決定）。C444のPITは2チャネルとも使用中（`tone()`とTimerOne）、LPTMR0は`release_check/07`が測りに使う。C444のRM（29.5.8.2）で、比較モードの`CnV`は書いた次のカウントで効くことを確かめた（PWMのモードは周期の終わりまで待つ）
- 作り: 1つのタイマーをフリーランにし、一致の割り込みで、今のサーボのピンを下げ、次の有効なサーボのピンを上げ、次の一致を「前の一致＋パルス幅」に置く。最後のあとは、その周期の始まり＋20ms（過ぎていれば10µs後）。置いた一致がもう過ぎているか近すぎれば10µs後に置き直す（CTIMERは一周が6分なので、逃すと止まって見える）。ピンは`pinMode(OUTPUT)`のあと`digitalPinToPort()`の`PSOR`/`PCOR`を割り込みから書く。`MAX_SERVOS`は12（ユーザーが決定）
- 確認は`release_check/13`に足した（ユーザーが決定。配線は増やさない）。D2・D4にサーボ、D3・D5でピンの割り込みと`micros()`でエッジを記録して、幅・周期・順番・`detach()`・もう一度`attach()`を見る。shiftInの節でD5を出力にしているので、先に入力へ戻す（D4の出力とぶつかる）
- 1回目: A153はALL OK、N947は「D2のパルスの終わりにD4のパルスが続く」がFAIL（0 of 4）。判定の誤りで、D3とD5の割り込みが別なので、エッジが時刻の順に並ばず、1つ前の周期の立ち下がりと比べていた。時刻のいちばん近い立ち下がりと比べる形に直した（差はN947で1µs、A153で3µs、C444で7µs）
- C444では幅が一律に約9µs長く測れた。サーボの割り込みの中で`us_to_ticks()`の割り算（M0+はソフトウェア）をしていて、ピンを下げたあとの処理が長く、D3の割り込みがそれを待つため。換算を`hw_init()`の後で1回だけにして約5µsになった
- C444のロジアナ（Logic 2のMCP、Logic16、25 MS/s）: 1000/2000/1500µs（D2・D4・D7）に対し998.9〜999.0/1998.0/1498.3〜1498.4µs、周期19985.3〜19986.5µs、前のパルスの終わりから次の始まりまで0.52〜0.56µs。幅と周期が同じ0.07%短いのはIRC48Mとロジアナの時計の差（`micros()`では20000µs）で、`13`の+5µsは測り方によるものと分かった
- MCPは、セッションの開始時に`ECONNREFUSED`だった（Logic 2が自動化APIの10430番だけ受け付けていて、MCPの10530番は無効だった）。ユーザーがLogic 2側で有効にしてから使えた。Logic16は`digitalThresholdVolts`に3.3も1.8も受け付けなかったので、指定せずに記録した。ジャンパを挿したピンにはロジアナを並べられない
- C444の`13`の`shiftOut()`の項目が2回FAILした（`captured`が`0xFF`と`0x00`）。D8-D9のジャンパがつながっていなかった。挿し直してALL OK
- **5ボードとも`13`がALL OK**（2026-10-30）。`Sweep`と`13`は5ボードで`--warnings all`の警告なしにビルドできる

### `mcxTicker`（2026-10-30、APIなどはユーザーが決定）
- 複数のインスタンスを持てる`Ticker`を同梱した。名前は`mcxTicker`（2026-10-30にユーザーが決定）。APIはESP32・ESP8266のコアの`Ticker`の形、時間の元はSysTickで1ms単位、関数は関数ポインタと引数1つ、確認は`release_check/09`と`test_mcxTicker`（いずれもユーザーが決定。比べた案はmbedの形、専用のハードウェアタイマーでµs単位、`std::function`）
- SysTickのフックは1つ（MsTimer2の）だったので、2つ目の`systick_ticker_hook`をコアに足した。作りは`memo/arduino_ticker_study.md`の§4やMsTimer2の作例`MultipleTickers`と同じ連結リストで、関数の中からの`attach()`・`detach()`に備えて、次の要素を呼ぶ前に読み、1回のSysTickで同じオブジェクトを2回扱わないよう通し番号を持たせた
- ESPの形の`template<typename TArg> attach(float, void (*)(TArg), TArg)`のままだと、`toggle(int)`に`RED`（列挙型）を渡すと推論がぶつかってビルドが止まるので、最後の引数を推論に使わない形にした
- 最初の呼び出しの時刻: `loop()`からの`attach()`は、次のSysTickまで1ms未満なので数えを1つ多くし、「少なくとも指定の時間」にした。関数の中から（SysTickの割り込みの中、`IPSR`が15）はちょうどの時間
- `test_mcxTicker`と`09`が5ボードでALL OK（2026-10-30）。最初の呼び出しは`attach_ms(10)`の10.4〜10.9ms後、`once_ms(30)`の30.3〜30.9ms後。10msの100周期は`micros()`で999999〜1000000µs。3つの`mcxTicker`とMsTimer2を一緒に動かすと、間隔のぶれはMCXで±3µs、C444で±12µs（同じ1msに呼ぶ関数が重なり、M0+で順に回すため）

### I3Cの受信FIFOの修正の実機確認と、N236のI3C1のクロック（2026-10-30、直し方はユーザーが決定）
- `test_r01lib_I3C_rx_leftover`をA153・A156で流してALL OK（配線なし、オンボードのP3T1755。20回とも1バイト残り、5ms後に空、続く読み出しも正しい）
- N236はオンボードにI3Cのデバイスが無く、r01libの`I3C`はN236で一度も流していなかった。`release_check/21`と同じく、N947のオンボードのP3T1755をつないだ（N236のD18-N947の`MB_RX`、D19-`MB_TX`、GND-GND、N947は`hello_world`。21はN236の`MB_SDA`/`MB_SCL`（`Wire1`）につなぐが、I3C1はD18/D19にしか出ない）。DAAが1台も見つけなかった
- 切り分け: 同じ配線で、N236の`Wire`（D18/D19のI2C）は`0x48`を見つけて温度も読めた。診断のスケッチ（スクラッチパッドだけ）で、ピン（`P1_16`/`P1_17`、ALT10、PCRは`0x1A00`）とI3C1のクロック（PLL0の12分周の12.5MHz）は設定どおり、`RSTDAA`は通り（初回の`ccc_broadcast()`は2MHzで送る）、`I3C_MasterProcessDAA()`はstatus 0で0台、そのあと`MSTATUS`=`3F001043`（STATEがDAAのまま、NACKED）でSDAがLOWのまま。同じI3C1をI2Cモードにすると`0x48`を読めた。`MCONFIG`は`E1010009`（PPBAUD=0、ODBAUD=1）
- 原因: N236のI3C1のクロックが12.5MHz（`mcu.cpp`、SDKのN236のI3Cの作例と同じ）で、r01libが頼むpush-pullの12.5MHzに届かずPPBAUD=0の6.25MHzになり、SDKが決めるopen-drainのLOWが短くなった（計算で約160ns。ロジアナでは見ていない）。N947は25MHzで、`fsl_i3c.c`は2つのvariantで同じファイル。I3C1のクロックだけを150MHz/6＝25MHzにすると、DAAが1台を見つけ、`MCONFIG`は`A1040009`（ODBAUD=4、LOWは約200ns）
- **直し方**（ユーザーが決定）: コア同梱のr01libの`mcu.cpp`で、N236のI3C1の分周を12から6にした（N947と同じ25MHz。上流は変えない。ほかのボードは変わらない）。`test_r01lib_I3C_rx_leftover`がN236でもALL OK。これでMCXの4ボードともALL OK
- N947のUSBを抜き挿しするたびに、開いていたN236のキャプチャの`cat`が止まっていた（N236のポートの名前は変わらない）。原因は調べていない。書き込みの前に`lsof`でキャプチャがポートを開いていることを確かめる

### PWMの周期とパルス幅をtickで持つ（2026-10-30、0.12.0に入れること・C444も同時に直すことはユーザーが決定）
- もとは`memo/pwm_resolution.md`（2026-10-27、ユーザーとの検討。未追跡のファイル）の改善案。採用したので、ここへ移してメモのファイルはゴミ箱に移した
- **問題**: `PwmOut`は周期とパルス幅を整数のµsで持っていた（FlexPWMは`SubmoduleState::period_us`・`pulse_us[2]`、C444のTPMは`TpmState::period_us`・`PwmOut::_pulse_us`）。デューティの段階は「周期のµs数」が上限で、周波数も1 µs刻み。経路は`analogWriteFrequency()`→`period_us( 1000000 / f )`（切り捨て）、`analogWrite()`→`write( v / max )`→`pulsewidth()`→µsに切り捨て（floatの往復も）、`apply()`がµsをtickに直し、FlexPWMはさらにSDKの`PWM_UpdatePwmPeriodAndDutycycle()`がデューティを16ビットの割合で受けてtickに戻す（ここでも切り捨て）
- **影響（今のコードの計算をPythonで再現、実機では測っていない）**: 8ビットを保てるのは約3.9 kHz（256 µs）まで。20 kHzで51段階、100 kHzで11段階。既定の1 kHzでも9ビット以上は1001段階で頭打ち。30 kHzは33 µsで30.3 kHz。1 MHzを超えると周期が0 µsになり、最小のtick（C444では2 tick = 24 MHz）になった。ハードウェアの8ビットの上限はA153/A156が96MHz/256 = 375 kHz、N947/N236が150MHz/256 ≈ 586 kHz、C444が48MHz/256 = 187.5 kHz。50 Hzでは20001段階（約14.3ビット）、ハードウェアは約15.9ビット（A153/A156・C444は60000 tick、N947/N236は46875 tick）
- **直し方**（`PwmOut.{h,cpp}`のFlexPWMとTPMの両方、`arduino_analog.cpp`）:
  - 周期とパルス幅を、分周前のソースクロックのtick数（`uint32_t`、最大65535×128）で持つ。`apply()`は16ビットに収まる最小の分周を選び（今までどおり）、分周したtickは丸める
  - 入口: `PwmOut::frequency( hz )`（`analogWriteFrequency()`、`( clk + hz/2 ) / hz`）と`PwmOut::write_ratio( num, den )`（`analogWrite()`、64ビットの整数で丸め、floatを通らない）を足した。`period()`/`pulsewidth()`（秒、float）と`_us`/`_ms`はtickに丸める。`read()`はtickの比
  - FlexPWMは`PWM_UpdatePwmPeriodAndDutycycle()`を使わず、エッジアラインドでSDKが書くのと同じレジスタ（`INIT`=0、`VAL0`=周期/2、`VAL1`=周期−1、`VAL2`/`VAL4`=0、`VAL3`/`VAL5`=HIGHのtick）を直接書く。LDOKまでバッファされるのは同じ。周期と同じパルスは`VAL3`=周期で、カウンタが届かず常にHIGH（今までと同じ）
  - C444のTPMは`CnV`を元から直接書いていたので、持ち方だけ。`CnV`・`MOD`のバッファを待つ処理（`set_mod()`・`set_cnv()`・`us_to_overflow()`・`pwm_tpm_service()`）は`micros()`で時刻を見るだけで、そのまま
  - 変わらない約束: 周期を変えると相手のパルス幅は絶対値のまま（周期でクリップ）、0%と100%、D5/D6/D9の取り合い。µsで指定したパルス（`Servo`、`pulsewidth_us()`）はどのボードでもtickで割り切れ、今までと同じ値が出る
- 計算の確認（新しい計算をPythonで再現）: 8ビットの256段階が上の上限まで、1 kHzの12ビットで4096段階、16ビットで48001段階（N947/N236は37501）。0%と100%も残る
- **実機（2026-10-30、5ボード）**: `release_check/08`がALL OK（N947は最初D4にN236との配線が残っていて`INPUT_PULLDOWN`の2件がFAIL、外してALL OK）。`release_check/13`と`test_Servo`がALL OK/ALL PASS（mcxRCServoの16ビットの500/1450/2400 µs、PWMの無いピンの`Servo`も）。PWMの関連のスケッチ6本が5ボードで警告なしでビルドできる
- **ロジアナ**（Logic16、50 MS/s、5ボードの`PWM0`（C444はD3）を同時に。スクラッチパッドのスケッチ`pwm_steps_la`）: 1 kHz・12ビットの1と2が240〜260 nsと480〜500 ns、20 kHz・8ビットの1と2が180〜200 nsと400 ns、20 kHz・128が周期の50.2%、30 kHzの周期は1 kHzの周期のちょうど1/30（ロジアナの時計に対するボードの時計のずれは、A153が0.75%、A156が0.53%、N236が0.6%、N947が−0.09%、C444が0.07%）、2 MHzの周期は500 ns。今までの計算では1〜4行目のパルスは0（変える前の版は測っていない）

### IDEがポートのボードを見分ける`mcx-discovery`（2026-10-31、0.12.0に入れることはユーザーが決定）
- **きっかけ**: スケッチを開くたびに、IDEが「Select Other Board and Port」でボードを聞くことがあった（ユーザーの報告）。
- **原因**: 5ボードのオンボードMCU-LINKはUSBのVID/PIDが`0x1FC9:0x0143`で同じ。標準の`serial-discovery`がポートに付けるのは`vid`・`pid`・`serialNumber`だけなので、`arduino-cli board list`では1つのポートに5ボードとも当てはまった。IDEはスケッチごとに前回のボードを覚えているが、それはスケッチの外にあり、無いと聞いてくる。`sketch.yaml`の`default_fqbn`はarduino-cliは使うが、IDE 2が開いたときに使うかは確かめられなかった
- **手がかり**: プローブのUSBの製品名（macOSの`kUSBProductString`）にボード名が入っている。5枚のうち4枚は`MCU-LINK FRDM-MCXxxxx (r0E7) CMSIS-DAP V3.1xx`。開発用のA156だけ`MCU-LINK on-board (r0E7) CMSIS-DAP V3.128`。LinkServerのMCU-LINKのReadmeでは、ファームはどのプローブも同じで、ボード名はプローブに書いた対象の文字列（V3.128から）から取る。N947もV3.128で名前が入っているので、A156は版ではなく、文字列が書かれていないため
- **作り**: `tools/mcx-discovery/`（Go、外部の依存なし）。Arduinoのpluggable discoveryの第1版（`HELLO`・`START`・`STOP`・`LIST`・`START_SYNC`・`QUIT`）で、MCU-LINKのポートだけを1秒ごとに探し、標準の`serial-discovery`と同じアドレス・ラベル・プロパティ（その出力で確かめた）に`board`を足す。`boards.txt`の`upload_port.0`に`board=FRDM-MCXxxxx`を足し、vid・pid・boardの3つがそろったポートだけが当てはまる（`upload_port`があると古い`vid.0`/`pid.0`は使われず、標準のdiscoveryの分は`Unknown`になる）。`platform.txt`の`pluggable_discovery`に自分の分と標準の2つを書く
- **試作（スクラッチパッド、`platform.local.txt`と`boards.local.txt`で入れた）で分かったこと**: arduino-cliの`board list`は同じポートを2行（標準の`Unknown`と、こちらのボード名）出す。IDE 2.3.10は1つにまとめ、ボード名を出す。試作の`ioreg`のテキストの解析は、ハブの下に2つのMCU-LINKがあると取り違えうるので、本実装は`ioreg -a`のXMLを木として読み、ポートをいちばん近い`IOUSBHostDevice`に付ける
- **確認**: `go test`（ボード名の取り出しとプロトコルの流れ）、`go vet`をmacOS・Linux・Windows向けに。macOSのIDEで、ユーザーが5ボードを確かめた: ボード名が出る、開き直すと前のボードが選ばれる、抜き挿ししても同じ、名前の無いA156は`Unknown`で、手で選べば書き込める。**Linux・Windowsの実機はまだ**

### `LICENSE`から`THIRD_PARTY_NOTICES.md`を分けた（2026-10-31、ユーザーが決定）
- GitHubがこのリポジトリのライセンスを「Other」（`NOASSERTION`）としていた。`LICENSE`がMITの本文のあとに「Third-Party Notices」を持っていたため（ユーザーの指摘）
- `LICENSE`はMITの本文だけにし（GitHubの`licenses/mit`の文面と、年と名前のほかは同じ）、残りは中身を変えずに`THIRD_PARTY_NOTICES.md`へ移した。README・README.ja・`MCXEthernet`のREADME・CLAUDE.mdのチェックリスト（2と4）を直した。GitHubが判定するのは`main`だけなので、表示が変わるのは0.12.0を`main`にマージしたとき
- 移すときに、arduino-cliのライセンスを「Apache License 2.0」から「GNU GPL v3」に直した（`gh api repos/arduino/arduino-cli`のライセンスがGPL-3.0）
- リリースzipに`LICENSE`も`THIRD_PARTY_NOTICES.md`も入っていないこと（zipは`hardware/nxp/mcx/`だけ）も分かった。別の項目にした（CLAUDE.mdのPendingタスク11）

### IDEのデバッガでペリフェラルのレジスタが読めなかった件（2026-10-31、直し方はユーザーが決定）
- **きっかけ**: A153で`06_GPIO_MCUX_direct_register_access`を止めてCORTEX PERIPHERALSのGPIO3を開くと、レジスタが全部`0xffffffff`（`PDR[n]`は`0xff`）だった（ユーザーの報告）。読み出し専用の`VERID`・`PARAM`もそうなので、読めていない表示と見た
- **切り分け**: Debug Consoleで`x/4wx 0x40105000`が`Cannot access memory`。LinkServerの`devices/MCXA153.json`（26.6・26.9とも）の`memory`はフラッシュとRAMだけで、gdbはこの地図をもらうと、既定では地図の外へのアクセスをプローブに送らずに断る。A156・N947・N236・C444の定義も同じく、`0x40000000`からのペリフェラルを含まない。gdb-bridgeは通信を中継するだけで、地図に手を入れていない
- **確認**: Debug Consoleで`set mem inaccessible-by-default off`のあと、`x/4wx 0x40105000`が`0x02010000 0x00000001 0x00000000 0x00000000`（`VERID`・`PARAM`）。SVDの`VERID`の既定値（`0x1000001`）とは違う
- **直し方**: `platform.txt`に`debug.cortex-debug.custom.preLaunchCommands.0=set mem inaccessible-by-default off`（Arduinoの`renesas_uno`コアと同じ`debug.cortex-debug.custom.*`の形）。IDEのデバッグだけに効き、書き込みとgdb-bridgeは変わらない。`arduino-cli debug --info`で5ボードとも`preLaunchCommands`に入ることを確かめた。IDE（macOS）で5ボードとも、コマンドを手で打たずにCORTEX PERIPHERALSに本物の値が出ることをユーザーが確かめた

### LinkServer 26.9の件の調査（2026-10-31、コードを変えないことはユーザーが決定）
- 0.12.0の範囲に入れていた調査（CLAUDE.mdのPendingタスク9）。NXPのLinkServerのページの最新は26.9.130（2026-09-21）のままで、A153のフラッシュの件を直した版は出ていない
- 26.9だけでA153に32KBを超えるスケッチを書く方法は見つからなかった。A153をつなぎ、26.9.130で46KBの`hello_world`がまだ`Attempt to load into missing flash area`で失敗することを確かめた（そのあと26.6.137で書き直し、`Hello, world!`が出ることを確かめた）
- コードは変えない。26.9を避ける仕組み（`upload.sh`・`upload.bat`・gdb-bridgeの3か所）と、失敗したときの案内（READMEの26.6.137の直接のURLの表を指す）は今のまま

### リリースzipにライセンスの文書を入れた（2026-10-31、0.12.0でやることと形はユーザーが決定）
- zipは`git archive --prefix=mcx/ <コミット>:hardware/nxp/mcx`なので、リポジトリの直下の`LICENSE`と`THIRD_PARTY_NOTICES.md`は入っていなかった（今までの版も同じ）。`MCXEthernet`のREADMEのリンク（`../../../../../LICENSE`）もzipの中では切れていた
- 案は3つ出した（A: `hardware/nxp/mcx/`に2つの写しを置く、B: `THIRD_PARTY_NOTICES.md`を`hardware/nxp/mcx/`へ移して1つにし`LICENSE`だけ写す、C: リリースのときに`git archive --add-file`で足す）。ユーザーがAに決めた（変更が小さく、READMEのリンクも直下の構成も変わらない）
- 直すのは直下のほうで、写しは`cp`で作る。hygieneに`license-copies`を足し、写しが追跡下にあり直下とバイト単位で同じことを毎push見る（追跡外・中身の違い・一致の3つで判定を確かめた）。`MCXEthernet`のREADMEは写しを指す`../../LICENSE`にし、リポジトリでもzipでも切れない
- `THIRD_PARTY_NOTICES.md`の冒頭に、パスはリポジトリの直下から書いてあり、パッケージは`hardware/nxp/mcx/`が一番上のフォルダーで、`examples/`はリポジトリにだけある、と足した
- 調べていて、gdb-bridgeとmcx-discoveryのバイナリ（Go 1.27.1と1.27.3でビルド）にGoの標準ライブラリとランタイム（BSD-3-Clause、バイナリで配るときに条文を添える）が入るのに、`THIRD_PARTY_NOTICES.md`が「no external dependencies」としか書いていなかったことに気づいた。2つの項目を「Goの標準ライブラリのほかに依存なし」にし、Goの条文（Goの配布物の`LICENSE`のまま）を最後に足した
- ステージした木から`git archive`で作ったzipの`mcx/`の直下に2つとも入り、中身が直下のものと同じことを確かめた

### リリース前の確認の7: `release_check`の実機（2026-10-31〜11-01、macOS、5ボード）
`CLAUDE.md`のリリース準備チェックリストの7。結果は全部の番号で問題なし。流し直した分はどれも配線か手順の問題で、コードの不具合は出ていない。

- **`0n`**（配線なし。2026-10-31、ユーザーが日付を確認）: `01`・`04`・`06`（2回）・`07`・`08`・`09`が自動判定で、`03`（SW2）は押しながら、5ボードとも問題なし。`03`の作例は`ddea2f3`（RGBのLEDで次に何をするかを表示）と`095f5c8`（1つ目の節のSW2のチャタリング）で直した。`02`は5ボードとも目で見て問題なし
  - `02`は2026-11-01に、シリアルの出力を取りながら1枚ずつ流し直した。書き込み→シリアルの記録を始める→ユーザーがRESETの順。出力は最後まで出て、GPIOの切り替えの速さはSDK版が`digitalWrite()`の約34倍（A153 34.23、A156 34.23、N947 33.32、N236 33.32、C444 25.59）。A156の1回目は、4枚のポート（A153・A156・N947・N236）が同時にUSBから消えて、`analogWriteFrequency()`の節で出力が途切れた。ユーザーの目視はOKだったが、出力を最後まで取るために流し直した。そのあとは1枚ずつつなぐ形に変えた
  - `05`（N947の`Wire2`）はユーザーがロジアナで波形を見て問題なし。このセッションではLogic 2のMCPが接続できなかった（`ECONNREFUSED`）
- **`1n`**（ジャンパ）: 5ボードを3枚（A153・A156・C444）と2枚（N947・N236）にまとめ、配線の組を①`11`・`12`・`13`、②`14`、③`16`、④`15`（A156だけ）の順に付け替えて流した。②③④は同じピンを使うので同時には付けない。全部ALL OK/ALL PASS。C444の期待どおりのSKIPは`11`の`Serial1`の3節と`14`のターゲットの1節
  - N947の`11`は1回目が`Serial1`の38項目FAIL。`MB_TX`-`MB_RX`のジャンパの付け方が原因で、直して流し直しALL OK
- **`2n`**: `21`は5ボードともWARNINGなし。`22`・`23`はユーザーがIDEで5ボードとも確認。`24`はC444・A153・A156・N236がそれぞれN947と組んでALL OK。`25`はボード側・PC側ともALL OK（lwIPの1msの割り込みの最長192µs）。`26`（オプション）は流していない
  - `21`は最初の流しで、A153・A156・C444が`SPI`・`UART`のループバックを毎周FAIL。ジャンパを直してWARNINGなし
  - `24`のA153+N947は、書き込みの順に流した3回がFAIL（A153の「相手の番が来ない」）。ユーザーが両方のRESETを近い時刻に押して通った（READMEの手順どおり。コードの不具合は見つからなかった）
  - `25`の1回目はDHCPが失敗した。macOSの「インターネット共有」のブリッジ（`bridge100`、192.168.2.1）にUSB-LANアダプタが入っていなかった。アダプタを挿し直すと名前が`en43`に変わり、共有の設定は古い名前のままだった。ユーザーが共有を入れ直して通った
- **5枚をつないだままの書き込みとIDEのデバッガ**: ユーザーがmacOSのIDEで各ボードを確認して問題なし。Windows・Linuxはステージングでの3OSの確認で行う
- **分かったこと**
  - 同じ形の項目がまとめてFAILしたら、まずジャンパを見る（今回は`21`のA153・A156・C444と、N947の`11`。CLAUDE.mdの既存の教訓のとおり）。`1n`は付ける組を`release_check/README.md`の表で確かめてから流した
  - 複数のボードのUSBが同時に消えたら、ハブか電源を疑う。1枚ずつつなぐと確かめやすい
  - 2枚の`24`は、書き込みの順に流して通らなければ、両方のRESETを近い時刻に押す
  - `25`の前に、「インターネット共有」の対象にUSB-LANアダプタが入っているかを見る（挿し直すと名前が変わる）

### Linux・WindowsのIDEでポートにボード名が出なかった件（2026-11-01）
- **症状**（ステージングの0.12.0、ユーザーの報告）: Linuxは前にそのポートで使ったボード名、WindowsはCOMの番号だけが出た。macOSでは出ていた
- **`mcx-discovery`そのもの**: LinuxとWindowsで`HELLO`・`LIST`を流してもらい、5ポートとも正しいボード名を返すことを確かめた（名前の無い開発用A156は`board`なし。Linuxの1回目はボードをつないでいなかったので`[]`）
- **最初の見立てと、それが違ったこと**: IDE 2.3.10は同じポート（プロトコルとアドレス）の`add`を後から来たほうで上書きする（IDEの`main.js`の`calculateNewState()`）。標準の`serial-discovery`が後から来ると`board`の無いほうが残る、と見て、`mcx-discovery`が3秒ごとに`add`を送り直す版を作り（`b666239`）、0.12.0のタグ・zip・ステージングを作り直した。ユーザーの確認では何も変わらなかった
- **本当の原因**: IDEのログ（Linuxは`~/.config/Arduino IDE/`、macOSは`~/Library/Logs/Arduino IDE/`の`discovery-log`）の`matchingBoardsList`に、`arduino:zephyr_contrib`の`frdm_mcxn947`と`frdm_rw612`も入っていた。ArduinoのZephyrのコアの`boards.txt`は`upload_port.0.vid=0x1fc9`・`pid=0x0143`だけで合わせるので、どのMCU-LINKのポートにも当てはまり、ボードが3つになってIDEが選ばない。ユーザーのLinuxとWindowsには入っていて、macOSには入っていなかった。同じログで、抜き挿しのときもIDEが監視を始め直したときも、`mcx-discovery`の`add`が標準のものより後に来ていた（送り直しの前のバイナリで）。順番は原因ではなかった
- **対処**（ユーザーが決定）: 送り直しは取り消した（`61ca67f`。IDEのログがポートごとに3秒に1行増えるだけだった）。このコアの側では止められないので、TUTORIAL（英日）のトラブルシューティングに項目を足し、README（英日）のArduinoCore-zephyrの節とCHANGELOGから指した。ArduinoCore-zephyrへの提案はしない
- **踏んだこと**: IDEのログの`matchingBoardsList`を見る前に、コードを読んだだけの見立てで直し、リリースを1回作り直した。ボードの判定の件は、まずIDEのログ（`discovery-log`）で、どのdiscoveryの`add`が何に当てはまったかを見る

### リリース（2026-11-01）
- CHANGELOGを`[0.12.0] - 2026-11-01`にした（`2d7a214`）。`main`には`3cd720d`（2026-10-27、PWMをtickで持つ案のメモ。0.12.0で実装済みで、メモは採用してゴミ箱へ移していた）が`0.12.0-dev`に無く、fast-forwardできなかった。`git merge -s ours origin/main`で履歴に入れ、木は変えなかった（`2b34b4c`。ユーザーが決定）
- `0.12.0-dev`の回帰チェックが通ってから、`main`を`2b34b4c`へfast-forward。タグ`0.12.0`（軽量タグ）と`gh release create 0.12.0`（Latest）。zipは`git archive --format=zip --prefix=mcx/ <コミット>:hardware/nxp/mcx`
- **タグ・zip・ステージングを2回作り直した**。1回目（`2b34b4c`）は、ユーザーのLinux・Windowsでポートにボード名が出なかった件で、標準のserial-discoveryの`add`が後から来て上書きするためと見て、`mcx-discovery`が3秒ごとに`add`を送り直す版（`b666239`）を作った。ユーザーの確認で変わらず、IDEのログでArduinoのZephyrのコアが同じポートに当てはまっていたのが原因と分かり、取り消して（`61ca67f`）、文書だけの対処にした（`68ba2fb`。上の「Linux・WindowsのIDEでポートにボード名が出なかった件」の節）。いまのzipはSHA-256 `4bc86783d5f4aea44647e8f74b53c3f4454cbef1e60960e3d70fae3b4d3ba9ff`、18890777 bytes（783項目）、タグ`0.12.0`は`68ba2fb`。Release のノートはCHANGELOGの0.12.0の節（`docs/`とTUTORIALの相対リンクは絶対URLに）
- `staging-0.12.0`（`2e886a0`、0.12.0のエントリを末尾に追加。作り直すたびにforce push）で、ユーザーがmacOS・Windows・Linuxのインストールと動作を確かめて問題なし。`main`を`2e886a0`へfast-forwardし、`update_package_index.yml`を`main`に対して流した（値が同じなので書き換えもコミットも無し）。タグのpushで走る`update_package_index.yml`は、索引に0.12.0が無いので`package-index-entry`で失敗した（0.11.0と同じ。想定どおり）
- 本番の`main`のURLからも、ユーザーが3OSでインストールと動作を確かめて問題なし
- リリースの画像（`img/release-0.12.0.jpg`）は無し

## v0.13.0（`0.13.0-dev` ブランチ、2026-11-20に`0.12.0-dev`から切った。2026-11-22にリリース）

リリースのあと、`CLAUDE.md`の「開発中」の節に書いていた記録をここへそのまま移した（2026-11-23、ユーザーが決定）。CLAUDE.mdには、今も効いている状態だけを残した。

### 入れたもの

`0.13.0-dev`（2026-11-20に`0.12.0-dev`から切った）。リンクをnewlib-nanoにした（それまでfull newlibがリンクされ、スケッチが15〜55KB大きく、A153でRTC_NXP_Arduinoのサンプルが入らなかった）。`Print`・`String`の64ビットは`%lld`を使わず自前で変換し、`__FILE__`は`-fmacro-prefix-map`で短くした。CIでスケッチのサイズを基準（`.github/sizes/`）と比べるようにした。`Wire1`のI3Cは`Wire1`を使うスケッチにだけリンクする（`Wire`・`Wire1`・`Wire2`は`constinit`、`Print`のvirtualデストラクタを外した）。ウォッチドッグ（`<avr/wdt.h>`と同梱の`WDT`）を入れた。
Toolsメニューに「Optimize」（`-O2`/`-Os`）・A153の「EEPROM」（1KB/None）・「Upload method」（probe-rs/LinkServer。C444以外の4ボード。既定はA153・A156・N947がprobe-rs、N236がLinkServer）を足し、「Optimize for Debugging」を`-Og`にした。probe-rs 0.32.0はパッケージに同梱する（索引の`tools`、Windowsはリリースに添付するzip。`.github/scripts/probe_rs_tool.py`）。README・TUTORIALは「C444とN236のデバッグ以外はLinkServerなしでよい」と案内する。probe-rsの経緯・回避策・オプションの決定は`memo/notes_toward_1.0.0.md`の§3

### 実機での確認

**実機での確認**（2026-11-21に5ボードで、配線なしのものを流した。結果はarduino-cliで書き込み、シリアルの出力で見た）:
- 済み: newlib-nanoの`test_String_64bit`・`test_print_float_rounding`・`test_Serial_print_time_t`・`test_String`（5ボードとも同じ出力）。I3Cの`test_Wire1_onboard_sensor_raw`・`release_check/16`・`04`（A153・N947）。ウォッチドッグの`0A_watchdog`・`test_watchdog`・`WatchdogRefresh`（5ボード。C444はpanic()のソフトウェアリセットでもWDRFが付いた）。`test_Servo_all_pins`（4ボードともALL PASS。A153・A156は下のprobe-rsの件でD0の1周期が落ちたので、始めに300ms待つようにした）
- **probe-rsで書き込んだ（リセットした）A153・A156は、起動から約100msでCPUが4〜8ms止まる**（SysTickも止まるので`micros()`が飛ぶ）。probe-rsのMCX Aのリセットの手順（`reset_system`がROMの出口にウォッチポイントを置いてリセットし、100ms待ってから`C_HALT`で止めて後始末する）のためで、0.32.0も開発版も同じ。LinkServer、N947・N236、電源投入・RESETボタンでは起きない。probe-rsはA15xにつなぐたびにも（`read`だけでも）CPUを約6msずつ止める。`--reset`を外すと書き込みのあとロックアップのリセット（SRS=0x8010）で起動し、そのあと`probe-rs write`でAIRCRを書くとスケッチが2回起動するので、0.32.0のCLIでは避けられない（2026-11-21に試した）。このまま残し、CHANGELOG・API_COMPATIBILITY・`upload_probe-rs.sh`・memoの§3に書いた（ユーザーが決定）
  このとき（手を離すときに）`DEMCR`も0になり、割り込みを切った`delayMicroseconds()`が永久に止まった（A153で19回中5回）。CYCCNTを読むのを`MSDK_GetCpuCycleCount()`（`fsl_common_arm.c`、`mcx-arduino-core:`の印）の1か所にまとめ、TRCENAが落ちていたら入れ直すようにした（2026-11-22）。原因はprobe-rsのMCX Aのウォッチポイントの設定で、probe-rs/probe-rs#4757で報告した。M33の時間の元をOSTIMERなどに移すかは1.0に向けて決める（memoの§3）
- release_check（2026-11-21）: 配線なしの`01`・`04`・`08`・`09`と`test_avr_pgmspace`・`test_network_base_classes`・`test_micros_noInterrupts`は5ボードともALL OK（上の修正のあと）。`06`（2回）・`07`も5ボードともALL OK（07は1000回のリセットで失敗0）。手で見る`02`は5ボードともOK、`03`は5ボードとも通った（SW2の押しの数・赤の間の押し・レベル割り込み。2026-11-22に、開始の合図の緑の点滅・赤の間に押したかの判定・緑5秒を足した）、`05`（N947のWire2をロジアナで）もOK。ジャンパだけの`11`〜`16`も5ボードとも通った（`15`はA156、`16`は配線のある3ボードとなしのA153・N947。落ちたのはジャンパのせいだけ: A156の`16`のA4-D18・A5-D19、C444の`13`のD8-D9、N947の`11`のMB_TX-MB_RX。挿し直して通った）。`test_Servo`も5ボードともALL PASS（C444は最初にD6-D7が効いておらず全項目0us、挿し直して通った）。`24`（2枚でWireのターゲット）もN947を相手にA153・A156・C444・N236の4組ともALL OK。`25`（N947のEthernetとPC。PCのインターネット共有を有効にして、ボードがDHCPで取った後にpc_check.pyでALL OK、1msのlwIP割り込みの最長395us）も通った。`21`（外付けの`P3T1755.h`。arduino-cliのライブラリのフォルダに無いので`--library ~/dev/Arduino/libraries/TempSensor_NXP_Arduino`と`--library ~/dev/Arduino/libraries/I2C_device_Arduino`をパスで渡した）も5ボードとも45秒でWARNINGが0行（N236は最初にN947のセンサーの配線が効かず毎周WARNING、挿し直して通った）。`22`（P3T1035xUK-ARD、0x72、D18/D19）も5ボードとも`stop=false`・`stop=true`の読みがOK（温度は23.0〜23.75℃。ロジアナでのSr確認は私からは見られず未実施）。`23`（`Waveshare_TFT_Touch` 1.4.0-devの`SDBitmapViewer`。`--library ~/dev/Arduino/libraries/Waveshare_TFT_Touch`をパスで渡した）もLCDとSDで5ボードとも画像がきれいに出て、タッチで次に変わった（目視）。まだ: `26`（W5500 Lite。任意）
- まだ: A153でRTC_NXP_Arduinoの`PCF2131_interrupt_based_operation`（PCF2131の基板が要る）。`__FILE__`: デバッガでブレークポイントからソースに飛べること（デバッグ情報のパスは変えていない）。Windowsで`-fmacro-prefix-map`が効くか（ステージングで）
  → どれも済んだ。`__FILE__`のブレークポイントからソースに飛べることはmacOSのステージングで（下の「リリース」）、残りの2つは2026-11-23に確かめた（v0.14.0の節の「0.13.0から持ち越した確認」）

### リリース

**0.13.0のリリース（2026-11-22）**: `main`を`dbf4128`へfast-forwardし、タグ`0.13.0`とGitHub Release（zipとWindows用probe-rsのzip）を作った。Windowsで`upload_probe-rs.bat`がprobe-rsの太字のエスケープコード（`ESC[1mFinishedESC[0m`）をIDEのOutputにそのまま出したので、PowerShellで取り除くようにし（`f66e1e5`。Windowsで確かめた）、`main`とタグ（注釈なしのまま）を`f66e1e5`に移してzipを作り直した（SHA-256 `94bb6612a08dde503aee4487e630ee8d01697eb636a7869b13506cf57f931f27`、19022371 bytes。前の`9dd7a43e…`とは`.bat`だけが違う）。`staging-0.13.0`も`f66e1e5`の上に載せ直した（`8635995`）。`staging-0.13.0`に索引のエントリを入れ、**macOSは隔離した`ARDUINO_DIRECTORIES_DATA`でステージングの索引から`core install nxp:mcx@0.13.0`**（probe-rsも入る）して、5ボードの書き込みとデバッグ（`gdb-bridge`と`arm-none-eabi-gdb`で`setup()`のブレークポイント・`bt`・`next`）を確かめた。A153・A156・N947はprobe-rs、N236・C444はLinkServer（N236は`load`してからでないと`monitor reset halt`が「No image address available for soft reset」で失敗する）。ソースのパス（`__FILE__`を短くしたあとも、デバッグ情報のパスは実際の場所のまま）でブレークポイントからソースに飛べることも確かめた。作り直したzipで、WindowsとLinuxもステージングの索引から入れて書き込みとデバッグを確かめ、LinkServerを入れていない古いmacOSのマシンでもA153・N947の書き込みとデバッグ（probe-rs）を確かめた（2026-11-22、ユーザーが確認）。`main`を`staging-0.13.0`（`8635995`）へfast-forwardし、`update_package_index.yml`を`main`で流して索引を確定した（値は同じで、ワークフローのコミットは無し。タグのpushで起きた実行は、いつものdetached HEADで失敗）。Boards Managerに0.13.0が出ている。本番の索引（`main`）からも、macOS・Windows・Linuxでインストールから動作まで確かめた（2026-11-22、ユーザーが確認）。probe-rsでの書き込みとデバッグは、ステージングと本番の両方で、A153・A156・N947とも確かめた（ユーザーが確認）

## v0.14.0（`0.14.0-dev` ブランチ、2026-11-22に`0.13.0-dev`から切った。2026-11-29にリリース）

`CLAUDE.md`の「開発中」の節の記録は、リリース準備の項目8でここへ移した（2026-11-29）。変更の一覧と理由は[CHANGELOG.md](../CHANGELOG.md)の0.14.0の節にある。

### 入れたもの

`0.13.0-dev`から切り、`main`の索引のコミット`8635995`をマージした。M33の`millis()`・`micros()`・`delay()`をSysTickにし、A153・A156は起動でprobe-rsが離すのを待つようにした。LEDの名前`LEDR`・`LEDG`・`LEDB`を足し、`RED`系・`SPI_*`・`ARD_*`を非推奨にした。r01libを上流と同じ1つの実体にした。`String`の`lastIndexOf()`の開始位置と`begin()`・`end()`を足し、CIでIDEの組み込みサンプルもビルドするようにした。N236の書き込みの既定をprobe-rsにした。チュートリアルとREADMEを読みやすく直した。Adafruit NeoPixelのこのコア向けの分岐は、PR [adafruit/Adafruit_NeoPixel#476](https://github.com/adafruit/Adafruit_NeoPixel/pull/476)にした（実物のLEDで確かめてから）。

### リリース準備（項目1〜6、2026-11-29）

- 文書の監査（Explore agent）で出た指摘を直した。大きいものは、チュートリアルにN947の`Serial1`が`MB_TX`・`MB_RX`にあることが書かれていなかったこと
- 全サンプル×全ボードのビルドは失敗なし（A153 112件、N947 127件、A156 113件、N236 112件、C444 114件）。サイズが動いたのは`test_String`（確認を足した、+1504バイト）と、mcxPinStateを使う8件（+164〜204バイト。表示する名前を変えた）だけで、基準を更新した
- probe-rsは0.32.0が最新のまま、probe-rs/probe-rs#4757は開いたまま。LinkServerの新しい版は確かめていない

### 実機での確認（項目7、macOS、2026-11-29）

どれもコアは`0.14.0-dev`。arduino-cliで書き込み、シリアルの出力で見た。

- **`0n`**: `01`・`04`・`06`（2回）・`07`・`08`・`09`・`0A`は5ボードともOK。`02`は5ボードとも期待どおり（目視と計測）。`03`は5ボードとも通った。`05`（N947）はユーザーが目視で確認した（こちらのLogic 2のキャプチャはI2Cの解析結果が空で、原因は調べていない）
  - A153は最初、固有のジャンパ設定をした別の基板（`VZPF1KW3WACLY`）がつながっていた。リリース確認用の`AM1N3ZFSNDWRL`に替えて、`0n`を流し直した。ボード名だけを見てポートを選んでいて気づかなかったので、始める前にプローブの番号を突き合わせる
  - `03`のA153は、押下が1回も記録されない回が3回あった（基板を替える前に2回、替えた直後に1回）。次の回は通った。原因は確かめていない
- **`1n`**: `11`〜`16`は通った（`15`はA156）。落ちたのはN947の`11`だけで、`MB_TX`-`MB_RX`の線を挿し直して通った
- **`2n`**: `21`は5ボードとも約20秒でWARNINGが0行（N236は最初、折り返しの2本が効いていなかった。挿し直しと線の交換で通った）。`22`（P3T1035xUK-ARD）は5ボードとも`stop=false`・`stop=true`の読みがOK（24.6〜27.0℃）。`23`（`Waveshare_TFT_Touch` 1.4.0-devの`SDBitmapViewer`）は5ボードとも表示・タッチ・速さがOK。`24`はN947を相手に4組ともALL OK。`25`はALL OK（最初はMacのインターネット共有が切れていてDHCPで取れなかった。lwIPの1msの割り込みは最長398us）。`26`（任意）は流していない
  - `23`のA156とN236は、書き込みの直後に`SD.begin()`が失敗し、USBを抜き差しして電源を入れ直すと表示できた。A156では0.13.0のコアでも同じ失敗になったので、0.14.0で入ったものではないと見ている。原因は調べていない（A153・N947・C444は書き込みの直後から読めた。A156も、あとの書き込みでは直後から読めた）
- **別に流す4本**: `test_Servo`・`test_avr_pgmspace`・`test_network_base_classes`・`test_micros_noInterrupts`は5ボードともALL OK/ALL PASS
- **書き込みとデバッグ**: 5ボードをつないだままの書き込みと、IDEのDebugボタンは5ボードとも動いた（ユーザーが確認）。デバッグのあと、`test_Servo`の書き込みでA156のプローブだけをprobe-rsが開けなくなった（`Could not determine a suitable packet size for this probe`）。USBを抜き差しすると直った。LinkServerの`redlinkserv`が残っていたが、関係は確かめていない
- Windows・Linuxは、ステージングで確かめる

### リリース（2026-11-29）

`main`を`0.14.0-dev`の`8dc410f`へfast-forwardした（CIはhygiene・全サンプル・サードパーティーの5ボードとも成功）。タグ`0.14.0`（注釈なし）を`8dc410f`に打ち、GitHub Releaseに`mcx-arduino-core-0.14.0.zip`（SHA-256 `07d3163649bc79fc07e8143c64ade7d2ee8b0ce6087690e87a63d475c54e871b`、19007122 bytes。`git archive --prefix=mcx/ 8dc410f:hardware/nxp/mcx`）を添付した。公開先からダウンロードしたものが手元と同じことを確かめた。probe-rsは0.32.0のままなので、Windows用のzipは作り直さず、索引は0.13.0のReleaseのものを指したままにした。タグのpushで起きる`update_package_index.yml`は、索引にエントリが無くて失敗する（想定どおり）。

`staging-0.14.0`に索引のエントリ（`90b3989`）を入れ、macOS・Windows・Linuxでステージングの索引から確かめて、どれも問題が無かった（ユーザーが確認）。`main`を`90b3989`へfast-forwardし、`update_package_index.yml`を`main`で流した（成功、追加のコミットは無し）。公開の索引に0.14.0のエントリがあり、値が公開のzipと同じことと、Pagesの`llms.txt`とAPIリファレンス（0.14.0）が出ていることを確かめた。本番の索引（`main`）からも、macOS・Windows・Linuxでインストール・書き込み・デバッグに問題がなかった（ユーザーが確認）。

### 0.13.0から持ち越した確認

- A153でRTC_NXP_Arduinoの`PCF2131_interrupt_based_operation`が動くことを、ユーザーがPCF2131の基板で確かめた（2026-11-23）。0.13.0でnewlib-nanoにして、このサンプルがA153のフラッシュに入るようになったので、その確認
- Windowsでも`-fmacro-prefix-map`が効くことを、ユーザーが確かめた（2026-11-23、Boards Managerから入れた0.13.0、FRDM-MCXA153で`Wire`を使うスケッチ）。IDE 2のビルドのフォルダー（Windowsは`%LOCALAPPDATA%\arduino\sketches`）の`.ino.bin`からソースのファイル名を拾うと、コアのものは11個とも`mcx\cores\...`・`mcx\variants\...`で、`C:`や`AppData`を含むものは無かった。残る`/__w/arm-none-eabi-gcc-xpack/...`の3つは、xPackのビルド済みのnewlibのもので、この設定とは関係ない

### FRDM-MCXC444の復旧: 他のボード向けのイメージが書かれてロックアップを繰り返した（2026-11-23）

ユーザーから「C444が故障」と言われた1枚（MCU-Linkのシリアル`AHS4V4DHURB4T`）を調べた。**ハードの故障ではなかった**。フラッシュにN947向けとみられるイメージが入っていて、起動するとすぐロックアップし、リセットを繰り返していた。普通の書き込みでは直らず、MDM-APからマスイレースしてから書き直して直した。

- **症状**: MCUXpresso IDEでSDKの`gpio_led_output`をデバッグすると、`16: Target error from status-poll`・`Hardware Transfer Error`で切れるか、再開から約35msで`SIGNAL`で止まる（`main`のブレークポイントで止まったのは6回中1回）。LinkServerは1回目の接続で`Wire ACK Fault in DAP access`になり、2回目でつながるが、コアのROMテーブル（`0xE00FF000`）は`couldn't read device/ROM content - powered down?`になる
- **切り分けの前に**: MCUXpresso IDEを閉じたあとも、LinkServer 26.6.137の`crt_emu_cm_redlink`と`redlinkserv`が残り、プローブを掴んだままだった（IDEのログは`Terminate failed`）。そのあいだは`LinkServer probe '#1' dapinfo`も`Probe not open`になる。まず`ps`でこれらが残っていないかを見る。probe-rs（0.32.0）にはKL系（MCXC444）の定義が無いので、C444の切り分けはpyOCD（Homebrewの0.43.1）とLinkServerで行った
- **切り分け**: DPとMEM-APは応答するので、pyOCDでコアの初期化を飛ばし（`-N`）、MDM-AP（APSEL 1）を直接読んだ:
  ```
  pyocd commander -t cortex_m -N -u <プローブのシリアル> -c initdp -c "readap 0x01000000" -c "readap 0x01000004"
  ```
  `0x01000000`がMDM-APのStatus、`0x01000004`がControl（RMの9.3）。
  - Statusを300回読むと、96%が「System Reset=0（リセット中）」、その大半はFlash Ready=0で、リセットが外れていた（`0x1ba`）のは約4%だった。Controlは0なので、デバッガはリセットを要求していない
  - **ControlのCore Hold Reset（bit4、`writeap 0x01000004 0x10`）でコアを止めると、200回とも`0x1ba`で安定した**。電源やRESETピンが原因なら、コアを止めてもリセットは続く。止まったので、原因はコアが走ることにある（フラッシュの中身）
  - コアを止めたまま、AHB-AP（APSEL 0）のTAR（`0x04`）とDRW（`0x0C`）でメモリを読んだ（`writeap 0x00000000 0x03000002`でCSWを32ビット・アドレスの自動増加なしにしてから`writeap 0x00000004 <アドレス>`・`readap 0x0000000c`）。RCM_SRS1が`0x02`（LOCKUP）。`0x0`の初期SPが`0x20060000`（N947の`SRAM`の上端。C444のRAMは`0x1FFFE000`〜`0x20006000`）。ベクタテーブルがC444の大きさ（`0xC0`）を超えて続く。`0x400`〜`0x40F`（フラッシュ設定フィールド）にもコードが入り、FSEC=`0x12`・FOPT=`0x4D`。同じ範囲を2回読んで同じ値で、読み出しの誤りではない
  - 初期SPがRAMの外なので、リセットのあと最初のスタック操作でフォルトし、そのままロックアップしてリセット、を繰り返していた
- **普通の書き込みで直らなかった理由**: hello_world（C444向けにビルドし直した`.elf`）を`LinkServer flash --probe <シリアル> MCXC444:FRDM-MCXC444 load <elf>`で書くと「Sectors written: 43」「Finished writing Flash successfully」と出て終了コードも0だったが、ベクタテーブルとフラッシュ設定は古いままで、ループも続いた。**FPROTはリセットのたびにフラッシュ設定フィールドの`0x408`〜`0x40B`から読み込まれる**（RMの46.3.3.6）。古いイメージのコードがそこに入っていたので、FPROTが`0x23322201`になり、フラッシュの大部分が書き込み・消去から保護されていた（PROTのビットは0が保護）。通常のモードでは、ソフトから保護を外せない（1→0しか受け付けない）。LinkServerの表示は保護で書けなかったセクタがあっても成功のままだった
- **復旧の手順**（RMの8.1.2.1: デバッガからのマスイレースは、保護された領域があっても実行できる。FSECのMEENが`10`のときだけ止められる。今回は`0x12`でMEEN=`01`）:
  1. システムをリセットに保持してから、マスイレースを要求する:
     ```
     pyocd commander -t cortex_m -N -u <シリアル> -c initdp -c "writeap 0x01000004 0x08" -c "writeap 0x01000004 0x09"
     ```
     StatusのMass Erase Acknowledge（bit0）が立ち（`0x1b3`）、終わるとControlのbit0が落ちる（`0x09`→`0x08`）。`readap 0x01000004`で確かめる
  2. `writeap 0x01000004 0x10`でリセットの保持を外し（コアは止めたまま）、`0x0`が`0xFFFFFFFF`（消えている）なのを確かめてから`writeap 0x01000004 0x0`
  3. `LinkServer flash --probe <シリアル> MCXC444:FRDM-MCXC444 load <C444向けの.elf>`。消したあとの書き込みは、セキュアで止まることなくそのまま通った（2.の時点でStatusのSystem Security=0。書き込み後のFSECはイメージの`0xFE`）
- **確かめたこと**: Statusは200回とも`0x3b`（リセット解除のまま）、RCM_SRS1は`0x04`（LinkServerのソフトウェアリセットだけ）、初期SPは`0x20003340`、FSEC=`0xFE`・FOPT=`0x3B`、FPROTは全部`0xFF`。pyOCDでコアを5回止めてPCを読むと、どれも`delay()`の中（`loop()`が回っている）。シリアルの出力は、Arduino IDEのシリアルモニタがポートを開いていて、このときは読めなかった（`Resource busy`）
- **分からなかったこと**: 誰がいつN947向けのイメージを書いたか。05:31にMCUXpressoが書いた`gpio_led_output`は`main`まで動いていたので、それより後に書かれたはず。だが、Arduino IDEのログ（05:32が最後）にもシェルの履歴にも記録が無く、同じ先頭を持つバイナリはビルドキャッシュにも`~/dev`にも無かった
- **踏んだこと**: pyOCDの出力を`grep 'AP register'`で拾って値を並べると、リセット中に読んで失敗した行が抜けて、アドレスと値が1つずれる。セクタごとの照合で一度この形で全部「不一致」と見誤った。読む前にStatusが`0x1ba`（リセット解除・コア保持）になったのを確かめるか、LinkServerのGDBサーバーと`arm-none-eabi-gdb`の`x`で読む（読めないときは`Cannot access memory`と出る）
- **注意**: 他のチップ向けのイメージが`0x400`〜`0x40F`に入ると、FSECとFPROTはそのイメージのたまたまの値になる。SEC（FSECのbit1:0）が`10`以外ならセキュア（デバッガからメモリが読めない）になり、MEEN（bit5:4）が`10`ならマスイレースもできず、**戻せなくなる**。今回の`0x12`は運が良かっただけ。C444に書くイメージが本当にC444向けかを、書く前に確かめる（arduino-cliのビルドキャッシュはボードを区別しない件は、`CLAUDE.md`の「検証するとき」）

## CLAUDE.mdから移した記述（2026-11-09）

CLAUDE.mdが大きくなったので、今は効かない経緯・確認の記録・解消済みのタスクをここへ移した（ユーザーが決定）。中身は移した時点のまま（過去形・日付・「下の項目」などの参照も元のまま）。CLAUDE.mdには要点と、この節を指す一行を残した。

### v0.12.0の経緯（「プロジェクト概要」の項目）

- **v0.12.0の経緯**（`0.12.0-dev`ブランチ、2026-10-25に`main`の`29d5b37`から切り、2026-11-01にリリース）: **範囲**（2026-10-25に選び、2026-10-30に見直した。ユーザーが決定）: A4/A5の`setPins`（済み、下）、N947の`Wire2`のターゲットモードは既知の制限として確定（API_COMPATIBILITY・PIN_MAPPING_N947・`arduino_i2c.h`に書いてある）、LinkServer 26.9の件の調査（Pendingタスク9。2026-10-31に調べ、コードは変えない。下のPendingタスク9）、複数のインスタンスを持てる`Ticker`の同梱（ライブラリもクラスも`mcxTicker`、ヘッダーは`mcxTicker.h`。2026-10-30、済み。下の項目）、`Servo`をPWMの無いピンへ広げる（2026-10-30、済み。下の項目）、PWMの周期とパルス幅をtickで持つ（2026-10-30、ユーザーが決定。C444も同時に。済み。下の項目）、IDEがポートのボードを見分ける`mcx-discovery`（2026-10-31、ユーザーが決定。下の項目）。**`SoftwareSerial`・USB・r01libの名前空間は0.12.0ではやらない**。入れたものは`docs/llms.txt`（2026-10-26、ユーザーが決定）、`MsTimer2`・`TimerOne`（2026-10-27、ユーザーが決定。下の項目）、r01libの`Ticker`を`Arduino.h`から外すこと（2026-10-27、ユーザーが決定。下の項目）、r01libの`I3C`が受信FIFOに残った1バイトで止まる不具合の修正（2026-10-28、直し方はユーザーが決定。0.11.0からあった。`r01lib_I3C_demo`がN947でIBIのあと止まっていた。`i3c.cpp`の`master_irq_handler()`がSDKの割り込みの処理のあとで捨てる。経緯はDEVELOPMENT_LOG。`test_r01lib_I3C_rx_leftover`がMCXの4ボードでALL OK（2026-10-30。N236はN947のオンボードのP3T1755をD18-`MB_RX`・D19-`MB_TX`でつなぎ、**N236のI3C1のクロックを12.5MHzから25MHzに直してから**（12.5MHzではDAAが1台も見つけなかった。r01libの`I3C`はN236で初めて動いた。直し方はユーザーが決定））、A4/A5の`Wire.setPins()`と`WIRE_HAS_END`（2026-10-30、ユーザーが決定。下のPendingタスク10。`release_check/16`が実機の5ボードでALL OK）、`Servo`のPWMの無いピン（2026-10-30、ユーザーが決定。下の項目）、`mcxTicker`（2026-10-30、ユーザーが決定。下の項目）（1.0までの版の割り振りは[memo/notes_toward_1.0.0.md](../memo/notes_toward_1.0.0.md)の§9）

### v0.11.0の経緯・v0.10.0の経緯（「プロジェクト概要」の項目）

- **v0.11.0の経緯**（`0.11.0-dev`ブランチ、2026-10-18に`main`の`49fccaf`から切った）。範囲はN947のEthernet（ENET・lwIP）。同梱ライブラリは`MCXEthernet.h`でクラスの名前は公式`Ethernet`と同じ、MACアドレスは`begin(mac)`と引数なしの`begin()`（チップのIDから）の両方（2026-10-23、ユーザーが決定。memoの§6-4。2026-10-24に、公式の作例が`#include`を替えないとビルドできない件で見直し、このままにした）。
  **2026-10-23の時点（ビルドだけ）**: `libraries/MCXEthernet/`（lwIP 2.2.1とSDKのENETのport・ドライバを`ref/SDK_2_16_000_FRDM-MCXN947_network.zip`から無改変で取り込み（2026-10-24に、SDKのportの4行に型変換を足した）、自前のコードはlwIPをCTIMER2の1msの割り込みで回す）ができ、公式`Ethernet` 2.0.2の作例13本が`#include`の差し替えだけでビルドできる。
  文書（LICENSE・ライブラリのREADME・PIN_MAPPING_N947・API_COMPATIBILITY・CHANGELOG・README）と`release_check/25_ethernet_pc_N947`（PC側は`pc_check.py`）も書いた。
  **実機で確かめた（2026-10-24、N947が1枚、DHCPはMacの「インターネット共有」）**: `release_check/25`がボード側・PC側ともALL OK（1msの割り込みの最長は251µs）。作例4本も動いた（`HttpGet_N947`はMacの共有を通して`example.com`まで）。
  チップのUUIDからのMACは`02:49:20:7c:08:54`。ケーブルを抜き差ししても（10秒・1分）、挿してから1秒ほどでpingが戻る。**長時間の動作も確かめた**（2026-10-24、2時間、`WebTemperature_N947`）: 2秒ごとの`GET /json`が3491回と、10分ごとに続けて200回の`GET`が11回で、失敗も再起動も無し（200回は約2.8秒のまま遅くならない）。Macの1時間のリースは30分ごとに延長された（4回）。pingは7163回のうち3回が失われた（始めの2回と、途中の1回）。**lwIPの乱数の種はELSのPRNGから、TCPの初期シーケンス番号も乱数**（2026-10-25、ユーザーが決定。前は送り元のポートが起動ごとに同じだった）。**`millis()`・`micros()`は`setup()`の前から数える**（2026-10-25に直した。前は最初の呼び出しから数え、`delay(500)`のあとでも0だった。全ボード。`release_check/09`に項目を足し、`09`・`01`が5ボードでALL OK）。**SysTickが遅れて動いても`micros()`がずれない**（2026-10-25に直した。MCXの4ボード。前は遅れて動いた時点をミリ秒の始まりにして、次の刻みまで`micros()`が遅れた分だけ小さく読めた。lwIPの負荷で1kHzの間隔が873〜1087µsに見えていた。`release_check/09`に項目を足し、`09`・`01`が5ボードでALL OK）。**公式`Ethernet`＋W5500 Lite（モジュール）も動いた**（2026-10-24。A153で公式の作例12本、A156・N236・C444・N947で4本ずつ。配線はどのボードも同じで、RSTは2026-10-25から5ボードとも`D8`（それまではN947だけ`D8`、ほかは`D9`）。memoの§6-4a）。`stop()`を`write()`の直後に呼ぶと約200msかかる（W5500の再送の時間。API_COMPATIBILITYのEthernetの行）。**`release_check/26`（W5500、オプション）**（2026-10-25、ユーザーが決定。どのボードでも、PC側は`25`の`pc_check.py`）が5ボードでALL OK。CIのpushごとのビルドには入れず、third_partyの段でビルドする（`.github/third_party/repo_sketches.txt`）。**通信速度の測定**（`test_ethernet_throughput`と`pc_throughput.py`）、**PubSubClient（MQTT）の作例4本がmosquittoで動いた**（`MCXEthernet`とW5500の両方）、**lwIPのメモリを測って決めた**（ヒープ64KB、受信の窓4×MSS、送信のバッファ12×MSS、ENETの記述子は受信8・送信32、UDPの待ち行列16。RAMは約79KBから約133KB、PC→ボード35〜47 Mbit/s、ボード→PC約70 Mbit/s）、**対応していないもの（TLS・IPv6・Wi-Fi・pingを打つこと）を文書に書いた**（`EthernetUDP::beginPacket()`が0.0.0.0・ポート0・IPv6で0を返すよう直し、`release_check/25`に項目を足した）（いずれも2026-10-25、メモリはユーザーが決定）。**R166は実装されている**（`D5`は`INPUT_PULLDOWN`でもHIGH）。**`print()`をAVRに合わせた**: 16進などの10より上の桁を大文字に（2026-10-24）、10進以外の負の数は2の補数、基数`0`は1バイトを`write()`（2026-10-25、ユーザーが決定）。`String(n, HEX)`は小文字のまま（AVRと同じ）。`String(n, base)`の10進以外の負の数も2の補数にした（ArduinoCore-APIの`ltoa()`と同じ、2026-10-25、ユーザーが決定）。`release_check/09`が5ボードでALL OK。**リリース前の確認（2026-10-25、macOS）**: チェックリストの1〜7が済んだ（1の日付だけはマージの直前）。版は0.11.0、`docs/api/`は作り直し済み、回帰コンパイルは5ボードともfull・third_partyで失敗なし、`release_check`は全部の番号が5ボードで問題なし（流し直しはジャンパ2件とUSBの挿し直し）、IDEで5枚の書き込みとデバッグも問題なし。経緯はDEVELOPMENT_LOGの「リリース前の確認」と「リリース」。
  `test_enet_bringup_N947`（lwIPなしで、MDIOでPHYのID、リンク、DHCP DISCOVERの生のフレームとOFFER。`MCXEthernet`が動かないときに、ドライバとPHYまでを切り分ける）は、DISCOVERを1回しか送らず、Macが最初のDISCOVERに答えなかったのでFAILした。1秒ごとに送り直す形に直してALL OK。
  見直しで残した点と、lwIPの乱数にELSのPRNGを使う案はmemoの§6-4。
  `--warnings all`で取り込んだSDKのportに出ていた符号の比較の警告4件は、2026-10-23には「ファイルに手を入れずに残す」としたが、2026-10-24に4行へ型変換を足して消した（ユーザーが決定。LICENSEとライブラリのREADMEに、無改変の例外として書いた）。ライブラリに自前の短い作例を入れる（フォルダー名は`_N947`で終わる形。公式の作例はコピーしない）（どちらも2026-10-23、ユーザーが決定）。作例は`DhcpAddress_N947`・`WebServerLed_N947`・`UdpEcho_N947`・`HttpGet_N947`・`WebTemperature_N947`・`WebButtonsRgb_N947`の6本（2026-10-24、どれも実機で確認。`test_enet_bringup_N947`を含む7本とも、ユーザーがIDEからも確かめた）。pingを打つ機能（公式の`Ethernet`に無い）は入れない（2026-10-24、ユーザーが決定。pingに答えるのはlwIPがしている）。1.0までの版の割り振りは[memo/notes_toward_1.0.0.md](../memo/notes_toward_1.0.0.md)の§9。A4/A5の`setPins`（Pendingタスク10）は0.12.0で入れた
- **v0.10.0の経緯**（`0.10.0-dev`ブランチ、2026-10-15に`0.9.2-dev`として開始し、2026-10-16に名前を変えた）。範囲は、ネットワーク基底クラス（`Client`/`Server`/`UDP`/`IPAddress`、Pendingタスク8）、
  `Servo.h`の互換ライブラリ、`<avr/pgmspace.h>`、**FRDM-MCXC444**（2026-10-16、ユーザーが決定）。
  **A4/A5のI²C（`setPins`、Pendingタスク10）は0.10.0には入れなかった**（2026-10-18、ユーザーが決定。0.12.0で入れた）。
  機能の追加だけなのでパッチではなくマイナーの版にした。C444は「ビルドが通るだけ」のスパイク（`c444-spike`ブランチ、未push）の結果を見て入れると決めた。結果はmemoの§4-5で、スパイクのスタブは持ち込まず`0.10.0-dev`の上で作り直した。
  **`Servo`（`libraries/Servo/`）は5つのボードの実機で`test_Servo`がALL PASS（2026-10-18）。作例の`Sweep`と`Knob`（ポテンショメータは`A2`）も、5つのボードで実物のSG90を動かせた（2026-10-18、ユーザーが確認。C444は`D9`、MCXの4ボードは`PWM0`（N236では`D6`と同じピン））**。
  `test_Servo`をジャンパ1本（A153・A156・N947は`PWM0`-`D8`、N236とC444は`D6`-`D7`）で流す。
  **`micros()`が呼ばれるたびに割り込みを入れていた**（`__disable_irq()`/`__enable_irq()`で囲んでいたので、`noInterrupts()`の中でも）のを、PRIMASKを戻す形に直した（2026-10-18、全ボード）。
  `test_micros_noInterrupts`（配線なし）が直す前のC444で2項目FAIL（3msの間に`millis()`が0から4へ進んだ）、直したあと5つのボードでALL OK
  **リリース前の実機チェック（2026-10-18、macOS）**: 全サンプルの回帰コンパイルは5ボードともexit 0。`release_check`は5ボードで、`01`・`04`・`06`（2回）・`07`・`08`・`09`、`11`〜`14`（A156は`15`も）、`24`（4組、いずれもN947が相手）、`03`・`02`・`21`が問題なし。`test_Servo`・`test_avr_pgmspace`・`test_network_base_classes`・`test_micros_noInterrupts`も5ボードでALL PASS。`22`・`23`は2026-10-18の確認（5ボードとも）を使い、今回は流していない。5枚をつないだままの書き込みはarduino-cliとIDE（macOS）の両方で各ボードに入り、IDE内蔵デバッガ（macOS）も問題なし。流し直したのは2件で、A156の`15`（`Wire1`のジャンパを直して流し直し、ALL OK）とA156-N947の`24`（1回目は相手が答えずFAIL、そのままもう一度流してALL OK。原因は調べていない）。`21`のA153は、D1-D0のジャンパを直して`Serial1`のWARNINGが消えた。確認の間にN236・C444・N947が1回ずつUSBから消え、挿し直して戻った（原因は調べていない）。Windows・Linuxの書き込みとデバッグは、ステージング（`staging-0.10.0`）と本番の`main`のURLの両方で、ユーザーが確認して問題なし。

### 0.5以降のロードマップ方針（v0.4.2開発中に策定）

## 0.5以降のロードマップ方針（v0.4.2開発中に策定）
ユーザーから「0.5, 0.6, 0.7, 0.8ぐらいまでのプランで、足回りを固めるとかサポートするボードの数を増やすとか、数バージョン先まで手堅く進めるための順番を考えて」と依頼。以下の順序で合意（0.7以降は「まだ先の話なのであとで考える」として保留）:

- **0.5: CI（実機不要の足回り）＋ 0.4.2で予定していた確認ポイントの統合**。現状workflowは`update_package_index.yml`だけで、全サンプル×両ボードの回帰コンパイルは毎回手動（1セッションで5回手で回すこともある）——これをGitHub Actionsで自動化する。あわせて、これまで繰り返し踏んできた機械的ミス（`package_nxp_mcx_index.json`のプレースホルダー追加忘れ＝2回、`*/`によるコメント早期終了＝4〜5回、`platform.txt`の`version`系3行と`Doxyfile`の`PROJECT_NUMBER`の齟齬）もチェック対象にする。**ボードを増やすと検証コストが2倍→3倍→4倍に効くので、増やす前に自動化するという順序**（ユーザーの提案で、0.4.2の残作業＝`Wire2`のクロック実測・拡張した`test_combined_peripherals`の実機確認も0.5に含める方針）
- **0.6: 先回りの監査＋ポーティング手順の明文化**。`SPI`/`SPI1`/`Wire2`で3回続けて出た「`clock_config.c`が触れていないFlexCommがリセットデフォルトの遅いクロック源のまま残る」を、次のバグ報告を待たずに全ペリフェラル一括で洗う。N947対応の経験を`docs/porting_a_new_board.md`として書き出し、その過程で「ボード追加時に手で直す必要がある箇所」（`arduino_io.h`の`NUM_ANALOG_INPUTS`等のボード分岐、mcxPinStateの`ALIAS_NAMES`/`KNOWN_INSTANCES`、gdb-bridgeのボード別Windows exe）を可視化・削減する
- **0.7以降: 保留**（ボード追加が有力だが、時期が来てから判断）

### ボード追加候補の実態調査（この検討で判明したこと）
- **C444は「半分できている」わけではない**: `r01lib`に`CPU_MCXC444VLH`分岐はあるが、(1) `r01lib.h`で`I3C_SUPPORTED`が定義されない＝I3Cペリフェラル自体が無い、(2) `AnalogIn.h`/`PwmOut.h`にはC444分岐が**一切無い**（A153とN947のみ）。しかもC444はKinetis系でLPADC/FlexPWMではなくADC16/TPMという別ペリフェラルのため、移植ではなく新規実装が必要——`analogRead`/`analogWrite`/`analogWriteFrequency`/`tone`が全部未実装。I2Cも`fsl_lpi2c`ではなく`fsl_i2c`、Cortex-M0+でFPU無し。GPIO/Serial/I2C/SPIの骨組みだけがある状態で、単独で1バージョン分の規模（ユーザーも「その通り．手間が大きい」と同意）
- **オンボードセンサーの違い（ユーザーからの情報）**: C444とN236にはI3Cセンサーが無く、代わりに**加速度センサ**が載っている。したがってこの2ボードでの実機検証は、既存2ボードが使っている「`Wire1`(I3C)経由のP3T1755温度センサー」ではなく、プレーンI2C経由の加速度センサを使う形になる——`test_combined_peripherals`・`release_check/01`等、現状`Wire1`+`P3T1755`前提で書かれているサンプル群の設計に影響するため、0.6のポーティング手順書で扱うべき項目
- **A156はA153の兄弟、N236はN947の兄弟**で流用が効く。3枚目を足すならA156が最も安い（N236は上記の加速度センサの件が追加で乗る）
- **回路図が`ref/`に揃っている**（ユーザーが配置。`ref/`は`.gitignore`対象＝リポジトリ管理外なので、この記録が無いと存在に気づけない）: `FRDM-MCXA153.pdf`・`FRDM-MCXA156.pdf`・`FRDM-MCXC444.pdf`・`FRDM-MCXN236.pdf`・`FRDM-MCXN947SH.pdf`。ボード追加時のピン確認で参照する。**注意: NXPの回路図PDFは2カラムレイアウトのため`pdftotext`でのテキスト抽出は信頼できない**（無関係な項目が同じ行に混ざる）——N947のanalogWriteピン特定時に確立した通り、`Read`ツールでページを画像として直接開いて視認する方式を使うこと。あわせて`ref/r01lib_pin_table.xlsx`（各ピンのavailability一覧）も利用可能


### FRDM-MCXC444: RMとデータシートで見つけて直した不具合・実機で確かめたこと

- **RMとデータシートで見つけて直した不具合（2026-10-17、ビルドだけ）**: TPMの周期が65536カウントのときMODが`0xFFFF`になり、`analogWrite(pin, 255)`の`CnV`が16ビットに切り詰められて0%になっていた（上限を65535カウントにした）。
  ADC16のクロックがSDKの既定（非同期クロックの8分周、0.38〜0.91MHz）で16ビットの下限を下回っていた（バスクロックの8分周、3MHzにした）。
  SPI1にSDKの作例（SPI0用）のバスクロックを渡していて、SCKが要求の2倍になっていた（システムクロックにした）
- **実機で確かめたこと（2026-10-18）**: `examples/Arduino_compatible_API/test_bringup_C444`（配線なし、立ち上げの順を1本で）がALL OK。
  `release_check`の`01`・`06`（2回、書き込みをまたいだ保持も）・`09`・`11`（案A: D2-D3のジャンパだけ、`Serial1`の節はSKIP。2026-10-18にユーザーが決定）・`12`（D11-D12）・`13`（D8-D9・D2-D3・D4-D5・D6-D7。データの組をD0-D1から移し、サーボはD6からD7で測る。2026-10-18にユーザーが決定）、`test_Servo`（D6-D7）、`test_avr_pgmspace`（M0+でアドレスのそろっていない読み出しも）、`test_network_base_classes`がALL OK/ALL PASS。
  `22`（外付けのLM75系）と`23`（`Waveshare_TFT_Touch`の`SDBitmapViewer`）は、ユーザーが5つのボードともIDEで流して問題なし。
  `08`（配線なし。PWMはTPM0のD10・D5とTPM1のD3、D5/D6/D9の受け渡し。プルダウンはD8（D4はSW3でプルアップ付き）、`analogRead()`のあとの割り込みはA5（A0〜A3のポートBはピン割り込みが無く、A5のR27のプルアップに対しLOWに駆動して離して立ち上がりを作る））がALL OK。
  元の`test_analogWrite_pairs_and_pinMode`・`test_attachInterrupt_keeps_pinMode`（D8）・`test_digitalRead_after_analogRead`（A5、割り込みの項目のSKIPをやめた）もALL OK。
  `04`はmcxPinStateをC444に対応させて、配線なしでCONFLICT・MISMATCHなし（2026-10-18）。ライブラリは`Wire1`=`PTE25`/`PTE24`、`SPI1`・`Serial1`・`PWM0`〜`PWM5`なし、`Serial`のピンは`USBTX`/`USBRX`がD1/D0の別名なので付け替え前の値に戻す、
  GPIOと周辺機能の区別を「ALT0」から`kPORT_MuxAsGpio`（C444はALT1）にした。コアの`pin_registry_pin_name()`はC444で`PTA1`の形で名前を作る。上流（`~/dev/Arduino/mcxPinState`）にも同じ内容をコミットしてpushした（`cc472e4`）。
  `07`はCOP（ウォッチドッグ）で1000回リセットしてALL OK（約1分半。普通の書き込みは約0.2ms、詰め直しは約37ms）。
  そのため**COPを止めるのは`SystemInit()`ではなく起動コードの`ResetISR()`にした**（C444だけ`-DDISABLE_WDOG=0`）。スケッチが`mcx_sketch_sets_cop`を定義したときだけ止めずに任せ、スケッチは`SIM_COPC`を自分で1回書くまで、リセット後の既定（LPOで1024ms）のCOPを`SIM_SRVCOP`でリセットし続ける。
  テストのための内部の口で、**利用者向けの機能としては文書に載せない**（2026-10-18、ユーザーが決定。ウォッチドッグはどのボードでも文書に無い機能で、出すなら`<avr/wdt.h>`の互換などの形をC444の書き込みが1回だけの`SIM_COPC`と合わせて設計し直すことになるので、名前を約束しない。memoの§8）。`07`のCOPはMCGIRCLK（8MHzのLIRCを4分周した2MHz、コアは使っていない）で数え、LPTMRで`micros()`と比べて速さを測る。実機でのリセットの時刻は計算と0.25%以内で合った
  `21`はN947のオンボードのP3T1755を`Wire`（C444のD18-N947の`MB_RX`、D19-`MB_TX`）で読み、`Serial1`の代わりに`Wire1`の加速度センサーのWHO_AM_Iを毎周読む（D11-D12のジャンパで`SPI`、`analogWrite`はD3、`tone`はD8）。約130周回してWARNINGなし（加速度センサーのCS/WAKEはR40でD11＝MOSIにつながるが、影響は無かった）。
  `test_fault_report`は8種類のうち7種類で`error: HardFault at PC ...`がクラッシュした行を指す（M0+にはCFSRが無いので種類は出ない。割り込みの中は`in an interrupt`）。
  スタックあふれ（kind 4）は下の「スタックあふれの扱い」の形で報告される。
  書き込みはLinkServer 26.6.137で、フラッシュを正しく判定する

### FRDM-MCXC444: 実機で見つけて直した不具合・できているもの・全作例のビルド・analogRead()の電圧の確認

- **実機で見つけて直した不具合（2026-10-18）**: どれもC444の分岐か、MCXでは値の変わらない形で直した。
  - **ポートのクロック**: SDKのテンプレートの`BOARD_InitBootPins()`はPORTAのクロックしか入れず、`pinMode(RED, OUTPUT)`（PTE31）でHardFaultになった。`mcu.cpp`で5つとも入れる
  - **GPIOのALT**: KinetisはALT0が「無効（アナログ）」でGPIOはALT1（MCXはALT0がGPIO）。`DigitalInOut`がMUXを設定せず、`pinMode()`と`Serial.end()`は`pin_mux( 0 )`でGPIOに戻していたので、入出力・プル・割り込み・`tone`・`Wire`の内蔵プルアップが全部効かなかった。
    コンストラクタ（C444の分岐）でALT1にし、GPIOに戻す所は`kPORT_MuxAsGpio`（MCXでは0、C444では1）にした
  - **ADCの基準電圧**: 上のVREFHの件。`AnalogIn`はVALTHを使う（VDDAを約3.29Vと読む）
  - **`delayMicroseconds()`**: `wait_us()`の倍精度と64ビットの計算がM0+ではソフトウェアで約45µsかかり、10µsが56µsになった。M0+ではSysTickのカウンタを数える（割り込みを止めていても正しい）
  - **`delay()`**（2026-10-27に直した、ユーザーが決定）: `wait()`（`SDK_DelayAtLeastUs()`）はサイクルカウンタが無いと自分のループを数えるので、その間の割り込みの時間が上に足された。`micros()`で`delay(500)`が501.2ms、TimerOneの1kHzで502.5ms、10kHzで514.1ms（`test_MsTimer2_TimerOne`の0.5秒で504回のFAILで見つかった）。M0+では`delayMicroseconds()`と同じくSysTickのカウンタを1msずつ数える（3つとも500.005ms）。1msを超えて動く割り込みが2回の読みの間にあると、その分は数えない。MCXの4ボードはDWTを数えるので元から正しい（N947で3つとも500.005ms）
  - **I2CのSCL**: `I2C_MasterSetBaudRate()`の引数（ボーレートと元のクロック）が逆で、いつも2.4MHzだった（LPI2Cの関数は順番が逆）
  - **I2Cのリピーテッドスタート**: STOPを付けない書き込みがNAKで失敗したあとも印が残り、次の転送が失敗した（`release_check/01`のStreamの3項目）。失敗したら消す
  - **SPIのSCK**: `SPI::frequency()`が頼まれた周波数を半分にしていた（以前のバスクロックの誤りを打ち消していたもの）。2026-10-17にクロックを直したので、半分にするのをやめた
  - **TPMの`CnV`**: カウンタが動いている間、`CnV`への書き込みは周期の終わりまでバッファで待ち、その間の同じチャネルへの書き込みは捨てられる（RMのとおり。読み戻すと書いた値が返るので、読んでも分からない）。
    1周期に2回の`analogWrite()`の2回目と、D5/D6/D9の取り合いで後から来たピンのデューティが効かなかった。
    **TOF（オーバーフローのフラグ）は、`STATUS`・`SC`のどちらに書いても実機で消えないことが多く**（消えた回もある。理由は分からない）、使えない。
    そこで書いた時点の`CNT`・`MOD`・分周比から周期の終わりの時刻を出し、それより前の書き込みは覚えておいてSysTick（`pwm_tpm_service()`）が書く。同じ値は書かない。
    **その時刻の計算が、読んだ`CNT`が`MOD`より大きいと負になり、約89秒先になっていた**（2026-10-18、`release_check/08`で発見）。その間の書き込みは覚えたまま書かれず、TPM0のチャネルが止まって見えた。
    `MOD`は読むと書いた値が返るが、効くのは次の周期からなので、周期を短くした直後は古い周期の途中で`CNT`が新しい`MOD`を超える。止めて0にした直後の`CNT`も古い値を返した。
    いまは上限の見積もりにした（`MOD`を書いた直後の1周期は古い`MOD`も見る。`CNT`が`MOD`を超えていれば0xFFFFまで数えて折り返す分を足す）。
    **`MOD`も同じバッファで、1周期に2回書くと2回目が捨てられる**ので、`CnV`と同じく覚えてSysTickで書く（`set_mod()`）。`analogWriteFrequency()`を続けて2回呼んで、後の周波数になることを実機で確かめた
- **できているもの（2026-10-16、ビルドだけ。上の項目以外は実機は未確認）**: `variants/frdm_mcxc444/`（`README.md`に出どころ）、`boards.txt`（デバッグまで）、`gdb-bridge`の`c444.cfg`、
  `micros()`（SysTick。`__ARM_ARCH_6M__`で分ける）、HardFaultの報告（PCだけ）と`semihost_hardfault.c`（M0+ではスタックしたPCがフラッシュの中のときだけBKPTを見る）、
  `Serial`（`USBTX`/`USBRX`が`D1`/`D0`なので、ピン番号の付け替えの前に生の値を取る）、`Wire`/`Wire1`、`SPI`（r01libに無かった`bit_order()`を足し、CSは転送ごとに動かさずスケッチに任せる。MCXのボードと同じ）、`analogRead`（ADC16、16ビット、校正）、
  `analogWrite`/`analogWriteFrequency`（TPM、D5/D6/D9の取り合い）、`tone`（PITのチャネル0）、`EEPROM`（FTFA、16バイト単位、フラッシュの最後の8KB、命令の間は割り込みを止める）、`Servo`。
  `PIN_MAPPING_C444.md`・README・API_COMPATIBILITY・CHANGELOG・LICENSE（`startup_mcxc444.cpp`のFOPTの変更）・`docs/porting_a_new_board.md`
- **全作例のビルド（2026-10-18）**: CIと同じ`compile_examples.sh frdm_mcxc444 full`で107本のうち96本が通り、8本は他のボード専用で飛ばす。
  `#error "This sketch has no settings for this board yet"`が残っている作例は、どれもC444の分岐を持っていて、`#error`は知らないボードの`#else`にあるだけ。
  落ちたのはmcxRCServoの作例3本（`PWM0`）だけで、C444では`D3`（TPM1を独占できるので、サーボの50Hzがほかのピンの周期とぶつからない）を使う形に直し、READMEにC444のピンの表を足した。
  上流（`~/dev/Arduino/libraries/mcxRCServo`）と同梱のコピーの両方に入れ、5つのボードでビルドが通る。CIのボードの表（`regression_check.yml`）にC444を足した。
  実物のサーボで3本ともC444の`D3`から動くことをユーザーが確かめた（2026-10-18。SG90はボードの5V、FS90Rは別の電源）。READMEにも書いた
  `release_check/02`は波形もユーザーが確かめて問題なし（2026-10-18）
- **`analogRead()`を既知の電圧で確かめた（2026-10-18）**: `examples/Arduino_compatible_API/test_analogRead_precision_C444`（16ビットで64回の平均・最小・最大と、ADCの内部の入力）。
  定電圧源の1Vを`A2`へ入れ、テスターで`A2`=0.97V、3.3V（VDDA）=3.27Vのとき、読みは平均19516で、3.27V換算で0.974V（テスターの桁の範囲で一致）。
  GNDは2カウント、3.3Vは65526（フルスケールより9低い）。内部のVREFLは2.6、VALTHは65514、バンドギャップは19910（3.27V換算で0.994V、データシートは0.97〜1.03V）。
  外の入力の1回の中のばらつきは約300カウントで、バンドギャップ（約30）の10倍（定電圧源と配線のノイズと見ている。切り分けはしていない）。
  スケッチの換算の定数を`VREF`にするとビルドが止まる（`MCXC444.h`のVREFペリフェラルのマクロ）

### 動作確認済み（APIごとの表）

| API | 状態 | 備考 |
|---|---|---|
| GPIO / digitalWrite / digitalRead | ✅ | |
| Serial | ✅ | |
| Serial.flush() | ✅ | v0.2.1で追加。Serial1@9600bpsで実測値と理論値を比較し実機確認済み |
| Serial.peek() | ✅ | v0.2.1で追加。Serial1ループバックで実機確認済み |
| Serial Stream系（setTimeout/readBytes/readBytesUntil/parseInt/parseFloat/find） | ✅ | v0.2.1で追加。Serial1ループバックで実機確認済み、タイムアウトパスも実測 |
| analogReference / analogRead・WriteResolution / yield / ctype.h系 | ✅ | v0.2.1で追加。実機確認済み（A0の10bit/12bit比較、ctype.h系は既知文字で検証） |
| SPI.end / transfer16 / bitOrderバグ修正 | ✅ | v0.2.1で追加・修正。MOSI-MISOループバックで実機確認済み |
| Wire.setClock | ✅ | v0.2.1で追加。オンボードP3T1755で実機確認済み |
| Serial.readString / readStringUntil、String::reserve/getBytes/toCharArray/startsWith(offset) | ✅ | v0.2.1で追加。Serial1ループバック＋純粋ロジック検証で実機確認済み |
| SPI.setBitOrder/setDataMode/setClockDivider、String 64bit（long long/unsigned long long） | ✅ | v0.2.1で追加。MOSI-MISOループバック＋純粋ロジック検証で実機確認済み |
| Serial print BIN基数バグ修正（Serial・String両方）、Serial.write全オーバーロード、attachInterrupt LOWモード | ✅ | v0.2.1で修正・追加。全項目実機確認済み（LOWモードは長押しでカウンタ374,533回増加を確認） |
| PROGMEM/pgm_read系、F()/String対応、ARDUINO/ARDUINO_ARCH_*マクロ | ✅ | v0.2.1で追加。実機確認済み。0.10.0で`<avr/pgmspace.h>`（`_near`/`_far`、`_P`/`_PF`系の関数など）を足し、PROGMEMのマクロは`Arduino.h`からそこへ移した。`test_avr_pgmspace`でA153・N947確認 |
| Wire.end、Serial.find(len)/findUntil、Serial.availableForWrite、INPUT_PULLDOWN、OUTPUT_OPENDRAIN | ✅ | v0.2.1で追加。実機確認済み（`Wire.end()`はI3C使用時のBusFaultバグを修正後に確認） |
| String operator+数値版/F()、Printable、NOT_AN_INTERRUPT、digitalPinToPort/BitMask+portOutput/Input/ModeRegister | ✅ | v0.2.1で追加。実機確認済み（fast GPIOレジスタ直接操作がD2-D3ジャンパで正しく動作、Printableカスタムクラスの出力を視覚確認） |
| Print/Stream抽象基底クラス（新設） | ✅ | v0.2.1で追加。実機確認済み——ハードウェア非依存のPrint派生クラス、Stream&への多態性、print()/println()の実バイト数返却、Printableのn+=p.print(x)イディオムすべて動作確認 |
| サードパーティライブラリ互換性（ArduinoJson/LiquidCrystal/DHT/NeoPixel/OneWire/Adafruit BusIO/Adafruit Unified Sensor） | ✅ | v0.2.1で最小スケッチのコンパイルを確認。0.7.0で各ライブラリの**同梱サンプル全47本×両ボード**に広げて再確認し、`BitOrder`の本物のenum化とavr-libcの文字列関数・`M_`定数の宣言を追加した。残る失敗8本は、BLE（4本）、ADXL343ドライバ（1本）、Ethernetが要求する`Client.h`（3本、coreにネットワーク基底クラスが無い）。0.10.0でネットワーク基底クラスと`<avr/pgmspace.h>`を足し、公式`Ethernet`の作例13本・ArduinoJsonのEthernet系3本・PubSubClientの4本が4ボードでビルドできることを確かめた（PubSubClientは`pgm_read_byte_near()`で止まっていた。`mqtt_stream`は外部の`SRAM.h`が要るので対象外）。公式のServoはライブラリ側のアーキテクチャ非対応で使えないので、0.10.0で同じAPIの`Servo`を同梱した（公式が入っていても、ビルドは同梱のほうを選ぶことを確認）。ライブラリはスクラッチパッドに`ARDUINO_DIRECTORIES_USER`で入れたので、`~/Documents/Arduino/libraries`には無い |
| Wire (I2C) | ✅ | |
| Wire1 (I3C, I2Cモード) | ✅ | オンボードP3T1755で確認、重大バグ修正済み。A156の`Wire1`はI3CではなくMikroBusの`LPI2C3`（0.8.0） |
| SPI | ✅ | |
| attachInterrupt | ✅ | |
| detachInterrupt | ✅ | v0.2.1で追加。SW2を使った実機確認済み |
| analogRead | ✅ | LPADC。A153は`A0`-`A3`、N947は`A2`-`A5`、A156は`A0`-`A5`（`A4`・`A5`はR75・R76を外したボードで）、N236は`A0`-`A2`・`A4`・`A5`（`A3`は`-1`）。AVRと同じく`0`-`5`も`A0`-`A5`（0.9.1から。`test_analogRead_channel_numbers`と`release_check/08`で4ボード確認。D0-D5はどのボードでも`A`ピンと別のピンでADCも無いので、前に動いていた呼び出しの意味は変わらない） |
| analogWrite (PWM) | ✅ | A153・A156はFlexPWM0、N947・N236はFlexPWM1。`PWM0`-`PWM5`と、A156・N236の`D3`/`D5`/`D6`/`D9`（A156はFlexPWM1、0.9.0）。組の周期は組ごとに共有（0.9.0で直した） |
| millis / micros | ✅ | SysTick(1ms) + DWT |
| delayMicroseconds | ✅ | wait_us()ベース、v0.2.1で追加 |
| tone / noTone | ✅ | CTIMER0, 任意のデジタルピン |
| Serial1（A153・A156はD0/D1、N947はMikroBusの`MB_TX`/`MB_RX`）、Serial2（A156だけ、MikroBus、0.8.0） | ✅ | 入力バッファ有効化・RX割り込み・available()の3バグ修正後、実機ループバックで確認 |
| shiftOut / shiftIn | ✅ | 割り込みベースの相互検証で確認 |
| pulseIn / pulseInLong | ✅ | |
| random / randomSeed | ✅ | |
| UNO R3/R4互換マクロ・定数一式 | ✅ | `release_check/09`の「compat macros」節で実行時に値を確認（0.8.0までは`01`） |
| String クラス | ✅ | 独自実装（WString移植ではない）。連結・数値変換・検索・置換・大小文字変換・trim等を実機確認、全項目OK |
| EEPROM（0.7.0） | ✅ | 1KB、内蔵フラッシュの末尾。`release_check/06`（API・書き込み・リセット後と書き込み後の保持）と`07`（ウォッチドッグで書き込み中に1000回リセット）で両ボード確認。CLIの`upload`とgdbの`load`、IDE（macOS）の書き込みボタンとDebugボタンで消えないことも確認 |
| Wire.setWireTimeout / getWireTimeoutFlag / clearWireTimeoutFlag（0.7.0） | ✅ | LPI2Cのピンlowタイムアウト。`Wire`・N947の`Wire2`・A156の`Wire1`（A153・N947の`Wire1`はI3Cで無効）。`release_check/14`（ジャンパ）で3ボードとも確認。C444（0.10.0）はKinetisのSMBusのSCL low timeoutで、SCLだけを見る。`14`で確認 |
| I2Cターゲット（スレーブ）モード（0.7.0） | ✅ | `Wire`とA156の`Wire1`（A153・N947の`Wire1`とN947の`Wire2`は`begin(address)`で止まる）。自分自身をターゲットにする形（`release_check/01`）と2枚接続（`release_check/24`）で確認。C444（0.10.0）は自分のターゲットを呼べないので、`24`だけで確認 |
| Wire: begin()のオーバーロード・内部プルアップ・Stream化・5引数requestFrom・バッファ上限（0.7.0） | ✅ | `test_Wire_begin_address`と`test_Wire_Stream_requestFrom5`で両ボード確認（後者は`release_check/01`に統合） |
| Serial.begin(baud, config) / end() / serialEvent（0.7.0） | ✅ | 12形式をRXピンからビット単位で読んで確認（`release_check/11`に統合） |
| AVR互換の補助関数（0.7.0） | ✅ | `itoa`/`dtostrf`/`word`/`_BV`/`analogReference`の定数/`HardwareSerial`/avr-libcの文字列関数/`M_`定数/`SDA`・`SCL`/`BitOrder`のenum化。`test_avr_compat_helpers`（`release_check/09`に統合、0.8.0までは`01`。単体でもA156を含む3ボードでALL PASS） |
| print(double)・String(double)の丸め（0.7.0） | ✅ | `test_print_float_rounding`で3ボード確認（A156は0.9.0の開発開始時。代表的な項目は`release_check/09`にも入っている） |
| panic()のメッセージ・HardFaultの報告・スタック上限（0.7.0） | ✅ | `error: ...`をUSBシリアルへ。`test_fault_report`で8種類のクラッシュを3ボード確認（A156は0.9.0の開発開始時。FPUのあるA156でもPCが正しい行を指す）。スタックはヒープの終わりで`MSPLIM`により止まり、IDEの「ローカル変数で使える」表示はその量と一致する |
| 複数ボード同時接続での書き込み・デバッグ（0.7.0、0.8.0で3枚） | ✅ | macOS（IDEとarduino-cli）、Windows・Linux（IDE、`0.7.0-rc1`のステージング経由）の全てで、2枚つないだままの書き込み（ポートを切り替えてそれぞれ）とデバッグ（1枚ずつ順番に）を確認。0.8.0で、A153・N947・A156の3枚をつないだまま3つのボードを同時にデバッガで動かせることを、macOS・Windows・Linuxの全てで、ステージング（`staging-0.8.0`）と本番の`main`のURLから入れた両方で確認（A156のプローブは`Device`列が空） |
| 上記全機能の同時使用 | ✅ | `test_combined_peripherals.ino`（Serial1込み）で実機確認済み。WARNINGなし、`serial1`ループバック欠落なし |
| ボードマネージャーインストール | ✅ | v0.1.5時点で確認済み。v0.2.0リリース後、実際にGitHubの`package_nxp_mcx_index.json`経由でBoards Managerからインストールし直し、macOS/Windows 11双方でビルド・書き込み・実行まで動作確認済み |

（v0.2.0の機能開発・デバッグ自体はmacOS実機で実施。リリース後のBoards Managerインストール検証はmacOS/Windows 11の両方で実施）

### 残りのPendingタスク: 解消済みの項目（1・3・4・5・8・11）

1. ~~Linux対応の実機検証~~ **解消済み（v0.2.2で確定）**: v0.2.1リリース後の実機検証で、ファイル名の大文字小文字ミスマッチ（`arduino.h`/`Arduino.h`、`spi.h`/`SPI.h`）によりLinuxでビルドが失敗することが判明・修正し、v0.2.2としてリリース。Linux実機（Ubuntu系）でBoards Manager経由インストール〜Blinkスケッチのビルド〜書き込み〜実行まで成功を確認済み。README.md/TUTORIAL.md/TUTORIAL.ja.mdの「未検証」表記もすべて「macOS, Windows 11, Linuxで検証済み」に更新済み
3. ~~`examples/tests/GPIO_NXP_Arduino`の不要なgitlinkエントリの整理~~ **解消済み**: `git ls-files --stage`で`160000`（gitlink）エントリが残っているのに`.gitmodules`が存在しないと判明（外部クローンの誤`git add`の名残）。`git rm --cached`でインデックスから除去し、他4つの外部ライブラリクローンと同様`.gitignore`に追加
4. ~~v0.3.0リリース~~ **完了**: 2026-08-16リリース。詳細は[docs/DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md)の「リリース前最終チェックとv0.3.0リリース完了」節
5. ~~SDライブラリビルド時の`-Waddress-of-packed-member`警告~~ **解消済み（v0.3.1で対応）**: `platform.txt`の`compiler.cpp.flags`に`-Wno-address-of-packed-member`を追加して警告クラス自体を抑制。純粋な診断抑制フラグ（`-W`系）でコード生成には一切影響しないため、プリビルド`.a`の再ビルドや実機再検証は不要と判断——両ボードで`SDBitmapViewer`（`SD`ライブラリ使用）をコンパイルし、警告が完全に消えたことを確認
8. ~~ネットワーク基底クラスの実際の通信~~ **0.11.0のN947のEthernetで確かめた**（2026-10-24、`release_check/25`）。以下はそれまでの記録。
   **ネットワーク基底クラス（`Client`/`Server`/`UDP`/`IPAddress`）は0.10.0で入れる**（2026-09-26、ユーザー判断で0.7.0は見送り。2026-10-15に0.9.2と決め、2026-10-16に0.10.0へ）。
   無いため`Ethernet`ライブラリが`Client.h`で止まる（ArduinoJsonのEthernet系サンプル3本もこれで失敗）。
   **0.10.0-dev（旧0.9.2-dev）で4つのクラスを書いた**（`cores/arduino/arduino_api/`の`Client.h`・`Server.h`・`Udp.h`・`IPAddress.{h,cpp}`）。AVRと同じく`Arduino.h`からは読み込まない。
   `IPAddress`はArduinoCore-APIと同じくIPv4とIPv6を持つ。`test_network_base_classes`がA153・N947の実機でALL PASS、ライブラリの作例は4ボードでビルドが通る。残りは下の「実際に通信できるまで」
   入れるときは、ArduinoCore-APIのソースがLGPLなのでコピーせず自前で書く。
   仮想関数のシグネチャはArduinoCore-APIと完全に一致させる（派生ライブラリがそのままビルドできるように）。
   W5500系シールドなどで**実際に通信できるまでを確認**すること（コンパイルだけでは対応済みにしない。
   **0.11.0のN947のEthernetでの確認でこれを満たすとみなし、クラスそのものは0.10.0で出す**（2026-10-18、ユーザーが決定。0.10.0での確認は`test_network_base_classes`の実機と、ライブラリの作例のビルドまで）
11. ~~リリースzipにライセンスの文書が入っていない~~ **0.12.0で入れた**（2026-10-31、形はユーザーが決定）: `hardware/nxp/mcx/`に`LICENSE`と`THIRD_PARTY_NOTICES.md`の写しを置き、hygieneの`license-copies`が直下と同じ中身で追跡下にあることを毎push見る。`MCXEthernet`のREADMEは写しを指す（`../../LICENSE`）。`THIRD_PARTY_NOTICES.md`に、パスの読み方と、gdb-bridge・mcx-discoveryのバイナリに入るGoの標準ライブラリの条文（BSD-3-Clause）を足した。以下はそれまでの記録。zipは`git archive --prefix=mcx/ HEAD:hardware/nxp/mcx`で作るので、リポジトリの直下の`LICENSE`と`THIRD_PARTY_NOTICES.md`（0.12.0で`LICENSE`から分けた）は入らない（今までの版も同じ）。`MCXEthernet`のREADMEのリンク（`../../../../../LICENSE`）もzipの中では切れる。案は、`hardware/nxp/mcx/`に写しを置き、hygieneで同じ内容かを見張るなど。形はまだ決めていない

## v1.0.0（`0.15.0-dev` ブランチ、2026-11-30に`0.14.0-dev`の`0b715c5`から切った。0.15.0は仮の番号で、出す版は1.0.0）

変更の一覧と理由は[CHANGELOG.md](../CHANGELOG.md)の1.0.0の節にある。

### 入れたもの（2026-12-06）

0.14.0で非推奨にした名前を外した。`RED`・`GREEN`・`BLUE`（`LEDR`・`LEDG`・`LEDB`が同じ位置に入る）と、`SPI_*`・`ARD_*`（`ArduinoPinNum`の`ARD_*`の位置に内部用の`MCX_SPI_*`が入り、`PWM0`〜`PWM5`の番号が4つ下がった）。`mcxPinState`は`SHOWN_AS`で、LEDとSPIのピンを`LEDR`・`SS`・`MOSI`などの名前で表示する。`platform.txt`を1.0.0に上げた。

### リリース準備（項目1〜6、2026-12-06）

- 文書の監査で出た指摘を直した（13ファイル。N947とA153のピン図2枚はユーザーが直した。ほかの6枚の図は確かめて、合っていた）
- 全サンプル×全ボードのビルドは失敗なし（A153 112件、N947 127件、A156 113件、N236 112件、C444 114件）。サードパーティーのライブラリのビルドも想定どおり。サイズの基準は、外した名前の分（フラッシュが16〜172バイト減）だけ更新した
- Adafruit NeoPixelのPR #476は開いたまま。1.0.0のドキュメントは、マージ前の書き方のままにすると決めた
- LinkServerとprobe-rsに新しい版は無い（probe-rsは0.32.0）

### 実機での確認（項目7、macOS、2026-12-06）

どれもコアは`0.15.0-dev`（`platform.txt`は1.0.0）。arduino-cliで書き込み、シリアルの出力で見た。

- **`0n`**: `01`・`04`・`06`（2回）・`07`（1000回のリセットで失敗0）・`08`・`09`・`0A`は5ボードともOK。`02`は5ボードとも目視で問題なし。`03`は5ボードとも通った
- **`1n`**: `11`〜`16`は全ボードで通った（`15`はA156）
- **`2n`**: `21`は5ボードともWARNING 0行（N236とC444はN947のセンサーを借りた）。`22`は5ボードとも`stop=false`・`stop=true`の読みがOK（23.8〜25.0℃）。`23`（`Waveshare_TFT_Touch` 1.3.3の`SDBitmapViewer`）は5ボードとも表示・タッチ・速さがOK（書き込みの直後の`SD.begin()`の失敗は今回は出なかった）。`24`はN947を相手に4組ともALL OK。`25`はボード側・PC側ともALL OK（lwIPの1msの割り込みは最長410us）。`26`（W5500、任意）も5ボードともALL OK
- **IDEのDebugボタン**: 5ボードをつないだまま、5ボードとも動いた（ユーザーが確認）
- Windows・Linuxは、ステージングで確かめる

起きたことと対策:

- A156でprobe-rsがプローブを開けず、書き込めないことが3回あった（`Could not determine a suitable packet size for this probe`）。USBを挿し直すと直った。N236でも並列の書き込みで1回、プローブが見つからなかった。0.14.0でも同じ症状が出ていて、コードの不具合の兆しは無い
- C444で、`01`を流したあとに、LinkServerが`Could not connect to core`で書き込めないことがあった。USBを挿し直すと直り、再発しなかった。原因は調べていない
- 書き込みの前に、狙ったボードのポートが一覧にあるかを確かめる。無いまま流すと、つながっている別のボードに書いてしまう（`26`のN236で、N947にN236用のバイナリが書かれた。N947は書き直して戻った）
- シリアルを読む自作のスクリプトを複数動かすと、同じポートを取り合って出力が崩れる。ボードの不具合と取り違えない

### リリース（2026-12-06）

`main`を`0.15.0-dev`の`61f0783`へfast-forwardした（CIは成功）。タグ`1.0.0`（注釈なし）を`61f0783`に打ち、GitHub Releaseに`mcx-arduino-core-1.0.0.zip`（SHA-256 `4bef2f28aa49b2bca341331a1f0c2ba727ba1557cbeb5501fcabb26b134038df`、19006582 bytes。`git archive --prefix=mcx/ 61f0783:hardware/nxp/mcx`）を添付した。公開先からダウンロードしたものが手元と同じことを確かめた。probe-rsは0.32.0のままなので、Windows用のzipは作り直さなかった。

`staging-1.0.0`に索引のエントリと、`CLAUDE.md`の現在のリリースの更新（`5ea2e4a`）を入れ、macOS・Windows・Linuxでステージングの索引から確かめて、どれも問題が無かった（ユーザーが確認）。`main`を`5ea2e4a`へfast-forwardし、`update_package_index.yml`を`main`で流した（成功、追加のコミットは無し）。公開の索引に1.0.0のエントリがあり、値が公開のzipと同じことと、Pagesの`llms.txt`とAPIリファレンスが出ていることを確かめた。 本番の索引（`main`）からも、macOS・Windows・Linuxでインストール・書き込み・デバッグに問題がなかった（ユーザーが確認）。

## v1.0.1（`1.0.1-dev` ブランチ、2026-12-14に`main`の`9dcab8b`から切った）

### LinkServer 26.12.162（2026-12-14）
- ユーザーが26.12.162を入れた。最初はIntel版（x86-64）を入れていたので、Apple silicon版（arm64）に入れ直してから確かめ直した（Intel版でも結果は同じだった）
- A153（リリース確認用の`PZU5XXMWG442Y`）: 39,820バイトの`hello_world`は、26.9.130では「Attempt to load into missing flash area」で書けず（比較のため）、26.12.162では書けた（`Loaded 0x9B94 bytes`、`flash verify`も一致）
- 5ボード（A153・N947・A156・N236・C444を同時につないだ状態）: `arduino-cli upload`（A153・N947・A156・N236はUpload method → LinkServer、C444は既定）で、`upload.sh`が26.12.162を選び、どれも書けて`Hello, world!`が出た。26.9を避けたという表示は出なかった。スケッチは38〜43KB
- デバッグ: ユーザーがArduino IDEのDebug（Upload method → LinkServer）でA153を確かめた（Boards Managerの1.0.0の`gdb-bridge`。版を選ぶ処理はこのブランチと同じで、変えたのは26.9しか無いときの案内だけ）
- 26.12は、自分より古い版の`redlinkserv`が残っていると止めてから動く（`Killed redlinkserv v26.6, assumed incompatible`）
- 26.12から、MCU-LINKのファームウェア（このA153は3.128）が同梱の3.178より古いという`INFO`が出る。書き込みには関係しない
- 直したもの: READMEの注意書き（26.6.137の直接のURLの表を外し、26.12.162以降を勧める）、`upload.sh`・`upload.bat`・`gdb-bridge`の、26.9しか無いときの案内とコメント、API_COMPATIBILITY・`porting_a_new_board.md`の一言。26.9を避ける仕組みは残す
- `gdb-bridge`の5つのバイナリを作り直した（`CGO_ENABLED=0 go build -trimpath -ldflags="-s -w"`、go1.27.3）。`main`のソースを同じ手順で作ると、コミットしてあるバイナリとの違いはgitの情報（`vcs.*`）だけだった
- `edd2b81`では英語のREADMEだけを直し、`README.ja.md`は26.6.137を勧めたままだった。次の項目で直した（対策: README・TUTORIALを直したら、英日の両方を`grep`で突き合わせる）

### README・TUTORIALの読みやすさ（2026-12-14）
- ユーザーが「読みにくい」と言い、6点を直した（英日とも）。README: 対応ボードの表に「Before you start」の列を足し、A156・N236・C444の注意の引用ブロックを外した（詳細はピン配置の文書にあることを確かめた）。「Uploading and debugging」を表1つと、「On Linux」「Installing LinkServer」の小節にした。Architectureのツリーと、ArduinoCore-zephyrが収まらない理由を`<details>`で畳んだ。`examples/`の案内はDocumentationへ移した
- 書き込み・デバッグの失敗時の案内が指していたREADMEのアンカー`#nxp-linkserver-required-for-uploading-and-debugging`は、もう無い見出しだった。新しい`#installing-linkserver`に変え、`gdb-bridge`を作り直した
- TUTORIAL: 1.7のボードごとの箇条書きを外し、各節のスケッチの直前の注意書きにまとめた（2.6のN947・N236、2.7のN947、2.11のA156は1.7にしか無かったので足した。2.7と2.16の注意書きはコードの後ろから前へ移した）。トラブルシューティングを3.1〜3.7の見出しにし、目次に載せた
- 英日の見出しの数（README 14、TUTORIAL 55）と、ボードごとの注意書きの数（11）がそろっていること、README・TUTORIALへのアンカーのリンクがすべて実在する見出しを指していることを確かめた（GitHubの見出しのIDの規則をまねたスクリプトで）。pushしたあと、ユーザーがGitHubの`1.0.1-dev`で表示を確かめた（`0d0ee2b`）

### Windowsで0.12.0から1.0.0へ上げられなかった件（2026-12-22）
- **症状**（ユーザーの報告、WindowsのIDEの写真）: Boards Managerで0.12.0から1.0.0へUPDATEすると、`Error upgrading platform: removing platform files: unlinkat ...\hardware\mcx\0.12.0\tools\mcx-discovery\mcx-discovery-windows-amd64.exe: Access is denied`。arduino-cliは入れた1.0.0を消して戻し、0.12.0は「installed」のまま残ったが、消すときに先に消えたファイルがあれば壊れている
- **原因**: 0.12.0から`mcx-discovery`をプラットフォームのフォルダーに入れ、`platform.txt`の`pluggable_discovery.mcx.pattern`で走らせていた。IDEは入っているプラットフォームのdiscoveryを動かし続け、Windowsは動いている`.exe`を消させない。macOS・Linuxは動いているファイルも消せるので起きない。これまで3OSで確かめていたのは新しく入れる流れだけで、Windowsで上げる流れは試していなかった
- **arduino-cliのソースで確かめたこと**（1.5系、`install_uninstall.go`）: 上げるときは、新しい版を入れてから古い版を消し、消せなければ新しい版を消して失敗にする。要らなくなった古いツールは、消せなくても失敗にしない（エラーを返さない）。`pluggable_discovery.required.N=PACKAGER:TOOL`は、そのツールの入っている一番新しい版の`<フォルダー>/<ツール名>`を走らせる。索引の`discoveryDependencies`は版を持たず、索引の一番新しい版が入る
- **直し方**（ユーザーが決定）: `mcx-discovery`を索引の`tools[]`のツールにし、`platform.txt`は`pluggable_discovery.required.2=nxp:mcx-discovery`にした。ソースとバイナリはリポジトリの直下の`tools/mcx-discovery/`へ移し（`launch.sh`は要らなくなった）、リリースzipには入らない（作り直したzipは19MBから12.6MBになった）。ツールの版はそのバイナリを最初に載せるリリースの版（1.0.1）で、アーカイブ5つはそのリリースに添付する。`.github/scripts/mcx_discovery_tool.py`がアーカイブ（圧縮しないzip、日付を固定。`LICENSE`にこのプロジェクトとGoの条文）と索引のエントリを作り、hygieneの`mcx-discovery-tool`が、索引の一番新しいエントリが今のバイナリから作ったものと同じかを毎push見る（バイナリを作り直して版を上げ忘れると落ちる）。`--package-index`では、出す版の`platforms[]`のエントリに`discoveryDependencies`があるかを見る（`package-index-discovery`）
- **確認**（macOS、arduino-cli 1.5.1、データのフォルダーを分けて）: 作業ツリーから作ったzipと、ツールのURLをローカルのHTTPサーバーに向けた索引で、本物の1.0.0を入れてから1.0.1へ`core upgrade`した。`mcx-discovery` 1.0.1が`packages/nxp/tools/mcx-discovery/1.0.1/`に入り、`board list`でA153のポートが前と同じく`FRDM-MCXA153 (mcx-arduino-core)`になった。A153向けのビルドも通った。Windowsで動いているdiscoveryを抱えたまま上げる流れは、下の試験用リリースで確かめた
- **Windowsでの確認**（2026-12-22、ユーザーのWindows 11とIDE）: 公開リポジトリに試験用のプレリリース`wintest-1.0.1`（`4db1896`、`platform.txt`の`version=`だけを`1.0.1-rc.N`に替えたzip3つと、Windows用のツールのアーカイブ`1.0.1-rc.1`・`rc.2`）と、索引だけを置いたorphanのブランチ`wintest-1.0.1`を作った（ユーザーが決定）。索引は2段階で、段階Aはコアのrc.1・rc.2とツールのrc.1、段階Bはコアのrc.3とツールのrc.2を足したもの
  1. 1.0.0からrc.1へのUPDATEは、#7と同じ「Access is denied」で失敗し、IDEを閉じて`hardware\mcx\1.0.0`を消し、入れ直して抜けられた（READMEの手順）
  2. rc.1で、`packages\nxp\tools\mcx-discovery\1.0.1-rc.1\`に`mcx-discovery.exe`（3,025,408バイト、リポジトリのバイナリと同じ大きさ）と`LICENSE`が入り、ポートにボード名が出た（`.exe`の無い名前から起動できる）
  3. IDEを開いたまま、rc.1からrc.2へのUPDATEが通った（今回の直しの本題）
  4. 索引を段階Bにして、rc.2からrc.3へ（ツールもrc.2に上がる）のUPDATEが通り、ポートにボード名が出続けた
- **踏んだこと**: 段階Bをpushしたあと、IDEを起動し直してもrc.3が出なかった。raw URLはもう段階Bを返していたので、IDEが`Arduino15\package_nxp_mcx_index.json`に保存した古い索引を使い続けていたと見た。IDEを閉じてそのファイルを消し、起動し直すと出た。同じ索引のURLの中身を替えて確かめるときは、各OSでこのファイルを消してから起動する
- **1.0.0以前から上げる1回は避けられない**（消せないのは古い版のフォルダーにある`.exe`なので）。README（英日）のInstallationに、IDEを閉じて古い版のフォルダーを消してから入れ直す手順を書いた
- **開発の環境**: `-dev`のsymlinkのプラットフォームは索引に無いので、ツールは`mcx_discovery_tool.py install`で`Arduino15/packages/nxp/tools/mcx-discovery/<版>/`に写す（`workflow.md`）

### 0.12.0〜1.0.0から1.0.1へ、手作業なしで上げられるようにした（2026-12-22）
- **きっかけ**: 1.0.1を入れる前の0.12.0〜1.0.0のWindowsユーザーに、もっと簡単に上げる方法を出したい（ユーザー）。上の直しのままでは、1.0.0以前から上げる1回は、IDEを閉じて古い版のフォルダーを消す手作業が要った
- **使った仕組み**（arduino-cliの`install_uninstall.go`で確かめた）: 上げるときは、足りないツールを入れ、そのたびにツールの`post_install.bat`（Windows。ほかは`.sh`）を走らせ、そのあとで新しいコアを入れて古いコアを消す。`post_install`はツールのその版を初めて入れたときだけ走る。arduino-cliは対話の無い実行では飛ばす（`--run-post-install`で走る）が、IDEのBoards Managerでは走る
- **直し方**（案Aとしてユーザーが決定）: `tools/mcx-discovery/post_install.bat`をWindowsのアーカイブにだけ入れた。`taskkill`で`mcx-discovery-windows-amd64.exe`を止め（新しいツールは`mcx-discovery.exe`なので止まらない）、`packages\nxp\hardware\mcx\*\tools\mcx-discovery\`の古い`.exe`を消す（止めた直後はファイルを放していないことがあるので、1秒ずつ最大5回）。IDEがその間にdiscoveryを起動し直しても、ファイルが無いので空振りする。失敗しても終了コードは0で、上げる流れは止めない。パスに`)`があっても壊れないよう、くり返しは`( )`のブロックでなくラベルで書いた。1.0.0の索引のエントリにツールを足す案（案B）は、出したエントリを書き換えて1.0.0の全員に影響しうるので採らなかった
- **Windowsでの確認**（ユーザーのWindows 11とIDE）: 試験用のプレリリース`wintest2-1.0.1`（タグは`eb4ef90`、添付は作業ツリーから作ったコア`1.0.1-rc.4`のzipと、`post_install.bat`入りのツール`rc.4`のアーカイブ）と、索引だけのブランチ`wintest2-1.0.1`で、0.12.0からも1.0.0からも、IDEを開いたまま`rc.4`へのUPDATEが通った（1.0.0からの回は、先にツールのフォルダーを消し、`post_install`が走るようにした）。前回の名前（`wintest-1.0.1`）はBoards Managerのダウンロードのキャッシュに残りうるので、名前を変えた
- README（英日）は「0.12.0〜1.0.0からは1.0.1以降へ直接上げる。それでも失敗したら手作業」にした

### リリースの準備（2026-12-22）
- **範囲**（ユーザーが決定）: 上げるときの対策（#7）と、すでに入れた文書の直しだけ。コア・ボード・ライブラリのソースは変えず、実機の`release_check`を省いてリリースを早める。usb-studyのSPIの直し（`d467cbe`）は1.1.0に回した
- **版の数字**: `platform.txt`（`version=1.0.1`、`version.patch=1`）、`Doxyfile`、同梱の`mcxPinState`の`MCXPINSTATE_VERIFIED_AGAINST`を1.0.1にした（`arduino_io.h`が1.0.0から変わっていないことを`git log 1.0.0..HEAD`で確かめてから）。上流の`mcxPinState`も同じ1行を`1f2352a`でコミットしてpushした（上流には1.1.0向けの著作権表示の行`23e116e`が先に入っているが、同梱の写しには入れない）
- **1. CHANGELOG**: `[1.0.1] - 2026-12-22`にし、Highlightsを書いた。**2. 文書の見直し**（Exploreのエージェント）: 止める問題は無し。TUTORIAL（英日）に3.8「Windowsで更新が"Access is denied"で失敗する」を足し、`porting_a_new_board.md`の`mcx-discovery`の言い回しを直した。**3. Doxygen**: 作り直した（変わったのは版の表示、439ファイル）。**4. ライセンス**: 新しいファイル（ツールの`LICENSE`・`post_install.bat`・スクリプト2つ）はどれもこのプロジェクトのもの。**5. 機械チェック**: `--release`のhygieneは全部通った
- **6・7. バイナリ比較**（パッチリリースの決まり）: 1.0.0のタグのコアと作業ツリーのコアを、同じパス（スクラッチパッドの`ARDUINO_DIRECTORIES_DATA`の`packages/nxp/hardware/mcx/9.9.9`）に順に置き、今のブランチの全サンプル（`compile_examples.sh <ボード> full --list`）を5ボードでビルドして`.bin`を比べた。**578個すべてがバイト単位で同じで、ビルドの失敗も無かった**（A153 112、N947 127、A156 113、N236 112、C444 114）。`mcxPinState`のサンプルも同じだった（版の数字がイメージに入らないため）。バイナリが同じなので、`release_check`の実機の確認は流さず、サイズも1.0.0の基準のまま。書き込み・デバッグの経路は案内の文だけ変わったので、ステージングの3OSで1回ずつ試す
- **8. CLAUDE.mdの棚卸し**: 「現在のリリース」を1.0.1（準備中）、「開発中」を「なし」にし、`mcx-discovery`をツールにした決定を「決定の要点」に移した

### タグ・Release・ステージング（2026-12-22）
- `main`を`d23bb81`へfast-forwardし（#7は`Fixes #7`で閉じた）、タグ`1.0.1`（軽量、`d23bb81`）とGitHub Releaseを作った。zipは`git archive --format=zip --prefix=mcx/ d23bb81:hardware/nxp/mcx`でSHA-256 `c5b601d7afc870e23c404aced06c380beaf312820c432a15c255802dcda0a22d`、12608214 bytes（789項目。1.0.0の19MBから、`mcx-discovery`のバイナリが抜けた分だけ小さい）。添付は`mcx_discovery_tool.py archives`の5つと合わせて6つで、5つとも`main`の索引のツールのエントリと合った
- `staging-1.0.1`（`919fee8`）は、1.0.0のエントリを写して版・URL・チェックサム・大きさを変え、`discoveryDependencies`に`nxp:mcx-discovery`を足しただけ。`check_repo_hygiene.py --release --package-index`と`check_release_assets.py`（6つ）が通った
- **3OSの確認**: macOSはUPDATE・書き込み・Debug。Linuxは書き込みとDebug。WindowsはUPDATE（rcで0.12.0・1.0.0から）と書き込み。**3OSとも、5ボードを同時にDebugできた**（2026-12-22、ユーザーが確かめた。WindowsのN947はprobe-rs）
- **3OSともDebugが起動しなかった件**（2026-12-22）: 1.0.0でも同じで、1.0.1の変更ではなかった
  - **Linux**: LinkServerが26.9.130と26.6.137だけ（`/usr/local/LinkServer`は26.9.130）。gdb-bridgeは26.9を避けて26.6.137を選ぶが、その前に`LinkServer --version`を3回と`LinkServer probes`を1回起動し（LinkServerは1回の起動に時間がかかる）、`gdbserver`の立ち上がりを待つ間に、cortex-debugが「`Listening on port`」の行を待つ**10秒**を超えた（IDEのログで、開始が`04:40:10.834`、閉じたのが`04:40:20.835`）。26.12.162を入れると版を調べるのが1回で済み、動いた。**直すのは1.1.0**（Pending 12）
  - **Windows**: 26.12.162は正しく選ばれたが、最初のC444だけ`Probe not open`で書き込めなかった。`LinkServer probes`でDevice列が空、26.9.130でも同じ、再起動・電源の再投入・プローブのファームウェアを3.178に上げても（macOSから）同じ。別のC444に替えると動いたので、その基板の問題と判断した（macOSとLinuxでは同じ基板のプローブを開けていた）。**この判断は誤りで、原因はWindowsの登録だった**（2026-12-24に分かった。v1.1.0の「WindowsでだけMCU-Linkを開けない」）
  - **macOS**: もう一度試したら動いた（26.12.162が入っている）

## v1.0.2（`1.0.2-dev` ブランチ、2026-12-28に`main`の`d69ec0d`から切った）

### 直したもの（2026-12-28）
- **範囲**（ユーザーが決定）: パッケージの入ったフォルダーのパスに空白があると、ビルドも書き込みもできない件（#8）だけ。1.1.0がUSBの番号待ちなので、先に出せるようにした。直しは`1.1.0-dev`の`6c5f6ba`と同じで、`platform.txt`の`compiler.includes`と書き込みのコマンド、`upload.bat`の`.elf`のパス。調べた経緯は`1.1.0-dev`の`docs/dev_notes/pending_tasks.md`の20
- Windowsの試験（`.github/workflows/windows_check.yml`、`.github/windows/`）も入れた。1.0.1の`upload_probe-rs.bat`は、プローブを探すのが1回だけなど`1.1.0-dev`のものと違うので、試験の項目をそれに合わせた

### 準備（2026-12-28）
- 版の数字は`platform.txt`・`Doxyfile`・同梱の`mcxPinState`の`MCXPINSTATE_VERIFIED_AGAINST`（`arduino_io.h`は1.0.1から変わっていない）。Doxygenを作り直した（439ファイル、変わったのは版の表示だけ）。困ったときの文書（英日）に「cannot specify '-o'」の節を足した
- **バイナリ比較**: 1.0.1のタグのコアと、5ボードの全サンプル578個の`.bin`が**すべてバイト単位で同じ**。なので`release_check`は流さない
- **書き込みの経路は変わった**ので、パッチリリースの決まりのとおり、全ボードをつないだままの書き込みとデバッグは省かない
- CIは、いつもの確認とWindowsの試験の両方が成功。Macでは、空白と日本語の入ったフォルダーに置いて、ビルドと、LinkServer・probe-rsが起動して「プローブが無い」と言うところまで見た（同じ場所で1.0.1はビルドに失敗する）
- **Macでの実機確認**（2026-12-28、5枚をつないだまま。コアは空白と日本語の入ったフォルダーに置いた）: `arduino-cli upload`は、LinkServer（5枚）とprobe-rs（C444を除く4枚）の9通りとも、選んだ基板に書けた（基板名と方法を出すスケッチをシリアルで読んで確かめた）。`arduino-cli debug`も、LinkServer（5枚）とprobe-rs（A153・A156・N947）の8通りで`loop()`のブレークポイントに2回止まった。N947のLinkServerは最初の1回だけgdbがすぐ終わり（直前に別のデバッガを強制終了していた。原因は確かめていない）、そのあとの2回は通った
- **配布物のリハーサル**（2026-12-28。`.github/scripts/release_rehearsal.py`と`.github/workflows/release_rehearsal.yml`を足した）: 出すはずのzipと仮の索引を作り、GitHubの3つのOSで、新しく入れること、zipと入ったファイルが同じこと、5ボードのビルド、`mcx-discovery`を動かしたままの1.0.1と1.0.0からの更新を見る。`rehearsal-<version>`という名前のブランチにpushすると走る。IDEを開いたままの更新は、これでは見ていない。Windowsでは、パッケージの置き場所が約70文字より深いと、gccが自分のヘッダーを見つけられない（パスが260文字を超える）。ふつうの場所（`C:\Users\<名前>\AppData\Local\Arduino15`）では起きない
- **日本語のフォルダー**（2026-12-28、`windows-latest`、コードページ1252）: パッケージ・ビルドのキャッシュ・`TEMP`のどれか1つでも日本語のパスにあるとビルドできない。スケッチだけなら通る。3つとも英数字の場所へ移せば通る（IDEと同じ`arduino-cli.yaml`で確かめ、困ったときの文書に書いた。IDEそのものでは試していない）。日本語版のWindowsのまね（ツールチェーンの全部の`.exe`にマニフェストでコードページ932を与え、ユーザーのロケールも日本語）では、コンパイルは通ったが、リンクで`ld`が出力ファイルを開けなかった。理由は分かっておらず、**本物の日本語版Windowsで通るかは分からない**
- **MacのIDEのDebug**（2026-12-28、ユーザーが確かめた）: 5枚をつないだまま、A153・N947・A156はprobe-rs、N236・C444はLinkServerで、書き込みとブレークポイントまで5枚とも通った

### リリースの準備（2026-12-29）
- PC（Windows・Linux）と基板が揃ったので、チェックリストの8項目を始めた。12-28のバイナリ比較（`26d430f`）のあと、`hardware/`・`Doxyfile`・`docs/api/`は変わっていないので、バイナリ比較とDoxygenはやり直していない
- **1.** CHANGELOGを`[1.0.2] - 2026-12-29`に。**2.** 変わった文書は、困ったときの文書（英日）だけ。**4.** ライセンスの写しは同じ。新しいファイル（試験とリハーサル）はどれもこのプロジェクトのもの。**5.** `--release`のhygieneは全部通った。**6・7.** 578個のバイナリが1.0.1と同じなので、`release_check`は流さない。**8.** CLAUDE.mdの「現在のリリース」と「開発中」を直した
- ステージングでは、書き込みの経路が変わったので、WindowsとLinuxで、LinkServerとprobe-rsの両方の書き込みとDebugを見る

### タグ・Release・ステージング・公開（2026-12-29）
- もう一度流したリハーサル（`e0f5705`）は3つのOSとも`ALL OK`。そのあと`main`に記事の更新（`6861c19`）が入ったので、`1.0.2-dev`にマージした`4186e9a`（`hardware/`は同じ）を`main`とタグ`1.0.2`（注釈なし）にした。Releaseのzipは`mcx-arduino-core-1.0.2.zip`、SHA-256 `068ced02639f96ae29e67a9681ec2f5fc79a7d7cb2801a6ae16cc4231dea63a9`、12608437バイト。1.0.1のzipと違うのは`platform.txt`・`upload.bat`・`PinState.cpp`の3ファイルだけ
- probe-rsと`mcx-discovery`は作り直していないので、索引のツールは前の版のアーカイブを指したまま
- **ステージング**（`staging-1.0.2`、`3afd051`）: ユーザーがWindows・Linux・MacのIDEで確かめ、すべてOK。Windowsは、`arduino-cli.yaml`の`data:`で空白入りのフォルダーに置いて、LinkServerとprobe-rsの両方で書き込めた
- **空白入りのフォルダーでのIDEのDebugは、確かめていない**（ユーザーが省くと決めた）。`data:`を変えた状態では「Error getting Debug info: Unknown FQBN: unknown platform nxp:mcx」で始まらない。IDE（2.3.11で確かめた）のDebugボタンが`arduino-cli debug --info`に`--config-file`を渡さず、いつもの`Arduino15`だけを見るため（arduino/arduino-ide#1911と同じ症状）。1.0.2の不具合ではなく、ユーザー名に空白があるだけなら場所は変わらないので当たらない。環境変数`ARDUINO_DIRECTORIES_DATA`で同じ場所を教えると、MacのIDE付属の`arduino-cli`では先へ進んだ。Windowsでは試していない
- `main`を`3afd051`へfast-forwardし、`update_package_index.yml`は成功（チェックサムは同じで、コミットは増えなかった）。本番の索引から、1.0.1からの更新とビルドをMacの別のフォルダーで確かめた。#8に返信して閉じた
- **本番での確認**（2026-12-29、ユーザー）: Windows・Linux・Macの環境を元に戻し、本番の索引から入れ直して動作を確かめた。問題なし
- 「困ったとき」の文書（英日）の、フォルダーを移す手順に、IDEのDebugに要る環境変数2つ（`ARDUINO_DIRECTORIES_DATA`と`ARDUINO_BUILD_CACHE_PATH`）を足し、`main`（`3f0294d`）にも出した。キャッシュも移すと、1つ目だけでは「Compiled sketch not found」になる（MacのIDE付属の`arduino-cli`で確かめた。WindowsのIDEでは試していない）

## v1.1.0（`1.1.0-dev` ブランチ、2026-12-22に`main`の`919fee8`から切った。開発中）

### PWMの無いピンへの`analogWrite()`（Pending 11）

2026-12-23に作った。ユーザーが決めたのは、5ボードの全デジタルピンを対象にすることと、そのピンでの`analogWriteFrequency()`はpanicのままにすること（周期は1kHz固定）。

- **タイマー**: `Servo`のタイマーをコアに移し（`arduino_shared_timer.*`）、PWMと分け合う。CTIMER2（N947だけは`MCXEthernet`がCTIMER2を使うのでCTIMER3）、C444はTPM2。マッチのチャンネル0が`Servo`、1がPWM（`arduino_soft_pwm.*`）
- **エッジの時刻**: 割り込みを3us早く起こし、割り込みの中で正確なカウントまで待ってからピンを変える。次のエッジが7us以内なら割り込みを抜けずに待つ
- **終わり方**: 0と最大は割り込みを使わない一定のレベル。`pinMode()`・`digitalWrite()`・`tone()`がそのピンのPWMを終える（`soft_pwm_release_hook`）
- **実機確認**（2026-12-23〜24。書き込みは5枚並行）: `test_analogWrite_any_pin`、`release_check`の`01`と`13`が5ボードともALL OK。パルス幅の平均の誤差は、MCXの4枚で2us以内、C444で3us以内。`13`では、PWMをD11に出している間も`Servo`の2本が設定の幅（MCXの4枚は4us以内、C444は7us以内。割り込みで測る遅れを含む）と20msの周期を保った。ごく短い・長いパルス（1/255・254/255）は、エッジの間じゅう割り込みの中にいてスケッチからは測れないので、下のとおりロジックアナライザで見た
- **ロジックアナライザ**（2026-12-24、A153、25MS/sで2秒。D2・D4・D8・D11に1・64・128・254を同時に出す）: 約2110周期で抜けたパルスは無い。HIGHの幅は4.60〜4.68us（設定3.92us）・249.3〜249.5us（251.0us）・498.3〜498.5us（502.0us）、D11のLOWは3.12〜3.56us（3.92us）。周期は4本とも991.4〜992.3usで、設定より0.8%短い（チップの12MHzの発振器とアナライザの時計の差。中ほどの幅も同じ割合で短い）。その分を引くと、幅のずれは1us以内
- **C444も同じ測り方で**（2026-12-24）: 約2060周期で抜けたパルスは無い。HIGHの幅は5.36〜5.40us（設定3.92us）・251.8〜251.9us（251.0us）・502.9〜503.0us（502.0us）、D11のLOWは4.20〜4.24us（3.92us）。周期は1000.8〜1001.0us。幅のずれは1.5us以内（TPM2の1カウントは0.67us）。残りの3枚（A156・N236・N947）は見ていない
- **回帰ビルド**（2026-12-24）: 全サンプル（5ボードで583本）が失敗0・警告0、外部ライブラリは5ボードとも予定どおり。`.github/sizes`の基準を更新した。使わないスケッチでは約100バイト増、`analogWrite()`か`mcxRCServo`を使うスケッチで最大2236バイト増（A156の`SG90_basic`）、RAMは最大76バイト増
- **やり直した件**: 1回目の回帰ビルドは`ARDUINO_DIRECTORIES_USER`を付け忘れ、Boards Managerで入れた1.0.1のコアで全部通っていた。サイズの差が小さすぎて気づいた。`CLAUDE.md`の回帰スイープの項目に手順を足した
- **詰まった所**: `13`のジャンパを付けたままC444で`01`を流すと、D2の項目が4件FAILした。C444の`01`は直前にD3へ`analogWrite()`するので、D2-D3のジャンパで2つの出力がぶつかっていた（コアの問題ではない）。`01`が、確認のあとそのピンを`INPUT`に戻すようにした。直した`01`は5ボードともALL OK

### WindowsでだけMCU-Linkを開けない（`Probe not open`）: 原因はWindowsの登録（2026-12-24）

1.0.1のステージングで「基板の問題」として取り替えたFRDM-MCXC444（MCU-Linkのシリアル`AHS4V4DHURB4T`）を調べ直した。**基板の故障ではなかった**。Windowsに残ったこのプローブの登録に`DeviceInterfaceGUID`が無く、登録を作り直すと直った（ユーザーが確かめた）。

- **症状**: WindowsのLinkServerだけが、この1枚を`Probe not open`で開けない。デバイスマネージャーでは正常に見え、シリアルのポートも出る。名前は、ファームウェアを3.178に上げたあとも`V3.167`のまま
- **ボードの側は正常**（macOSで確かめた）: LinkServerとpyOCDで開け、フラッシュの256KBをエラーなしで読めた。WindowsがWinUSBを割り当てるのに使うMS OS 1.0の記述子もそろっていて、インターフェース0に`WINUSB`と`DeviceInterfaceGUID`=`{CDB3B5AD-293B-4663-AA36-1AAE46463776}`を返す。C444のチップも、MDM-APのStatusが200回とも`0x3a`、リセットの原因は電源投入だけで、スケッチが動いていた
- **見分け方**（Windows、PowerShell。読むだけ）: 正常なら`DeviceInterfaceGUID`の行が出る。このときは`Status`が`OK`、`Service`が`WINUSB`で、`DeviceInterfaceGUID`だけが無かった
  ```powershell
  Get-PnpDevice -PresentOnly | ? InstanceId -like 'USB\VID_1FC9&PID_0143&MI_00*' | % { $_ | fl FriendlyName,Status,Problem,Service,InstanceId; Get-ItemProperty "HKLM:\SYSTEM\CurrentControlSet\Enum\$($_.InstanceId)\Device Parameters" | fl DeviceInterfaceGUID* }
  ```
- **直し方**: 管理者のPowerShellで、上で出た`InstanceId`（ボードごとに違う）の登録を消し、ボードを抜いて10秒待ってから挿し直す。ドライバーとボードの中身は変わらない
  ```powershell
  pnputil /remove-device '<InstanceId>'
  ```
- **取り替えると直った理由**: Windowsは機器の登録をシリアル番号ごとに持つので、別のボードは新しく登録される。PCの再起動・電源の入れ直し・プローブのファームウェアの更新では、欠けた登録がそのまま残る。**「ボードを替えたら直った」だけでは、基板の故障とは言えない**
- **分からなかったこと**: 登録がいつ、なぜ欠けたか（以前は同じWindowsで動いていた）
- **注意**: `LinkServer probes`のDevice列が空かどうかだけでは見分けられない。FRDM-MCXA156は正常でも空になる

### 片付いたPendingタスク（2026-12-27に`docs/dev_notes/pending_tasks.md`から移した）

中身は移した時点のまま。

2. マルチボード対応（MCXN947, MCXA156, MCXN236）— **N947は`prepare0.3.0`ブランチで完了**。GPIO/Serial/Wire/Wire1/SPI/analogRead/analogWrite/tone・noTone・MikroBusの`SPI1`/`Wire2`/`Serial1`まで実機検証済み、`README.md`の対応ボード表もA153と同じ✅に変更済み（ユーザー判断、2026-08-16）。v0.3.0でリリース済み。
   **A156は0.8.0、N236は0.9.0でリリース済み**（それぞれの「前提と決定事項」節）。C444は未着手
6. **上流`r01lib`（`~/dev/mcuxpresso/r01lib`、github.com/teddokano/r01lib）への反映は保留**（2026-09-26、ユーザー判断）。
   コア同梱の`r01lib`は上流と21ファイル・約1,800行ずれている（コア側だけに`pin_registry.*`・`r01lib_spi.*`、上流側だけに`spi.*`・`semihost_hardfault.c`）。
   上流はA156・N236・C444も対象にしていて、それらはここでは確かめられない。そのため
   **このコアで他のボード（A156等）の対応が揃った時点でまとめて反映する**。それまで上流リポジトリには手を入れない。
   **0.10.0（C444まで5ボードが揃う版）でも反映しない**（2026-10-18、ユーザーが決定）
   **1.0の直前に反映する**（2026-11-20、ユーザーが決定。r01libを名前空間に入れる案（memoの§10）はやらないと決めたので、それとは揃えなくてよい）
   **2026-11-26に、上流とコアのr01libを1つの実体にした**（ユーザーが決定: 1つの実体にする、上流のSPIは`spi.*`のまま、ブランチでビルドと実機で確かめる。C444の`PwmOut`の時間はweakのフック`r01lib_micros()`）。
   上流`r01lib`のブランチ`sync-mcx-arduino-core`（`cf21946`）の`r01lib/`は、コアの`cores/arduino/r01lib/`とバイト単位で同じ（違うのはSPIのファイル名だけ。`r01lib.h`・`spi.cpp`が`__has_include`で選び、`Ticker.h`はArduinoのビルド（`ARDUINO_ARCH_MCX`）だけ外す）。
   `r01lib_prj_generator`のブランチ`sync-mcx-arduino-core`（`c6ed093`）で、5つのライブラリのプロジェクトにドライバー（A156 lpadc・pwm、N947・N236 lpadc・vref、C444 adc16・tpm）を足し、ひな形の`_r01lib_irq/irq.c`・`irq.h`を新しくし、サブモジュールを`cf21946`にした。
   MCUXpresso IDE 25.6のコマンドラインで5ボードのライブラリと`general_tests`（80本中74本。残りの6本は作例が意図して止める）をビルドし、実機で`Hello_world`・`I3C`・`DigitalInOut_pin_mode`・`AnalogIn`・`PwmOut`・`Ticker`・`LED_blink`・`InterruptIn`（SW2）・`SPI`（D11-D12のループバック）を確かめた。`I2C`（センサー無し）は上流の`main`と同じふるまい。
   Arduinoのコアのバイナリの違いは、C444の`PwmOut`（フック）と、`semihost_hardfault.c`を`sdk/`から`r01lib/`に移したことによるリンクの順番だけ（代表のスケッチ9本×5ボードで確かめた）。
   どちらのブランチも2026-11-26にGitHubへpushした（r01libを先に。サブモジュールの`cf21946`が見えるように）。**2026-12-05に、上流r01libの`main`へマージした（早送り、`d59ebed`。READMEの説明を1コミット足した）。版は`v0.42.0`で、`main`とタグをpush済み**（`Doxyfile`の`PROJECT_NUMBER`はもともと`0.42.0`）。**2026-12-06に、`r01lib_prj_generator`の`main`へもマージしてpushした**（早送り、`cbc7810`。ブランチにはサブモジュールを`v0.42.0`（`d59ebed`）にする`d39da94`、`general_tests`の`AnalogIn`・`PwmOut`のテスト、`script/compile_check.py`も入っていた）。**これでPending 6は完了**
   **2026-12-24**: コアで直したSPI（`d467cbe`、前の転送の最後の1バイトを待つ）を、上流の`main`へ`9f42beb`で入れた。`r01lib/`はまたバイト単位で同じ。`compile_check.py`で5ボードのライブラリと`general_tests`が通った（上流のプロジェクトとしての実機確認はしていない）。タグは付けず、`r01lib_prj_generator`のサブモジュールは`v0.42.0`のまま
   メモ: デバッガを外した状態（`LinkServer flash`で書いただけ）で、semihostingの`printf`を使う作例は最初の`printf`で止まる（`LinkServer flash`のあともDHCSRのC_DEBUGENが立ったまま）。r01libとは関係ない、もともとのふるまい
10. **A4/A5でI²Cを使えるようにする**（2026-10-08、ユーザー判断）: 0.10.0から外した（2026-10-18）あと、**0.12.0で入れた**（2026-10-30、作りはユーザーが決定。**`release_check/16`とmcxPinStateの一覧が実機の5ボードでOK**（2026-10-30））。
   入口は`bool TwoWire::setPins( int sda, int scl )`（ESP32と同じ形）。引数はスケッチのピン名で、`arduino_io.cpp`の`arduino_pin_raw()`で生の値にする。
   受け付けるのは**そのバスの元のピンの組とA4/A5だけ**（A153の`Wire`をMikroBusへ、のような組は足せるが、足していない）。`begin()`のあと（`end()`まで）、A4/A5にI²Cの無いボード（A153・N947）、そのペリフェラルを別の`TwoWire`が動かしているときは`false`でピンを変えない。
   **どのインスタンスでも、ペリフェラルが空いていれば移れる**: A156は`Wire`も`Wire1`も（`LPI2C1`）、N236は`Wire`も`Wire1`も（`LPI2C2`、同時には動かせない）、**C444は`Wire`だけ**（`Wire1`の元のピン`PTE25`/`PTE24`にはArduinoのピン番号が無く、移ると戻れないため。2026-10-30の作業中に分かり、提案のときのボードごとの表と合わせた）。
   `begin()`が、別の`TwoWire`の動かしているペリフェラルを取ろうとしたらpanicで止める（`arduino_i2c.cpp`の`s_wire_pins[]`がピンの組とペリフェラルの対応、`s_wires[]`が作られた`TwoWire`）。
   移ったあと、元のピンは`begin()`が付けたALTのままならGPIOの入力に戻す（`release_pads()`。`pinMode()`で取られていたら触らない）。
   **判定用のマクロ（`WIRE_HAS_A4A5`など）は入れない**（戻り値で分かる、N236のように実行中の状態で答えが変わる、名前が後の拡張に合わない、一度出すと消せない）。**AVRと同じ`WIRE_HAS_END`（値は`1`）を足した**（`end()`があるのに定義していなかった。2026-10-30、ユーザーが決定）。
   A4/A5の基板上のプルアップ: A156は無し、N236は無し（R298・R299は未実装）、C444は4.7kΩ（R26・R27）。`begin()`はどのピンでも内蔵のプルアップを入れる。
   `TwoWire`のコンストラクタは今のまま、生のピン値を取るコア用（memoの§5-2）。確認は`release_check/16_wire_setpins_A4A5`（A156・N236はA4-D18・A5-D19、C444はA5-D8・A4-D7、いずれもジャンパ線2本でブレッドボード無し。A153・N947は配線なしで`false`の場合だけ）。
   mcxPinStateの`Wire`の行は、`TwoWire`の今のピンを見るようにした（2026-10-30、ユーザーが決定）: コアに内部用の`raw_sda()`/`raw_scl()`（APIではない）を足し、ライブラリは`TwoWire`にそれがあるかをテンプレート（SFINAE）で見て、無い古いコアでは表のピンのまま。コアの版の番号では分けない（開発中の`platform.txt`はまだ0.11.0なので）。同梱のコピーと上流（`~/dev/Arduino/mcxPinState`）の両方を直した。上流は`18e61da`でコミットしてpush済み（2026-10-31に、GitHubの`main`がこのコミットであることを確かめた）
11. **PWMの無いピンへの`analogWrite()`をソフトウェアのPWMにする**（2026-11-29、ユーザーが後回しに決定。1.0のあと）: IDEの組み込みの`01.Basics/Fade`は`D9`を使うが、A153・N947の`D0`〜`D13`にはFlexPWMが無く（A156・N236は`D10`・`D11`が無い）、今は`digitalWrite()`に落ちて光が変わらない（AVRと同じ扱いで、API_COMPATIBILITYにもそう書いてある）。
   `Servo`のPWMの無いピンと同じく、CTIMERの割り込みでGPIOを上げ下げすれば作れる（LEDなら1kHz・8ビット、1刻み約3.9µsで足りる）。決めること・大きくなるところ:
   CTIMERが空いていない（CTIMER0=`tone()`、CTIMER1=`TimerOne`、CTIMER2=`Servo`、N947はCTIMER2=`MCXEthernet`・CTIMER3=`Servo`。A153はCTIMERが3つで全部埋まっている）ので、`Servo`と1つのCTIMERを別のマッチチャンネルで分け合うことになり、タイマーの持ち主をライブラリからコアへ移す。
   ピンごとに1周期に2回の割り込み、`pinMode()`・`digitalWrite()`とのピンの取り合い、そのピンでの`analogWriteFrequency()`、デューティが0と最大のとき（割り込みを止める）、対象のピン（UNOのPWMピン3・5・6・9・10・11のうちハードのPWMが無いものだけか）。
   今の振る舞い（`digitalWrite()`に落ちる）を変えるので、API_COMPATIBILITYとCHANGELOGに書く。機能が増えるだけなので1.xで足しても互換は壊れない。確認はロジックアナライザで4ボード（C444は`D3`/`D5`/`D6`/`D9`/`D10`にTPMがあるので対象外）
   **1.1.0に入れると決定**（2026-12-23、ユーザー）: 対象は、ハードウェアのPWMが無い**全デジタルピン**（5ボードとも）。1kHz固定で、`analogWriteFrequency()`は今までどおり`panic()`。0と最大は割り込みを使わない固定の出力。
   作り: `Servo`のタイマー（A153・A156・N236はCTIMER2、N947はCTIMER3、C444はTPM2）をコアの`arduino_shared_timer.*`に移し、マッチチャンネル0を`Servo`、1を`arduino_soft_pwm.cpp`が使う。割り込みは3µs早く入って正確なカウントまで待ち、次の端が7µs以内なら抜けずに待つ。`pinMode()`・`digitalWrite()`・`tone()`は`soft_pwm_release_hook`でPWMを止める（`analogWrite()`を使わないスケッチにはリンクされない）。大きさは、`analogWrite()`を使うスケッチで約1.6〜2.2KB増、使わないスケッチで約100バイト増。確認は`test_analogWrite_any_pin`（配線なし）と`release_check/01`・`13`。
   **2026-12-24に5ボードの実機で3つともALL OK**。ごく短い・長いパルス（1/255・254/255）は、同じ日にA153とC444をロジックアナライザで見た（数字は`DEVELOPMENT_LOG.md`の1.1.0の節）。ほかの3枚は見ていない。
15. **AIのツール向けの案内を1.1.0に入れる**（2026-12-27、ユーザーが決定）。AIに正しいスケッチを書かせるための`docs/llms.txt`（0.12.0から）を、測って直す。**1回目の測定は済み**（2026-12-27、`memo/ai_guide_measurement.md`）: 10問のうち正しいのは、案内ありで10、なしで2（ほかに条件付き1）。早見表を足して、`llms.txt`だけを読ませた2回目も10問とも正しい。READMEとTUTORIAL（日英）に、AIに渡す文を載せた。案内の作業はここまでで完了（リリースのときに早見表も見直す）
   - 先に測る: ボードごとの代表の質問を、このリポジトリを知らないAIに`llms.txt`だけ渡して書かせ、ビルドが通るか、ピン・バス・電圧の扱いが正しいかを見る。案内なしでも書かせて比べる
   - 間違いの出た所を`llms.txt`に足す。ボード別の1枚（ピン、使えるバス、よくある間違い）は、測って要ると分かったら作る
   - `llms.txt`のリンクは`main`を指すので、測るときは開発中のブランチの文書を渡す

### 配布物のリハーサル、文書とライセンスの先の見直し（2026-12-28）
- **配布物**: `1.0.2-dev`で作ったリハーサル（`release_rehearsal.py`、`release_checklist.md`）を、`platform.txt`の版だけ1.1.0に上げた試しのブランチで流した。zipは13,391,928バイト。1.0.2のものに、1.1.0で増えた`17`・`33`・`test_OneWire`のビルドを足した。GitHubのLinuxとWindows、手元のMacで、どれも`ALL OK`（39項目。1.0.1と1.0.0からの更新を含む）。GitHubのMacは順番待ちのままだったので、手元のMacで代えた
- `release_rehearsal.py`は`1.0.2-dev`のものと`SKETCHES`だけが違う。`main`を取り込むときに両方が足した形でぶつかるので、こちらを残す
- **ライセンス**: 同梱した上流のファイルを、GitHubのツリーのハッシュと比べた。TinyUSB 0.21.0（コア、`HID`、`MIDIUSB`、`UsbDrive`）で違うのは`dcd_ci_fs.c`だけ、OneWire 2.3.8で違うのは`util/`の2つと`library.properties`だけで、`THIRD_PARTY_NOTICES.md`の記述どおり。FatFsは比べていない。`<avr/interrupt.h>`の`cli()`・`sei()`を一覧に足した
- **文書**: 47ファイルのリンク・見出しへのリンク・パス、日英の対の見出しとコードの一致、本文に出てくる関数名がコアにあることを機械的に見て、切れたものは無かった。英語の文書の完結したスケッチ36本はA153とN947でビルドできた（A153では、N947だけのEthernetとフラッシュの`UsbDrive`を除く）。直したのは、READMEのソースの図に`usb/`が無かったこと、CHANGELOGの「自作のファイルはどれもSPDXの行を持つ」（例のスケッチには付けていない）、`llms.txt`の`SoftwareSerial`に「1.1.0から」が無かったこと
- リリースのときにやり直すもの: `docs/api/`の再生成、USBの番号を替えたあとの文書、CHANGELOGの日付

### 動画とMCX Playground（2026-12-25〜。記録は別のログ）

入門・紹介・作例集の動画と縦長のショート動画（`video/`）、ブラウザーで学ぶページMCX Playground（`docs/play/`）の経緯・決定・確認は、[dev_notes/playground_and_videos.md](dev_notes/playground_and_videos.md)にある（2026-12-30、ユーザーが決定）。コアのコードには触っていない。この版との関係は次のとおり。

- Playgroundと初心者向けの文書は、1.1.0を待たずに2026-12-30に`main`へ出した（`affd16d`から）。開発版との違いは、1.0.2に無い機能の記述だけ
- `video/`は`main`に無く、1.1.0のリリースで入る
- Playgroundのミッションのスケッチは開発版と1.0.2の両方のコアで、初心者向けの文書のスケッチは1.0.2のコアで、5ボード分ビルドした。実機で動かした組み合わせは、別のログの「初心者向けの文書」の項

### `CLAUDE.md`の棚卸しで外した記述（2026-12-27）

移した時点のまま。今も効くことは、短くして`CLAUDE.md`に残した。

- **現在のリリース**: **v1.0.1**（2026-12-22）。リリースzipはSHA-256 `c5b601d7afc870e23c404aced06c380beaf312820c432a15c255802dcda0a22d`、12608214 bytes（789項目）。タグ`1.0.1`は`d23bb81`、`main`の索引のエントリは`919fee8`。添付は`mcx-discovery`のアーカイブ5つと合わせて6つ。範囲は、Windowsで上げると失敗した件（#7）の対策と文書の直しだけで、全サンプル（578個）が1.0.0と同じバイナリになることを確かめて、実機の`release_check`は流さなかった。ステージングで、macOS・Linux・WindowsのUPDATE・書き込み・5ボード同時のDebugを確かめた。`update_package_index.yml`は成功し、追加のコミットは無かった。前の版は1.0.0（2026-12-06）。
- **開発中**: `1.1.0-dev`（2026-12-22に`main`の`919fee8`から切り、`1.0.1-dev`の記録のコミットを写した）。**入ったもの**: PWMの無いピンへの`analogWrite()`（Pending 11）、USB（`SerialUSB`・`HID`・`MIDIUSB`・`UsbDrive`）とSPIの直し（`d467cbe`。2026-12-24に`usb-study`をマージ。経緯と確認の記録は`docs/dev_notes/usb_study.md`。`usb-study`ブランチは、Openmokoへの申請がリンクしているので残す）。`EEPROM`に書くとリセットまでスケッチ全体が遅くなる不具合の直し（`b5ed3c4`。0.7.0〜1.0.1が当たるが、1.0.2は出さず1.1.0で出す。2026-12-24、ユーザーが決定）。**まだ**: gdb-bridgeの10秒の件の、WindowsのIDEでの確認（Pending 12。ステージングで試す）、OpenmokoのVID/PIDへの差し替え。IDEのsymlink（`1.1.0-dev`）は付いている（2026-12-24に確認）。
- **RGBのLEDの名前は`LEDR`・`LEDG`・`LEDB`**（0.14.0で足した。2026-11-26、ユーザーが決定。Arduinoの公式のボードと同じ名前。`LED_RED`系は要望があれば足す）。**`RED`・`GREEN`・`BLUE`は0.14.0で非推奨（`[[deprecated]]`）にし、1.0.0で外す**（グローバルな名前なので、スケッチの`enum Light { RED, YELLOW, GREEN };`や`const int RED`とぶつかる。UNO R4では通る）。**2026-12-06に`0.15.0-dev`で外した**: `ArduinoPinNum`の`RED`・`GREEN`・`BLUE`の位置に`LEDR`・`LEDG`・`LEDB`を置いたので、ピンの番号は変わらない。`arduino_pin_by_number[]`の行はr01libのマクロ`RED`などのまま残し（LEDの生のピンの番号）、`mcxPinState`の`ALIAS_NAMES`もそれに合わせて`"RED"`のまま（表示は`SHOWN_AS`で`LEDR`）。**`SPI_*`・`ARD_*`も0.14.0で非推奨にし、1.0.0で外す**（2026-11-27、ユーザーが決定。標準の`SS`・`MOSI`・`MISO`・`SCK`・`PIN_SPI_*`は非推奨でない内部用の`MCX_SPI_*`を指す。`arduino_spi.h`は`MCX_SPI_DEFAULT_*`で、`SPI.h`を`Arduino.h`より先に読んでも生のピンの番号になる）。**`SPI_*`・`ARD_*`も2026-12-06に`0.15.0-dev`で外した**: 表から`SPI_*`の行（`ARD_*`と同じピン）を消し、`ArduinoPinNum`の`ARD_*`の位置に`MCX_SPI_*`を置いた（`PWM0`〜`PWM5`の番号が4つ下がる）。`ALIAS_NAMES`は`ARD_*`を残し、表示は`SHOWN_AS`で`SS`・`MOSI`・`MISO`・`SCK`。`PWM0`〜`PWM5`・`MB_*`・`SW2`・`SW3`は基板の表示と同じなのでそのまま固定し、Known limitationsにぶつかることを書いた。
- **1.0.0は12月初旬に出す**（2026-11-28、ユーザーが決定。使う人がまだ多くないので、非推奨にした名前を外すまでの猶予は短くてよい）。**0.14.0は別に出す**（2026-11-29、ユーザーが決定。非推奨の警告を出す最後の版になる。1.0.0で外す名前がほかにあれば、0.14.0で`[[deprecated]]`にしておく）。
- **`SerialUSB`（MCU自身のUSBのシリアルポート、TinyUSB）は1.1.0に5ボードそろえて入れる**（2026-12-20、ユーザーが決定）。**`Keyboard`・`Mouse`も1.1.0に入れる**（同日、ユーザーが決定。公式のライブラリをそのまま使い、コアには受け口の同梱ライブラリ`HID`を足す）。2026-12-24に`1.1.0-dev`へマージした。リリースの前に、Openmokoに申請中のPID（openmoko/openmoko-usb-oui#93）へ替える。いまの`0x1FC9`/`0x0094`はSDKの例の値なので、公開しない。`spike/`は2026-12-27に外した（`usb-study`ブランチに残っている）。**MIDIも1.1.0に入れる**（2026-12-21、ユーザーが決定。公式の`MIDIUSB`と同じAPIの同梱ライブラリ）。経緯は`docs/dev_notes/usb_study.md`。
- **0.12.0でやらなかった**: `SoftwareSerial`・USB・r01libの名前空間。
- **0.13.0の範囲（2026-11-20に決めたもの）**: ウォッチドッグのAPIを入れる（`<avr/wdt.h>`と同梱の`WDT`で入れた。仕様は`memo/notes_toward_1.0.0.md`の§11。2026-11-21に5ボードで実機で確かめた）。r01libの名前空間はやらない（効果が薄い）。ほかの大域インスタンス（`Serial1`・`SPI1`など）を使ったときだけリンクする案はやらない（減るのは100バイト以下）。経緯は`memo/notes_toward_1.0.0.md`の§8・§10。
- **6**: **コアの`cores/arduino/r01lib/`と上流`r01lib`（`~/dev/mcuxpresso/r01lib`）の`r01lib/`は1つの実体**（2026-11-26から。違ってよいのはSPIのファイル名`r01lib_spi.*`/`spi.*`だけ）。コアのr01libを直したら、上流にも同じファイルを入れる（Arduinoだけのことは`ARDUINO_ARCH_MCX`かweakのフックで分ける）。**完了**（2026-12-06）: 上流r01libの`main`は`d59ebed`（タグ`v0.42.0`）、`r01lib_prj_generator`の`main`は`cbc7810`で、どちらも`sync-mcx-arduino-core`をマージしてpush済み。以後はコアのr01libを直したら上流にも同じファイルを入れる、という運用だけが残る（`d467cbe`のSPIの直しは、2026-12-24に上流の`main`へ`9f42beb`で入れた。タグは付けていない）。全文は`pending_tasks.md`
- **10**: A4/A5の`Wire.setPins()`は0.12.0で入れた（解消）。
- **11**: PWMの無いピンへの`analogWrite()`をタイマーの割り込みのPWMにする。1.1.0に入れる（2026-12-23、ユーザーが決定: 全デジタルピン、1kHz固定、`analogWriteFrequency()`はpanicのまま）。タイマーはコアの`arduino_shared_timer.*`で`Servo`と共用。2026-12-24に5ボードの実機で確かめた（`test_analogWrite_any_pin`・`release_check`の`01`・`13`）。1/255と254/255のパルスは、A153とC444をロジックアナライザで確かめた（ほかの3枚は見ていない）。
- **15**: AIのツール向けの案内（`docs/llms.txt`）を、AIに実際に書かせて測って直す。1.1.0に入れる（2026-12-27、ユーザーが決定）。1回目の測定は済み（案内ありは10問とも正しく、なしは2問。`memo/ai_guide_measurement.md`）。

---

## variants/*/README.mdから移した記録（2026-11-29）

各ボードの`hardware/nxp/mcx/variants/<board>/README.md`は、移植の作業記録（実機での確認、実機で見つけた不具合と直し方）を日本語で持っていた。
リリースのzipに入る利用者向けの場所なので、2026-11-29にそのディレクトリの中身を説明する短い英語の文書にし、記録はここへそのまま移した（見出しの深さとリンクの相対パスだけ変えた）。
いまの前提（ボードの改造、ファイルの出どころ、リンカスクリプト、FlexCommの共有など）は、英語にして各READMEに残してある。

### FRDM-MCXA153（`variants/frdm_mcxa153/README.md`から）

`v0.4.0`より、このボードはプリビルド`.a`ライブラリ方式を廃止し、フルソース
配布に移行済み（詳細はCHANGELOG.mdの`[0.4.0]`エントリ、docs/DEVELOPMENT_LOG.mdの
「`cores/arduino/`一本化・`platform.txt`書き換え完了」節を参照）。


このファイル以降は、このボード固有の実機検証・実機バグ修正の記録。

#### MikroBusのGPIO/SPI: `SPI1`（実機検証済み）

MikroBusヘッダの全12ピン（`MB_AN`/`MB_RST`/`MB_CS`/`MB_SCK`/`MB_MISO`/
`MB_MOSI`/`MB_PWM`/`MB_INT`/`MB_RX`/`MB_TX`/`MB_SCL`/`MB_SDA`）は
`pinMode`/`digitalWrite`によるプレーンGPIOとして実機確認済み
（`test_digitalWrite_mikrobus_pins`）。

SPIについては、N947と同様に独立した`SPI1`インスタンスを追加した
（`MB_MOSI`/`MB_MISO`/`MB_SCK`/`MB_CS`、`P1_0`/`P1_2`/`P1_1`/`P1_3`）。
このチップは`LPSPI0`/`LPSPI1`の2系統を持ち、既存の`SPI`（Arduinoヘッダ、
D10-D13）は`LPSPI1`のみを使用していたため、未使用の`LPSPI0`を
`SPI1`用に割り当てた——Zephyrの`MCXA153VLH-pinctrl.h`（シリコン正確）で
確認したところ、MikroBusの4ピンは全てAlt2で`LPSPI0`に接続されており、
既存`SPI`のAlt2（`LPSPI1`側）と偶然同じ値だったため、ALT値の分岐は不要
だった。

I2CとUARTについては、このチップの物理制約によりMikroBus版の独立インス
タンスは**実現不可能**と判明したため見送った:
- I2C: このチップには`LPI2C0`が1系統しかなく（デバイスヘッダで確認）、
  MikroBusの`MB_SCL`/`MB_SDA`も同じ`LPI2C0`への別ピンルートに過ぎない
  （`Wire`と排他利用にしかならない）
- UART: 既存の`Serial1`（D0/D1）はSerial.cppの`s_pinMap[]`で既に
  `LPUART2`を使用しており、MikroBusの`MB_TX`/`MB_RX`もpinctrlで確認した
  ところ同じ`LPUART2`にしか接続されていない（`Serial1`と排他利用にしか
  ならない）

- **実機バグ発見・修正: `LPSPI0`にクロックが供給されていなかった**:
  `SPI1`実装直後の実機確認で、CS(`MB_CS`)は正常に切り替わるのに
  `MB_MOSI`/`MB_MISO`/`MB_SCK`には何も出ないという症状が発生。`mcu.cpp`
  を確認したところ、既存の`SPI`用`LPSPI1`にはクロック分周・アタッチの
  設定があったが、新規追加した`LPSPI0`向けの設定が漏れていた（PORT MUX
  は正しくAlt2に切り替わっていたが、ペリフェラル自体にクロックが供給
  されておらず動作しなかった）。`CLOCK_SetClockDiv(kCLOCK_DivLPSPI0,1u)`
  ＋`CLOCK_AttachClk(kFRO12M_to_LPSPI0)`を追加して解消——ロジアナ波形・
  Serial出力（`transfer()`/`transfer16()`のループバック）とも実機確認済み
- `pinMode()`もN947と同様、呼ばれるたびに明示的にALT0(GPIO)へ再設定する
  よう修正済み（`arduino_io.cpp`）

### FRDM-MCXN947（`variants/frdm_mcxn947/README.md`から）

`v0.4.0`より、このボードはプリビルド`.a`ライブラリ方式を廃止し、フルソース
配布に移行済み（詳細はCHANGELOG.mdの`[0.4.0]`エントリ、docs/DEVELOPMENT_LOG.mdの
「`cores/arduino/`一本化・`platform.txt`書き換え完了」節を参照）。


このファイル以降は、このボード固有の実機検証・実機バグ修正の記録。

#### Wire / Wire1 の実機検証済み動作（既知の癖あり）

- `Wire`（Arduino connectorのI2Cピン、D18/D19、プレーンI2Cクラス）: 実機で
  バススキャン（ハング・クラッシュなし）に加え、**実デバイスとの実通信も
  確認済み**。P3T1035xUK-ARD（LM75B/P3T1755と同じ温度レジスタフォーマット、
  7-bitアドレス0x72）をD18/D19/3V3/GNDに接続し、`test_Wire_LM75B`
  （レジスタポインタ0x00へのwrite→リピートスタートで2バイトread、
  11-bit値をシフト＆0.125倍でdegC変換）で実機確認。ロジックアナライザで
  `Write[0x72]+ACK`→`0x00+ACK`→`Read[0x72]+ACK`→データ2バイト
  （最終バイトNAK）という正しいI2C読み出しシーケンスを確認し、Serial出力
  の`temp = 27.375 degC`も室温として妥当な値だった。
- `Wire1`（オンボードI3Cセンサーバス、MB_RX/MB_TX＝P1_16/P1_17、I3CをI2C_MODEで
  使用）: オンボードP3T1755からの生レジスタ読み取りで実機動作確認済み。ただし
  実装に2件の実機バグ修正が必要だった:
  1. **I3C1_SDA/I3C1_SCLの入力バッファが有効化されていなかった**: pin_mux.cの
     `BOARD_InitDEBUG_UARTPins()`（名前に反してI3C1のIBE設定も含む）がどこか
     らも呼ばれておらず、`PORT_SetPinMux()`はMUXフィールドしか触らないため、
     IBEがリセット後デフォルトのまま（無効）だった。I3Cペリフェラルはターゲッ
     トへの書き込みはできてもACK/データを読み取れず、writeは成功するが
     readは`kStatus_I3C_Nak`で失敗する、という形で発現した。`I3C::I3C()`
     コンストラクタで`_scl.input_buffer(true)`/`_sda.input_buffer(true)`を
     追加して解消（A153のSerial1 D0/D1バグと同じ問題パターン）。
  2. **I2C_MODEに切り替える前に一度も実I3Cバス動作をしていないと、以降の
     I2Cモード読み取りがアドレスフェーズで確実にNAKする**: `TwoWire::begin()`
     で`new I3C(...)`した直後、`mode(I2C_MODE)`に切り替える前に
     `ccc_broadcast(CCC::BROADCAST_RSTDAA, ...)`（それ自体は
     `kStatus_I3C_WriteAbort`で失敗するのが正常——動的アドレスを持つデバイス
     がまだ存在しないため）を一度実行することで解消。NXP公式デモ
     （`P3T1755_FRDM_MCXN947_demo_DAA`、`ref/dm-i3c-temperature-sensor-main.zip`）
     が常にこの順序（RSTDAA→I2Cモードアクセス）を踏んでいたことから発見。
     根本原因は未特定（I3C仕様上はバスフリー/START/アドレスヘッダ期間の
     プルアップアシストは常時有効なはずだが、`I3C_MasterInit()`だけでは
     プルアップアシストのステートマシンが起動せず、実際のSTART/STOPサイク
     ルを一度経験する必要がある、というSDK/シリコン側の初期化順序の問題で
     はないかと推測）。実機での制御されたA/Bテスト（このコードを入れた版・
     外した版を交互に書き込んで検証）で再現性を確認済み。**A153では確認上
     不要**（理由は確かめていない。以前ここに「A153のI3C_SDA/I3C_SCLはD18/D19と
     共有で実プルアップ抵抗があるため」と書いていたが誤り——A153のI3Cは
     `P0_16`/`P0_17`、D18/D19は`P1_8`/`P1_9`で別のピン。N947のオンボードI3Cバスは固定プル
     アップ抵抗R51/R52がschematic上でDNP、I3C1_PUR(P1_11)によるペリフェラル
     駆動プルアップに完全依存する設計）——`#ifdef CPU_MCXN947VDF`でN947限定
     にし、他チップに正体不明の追加I2Cバストランザクションが起きないように
     してある。

#### SPI の実機検証済み動作

MOSI(D11)-MISO(D12)ジャンパーによるループバックで`transfer()`/`transfer16()`/
`setBitOrder(LSBFIRST)`/`end()`→`begin()`再初期化まで一通り往復確認OK。

- **テスト設計上の注意（ハマった点）**: 最初LEDでの合否表示に`GREEN`を使った
  ところ「何も点灯していない」ように見えた。原因は`GREEN`がD10で、SPIの
  デフォルトChip Select（`SPI_CS`/`ARD_CS`）と同じ物理ピンだったため、SPI
  トランザクション中のCS制御とLED表示用の`digitalWrite`が同じピンを取り合っ
  ていた。`BLUE`に変更して解消。**N947のLED定義（`RED=D9`, `GREEN=D10`,
  `BLUE=D6`）のうちGREENだけがデフォルトSPI CSと重複するので、SPI関連の
  テストスケッチではLED表示にGREENを使わないこと**（ユーザー提供の
  `ref/r01lib_pin_table.xlsx`にピンの用途一覧あり、以後の確認で参照）。
- **ロジックアナライザによる最終確認済み**: `test_SPI_bitorder_end_transfer16.ino`
  をD10(CS)/D11(MOSI)/D12(MISO)/D13(SCLK)にプローブしてキャプチャ。
  ロジアナのSPIデコーダをMSBファースト（デフォルト）のままにすると、
  `LSBFIRST`設定時の`transfer16(0x5678)`はバイト内ビットが反転した値
  （下位バイト`0x78`→`0x1E`、上位バイト`0x56`→`0x6A`、下位バイトが先）と
  して表示される——デコーダ側を「Bit order: LSB first」に切り替えると
  `0x78`→`0x56`と正しい値・順序で表示されることを確認し、`bitOrder`が
  ハードウェアレベルで正しく反映されていることを実証した。CSが16ビット
  転送の間ずっとLOWを維持していること（1ワード=1トランザクション）も
  波形上で確認済み。Serial出力の`OK`判定と合わせて全項目確認完了。

#### analogRead の実機検証済み動作

`analogRead()`（A2-A5、LPADC/ADC0）は実機検証済み。当初A3をGND/3.3Vに
ショートして読み取り値の変化を確認、後日、定電圧源を使って`A2`-`A5`の
4チャンネル全てに既知の電圧（0-3.3V範囲）を与え、`test_analogRead_precision_N947`
で算出した電圧値が実際の設定電圧と正確に一致することを確認済み。
**A0/A1は非対応**（`io.h`で`DISABLED_PIN`——このボードでは配線されて
いない）。

- **訂正**: 当初「N947はLPADCではなくADC0/ADC1(`ADC_Type`)を持つためA153の
  AnalogInクラスはそのまま使えない」と誤って判断していたが、これは誤り。
  NXPのドライバは実際には両チップとも`ADC_Type`という同じ構造体型名を使っ
  ており（A153の`ADC0`も`(ADC_Type*)ADC0_BASE`）、ドライバ自体
  （`fsl_lpadc.c/h`、`LPADC_Init(ADC_Type *base, ...)`等）はA153と共通で
  使える。一度誤って削除した`fsl_lpadc.c/h`を、既存の版元SDK
  （`SDK_2_16_000_FRDM-MCXN947.zip`）から復元して実装した。
- **A153との相違点**（NXP公式のFRDM-MCXN947 LPADC pollingサンプルと突き合わせ
  て確認）:
  - N947はLPADCの前段として`VREF`ブロック（`fsl_vref.c/h`、新規取得）の
    初期化が必要（`SPC_EnableActiveModeAnalogModules(SPC0, kSPC_controlVref)`
    → `VREF_Init(VREF0, ...)`）。A153ではこのステップは不要だった
  - `FSL_FEATURE_LPADC_FIFO_COUNT`がN947では`2`（A153は`1`）のため、
    `LPADC_GetConvResult()`/`LPADC_DoResetFIFO()`はFIFOインデックス引数
    付きの版（`LPADC_DoResetFIFO0()`、`LPADC_GetConvResult(base,&r,0U)`）
    を使う必要がある
  - N947のA2-A5は`ADC0`の同じチャンネル番号をA/B面で共有する構成
    （A2=ch14 Bside, A3=ch14 Aside, A4=ch15 Bside, A5=ch15 Aside）——
    A153は各A-pinが別々のチャンネル番号だったため、この差を意識せずに
    済んでいた。`lpadc_conv_command_config_t.sampleChannelMode`で明示的に
    A/B面を指定する必要がある
  - `port_pin_config_t`はビットフィールド構造体で、実際に存在するフィー
    ルドは`FSL_FEATURE_PORT_HAS_*`マクロの組み合わせでチップごとに変わる
    （N947には`driveStrength1`フィールドが存在しない）。A153のコードは
    位置指定初期化（`{val1, val2, ...}`）を使っていたため、そのままN947
    に持ってくるとコンパイルエラーになった——フィールド名を明示する初期
    化に書き換えて解消
- `analogReadResolution()`は実装済み（デフォルト10bit）。`analogReference()`
  はA153と同様no-op（リファレンス電圧はハードウェア固定）

#### analogWrite の実機検証済み動作

`analogWrite()`はFlexPWM1（`PwmOut`クラス、A153のFlexPWM0版と同じ設計）
で実装済み・実機検証済み。対応ピンは`PWM0`-`PWM5`（`P2_2`-`P2_7`、
"Arduino Shield Compatible Headers"シート上のPWM専用ヘッダ）——A153と
共通の名前で使える。

- **ピン名`PWM0`/`PWM1`の名前衝突と解決（重要）**: このチップのSDKは
  `PWM0`/`PWM1`という名前をFlexPWMペリフェラルのインスタンスマクロとして
  既に使っている（`#define PWM0 ((PWM_Type*)PWM0_BASE)`等）。当初はこの
  衝突を避けるため論理ピン名を`PWM_0`-`PWM_5`（アンダースコア付き）と
  していたが、後日「マクロは共通で`PWM0`が使えるようにしたい」という
  方針でA153と同じ素の`PWM0`-`PWM5`に統一した。`io.h`側でSDKの`PWM0`/
  `PWM1`マクロを`#undef`してからArduinoピン名として再定義（この
  パターン自体は別プロジェクト`LEDDriver_NXP_Arduino`の`LEDDriver.h`
  における同種の衝突回避で既に前例あり）。`PwmOut.cpp`側は、この`#undef`が効く前（`io.h`を
  includeする前）にSDKの`PWM1`（`FlexPWM1`インスタンスへのポインタ）の
  値を`FLEXPWM1`という別名に退避してから使うことで、ドライバ呼び出し
  自体は引き続き正しいペリフェラルを参照するようにした。A153はSDKの
  インスタンスマクロが`FLEXPWM0`だったため、この衝突自体が最初から
  起きていない。他チップへの移植時は同様の名前衝突に注意

- **実機バグ発見・修正1: 物理ピンがA153流用のまま、実際は未配線の
  テストポイントだった**: 初回実装ではA153と同じ物理ピン番号（`P3_6`..
  `P3_11`）をそのまま流用していたが、`pin_mux.c`のラベルを確認すると
  この範囲は`TP8`/`TP12`-`TP18`/`TP31`という**テストポイント**（基板上の
  裸パッド）にしか繋がっておらず、`J3`/`J12`のようなコネクタには一切
  出ていないと判明。実機ロジアナで該当ピンに何も出ていないことから発覚
  し、ユーザー提供の回路図（`ref/FRDM-MCXN947SH.pdf`、"Arduino Shield
  Compatible Headers"シート、12ページ）を確認したところ、実際にヘッダ
  （`J12`、一部`J3`と共有）に出ているPWM対応ピンは`P2_2`-`P2_7`で、
  使用ペリフェラルも`FlexPWM0`ではなく`FlexPWM1`だった。`PWM0`-`PWM5`
  への割り当ては、その回路図のヘッダに直接印字された`PWM0`-`PWM5`の
  シルク印刷ラベルに合わせた（そのため物理ピン順にはなっていない：
  `PWM0`=`P2_3`、`PWM1`=`P2_2`、`PWM2`=`P2_5`、`PWM3`=`P2_4`、
  `PWM4`=`P2_7`、`PWM5`=`P2_6`）

- **実機バグ発見・修正2: ALT値の誤り（`P2_2`/`P2_3`のみ）**: 上記1の修正
  直後、ロジアナを全6ピンに繋いだ状態で`PWM0`（`P2_3`）を単体動作させ
  ても**どのピンにも何も出ない**という報告があり発覚。ALT値は
  I3C1_SDAのAlt10確認で確立した「pin_mux.cのpin_signal文字列内の位置を
  数える」方式で導出していたが（`P2_4`-`P2_7`の4ピンは結果的に正しく
  Alt5だった）、`P2_2`/`P2_3`だけはこの方式が誤った値（Alt6/Alt4）を
  出していた——`P2_2`のalt-function一覧に他のピンには無い`CLKOUT`という
  項目が余分に挟まっており、この項目がマルチプレクサのスロットを消費
  していないため、カウント方式が1つずれていた（`P2_3`も同様の理由で
  ずれ）。ローカルにクローン済みのZephyrプロジェクト
  （`~/dev/ArduinoCore/modules/hal/nxp/dts/nxp/mcx/MCXN947VDF-pinctrl.h`、
  NXP公式データから生成されたシリコン正確なpinctrlヘッダ）の
  `N9X_MUX(port,pin,mux)`マクロで全6ピンを突き合わせたところ、**全ピン
  共通でAlt5**という単純な答えが判明。修正後、ロジアナで`PWM0`単体
  動作を再確認し正常動作を確認
  - **教訓**: pin_mux.cのコメント文字列内での位置カウントは有用な手段
    だが単独では信頼しきれない。今回のように途中に「マルチプレクサの
    スロットを消費しない特殊項目」（`CLOCK_OUT`等）が挟まるケースが
    あるため、可能な場合はZephyrのpinctrlヘッダのような、より権威ある
    ソースと突き合わせ、最終的には必ず実機で確認すること
- **実機確認済み（全6チャンネル・独立性込み）**: `test_analogWrite_all_channels.ino`
  で、(A) 6チャンネル同時に異なる固定duty比（PWM0≈10%〜PWM4≈90%）を
  出力し全チャンネルが個別に正しい値で出ることを確認、(B) `PWM0`/`PWM1`
  （sm2共有）・`PWM2`/`PWM3`（sm1共有）・`PWM4`/`PWM5`（sm0共有）の
  各ペアで片方を50%固定しもう片方を0→100%で掃引しても固定側が影響を
  受けないこと（周期はサブモジュール単位で共有・dutyはチャンネル単位で
  独立という設計どおりの動作）を、ロジアナで全6ピン同時キャプチャして
  確認済み

#### tone / noTone の実機検証済み動作

`tone()`/`noTone()`はCTIMER0ベースで実装済み・実機検証済み（A153とほぼ
同一のロジック、任意のデジタルピンでソフトウェアトグル）。

- このファイル（`arduino_tone.cpp`）はCPU依存の`#ifdef`分岐が一切ない、
  完全にチップ非依存な実装だった。ただしN947のSDKではクロック分周器の
  シンボル名がA153と異なる（A153=`kCLOCK_DivCTIMER0`、N947=
  `kCLOCK_DivCtimer0Clk`——大文字小文字だけでなく"Clk"サフィックスの
  有無も違う）。同様に分周設定関数自体も名前が異なる
  （A153=`CLOCK_SetClockDiv`、N947=`CLOCK_SetClkDiv`）。NXP公式の
  FRDM-MCXN947 CTIMER driver example（`simple_match_interrupt`）で
  該当箇所を確認して修正
- `CTIMER0`インスタンス・`CTIMER0_IRQn`・`kFRO12M_to_CTIMER0`・
  `CLOCK_GetCTimerClkFreq()`はA153と共通の名前でそのまま使える
- `drivers/subdir.mk`に`fsl_ctimer.c`（既にdriversフォルダには存在して
  いたが未ビルドだった）を追加、`arduino_layer/subdir.mk`に
  `arduino_tone.cpp`を追加
- **実機確認済み**: `examples/Arduino_compatible_API/test_tone`
  （D13、"Twinkle Twinkle Little Star"のメロディを262Hz-440Hzの範囲で
  演奏）を実機フラッシュし、圧電サウンダで実際にメロディが鳴ることを
  確認。`tone()`は任意のデジタルピンを使う汎用GPIOトグル実装のため、
  analogWriteのような固定ピンテーブルに起因するバグのリスクはなく、
  一度で正常動作を確認できた。`test_tone`/`test_shiftOut_pulseIn_random`
  （tone()依存）が以前はN947でリンクエラーになっていたが、今回の実装で
  解消したことも確認済み
- `Serial1`（D0/D1ハードウェアUART）は**D0/D1では見送り（意図的に未対応）**。
  D0/D1（ARD_D0/ARD_D1、物理ピンP4_3/P4_2）のFlexCommとしての alt機能は
  FC2_P2/FC2_P3のみで、これは`Wire`（I2C_SDA/SCL=D18/D19、`LPI2C2`＝
  FlexComm2）が既に専用で使っているのと**同じFlexComm2インスタンス**。
  LP_FLEXCOMMは1インスタンスにつき同時にひとつのモード（UART/I2C/SPI）
  しか持てないため、D0/D1をSerial1として使うには`Wire`を諦める必要があ
  り、両方を同時に使うスケッチは書けない。この制約をユーザーに提示し、
  見送りの判断となった（A153のようにD0/D1が独立したLPUART専用ピンでは
  ない、N947固有の物理的制約）。
  （経緯として、A153から`arduino_serial.cpp`をそのまま移植した際、D0/D1を
  r01lib `Serial.cpp`の`s_pinMap[]`（USBTX/USBRX→LPUART4の1エントリのみ）に
  解決できず`panic()`が`static`初期化時（`setup()`実行前）に発火し、SOSの
  モールス信号でLEDが点滅し続ける実機バグが最初に見つかった。GDBで`_base`
  が`nullptr`のままなことを確認して特定・修正済み——D0/D1で`Serial1`を参照
  するスケッチは現在コンパイルエラー（`'Serial1' was not declared in this
  scope`）になる。）
  **後日、`Serial1`自体はMikroBusヘッダ（`MB_TX`/`MB_RX`）向けに実装・実機
  検証済み——後述の「MikroBusのSPI/I2C/UART」セクション参照。**

#### 全GPIOピンの出力確認と`pinMode()`のバグ修正（実機検証済み）

`D0`-`D19`（16本）・`A2`-`A5`（4本）・MikroBusヘッダ（`J5`/`J6`、11本、
`MB_AN`除く）の全`digitalWrite`対応ピンで出力が出ることを、それぞれ
専用のテストスケッチ（1本ずつ200msのHIGHパルスを順番に出す「歩くビット」
パターン）とロジックアナライザで実機確認済み。

- **実機バグ発見・修正: `MB_RX`/`MB_TX`だけ出力が出ない**: MikroBus
  ピンのテスト中、`MB_RX`/`MB_TX`（`P1_16`/`P1_17`）だけ信号が全く出ない
  現象が発覚。原因を`pin_mux.c`で調査したところ、`BOARD_InitPins()`が
  起動時にこの2ピンを**明示的にALT10（I3C1_SDA/I3C1_SCL）へ固定**して
  いると判明——オンボードP3T1755温度センサー用のI3Cバスとして使うための
  設計。一方`DigitalInOut`側の`pinMode()`実装は、ピンが既にGPIO(ALT0)で
  ある前提でGPIOレジスタ（方向・出力値）だけを操作し、PORT MUXフィールド
  には一切触れない作りだった。`I2C`/`I3C`クラスの`begin()`は`pin_mux()`
  を明示的に呼んでALT変更するが、その逆方向（一度I2C/I3Cで使ったピンを
  `pinMode()`でGPIOへ戻す）はコード上どこにも実装されていなかった——
  他の全ピンはブート時デフォルトが偶然ALT0（GPIO）なため今まで問題が
  表面化しなかっただけで、`D18`/`D19`（`Wire`用）も含め本来同じ欠陥を
  抱えていたことが判明。`arduino_layer/arduino_io.cpp`（現在は`cores/arduino/arduino_api/arduino_io.cpp`）の`pinMode()`を
  修正し、新規ピン生成時・既存ピン再設定時のどちらでも明示的に
  `->pin_mux( 0 )`（ALT0=GPIO）を呼ぶよう変更。これにより`pinMode()`は
  そのピンが直前にどの周辺機能（I2C/I3C/SPI/PWM等）で使われていたかに
  関わらず、確実にGPIOとして再取得する
- **双方向切り替えの実機確認**: `onboard_temperature_sensor.ino`
  （`Wire1`経由でI3Cモードのオンボードセンサーにアクセス）→
  `test_digitalWrite_mikrobus_pins.ino`（同じ`MB_RX`/`MB_TX`ピンを
  プレーンGPIOとして駆動）の順に実機で連続実行し、`MB_RX`/`MB_TX`が
  I3CモードとプレーンGPIOモードの間で正しく切り替わることを確認完了
- 確認用スケッチ: `test_digitalWrite_all_pins`（D0-D13,D18,D19）、
  `test_digitalWrite_mikrobus_pins`（MikroBusヘッダ）、
  `test_digitalWrite_analog_pins`（A2-A5）。いずれも実機ロジアナで
  確認済み

#### MikroBusのSPI/I2C/UART: `Wire2`/`SPI1`/`Serial1`（実機検証済み）

MikroBusヘッダの`MB_SDA`/`MB_SCL`（I2C）・`MB_MOSI`/`MB_MISO`/`MB_SCK`/
`MB_CS`（SPI）を、`Wire`/`SPI`とは独立したペリフェラルインスタンスとして
使えるようにした。新規グローバルインスタンス`Wire2`（I2C）・`SPI1`
（SPI）を追加。

- **ペリフェラルインスタンスの特定**: `I2C`/`SPI`クラスのコンストラクタ
  は、渡されたピンに関わらず`unit_base`（実際に叩くLPI2C/LPSPIレジスタ）
  がコンパイル時に単一のマクロへ固定されている作りだった（`Wire`は常に
  `LPI2C2`、`SPI`は常に`LPSPI1`）。そのままMikroBusピンを渡しても、
  MUXだけMikroBus側に切り替わり中身はD18/D19やD10-D13用のペリフェラルの
  ままという不整合になるため、新規ペリフェラル追加が必要だった。
  `pin_mux.c`のalt-function一覧とZephyrの`MCXN947VDF-pinctrl.h`
  （シリコン正確、位置カウント方式の失敗を教訓に最初から採用）を突き合
  わせ、`MB_SDA`(`P1_0`)/`MB_SCL`(`P1_1`)は`FlexComm3`(`LPI2C3`)・Alt2、
  `MB_MOSI`(`P3_20`)/`MB_MISO`(`P3_22`)/`MB_SCK`(`P3_21`)/`MB_CS`(`P3_23`)
  は`FlexComm6`(`LPSPI6`)・Alt3で、4ピンとも統一されていることを確認
- **他ボードに既存パターンあり**: `i2c.cpp`/`r01lib_spi.cpp`を確認したと
  ころ、A156向けの分岐には既に`MB_SDA`/`MB_SCL`・`MB_MOSI`/`MB_SCK`
  （SPI版はMikroBus専用ピンセット）をサポートするコードが存在していた
  （N947だけ未実装だった）。この既存パターンをそのままN947向けに移植
- **実装**: `mcu.cpp`の`init_mcu()`にFlexComm3/FlexComm6のクロック供給
  （`CLOCK_SetClkDiv`+`CLOCK_AttachClk(kFRO12M_to_FLEXCOMMx)`、既存の
  FlexComm1/2と同じ設定）を追加。`i2c.cpp`の`I2C`コンストラクタに
  `MB_SDA`/`MB_SCL`分岐（`unit_base=LPI2C3`）、`r01lib_spi.cpp`の`SPI`
  コンストラクタに`MB_MOSI`/`MB_MISO`/`MB_SCK`/`MB_CS`分岐
  （`unit_base=LPSPI6`）を追加
- **`SPIClass`の構造変更**: 従来`SPIClass`は引数なしの単一インスタンス
  固定（`D10`-`D13`決め打ち、内部の`r01libSPI*`もファイルstatic変数で
  全インスタンス共有）だった。`TwoWire`と同じ設計（コンストラクタで
  ピンを受け取る）に変更——`SPIClass(int mosi=ARD_MOSI, int miso=ARD_MISO,
  int sclk=ARD_SCK, int cs=ARD_CS)`、`r01libSPI*`もインスタンスメンバに
  変更。既存の`SPI`（引数なしデフォルト構築、後方互換）はそのまま、
  新規`SPI1(MB_MOSI, MB_MISO, MB_SCK, MB_CS)`を追加
- **実機確認済み**: `Wire2`は`test_Wire2_MikroBus_N947`（バススキャン、
  デバイス未接続でもハング・クラッシュなし）、`SPI1`は
  `test_SPI1_MikroBus`（`MB_MOSI`-`MB_MISO`ループバック、
  `transfer()`/`transfer16()`）で実機確認——ロジアナ波形・Serial出力の
  両方でOK

##### `Serial1`（MikroBus UART、`MB_TX`/`MB_RX`）

ユーザーから「`MB_RX`/`MB_TX`を`Serial1`にできる？」と依頼。D0/D1の
`Serial1`は上記のとおりFlexComm2競合で見送り済みだったが、`MB_RX`/
`MB_TX`（`P1_16`/`P1_17`）は事情が異なると判明——`pin_mux.c`のalt-function
一覧を確認したところ`FC5_P0`/`FC5_P1`（`FlexComm5`、Zephyrのpinctrlヘッダ
でAlt2と確認）という、`Wire2`が使う`FlexComm3`とも`I3C1`（専用ペリフェラ
ルでFlexCommを消費しない）とも別の、**未使用のFlexCommインスタンス**が
使えた。つまりこの2物理ピンは、GPIO・`Wire1`（I3C1）・`Serial1`
（FlexComm5/LPUART5）の3用途を排他的に切り替えて使える。

- **実装**: `mcu.cpp`にFlexComm5クロック分周設定を追加。`Serial.cpp`の
  `s_pinMap[]`（USBTX/USBRX→LPUART4の1エントリのみだった）に`MB_TX`/
  `MB_RX`→`LPUART5`のエントリを追加、`LP_FLEXCOMM5_IRQHandler`も追加。
  `arduino_serial.cpp`/`.h`に、以前D0/D1向けに一度削除した`Serial1`グロー
  バルインスタンスを、今度は`MB_TX`/`MB_RX`向けとして復活
- **実機バグ発見・修正: SOSパニック（`arduino_io.h`のインクルードによる
  ピン値の衝突）**: 実装直後、実機フラッシュしたところSOSのモールス信号
  でLEDが点滅し続ける不具合が発生——過去のA153移植時のD0/D1バグと全く同じ
  症状。原因は`arduino_serial.cpp`が`arduino_io.h`をincludeしていたこと。
  `arduino_io.h`は`MB_TX`/`MB_RX`をArduinoピン番号リナンバリングの対象に
  含んでおり（`#undef`してから小さな連番の`enum`値として再定義する仕組
  み）、`SerialClass Serial1( MB_TX, MB_RX )`の宣言がこのincludeより後にあ
  ったため、`MB_TX`/`MB_RX`が生のr01lib物理ピン値ではなく再番号化された
  値に置き換わっていた。一方`Serial.cpp`の`s_pinMap[]`は生のr01lib
  `io.h`の値と比較する作りのため一致せず、`Serial::resolve_pins()`が
  `_base`を`nullptr`のままにし、コンストラクタ内の`panic()`が`static`初
  期化時（`setup()`実行前）に発火していた。`arduino_io.h`のinclude・
  リナンバリングが効く**前**に`constexpr int SERIAL1_TX_PIN = MB_TX;`等
  で生の値を退避し、`Serial1`の構築にはその退避値を使うよう修正
- **実機確認済み（3用途の排他切り替えを含む）**: `test_Serial1_MikroBus_N947`
  （`MB_TX`-`MB_RX`ループバック）で波形・Serial出力とも問題なしを確認。
  さらに`onboard_temperature_sensor`（`Wire1`でI3Cアクセス）→
  `test_digitalWrite_mikrobus_pins`（プレーンGPIO）→
  `test_Serial1_MikroBus_N947`（UART）の順に実機で連続実行し、同じ2本の
  物理ピンがI3C・GPIO・UARTの3モードを正しく切り替えられることを確認

#### 0.7.0で分かったこと（実機検証済み）

- **`Wire2`はコントローラとしては動くが、I2Cターゲットにはなれない**:
  `Wire`（LPI2C2）とジャンパでつなぎ、書き込み・読み出し・バススキャンが
  通った（`Wire2`のコントローラとしての初めての実機確認）。一方、ターゲット
  としては、自分宛てのアドレスが来てもLPI2C3のスレーブステータスが0のまま
  で、スレーブ側のレジスタは動いている`Wire`とすべて一致していた。原因は
  見つかっていない。`Wire2.begin(address)`はその旨のメッセージで止まる
- **`setWireTimeout()`は`Wire2`でも効く**: `test_Wire_setWireTimeout`
  （`release_check/14`）で、`MB_SCL`-`MB_PWM`＋`MB_SDA`-`MB_INT`のジャンパを
  使って確認。上限はどのバス速度でも約87ms
- **`EEPROM`はフラッシュの第2バンクの末尾64KB**: 1回の書き込みは128バイト
  のレコード（このフラッシュが一度に書ける最小単位）。SDKの`fsl_flash.c`を
  無改変で使う。書き換え中は割り込みは止まらないが、書き込みが終わるまで
  スケッチが待つので、長い書き込み（約11ms）の間に受信が続くと`Serial`の
  64バイトの受信バッファがあふれる（115200bpsの連続受信で約60バイト欠落）
- **消去・書き込みの途中でリセットされたフラッシュは、読むとバスフォールトに
  なる**: ECCが合わなくなるため。`EEPROM`は以前、その次の起動で最初に読んだ
  所でハングしていた（アップロードではこの領域を消さないので、以後毎回）。
  今はフォールトを止めて読み、読めない所は使っていない半分・途中で切れた
  レコードとして扱う。ウォッチドッグで書き込み中に1000回リセットした試験で、
  245回の起動が読めないフラッシュを見つけ、すべて正しく続いた（A153では
  2000回で一度も起きていない）
- **2枚つないだままのデバッグ**: gdb-bridgeは`LinkServer probes`の`Device`列
  が`MCXN947`のプローブを選ぶ。macOS・Windows・Linuxで確認

### FRDM-MCXA156（`variants/frdm_mcxa156/README.md`から）

0.8.0で追加したFRDM-MCXA156のボード定義。


#### 前提にしているボードの改造

ピン配置の詳細は[`PIN_MAPPING_A156.md`](../PIN_MAPPING_A156.md)。

- **R59・R60を2-3側へ付け替える**（工場出荷時は1-2側）。
  付け替えるとArduinoヘッダのD10が`P2_6`（`LPSPI1_PCS1`）、D11が`P2_13`（`LPSPI1_SDO`）になり、
  `SPI`がD10〜D13に出る。付け替えていないボードでは、D10・D11は`P3_13`・`P3_15`（PWM出力、`P3_13`は緑LEDとも共用）につながり、
  `SPI`のCSとMOSIはシールドに届かない。このコアは付け替えたボードを前提にしている
- **R75・R76を外す**。工場出荷時はA4（`P1_12`）・A5（`P1_13`）がCANトランシーバ（TJA1057）にもつながっていて、
  A4はトランシーバに駆動される。A0〜A3は影響を受けない

#### ファイルの出どころ

`include/`・`src/`・`svd/`のファイルはすべて`SDK_2_16_000_FRDM-MCXA156.zip`（SDK Builderから取得）から**無改変で**コピーしたもの。
コアが取り込んでいる共有ドライバ（`cores/arduino/sdk/`）と同じ2.16.000で、そちらはこのzipのものとバイト単位で一致する。

| ファイル | zip内の場所 |
|---|---|
| `MCXA156.h`・`MCXA156_features.h`・`fsl_device_registers.h`・`system_MCXA156.{h,c}` | `devices/MCXA156/` |
| `fsl_*.{h,c}` | `devices/MCXA156/drivers/` |
| `board`・`clock_config`・`peripherals`・`pin_mux`の`.{h,c}` | `devices/MCXA156/project_template/` |
| `startup_mcxa156.cpp` | `devices/MCXA156/mcuxpresso/` |
| `cmsis_*.h`・`core_cm33.h`・`mpu_armv8.h`・`tz_context.h` | `CMSIS/Core/Include/` |
| `svd/MCXA156.svd` | `devices/MCXA156/MCXA156.xml`（拡張子だけ変更。`SW-Content-Register.txt`の`SDK_Device`でBSD-3-Clause） |

FRDM-MCXA153のvariantとの違い:
- **`clock_config.c`・`pin_mux.c`がSDKのテンプレートそのもの**。A153はConfig Toolsで作った版で、
  `BOARD_BootClockFRO96M()`がLPI2C・LPSPI・LPUART・I3C0などのクロックを`FRO_HF_DIV`に付け替え、
  `BOARD_InitPins()`が全ポートのクロックとリセットを扱う。A156のテンプレートはどちらもしない
  （`BOARD_InitPins()`はPORT0とデバッグUARTのピンだけ）ので、その分は`cores/arduino/r01lib/mcu.cpp`の
  `init_mcu()`のA156分岐で行う。結果のクロックはA153と同じで、`Wire`・`Wire1`・`SPI`・`SPI1`は`FRO_HF_DIV`（96MHz）
- **`fsl_lpadc`・`fsl_ctimer`が版どおり**。A153のこの2つは新しいSDKから持ってきたもの（`fsl_lpadc` 2.9.5）で、
  A156は2.16.000の版（`fsl_lpadc` 2.8.4。N947と同じ）
- **FPUあり**（`-mfpu=fpv5-sp-d16 -mfloat-abi=hard`、SDKのプロジェクトと同じ）

#### リンカスクリプト

メモリマップはSDKのマニフェスト（`FRDM-MCXA156_manifest_v3_14.xml`）の値:
`PROGRAM_FLASH` 1MB、`SRAM` 120KB（`0x20000000`）、`SRAMX` 12KB（`0x04000000`）。
フラッシュの末尾16KB（8KBセクタ2つ）を`EEPROM`ライブラリ用に`PROGRAM_FLASH`から外している。
セクションの並びはA153のスクリプトと同じで、A153の`SRAMX1`に当たる領域が無いのでその分のセクションを除いた。
ヒープ16KB・スタック4KBはN947と同じ。

#### 実機で分かったこと

- **リセット後、ほぼ全ピンの入力バッファ（`PCR.IBE`）が切れている**。`P0_6`（SW3）と、`pin_mux.c`がデバッグUART用に設定する`P0_2`以外は0。
  そのままでは`digitalRead()`が常に0になり、`Wire`は最初の転送で止まる（LPI2CがSCLのHighを見られない）。
  `cores/arduino/r01lib/io.cpp`の`DigitalInOut`が、コンストラクタと`pin_mux()`で入れる
  （`pin_mux()`でも入れるのは、`AnalogIn`がアナログピンで切り、`pinMode()`が`pin_mux()`を呼ぶため。
  この`AnalogIn`の分はA153・N947でも同じで、0.8.0から3ボードとも入れている）

#### 実機確認

| 項目 | 結果 |
|---|---|
| 起動、`Serial`（USB） | `hello_world`で確認 |
| `EEPROM` | `test_EEPROM`がALL OK（リセットをまたいだ保持も）。もう一度書き込んでも前回のデータが残った |
| `Wire`（D18/D19） | スキャンでオンボードのP3T1755（`0x48`）が見つかり、温度が読めた |
| `Wire`・`Wire1`のターゲットモード | `test_Wire_target_self`が両方ともALL OK（`Wire1`の`LPI2C3`も応答する。N947の`LPI2C3`は応答しない） |
| `release_check/01` | ALL OK（クロックの値、`Wire`でのセンサー、`Wire1`のスキャンを含む） |
| `release_check/11`（D0-D1、D2-D3） | ALL OK（`Serial1`の12形式をRXピンからビット単位で、`end()`・`serialEvent1`、高速GPIO） |
| `SPI`（D11-D12） | `test_SPI_bitorder_end_transfer16`が全項目OK |
| `SPI1`（`MB_MOSI`-`MB_MISO`） | `test_SPI1_MikroBus`が全項目OK |
| `release_check/12`（D11-D12、`MB_MOSI`-`MB_MISO`） | ALL OK（`SPI`の分割転送・旧API、`SPI1`を含む） |
| `release_check/13`（D0-D1、D2-D3、D4-D5、D6-D7、`PWM0`（J3の5番）-D8） | ALL OK（`shiftOut`・`shiftIn`、`tone`を`pulseIn`で496us、`mcxRCServo`の16ビット分解能のパルスが499/1448/2399us） |
| `release_check/21`（上の配線＋`MB_TX`-`MB_RX`） | 約57秒・285周でWARNINGなし。`Serial1`・`Serial2`のループバックは欠落なし、`SPI1`の折り返しは毎回一致、`Wire1`（何もつないでいないMikroBus）は毎回NAK（`134`。0.10.0までの値）で止まらない |
| `release_check/14`（D19-D8、D18-D7、`MB_SCL`-`MB_PWM`、`MB_SDA`-`MB_INT`） | ALL PASS（`Wire`・`Wire1`とも。上限は100kHzで約88ms、400kHzで約22ms） |
| `Wire`と`Wire1`をつないだ形（`MB_SDA`-D18、`MB_SCL`-D19） | `release_check/15`（当時の名前は`test_Wire_Wire1_jumpered_A156`）がALL OK（`Wire1`からP3T1755が`Wire`と同じ値で読める、400kHzでも読める、`Wire`↔`Wire1`のターゲットモードが両方向で動く、D18・D19をLOWに押さえると`Wire1`は8usで失敗を返し、離すと戻る） |
| `release_check/04` | CONFLICT・MISMATCHなし（`Wire`・`Wire1`・`Serial1`・`Serial2`・`SPI1`・`PwmOut`・`AnalogIn`を同時に） |
| `release_check/06` | 2回ともALL OK（自分でかけるリセットをまたいだ保持、前回のデータが書き込みのあとも残る） |
| `release_check/07` | ALL OK（1000回のうち書き込み中に切られたのが759回、すべて書く前か書いた後の値に戻り、読めないフラッシュで起動したのは0回） |
| `release_check/08` | ALL OK（`attachInterrupt()`のあとも`pinMode()`のプルと出力が残る、`CHANGE`が両エッジ、`analogRead()`のあとの`pinMode()`で入力バッファが戻る） |
| `analogRead`（`A0`〜`A5`、R75・R76を外したあと） | 6本とも動く |
| `release_check/23`（Waveshare 2.8インチTFTタッチシールド） | `SDBitmapViewer`でSDカードのBMPが正しく描かれた（LCDとSDカードが`SPI`を分け合い、CSは`D10`・`D5`。`SDBitmapViewerDemo`はライブラリ側がこのボードを対象にしていない） |
| `release_check/22`（外付けのLM75系モジュールをD18/D19に） | 温度が読めた（オンボードのP3T1755と同じバスで） |
| `release_check/24`（N947とD18-D18、D19-D19、GND-GND） | 両ボードともALL OK |
| Arduino IDE（macOS） | 3枚つないだまま書き込みとDebugボタン（ブレークポイント、ステップ実行）が動く。このボードのプローブは`LinkServer probes`の`Device`列が空で、gdb-bridgeはそれを選ぶ |
| `release_check/03`（SW2＝`P1_7`） | 立ち下がりエッジで3回とも数え青LEDが切り替わる、`detachInterrupt()`後は反応しない、LOWレベルで押している間に数百万回 |

0.8.0の`attachInterrupt()`の修正のあと、R75・R76を外した同じ基板で`release_check`の`01`〜`04`・`06`〜`08`・`11`〜`15`・`21`〜`24`をすべて流し直し、どれも通った（2026-10-05）。

`release_check/02`（目で見る確認）も通った: 全ピンの巡回、`PWM0`〜`PWM5`のduty、`PWM0`を変えても`PWM1`が変わらないこと、`analogWriteFrequency()`の4つの周波数、`D13`の`tone()`。`D2`のトグルは`digitalWrite()`で1.274MHz、SDKのAPIで43.619MHz。

### FRDM-MCXN236（`variants/frdm_mcxn236/README.md`から）

0.9.0で追加したFRDM-MCXN236（Rev C）のボード定義。


#### 前提にしているボードの改造

ピン配置の詳細は[`PIN_MAPPING_N236.md`](../PIN_MAPPING_N236.md)。

- **R25・R67を外す**。工場出荷時はA1（`P4_15`）・A2（`P4_16`）がCANトランシーバ（TJA1057）の`RXD`・`TXD`にもつながっていて、
  トランシーバは常に電源が入ったノーマルモードなので、A1はその出力に駆動される。外すとFlexCANは使えなくなる
- A3（`P4_17`）は青色LEDと共用で切り離せないので、コアはデジタルピンとして扱い、`analogRead(A3)`は`-1`を返す
- SJ1・SJ2は工場出荷時の1-2のまま（D10・D11が`SPI`）

#### ファイルの出どころ

`include/`・`src/`・`svd/`のファイルはすべて`SDK_2_16_000_FRDM-MCXN236.zip`（SDK Builderから取得）から**無改変で**コピーしたもの。
コアが取り込んでいる共有ドライバ（`cores/arduino/sdk/`）と同じ2.16.000で、そちらはこのzipのものとバイト単位で一致する。

| ファイル | zip内の場所 |
|---|---|
| `MCXN236.h`・`MCXN236_features.h`・`fsl_device_registers.h`・`system_MCXN236.{h,c}` | `devices/MCXN236/` |
| `fsl_*.{h,c}`（下の3つを除く） | `devices/MCXN236/drivers/` |
| `fsl_flash.{h,c}`・`fsl_flash_ffr.h`・`fsl_flexspi_nor_flash.h` | `devices/MCXN236/drivers/romapi/flash/`（`.c`は`src/`の下） |
| `board`・`clock_config`・`peripherals`・`pin_mux`の`.{h,c}` | `boards/frdmmcxn236/project_template/` |
| `startup_mcxn236.cpp` | `devices/MCXN236/mcuxpresso/` |
| `cmsis_*.h`・`core_cm33.h`・`mpu_armv8.h`・`tz_context.h` | `CMSIS/Core/Include/` |
| `svd/MCXN236.svd` | `devices/MCXN236/MCXN236.xml`（拡張子だけ変更。`SW-Content-Register.txt`の`SDK_Device`でBSD-3-Clause） |

ボード用のテンプレート（`boards/frdmmcxn236/`）を使った。デバイス用（`devices/MCXN236/project_template/`）とは`board.h`・`pin_mux.c`などが違い、
ボード用はデバッグUART（`P1_8`/`P1_9`）のピン設定とLEDの定義を持つ。

FRDM-MCXN947のvariantとの違い:
- **`clock_config.c`・`pin_mux.c`がSDKのテンプレートそのもの**。`BOARD_BootClockPLL150M()`はN947と同じく周辺のクロックをつながない。
  `BOARD_InitBootPins()`はPORT1のクロックとデバッグUARTの2本だけを設定する（N947のConfig Tools版はPORT0〜4のクロックと多くのピンの入力バッファを入れる）。
  残りは`cores/arduino/r01lib/mcu.cpp`の`init_mcu()`のN236分岐で行う
- `fsl_*`のドライバは、`fsl_clock.{h,c}`・`fsl_reset.h`・`fsl_inputmux_connections.h`以外はN947のものとバイト単位で同じ
- シングルコアなので`boot_multicore_slave.c`は無い
- FPUあり（`-mfpu=fpv5-sp-d16 -mfloat-abi=hard`）、コアクロック150MHz（PLL0）はN947と同じ

#### リンカスクリプト

メモリマップはSDKのマニフェスト（`FRDM-MCXN236_manifest_v3_14.xml`）の値:
`PROGRAM_FLASH0`・`PROGRAM_FLASH1`が512KBずつ（連続して1MB）、`SRAM` 224KB（`0x20000000`）、`SRAMX` 96KB（`0x04000000`）。
フラッシュの末尾64KB（第2バンク、32KBずつ2つ）を`EEPROM`ライブラリ用に`PROGRAM_FLASH`から外している（N947と同じ作り）。
セクションの並びはA156のスクリプトと同じ。ヒープ16KB・スタック4KBは他のボードと同じ。

#### FlexComm2の共有

`Serial1`（D0/D1、`LPUART2`）と`Wire1`（MikroBusのI2C、`LPI2C2`）は同じLP_FLEXCOMM2にある。D0/D1は`FC2_P3`/`FC2_P2`で、
LPUARTがこの2本に出るのはFlexCommを「LPI2CとLPUARTの両方」のモード（`LP_FLEXCOMM_PERIPH_LPI2CAndLPUART`）にしたときだけ。
SDKの`LPUART_Init()`・`LPI2C_MasterInit()`・`LPI2C_SlaveInit()`はモードを自分の分だけに書き換え、`LPUART_Deinit()`・`LPI2C_MasterDeinit()`は
FlexComm全体をリセットする。そこでコアは:
- 3つの初期化のあとで`flexcomm_keep_shared()`（`mcu.h`）を呼び、両方のモードに戻す
- FC2では、`Serial`のコンストラクタでFlexCommをリセットせず、`Serial::reinit()`で`LPUART_Deinit()`を、`I2C`のデストラクタで`LPI2C_MasterDeinit()`を呼ばない
  （`LPUART_Init()`はLPUARTだけをソフトウェアリセットし、`I2C`のデストラクタはLPI2Cのマスタだけをリセットする）
- 割り込みは`Serial.cpp`の`LP_FLEXCOMM2_IRQHandler()`が受け、LPUARTの分を`Serial1`に渡したあと、SDKのハンドラ（`Wire1`のターゲットモード）を呼ぶ

#### 実機確認

開発用の基板（Rev C、R25・R67を外したもの）で確認した。

| 項目 | 結果 |
|---|---|
| 起動、`Serial`（USB）、RGB LED | `hello_world`で確認 |
| `release_check/01` | ALL OK（クロックの値、`Wire1`の加速度センサーFXLS8974CFのWHO_AM_I（`0x86`）と静止時の約1g、`Wire`のターゲットモード） |
| `Wire`・`Wire1`のターゲットモード | `test_Wire_target_self`が両方ともALL OK |
| `release_check/09` | ALL OK |
| `release_check/04` | CONFLICT・MISMATCHなし |
| `release_check/06` | 2回ともALL OK（自分でかけるリセットをまたいだ保持、前回のデータが書き込みのあとも残る） |
| `release_check/07` | ALL OK（書き込み中のリセット1000回） |
| `release_check/08` | ALL OK（アナログピンは`A0`・`A4`） |
| `release_check/03`（SW2＝`P0_20`） | 立ち下がりエッジで3回とも数えLEDが切り替わる、`detachInterrupt()`後は反応しない、LOWレベル割り込み |
| `analogRead` | `A0`・`A1`・`A2`・`A4`・`A5`が12ビットでGNDのとき0〜1、3V3のとき4083〜4095。1本ずつ3V3にしても、ほかのピンは追従しない。`analogRead(A3)`は`-1` |
| `analogWrite`・`tone` | `PWM0`〜`PWM5`の1kHzとデューティ比、`analogWriteFrequency()`、`D2`の`tone()`をPDIRで確認。`test_analogWrite_pairs_and_pinMode`（組の周期、`pinMode()`のあとの`analogWrite()`、D-ピンの別名）が23項目ALL OK |
| `release_check/11`（D0-D1、D2-D3） | ALL OK。`Serial1`と`Wire1`の交互・同時の使用、初期化と`end()`の順番の入れ替えも通った |
| `release_check/12`（D11-D12） | ALL OK |
| `release_check/13`（D0-D1、D2-D3、D4-D5、D6-D7） | ALL OK（`mcxRCServo`のパルスは`PWM0`＝D6から出し、D7で499/1449/2399us） |
| `release_check/14`（D19-D8、D18-D7、`MB_SCL`-`MB_PWM`、`MB_SDA`-`MB_INT`） | ALL PASS（`Wire`・`Wire1`とも。400kHzでの上限の切り詰めも） |
| `release_check/21` | N947のオンボードのP3T1755を、MikroBus（`MB_SDA`-N947の`MB_RX`、`MB_SCL`-`MB_TX`、GND-GND）経由でセンサーに使って約285周、WARNINGなし |
| `release_check/24`（N947とD18-D18、D19-D19、GND-GND） | 両ボードともALL OK（N236はA153と同じ側） |
| LinkServer 26.9.130 | フラッシュを`MCXNxxx (1024KB)`と正しく判定し、106KBの`release_check/01`を書き込めた |
| `release_check/22`（外付けのLM75系モジュールをD18/D19に） | `stop=false`・`stop=true`とも毎回読めて、温度は20℃台 |
| `release_check/23`（Waveshare 2.8インチTFTタッチシールド） | ライブラリ1.3.1の`SDBitmapViewer`で、SDカードのBMPが正しく、問題ない速さで描かれた（LCDとSDカードが`SPI`を分け合い、CSは`D10`・`D5`） |
| `release_check/02`（目で見る確認） | 問題なし。`D2`のトグルは`digitalWrite()`で2.046MHz、SDKのAPIで68.166MHz |
| Arduino IDE（macOS） | Debugボタンでブレークポイント、ステップ実行、変数、SVDの表示 |

### FRDM-MCXC444（`variants/frdm_mcxc444/README.md`から）

0.10.0で追加したFRDM-MCXC444のボード定義。Kinetis系のCortex-M0+（48MHz、FPU無し）で、ほかの4ボード（MCX A/N）とは周辺回路が違う。


ピン配置の詳細は[`PIN_MAPPING_C444.md`](../PIN_MAPPING_C444.md)。

#### ファイルの出どころ

`include/`・`src/`・`svd/`のファイルは`SDK_2_16_000_FRDM-MCXC444.zip`からコピーしたもの。変えたのは`src/startup_mcxc444.cpp`のフラッシュ設定（FOPT）だけ（下記）。

| ファイル | zipの中の場所 |
|---|---|
| `MCXC444.h`・`MCXC444_features.h`・`fsl_device_registers.h`・`system_MCXC444.{h,c}` | `devices/MCXC444/` |
| `startup_mcxc444.cpp` | `devices/MCXC444/mcuxpresso/` |
| `board.{h,c}`・`clock_config.{h,c}`・`pin_mux.{h,c}`・`peripherals.{h,c}` | `boards/frdmmcxc444/project_template/` |
| `core_cm0plus.h`・`cmsis_*.h`・`mpu_armv7.h` | `CMSIS/Core/Include/` |
| `fsl_clock`・`fsl_port`・`fsl_i2c`・`fsl_spi`・`fsl_lpuart`・`fsl_uart`・`fsl_adc16`・`fsl_tpm`・`fsl_smc`・`fsl_pit`・`fsl_flash`・`fsl_ftfx_*` | `devices/MCXC444/drivers/` |
| `MCXC444.svd` | `devices/MCXC444/MCXC444.xml`の名前を変えたもの |

`fsl_common`・`fsl_gpio`はコアの`cores/arduino/sdk/`のものと同じで、そちらを使う。

##### フラッシュ設定（FOPT）

`startup_mcxc444.cpp`の`Flash_Config`の4語目を`0xFFFF3FFE`から`0xFFFF3BFE`に変えた（FOPTを`0x3F`から`0x3B`）。
`NMI_DIS`を0にして、NMIを常に止める。D4（`PTA4`、`SW3`）はリセット直後NMIの端子で、LOWのまま起動するとNMIで止まっていた。
r01libのFRDM-MCXC444のテンプレートのプロジェクトと同じ値。`FSEC`は`0xFE`（保護なし）のまま。

#### リンカスクリプト

A153のものを元に、SRAMを1つ（`0x1FFFE000`から32KB）にし、Kinetisのフラッシュ設定（`.FlashConfig`）を`0x400`に置いた。
フラッシュ256KBのうち最後の8KB（`0x3E000`〜）が`EEPROM`ライブラリの領域（1KBのセクタ4つずつの2面）で、スケッチは248KB。

#### 実機確認

2026-10-18に開発用のボードで確かめた（0.10.0の作業中。書き込みはLinkServer 26.6.137）。

- `test_bringup_C444`（下記）がALL OK
- `release_check`の`01`・`06`（2回。書き込みをまたいだ保持も）・`09`・`11`（D2-D3のジャンパだけ。`Serial1`の節はSKIP）・`12`（D11-D12のジャンパ）・`13`（D8-D9・D2-D3・D4-D5・D6-D7のジャンパ）・`14`（D19-D8・D18-D7のジャンパ）・`24`（FRDM-MCXN947との2枚）がALL OK。
  `01`と`14`の`Wire`のターゲットの節はSKIP（KinetisのI2Cはマスターかスレーブのどちらかで、自分のターゲットを呼べない）。`test_Servo`（D6-D7）がALL PASS。同梱の`Servo`の作例`Sweep`・`Knob`と、同梱のmcxRCServoの作例3本（`D3`）も、実物のサーボで動いた。
  `02`（人が見る）は最後まで流れ、`03`（SW2を押す）は立ち下がり・`detachInterrupt()`・LOWの割り込みとも期待どおり
- `release_check`の`21`（FRDM-MCXN947のオンボードのP3T1755を`Wire`で読む。C444のD18-N947の`MB_RX`、D19-`MB_TX`、GND-GND、D11-D12のジャンパ）を約130周回してWARNINGなし。`Wire1`のオンボードの加速度センサーのWHO_AM_IとSPIのループバックも毎周正しい
- `release_check`の`04`（mcxPinStateでピンの持ち主を表にする）で`CONFLICT`・`MISMATCH`なし
- `release_check`の`08`（配線なし。PWMのピンの組と周期、D5/D6/D9の受け渡し、プル、割り込み、`analogRead()`のあとの入力）がALL OK
- `test_analogRead_precision_C444`で、定電圧源の1V（テスターで0.97V、VDDAは3.27V）を`A2`が0.974Vと読んだ。GNDは0、3.3Vはフルスケール、内部のバンドギャップは0.994V
- `release_check`の`07`（EEPROMの書き込み中に1000回リセット）がALL OK。ウォッチドッグはCOPで、`07`は起動コードにCOPを止めないよう伝え（`mcx_sketch_sets_cop`）、自分で設定する。`mcx_sketch_sets_cop`はテストのための内部の口で、利用者向けの機能ではない（名前や動きは予告なく変わりうる）
- `release_check`の`22`（外付けのLM75系のセンサー）と`23`（`Waveshare_TFT_Touch`の`SDBitmapViewer`）は、ユーザーがIDEで流して問題なし（5つのボードとも）
- `test_avr_pgmspace`（アドレスのそろっていない`pgm_read_*`も）と`test_network_base_classes`がALL PASS
- `test_fault_report`: 8種類のうち7種類で`error: HardFault at PC ...`がクラッシュした行を指す。
  Cortex-M0+には故障の種類を示すレジスタが無いので、種類は出ない。
  スタックあふれ（4）は、1回リセットしてから`error: HardFault: stack overflow, most likely (the core locked up and reset)`を出して止まる。
  M0+にはスタックの上限のレジスタが無いので、スタックをRAMの下端に置いた（`linker/MCXC444.ld`）。あふれると下の予約領域に書いてバスエラーになり、HardFaultを積めずにLOCKUPでリセットする。
  何も上書きしないうちに止まる。起動時に`RCM_SRS1[LOCKUP]`を見て報告する（`mcu.cpp`の`start_mcu()`）

ADCの基準電圧はVALTH（VDDA）にしている。このボードではVREFHの端子がJP6で切り離されていて、VREFHを基準にすると全部の入力が最大値になる（ボードの`board.h`の`BOARD_ADC_USE_ALT_VREF`、SDKのADC16の作例と同じ）。

最初に流すのは[`examples/Arduino_compatible_API/test_bringup_C444`](../examples/Arduino_compatible_API/test_bringup_C444)。
配線なしで、`docs/porting_a_new_board.md`の立ち上げの順（赤のLED、`Serial`、クロック、`millis()`/`micros()`、全ピンのプルアップ・プルダウン、割り込み、`analogRead()`、`analogWrite()`、`tone()`、`Wire1`の加速度センサー、`SPI`、`EEPROM`、`Servo`、`Wire`のスキャン）を1本で確かめる。
TPMのレジスタと、ピンを`GPIOx_PDIR`で読んだ波形の両方を見る。D11-D12のジャンパがあれば`SPI`のループバックも見る。

