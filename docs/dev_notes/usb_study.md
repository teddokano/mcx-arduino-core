# MCUのUSB（ネイティブUSB）を使う調査（2026-12-15）

MCU-LINKのUSBシリアルではなく、**MCUそのもののUSB**をArduinoから使えるようにする調査。
実装は専用のブランチで行う（ユーザーの指示）。**ブランチは`usb-study`、`1.0.1-dev`（`ee225d7`）から切り、別のworktree（`.claude/worktrees/usb-study`）で作業する**（2026-12-19、ユーザーが決定）。
**2026-12-19、ユーザーが決定: スタックはTinyUSB**（段0でSDKと両方を試したうえで）。段1の実装を`usb-study`で始めた（§5-2）。**ネイティブUSBの名前は`SerialUSB`**（同じ日、ユーザーが決定）。

前の調査: 0.5.0のときに「A153のネイティブUSBでSDカードをPCにストレージとして見せる」案を調べた
（[DEVELOPMENT_LOG.md](../DEVELOPMENT_LOG.md)の「将来構想として調査した『A153ネイティブUSBで…』」）。
1.0へ向けた整理（`memo/notes_toward_1.0.0.md`の§4-1・§9）で「USBデバイス（キーボード・マウス・MIDI）は1.xの追加機能」と決めてある。
0.12.0の範囲でもやらなかった（`releases_and_decisions.md`）。

## 1. 調べ方

- 回路図: `ref/`の5枚を`Read`で画像として開き、コネクタとVBUS検出のまわりを拡大して読んだ（`pdftotext`はページを探すためだけに使った）
- チップ: リポジトリにあるデバイスヘッダー（`variants/*/include/*.h`）と`*_features.h`、`fsl_clock.*`
- SDK: A153は`ref/SDK_2_16_100_FRDM-MCXA153_usb.zip`（USB込み。12-15の調査と大きさの測定に使った。12-19には`ref/`に無く、代わりに`SDK_2_16_000_FRDM-MCXA153_USB.zip`がある。USBの例の顔ぶれは同じ）と`ref/SDK_2_16_000_FRDM-MCXN947_network.zip`（USB込み）。ほかのボードのSDKのzipにはUSBが入っていない（下の表）
- TinyUSB・Arduinoの公式のコアとライブラリ: GitHubの今のソース（`gh api`）
- **ChipDocsはこのセッションでつながらなかった**。さらに`ref/MCXA1x2-1x3-RM.pdf`はPDFではなくmacOSのエイリアスで読めない。RMで確かめるべき点は§6の「未確認」に残した

## 2. ボードとチップ（確かめた事実）

| ボード | MCUのUSBコネクタ | 使うコントローラ | 速度 | SDKのドライバ | クロック |
|---|---|---|---|---|---|
| FRDM-MCXA153 | **J8**（USB Type-C、「USB FULL SPEED」、回路図p4） | `USB0`（Kinetisの流れのFSコントローラ。SDKでは`khci`） | FS 12Mbps | `usb_device_khci.c` | 内蔵のFIRCの48MHz（`kCLK_48M_to_USB0`）。水晶は要らない |
| FRDM-MCXA156 | **J23**（USB Type-C、「MCU FS USB」、回路図p9） | `USB0`（A153と同じ。ベースアドレスも同じ） | FS | `khci` | A153と同じ |
| FRDM-MCXN947 | **J11**（USB Type-C、「HS-USB」、回路図p6） | `USBHS1`（ChipIdeaのHS、オンチップのHS PHY） | HS 480Mbps | `usb_device_ehci.c` | 24MHzの水晶（SOSC）からPHYのPLLで480MHz |
| FRDM-MCXN236 | **J11**（USB Type-C、「USB1_OTG High Speed」、回路図p6） | `USBHS1`（N947と同じ形。`USBFS0`はヘッダーに無い） | HS | `ehci` | N947と同じ（24MHzの水晶） |
| FRDM-MCXC444 | **J12**（USB Type-C、「MCU USB」、回路図p5） | `USB0`（KL27の流れのFS。`khci`） | FS | `khci` | IRC48M。RMの13.4.3.1に「crystal-less USB」、`USB_CLK_RECOVER_*`がある |

- 5枚ともMCUのUSBは**MCU-LINKのUSBとは別のコネクタ**。どのボードも2本のケーブルをつなげば、MCU-LINK（書き込み・`Serial`）とMCUのUSBを同時に使える
- **N947の`USB0`（FS）はコネクタに出ていない**: `USB0_DM`/`USB0_DP`はテストポイントTP2/TP3だけ（回路図p5）。N947はHSの`USBHS1`を使うことになる
- A153・A156・C444はCCが5.1kΩのプルダウンだけ＝デバイス（UFP）専用。N947・N236はCCのコントローラ（PTN5150A）とVBUSのスイッチ（NX5P3090UK）があり、ホスト（OTG）にもなれる配線
- USB DP/DMは5ボードとも専用の端子で、Arduinoのピンとはぶつからない

### 2-1. ピンがぶつかるところ（重要）

- **A153・A156: VBUS検出の`P2_12`は`D13`（`SPI`のSCK）と同じ端子**。回路図ではJ8/J23のVBUS（`P5V_USB_FS`）から10kΩ（A153はR9、A156はR8）と20kΩ（R10）の分圧で`P2_12/USB0_VBUS_DET`に常につながっている（DNPではない）。
  - USBの実装はVBUS検出（`P2_12`）を**使わない**ようにする（SDKのCDCの例の`pin_mux.c`も`P2_12`を設定していない）。そうすれば`SPI`とはぶつからない
  - ただし、**MCUのUSBにケーブルを挿すと、`D13`に10kΩで約3.3Vが掛かる**（今のリリースでも同じで、USBを実装するかどうかに関係ない）。`SPI`のSCKを駆動している間は問題にならないが、`D13`を入力で読むスケッチは挿したときにHIGHを読む。PIN_MAPPINGに書いた（§7の判断4）
- **N236: OTGの`P4_16`（`USB1_OTG_PWR`）は`A2`、`P4_17`（`USB1_OTG_OC`）は`A3`/`LEDB`**だが、VBUSスイッチとの間のR92・R88は**DNP**（回路図p6）。スイッチのENはUSB1_IDからQ1で作る。出荷状態ではぶつからない。N947も同じ形でR34・R28がDNP
- C444: VBUS検出の端子は無い（`PTA5/USB_CLKIN`はD5だが使わない）

### 2-2. クロックと電源で気をつけること

- **A153・A156**: SDKのCDCの例は、このコアと同じ`BOARD_BootClockFRO96M()`のまま`CLOCK_EnableUsbfsClock()`（`kCLOCK_GateUSB0`を入れ、`FIRC_SCLK_PERIPH_EN`で48MHzを出し、`kCLK_48M_to_USB0`）だけで動かしている。**コアのクロックの構成を変えずに済む見込み**。
  ただし例はUSBのSOFでFIRCを合わせる設定（`USB0->CLK_RECOVER_CTRL`、`SCG`の`kSCG_FircTrimSrcUsb0`）をしていない。TinyUSBのMCXの`board_init()`も`CLOCK_EnableUsbfsClock()`だけで、`dcd_ci_fs.c`は、先に入れてあるクロックリカバリの設定をUSBのリセットの前後で保存して戻すだけ。実測ではFSの±0.25%を満たさず、補正が要る（§5-1）
- **C444**: コアは今もIRC48M（HIRC）で48MHzで動いている。ROMのUSBブートはHIRCとクロックリカバリ（`CLOCK_RECOVER_EN`・`IRC_EN`）で水晶なしで動く（RMの13.4.3.1）。同じ設定でよいはず
- **N947・N236**: SDKのN947のCDCの例（`USB_DeviceClockInit()`）は、SOSC（24MHzの水晶）を入れ、`CLOCK_EnableUsbhsPhyPllClock(kCLOCK_Usbphy480M, 24000000U)`でPHYのPLLを立て、さらに**`SPC0->ACTIVE_CFG`でDCDCとコアのLDOの電圧を上げている**。コアの`mcu.cpp`は`BOARD_BootClockPLL150M()`で、電圧の設定がこれと合うかは試すときに確かめる（§6）。ボードには24MHzの水晶がある（`clock_config.c`の`SCG.SOSC.outFreq = 24 MHz`）

## 3. USBのスタックの候補

