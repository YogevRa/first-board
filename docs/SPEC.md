# first-board v1.0: Hardware Specification

| | |
|---|---|
| Board | first-board |
| Revision | 1.0 |
| Status | Manufactured, bring-up passed (10 Dec 2026) |
| Author | Yogev Raz |
| EDA | KiCad 10 |
| Manufacturer | JLCPCB (PCB and SMT assembly) |

## 1. Overview

first-board is a 50 × 50 mm, 4-layer development board based on the STM32G431CBT6 microcontroller. It is powered from USB-C, enumerates as a USB full-speed device, and reads a Sensirion SHT40 temperature and humidity sensor over I²C. The board provides an SWD header for programming and debug, an 8-pin expansion header, three status LEDs and three push buttons. Firmware can be loaded over USB through the STM32 ROM bootloader (DFU), with no external programmer.

![first-board, 3D render](images/render-3d.png)

## 2. Key specifications

| Parameter | Value |
|---|---|
| MCU | STM32G431CBT6, Arm Cortex-M4F, 128 KB flash, 32 KB SRAM, LQFP-48 |
| System clock | 144 MHz (12 MHz HSE crystal, PLL) |
| Supply | 5 V from USB-C VBUS |
| Logic supply | 3.3 V, AP2112K-3.3 LDO, 600 mA max |
| USB | USB 2.0 full speed (12 Mbit/s), device, USB-C receptacle |
| Sensor | Sensirion SHT40, I²C address 0x44 |
| Debug | 6-pin SWD header (2.54 mm) |
| Expansion | 8-pin header (2.54 mm): 3.3 V, GND, PA2–PA7 |
| User I/O | 3 LEDs (PWR, STAT, ERR), 3 buttons (BOOT, RST, USER) |
| Test points | 5V, GND, 3V3 |
| PCB | 4 layers, 1.6 mm, 50 × 50 mm, 4 × M3 mounting holes |

## 3. Block diagram

```mermaid
flowchart LR
    J1["USB-C (J1)"] -- "VBUS 5 V" --> U1["LDO AP2112K-3.3 (U1)"]
    J1 -- "D+ / D−" --> U2["ESD USBLC6-2SC6 (U2)"]
    U2 --> U3["STM32G431CBT6 (U3)"]
    U1 -- "3.3 V" --> U3
    Y1["12 MHz crystal (Y1)"] --- U3
    U3 -- "I²C1" --- U4["SHT40 (U4)"]
    U3 --- J2["SWD header (J2)"]
    U3 --- J3["Expansion header (J3)"]
    U3 --- IO["LEDs, buttons"]
```

## 4. Power

| Item | Detail |
|---|---|
| Input | USB-C VBUS, 5 V nominal |
| Regulator | AP2112K-3.3 (U1), 600 mA, SOT-23-5 |
| Input capacitor | C1, 1 µF on +5V |
| +3V3 capacitors | C2, C7, C11 1 µF; C5 4.7 µF bulk |
| Decoupling | 100 nF next to each MCU supply pin and at the sensor (C3, C4, C6, C8, C9, C10, C15) |
| Power indicator | D1 (green) from +3V3 through R1, 1 kΩ |
| Estimated load | Below 100 mA (MCU tens of mA, sensor and LEDs a few mA) |

The 4.7 µF capacitor is a 16 V X5R part. Its effective capacitance at 3.3 V is roughly a third lower because of DC bias, which is sufficient for bulk storage.

## 5. Clocks

| Stage | Setting | Frequency |
|---|---|---|
| HSE | 12 MHz crystal (Y1, YXC X322512MSB4SI, CL = 20 pF) | 12 MHz |
| PLL input | /M = 3 | 4 MHz |
| VCO | ×N = 72 | 288 MHz |
| SYSCLK | /R = 2 | 144 MHz |
| USB clock | /Q = 6 | 48 MHz |

On the STM32G4 the R and Q dividers accept only 2, 4, 6 and 8. With USB clocked from the PLL, 144 MHz is the highest available core clock. Below 150 MHz the regulator does not need boost mode.

**Load capacitors.** With an estimated stray capacitance of 10 pF:
`C = 2 × (CL − Cstray) = 2 × (20 − 10) = 20 pF`. 22 pF C0G parts (C13, C14) were selected.

**Oscillation margin (AN2867).** Worst case, ESR = 80 Ω and C0 = 3 pF:
`gm_crit = 4 × ESR × (2πf)² × (C0 + CL)² = 1.05 mA/V`, below the MCU limit of 1.5 mA/V. With 33 pF capacitors the result would be 1.58 mA/V, which exceeds the limit.

## 6. Pin assignment

