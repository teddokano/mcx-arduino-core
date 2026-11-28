# variants/frdm_mcxn947/

The board definition for FRDM-MCXN947: an MCXN947 (Cortex-M33, 150MHz, with
FPU). Its pins are in
[PIN_MAPPING_N947.md](../../../../../PIN_MAPPING_N947.md).

```
variants/frdm_mcxn947/
├── include/   board-specific headers
├── linker/
│   └── MCXN947.ld    linker script (memory map), written by hand from
│                     FRDM-MCXA153's section layout
├── src/       board-specific source: pin_mux, clock_config, board, device
│              startup, and the SDK drivers that differ per chip
└── svd/
    └── MCXN947_cm33_core0.svd   register descriptions for the IDE
                                 debugger's Cortex Peripherals view
```

## Notes

- **`Wire1` is I3C1**, to the on-board P3T1755, run in I2C mode, on
  `MB_RX`/`MB_TX` (`P1_16`/`P1_17`). `TwoWire::begin()` sends one I3C
  RSTDAA before it switches the bus to I2C mode (on this chip only): without
  a real I3C transfer first, every I2C read NAKs at the address. The I3C
  constructor turns on the two pins' input buffers, which `pin_mux.c`
  doesn't.
- **`MB_RX`/`MB_TX` are three things, one at a time**: `Wire1` (I3C1),
  `Serial1` (FlexComm5, LPUART5) and GPIO. `pinMode()` always puts a pin
  back to GPIO (ALT0), whatever used it before.
- **No `Serial1` on `D0`/`D1`**: those pins reach only FlexComm2, which is
  `Wire`'s LPI2C2, and a FlexComm runs one mode at a time.
- **`Wire2`** is the MikroBus I2C (FlexComm3, LPI2C3), a controller only:
  as a target it never sees its address. **`SPI1`** is the MikroBus SPI
  (FlexComm6, LPSPI6).
- **`PWM0`-`PWM5` are FlexPWM1** on `P2_2`-`P2_7` (ALT5), numbered as the
  board's silkscreen numbers them, not in pin order. The SDK's `PWM0`/`PWM1`
  instance macros are `#undef`ed in `io.h` to free the names, and `PwmOut`
  keeps FlexPWM1's address as `FLEXPWM1` before that.
- **`analogRead()`**: `A0`/`A1` aren't wired to an ADC channel. `A2`-`A5`
  share ADC0's channels 14 and 15, on the A and B sides, and the VREF block
  has to be started before the LPADC.
- **`D10` is also the green LED (`LEDG`) and `SPI`'s chip select.**
- The top 64KB of flash (the end of the second bank) is the `EEPROM`
  library's.

The record of the port (what was checked on the board, and the bugs found
there) is in [docs/DEVELOPMENT_LOG.md](../../../../../docs/DEVELOPMENT_LOG.md).