| | MCUXpresso SDKのUSBスタック | TinyUSB | Arduinoの公式のコアのスタック（SAMDのUSBCore・PluggableUSB）を移植 |
|---|---|---|---|
| ライセンス | BSD-3-Clause（`usb_device_khci.c`などのSPDX）。今のコアのSDKのファイルと同じ | MIT | LGPL-2.1（ArduinoCore-API・SAMDのコア） |
| 5ボードの対応 | `khci`（A153・A156・C444）と`ehci`（N947・N236）がある。A153はCDC・HID・複合（マウス＋キーボード）・オーディオなど22の例、N947も46の例（どちらも`_lite`版を含む。N947はホストの例も含む） | 上流の`hw/bsp/mcx/`に`frdm_mcxa153`・`frdm_mcxa156`・`frdm_mcxn947`がある（`ci_fs`＝FS、`ci_hs`＝HS）。N236とC444のBSPは無いが、IPは同じ`ci_hs`・`ci_fs` | コントローラのドライバを自分で書く。いちばん重い |
| 大きさ（A153、リンク前の見積もり。リンク後の実測は§5-1） | CDCで**text約10.2KB、data 0.3KB、bss約1.0KB**（512バイトのBDTを含む）。HIDのマウス＋キーボードの複合で約9.7KB・0.5KB・1.0KB。`-Os`で`.o`を足しただけで、`--gc-sections`の前の上限。ほかにArduino側の受け口・リングバッファが要る | §5-1 | — |
| Arduinoのビルドへの載せやすさ | `cores/`の下に置けば今の「全部コンパイル」の形にそのまま載る。BDTの512バイトの境界合わせは`USB_RAM_ADDRESS_ALIGNMENT`で、リンカスクリプトに`m_usb_bdt`・`m_usb_global`を足すか`.bss`へ寄せる | ファイル数は少なく載せやすい。`tusb_config.h`をコアが持つ | — |
| Arduinoの`Keyboard`・`Mouse`との関係 | どちらでも、`HID.h`（`HID().AppendDescriptor()`・`SendReport()`）の形の受け口をコアが書く必要がある | UNO R4（renesas）はTinyUSBの上に`HID`ライブラリを置いている | `PluggableUSB`ごとそのまま |

- **Adafruit_TinyUSB_Arduino**（MIT、3.8.3）は対応するコアを`src/arduino/ports/`に持つ（ch32・esp32・nrf・rp2040・samd・stm32）。MCXのポートは無い。使うならこのコアのポートをそこへ出すか、コアにTinyUSBを入れることになる
- 今のA153の`hello_world`は約39KB（フラッシュ112KB、`.github/sizes/frdm_mcxa153.tsv`）。CDCで10KB余り足しても入る。0.5.0の見積もり（SDBitmapViewerで70KB/128KB）とも合う
- 0.13.0の方針（I3Cを使うスケッチにだけリンクする）と同じく、**USBを使わないスケッチの大きさは変えない**作りにする（`SerialUSB`などを参照したときだけリンクされる形）

## 4. Arduinoの利用者が期待するもの

### 4-1. `Serial`とネイティブUSBの関係（公式のコアの例）

- **Arduino Zero（SAMD）**: `Serial`はEDBG（デバッガのUSBシリアル、このボードのMCU-LINKと同じ立場）、ネイティブUSBは**`SerialUSB`**。`SERIAL_PORT_MONITOR`は`Serial`、`SERIAL_PORT_USBVIRTUAL`は`SerialUSB`（`variants/arduino_zero/variant.h`）。ボードのメニューは「Programming Port」と「Native USB Port」の2つ
- **UNO R4 Minima（renesas）**: ネイティブUSBしか無いので`#define Serial SerialUSB`
- **UNO R4 WiFi**: `-DNO_USB`で、`Serial`はESP32-S3を通るUART（このボードと同じ立場）
- このコアは**Zeroと同じ形**になる: `Serial`はMCU-LINKのまま、ネイティブUSBは`SerialUSB`。
  1.xの約束（API_COMPATIBILITYの「Instance names by board」の`Serial`はUSBのシリアルポート＝MCU-LINK）から、**`Serial`をネイティブUSBへ付け替えることはできない**。`SerialUSB`と`SERIAL_PORT_USBVIRTUAL`を足すのは「足すだけ」なので壊さない（API_COMPATIBILITYの`SERIAL_PORT_USBVIRTUAL`の行の「deliberately not defined」は書き換える）

### 4-2. `Keyboard`・`Mouse`・`MIDIUSB`

| ライブラリ | 版 | `architectures` | コアに求めるもの |
|---|---|---|---|
| `Keyboard` | 1.0.7 | `avr, samd, sam, renesas_uno` | コアの`HID.h`（`_USING_HID`、`HID().AppendDescriptor()`・`SendReport()`） |
| `Mouse` | 1.0.1 | `avr,sam,samd` | 同じ |
| `MIDIUSB` | 1.0.5 | `avr,sam,samd` | コアの`PluggableUSB.h`と`USB_Send()`・`USB_Recv()`など（AVR・SAMDのUSBCoreのAPI） |

- `architectures`に`mcx`が無いので、IDEは「互換でないかもしれない」と警告を出すが、APIがあればビルドはできる（UNO R4も`Mouse`・`MIDIUSB`では同じ状態）
- `Keyboard`・`Mouse`は`HID.h`の受け口だけでよい（UNO R4の`libraries/HID`と同じやり方）。キーボードの配列（`KeyboardLayout_*`）はライブラリ側にある
- `MIDIUSB`は`PluggableUSB`のAPIを真似る必要があり、`Keyboard`・`Mouse`より重い。代わりに同じAPIのライブラリを同梱する手もある（`mcxTicker`と同じやり方）

### 4-3. IDEとの関係

- ネイティブUSBのポートは、MCU-LINKとは別のシリアルポートとしてIDEに出る。**書き込みは今までどおりMCU-LINKから**（1200bpsのタッチやブートローダーは要らない）
- 利用者がネイティブUSBのポートを選んで書き込んだ場合: `upload.sh`・`upload_probe-rs.sh`は、ポートのシリアル番号がプローブの一覧に無ければ`--probe`なしで書き込む。**1枚ならそのまま書き込め、2枚以上つないでいるとどのボードか決められずに止まる**（2026-12-20にmacOSで、A153の2枚とA156をつないで確かめた。3つの`SerialUSB`のポートのどれを選んでも、probe-rs・LinkServerの両方で止まり、どのボードも書き換わらなかった。1枚のときは、確かめていない）。Windowsの`.bat`は、スクリプトとポート検出ライブラリ（`go.bug.st/serial`）のソースを読んで、同じ動きになると判断した: `SerialUSB`のようにシリアル番号の無い機器は、番号が空で渡る（Windowsの付ける`&`入りのIDは番号として扱われない）。止まったときの案内は、「`SerialUSB`ではなくMCU-Linkのポートを選ぶ」と分かる文に直した（4つのスクリプト）。`mcx-discovery`が`board`を返すのはMCU-LINKのポートだけなので、ネイティブUSBのポートではボードが自動で選ばれない
- **USBのVID/PIDが要る**。SDKの例はNXPのVID `0x1FC9`に例ごとのPID（CDC=`0x0094`など）。製品として配るPIDをどうするかはユーザーが決めること（§7の判断5）

## 5. 段階に分けた計画

USBはコアの構造（`platform.txt`・`mcu.cpp`のクロック・リンカスクリプト・割り込み）に触るので、0.5.0のときの判断と同じく**ほかの作業と混ぜない**。
専用のブランチで、不確実なところから順に潰す。どの段でも、USBを使わないスケッチのバイナリが変わらないことを`.github/sizes/`で確かめる。

| 段 | 中身 | 終わりの条件 |
|---|---|---|
| **0. スパイク**（A153だけ。両方を試すと決定） | SDKのCDC（`khci`）を`cores/`の下へ置き、`SerialUSB`の最小の形（`begin()`・`write()`・`available()`・`read()`・`operator bool`）でPCに仮想シリアルとして見えるところまで。TinyUSBでも同じところまで作って、大きさ・手間・取り込み方を比べる | macOSでつながる。FIRCの精度（クロックリカバリの要否）が分かる。2つのスタックのフラッシュ・RAMの実測。**スタックを決める**（§7の判断1） |
| **1. `SerialUSB`**（FSの3枚: A153・A156・C444） | Arduinoの`Stream`として仕上げる（DTRを見た`while (!SerialUSB)`、つながっていないときに`write()`で止まらない、リングバッファ、割り込みの優先度）。`SERIAL_PORT_USBVIRTUAL` | 3OSで認識（WindowsはCDCの標準ドライバ）。`release_check`に項目を足す |
| **2. HSの2枚**（N947・N236） | `ehci`（またはTinyUSBの`ci_hs`）、24MHzの水晶とPHYのPLL、電圧の設定 | 2枚で段1と同じ確かめ |
| **3. `Keyboard`・`Mouse`** | コアの`HID.h`（UNO R4の形）。CDCとHIDの複合デバイス | 公式の`Keyboard`・`Mouse`の例が5枚で動く |
| **4. MIDI** | `MIDIUSB`のAPI（`PluggableUSB`を真似るか、同じAPIのライブラリを同梱するか） | `MIDIUSB`の例がDAWで動く |
| 後で（範囲外） | MSC（SDカードのブリッジ、0.5.0の案）、ホスト（N947・N236のOTG） | — |

