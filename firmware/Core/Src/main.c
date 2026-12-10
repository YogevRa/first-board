/*
 * first-board v1.0 firmware (STM32G431CBT6)
 *
 * What it does:
 *   - Clocks: HSE 12 MHz -> PLL -> 144 MHz SYSCLK, 48 MHz USB.
 *     If the crystal does not start, falls back to HSI16 (144 MHz) and
 *     HSI48 + CRS for USB, and keeps the red ERR LED on.
 *   - Green STAT LED (PB0) blinks at 1 Hz = "firmware is running".
 *   - USB CDC virtual COM port. Open it in any terminal (any baud rate).
 *     When the terminal opens the port, a bring-up report is printed:
 *     clock source, I2C bus scan, SHT40 serial number.
 *   - SHT40 temperature/humidity is read every second and printed.
 *   - USER button (PA0) prints a message and toggles the red ERR LED.
 *   - Terminal keys: i = info again, s = rescan I2C, h = help.
 *
 * Red ERR LED (PB1) is on when: crystal failed, sensor read failed,
 * or the USER button toggled it. A CPU fault also turns it on and halts.
 */
#include "main.h"
#include "usbd_cdc_if.h"
#include "sht40.h"
#include <string.h>

#define FW_VERSION "1.0.0"

I2C_HandleTypeDef hi2c1;

static uint8_t hse_ok;
static uint8_t sensor_err;
static uint8_t user_toggle;
static uint8_t sht40_found;
static uint32_t sht40_serial;
static uint8_t sht40_serial_ok;

static void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);

/* ------------------------------------------------------------------ */
/* Tiny text formatting (no printf, no floating point)                 */
/* ------------------------------------------------------------------ */
typedef struct { char buf[512]; uint32_t n; } line_t;

static void l_reset(line_t *l) { l->n = 0; l->buf[0] = 0; }
static void l_str(line_t *l, const char *s) {
  while (*s && l->n < sizeof(l->buf) - 1U) l->buf[l->n++] = *s++;
  l->buf[l->n] = 0;
}
static void l_uint(line_t *l, uint32_t v) {
  char tmp[11]; int i = 0;
  do { tmp[i++] = (char)('0' + (v % 10U)); v /= 10U; } while (v);
  char out[12]; int j = 0;
  while (i) out[j++] = tmp[--i];
  out[j] = 0;
  l_str(l, out);
}
static void l_hex(line_t *l, uint32_t v, int digits) {
  char out[9];
  for (int i = digits - 1; i >= 0; i--) { uint32_t d = v & 0xFU; out[i] = (char)(d < 10U ? '0' + d : 'A' + d - 10U); v >>= 4; }
  out[digits] = 0;
  l_str(l, out);
}
/* fixed point: value / 10^decimals, e.g. (2345, 2) -> "23.45" */
static void l_fixed(line_t *l, int32_t v, int decimals) {
  if (v < 0) { l_str(l, "-"); v = -v; }
  uint32_t div = 1; for (int i = 0; i < decimals; i++) div *= 10U;
  l_uint(l, (uint32_t)v / div);
  l_str(l, ".");
  uint32_t frac = (uint32_t)v % div;
  for (uint32_t d = div / 10U; d > 0U; d /= 10U) { char c[2] = { (char)('0' + (frac / d) % 10U), 0 }; l_str(l, c); }
}

/* ------------------------------------------------------------------ */
/* Bring-up report                                                     */
/* ------------------------------------------------------------------ */
static void i2c_scan(line_t *l) {
  uint32_t found = 0;
  l_str(l, "I2C1 scan (PA15/PB7, 100 kHz):");
  for (uint16_t a = 0x08; a <= 0x77; a++) {
    if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(a << 1), 2, 5) == HAL_OK) {
      l_str(l, " 0x"); l_hex(l, a, 2);
      if (a == SHT40_ADDR) l_str(l, "(SHT40)");
      found++;
    }
  }
  if (found == 0U) l_str(l, " no devices found! check SDA/SCL, pull-ups, U3 soldering");
  l_str(l, "\r\n");
}

static void sensor_probe(void) {
  sht40_found = (HAL_I2C_IsDeviceReady(&hi2c1, SHT40_ADDR << 1, 3, 10) == HAL_OK);
  sht40_serial_ok = 0;
  if (sht40_found) {
    sht40_soft_reset(&hi2c1);
    sht40_serial_ok = (sht40_read_serial(&hi2c1, &sht40_serial) == SHT40_OK);
  }
}

static void print_help(void) {
  cdc_write("keys: i = info, s = rescan I2C, h = help\r\n");
}