| Pin | Port | Function | Net |
|---|---|---|---|
| 5 | PF0 | HSE oscillator in | OSC_IN |
| 6 | PF1 | HSE oscillator out | OSC_OUT |
| 7 | PG10 | Reset | NRST |
| 8 | PA0 | USER button (active low), WKUP1 | USER_BTN |
| 10 | PA2 | Expansion, USART2_TX | EXP_PA2 |
| 11 | PA3 | Expansion, USART2_RX | EXP_PA3 |
| 12 | PA4 | Expansion, SPI1_NSS | EXP_PA4 |
| 13 | PA5 | Expansion, SPI1_SCK | EXP_PA5 |
| 14 | PA6 | Expansion, SPI1_MISO | EXP_PA6 |
| 15 | PA7 | Expansion, SPI1_MOSI | EXP_PA7 |
| 16 | PB0 | STAT LED (green, active high) | LED_STATUS |
| 17 | PB1 | ERR LED (red, active high) | LED_ERROR |
| 33 | PA11 | USB D− | USB_DN |
| 34 | PA12 | USB D+ | USB_DP |
| 37 | PA13 | SWDIO | SWDIO |
| 38 | PA14 | SWCLK | SWCLK |
| 39 | PA15 | I2C1_SCL (AF4) | I2C_SCL |
| 40 | PB3 | SWO | SWO |
| 44 | PB7 | I2C1_SDA (AF4) | I2C_SDA |
| 45 | PB8 | BOOT0 | — |

Pins not used on purpose: PB4 and PB6 (internal pull-downs by default), PA9 and PA10 (tied to the same pull-downs, see AN5093), PC13–PC15 (current-limited). All other unused pins are marked No Connect.

## 7. Interfaces

### 7.1 USB

- USB 2.0 full speed, device mode. D− on PA11, D+ on PA12.
- USBLC6-2SC6 (U2) on the data lines, placed between the connector and the MCU in a flow-through layout.
- 5.1 kΩ pull-downs on CC1 and CC2 (R2, R3) identify the board as a USB-C sink. The host supplies 5 V.
- Both D+/D− contact pairs on the receptacle (A6/B6, A7/B7) are connected, so the cable works in either orientation.
- The differential pair is routed as 0.2 mm traces with 0.15 mm spacing over a continuous ground plane, with no vias.

### 7.2 I²C

- I2C1, SCL on PA15, SDA on PB7, 100 kHz standard mode.
- 10 kΩ pull-ups to 3.3 V (R5, R6) and a 100 nF decoupling capacitor at the sensor, per figure 1 of the SHT40 datasheet.
- Estimated rise time with ~20 pF bus capacitance: `tr ≈ 0.85 × R × C ≈ 170 ns`, within the 1000 ns limit for standard mode and the 300 ns limit for fast mode.

### 7.3 SWD header (J2)

1 × 6, 2.54 mm. Same order as the CN4 header on older ST Nucleo boards.

| Pin | Signal |
|---|---|
| 1 | +3V3 (square pad) |
| 2 | SWCLK |
| 3 | GND |
| 4 | SWDIO |
| 5 | NRST |
| 6 | SWO |

### 7.4 Expansion header (J3)

1 × 8, 2.54 mm. PA2–PA3 can be used as USART2, PA4–PA7 as SPI1.

| Pin | Signal |
|---|---|
| 1 | +3V3 (square pad) |
| 2 | GND |
| 3–8 | PA2–PA7 |

## 8. User I/O and boot

| Ref | Item | Connection |
|---|---|---|
| D1 | PWR LED, green | +3V3 through R1, 1 kΩ |
| D2 | STAT LED, green | PB0 through R8, 1 kΩ |
| D3 | ERR LED, red | PB1 through R7, 1 kΩ |
| SW1 | BOOT | PB8/BOOT0 to +3V3; R4 10 kΩ pull-down |
| SW2 | RST | NRST to GND; C12 100 nF on NRST |
| SW3 | USER | PA0 to GND; internal pull-up |

LED current is about 0.9–1.5 mA for the red LED and 0.2–0.7 mA for the green LEDs, which have a higher forward voltage and similar brightness.

**Boot modes.** BOOT0 is pulled low, so the MCU runs the application from flash. Holding BOOT while pressing and releasing RST starts the ST ROM bootloader, which appears on the host as a USB DFU device (VID 0x0483, PID 0xDF11).

## 9. PCB

### 9.1 Stackup

| Layer | Use | Thickness |
|---|---|---|
| F.Cu | Components, most signals | 35 µm |
| Prepreg | | 0.1 mm |
| In1.Cu | Solid GND plane | 17.5 µm |
| Core | | 1.265 mm |
| In2.Cu | +3V3 plane | 17.5 µm |
| Prepreg | | 0.1 mm |
| B.Cu | Short signal routes | 35 µm |

Total thickness 1.6 mm. The layout was designed for JLCPCB stackup JLC04161H-3313 (USB pair ≈ 90 Ω differential). The v1.0 order used JLCPCB's default 4-layer stackup, for which the pair is estimated at about 110 Ω. At full speed over a trace length of about 13 mm this has no practical effect.