段0〜1で1つの版（1.1.0など、足すだけなのでマイナー）、段3〜4で次の版、という分け方が目安。

### 5-1. 段0の結果（2026-12-19、A153、macOS）

コアには手を入れず、`spike/usb/`（`usb-study`ブランチ）に、同じAPIの2つのライブラリと共通のスケッチ（`usb_echo`）、PC側の確認（`host_test.py`）を作った。
SDK版・TinyUSB版とも、J8からmacOSに仮想シリアルとして見え、確認は全項目PASS（1〜65,536バイトのエコー、ボードからPCへ64KB、ポートの開け直し5回、バスから3秒離れて戻る）。実機は1枚、Windows・Linuxは未確認。

大きさは、同じスケッチをUSB無しでビルドしたものとの差（リンク後。バッファは受信・送信とも256バイト、クロックリカバリとグルーを含む）。

| | SDK（`khci`） | TinyUSB 0.21.0（`ci_fs`） |
|---|---|---|
| フラッシュ（`-O2`、既定） | +11,044バイト | +9,456バイト |
| フラッシュ（`-Os`） | +9,400バイト | +8,540バイト |
| RAM（`-O2`） | +1,972バイト | +2,472バイト |
| ボードからPC（256バイトずつ） | 754〜807 KB/s | 682〜754 KB/s |
| エコー（まとめて書く） | 456〜492 KB/s | 220〜226 KB/s |
| エコー（1バイトずつ） | 270〜303 KB/s | 74 KB/s |
| `write()`1バイト | 2.4µs | 8.9µs（書くたびに送信を促すと23.6µs） |
| 自分で書いたコード | グルー227行とOSAの代わり24行。ディスクリプタ（約490行）も例を元に自分で持つ | グルー102行と設定12行。上流のソースは無変更 |
| 次の段のクラス | HID・MSCはある。**MIDIは無い** | HID・MIDI・MSCがある |

**クロック（いちばん大事な発見。スタックによらない）**
- そのままだとFIRCが**約8,000ppm（0.8%）速く、USB FSの規格（±2,500ppm）から外れる**。このMacでは通信できたが、ほかのPCやハブで動く保証が無い。SDKの例もTinyUSBのBSPも、この補正をしていない
- PCの1msのフレームにFIRCを合わせると**±130ppm以内**になる。**USB側の`CLK_RECOVER_CTRL`とSCG側の自動トリム（`FIRCCSR`の`FIRCTREN`・`FIRCTRUP`、`FIRCTCFG`のTRIMSRC=USB0）の両方**が要る。USB側だけでは何も変わらず、SCG側だけだとトリムが中央の値で止まって約1.7%遅くなる。入れる順番は問わない
- 合うまで約4ms。3秒バスから離れても値を保った（離れたのはプルアップを切って作った。ケーブルを抜く確認はしていない）。PCがデバイスを構成したあとに入れる
- コアのクロックも同じFIRCなので、`millis()`・`micros()`・ボーレートも一緒に正確になる（つながる前と後で約0.8%変わる）
- `CLOCK_FROHFTrimConfig()`は`FIRCCSR`を丸ごと書き換えるので使わない（読んで分かったこと。動かしてはいない）

**SDKの注意点**
- OSA（`fsl_os_abstraction_bm.c`）が`SysTick_Handler()`を定義していて、コアの`millis()`とぶつかる。USBのスタックが使うのはミューテックスの作成と破棄だけなので、小さな代わりを置いた

**TinyUSBの注意点**（どちらもグルーで避けられた）
- クロックリカバリのあふれ割り込み（`CLK_RECOVER_INT_STATUS`）を`dcd_ci_fs.c`が消さない。USB側だけを入れたとき、このビットが立ったままスケッチが止まった（割り込みが鳴り続けたと推測。割り込み元は直接は確かめていない）。`CLK_RECOVER_INT_EN`を0にする
- `dcd_sof_enable()`が未実装（0.21.0と、12-19の上流の最新）。書いた端数を1msごとに送り出すには`USB0->INTEN`のSOFを自分で入れる
- 1バイトずつの読み書きが遅い。製品にするなら、グルーにまとめるバッファを足すことを考える

**まとめ**: どちらでも作れる。速さとRAMはSDK、自分で持つコードの少なさ、HID・MIDIへの広げやすさ、フラッシュはTinyUSB。
Claudeの提案は**TinyUSB**（段3・4の`Keyboard`・`Mouse`・MIDIが目的なら、クラスがそろっていて複合デバイスも組みやすい。UNO R4も同じ）。決めるのはユーザー。

### 5-2. 段1の途中経過（2026-12-19、`usb-study`のworktree）

コアに`SerialUSB`を入れた（A153・A156・C444）。このときはN947・N236には無かった（あとで足した。§5-3）。

**作り**
- TinyUSB 0.21.0の`src/`を無変更で`cores/arduino/usb/tinyusb/`へ（使わない部分は除いた）。設定は`cores/arduino/usb/tusb_config.h`、`SerialUSB`は`arduino_api/arduino_usb_serial.*`。`platform.txt`のインクルードに2つ足した
- 送受信とも256バイトのリングバッファを`SerialUSB`が持ち、TinyUSBのFIFOは1パケット分にした。TinyUSBの仕事は全部USBの割り込みの中でするので、`loop()`に戻らないスケッチでも通信は続く
- `write()`は、PCがポートを開いていなければ何も送らず0を返す。開いているのに読まなければ、100ms進まないところで打ち切る
- **使わないスケッチにはリンクされない**: ベクタから直接呼ぶと、`--whole-archive`のため全スケッチにTinyUSBが入った（C444では512バイト境界の隙間もあってリンクに失敗した）。起動コードの`USB0_DriverIRQHandler()`（弱い定義）を、`begin()`が登録した関数を呼ぶものに替えた。スケッチが自分で`USB0_IRQHandler()`を持つことは今までどおりできる。`SerialUSB`は`constinit`
- C444のリンカスクリプト: TinyUSBの`_dcd`（512バイト境界）を、RAMの上端の`.usb_ram`に置く。`recipe.size.regex.data`にも足した

**大きさ**（受けた文字を返すだけのスケッチ）

| | 使わない（1.0.0から） | `Serial`の代わりに`SerialUSB`を使う |
|---|---|---|
| A153 | フラッシュ+16、RAM+4バイト | フラッシュ+9,336、RAM+2,608バイト |
| C444 | フラッシュ+24、RAM+8バイト | フラッシュ+9,260、RAM+2,840バイト |

**実機（macOS、A153・A156・C444を1枚ずつ）**: 3枚とも、`host_test.py`（エコー、64KB、クロック、開け直し5回）、`stall_test.py`（閉じたポート、読まないPC、2秒遅れて読む20,000バイト、`flush()`→`end()`→`begin()`）、`block_test.py`（32KBのエコー。A153は160回、A156・C444は80回）が全部通った。バスから離れて戻る確認は、ボード側で接続を切って作った。

| | A153 | A156 | C444 |
|---|---|---|---|
| ボードからPC | 726 KB/s | 720 KB/s | 401 KB/s |
| エコー（まとめて書く） | 310〜312 KB/s | 303 KB/s | 144 KB/s |
| エコー（1バイトずつ） | 113〜115 KB/s | 114〜115 KB/s | 43〜44 KB/s |
| `write()`1バイト | 8.9µs | 8.3µs | 9.1µs |
| 補正後のクロックの誤差 | ±111ppm以内 | ±39ppm以内 | ±68ppm以内 |

速度は、ほかのビルドを動かさずに測った値。A153の`write()`1バイトは、同じ日の前の測定では3.3〜4.8µsで、ばらつきの理由は調べていない。段0の1バイトずつのエコーは74 KB/s（A153）。A156・C444で、補正しないときのクロックのずれは測っていない。

