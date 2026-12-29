# Where to find what

[日本語](README.ja.md)

New here? The first table is all you need. The rest can wait until you look for it.

## 🌱 Beginners: [`beginner/`](beginner)

| | |
|---|---|
| [MCX Playground](https://teddokano.github.io/mcx-arduino-core/play/?lang=en) | Try it in the browser, without a board |
| Videos | [Introduction](https://youtu.be/8sRKxRNXJhk) (1 minute), [getting started](https://youtu.be/LaySKRQh7mo) (6 minutes), [nine sketches](https://youtu.be/AUmUq4kav94) (3 minutes) |
| [Your first code](beginner/first_code.md) | How to read and write a sketch |
| [Choosing a board and parts, and wiring them](beginner/parts_and_wiring.md) | What to buy, how a breadboard works, a first LED |
| [Tutorial](../TUTORIAL.md) | From installing to the first sketches on a real board |
| [Small projects](beginner/projects.md) | Five things to make, step by step |

## 🔧 Everyday use

| | |
|---|---|
| [More sketches](more_sketches.md) | One sketch for each feature, with the wiring |
| [USB guide](usb_guide.md) | A keyboard, a MIDI device, a USB drive. More on the drive in the [UsbDrive guide](usb_drive_guide.md) |
| [Bundled libraries](bundled_libraries.md) | Servos, timers, `EEPROM` and more |
| [Coming from Arduino UNO](coming_from_uno.md) | What is different |
| [Troubleshooting](troubleshooting.md) | What to do, by what you see |

What each function supports is in [API_COMPATIBILITY.md](../API_COMPATIBILITY.md), and the classes are in the
[API reference](https://teddokano.github.io/mcx-arduino-core/api/).

## 🚀 Past the standard Arduino API: [`advanced/`](advanced)

| | |
|---|---|
| [Calling the MCUXpresso SDK directly](advanced/advanced_sdk_tuning.md) | Set up a peripheral by hand |
| [Native I3C via r01lib](advanced/advanced_r01lib_i3c.md) | Talk to I3C sensors |
| [Debugging pin ownership](advanced/mcxpinstate_guide.md) | See which peripheral holds each pin |
| [Porting a new board](advanced/porting_a_new_board.md) | Add another FRDM-MCX board to this core |

## 📁 The other files

These are for developing the core. You don't need them to use it.

- [`dev_notes/`](dev_notes) and [DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md): notes and records, in Japanese
- [Let the Elves See the Shoes](let_the_elves_see_the_shoes.md): an article on developing it with a coding agent
- [`play/`](play), `api/`, `img/`, `llms.txt`, `midi_check.html`: what the web pages are made of
