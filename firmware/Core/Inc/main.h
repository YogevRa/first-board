#ifndef MAIN_H
#define MAIN_H
#include "stm32g4xx_hal.h"

/* Board pin map (first-board v1.0) */
#define LED_STAT_PORT   GPIOB
#define LED_STAT_PIN    GPIO_PIN_0   /* D2, green, active high */
#define LED_ERR_PORT    GPIOB
#define LED_ERR_PIN     GPIO_PIN_1   /* D3, red, active high   */
#define BTN_USER_PORT   GPIOA
#define BTN_USER_PIN    GPIO_PIN_0   /* SW3 to GND, internal pull-up */

extern I2C_HandleTypeDef hi2c1;
extern PCD_HandleTypeDef hpcd_USB_FS;
void Error_Handler(void);
#endif
