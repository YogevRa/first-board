# Firmware

Bring-up firmware for first-board v1.0.

It sets the clock to 144 MHz from the 12 MHz crystal, blinks the STAT LED, and appears on the PC as a USB serial port. When a terminal opens the port, the board prints a short report (clock source, I²C scan, sensor serial number) and then one temperature and humidity reading per second. The ERR LED turns on if the crystal or the sensor fails. The USER button toggles the ERR LED.

A prebuilt image is in `release/first-board-fw.hex`. Flashing steps are in the [main README](../README.md#quick-start).

## Build

Uses the ST HAL and USB device library, built with clang and ld.lld:

```
./fetch_deps.sh
./build.sh
```
