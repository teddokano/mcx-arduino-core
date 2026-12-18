# USB trial (not for release)

USB CDC on FRDM-MCXA153's own USB connector (J8), on two stacks behind the
same class, to choose between them. The background and the results are in
`docs/dev_notes/usb_study.md`. TinyUSB was chosen, and the core now has its
own `SerialUSB`. With that core `usb_echo` uses it, and needs no `--library`
(the two trial libraries no longer build against it: same names).

| Folder | What it is |
|---|---|
| `UsbSpikeSdk` | MCUXpresso SDK 2.16.000's USB device stack (`khci`, BSD-3-Clause) |
| `UsbSpikeTiny` | TinyUSB 0.21.0 (`ci_fs`, MIT) |
| `usb_echo` | the sketch, the same for both |
| `host_test.py` | the PC side: echo, speed, clock error, reopening the port |
| `block_test.py` | 80 echoes of 32 KB, byte by byte and in blocks, for the odd wrong byte |
| `usb_stall`, `stall_test.py` | the PC not listening, late, or the port closed (the core's `SerialUSB` only) |
| `probe_clock.py` | sends the sketch's one-letter commands (trim history, unplugging, cost per call) |

```
arduino-cli compile --fqbn nxp:mcx:frdm_mcxa153 --library UsbSpikeSdk --build-path <dir> usb_echo
arduino-cli upload --fqbn nxp:mcx:frdm_mcxa153 -p <MCU-Link port> --input-dir <dir> usb_echo
./host_test.py <J8's port>
```

Both cables are needed: the MCU-Link's to upload, J8's to test. The USB IDs
are the SDK example's (`0x1FC9`/`0x0094`), for trials only.
