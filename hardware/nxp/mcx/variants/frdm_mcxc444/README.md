# variants/frdm_mcxc444/

The board definition for FRDM-MCXC444: an MCXC444, a Kinetis Cortex-M0+
(48MHz, no FPU) with 256KB of flash and 32KB of RAM. Its peripherals differ
from the four MCX A/N boards'. Its pins are in
[PIN_MAPPING_C444.md](../../../../../PIN_MAPPING_C444.md).

```
variants/frdm_mcxc444/
├── include/   the device, CMSIS and board-template headers, and the
│              headers of this chip's SDK drivers
├── linker/
│   └── MCXC444.ld    linker script (memory map)
├── src/       pin_mux, clock_config, board, peripherals, device startup,
│              and this chip's SDK drivers
└── svd/
    └── MCXC444.svd   register descriptions for the IDE debugger's
                      Cortex Peripherals view
```

## Where the files come from

The files in `include/`, `src/` and `svd/` are copied from
`SDK_2_16_000_FRDM-MCXC444.zip`. Only `src/startup_mcxc444.cpp` is changed,
where marked `mcx-arduino-core:`: the flash configuration (below), and the
watchdog (COP), which it turns off itself unless the sketch uses it, noting
after a reset whether the watchdog made it.

| File | Where in the zip |
|---|---|
| `MCXC444.h`, `MCXC444_features.h`, `fsl_device_registers.h`, `system_MCXC444.{h,c}` | `devices/MCXC444/` |
| `startup_mcxc444.cpp` | `devices/MCXC444/mcuxpresso/` |
| `board.{h,c}`, `clock_config.{h,c}`, `pin_mux.{h,c}`, `peripherals.{h,c}` | `boards/frdmmcxc444/project_template/` |
| `core_cm0plus.h`, `cmsis_*.h`, `mpu_armv7.h` | `CMSIS/Core/Include/` |
| `fsl_clock`, `fsl_port`, `fsl_i2c`, `fsl_spi`, `fsl_lpuart`, `fsl_uart`, `fsl_adc16`, `fsl_tpm`, `fsl_smc`, `fsl_pit`, `fsl_flash`, `fsl_ftfx_*` | `devices/MCXC444/drivers/` |
| `MCXC444.svd` | `devices/MCXC444/MCXC444.xml`, renamed |

`fsl_common` and `fsl_gpio` are the same as the core's in
`cores/arduino/sdk/`, which are used.

### Flash configuration (FOPT)

The fourth word of `Flash_Config` in `startup_mcxc444.cpp` is `0xFFFF3BFE`,
not the SDK's `0xFFFF3FFE` (FOPT `0x3B`, not `0x3F`). That clears `NMI_DIS`,
so NMI is always off: `D4` (`PTA4`, `SW3`) is the NMI pin right after
reset, and a board started with it LOW stopped in the NMI handler. It is the
value r01lib's FRDM-MCXC444 template project uses. `FSEC` stays `0xFE`
(unsecured).

## Linker script

Based on FRDM-MCXA153's, with one SRAM (32KB from `0x1FFFE000`) and the
Kinetis flash configuration (`.FlashConfig`) at `0x400`. The last 8KB of the
256KB flash (from `0x3E000`: two halves of four 1KB sectors) are the
`EEPROM` library's, which leaves a sketch 248KB. The stack sits at the
bottom of RAM: the Cortex-M0+ has no stack limit register, and there an
overflow faults before it overwrites anything (see `start_mcu()` in
`cores/arduino/r01lib/mcu.cpp`).

## ADC reference

The ADC's reference is VALTH (VDDA). On this board VREFH's pin is cut off by
JP6, and with VREFH as the reference every input reads full scale (as the
board's `BOARD_ADC_USE_ALT_VREF` in `board.h` and the SDK's ADC16 example
have it).

To bring the board up, run
[`examples/Arduino_compatible_API/test_bringup_C444`](../../../../../examples/Arduino_compatible_API/test_bringup_C444)
first: with nothing wired, it checks what
[docs/advanced/porting_a_new_board.md](../../../../../docs/advanced/porting_a_new_board.md) brings
up, in that order, in one sketch.

The record of the port (what was checked on the board, and the bugs found
there) is in [docs/DEVELOPMENT_LOG.md](../../../../../docs/DEVELOPMENT_LOG.md).