**回帰ビルド**: `full`（5ボード、578件）が全部成功。大きさが64バイトを超えて動いたスケッチは無い。`third_party`は流していない。

**途中で見つけて直したバグ**: リングバッファの`get()`で、コンパイラが「読む」を「`tail`を進める」の後ろへ動かし、その隙間に割り込みが次のデータを書いて、まれに1バイト化けた（32KBのエコー40回中16回）。`buf`も`volatile`にして直した。`host_test.py`は見逃していた（たまたま別の確認で出た）ので`block_test.py`を足した。

**ケーブルの抜き差し**（2026-12-19、macOS）: A153の2枚目（MCU-Linkのシリアル`PZU5XXMWG442Y`）で、下の修正のあと5回とも、再認識・抜けている間の`SerialUSB`が`false`・エコー・時計がすべてOK。
- **直したこと**: 抜けている間も`SerialUSB`が`true`のままになることがあった。TinyUSBの`process_bus_sleep()`は、3ms静かになると受信回路を止めて（`USBCTRL.SUSP`）再開の割り込みを待つ。割り込みの記録では、3回のうち1回、SLEEPの割り込み1回の処理が終わった時点で休止が取り消されていた（止めた直後に`USBTRC0.USB_RESUME_INT`が立ったと見ている。そのビットそのものは記録していない）。`arduino_usb_serial.cpp`の`interrupt()`がSLEEPを先に受けてTinyUSBには休止だけを伝え、受信回路は止めず、次のSOFで再開とみなすようにした。TinyUSB本体は変えていない。
- **1枚目（`HHAZ3XLWRJBCL3`）が認識されなくなった件は、D-の接触不良と見ている**。抜き差しのあと、Macの`setAddress`が失敗し続けた（`persistent enumeration failures`）。修正前・修正後のコアのどちらを書いても、続けて9回とも認識されなかった。FIRCの補正値を振って時計を+96ppmに合わせても同じだった（補正前は約+7,900ppm）。`USB0->CTL`を約630万回ずつ読んだ9回とも、K（D-だけがHigh）が一度も無く、SOFも届いていなかった。J8のコネクタを裏返すと認識され、元の向きに戻しても認識された。認識されている間はKが毎回見えた。ケーブルとJ8のどちらの接点かは分けていない。
- **同じ症状のときの見分け方**: `USB0->CTL`の`SE0`（bit 6）とJ（bit 7）を読み、どちらでもない状態（K）と`FRMNUML`の変化が無ければ、コードより先に挿し直し・裏返し・別のケーブルを試す。
- A4/A5とD18/D19のショート（1枚目）は、USBの線とは別のピンで、上の件とは関係が無さそう。

**A156・C444の`release_check/27`**（2026-12-19、macOS）: 抜き差しの前まで、どちらも全部OK（下の修正のあと）。時計の誤差はA156が+83〜+91ppm、C444が-88〜-40ppm。

**`end()`の直前に送ったデータが届かないことがあった**（2026-12-19、A156の確認27で見つけて直した）: 修正前は40回のうちA156で8回、C444で2回失われた。原因は2つ。
- `flush()`が、最後のパケットをPCが受け取る前に戻っていた。TinyUSBのFIFOは、パケットを送信待ちに置いた時点で空になるため。戻った時点でパケットが残っていたのは、前の条件でA156が40回中40回、C444が40回中19回。`usbd_edpt_busy()`も待つようにして、どちらも0回になった。
- PCが受け取ったあとでも、すぐポートが消えるとmacOSがデータを捨てる（`flush()`だけ直した状態で、A156は40回中5回）。`end()`までを1ms・5ms・20msあけると、2枚の計240回で0回だった。`end()`が5ms待ってから切るようにした。
- 2つとも直したあとは、A156・C444とも100回中100回届いた。A153（1枚目、`HHAZ3XLWRJBCL`、2026-12-20）も100回中100回で、確認27の抜き差しの前までも全部OK（時計は+77ppm）。前の条件で`flush()`が戻った時点でパケットが残っていたのは、A153でも40回中40回。
- 回帰ビルド（`full`、5ボード、583件）は全部成功。64バイトを超えて動いたのは確認27だけ（フラッシュ+80バイト、3ボード。瞬断の対応のあとは+96バイト）。

**A156・C444の抜き差し**（2026-12-20、macOS）: どちらも5回とも、再認識・抜けている間の`SerialUSB`が`false`・エコー・時計（A156は+28〜+137ppm、C444は-143〜-46ppm）がすべてOK。
- A156は、その前に1回、確認が途中で止まった。システムのログでは、ポートが消えて0.02秒で戻り、2.4秒後にまた消えて、約6秒後に戻っていた。抜く途中の瞬断を`pc_check.py`が「挿し直し」と数えたと見ている（ボード側で切れた可能性は、この1回だけでは否定できない）。やり直しの5回では起きなかった。
- **`pc_check.py`を瞬断で失敗しないようにした**: 挿し直したあとの確認中にポートが消えたら、戻るのを待って確認を最初からやり直す。4回で打ち切って失敗にする（ボード側が切れ続ける不具合を隠さないため）。やり直しは表示する。スケッチは、戻ったあとにもう一度抜けたときも青を点灯する。`tud_disconnect()`で瞬断を作るスケッチで、A153・A156・C444とも、1回・2回の瞬断は通り、切れ続けるものは失敗になることを確かめた（ケーブルの実際の瞬断では試していない）。

**Windowsでの`release_check/27`**（2026-12-20、Python 3.12、pyserial 3.5、ユーザーが実施）: A153・A156・C444とも、抜き差し1回を含めて「ALL OK」。3枚同時につないで、別々のCOMポートになった。VID/PIDは仮の`0x1FC9`/`0x0094`のまま。

| | A153 | A156 | C444 |
|---|---|---|---|
| ボードからPC | 547 KB/s | 550 KB/s | 361 KB/s |
| エコー（まとめて書く） | 331 KB/s | 339 KB/s | 151 KB/s |
| エコー（1バイトずつ） | 139 KB/s | 146 KB/s | 52 KB/s |
| 時計の誤差（抜き差しの前 / 後） | -118 / -46ppm | -55 / -69ppm | -59 / -70ppm |

- 読まないPCへの`write()`は、16,832バイトで打ち切った（macOSは1,048,960バイトまで受け取る）。
- 最初は`pc_check.py`が0で割って止まった。Windowsの`time.monotonic()`は約16ms刻みで、1バイトのエコーの経過時間が0になるため。`time.perf_counter()`に替えた。
- 書き込み中にポートが消えると、Windowsのpyserialは`SerialTimeoutException`を出すことがある（ソースで確認）。ポートが無ければ瞬断として扱うようにした（Windowsの実機では、この場合を試していない）。
- Windowsからの書き込み（`.bat`）で、`SerialUSB`のポートを選んだときの動きは、実機では確かめていない（§4-3）。

**Linuxでの`release_check/27`**（2026-12-20、Python 3.10、pyserial 3.5、ユーザーが実施）: A153・A156・C444とも、抜き差し1回を含めて「ALL OK」。これで3OSがそろった。

| | A153 | A156 | C444 |
|---|---|---|---|
| ボードからPC | 501 KB/s | 505 KB/s | 361 KB/s |
| エコー（まとめて書く） | 318 KB/s | 331 KB/s | 150 KB/s |
| エコー（1バイトずつ） | 137 KB/s | 144 KB/s | 51 KB/s |
| 時計の誤差（抜き差しの前 / 後） | -47 / -64ppm | +64 / +135ppm | -120 / -72ppm |

- 読まないPCへの`write()`は、6,528バイトで打ち切った。
- 最初は`/dev/ttyACM0`が「Permission denied」で開けなかった。probe-rsのudevのルール（READMEで案内しているもの）は、製品名に`CMSIS-DAP`を含むものだけを開けるので、MCU-Linkのポートには効き、`SerialUSB`には効かない。TUTORIAL 2.17（日英）に`dialout`グループの案内を足した。

**まだ**: VID/PID（いまはSDKの例の`0x1FC9`/`0x0094`）。USBのシリアル番号はあとで付けた（§5-3）。利用者向けの文書は書いた（README・TUTORIAL 2.17・API_COMPATIBILITY・PIN_MAPPING・`docs/llms.txt`・CHANGELOG）。API_COMPATIBILITYの`SerialUSB`の行は「New in v1.1.0」にした（2026-12-20、「Tested with」は3OSに直した）。
`tinyusb/`がインクルードパスに入るので、TinyUSBを自分で持つライブラリとは名前がぶつかる。

