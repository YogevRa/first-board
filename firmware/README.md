# first-board firmware

Bring-up firmware for **first-board v1.0** (STM32G431CBT6).

## What it does

| Feature | Details |
|---|---|
| Clock | HSE 12 MHz crystal -> PLL -> 144 MHz SYSCLK, 48 MHz USB (PLL Q). If the crystal fails: HSI16 -> 144 MHz, USB from HSI48 trimmed by CRS, red LED stays on |
| Boot lamp test | Both LEDs on for 300 ms after reset |
| Heartbeat | Green STAT LED (PB0) blinks at 1 Hz |
| USB | CDC virtual COM port ("first-board v1.0", VID 0x0483 / PID 0x5740) |
| Report | When a terminal opens the port: MCU ID, clock source, I2C bus scan, SHT40 serial number |
| Sensor | SHT40 (0x44) read every second, e.g. `t=12s  T=23.45C  RH=45.6%` |
| Button | USER (PA0) prints a message and toggles the red ERR LED |
| Keys | `i` info, `s` rescan I2C, `h` help |

Red ERR LED (PB1) = crystal failed OR sensor read failed OR toggled by USER button.
A CPU fault turns ERR on and halts. A fatal init error: ERR on + green blinking fast.

## Flashing (USB DFU, no programmer needed)

1. Install STM32CubeProgrammer.
2. Connect the board over USB-C.
3. Hold **BOOT**, press and release **RST**, release **BOOT** -> the chip enters the ROM DFU bootloader.
4. CubeProgrammer: select **USB**, refresh, **Connect**.
5. Erasing & Programming -> file `release/first-board-fw.hex` -> **Start Programming**.
6. Disconnect, press **RST**. Open the new COM port in any terminal (baud rate does not matter).

## Building

Built with clang + ld.lld (no arm-none-eabi-gcc required):

```
./fetch_deps.sh   # clones ST HAL, CMSIS and USB device library into ../ext
./build.sh        # -> build/first-board-fw.hex / .bin / .elf
```

## Layout

| Path | Contents |
|---|---|
| `Core/Src/main.c` | Clocks, GPIO, I2C, main loop, report |
| `Core/Src/sht40.c` | SHT40 driver (CRC-8, integer conversion) |
| `Core/Src/usbd_*.c` | USB device glue, descriptors, CDC interface |
| `Core/Src/minilibc.c`, `libc/` | Minimal C runtime (no newlib) |
| `STM32G431CBTX_FLASH.ld` | Linker script (128 KB flash, 32 KB RAM) |
