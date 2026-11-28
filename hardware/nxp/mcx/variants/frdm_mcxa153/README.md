# variants/frdm_mcxa153/

The board definition for FRDM-MCXA153: an MCXA153 (Cortex-M33, 96MHz, no
FPU) with 128KB of flash and 24KB of RAM. Its pins are in
[PIN_MAPPING_A153.md](../../../../../PIN_MAPPING_A153.md).

```
variants/frdm_mcxa153/
├── include/   board-specific headers
├── linker/
│   └── MCXA153.ld    linker script (memory map)
├── src/       board-specific source: pin_mux, clock_config, board, device
│              startup, and the SDK drivers that differ per chip
└── svd/
    └── MCXA153.svd   register descriptions for the IDE debugger's
                      Cortex Peripherals view
```

## Notes

- `clock_config.c` and `pin_mux.c` were made with MCUXpresso Config Tools:
  `BOARD_BootClockFRO96M()` feeds the LPI2C, LPSPI, LPUART and I3C0 from
  `FRO_HF_DIV`, and `BOARD_InitPins()` handles every port's clock and reset.
  FRDM-MCXA156's variant uses the SDK templates instead, and does the rest
  in `init_mcu()`.
- The top 16KB of flash is left out of the linker script's flash for the
  `EEPROM` library, which leaves a sketch 112KB. **Tools → EEPROM → None**
  gives the sketch all 128KB.
- The chip has one LPI2C (`Wire`), so the MikroBus I2C is the same bus by
  other pins, and its one free LPUART is `Serial1`'s, so the MikroBus UART
  is the same port: neither has an instance of its own. `SPI1` (the MikroBus
  SPI) is on `LPSPI0`, which `SPI` doesn't use.
- `Wire1` is the I3C bus to the on-board P3T1755, run in I2C mode.

The record of the port (what was checked on the board, and the bugs found
there) is in [docs/DEVELOPMENT_LOG.md](../../../../../docs/DEVELOPMENT_LOG.md).