**`release_check/27_usb_serial_pc`**（2026-12-19）: 試しの確認を、ボードのスケッチとPC側の`pc_check.py`（pyserial、3OS対応のつもり）にまとめた。抜き差しの案内はRGBのLEDに出す（青の点滅=抜く、青の点灯=挿す、緑=全部OK、赤=失敗あり）。抜けている間の`SerialUSB`も見る。A153とmacOSで「ALL OK」（抜き差しの前まで約31秒）。リングバッファのバグを戻したコアでは、3回とも失敗と判定した（32KBのまとめ書きのエコー100回中7〜9回が不一致）。N947・N236ではSKIPを表示する。

### 5-3. FRDM-MCXN947・FRDM-MCXN236（HS）の試し（2026-12-20）

コアの`SerialUSB`にN947を足し（TinyUSBの`ci_hs`）、1回目の書き込みで480Mbpsの`FRDM-MCXN947 SerialUSB`としてMacにつながった。

- **電圧**: `BOARD_BootClockPLL150M()`がDCDCとコアのLDOをすでに1.2V（OD）にしていて、SDKとTinyUSBの例が設定する値と同じ。`SPC0`には触らずに動いた（§6の心配は無かった）
- **クロック**: `CLOCK_SetupExtClocking( 24000000 )`（SOSC）→`CLOCK_EnableUsbhsPhyPllClock()`。PHYのPLLが水晶で動くので、A153のようなFIRCの補正は要らない。コアのクロックはFIRCのままで、PCのフレームに対して約-900ppm
- **TinyUSBのファイルを1行変えた**: `OPT_MCU_MCXN9`は`ci_fs`と`ci_hs`の両方を有効にするので、Arduinoのように全部の`.c`をコンパイルすると`dcd_*`が二重になる。`dcd_ci_fs.c`の条件に`&& !TUD_OPT_HIGH_SPEED`を足した
- **SOFの割り込み**: HSのフレームは125μsごと。送るものがあるときだけ入れる（`write()`で入れ、空になったら`tud_sof_cb()`で切る）
- **ケーブルを抜いたことの検出**: TinyUSB 0.21.0の`dcd_ci_hs.c`は、アドレスが付いたかを下4ビットだけで見る（`& 0x0f`）。アドレスが16・32などのときは`SUSPEND`が来ず、抜いても`SerialUSB`が真のままになるはず。`interrupt()`で補った（コードを読んだ判断。アドレス16では試していない。試したときは8）
- **確認27（macOS、ケーブルの抜き差し1回も含む）**: ALL OK。64KBのエコーは1バイトずつで約190〜210KB/s、まとめて約920KB/s、ボードからPCへは約2.1MB/s（A153は§5-2）。`end()`の直前のデータは100回中100回届いた
- **`FRINDEX`（フレーム番号）は別のクロックで動く**: 変わり目に読むと途中の値が見え、確認27のクロックの比較が25回中17回、256フレームの倍数だけずれた。2回続けて同じ値になるまで読む形にして、100回とも約-750〜-970ppmになった
- **N236**（同じ日）: `USBHS_Type`・`USBPHY_Type`の定義がN947と同じで、コアの電圧の設定も1.2V。ボードの例は手元に無いが、N947と同じコードのまま、1回目の書き込みで480Mbpsの`FRDM-MCXN236 SerialUSB`としてMacにつながった。確認27はケーブルの抜き差しも含めてALL OK（エコー174KB/s・920KB/s、ボードからPCへ2.1MB/s）。コアのクロックは約+5200〜+5500ppm（FIRCのまま）
- **`end()`の待ちを5msから50msにした**（5ボード共通）: N236で、Macが全サンプルのビルドで忙しいときに、`end()`直前のデータが100回中6回、PCのプログラムに届かなかった。ボードは送り終えていて（エンドポイントは空）、プログラムが読む前にポートが消え、macOSが捨てていた。忙しいMacでは読むまでに最大37msかかった。同じ負荷で交互に比べて、5msは150回中2回、50msは150回中0回の失敗。ビルドを止めた状態では、5msでも失敗は無かった
- **確かめ直し**: 50msにしたコアで、確認27の自動部分はN947・N236ともALL OK（ケーブルの抜き差しは変える前のコアで実施）。A153・A156・C444は、このあとのコアではビルドだけ
- **サイズの基準**: 動いたのはN947・N236の確認27だけ（TinyUSBが入って+約13KB）なので、その2行を更新した
- **WindowsとLinuxの確認27**（2026-12-20、`end()`の待ちが50msのコア、pyserial 3.5、ユーザーが実施）: N947・N236とも、抜き差し1回を含めて「ALL OK」。これで5ボードとも3OSがそろった

| | N947 Windows | N947 Linux | N236 Windows | N236 Linux |
|---|---|---|---|---|
| ボードからPC | 2118 KB/s | 2118 KB/s | 2143 KB/s | 2139 KB/s |
| エコー（まとめて書く） | 909 KB/s | 920 KB/s | 921 KB/s | 927 KB/s |
| エコー（1バイトずつ） | 283 KB/s | 238 KB/s | 290 KB/s | 227 KB/s |
| 時計の差（抜き差しの前 / 後） | -1304 / -1217ppm | -1151 / -1175ppm | +6029 / +6077ppm | +6091 / +6155ppm |
| 読まないPCへの`write()`の打ち切り | 13,568バイト | 9,216バイト | 13,568バイト | 9,216バイト |

- **USBのシリアル番号が無いことの影響**: WindowsではN947とN236が同じ`COM34`になった（1枚ずつ確認）。番号が無いと、COM番号は挿したUSBポートで決まる。ユーザーが付けると決めた（下の項目）
- **FSでの確認**（2026-12-20、macOS）: 最近のPC（xHCI）の設定ではFSに落とせないので、`PORTSC1`のPFSC（FSに固定するビット）を立てた試験用のビルドで確かめた（コアには入れていない）。N947・N236とも12Mbpsでつながり、確認27の自動部分はALL OK、`end()`→`begin()`は10回中10回（ボードからPCへ約890KB/s、エコー約310KB/s・約510KB/s）。HSの交渉からFSに落ちる部分は確かめていない
- **通知の間隔を1msから16msにした**（5ボード共通）: 5枚を同時に12MbpsでMacにつなぐと、`end()`→`begin()`のあと、N236・A156・C444のポートが戻らなかった。ボードはつながり直していて、macOSが通知用のエンドポイント（0x81）を断っていた（カーネルのログで`addEndpoint: completed with result code 8`。xHCIの帯域不足。3枚とも一致）。TinyUSBの`TUD_CDC_DESCRIPTOR()`は`bInterval`が1（FSで1ms、HSで125μs）で、`SerialUSB`は通知を送らない。16ms（FSは16、HSは8）にした
- **それでも残る制限**: 16msにしてN236は10回中10回戻ったが、5枚とも12Mbpsのときと、N947・N236をHSに戻したときに、同じハブにつながるA156かC444が断られることがあった。片方の`SerialUSB`を止めると、もう片方は確認27の自動部分も10回の`end()`→`begin()`も通る。5枚分のMCU-Linkも1024バイトのHIDを250μsごとに予約していて、ハブはどれもTTが1つ。Mac側の帯域の割り当ての限界とみている（推定）。利用者が5枚を1台のMacにつなぐことは少ないので、文書には書いていない
- **MacのUSBコントローラーの再起動**: 上の最初の試験（1msのとき）で、N947の`end()`の直後に1回、Macのコントローラーが応答しなくなって再起動し、同じコントローラーの外付けSSDが書き込みの途中で切れた。原因は不明で、そのあと（16ms）の試験では起きていない。**多数のボードで抜き差しや`end()`を繰り返す試験の前に、外付けのディスクを外す**
- **50msと16msのコアでの確かめ直し**（macOS、ケーブルの抜き差しを除く）: 5ボードとも確認27はALL OK、`end()`→`begin()`は10回中10回。A153はN947・N236が12Mbpsのときに実施
- **USBのシリアル番号を付けた**（2026-12-20、ユーザーが決定）: チップの固有の番号を、`MCXEthernet`と同じFNV-1aで64ビットにして16進16文字にする。A153・A156は`0x01100800`の16バイト（`ROMAPI_GetUUID()`）、N947・N236はROMの`FFR_GetUUID()`、C444は`SIM->UIDL`・`UIDML`・`UIDMH`。読めない、全部0、全部FFのときは番号を付けない（同じ番号のボードが2枚できないように）
  - macOSで、A156・N947・N236・C444は別々の番号になり、`end()`→`begin()`とリセットのあとも同じ。確認27の自動部分もALL OK
  - **手元のA153（MCU-Linkのシリアル`PZU5XXMWG442Y`）は、番号の場所が全部FF**で、番号なしで動く。チップの版はA0（`DIEID`=`0x0055f1a0`）。NXPのコミュニティの回答では、刻印が`PMCXA...`の試作品には番号が無い（https://community.nxp.com/t5/MCX-Microcontrollers/How-to-read-UUID-of-MCXA153/m-p/1850802）。別のA153（`HHAZ3XLWRJBCL`）も、デバッガで読むと全部FFで、版も同じA0。刻印は`PMCXA`で始まる（ユーザーが確認）ので、試作品。確認27は、A153・A156で番号が無いときSKIPにする。刻印の違うA153（`AM1N3ZFSNDWRL`、版は同じA0）には番号があり、`SerialUSB`の番号はデバッガで読んだ値から別に計算したものと一致した。確認27の自動部分もALL OK
  - 使うスケッチのフラッシュは約160〜360バイト、RAMは約40バイト増える
