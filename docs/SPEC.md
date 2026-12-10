# first-board v1.0: Hardware Specification

Revision 1.0, December 2026. Manufactured and brought up.

## 1. Overview

A 50 × 50 mm, 4-layer development board based on the STM32G431CBT6. It is powered from USB-C, works as a USB full-speed device, and reads an SHT40 temperature and humidity sensor over I²C. Firmware can be loaded over USB with the STM32 ROM bootloader (DFU) or through the SWD header.

![first-board, 3D render](images/render-3d.png)

## 2. Key specifications

| | |
|---|---|
| MCU | STM32G431CBT6, Cortex-M4F, 128 KB flash, 32 KB SRAM, LQFP-48 |
| Clock | 12 MHz crystal, 144 MHz system clock |
| Power | 5 V from USB-C, 3.3 V from an AP2112K-3.3 LDO (600 mA) |
| USB | USB 2.0 full speed, device, USBLC6-2SC6 ESD protection |
| Sensor | SHT40, I²C address 0x44 |
| Headers | 6-pin SWD, 8-pin expansion |
| User I/O | 3 LEDs (PWR, STAT, ERR), 3 buttons (BOOT, RST, USER) |
| Test points | 5V, GND, 3V3 |
| PCB | 4 layers, 1.6 mm, 50 × 50 mm, 4 × M3 holes |

## 3. Block diagram

```mermaid
flowchart LR
    J1["USB-C"] -- "5 V" --> U1["LDO 3.3 V"]
    J1 -- "D+ / D−" --> U2["ESD"]
    U2 --> U3["STM32G431"]
    U1 -- "3.3 V" --> U3
    Y1["12 MHz crystal"] --- U3
    U3 -- "I²C" --- U4["SHT40"]
    U3 --- J2["SWD"]
    U3 --- J3["Expansion"]
    U3 --- IO["LEDs, buttons"]
```

## 4. Power

- 5 V from USB VBUS to the AP2112K-3.3 LDO (U1).
- 1 µF at the LDO input; 1 µF and 4.7 µF on the 3.3 V rail.
- 100 nF at each MCU supply pin and at the sensor.
- PWR LED on the 3.3 V rail.
- Expected load is below 100 mA.

## 5. Clocks

| Stage | Setting | Frequency |
|---|---|---|
| HSE | 12 MHz crystal, CL = 20 pF | 12 MHz |
| PLL | /M = 3, ×N = 72 | 288 MHz VCO |
| SYSCLK | /R = 2 | 144 MHz |
| USB | /Q = 6 | 48 MHz |

Crystal load capacitors, with about 10 pF of stray capacitance: `C = 2 × (20 − 10) = 20 pF`, so 22 pF was used.
Oscillation margin per AN2867: `gm_crit = 1.05 mA/V`, below the MCU limit of 1.5 mA/V.

## 6. Pin assignment

| Pin | Port | Function |
|---|---|---|
| 5, 6 | PF0, PF1 | 12 MHz crystal |
| 7 | PG10 | NRST |
| 8 | PA0 | USER button |
| 10–15 | PA2–PA7 | Expansion header (USART2 on PA2/PA3, SPI1 on PA4–PA7) |
| 16 | PB0 | STAT LED |
| 17 | PB1 | ERR LED |
| 33, 34 | PA11, PA12 | USB D−, D+ |
| 37, 38 | PA13, PA14 | SWDIO, SWCLK |
| 39 | PA15 | I2C1 SCL |
| 40 | PB3 | SWO |
| 44 | PB7 | I2C1 SDA |
| 45 | PB8 | BOOT0 |

## 7. Interfaces and connectors

**USB.** USB-C receptacle, D+/D− through USBLC6-2SC6 to PA11/PA12. 5.1 kΩ pull-downs on CC1 and CC2.

**I²C.** I2C1 at 100 kHz, 10 kΩ pull-ups to 3.3 V.

**SWD header (J2)**, 1 × 6, 2.54 mm:

| 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|
| 3V3 | SWCLK | GND | SWDIO | NRST | SWO |

**Expansion header (J3)**, 1 × 8, 2.54 mm:

| 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|
| 3V3 | GND | PA2 | PA3 | PA4 | PA5 | PA6 | PA7 |

## 8. LEDs, buttons and boot

| | Connection |
|---|---|
| PWR LED (green) | 3.3 V rail |
| STAT LED (green) | PB0, active high |
| ERR LED (red) | PB1, active high |
| BOOT | BOOT0 to 3.3 V, 10 kΩ pull-down |
| RST | NRST to GND |
| USER | PA0 to GND, internal pull-up |

To enter the USB bootloader: hold BOOT, press and release RST, release BOOT.

## 9. PCB

| Layer | Use |
|---|---|
| F.Cu | Components and signals |
| In1.Cu | GND plane |
| In2.Cu | 3.3 V plane |
| B.Cu | Signals |

- The USB pair runs over a continuous ground plane with no vias.
- The sensor sits in a corner, separated from the rest of the board by an L-shaped slot, with no inner-layer copper under it.
- The layout was designed for JLCPCB stackup JLC04161H-3313 (USB pair ≈ 90 Ω). The boards were ordered with the default stackup (≈ 110 Ω), which is acceptable for full-speed USB at this length.

## 10. Bring-up results

Measured on 10 Dec 2026.

| Check | Result |
|---|---|
| 3V3 to GND, unpowered | 1.42 MΩ |
| 5V to GND, unpowered | > 2 MΩ |
| 5V / 3V3 | 5.03 V / 3.29 V |
| Supply current, blank MCU | < 10 mA |
| USB DFU | Detected, firmware programmed and verified |
| Crystal | 144 MHz from HSE |
| USB CDC | Enumerated as a COM port |
| I²C | SHT40 found at 0x44, valid readings |
| LEDs, buttons | Working |

Full report: [`bring-up.md`](bring-up.md). Firmware: [`firmware/`](../firmware).

## 11. Possible improvements

- TVS diode on VBUS and ESD protection on the CC lines
- RC network between the USB shield and GND
- Test point on PA8 (MCO) for measuring the clock
- Jumper for measuring board current
- Order with the stackup the layout was designed for
