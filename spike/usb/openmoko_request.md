# Request for a USB PID from Openmoko (draft, not sent)

To be sent as a pull request to https://github.com/openmoko/openmoko-usb-oui, adding one line to
`usb_product_ids.psv` above the `insert next record here` line. Before sending: push the branch with the
copyright headers, replace `BRANCH` with its name, and look again at which number comes next. On 2026-12-20
the next free one was `0x61a9`, which five open requests ask for as well; the maintainer settles the number.

## Commit message and pull request text

    request: USB PID for mcx-arduino-core

    Name and description
      mcx-arduino-core - an Arduino core (board support package) for NXP's
      FRDM-MCX boards. Its SerialUSB gives a sketch a serial port on the
      microcontroller's own USB connector (CDC ACM), running on TinyUSB, on
      FRDM-MCXA153, FRDM-MCXA156, FRDM-MCXC444, FRDM-MCXN947 and
      FRDM-MCXN236.

    Licence
      MIT. Full text in LICENSE. This project's own source files of the
      core, the libraries and the tools carry a copyright notice and an
      SPDX-License-Identifier; the example sketches come under LICENSE.
      The third-party parts are the NXP MCUXpresso SDK's drivers
      (BSD-3-Clause), Arm's CMSIS-Core headers (Apache-2.0), TinyUSB (MIT) and
      lwIP (BSD-3-Clause). THIRD_PARTY_NOTICES.md says which files are which,
      and their full licence texts are in the repository.
      This is a firmware-only request. The boards are NXP's.

    Project
      https://github.com/teddokano/mcx-arduino-core
      SerialUSB is on a development branch until the PID is settled:
      https://github.com/teddokano/mcx-arduino-core/tree/BRANCH

    IDs requested
      One, for all boards. The product string names the board
      ("FRDM-MCXA153 SerialUSB").

      0x1d50 | 0x61a9 | mcx-arduino-core SerialUSB

## The line to add

    0x1d50 | 0x61a9 | [https://github.com/teddokano/mcx-arduino-core mcx-arduino-core SerialUSB - serial port of the Arduino core for NXP FRDM-MCX boards]
