# variants/frdm_mcxa156/

The board definition for FRDM-MCXA156: an MCXA156 (Cortex-M33, 96MHz, with
FPU) with 1MB of flash and 120KB of RAM. Its pins are in
[PIN_MAPPING_A156.md](../../../../../PIN_MAPPING_A156.md).

```
variants/frdm_mcxa156/
├── include/   the device, CMSIS and board-template headers, and the
│              headers of the SDK drivers that differ per chip
├── linker/
│   └── MCXA156.ld    linker script (memory map)
├── src/       pin_mux, clock_config, board, peripherals, device startup,
│              and the SDK drivers that differ per chip
└── svd/
    └── MCXA156.svd   register descriptions for the IDE debugger's
                      Cortex Peripherals view
```

## The board this core expects

- **R59 and R60 moved to their 2-3 position** (1-2 as shipped). Then `D10`
  is `P2_6` (`LPSPI1_PCS1`) and `D11` is `P2_13` (`LPSPI1_SDO`), and `SPI`
  reaches `D10`-`D13`. On an unmodified board, `D10`/`D11` are `P3_13`/`P3_15`
  (PWM outputs; `P3_13` is also the green LED).
- **R75 and R76 removed.** As shipped, `A4` (`P1_12`) and `A5` (`P1_13`) are
  also wired to the CAN transceiver (TJA1057), which drives `A4`.

## Where the files come from

Every file in `include/`, `src/` and `svd/` is copied unchanged from
`SDK_2_16_000_FRDM-MCXA156.zip` (from SDK Builder). The shared drivers in
`cores/arduino/sdk/` are the same 2.16.000 release, byte for byte.

| File | Where in the zip |
|---|---|
| `MCXA156.h`, `MCXA156_features.h`, `fsl_device_registers.h`, `system_MCXA156.{h,c}` | `devices/MCXA156/` |
| `fsl_*.{h,c}` | `devices/MCXA156/drivers/` |
| `board`, `clock_config`, `peripherals`, `pin_mux` `.{h,c}` | `devices/MCXA156/project_template/` |
| `startup_mcxa156.cpp` | `devices/MCXA156/mcuxpresso/` |
| `cmsis_*.h`, `core_cm33.h`, `mpu_armv8.h`, `tz_context.h` | `CMSIS/Core/Include/` |
| `svd/MCXA156.svd` | `devices/MCXA156/MCXA156.xml`, renamed (BSD-3-Clause, by `SDK_Device` in `SW-Content-Register.txt`) |

How it differs from FRDM-MCXA153's variant:
- **`clock_config.c` and `pin_mux.c` are the SDK templates.** They don't
  attach the peripherals' clocks, and `BOARD_InitPins()` sets up only PORT0
  and the debug UART's pins; `init_mcu()` in `cores/arduino/r01lib/mcu.cpp`
  does the rest. The resulting clocks match FRDM-MCXA153's: `Wire`, `Wire1`,
  `SPI` and `SPI1` run from `FRO_HF_DIV` (96MHz).
- **`fsl_lpadc` and `fsl_ctimer` are the 2.16.000 ones** (`fsl_lpadc`
  2.8.4, as on FRDM-MCXN947), where FRDM-MCXA153 has newer ones.
- **It has an FPU** (`-mfpu=fpv5-sp-d16 -mfloat-abi=hard`, as the SDK's
  projects build).

## Linker script

The memory map is the SDK manifest's (`FRDM-MCXA156_manifest_v3_14.xml`):
`PROGRAM_FLASH` 1MB, `SRAM` 120KB at `0x20000000`, `SRAMX` 12KB at
`0x04000000`. The last 16KB of flash (two 8KB sectors) are left out of
`PROGRAM_FLASH` for the `EEPROM` library. The sections are laid out as in
FRDM-MCXA153's script, without the ones for its `SRAMX1`. The heap (16KB)
and stack (4KB) are as on FRDM-MCXN947.

## Input buffers

After reset, almost every pin's input buffer (`PCR.IBE`) is off: all but
`P0_6` (SW3) and `P0_2`, which `pin_mux.c` sets up for the debug UART.
Left that way, `digitalRead()` always reads 0 and `Wire` stops at its first
transfer (the LPI2C can't see SCL go high). `DigitalInOut` in
`cores/arduino/r01lib/io.cpp` turns it on, in its constructor and in
`pin_mux()`.

The record of the port (what was checked on the board, and the bugs found
there) is in [docs/DEVELOPMENT_LOG.md](../../../../../docs/DEVELOPMENT_LOG.md).
