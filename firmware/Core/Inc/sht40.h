#ifndef SHT40_H
#define SHT40_H
#include "stm32g4xx_hal.h"
#include <stdint.h>

#define SHT40_ADDR  0x44U

typedef enum { SHT40_OK = 0, SHT40_ERR_I2C, SHT40_ERR_CRC } sht40_status_t;

sht40_status_t sht40_soft_reset(I2C_HandleTypeDef *hi2c);
sht40_status_t sht40_read_serial(I2C_HandleTypeDef *hi2c, uint32_t *serial);
/* temperature in centi-degrees C (2345 = 23.45 C), humidity in tenths of % (456 = 45.6 %) */
sht40_status_t sht40_measure(I2C_HandleTypeDef *hi2c, int32_t *t_centi, int32_t *rh_deci);
#endif
