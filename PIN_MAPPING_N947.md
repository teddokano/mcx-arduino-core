# Pin Mapping — FRDM-MCXN947

Arduino pin names are defined in
[`hardware/nxp/mcx/cores/arduino/r01lib/io.h`](hardware/nxp/mcx/cores/arduino/r01lib/io.h),
which maps each one (`D0`-`D13`, `D18`/`D19`, `A0`-`A5`, `PWM0`-`PWM5`) to its
physical MCU port pin. The board's own
[`variants/frdm_mcxn947/README.md`](hardware/nxp/mcx/variants/frdm_mcxn947/README.md)
has notes on how its peripherals are wired up (the I3C bus, and the pins
three peripherals share).

![pins-FRDM-MCXN947](img/pins-FRDM-MCXN947.png)  
*FRDM-MCXN947 Arduino shield and MikroBus socket pins*

| Arduino pin | MCU pin | Notes |
|---|---|---|
| `D0` | `P4_3` | not `Serial1` (see the `Serial1` note below — it's on the MikroBus header instead) |
| `D1` | `P4_2` | not `Serial1` (see the `Serial1` note below — it's on the MikroBus header instead) |
| `D2` | `P0_29` | |
| `D3` | `P1_23` | |
| `D4` | `P0_30` | |
| `D5` | `P1_21` | also wired to the Ethernet PHY's MDIO through R166 (see Ethernet below) |
| `D6` | `P1_2` | on-board Blue LED (`LEDB`) |
| `D7` | `P0_31` | |
| `D8` | `P0_28` | |
| `D9` | `P0_10` | on-board Red LED (`LEDR`) |
| `D10` | `P0_27` | on-board Green LED (`LEDG`); also `SPI` CS |
| `D11` | `P0_24` | `SPI` MOSI |
| `D12` | `P0_26` | `SPI` MISO |
| `D13` | `P0_25` | `SPI` SCLK |
| `D18` | `P4_0` | `Wire` (I2C) SDA |
| `D19` | `P4_1` | `Wire` (I2C) SCL |
| `A0`, `A1` | — | **not available** — not wired to an ADC channel on this board |
| `A2`-`A5` | `P0_14`, `P0_22`, `P0_15`, `P0_23` | `analogRead` (LPADC/ADC0), 10bit; no I2C on `A4`/`A5` (`Wire.setPins(A4, A5)` returns `false`) |

`analogWrite` pins (FlexPWM1, not FlexPWM0 — see note below):

| Arduino pin | MCU pin | Submodule | Channel |
|---|---|---|---|
| `PWM0` | `P2_3` | sm2 | B |
| `PWM1` | `P2_2` | sm2 | A |
| `PWM2` | `P2_5` | sm1 | B |
| `PWM3` | `P2_4` | sm1 | A |
| `PWM4` | `P2_7` | sm0 | B |
| `PWM5` | `P2_6` | sm0 | A |

> **Note on `PWM0`-`PWM5`**: these are on the "Arduino Shield Compatible
> Headers" sheet's dedicated PWM row (`P2_2`-`P2_7`, shared with header `J12`/
> `J3`), not the `D0`-`D19` pins, and not physically sequential — the
> assignment above matches the "PWM0"-"PWM5" silkscreen labels printed
> directly on that header in the schematic. This chip's SDK already uses the
> bare `PWM0`/`PWM1` identifiers for the FlexPWM peripheral instances
> themselves, so `io.h` explicitly reclaims those two names (`#undef`)
> before redefining them as pin numbers.
>
> **PWM on the other pins**: `analogWrite` works on every digital pin (since
> 1.1.0). On those not listed with it here a timer interrupt makes the PWM,
> always at 1kHz.

> **PWM frequency**: `analogWriteFrequency(pin, hz)` sets a pin's PWM
> frequency (non-standard extension, not part of the official Arduino API —
> modeled on Teensy's function of the same name). Because two channels
> share one submodule's period register (see the Submodule column above —
> `PWM0`/`PWM1`, `PWM2`/`PWM3`, `PWM4`/`PWM5` are each a pair), changing one
> pin's frequency changes its paired pin's frequency too.
>
> The paired pin keeps its pulse width, cut short if it no
> longer fits the new period; `analogWrite()` on either pin then sets its
> duty at the shared frequency. A pin's first `analogWrite()` joins its pair
> at the frequency the pair is already running at. (Before 0.9.0,
> `analogWrite()` on the paired pin put its own earlier frequency back and
> left the other pin's duty wrong.)

Other named pins/peripherals:

| Name | MCU pin(s) | Used by |
|---|---|---|
| `USBTX` / `USBRX` | `P1_9` / `P1_8` | `Serial` (USB-bridged UART) |
| — | `USB1_DP` / `USB1_DM` | `SerialUSB`, on the MCU USB connector (J11); no Arduino pin |
| `I3C_SDA` / `I3C_SCL` (`MB_RX` / `MB_TX`) | `P1_16` / `P1_17` | `Wire1` (I3C, I2C mode) — on-board P3T1755 temperature sensor |
| `SW2` / `SW3` | `A5` (`P0_23`) / `P0_6` | on-board push buttons — note `SW2` shares its pin with `A5` |

MikroBus header pins (connector `J5`/`J6`) — plain `digitalWrite`/`digitalRead`
GPIO on all of these (verified on real hardware), plus dedicated I2C/SPI
peripheral instances on the SPI/I2C rows (see below the table):

| Name | MCU pin | Notes |
|---|---|---|
| `MB_AN` | — | **not available** — `DISABLED_PIN` on this board |
| `MB_RST` | `P1_3` | |
| `MB_CS` | `P3_23` | `SPI1` (MikroBus SPI) CS |
| `MB_SCK` | `P3_21` | `SPI1` SCK |
| `MB_MISO` | `P3_22` | `SPI1` MISO |
| `MB_MOSI` | `P3_20` | `SPI1` MOSI |
| `MB_PWM` | `P3_19` | |
| `MB_INT` | `P5_7` | |
| `MB_RX` | `P1_16` | `Wire1` (same pin as I3C_SDA); also `Serial1` RX — see below |
| `MB_TX` | `P1_17` | `Wire1` (same pin as I3C_SCL); also `Serial1` TX — see below |
| `MB_SCL` | `P1_1` | `Wire2` (MikroBus I2C) SCL |
| `MB_SDA` | `P1_0` | `Wire2` SDA |

> **`Wire2`** is a plain I2C instance on `MB_SDA`/`MB_SCL`, backed by its own
> peripheral (`LPI2C3`/FlexComm3) independent of `Wire` (FlexComm2) and
> `Wire1` (I3C) — all three can be used in the same sketch. Verified on real
> hardware with `test_Wire2_MikroBus_N947` (bus scan), and in 0.7.0 as a
> controller jumpered to `Wire` (writes, reads and a scan). `setWireTimeout()`
> works on it as on `Wire`. It can't be an I2C target: LPI2C3 never sees the
> bus as one, for a reason not found, so `Wire2.begin(address)` stops the
> sketch with a message saying so.
>
> **`SPI1`** is a plain SPI instance on `MB_MOSI`/`MB_MISO`/`MB_SCK`/`MB_CS`,
> backed by its own peripheral (`LPSPI6`/FlexComm6) independent of `SPI`
> (FlexComm1). Verified on real hardware with `test_SPI1_MikroBus`
> (MOSI-MISO loopback, logic analyzer + Serial both confirmed OK).

> **Note on `Wire1`/`Serial1`**: `MB_RX`/`MB_TX` (`P1_16`/`P1_17`) are shared
> by three functions — `Wire1` (I3C-in-I2C-mode, same design as A153's
> `Wire1` but on different physical pins — see
> [PIN_MAPPING_A153.md](PIN_MAPPING_A153.md)'s note), plain GPIO, and
> `Serial1` (hardware UART, `LPUART5`/FlexComm5 — a FlexComm instance
> nothing else on this board claims, unlike the D0/D1 case below). Only one
> function is active at a time on the two physical pins, but all three
> switch cleanly between each other: `pinMode()` explicitly reclaims ALT0
> (GPIO) on every call, and `Wire1.begin()`/`Serial1.begin()` each
> explicitly set their own ALT — confirmed on real hardware by running
> `onboard_temperature_sensor` (I3C) → `test_digitalWrite_mikrobus_pins`
> (GPIO) → `test_Serial1_MikroBus_N947` (UART loopback) back to back.

> **`Serial1` is NOT available on `D0`/`D1`.** Their only UART-capable
> peripheral (FlexComm2) is the same instance `Wire` already uses for I2C — a
> FlexComm can only be one peripheral mode at a time, so the two can't
> coexist in one sketch. Referencing `Serial1` uses the MikroBus header
> instead (see above), not D0/D1.

## Ethernet

The on-board Ethernet (the chip's ENET and a LAN8741A PHY, RJ45 `J16`) is
used through the bundled `MCXEthernet` library
([its README](hardware/nxp/mcx/libraries/MCXEthernet/README.md)). The PHY
is wired in RMII on these pins, which the library sets up in `begin()`:

| Signal | MCU pin |
|---|---|
| `ENET_TXCLK` (50MHz reference from the board's oscillator `Y3`) | `P1_4` |
| `ENET_TXEN`, `ENET_TXD0`, `ENET_TXD1` | `P1_5`, `P1_6`, `P1_7` |
| `ENET_RXDV`, `ENET_RXD0`, `ENET_RXD1` | `P1_13`, `P1_14`, `P1_15` |
| `ENET_MDC` | `P1_20` |
| `ENET_MDIO` | `P1_21` (`D5`) |

None of these is an Arduino pin except `P1_21`: in the schematic, `D5` and
the PHY's MDIO are one net through the 0Ω R166, and MDIO is pulled up to the
PHY's I/O supply by R155 (1.5kΩ). R166 is fitted (on the board checked, `D5`
reads HIGH with `INPUT_PULLDOWN`, held up by R155), so `D5` can't be used while
Ethernet is, and carries that 1.5kΩ pull-up even when Ethernet isn't used.

See [PIN_MAPPING_A153.md](PIN_MAPPING_A153.md),
[PIN_MAPPING_A156.md](PIN_MAPPING_A156.md),
[PIN_MAPPING_N236.md](PIN_MAPPING_N236.md) and
[PIN_MAPPING_C444.md](PIN_MAPPING_C444.md) for the other boards.