static void print_info(void) {
  line_t l;
  l_reset(&l);
  l_str(&l, "\r\n=== first-board v1.0 | firmware " FW_VERSION " ===\r\n");
  l_str(&l, "MCU: STM32G431CBT6, DEV_ID 0x"); l_hex(&l, HAL_GetDEVID(), 3);
  l_str(&l, " REV_ID 0x"); l_hex(&l, HAL_GetREVID(), 4); l_str(&l, "\r\n");
  l_str(&l, "UID: "); l_hex(&l, HAL_GetUIDw2(), 8); l_hex(&l, HAL_GetUIDw1(), 8); l_hex(&l, HAL_GetUIDw0(), 8); l_str(&l, "\r\n");
  l_str(&l, "SYSCLK: "); l_uint(&l, HAL_RCC_GetSysClockFreq() / 1000000U); l_str(&l, " MHz from ");
  if (hse_ok) l_str(&l, "HSE 12 MHz crystal (Y1) -> PLL. Crystal OK\r\nUSB clock: PLL Q = 48 MHz\r\n");
  else        l_str(&l, "HSI 16 MHz. CRYSTAL (Y1) DID NOT START!\r\nUSB clock: HSI48 + CRS (synced to USB SOF)\r\n");
  cdc_write(l.buf);

  l_reset(&l);
  i2c_scan(&l);
  l_str(&l, "SHT40: ");
  if (!sht40_found) l_str(&l, "not responding at 0x44");
  else if (sht40_serial_ok) { l_str(&l, "found, serial 0x"); l_hex(&l, sht40_serial, 8); }
  else l_str(&l, "found, but serial read failed (CRC/I2C)");
  l_str(&l, "\r\n");
  cdc_write(l.buf);
  print_help();
  cdc_write("\r\n");
}

/* ------------------------------------------------------------------ */
/* LEDs                                                                */
/* ------------------------------------------------------------------ */
static void led_err_update(void) {
  uint8_t on = (!hse_ok) || sensor_err || user_toggle;
  HAL_GPIO_WritePin(LED_ERR_PORT, LED_ERR_PIN, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void lamp_test(void) {
  /* both LEDs on for 300 ms at boot: proves both LEDs and the reset worked */
  HAL_GPIO_WritePin(LED_STAT_PORT, LED_STAT_PIN, GPIO_PIN_SET);
  HAL_GPIO_WritePin(LED_ERR_PORT, LED_ERR_PIN, GPIO_PIN_SET);
  HAL_Delay(300);
  HAL_GPIO_WritePin(LED_STAT_PORT, LED_STAT_PIN, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(LED_ERR_PORT, LED_ERR_PIN, GPIO_PIN_RESET);
}

/* ------------------------------------------------------------------ */
int main(void) {
  HAL_Init();
  SystemClock_Config();
  MX_GPIO_Init();
  lamp_test();
  led_err_update();
  MX_I2C1_Init();
  sensor_probe();
  MX_USB_Device_Init();

  uint32_t t_led = HAL_GetTick();
  uint32_t t_meas = HAL_GetTick();
  uint32_t t_btn = 0;
  uint8_t btn_stable = 1, btn_last_raw = 1;   /* 1 = released (pull-up) */
  line_t l;

  while (1) {
    uint32_t now = HAL_GetTick();

    /* heartbeat: STAT toggles every 500 ms -> 1 Hz blink */
    if (now - t_led >= 500U) {
      t_led += 500U;
      HAL_GPIO_TogglePin(LED_STAT_PORT, LED_STAT_PIN);
    }

    /* a terminal just opened the COM port -> print the report */
    if (cdc_dtr_rising()) {
      HAL_Delay(50);                            /* let the host finish opening */
      print_info();
    }

    /* keys from the terminal */
    int c;
    while ((c = cdc_getc()) >= 0) {
      if (c == 'i' || c == 'I') print_info();
      else if (c == 's' || c == 'S') { sensor_probe(); l_reset(&l); i2c_scan(&l); cdc_write(l.buf); }
      else if (c == 'h' || c == 'H' || c == '?') print_help();
    }

    /* SHT40 every second */
    if (now - t_meas >= 1000U) {
      t_meas += 1000U;
      int32_t t, rh;
      sht40_status_t s = sht40_measure(&hi2c1, &t, &rh);
      l_reset(&l);
      l_str(&l, "t="); l_uint(&l, now / 1000U); l_str(&l, "s  ");
      if (s == SHT40_OK) {
        sensor_err = 0;
        l_str(&l, "T="); l_fixed(&l, t, 2); l_str(&l, "C  RH="); l_fixed(&l, rh, 1); l_str(&l, "%\r\n");
      } else {
        sensor_err = 1;
        l_str(&l, (s == SHT40_ERR_CRC) ? "SHT40 CRC error\r\n" : "SHT40 I2C error (no ACK)\r\n");
      }
      led_err_update();
      cdc_write(l.buf);
    }

    /* USER button with 50 ms debounce, acts on press */
    uint8_t raw = (HAL_GPIO_ReadPin(BTN_USER_PORT, BTN_USER_PIN) == GPIO_PIN_SET);
    if (raw != btn_last_raw) { btn_last_raw = raw; t_btn = now; }
    if ((now - t_btn) >= 50U && raw != btn_stable) {
      btn_stable = raw;
      if (!btn_stable) {
        user_toggle ^= 1U;
        led_err_update();
        cdc_write(user_toggle ? "USER button pressed -> ERR LED on\r\n" : "USER button pressed -> ERR LED off\r\n");
      }
    }
  }
}

/* ------------------------------------------------------------------ */
/* Clock: HSE 12 MHz / M3 * N72 / R2 = 144 MHz, Q6 = 48 MHz for USB     */
/* ------------------------------------------------------------------ */
static void SystemClock_Config(void) {
  RCC_OscInitTypeDef osc = {0};
  RCC_ClkInitTypeDef clk = {0};
  RCC_PeriphCLKInitTypeDef per = {0};

  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  osc.OscillatorType = RCC_OSCILLATORTYPE_HSE | RCC_OSCILLATORTYPE_HSI48;
  osc.HSEState = RCC_HSE_ON;
  osc.HSI48State = RCC_HSI48_ON;
  osc.PLL.PLLState = RCC_PLL_ON;
  osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  osc.PLL.PLLM = RCC_PLLM_DIV3;
  osc.PLL.PLLN = 72;
  osc.PLL.PLLP = RCC_PLLP_DIV2;
  osc.PLL.PLLQ = RCC_PLLQ_DIV6;
  osc.PLL.PLLR = RCC_PLLR_DIV2;
  hse_ok = (HAL_RCC_OscConfig(&osc) == HAL_OK);

  if (!hse_ok) {
    /* crystal did not start within 100 ms: same 144 MHz from HSI16 / 4 */
    memset(&osc, 0, sizeof(osc));
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSI | RCC_OSCILLATORTYPE_HSE | RCC_OSCILLATORTYPE_HSI48;
    osc.HSEState = RCC_HSE_OFF;
    osc.HSIState = RCC_HSI_ON;
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc.HSI48State = RCC_HSI48_ON;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    osc.PLL.PLLM = RCC_PLLM_DIV4;
    osc.PLL.PLLN = 72;
    osc.PLL.PLLP = RCC_PLLP_DIV2;
    osc.PLL.PLLQ = RCC_PLLQ_DIV6;
    osc.PLL.PLLR = RCC_PLLR_DIV2;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) Error_Handler();
  }

  clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
  clk.APB1CLKDivider = RCC_HCLK_DIV1;
  clk.APB2CLKDivider = RCC_HCLK_DIV1;
  if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_4) != HAL_OK) Error_Handler();

  per.PeriphClockSelection = RCC_PERIPHCLK_USB | RCC_PERIPHCLK_I2C1;
  per.I2c1ClockSelection = RCC_I2C1CLKSOURCE_PCLK1;
  per.UsbClockSelection = hse_ok ? RCC_USBCLKSOURCE_PLL : RCC_USBCLKSOURCE_HSI48;
  if (HAL_RCCEx_PeriphCLKConfig(&per) != HAL_OK) Error_Handler();

  if (!hse_ok) {
    /* HSI48 alone is +-1%, too loose for USB: trim it to the host's 1 kHz SOF */
    RCC_CRSInitTypeDef crs = {0};
    __HAL_RCC_CRS_CLK_ENABLE();
    crs.Prescaler = RCC_CRS_SYNC_DIV1;
    crs.Source = RCC_CRS_SYNC_SOURCE_USB;
    crs.Polarity = RCC_CRS_SYNC_POLARITY_RISING;
    crs.ReloadValue = __HAL_RCC_CRS_RELOADVALUE_CALCULATE(48000000U, 1000U);
    crs.ErrorLimitValue = RCC_CRS_ERRORLIMIT_DEFAULT;
    crs.HSI48CalibrationValue = RCC_CRS_HSI48CALIBRATION_DEFAULT;
    HAL_RCCEx_CRSConfig(&crs);
  }
}

