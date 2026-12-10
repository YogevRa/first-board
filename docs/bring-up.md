# Bring-up plan: first-board v1.0

Step-by-step checks for the first power-on of a new board, in order.
Do not skip ahead: each step protects the next one.
Record every result in the **Result** column (and a photo where noted).

**Equipment:** multimeter (ANENG DM850), USB-C power meter, USB-A to USB-C data cable, PC with STM32CubeProgrammer.

## Reference: test points and pins

| Item | Where | Net |
|---|---|---|
| TP 5V | bottom right, left of the three | `+5V` (USB VBUS) |
| TP GND | bottom right, middle | `GND` |
| TP 3V3 | bottom right, right of the three | `+3V3` (LDO output) |
| PWR LED (D1, green) | next to the test points | always on when 3V3 is present (via R1, 1 kΩ) |
| STAT LED (D2, green) | bottom left | `PB0`, active high |
| ERR LED (D3, red) | bottom left | `PB1`, active high |
| USER button (SW3) | left side | `PA0` to GND, needs internal pull-up |
| BOOT button (SW1) | left side, top | `PB8`/BOOT0 to 3V3 (10 kΩ pull-down) |
| RESET button (SW2) | left side, middle | `NRST` to GND |
| SHT40 (U4) | top left | I²C1: SCL `PA15`, SDA `PB7`, address `0x44`, 10 kΩ pull-ups |
| Crystal (Y1) | left of the MCU | 12 MHz HSE on `PF0`/`PF1` |
| USB | J1 | D− `PA11`, D+ `PA12` |

## Stage 0: visual inspection (unpowered)

| # | Check | Pass criteria | Result |
|---|---|---|---|
| 0.1 | Photograph both sides of the board (phone macro mode) | Clear photos saved to `docs/images/` | |
| 0.2 | U1 (LDO), U2 (USB ESD), U3 (MCU), U4 (sensor): pin-1 dot next to the silkscreen triangle | All four correct | |
| 0.3 | U3 pins under magnification: no solder bridges between adjacent pins | No bridges | |
| 0.4 | J1 (USB-C): all pins soldered, shell tabs soldered | No missing joints | |
| 0.5 | LEDs: cathode on the closed side of the silkscreen bracket | D1, D2, D3 correct | |

## Stage 1: short-circuit check (unpowered)

Multimeter in resistance mode, **20 kΩ** range. Capacitors charge from the meter, so the reading may climb for a few seconds; record the value after it settles. `1` on the display means over range, which is a pass here.

| # | Measure between | Pass | Investigate | Stop | Result |
|---|---|---|---|---|---|
| 1.1 | TP 5V and TP GND | > 1 kΩ or over range | 10 Ω – 1 kΩ | < 10 Ω | |
| 1.2 | TP 3V3 and TP GND | > 1 kΩ or over range | 10 Ω – 1 kΩ | < 10 Ω | |
| 1.3 | TP 5V and TP 3V3 | > 1 kΩ or over range | 10 Ω – 1 kΩ | < 10 Ω | |

**Stop** means: do not apply power. Inspect the board for a bridge on the rail that failed.

## Stage 2: first power-on

Connect: PC → USB power meter → USB-C cable → board. Watch the meter for the first seconds.

| # | Check | Expected | Stop if | Result |
|---|---|---|---|---|
| 2.1 | Current right after plugging in | ≈ 0.00 – 0.03 A (the meter resolves 10 mA) | > 0.10 A: unplug immediately | |
| 2.2 | PWR LED | On | Off: unplug, recheck Stage 1 | |
| 2.3 | Voltage TP 5V – TP GND (multimeter, 20 V DC range) | 4.75 – 5.25 V | | |
| 2.4 | Voltage TP 3V3 – TP GND | 3.25 – 3.35 V | < 3.1 V or > 3.5 V | |
| 2.5 | After 1 minute, touch U1 and U3 briefly | Room temperature or barely warm | Hot to the touch: unplug | |

A blank MCU has no firmware yet, so STAT and ERR stay off at this stage. That is expected.

## Stage 3: USB and bootloader (DFU)

| # | Check | Expected | Result |
|---|---|---|---|
| 3.1 | Hold BOOT, press and release RESET, release BOOT | Windows plays the device-connected sound | |
| 3.2 | Device Manager | `STM32 BOOTLOADER` (or `DFU in FS Mode`) under USB devices | |
| 3.3 | STM32CubeProgrammer → USB → refresh → Connect | Connects; device shown as STM32G431 | |
| 3.4 | Read the device ID / flash size | G431, 128 KB flash | |

If 3.2 fails: try another cable and another USB port before suspecting the board. If it still fails, the SWD header (J2) with an ST-Link is the fallback.

## Stage 4: firmware

Each firmware image is flashed through DFU (Stage 3), then RESET is pressed to run it.

| # | Firmware | Expected | Result |
|---|---|---|---|
| 4.1 | Blink | STAT blinks at 1 Hz | |
| 4.2 | Clock check (part of the blink firmware) | MCU runs from the 12 MHz crystal through the PLL; ERR stays off. ERR on means the crystal did not start | |
| 4.3 | USB serial (CDC) | A new COM port appears; a startup line and one status line per second arrive in a terminal | |
| 4.4 | Board current while running (power meter) | Record the value | |
| 4.5 | USER button | Pressing it prints a message and toggles ERR | |
| 4.6 | RESET button | Board restarts; the startup line appears again | |

## Stage 5: sensor

| # | Check | Expected | Result |
|---|---|---|---|
| 5.1 | I²C scan | One device at `0x44` | |
| 5.2 | Read the SHT40 serial number | A non-zero 32-bit value with valid CRC | |
| 5.3 | Temperature and humidity in a room | Roughly 18 – 30 °C and 30 – 70 %RH | |
| 5.4 | Breathe on the sensor | Humidity rises within seconds, then recovers | |
| 5.5 | Thermal isolation: compare the reading to a reference thermometer after 10 minutes of running | Offset recorded (the slot around U4 is meant to keep MCU heat away) | |

## Summary

| Stage | Pass / fail | Notes |
|---|---|---|
| 0 Visual | | |
| 1 Shorts | | |
| 2 Power | | |
| 3 USB / DFU | | |
| 4 Firmware | | |
| 5 Sensor | | |
