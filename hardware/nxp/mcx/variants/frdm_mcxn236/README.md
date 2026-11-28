# variants/frdm_mcxn236/

The board definition for FRDM-MCXN236 (Rev C): an MCXN236 (Cortex-M33,
150MHz, with FPU) with 1MB of flash. Its pins are in
[PIN_MAPPING_N236.md](../../../../../PIN_MAPPING_N236.md).

```
variants/frdm_mcxn236/
├── include/   the device, CMSIS and board-template headers, and the
│              headers of the SDK drivers that differ per chip
├── linker/
│   └── MCXN236.ld    linker script (memory map)
├── src/       pin_mux, clock_config, board, peripherals, device startup,
│              and the SDK drivers that differ per chip
└── svd/
    └── MCXN236.svd   register descriptions for the IDE debugger's
                      Cortex Peripherals view
```

## The board this core expects

- **R25 and R67 removed.** As shipped, `A1` (`P4_15`) and `A2` (`P4_16`) are
  also wired to the CAN transceiver's (TJA1057) `RXD` and `TXD`, and the
  transceiver, always powered and in normal mode, drives `A1`. Without them
  FlexCAN can't be used.
- `A3` (`P4_17`) is also the blue LED, which can't be cut off, so the core
  takes it as a digital pin: `analogRead(A3)` returns `-1`.
- SJ1 and SJ2 stay at 1-2, as shipped (`D10`/`D11` are `SPI`'s).

## Where the files come from

Every file in `include/`, `src/` and `svd/` is copied unchanged from
`SDK_2_16_000_FRDM-MCXN236.zip` (from SDK Builder). The shared drivers in
`cores/arduino/sdk/` are the same 2.16.000 release, byte for byte.

| File | Where in the zip |
|---|---|
| `MCXN236.h`, `MCXN236_features.h`, `fsl_device_registers.h`, `system_MCXN236.{h,c}` | `devices/MCXN236/` |
| `fsl_*.{h,c}` (but the three below) | `devices/MCXN236/drivers/` |
| `fsl_flash.{h,c}`, `fsl_flash_ffr.h`, `fsl_flexspi_nor_flash.h` | `devices/MCXN236/drivers/romapi/flash/` (the `.c` under `src/`) |
| `board`, `clock_config`, `peripherals`, `pin_mux` `.{h,c}` | `boards/frdmmcxn236/project_template/` |
| `startup_mcxn236.cpp` | `devices/MCXN236/mcuxpresso/` |
| `cmsis_*.h`, `core_cm33.h`, `mpu_armv8.h`, `tz_context.h` | `CMSIS/Core/Include/` |
| `svd/MCXN236.svd` | `devices/MCXN236/MCXN236.xml`, renamed (BSD-3-Clause, by `SDK_Device` in `SW-Content-Register.txt`) |

The board's template (`boards/frdmmcxn236/`) is used, not the device's
(`devices/MCXN236/project_template/`): it has the debug UART's pins
(`P1_8`/`P1_9`) and the LEDs.

How it differs from FRDM-MCXN947's variant:
- **`clock_config.c` and `pin_mux.c` are the SDK templates.**
  `BOARD_BootClockPLL150M()` doesn't attach the peripherals' clocks (as on
  FRDM-MCXN947), and `BOARD_InitBootPins()` sets up only PORT1's clock and
  the debug UART's two pins. `init_mcu()` in `cores/arduino/r01lib/mcu.cpp`
  does the rest.
- The `fsl_*` drivers are FRDM-MCXN947's byte for byte, but for
  `fsl_clock.{h,c}`, `fsl_reset.h` and `fsl_inputmux_connections.h`.
- It has one core, so there is no `boot_multicore_slave.c`.

## Linker script

The memory map is the SDK manifest's (`FRDM-MCXN236_manifest_v3_14.xml`):
`PROGRAM_FLASH0` and `PROGRAM_FLASH1`, 512KB each (1MB in a row), `SRAM`
224KB at `0x20000000`, `SRAMX` 96KB at `0x04000000`. The last 64KB of flash
(two 32KB sectors in the second bank) are left out for the `EEPROM`
library, as on FRDM-MCXN947. The sections are laid out as in FRDM-MCXA156's
script; the heap is 16KB and the stack 4KB.

## FlexComm2 is shared

`Serial1` (`D0`/`D1`, LPUART2) and `Wire1` (the MikroBus I2C, LPI2C2) are on
the same LP_FLEXCOMM2. The LPUART reaches `D0`/`D1` (`FC2_P3`/`FC2_P2`) only
with the FlexComm in its "LPI2C and LPUART" mode
(`LP_FLEXCOMM_PERIPH_LPI2CAndLPUART`), and the SDK's `LPUART_Init()`,
`LPI2C_MasterInit()` and `LPI2C_SlaveInit()` set the mode to their own
alone, while `LPUART_Deinit()` and `LPI2C_MasterDeinit()` reset the whole
FlexComm. So the core:
- calls `flexcomm_keep_shared()` (`mcu.h`) after each of the three inits, to
  put both modes back;
- on FC2, doesn't reset the FlexComm in `Serial`'s constructor, and doesn't
  call `LPUART_Deinit()` in `Serial::reinit()` or `LPI2C_MasterDeinit()` in
  `I2C`'s destructor (`LPUART_Init()` resets only the LPUART, and the
  destructor only the LPI2C's controller);
- takes the interrupt in `LP_FLEXCOMM2_IRQHandler()` (`Serial.cpp`), which
  gives the LPUART's part to `Serial1` and then calls the SDK's handler, for
  `Wire1`'s target mode.

The record of the port (what was checked on the board, and the bugs found
there) is in [docs/DEVELOPMENT_LOG.md](../../../../../docs/DEVELOPMENT_LOG.md).