static void MX_GPIO_Init(void) {
  GPIO_InitTypeDef g = {0};
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();   /* PF0/PF1 = crystal pins */

  HAL_GPIO_WritePin(GPIOB, LED_STAT_PIN | LED_ERR_PIN, GPIO_PIN_RESET);
  g.Pin = LED_STAT_PIN | LED_ERR_PIN;
  g.Mode = GPIO_MODE_OUTPUT_PP;
  g.Pull = GPIO_NOPULL;
  g.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &g);

  g.Pin = BTN_USER_PIN;
  g.Mode = GPIO_MODE_INPUT;
  g.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(BTN_USER_PORT, &g);
}

static void MX_I2C1_Init(void) {
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x60715075;           /* 100 kHz @ 144 MHz I2C clock (from CubeMX .ioc) */
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK) Error_Handler();
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK) Error_Handler();
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK) Error_Handler();
}

/* Fatal init error: red LED on, green LED blinks fast. */
void Error_Handler(void) {
  __disable_irq();
  RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN;
  GPIOB->MODER = (GPIOB->MODER & ~(GPIO_MODER_MODE0 | GPIO_MODER_MODE1)) | GPIO_MODER_MODE0_0 | GPIO_MODER_MODE1_0;
  GPIOB->BSRR = LED_ERR_PIN;
  while (1) {
    GPIOB->ODR ^= LED_STAT_PIN;
    for (volatile uint32_t i = 0; i < 300000U; i++) { }
  }
}
