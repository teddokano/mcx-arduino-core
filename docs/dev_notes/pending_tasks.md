# 残りのPendingタスク

CLAUDE.mdが大きくなったので、読むときだけ開くようにここへ移した（2026-11-09、ユーザーが決定）。中身は移した時点のまま（「下の項目」「上の項目」などの参照は元のCLAUDE.mdでの位置のまま）。

## 残りのPendingタスク
（番号は変えていない。解消済みの1・3・4・5・8・11は、DEVELOPMENT_LOGの「CLAUDE.mdから移した記述」に移した。）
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
7. **GPIO治具は作らない**（2026-10-02、ユーザー判断）。0.7.0で保留にしていたが、0.8.0の検討で
   「リリース作業の自動化が大きく進んでいて、治具による改善は手間の削減にそれほど効かない」として見送った。
   組み合わせを設計した`.github/scripts/check_jig_pairing.py`は残っている
9. **LinkServer 26.9.130はFRDM-MCXA153のフラッシュを32KBと読む**（2026-09-28に判明、N947自体は26.9で動く）。
   32KBを超えるスケッチの書き込み・デバッグが「Attempt to load into missing flash area」で失敗する。
   0.7.1で、26.9を避けて別の版を使うようにした。**N947も含めて全ボードで避ける**——LinkServerは書き込み後も`redlinkserv`を残し、
   26.9は26.6が起動したそれに再接続すると`Redlink interface error 240`で失敗するので、ボードごとに版を変えられない。避ける版の一覧は
   `upload.sh`の`flash_size_bug()`、`upload.bat`の`:consider`、`gdb-bridge`の`flashSizeBug`の**3か所**にある。
   NXPが直した版を出したら、その版で46KBの`hello_world`を書けることを確かめてから3か所を揃えて更新する。
   原因の詳細はLinkServerのライセンス（使用結果の報告の公開制限）に配慮して、公開リポジトリには症状だけを書く
   **0.12.0で調べた**（2026-10-31）: NXPの最新は26.9.130のまま。26.9だけで回避する方法は無かった。26.9を避ける仕組みと失敗したときの案内（READMEの26.6.137の直接のURL）は今のままにする（ユーザーが決定）。経緯はDEVELOPMENT_LOG
   **26.12.162で直った**（2026-12-14、macOSのarm64版で確かめた）: A153で39,820バイトの`hello_world`を、26.9.130は従来どおり「Attempt to load into missing flash area」で書けず、26.12.162は書けて`flash verify`も一致した。5ボードとも`arduino-cli upload`（LinkServer）が26.12.162を選び、書けて`Hello, world!`が出た。IDEのDebug（LinkServer）もA153でOK。26.12は自分より古い`redlinkserv`を止めてから動く（`--kill-redlinkserv-versions`の既定が`older`）。`1.0.1-dev`で、READMEと`upload.sh`・`upload.bat`・`gdb-bridge`の失敗時の案内を26.12.162以降に変え、READMEの26.6.137の直接のURLを外した。26.9を避ける仕組みはそのまま残す（26.9と古い版だけの人のため）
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
12. **gdb-bridgeが、cortex-debugの待つ10秒に間に合わないことがある**（2026-12-22に判明。1.1.0で直す）: cortex-debugは、gdb-bridgeが「`Info : Listening on port N for gdb connections`」と出すまで10秒待つ。gdb-bridgeはこの行を、LinkServerを探し（`flashSizeBug`の版を避けるため、入っている版ごとに`LinkServer --version`）、`LinkServer probes`でプローブを選び、`gdbserver`が立ち上がってから出す。LinkServer 26.12.162が無く26.9と26.6が並ぶLinuxでは`--version`が3回になり、10秒を超えてDebugが始まらなかった（`DEVELOPMENT_LOG.md`の1.0.1の節）。
   **2026-12-24に直した**（WindowsのIDEからの確認はまだ。ステージングで試す）: 準備が6秒（`announceAfter`）で終わらなければ、「Listening」の行だけを先に出す。ポートは`gdbserver`が立ち上がるまで開けない。gdbは閉じたポートへ15秒つなぎ直すので、起動から約21秒まで間に合う。6秒までに分かる失敗（LinkServerが無いなど）は、これまでと同じく起動の失敗として出る。版はフォルダーの名前から読み（リンクはたどる）、読めないときだけ`--version`。probe-rsの経路も同じ仕組み。
   前に書いていた「ポートを先に開けて、来た接続を待たせる」はだめ: gdb（14.2）は返事を2秒しか待たずに同じ要求を送り直すので、5秒待たせると「Remote replied unexpectedly to 'vMustReplyEmpty'」で終わる（作り物のサーバーで確かめた）。
   確かめたこと（macOS、cortex-debugの代わりに10秒で打ち切るスクリプト、26.9.130と26.6.137だけ）: LinkServerの起動を1回4秒遅らせると、前の版は10秒に間に合わず、直した版は6秒で行が出て、A153の書き込みと`setup()`での停止まで動いた。7秒遅らせても動いた。遅らせないときは行が出るまで2.2秒→1.1秒。C444（LinkServer）とA153（probe-rs）も、配布するバイナリで動いた
   **Linux**（2026-12-24、ユーザーが実施。症状の出たPCのIDEで、1.0.1の実行ファイルだけを差し替え）: そのままでも、26.12.162を隠して26.9.130と26.6.137などにした状態（症状が出たときと同じ）でも、Debugが始まりブレークポイントで止まった。**macOS**のIDEでもDebugできた（同じ日、ユーザーが実施）
