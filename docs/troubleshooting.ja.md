# 困ったとき

まず[BoardCheck](#ボードが動くか確かめる)を流してみてください。ボードとケーブルの問題か、スケッチと配線の問題かが分かります。

English version → [troubleshooting.md](troubleshooting.md)

| 症状 | 見る節 |
|---|---|
| ボードを追加できない | [出てこない、失敗する](#boards-managerに出てこないインストールに失敗する) |
| ポートが出ない | [何も表示されない](#tools--portに何も表示されない)、[ボード名が出ない](#ポートにボード名が出ない)、[MCU自身のUSB](#mcu自身のusbのポートやドライブが出ない) |
| スケッチのエラーが出る | [書き間違い](#スケッチの書き間違いでエラーになる)（`expected ';'`、`was not declared`など） |
| 書き込めない、ビルドできない | [アップロードに失敗する](#アップロードに失敗する)、[`redefinition`](#redefinition-of-void-setupと出る)、[Zephyrのエラー](#前はビルドできたスケッチがzephyrのエラーで失敗する)、[`cannot specify '-o'`](#cannot-specify--oと出て何もビルドできない)、[`can't create`](#windowsでcant-createと出て何もビルドできない)、[`RED`などが見つからない](#前の版向けのスケッチでredなどが見つからない) |
| 表示がおかしい | [シリアルモニタ](#シリアルモニタの表示がおかしい) |
| スケッチが止まる | [赤LEDのSOS](#赤ledがsosで点滅する)、[`analogRead()`](#analogreadでスケッチが止まる) |
| 部品が動かない | [I2Cの部品が見つからない](#i2cのセンサーやディスプレイが見つからない)、[LEDが逆](#ledの点き方が逆になる) |
| 更新できない | [Access is denied](#windowsで更新がaccess-is-deniedで失敗する) |
| どれでもない | [質問する](#質問する) |

## ボードが動くか確かめる

ボードパッケージには、何もつながずにボードを試すスケッチが付いています。

1. シールドや配線が付いていれば外す
2. **File → Examples → mcxBoardCheck → BoardCheck**を開き、**Upload**をクリック
3. シリアルモニタを115200で開き、ボードのRESETボタンを押す

```
==== BoardCheck ====
Board:   FRDM-MCXA153
Core:    mcx-arduino-core 1.1.0
Clock:   96 MHz
Built:   Dec 24 2026 14:11:23
Timing:  OK: delay(100) took 100002 us
Sensor:  P3T1755 OK: 26.2 degrees C
Analog:  A0 reads 153 (anything from 0 to 1023: nothing is connected)
Button:  SW2 OK: not pressed
Button:  SW3 OK: not pressed
====================
```

LEDが赤・緑・青の順に光り、SW2かSW3を押すと1行表示されます。ここまで動けば、ボード・ケーブル・ボードパッケージ・書き込みのどれにも問題はありません。あとで何かがうまくいかなくなったら、もう一度流してみてください。これが動くなら、原因はスケッチか配線にあります。

## Boards Managerに出てこない、インストールに失敗する

`nxp mcx`で検索しても出てこないとき:

- **Preferences**の**Additional boards manager URLs**を開き、[入門のURL](../TUTORIAL.ja.md#1-ideにボードを追加する)が最後の`.json`まで入っているか確認。前後に余分な文字があると読めません。貼ったあとは、**OK**を押します
- ほかのURLも入れているときは、1行に1つずつになっているか確認（欄の右のボタンで開きます）
- IDEを終了して、もう一度開く。一覧を読み直します
- 右下に「Download failed」のようなエラーが出ていれば、一覧をダウンロードできていません。URLをブラウザーで開いてみてください。文字の並んだページが出れば、URLとネットワークは大丈夫です。出なければ、会社や学校のネットワークが止めていることがあります

インストールが途中で失敗するとき:

- もう一度**INSTALL**を押す。300〜350MBをダウンロードするので、通信が切れると失敗します
- ディスクの空きを確認。入れたあとは約1GBを使い、入れている間はもっと要ります

## Tools → Portに何も表示されない

- 別のUSB-Cケーブルを試す — データ通信対応のケーブルであることを確認（[用意するもの](../TUTORIAL.ja.md#用意するもの)参照）
- **MCU USB**ではなく**MCU-Link USB**のコネクタに接続しているか確認（USBコネクタを上にして右側。[入門の「ボードをつなぐ」](../TUTORIAL.ja.md#2-ボードをつなぐ)参照）
- ボードを抜き差しする、またはPC側の別のUSBポートを試す
- 見つからないのが`SerialUSB`のポートなら、[MCU自身のUSBのポートやドライブが出ない](#mcu自身のusbのポートやドライブが出ない)を参照

## アップロードに失敗する

- Linuxでは、[入門の「IDEにボードを追加する」](../TUTORIAL.ja.md#1-ideにボードを追加する)の2つのコマンドを一度実行し、ボードを挿し直す
- 「LinkServer not found」と出るのは、**Tools → Upload method**がLinkServerになっていて、LinkServerが入っていないときです。メニューを**probe-rs**に戻すか、[README.ja.md](../README.ja.md#linkserverのインストール)に従ってLinkServerを入れてください。FRDM-MCXC444にはこのメニューが無く、いつもLinkServerが要ります
- ボードを2枚以上つないでいるときは、**Tools → Port**でこのボードのポートを選ぶ。スケッチはそのポートのボードに書き込まれます
- Windowsでは**デバイスマネージャー**でボードのエントリに黄色い警告アイコン（ドライバの問題）が出ていないか確認
- ポートを掴んだままの他のプログラム（別のシリアルモニタ、ターミナルソフト等）を閉じる
- 「Written on try 2 of 3」のような行はエラーではありません。最初の試みが失敗し、次の試みで書き込めたという意味です（ボードによって起きます）

## スケッチの書き間違いでエラーになる

ビルドの途中でエラーが出たら、ほとんどはスケッチの書き間違いです。ボードは壊れていませんし、前に書き込んだスケッチもそのまま残っています。Outputの欄の赤い文字に、場所と理由が書いてあります。

```
sketch.ino:7:13: error: expected ';' before 'digitalWrite'
```

`7:13`は「7行目の13文字目」で、`error:`のあとが理由です。読むときのこつは3つです。

- **いちばん上の`error:`から直す。** 1つの間違いから、いくつもエラーが出ることがあります。1つ直したら、もう一度ビルドしてみてください。
- **その行が正しく見えたら、1つ上の行も見る。** `;`や`)`の忘れは、次の行に来て初めて分かることがあります。
- **`note:`は手がかり、`warning:`は注意です。** 止まっている原因は`error:`の行です。

| 出る文 | 原因と直し方 |
|---|---|
| `expected ';' before ...` | 命令の終わりの`;`がない |
| `expected ')' before ...` | `)`か、`( )`の中の`,`がない |
| `expected '}' at end of input` | `}`が足りない。次の`note: to match this '{'`の行にある`{`に、相手がいない |
| `expected declaration before '}' token` | `}`が1つ多い |
| `'digitalwrite' was not declared in this scope` | その名前が見つからない。大文字と小文字、つづりを確かめる。変数なら、先に`int count = 0;`のように作る。画面に出す文字なら`" "`で囲む |
| `... has no member named 'printline'` | `Serial.`などの`.`のあとの名前が違う |
| `lvalue required as left operand of assignment` | `if`の中で、比べるための`==`が`=`になっている |
| `missing terminating " character` | `"`を閉じていない |
| `extended character ... is not valid in an identifier` | 全角の空白や、`“ ”`のような飾りのある引用符が入っている。半角で打ち直す |
| `expected ';' before '；'` | 全角の`；`になっている。半角で打ち直す |
| `too few arguments to function ...` | `( )`の中の数が足りない |
| `a function-definition is not allowed here before '{' token` | その上のどこかで`}`が足りない |
| `expected constructor, destructor, or type conversion before '(' token` | 命令が`setup()`と`loop()`の外にある |
| ``undefined reference to `loop()'`` | `loop()`がない。`Loop`のように大文字になっていないかも見る（`setup()`も同じ） |
| `fatal error: ....h: No such file or directory` | そのライブラリが入っていない。**Tools → Manage Libraries...** で探して入れる |
| `redefinition of 'void setup()'` | [次の節](#redefinition-of-void-setupと出る) |

**エラーが出ないのに、動きがおかしいとき**は、次の2つも見てください。どちらも文法としては正しいので、エラーになりません。

- `if (...)`や`for (...)`のすぐあとに`;`がある。`{ }`の中が、条件に関係なく1回だけ動きます
- `if (count = 3)`のように、変数を`=`で比べている。いつも「当たっている」ことになり、`count`も3に変わります

コードの書き方は、[はじめてのコード](beginner/first_code.ja.md)で説明しています。原因が分からないときは、スケッチを[MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=ja)に貼り付けると、日本語のメッセージで確かめられます（Playgroundが知っている命令だけのスケッチに限ります）。

## `redefinition of 'void setup()'`と出る

1つのスケッチに、`setup()`や`loop()`が2つずつあります。新しいスケッチにはじめから入っている文字や、前のスケッチを消さずに貼り付けると、こうなります。全部選んで（macOSは⌘A、WindowsとLinuxはCtrl+A）消してから、貼り直してください。

## シリアルモニタの表示がおかしい

文字化けする、または何も表示されない場合です。

- ボーレートを、スケッチの`Serial.begin()`の値に合わせる。前に出た文字化けは、合わせても消えません（[入門の「文字を表示する」](../TUTORIAL.ja.md#4-文字を表示する)参照）
- 書き込みが終わっているか確認（終わると、右下に「Done uploading.」が数秒だけ出ます。失敗すると、Outputの欄に赤い文字が残ります）
- `setup()`で表示する行は、スケッチが起動した直後に1回だけ出ます。RESETボタンを押すと、もう一度見られます

## 赤LEDがSOSで点滅する

スケッチが止まり、赤LEDがSOS（`・・・ ─── ・・・`）で点滅する場合です。

- コアが意図的にスケッチを止めています。理由は、シリアルモニタに`error:`で始まる行として数秒ごとに繰り返し表示されます（ボーレートはスケッチの`Serial.begin()`の値、`Serial.begin()`を呼んでいなければ115200）
- `error: HardFault: ...`は、プログラム自体がクラッシュしたことを示します。不正なポインタや、スタックあふれ（ローカル変数の使いすぎや、終わらない再帰）などです。その行の`PC 0x...`が発生箇所です。ソースの行に直すには、ビルドで作られた`.elf`（**Sketch → Export Compiled Binary**でスケッチのフォルダ内の`build/`に出力されます）に対して`arm-none-eabi-addr2line -e <スケッチ>.elf 0x...`を実行します

## ポートにボード名が出ない

Tools → Portにボード名が出ない、またはボードが自動で選ばれない場合です。

- ボードパッケージは、MCU-Linkからボード名を読んでポートの横に出します。NXPのボード向けの別のコア（Zephyr Community Boardsなど）が入っていて、そのボードがUSBのIDだけでどのMCU-Linkのポートにも当てはまると、ポートに当てはまるボードが複数になり、IDEはボードを決めません。ポートだけが出るか、前にそのポートで使ったボードが出ます
- **Tools → Board**でボード（名前が「(mcx-arduino-core)」で終わるもの）を選んでください。書き込みはいつもどおりできます。別のコアを使わないなら、ボードマネージャーで削除すると、IDEがまた自動で選ぶようになります
- ボード名が書かれていないMCU-Linkも、ボード名が出ません。同じように選んでください

## 前はビルドできたスケッチがZephyrのエラーで失敗する

出力ペインに`zephyr_contrib`や`arm-zephyr-eabi`が出て、「'A2' was not declared in this scope」や、`PWM0`が`PWM_Type *`だというエラーになる場合です。

- 選んでいるボードが、別のコアのボードに変わっています。FRDMボードのMCU-LinkはどれもUSBのIDが同じなので、NXPのボード向けの別のコア（Zephyr Community Boardsなど）が入っていると、同じポートにそのボードも当てはまり、ウィンドウ上部のボードの選択欄からポートを選ぶと、そちらのボードに切り替わることがあります
- **Tools → Board**でボード（名前が「(mcx-arduino-core)」で終わるもの）を、**Tools → Port**でポートを選び直してください。別のコアを使わないなら、ボードマネージャーで削除すると起きなくなります

## 前の版向けのスケッチで`RED`などが見つからない

前の版向けに書いたスケッチが「'RED' was not declared in this scope」で失敗する場合です（`GREEN`・`BLUE`・`SPI_CS`・`SPI_MOSI`・`ARD_SCK`なども同じ）。

- これらの名前は1.0.0でなくなりました（0.14.0で予告していました）。RGBのLEDには`LEDR`・`LEDG`・`LEDB`を、ArduinoヘッダーのSPIのピンには`SS`・`MOSI`・`MISO`・`SCK`を使ってください。ピンは同じで、ほかのArduinoのコアと同じ名前です
- `PWM0`〜`PWM5`を番号で書いている（`analogWrite()`の引数などで）場合は、名前で書いてください。1.0.0で番号が変わったので、番号のままではビルドは通っても別のピンが動きます

## 「cannot specify '-o'」と出て、何もビルドできない

Windowsで、どのスケッチも「cannot specify '-o' with '-c', '-S' or '-E' with multiple files」で失敗する場合です。

- 1.0.1までの版で、Windowsのユーザー名に空白が入っていると起きます。Boards Managerで1.0.2以降へ上げてください

## Windowsで「can't create」と出て、何もビルドできない

どのスケッチも、「can't create C:\Users\???\...: Invalid argument」や「cannot open output file」のようなエラーで失敗する場合です。

- Windowsのユーザー名に、コンパイラが扱えない文字が入っています。たとえば、英語版のWindowsでの日本語の名前です。スケッチの名前や置き場所は原因ではありません
- 一番簡単なのは、名前が英数字だけのWindowsのユーザーアカウントを使うことです
- 今のアカウントのまま使うなら、コンパイラの使うフォルダーを移します
  1. `C:\arduino`と`C:\arduino\temp`のフォルダーを作り、IDEを終了する
  2. ユーザーのフォルダーにある`.arduinoIDE`の中の`arduino-cli.yaml`を、メモ帳で開く。`directories:`の下の`data:`の行を`data: C:\arduino\data`に変える。`build_cache:`の下に`path: C:\arduino\cache`の行を足す（行の先頭の空白は、まわりの行と同じ数にする）
  3. Windowsの設定で「環境変数」を検索し、「環境変数を編集」を開いて、`TEMP`と`TMP`の両方を`C:\arduino\temp`にする。IDEのDebugも使うなら、同じ画面で変数を2つ新しく作る。`ARDUINO_DIRECTORIES_DATA`を`C:\arduino\data`に、`ARDUINO_BUILD_CACHE_PATH`を`C:\arduino\cache`にする（Debugは`arduino-cli.yaml`を読まないため）
  4. IDEを開き、ボードパッケージを入れ直す

## Windowsで更新が「Access is denied」で失敗する

Boards Managerが「Cannot upgrade platform: ... mcx-discovery-windows-amd64.exe: Access is denied」と出す場合です。

- 0.12.0〜1.0.0から1.0.0へ上げると起きます。代わりに、IDEを開いたまま1.0.1以降へ直接上げてください
- それでも失敗するときは、Arduino IDEを閉じ、エクスプローラーで古い版のフォルダー`%LOCALAPPDATA%\Arduino15\packages\nxp\hardware\mcx\<古い版>`を消してから、IDEを起動して新しい版を入れ直してください

IDEがこのプログラムを動かしたままにしているので、WindowsがBoards Managerに古い版を消させないためです。1.0.1からは、このプログラムをコアと別に入れ、上げるときに古いほうを先に止めます。

## I2Cのセンサーやディスプレイが見つからない

ライブラリの`begin()`が失敗する、またはI2Cスキャナで何も見つからない場合です。

- `A4`/`A5`ではなく、`AREF`の先の2本、`D18`（SDA）と`D19`（SCL）につないでいるか確認。`A4`/`A5`に配線されたシールドなら、[Arduino UNOから来た方へ](coming_from_uno.ja.md#i2cはa4a5にない)を参照
- `Wire`はヘッダーのバスです。オンボードのセンサーは、FRDM-MCXA156以外では`Wire1`にあるので、`Wire`をスキャンしても見つかりません
- 部品の電源は`3V3`から取り、`GND`どうしもつなぐ
- 部品のもう1つのアドレスを試す。ピンやジャンパーで2つから選べる部品が多くあります
- 線が長いときは、2本とも4.7kΩで3.3Vにプルアップする

## `analogRead()`でスケッチが止まる

シリアルモニタに`error:`で始まる行が出て、赤LEDがSOSで点滅する場合です。

- そのピンには、このボードではアナログ入力がありません。FRDM-MCXA153の`A4`/`A5`と、FRDM-MCXN947の`A0`/`A1`です。別の`A`のピンを使ってください。使えるピンは、ボードのピン配置の文書にあります
- FRDM-MCXN236の`analogRead(A3)`は、止まらずに`-1`を返します。`A3`は青のLEDのピンです

## LEDの点き方が逆になる

`digitalWrite(LED_BUILTIN, HIGH)`で**消えます**。オンボードのLEDは、ピンが`LOW`のときに点きます。点滅させるだけなら違いは分かりませんが、「ボタンを押している間だけ点ける」のように状態を示すスケッチでは、`HIGH`と`LOW`を入れ替えてください。

## MCU自身のUSBのポートやドライブが出ない

`SerialUSB`・キーボード・MIDI・USBドライブの場合です。

- **MCU USB**のコネクタにも、データ通信対応のケーブルが要ります（番号は[USBガイド](usb_guide.ja.md)の表）
- スケッチが動いていることが必要です。赤LEDがSOSで点滅していないか確認し、RESETを押す
- 1台のパソコンに何枚もつないでいると、最後のボードのポートが出ないことがあります。パソコンが1台ごとにUSBの通信の枠を確保し、それに上限があるためです。ほかのボードを外すか、同じハブではなく、パソコンの別の側のUSBコネクタを使ってください

## 質問する

これでも解決しない場合は、[GitHubリポジトリ](https://github.com/teddokano/mcx-arduino-core/issues/new/choose)でIssueを立ててください（日本語で構いません）。入力欄に従って、ボード、mcx-arduino-coreのバージョン、OS、エラーメッセージの全文、BoardCheckの表示（[まずBoardCheckを流す](#ボードが動くか確かめる)）を書いてください。[README.ja.md](../README.ja.md)にも、より詳しい情報があります。
