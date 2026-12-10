#!/bin/sh
# Downloads the ST/ARM sources the firmware is built against into ../ext
set -e
mkdir -p ../ext && cd ../ext
for r in STMicroelectronics/cmsis_device_g4 STMicroelectronics/stm32g4xx_hal_driver \
         STMicroelectronics/stm32_mw_usb_device STMicroelectronics/cmsis_core; do
  [ -d "$(basename $r)" ] || git clone --depth 1 https://github.com/$r.git
done