13. **1.1.0のリリース準備に入る前にやること**（2026-12-24、ユーザーが決定: チュートリアルを5ボード共通の1冊にする、使いやすくする4つ（UNOから来た人のページ、自己診断、症状別の困ったとき、Issueの書式）を1.1.0に入れる）
   - **複数ボードをつないだときの書き込みの失敗**（`Failed to parse probe index`）: 再現しなかった。A153・N947に書いた直後のA156・N236、シリアルを読みながら、5枚ぶんの`probe-rs list`を同時に、ポートの開閉を繰り返しながら、5枚を続けて書く、のどれでも通った。この文は、`--probe`なしで`probe-rs`を呼んだときに出る。渡されない道は2つで、`probe-rs list`にそのボードが出なかったときと、IDEからシリアル番号が来なかったとき。**どちらだったかは分かっていない**。前者のために`upload_probe-rs.sh`・`.bat`が1秒おきに3回まで探し、後者はその旨を表示するようにした。`.sh`は偽の`probe-rs`で確かめた。**`.bat`はWindowsで確かめていない**（ステージングで試す）
   - **1.0.1からの`EEPROM`の引き継ぎ**: 1.0.1で書いた1024バイトが開発版で読め、開発版で書いたものが1.0.1でも読める。5ボードで確かめた（N947は2026-12-25）
   - **`USB_IDENTITY()`**: スケッチの先頭に書くと、USBのVID/PID・製造者名・製品名を差し替えられる。中身は`arduino_usb_serial.cpp`のweakの`usb_identity`。5ボードでビルドし、A153・C444で値が替わることを`Serial`で見た。2026-12-25に、A153とC444をMacにつなぎ、VID/PID・製造者名・製品名がスケッチに書いたとおりに見え、`SerialUSB`の文字も届くことを確かめた。外したスケッチに書き換えると、元の`mcx-arduino-core`・`FRDM-MCX... SerialUSB`に戻る。Windows・Linuxと、ほかの3枚では見ていない
   - **自己診断`mcxBoardCheck`**: 例だけの同梱ライブラリ（IDEの「スケッチ例」に出すため）。5枚とも、表示・SW2・SW3がOKで、LEDが赤・緑・青に光るのをユーザーが見た（2026-12-25）。入門の5節（SW2を押している間だけ緑が点く）も、同じ日に5枚で確かめた
   - **チュートリアルを4つに分けた**（2026-12-24、ユーザーが決定。1本では、最初のスケッチの前に約1万字あった）: `TUTORIAL`（短い入門。部品なし）、`docs/more_sketches`（作例集）、`docs/usb_guide`、`docs/troubleshooting`。前の節番号へのリンクは、`TUTORIAL`の`<a name>`で受ける（1.0.1にあった節だけ）。新しい機能の説明は入門に足さず、ほかの3つに足す
   - **チュートリアルの図**（2026-12-24、ユーザーが描き方を決定）: `img/wiring/*.svg`の17枚（IDEの画面の図も。版の番号は描かない）。`fritzing/generate_tutorial_figures.py`がFritzing部品のボードの絵から描く（Fritzingは使わない）。直すときはスクリプトを直して流し直す。図の中の文字は英語とピン名だけで、日英共通。配線の違うボードの図は折りたたみに入れる。極性のある部品は＋と−の印を付ける
   - **1.0.1の`main`にも入門などを出した**（2026-12-25、ユーザーが決定。`f125189`）: 開発版の文書から、1.0.1に無いもの（USB、`BoardCheck`、全ピンの`analogWrite()`）を除いた版。`git merge -s ours`で開発版に取り込んだ記録を付けたので、1.1.0を`main`に入れるときは開発版の文書がそのまま入る。そのあと`main`の文書だけを直したら、同じ直しを開発版にも入れ、同じように取り込む
   - **入門の動画**（2026-12-25、日本語と英語。約5分40秒ずつ）: `video/`のプログラムが描く（作り方は`video/README.md`）。mp4・字幕・説明文は`video/out/`に出て、リポジトリには入れない。版の番号は出さない。`TUTORIAL`の1〜4節の手順・見出し・スケッチを変えたら、動画も直して書き出し直す。冒頭のURLとQRコードは`main`のTUTORIALを指す。2026-12-25にユーザーがYouTubeで公開した（日本語https://youtu.be/ByjYE5n3A0k、英語https://youtu.be/LaySKRQh7mo）。README・TUTORIALの冒頭からリンクしている。YouTubeの動画は差し替えられないので、作り直したら新しいURLに変える。次に作り直すときは、書き込みの成功を「`500`を`100`に変えて、点滅が速くなる」で確かめる流れにする（新品のボードは、書き込む前からデモでLEDが点滅する。NXPのFRDM-MCXA153の案内に書いてある。入門と動画の説明文には2026-12-25に書いた）。**まだ**: 音・テンポ・文字化けの見え方を実物のIDEと比べること、N236の小さなLEDの緑と赤の並び
   - **ピンの電圧**: 5つのデータシートで確かめた（A153 Rev. 5.2、A156 Rev. 10、N947 Rev. 9、N23x Rev. 3、C444 Rev. 4）。ピンの上限はどれもVDD＋0.3V。5V対応はA153・A156の`P3_27`・`P3_28`（`MB_SCL`・`MB_SDA`）だけなので、文書では全部のピンを3.3Vと書く
   - **`release_check`**: 06に「書き込みのあとも同じ速さで動くか」（1.0.1はA153で12倍、N947で2.9倍遅くなって失敗し、開発版は5枚とも通る）、12に「1バイトの直後のバッファ転送」を足した。12も5枚とも`ALL OK`（2026-12-25）。同じスケッチを1.0.1でビルドすると、A153・N947・A156・N236は400kHzと1MHzで失敗し、4MHzと12MHzでは通る。C444はSPIの回路が違い、1.0.1でも通る
   - **Macのスリープからの復帰**（2026-12-25、A153・C444・N947の`SerialUSB`）: 120秒の本当のスリープ（`pmset -g log`で`Entering Sleep state`から`Wake`まで）のあと、パソコンのプログラムが開いたままのポートで、そのまま続きをやり取りできた。文字の抜けも、ポートの付け直しも、ボードのリセットも無い。スケッチはスリープの間も動き続け、`SerialUSB`（bool）はその間`false`、起きると`true`に戻る。A156・N236、`HID`・`MIDIUSB`・`UsbDrive`、Windows・Linuxでは見ていない。
     試し方の注意: インターネット共有がオンのMacは、電源につないでいる間は本当にはスリープしない（`DarkWake`のまま）。電源とボードが同じハブを通っていると、電源を抜いたときにボードも外れる。電池のままハブを挿し直すと試せた
   - **残り**: 大きいスケッチと`UsbDrive`の場所の重なり（あとで、ユーザー判断）