- **まだ**: 16msの通知とシリアル番号を入れたコアでのWindows・Linuxと、ケーブルの抜き差し。HSの交渉からFSに落ちるとき（USB 1.1のハブなど）

### 5-4. `Keyboard`・`Mouse`の試作（2026-12-20、5ボード・3つのOSで動いた）

公式の`Keyboard` 1.0.7と`Mouse` 1.0.1を変えずに使い、コアには受け口の`HID`ライブラリを足した（`hardware/nxp/mcx/libraries/HID/`、UNO R4と同じ分け方）。

- TinyUSBのHIDクラス（`class/hid/`、0.21.0のまま）は、コアではなく`HID`ライブラリに置いた。`tusb_config.h`ではHIDを有効にせず、`tinyusb_hid.c`で`CFG_TUD_HID`を定義して取り込み、`usbd_app_driver_get_cb()`でTinyUSBに渡す。使わないスケッチには入らない
- コアの接続口は`arduino_usb_hooks.h`の`usb_add_function()`（2026-12-20に§5-5で作り直した。はじめはweakな関数2つで、1つのライブラリしか足せなかった）。`setup()`の前にUSBを始める（公式の`Keyboard.begin()`は始めない）
- エンドポイントは`0x84`、4msごと（1文字は押すと離すの2回なので、計算では1秒に125文字）
- `SendReport()`は、PCがつながっていなければすぐに、応答が無ければ100msで、`-1`を返す（UNO R4は無制限に待つ）
- 大きさ: 空のスケッチはtextが+8〜16バイト、RAMは変わらない。確認27はtextが+88〜112バイト、RAMが+32〜108バイト（C444は変わらない）
- 5ボードとも、`Keyboard`だけのスケッチと、`Keyboard`・`Mouse`・`SerialUSB`を使うスケッチがビルドできた
- A153（`PZU5XXMWG442Y`）とmacOSで動いた。
  - `Keyboard.println()`の53文字が3回とも正しく入った（ユーザーが画面で確認）。1回0.42秒、1秒に約127文字
  - `Mouse`の200個の移動（四角く1周、0.79秒）、ダブルクリック、続けて`Keyboard`の入力が3回とも正しい（ユーザーが画面で確認）。その間に流した`SerialUSB`の折り返しは約300万バイトで誤りなし
  - `HID`を使わない確認27は、ケーブルの抜き差しを除いてALL OK、`end()`→`begin()`は10回中10回戻った
- ほかの4ボードもmacOSで動いた（SW2で、四角く1周・ダブルクリック・`mouse `の入力。3回ずつ、N236は4回）。ボード側の記録では全部最後まで動き、同時に流した`SerialUSB`の折り返しも誤りなし。画面の動きもユーザーが確認
- **5ボードとも、macOS・Windows・Linuxで動いた**（2026-12-20、ユーザーが確認。`Mouse`・`Keyboard`・`SerialUSB`を使う同じスケッチで、SW2を押す）。WindowsとLinuxで、`SerialUSB`のポートが同時に使えるかを分けて見た記録は無い
- 確認27（ケーブルの抜き差しを除く）は4ボードともALL OK、`end()`→`begin()`は5回中5回（A156はC444の`SerialUSB`を止めて）
- N947・N236で、動かない量のレポートを90秒間送り続けた（約2万個、1秒に約250個）。失敗も切断も無い
- **帯域**: 5枚つないだMacが、A156のHIDのエンドポイントを断った（`addEndpoint` result code 8。§5-3と同じ）。`SerialUSB`は動く。N947とN236を外すと受け付けられ、A156とC444は同時に使えた
  - エンドポイントの大きさを、64バイト固定から、いちばん長い入力レポートが入る大きさ（8・16・32・64。`Keyboard`・`Mouse`は16）に変えた。`HID.cpp`の`packet_size()`がレポートの定義から数える。16でも5枚のときは断られたので、これで拒否が直ったわけではない。予約を減らすためのもの。A153のmacOSでの細かい記録は64のときのもの
- **再現しない切断が2回あった。原因は未確定**
  - C444: 確認27を始めるときにポートを開いた瞬間に切れ、0.5秒で戻った。`HID`は入っていない。同じハブのA156が断られていた。同じ105秒の放置2回を含めて23回開き直しても再現しない
  - N947: SW2を押すころに、約10秒の間、切断と再接続を繰り返した。触らずに90秒送り続けたときと、同じプログラムで押し直したとき（3回）は切れない。接触を疑っている
- 初めてつないだとき、macOSが「キーボード設定アシスタント」を出した。「終了」を押せばそのまま使えた（続けてもShiftの隣のキーを押せないので進めない）。利用者向けの文書に書く

**まだ**: Windows・Linuxでの`SerialUSB`との同時使用と、同じPIDで構成が変わることの影響（分けて見ていない）、ケーブルの抜き差し、PCのスリープからの復帰（リモートウェイクアップは付けていない）、Openmokoの申請への追記。

**足したもの**（2026-12-20）: 確認28（`28_usb_keyboard_mouse`。SW2で試したスケッチ）、利用者向けの文書（TUTORIAL 2.18・API_COMPATIBILITY・README・同梱ライブラリの案内・`docs/llms.txt`・CHANGELOG）、`THIRD_PARTY_NOTICES.md`。CIのthird_partyに公式の`Keyboard` 1.0.7・`Mouse` 1.0.1を足し、「ビルドできないはず」にしていたIDEの`09.USB`の7つのサンプルを外した。

### 5-5. MIDIの試作（2026-12-20にmacOS、12-21にWindows・Linuxで動いた。1.1.0に入れる）
**公式の`MIDIUSB`と同じAPIのライブラリ**`MIDIUSB`（`hardware/nxp/mcx/libraries/MIDIUSB/`）を同梱する形。公式のもの（1.0.5）は`PluggableUSB`とAVR・SAMDのUSBの関数を直接使うので、そのままでは使えない。公式のコードは写していない。
- TinyUSBのMIDIのクラス（`class/midi/`・`class/audio/audio.h`、無変更）はライブラリの側に置いた。HIDと同じく、使わないスケッチには入らない
- **接続口を作り直した**: ライブラリは`UsbFunction`（インターフェースの数、ディスクリプタの長さと書き出す関数、TinyUSBのドライバー）を`usb_add_function()`で登録する。`SerialUSB`の後ろに、HID、MIDIの順で並ぶ（どのライブラリのコンストラクタが先でも同じ）。`Keyboard`・`Mouse`・MIDI・`SerialUSB`を1つのスケッチで同時に使える。ストレージ（MSC）も同じ口に足せるはず
- ディスクリプタはUSBの割り込みの中で作られるので、そこで`malloc()`をしないよう、`setup()`の前に一度呼んで用意を済ませる
- エンドポイントは`0x05`・`0x85`。バルクなので、HIDと違ってPCの帯域の予約は要らない。TinyUSBのMIDIのディスクリプタにはIAD（2つのインターフェースをまとめる印）が無いので、前に足した（公式の`MIDIUSB`も付けている）
- 公式と違うところ: `flush()`は何もしない（1件ごとにすぐ送る）。`available()`は待っている件数を返す。PCが読まないときは100ms待って捨て、その後は読み始めるまで待たずに捨てる。PCが無い・スリープ中はすぐ捨てる
- `pitchToNote.h`・`pitchToFrequency.h`・`frequencyToNote.h`は、名前を公式とそろえて作り直した（88音の名前と値を突き合わせた）

