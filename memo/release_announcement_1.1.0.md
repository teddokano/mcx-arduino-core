# 1.1.0の告知文の下書き（2026-12-27。どこにも出していない）

- 出すのはリリースのあと。投稿の前に、`CHANGELOG.md`の確定した内容と突き合わせる
- **USBの番号が決まり、USB入りで出すことが前提**。外して出すときは、USBの文を消す（[usb_number_fallback.md](usb_number_fallback.md)）
- GitHub Releaseのノートは、`CHANGELOG.md`の1.1.0の節をそのまま使うので、ここには書かない

## X（日本語）

> mcx-arduino-core 1.1.0を公開しました。NXPのFRDM-MCXボードをArduino IDEで使うためのパッケージです。
>
> ・ボード自身のUSBが使えます（シリアル、キーボード、マウス、MIDI、USBドライブ）
> ・analogWrite()が全部のデジタルピンで動きます
> ・SoftwareSerialとOneWireが付属
>
> https://github.com/teddokano/mcx-arduino-core

続き（返信で）:

> EEPROMに書いたあと、リセットするまでスケッチが遅くなる不具合も直しました（MCXC444以外の4ボード）。EEPROMを使っている方は更新をおすすめします。

## X（英語）

> mcx-arduino-core 1.1.0 is out: Arduino IDE support for NXP's FRDM-MCX boards.
>
> - The MCU's own USB: serial, keyboard, mouse, MIDI, USB drive
> - analogWrite() on every digital pin
> - SoftwareSerial and OneWire included
>
> https://github.com/teddokano/mcx-arduino-core

## フォーラム（英語）

件名: `mcx-arduino-core 1.1.0: USB, PWM on every pin, and more libraries for FRDM-MCX boards`

> Version 1.1.0 of mcx-arduino-core, the Arduino IDE board package for FRDM-MCXA153, FRDM-MCXA156, FRDM-MCXN947, FRDM-MCXN236 and FRDM-MCXC444, is out.
>
> **New**
> - The MCU's own USB connector works on all five boards: a second serial port (`SerialUSB`), a keyboard and mouse (with Arduino's `Keyboard` and `Mouse` libraries), a MIDI device (`MIDIUSB`), and a USB drive that shows the sketch's files (`UsbDrive`; FRDM-MCXA153 needs an SD card for it)
> - `analogWrite()` gives PWM on every digital pin
> - `SoftwareSerial` and `OneWire` come with the package
> - More libraries build unchanged, among them LoRa, TFT_eSPI, GxEPD2 and Adafruit's ILI9341 and ST7735/ST7789
>
> **Fixed**
> - After any `EEPROM` write, the sketch ran 3.8 to 6.5 times slower until the next reset (all boards but FRDM-MCXC444). If you use `EEPROM`, please update
> - On Windows, sketches did not build or upload when the user's folder has a space in its name
>
> **One thing to check in your own sketches**: a global variable named like a binary constant (`B0`, `B1`, `B101`, ...) needs another name now, as on an UNO.
>
> To update: **Tools > Board > Boards Manager**, search for "NXP FRDM MCX", and choose 1.1.0.
> New here? The tutorial needs only a board and a USB cable: https://github.com/teddokano/mcx-arduino-core/blob/main/TUTORIAL.md
>
> Full list of changes: https://github.com/teddokano/mcx-arduino-core/blob/main/CHANGELOG.md
>
> Questions and reports are welcome here or as a GitHub issue. The sketch **File > Examples > mcxBoardCheck > BoardCheck** prints what is useful to paste.
