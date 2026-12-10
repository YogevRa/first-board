/* Sensirion SHT40 driver (I2C, address 0x44). Integer math only. */
#include "sht40.h"

#define CMD_MEASURE_HIGH  0xFDU
#define CMD_READ_SERIAL   0x89U
#define CMD_SOFT_RESET    0x94U
#define I2C_TIMEOUT_MS    20U

static uint8_t crc8(const uint8_t *d, uint8_t n) {
  uint8_t crc = 0xFF;                       /* poly 0x31, init 0xFF (datasheet) */
  for (uint8_t i = 0; i < n; i++) {
    crc ^= d[i];
    for (uint8_t b = 0; b < 8; b++)
      crc = (crc & 0x80U) ? (uint8_t)((crc << 1) ^ 0x31U) : (uint8_t)(crc << 1);
  }
  return crc;
}

static sht40_status_t cmd_read6(I2C_HandleTypeDef *hi2c, uint8_t cmd, uint32_t wait_ms, uint8_t rx[6]) {
  if (HAL_I2C_Master_Transmit(hi2c, SHT40_ADDR << 1, &cmd, 1, I2C_TIMEOUT_MS) != HAL_OK) return SHT40_ERR_I2C;
  HAL_Delay(wait_ms);
  if (HAL_I2C_Master_Receive(hi2c, SHT40_ADDR << 1, rx, 6, I2C_TIMEOUT_MS) != HAL_OK) return SHT40_ERR_I2C;
  if (crc8(&rx[0], 2) != rx[2] || crc8(&rx[3], 2) != rx[5]) return SHT40_ERR_CRC;
  return SHT40_OK;
}

sht40_status_t sht40_soft_reset(I2C_HandleTypeDef *hi2c) {
  uint8_t cmd = CMD_SOFT_RESET;
  if (HAL_I2C_Master_Transmit(hi2c, SHT40_ADDR << 1, &cmd, 1, I2C_TIMEOUT_MS) != HAL_OK) return SHT40_ERR_I2C;
  HAL_Delay(2);                             /* reset takes max 1 ms */
  return SHT40_OK;
}

sht40_status_t sht40_read_serial(I2C_HandleTypeDef *hi2c, uint32_t *serial) {
  uint8_t rx[6];
  sht40_status_t s = cmd_read6(hi2c, CMD_READ_SERIAL, 2, rx);
  if (s != SHT40_OK) return s;
  *serial = ((uint32_t)rx[0] << 24) | ((uint32_t)rx[1] << 16) | ((uint32_t)rx[3] << 8) | rx[4];
  return SHT40_OK;
}

sht40_status_t sht40_measure(I2C_HandleTypeDef *hi2c, int32_t *t_centi, int32_t *rh_deci) {
  uint8_t rx[6];
  sht40_status_t s = cmd_read6(hi2c, CMD_MEASURE_HIGH, 10, rx);  /* high precision: max 8.3 ms */
  if (s != SHT40_OK) return s;
  uint32_t t_raw  = ((uint32_t)rx[0] << 8) | rx[1];
  uint32_t rh_raw = ((uint32_t)rx[3] << 8) | rx[4];
  /* T = -45 + 175 * raw / 65535  ->  centi-degrees */
  *t_centi = -4500 + (int32_t)((17500U * t_raw + 32767U) / 65535U);
  /* RH = -6 + 125 * raw / 65535  ->  tenths of %, clamped to 0..100 % */
  int32_t rh = -60 + (int32_t)((1250U * rh_raw + 32767U) / 65535U);
  if (rh < 0) rh = 0;
  if (rh > 1000) rh = 1000;
  *rh_deci = rh;
  return SHT40_OK;
}
