#include "main.h"

void HAL_MspInit(void) {
  __HAL_RCC_SYSCFG_CLK_ENABLE();
  __HAL_RCC_PWR_CLK_ENABLE();
  HAL_PWREx_DisableUCPDDeadBattery();   /* free the UCPD pins, as CubeMX does */
}

void HAL_I2C_MspInit(I2C_HandleTypeDef *hi2c) {
  if (hi2c->Instance != I2C1) return;
  GPIO_InitTypeDef g = {0};
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  /* PA15 = I2C1_SCL, PB7 = I2C1_SDA, both AF4, open drain, external 10k pull-ups */
  g.Mode = GPIO_MODE_AF_OD;
  g.Pull = GPIO_NOPULL;
  g.Speed = GPIO_SPEED_FREQ_LOW;
  g.Alternate = GPIO_AF4_I2C1;
  g.Pin = GPIO_PIN_15;
  HAL_GPIO_Init(GPIOA, &g);
  g.Pin = GPIO_PIN_7;
  HAL_GPIO_Init(GPIOB, &g);
  __HAL_RCC_I2C1_CLK_ENABLE();
}

void HAL_PCD_MspInit(PCD_HandleTypeDef *hpcd) {
  if (hpcd->Instance != USB) return;
  /* PA11/PA12 are taken over by the USB peripheral; no GPIO setup needed. */
  __HAL_RCC_USB_CLK_ENABLE();
  HAL_NVIC_SetPriority(USB_LP_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(USB_LP_IRQn);
}

void HAL_PCD_MspDeInit(PCD_HandleTypeDef *hpcd) {
  if (hpcd->Instance != USB) return;
  __HAL_RCC_USB_CLK_DISABLE();
  HAL_NVIC_DisableIRQ(USB_LP_IRQn);
}
