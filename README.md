# first-board

STM32G431 development board with USB-C and an SHT40 temperature and humidity sensor.
4 layers, 50 × 50 mm. Designed in KiCad 10, manufactured and assembled by JLCPCB.

<p>
  <img src="docs/images/board.jpg" width="49%" alt="first-board v1.0, powered">
  <img src="docs/images/render-3d.png" width="49%" alt="first-board v1.0, 3D render">
</p>

## Status

Revision 1.0 is manufactured and brought up. Power, USB programming (DFU), USB serial (CDC), the 12 MHz crystal and the I²C sensor were all verified on the first revision. Measured results are in the [specification, section 12](docs/SPEC.md#12-bring-up-results-v10).

## Specifications

| | |
|---|---|
| MCU | STM32G431CBT6, Cortex-M4F, 128 KB flash, 32 KB SRAM |
| Clock | 12 MHz crystal, 144 MHz system clock |
| Power | 5 V from USB-C, 3.3 V LDO (AP2112K-3.3) |
| USB | USB 2.0 full speed device, ESD protection (USBLC6-2SC6) |
| Sensor | Sensirion SHT40, I²C |
| Headers | 6-pin SWD, 8-pin expansion (PA2–PA7: USART2 / SPI1) |
| User I/O | 3 LEDs, 3 buttons (BOOT, RST, USER) |
| PCB | 4 layers, 1.6 mm, 4 × M3 mounting holes |

## Documentation

| Document | Contents |
|---|---|
| [Specification](docs/SPEC.md) | Power, clocks, pin assignment, interfaces, PCB stackup and layout, bring-up results |
| [Schematic (PDF)](docs/first-board.pdf) | Full schematic |
| [Bring-up procedure](docs/bring-up.md) | Power-on checks, step by step |
| [Firmware](firmware/README.md) | Bring-up firmware: build and flash instructions |

## Repository layout

| Path | Contents |
|---|---|
| `hardware/` | KiCad project, project footprint library, STM32CubeMX pin plan (`.ioc`) |
| `manufacturing/` | Files sent to JLCPCB: Gerbers and drill files, BOM, CPL |
| `firmware/` | Bring-up firmware source and a prebuilt `.hex` |
| `tools/` | Serial terminal for Windows |
| `docs/` | Specification, schematic, bring-up procedure, images |

## Quick start

1. Hold **BOOT**, press and release **RST**, then release **BOOT**. The board appears as a USB DFU device.
2. Flash `firmware/release/first-board-fw.hex` with STM32CubeProgrammer (USB mode), then press **RST**.
3. Run `tools/first-board-terminal.bat`. It finds the board, prints the startup report and shows one reading per second.

<img src="docs/images/terminal.png" width="70%" alt="Startup report and sensor readings">

## Sensor response

Temperature and humidity streamed from the board over USB while breathing on the sensor.

<img src="docs/images/breath-test.png" width="60%" alt="SHT40 response to one breath">

## Author

Yogev Raz, Electrical Engineering student, Bar-Ilan University.