**確かめたこと**:
- 公式の例5つと、`Keyboard`・`Mouse`の試験のスケッチ、確認27が、5ボードともビルドできた。確認27は前より16〜48バイト小さい
- 5ボード・macOS: 3バイトのメッセージ2万件の往復で抜け・入れ替わりなし（1.2〜2.0秒）。`SerialUSB`のエコー（0.8〜4.2MB、化け0）と同時でも同じ。どちらも`Keyboard`を足したスケッチで
- `SerialUSB.end()`で切って`begin()`で戻すのを、5ボードとも5回: 2,000件の往復が毎回OK。A153では0.2〜0.35秒で戻り、切れている間の送信は100回で約0.18ms
- 確認27（抜き差しを除く）は5ボードとも全部OK
- A153のSW2で送った音階が、Macのソフトウェア音源で正しく鳴った（ユーザーが確認）
- **5枚を同時につなぐと、Macで不安定になった**: N236・A156・C444で「MIDIのポートが無い」が計5回、A156とC444で`SerialUSB`のポートが10秒たっても現れないことがあった。Macの`addEndpoint`の拒否（結果コード8）が9回。確認する1枚のほかのUSBをスケッチで止めると、3枚とも全部OKで、拒否は0回。確認は2組（A153・A156・C444と、N947・N236）に分けてつなぐ
- **Windows・Linux**（2026-12-21、ユーザーが確かめた）: 確認のページで、すべてOK。ページは`spike/usb/`から`docs/midi_check.html`へ移して英語にした（リリースすると https://teddokano.github.io/mcx-arduino-core/midi_check.html で開ける）。それまでは、pushすれば https://raw.githack.com/teddokano/mcx-arduino-core/usb-study/docs/midi_check.html で開ける（GitHubのファイルをWebページとして見せる外部のサービス）

**まだ**: DAWなどのアプリ、PCが読まないときの動き（macOSは常に読むので、試せていない）、ケーブルの抜き差し。

**MIDIの名前**（2026-12-21）: USBの製品名がそのまま出て「FRDM-MCXA153 SerialUSB」だったので、HID・MIDIを使うスケッチでは製品名をボード名だけ（「FRDM-MCXA153」）にした。`SerialUSB`だけのスケッチは今までどおり。5ボードのUSBの製品名で確かめ、MIDIの往復・USBの切って戻す・確認27も全部OK。新しい接続口での`Keyboard`・`Mouse`の入力（確認28）も、5ボードでOK（ユーザーが確認）。macOSのMIDIの一覧は前の名前を覚えていて、そのまま出る。覚えた機器との照合はVID/PIDとつないだ場所が先のようで、N947がつながっていた場所にC444をつなぐと「FRDM-MCXN947 SerialUSB」と出た（全ボードが同じPIDなので。動作には影響しない）。

**足したもの**（2026-12-21）: 確認29（`29_usb_midi`）、サンプル2つ（`PlayScale`・`ReceiveNotes`）、利用者向けの文書（TUTORIAL 2.19など）、`THIRD_PARTY_NOTICES.md`。CIのthird_partyに公式の`MIDIUSB` 1.0.5を足し、そのサンプル5つを同梱の側でビルドする。

### 5-6. ストレージの試作（2026-12-21、4ボード・macOSで動いた。A156・C444はWindows・Linuxでも。入れる版は未決定）
内蔵フラッシュの一部をPCのドライブにする。試作は`spike/usb/UsbDrive/`（TinyUSBのMSCのクラス、無変更を含む）。`usb_add_function()`にそのまま足せて、コアは変えていない。

| ボード | 場所 | 容量 | 試したか |
|---|---|---|---|
| N947 | `0x100000`〜`0x1F0000`（2つ目のバンク） | 960KB | macOSで全部OK（直したあとも） |
| N236 | `0x80000`〜`0xF0000` | 448KB | macOSで全部OK（直したあとも） |
| A156 | `0x80000`〜`0xFC000` | 496KB | macOS・Windows・Linuxで全部OK |
| C444 | `0x20000`〜`0x3E000` | 120KB | macOS・Windows・Linuxで全部OK（macOSが`._`のファイルを1つ4KBで作るので、すぐ埋まる） |

- **仕組み**: 消す単位（8KB、C444は1KB）を1つRAMに持ち、別の場所へ移るか、300ms書かなかったらフラッシュへ移す。USBの割り込みは写すだけ。比較・消去・書き込みはSysTickの中で1msごとに少しずつ（`mcxTicker`）。変わらないページは書かず、消えているページだけで足りるなら消さない。初めてのときと、形式が違うときは、`setup()`の前にFAT12で初期化する
- **フラッシュの時間**: 8KBの消去は、N947・N236で平均1.6ms・最大2.0ms、A156で1.8〜2.05ms。プログラムと同じバンクを消すと割り込みも止まるが、別のバンクなら止まらない（N947・N236とも）。C444は1KBの消去が6.2msで、そのあいだは割り込みも含めて何も動けない（フラッシュが1つしかない）。128バイトの書き込みはA156で0.56ms、C444で1.9ms（C444は4バイトずつ割り込みを入れ直す）
- **`millis()`を落とさない工夫**: SysTickの刻みは1つまでしか待たせられない。消去は刻みの始めに単独で行い、次の遅れた刻みでは何もしない。読み込み・比較・書き込みは1ページずつ（8KBまとめて比べるとN947で3ms、A156では8KBを読むだけで2.8msかかり、60KBを書くあいだに最大23ms落としていた）。それでも2msを超えた刻みは、M33ではサイクルカウンタで（`MSDK_GetCpuCycleCount()`）、C444では消去をRAMで待ちながら`COUNTFLAG`で数え、あとでSysTickの割り込みを1つずつ起こして足す（`mcxTicker`も同じ回数呼ばれる）。直したあとは、60KBを書くあいだの`millis()`がサイクルカウンタ（C444はPIT）と合う（4枚で8回ずつ、差は端数の0〜1ms）
- **消去の直後はフラッシュを読まない**: A156で、PCが書いたファイルの1KBが、ボードを書き込み直したあと消えたまま（`0xFF`）になった（40回に1回）。8KBを消したあとの書き込みで、元と同じページかを読み直して決めていて、フラッシュの先読み（`NVM_CTRL`。A156には消す手段が無い）に残っていた消す前の中身を読み、「もう書いてある」と飛ばしていた。消す前はRAMの中身で読めるので、取り出す前の確認では見えなかった。消したあとは読まずに、`0xFF`でないページを全部書く。ドライブを読むあいだは先読みを止め、N947・N236では`CLR_FLASH_CACHE`も消す。直したあと、A156で100回、C444・N947・N236で40回ずつ、書いて・取り出して・書き込み直してもファイルは残った
- **スケッチの速さ**: 書いている間は、フラッシュの仕事がCPUの時間の多くを取る
- **PCから**: 書き込みはN947・N236で92〜102KB/s（直したあとの300KB・150KBでは、N947が153KB/s、N236が75KB/s）、A156で65KB/s、C444で16KB/s。読み出しは3MB/s以上（A156・C444は0.3〜0.6MB/s。Macのキャッシュが混ざるかもしれない）。小さいファイル1つを`fsync`まで書くと約0.65秒（FAT・ディレクトリ・中身が別の8KBにあるため。直したあとはN947が0.41秒、N236が0.68秒。A156は1.1秒、C444は0.57秒）
- **macOS 27.3は、クラスタが512バイトのFAT12・FAT16でファイルを壊す**（ファイルの中身がほかのものに替わる、ファイルがディレクトリになる）。Appleの`newfs_msdos`で作ったディスクイメージで、ボードなしでも起きた。FAT12の1・2・4KBと、FAT16の4KB、FAT32の512バイトでは起きなかったので、クラスタを1KBにした

#### スケッチからの読み書き
FatFs R0.16（patch 1。SDKの`middleware/fatfs`から。`ff.c`は無変更、BSD系の1条項ライセンス）を`src/fatfs/`に入れた。長い名前と日本語（UTF-8）が使える。

```cpp
#include <UsbDrive.h>

UsbDriveFile f = UsbDrive.open( "/log.txt", "a" );	// "r"・"w"・"a"
f.println( analogRead( A0 ) );
f.close();
UsbDrive.begin();	// PCに見せる
```

