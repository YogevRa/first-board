#!/bin/sh
# Builds first-board firmware with clang + ld.lld (no arm-none-eabi-gcc needed).
# Expects the ST repos in ../ext (see README).
set -e
EXT=${EXT:-../ext}
OUT=build
mkdir -p $OUT
CC=${CC:-clang}
LD=${LD:-ld.lld}
OBJCOPY=${OBJCOPY:-llvm-objcopy}

ARCH="--target=thumbv7em-none-eabihf -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb"
CFLAGS="$ARCH -Os -g -std=c11 -Wall -Wno-unused-parameter -ffunction-sections -fdata-sections \
  -ffreestanding -nostdlibinc -fno-builtin-printf -DUSE_HAL_DRIVER -DSTM32G431xx \
  -isystem libc -isystem $(dirname $($CC -print-file-name=include/stddef.h)) \
  -ICore/Inc -I$EXT/stm32g4xx_hal_driver/Inc -I$EXT/cmsis_device_g4/Include \
  -I$EXT/cmsis_core/CMSIS/Core/Include -I$EXT/stm32_mw_usb_device/Core/Inc \
  -I$EXT/stm32_mw_usb_device/Class/CDC/Inc"

H=$EXT/stm32g4xx_hal_driver/Src
SRCS="Core/Src/main.c Core/Src/stm32g4xx_it.c Core/Src/stm32g4xx_hal_msp.c Core/Src/system_stm32g4xx.c \
  Core/Src/usbd_conf.c Core/Src/usbd_desc.c Core/Src/usbd_cdc_if.c Core/Src/sht40.c Core/Src/minilibc.c \
  $H/stm32g4xx_hal.c $H/stm32g4xx_hal_cortex.c $H/stm32g4xx_hal_rcc.c $H/stm32g4xx_hal_rcc_ex.c \
  $H/stm32g4xx_hal_flash.c $H/stm32g4xx_hal_flash_ex.c $H/stm32g4xx_hal_gpio.c $H/stm32g4xx_hal_exti.c \
  $H/stm32g4xx_hal_dma.c $H/stm32g4xx_hal_dma_ex.c $H/stm32g4xx_hal_pwr.c $H/stm32g4xx_hal_pwr_ex.c \
  $H/stm32g4xx_hal_i2c.c $H/stm32g4xx_hal_i2c_ex.c $H/stm32g4xx_hal_pcd.c $H/stm32g4xx_hal_pcd_ex.c \
  $H/stm32g4xx_ll_usb.c \
  $EXT/stm32_mw_usb_device/Core/Src/usbd_core.c $EXT/stm32_mw_usb_device/Core/Src/usbd_ctlreq.c \
  $EXT/stm32_mw_usb_device/Core/Src/usbd_ioreq.c $EXT/stm32_mw_usb_device/Class/CDC/Src/usbd_cdc.c"

OBJS=""
for s in $SRCS; do
  o=$OUT/$(basename ${s%.c}).o
  $CC $CFLAGS -c $s -o $o
  OBJS="$OBJS $o"
done
$CC $ARCH -c Core/Src/startup_stm32g431xx.s -o $OUT/startup.o
BUILTINS=$($CC $ARCH -print-libgcc-file-name 2>/dev/null || true)
[ -f "$BUILTINS" ] || BUILTINS=""
$LD -T STM32G431CBTX_FLASH.ld --gc-sections -Map=$OUT/first-board-fw.map -o $OUT/first-board-fw.elf $OUT/startup.o $OBJS $BUILTINS
$OBJCOPY -O ihex $OUT/first-board-fw.elf $OUT/first-board-fw.hex
$OBJCOPY -O binary $OUT/first-board-fw.elf $OUT/first-board-fw.bin
echo "built: $OUT/first-board-fw.hex"
