# first-board

STM32G431 development board with USB-C and an SHT40 temperature and humidity sensor.
4 layers, 50 × 50 mm, designed in KiCad 10 and assembled by JLCPCB.

<p>
  <img src="docs/images/board.jpg" width="49%" alt="first-board v1.0, powered">
  <img src="docs/images/render-3d.png" width="49%" alt="first-board v1.0, 3D render">
</p>

Revision 1.0 is built and working. See the [bring-up report](docs/bring-up.md).

## Overview

- STM32G431CBT6, 12 MHz crystal, 144 MHz system clock
- USB-C (USB 2.0 full speed) with ESD protection, powered from USB
- SHT40 sensor on I²C
- SWD header, 8-pin expansion header, 3 LEDs, 3 buttons

## Contents

| | |
|---|---|
| [`docs/SPEC.md`](docs/SPEC.md) | Hardware specification |
| [`docs/first-board.pdf`](docs/first-board.pdf) | Schematic |
| [`docs/bring-up.md`](docs/bring-up.md) | Bring-up report |
| `hardware/` | KiCad project |
| `manufacturing/` | Gerbers, BOM and CPL as sent to JLCPCB |
| [`firmware/`](firmware) | Bring-up firmware and a prebuilt `.hex` |
| `tools/` | Serial terminal for Windows |

## Quick start

1. Hold BOOT, press and release RST, then release BOOT. The board appears as a USB DFU device.
2. Flash `firmware/release/first-board-fw.hex` with STM32CubeProgrammer (USB mode), then press RST.
3. Run `tools/first-board-terminal.bat` to see the startup report and one sensor reading per second.