- `UsbDriveFile`は`Stream`で、`size()`・`seek()`・`position()`・`name()`・`isDirectory()`・`openNextFile()`がある。`UsbDrive`には`exists()`・`remove()`・`rename()`・`mkdir()`・`freeBytes()`
- **書けるのはどちらか片方だけ**（両方が書くとFATが壊れる）。`begin()`まではPCに見えず、スケッチが書ける。`begin()`のあとは、PCが書けて、スケッチは読むだけ（書こうとすると失敗する）。PCで取り出すか`end()`を呼ぶと、スケッチに戻る。書き込み用のファイルを開いたままの`begin()`は`false`
- PCが書いたファイルは、マウントしたままでもスケッチから読める（次の`open()`で読み直す）。そのとき、読んでいた途中のファイルは閉じたことになる
- `end()`は、macOSではメディアが無くなったことに気付いてもらえないので、USBを0.2秒切ってつなぎ直す（`SerialUSB`も切れる）。「メディアの固定」を断ると気付くようになるが、こんどは取り出しが伝わらなくなった。PCで取り出してあれば切らない
- スケッチから: 書き込み約95KB/s（A156は65〜75KB/s、C444は14〜39KB/s。中身がすでに同じなら速い）、読み出し1.8MB/s（A156は0.33MB/s、C444は1MB/s）、`open()`・100バイトの追記・`close()`で約0.15秒。RTCを使わないので、ファイルの日付は2026-01-01で固定
- 大きさ（N947）: 試験のスケッチで、`SerialUSB`とドライブが約60KB、FatFsなどを足して77KB。RAMは39KB

**確かめたこと**（N947・N236・A156・C444、macOS。直したあとの4枚とも）: PCからの大小のファイルの書き消し、`SerialUSB`の往復と同時の書き込み、`diskutil verifyVolume`、書き込み直し3回のあともファイルが残ること。スケッチからの400KB・200KBの読み書き、半端な長さ、長い日本語の名前、追記、`begin()`→Macで同じ中身→Macで書く→スケッチが読む→取り出し→スケッチが書く→もう一度`begin()`→`end()`。

**まだ**: N947・N236のWindows・Linux（A156・C444はユーザーが確かめて問題なし。2026-12-21）、書き込みの途中でのケーブル抜き・リセット、`EEPROM`と同時の書き込み（どちらもフラッシュのコマンドを出すので、順番待ちが要る）、スケッチが大きくてドライブの場所にかかるとき（ドライブを出さない作りだが、試していない）、ハブやPCが`end()`のつなぎ直しを嫌わないか。`mcxTicker`と`MsTimer2`を使うスケッチとの組み合わせ。リンカスクリプトとサイズの上限には手を付けていない。配るときは`THIRD_PARTY_NOTICES`にFatFsを足す。C444では、消去の6.2msのあいだ`Serial`の受信が落ちるはず（FIFOが無い）。RAMで動く関数があるので、リンカが「RWXのLOADセグメント」と警告を出す。

## 6. 未確認・試して確かめること

- FIRCの精度: A153は実測した（§5-1。補正が要る）。A156でも同じ補正で±39ppm以内になった（§5-2）。FIRCの精度の規格値と補正の手順は、RM・データシートでまだ確かめていない（ChipDocsの`MCXAP64M96FS3RM`・`MCXAP100M96FS6RM`）
- ~~N947のHSで、電圧の設定がコアの設定とぶつからないか~~ → 同じ値で、ぶつからない。N236も同じ（§5-3）
- N236はTinyUSB・SDKのどちらにもボードの例が手元に無い（SDKのN236のzipにUSBが入っていない）。必要ならSDK BuilderでUSB込みで作り直す（A153のときと同じ。USBを選ばないと何も入らない）。A156・C444のzipも同じ
- ネイティブUSBのポートを、IDEのポートの一覧でどう見せるか・書き込みで選ばれたときにどうするか
- `HardFault`のときの表示はMCU-LINKの`Serial`に出す今のままでよいか（ネイティブUSBは止まると消える）

## 7. ユーザーが決めること

1. ~~**スタック**~~ → TinyUSB（2026-12-19、ユーザーが決定）
2. ~~**ネイティブUSBの名前**~~ → `SerialUSB`（2026-12-19、ユーザーが決定）。Arduino Zeroと同じで、`Serial`はMCU-LINKのまま。別名は足さない。共通の名前`SERIAL_PORT_USBVIRTUAL`も`SerialUSB`を指す
3. ~~**`SerialUSB`を入れる版**~~ → **1.1.0**に、5ボードそろえて入れる（2026-12-20、ユーザーが決定）。段3（`Keyboard`・`Mouse`、§5-4）も**1.1.0**に入れる（同日、ユーザーが決定）。段4（MIDI、§5-5）も**1.1.0**に入れる（2026-12-21、ユーザーが決定）
4. ~~**A153・A156の`D13`と`P2_12`**~~ → PIN_MAPPINGに書いた（2026-12-19、ユーザーが決定）。A153は、J8に挿した状態で`INPUT`・`INPUT_PULLUP`・`INPUT_PULLDOWN`のどれでもHIGHになることを1.0.0で実測した（`D12`は正常）。A156の値と、挿していないときの`INPUT_PULLUP`は回路図からの判断で、測っていない
5. **USBのVID/PID**: NXPのVID `0x1FC9`でSDKの例のPIDを使うか、NXPにPIDを頼むか、ほかの方法か。手元の試しはSDKの例のPIDで足りるが、公開する配布物に入れる前に決める
   - 調べたこと（2026-12-20）。値を替えるのは`arduino_usb_serial.cpp`の`USB_VID`・`USB_PID`と、`pc_check.py`の`USB_ID`だけ。どれもCDCの標準ドライバなので、動きは変わらない
   - **NXPのVID/PIDプログラム**: `0x1FC9`の下のPIDを無料で、1申請者3つまで。番号は選べない。NXPのコミュニティのページは読めず（403）、検索結果の要約による。1万台までなどの条件がある。申請ページ`contact.nxp.com/vid-usb-app`は、この日は「Page Unavailable」だった
   - **pid.codes**（`0x1209`）: オープンソースなら無料。GitHubのPRで申請し、番号は空きから選ぶ（`0xxx`・`1xxx`は不可）。過去1年に出て通ったPR133件は、中央値43日、4分の1は92日以上、最長250日（2026-12-20に集計。まとめて処理される）。開いたままのPRが152件ある。USB-IFは認めていない
   - **Openmoko**（`0x1d50`）: オープンソースなら無料。GitHubのPR。過去1年に出て通った10件は、中央値11日、最長46日。開いたままのPRが9件ある。ボードごとに分けず1つにすることを求めている
   - **Openmokoに申請した**（2026-12-20、ユーザーが決定。[openmoko/openmoko-usb-oui#93](https://github.com/openmoko/openmoko-usb-oui/pull/93)、PID 1つを5ボード共通で、希望は`0x61a9`）。決まったら`USB_VID`・`USB_PID`と`pc_check.py`の`USB_ID`を替えて確認27を流し直す。リンク先の`usb-study`ブランチは、決まるまで消さない。審査は、自作のソースの著作権と年、ライセンスの表記と、含まれる全ライセンスの全文を見る。自作のソース（コア・ライブラリ・ツール。`examples/`と`.ino`は除く）に`Copyright (c) <年> Tedd OKANO`と`SPDX-License-Identifier: MIT`を入れ、`LICENSE.Apache-2.0`（CMSIS）と`LICENSE.BSD-3-Clause`（SDK）を足した。申請文は`spike/usb/openmoko_request.md`
   - 同じ表記を上流の`r01lib`・`mcxRCServo`・`mcxPinState`にも入れた（2026-12-20。コアのファイルと同じ中身。`r01lib`の`r01device/`はコアに入っていないので触っていない）。A153・N947の`pin_mux.c`・`clock_config.c`・`.h`にはNXPの著作権の表記が元から無い（ほかの3ボードにはある）。`gdb-bridge`・`mcx-discovery`のバイナリは作り直していない（コメントの行が増えただけ）
   - **V-USBの共用**（CDCは`0x16c0`/`0x05e1`）: 申請なし。製造者名の文字列に自分のドメインかメールアドレスを入れる規則がある
   - **USB-IFから自分のVIDを買う**: 6,000米ドル（会員は年5,000米ドルでVID付き）。USB-IFの規則は、VID・PIDをほかへ渡すことを書面の承認なしには認めていない
6. ~~**試しのブランチ**~~ → `usb-study`を`1.0.1-dev`から、別のworktreeで（2026-12-19、ユーザーが決定）