### 9.2 Design rules

| Net class | Nets | Width | Clearance |
|---|---|---|---|
| Default | all others | 0.25 mm | 0.2 mm |
| Power | GND, +3V3, +5V | 0.5 mm | 0.2 mm |
| USB | USB_DP, USB_DN | 0.2 mm (0.15 mm gap) | 0.2 mm |

Vias 0.6 mm pad, 0.3 mm drill. Minimum hole-to-hole 0.5 mm, copper-to-edge 0.5 mm.

### 9.3 Layout notes

- MCU in the center of the board; pin escape planned before routing.
- USB connector on the right edge, ESD device directly between the connector and the MCU.
- Crystal next to PF0/PF1, load capacitors close to it, continuous ground underneath.
- In1.Cu is a continuous ground plane, including under the USB pair and the crystal.
- +5V routed with 0.5 mm traces from VBUS to the LDO, the ESD device and the test point.

### 9.4 Sensor thermal isolation

The SHT40 sits in the top-left corner, away from the MCU and the regulator. A 1 mm L-shaped slot cuts the board around it, and a keep-out zone (SENSOR_THERMAL) removes inner-layer copper from the area, so heat from the rest of the board does not reach the sensor through the planes. The sensor's vias were moved outside the zone.

### 9.5 Verification

ERC clean. DRC: 0 violations, 0 unconnected items, 0 schematic parity warnings.

## 10. Mechanical

| Item | Value |
|---|---|
| Outline | 50 × 50 mm, rounded corners |
| Thickness | 1.6 mm |
| Mounting | 4 × M3 holes (3.2 mm), one in each corner |
| Slot | 1 mm L-shaped slot around the sensor |
| USB-C footprint | Custom copy of the KiCad HRO TYPE-C-31-M-12 footprint, with shell-tab slots corrected to the SHOU HAN C393939 datasheet: pad 1.0 × 1.8 mm, drill 0.6 × 1.4 mm |

## 11. Main components

| Ref | Part | Manufacturer | LCSC |
|---|---|---|---|
| U3 | STM32G431CBT6 | STMicroelectronics | C529355 |
| U4 | SHT40-AD1B-R3 | Sensirion | C2848306 |
| U1 | AP2112K-3.3TRG1 | Diodes Inc. | C51118 |
| U2 | USBLC6-2SC6 | STMicroelectronics | C7519 |
| J1 | TYPE-C16PIN | SHOU HAN | C393939 |
| Y1 | X322512MSB4SI, 12 MHz | YXC | C9002 |

The full bill of materials is in [`manufacturing/first-board-bom-jlcpcb.csv`](../manufacturing/first-board-bom-jlcpcb.csv). All passives are 0603 or larger so they can be replaced by hand. 37 parts of 18 types in total; JLCPCB places 35 of them. The SWD and expansion headers (J2, J3) are hand-soldered.

## 12. Bring-up results (v1.0)

Measured on board #1, 10 Dec 2026.

| Check | Result |
|---|---|
| +3V3 to GND, unpowered | 1.42 MΩ |
| +5V to GND, unpowered | > 2 MΩ |
| Supply current, blank MCU | < 10 mA (meter resolution) |
| +5V | 5.03 V |
| +3V3 | 3.29 V |
| U1, U3 temperature after 1 min | Ambient |
| USB DFU | Detected, STM32G43x/G44x, device ID 0x468, 128 KB |
| Firmware download | Verified |
| HSE / PLL | 144 MHz from the 12 MHz crystal |
| USB CDC | Enumerated as a virtual COM port (Windows inbox driver) |
| I²C scan | SHT40 found at 0x44 |
| Sensor | Plausible readings; responds to breath (RH 60 % → 96 %) |
| LEDs, USER button | Working |

The full procedure is in [`bring-up.md`](bring-up.md).

## 13. Firmware

Bring-up firmware is in [`firmware/`](../firmware). It configures the clocks, enumerates as a USB CDC serial port, prints a startup report (clock source, I²C scan, sensor serial number) and sends one temperature and humidity reading per second. STAT blinks at 1 Hz. ERR is on if the crystal fails to start or the sensor does not respond.

## 14. Revision history

| Rev | Date | Notes |
|---|---|---|
| 1.0 | Nov 2026 | First release. 5 PCBs ordered, 2 assembled. Bring-up passed 10 Dec 2026. |

## 15. Planned changes for v1.1

- TVS diode on VBUS and ESD protection on the CC lines
- RC network between the USB shield and GND
- Test point on PA8 (MCO) for measuring the clock
- Qwiic (I²C) connector
- Jumper for measuring board current
- Order with the stackup the layout was designed for, or recalculate the USB pair for the default stackup
