# Bring-up report: first-board v1.0

Board #1, tested on 10 Dec 2026. All stages passed.

Equipment: multimeter, USB power meter, USB-A to USB-C cable, STM32CubeProgrammer.
Test points 5V, GND and 3V3 are at the bottom right of the board.

## 1. Visual inspection (unpowered)

| Check | Result |
|---|---|
| Pin 1 orientation of U1, U2, U3, U4 | Correct |
| Solder bridges on U3 | None |
| USB-C connector joints | All soldered |
| LED polarity | Correct |

## 2. Short-circuit check (unpowered)

Resistance between the rails and GND. Anything below 10 Ω is treated as a short.

| Measurement | Result |
|---|---|
| 3V3 to GND | 1.42 MΩ |
| 5V to GND | > 2 MΩ |

<img src="images/bringup-short-3v3.jpg" width="40%" alt="3V3 to GND resistance">

## 3. First power-on

| Check | Expected | Result |
|---|---|---|
| Supply current | < 30 mA | < 10 mA (meter resolution) |
| PWR LED | On | On |
| 5V | 4.75–5.25 V | 5.03 V |
| 3V3 | 3.25–3.35 V | 3.29 V |
| U1, U3 after 1 minute | Not hot | Room temperature |

<p>
  <img src="images/bringup-5v.jpg" width="40%" alt="5V rail">
  <img src="images/bringup-3v3.jpg" width="40%" alt="3V3 rail">
</p>

## 4. USB bootloader and programming

| Check | Result |
|---|---|
| DFU mode (BOOT + RST) | Detected by STM32CubeProgrammer |
| Device | STM32G43x/G44x, ID 0x468, 128 KB flash |
| Flash empty before programming | Yes |
| Programming and verify | Passed |

<img src="images/bringup-dfu-verified.png" width="70%" alt="Programming verified in STM32CubeProgrammer">

## 5. Firmware

| Check | Result |
|---|---|
| STAT LED | Blinks at 1 Hz |
| Clock | 144 MHz from the 12 MHz crystal, ERR off |
| USB CDC | COM port detected, startup report received |
| USER button | Prints a message and toggles ERR |

<img src="images/terminal.png" width="70%" alt="Startup report">

## 6. Sensor

| Check | Result |
|---|---|
| I²C scan | One device at 0x44 |
| SHT40 serial number | 0x0874339A, CRC valid |
| Room reading | 22.5 °C, 60 %RH |
| Breath test | RH 60 % → 96 % within seconds, then recovered |

<img src="images/breath-test.png" width="60%" alt="Sensor response to one breath">

## Not tested

- Board current with the firmware running
- Temperature offset against a reference thermometer
