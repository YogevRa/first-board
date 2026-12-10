#include "main.h"
#include "stm32g4xx_it.h"

/* A fault lights the red LED and stops, so a crash is visible on the board. */
static void fault_halt(void) {
  __disable_irq();
  LED_ERR_PORT->BSRR = LED_ERR_PIN;
  while (1) { }
}
void NMI_Handler(void)        { fault_halt(); }
void HardFault_Handler(void)  { fault_halt(); }
void MemManage_Handler(void)  { fault_halt(); }
void BusFault_Handler(void)   { fault_halt(); }
void UsageFault_Handler(void) { fault_halt(); }
void SVC_Handler(void)        { }
void DebugMon_Handler(void)   { }
void PendSV_Handler(void)     { }
void SysTick_Handler(void)    { HAL_IncTick(); }
void USB_LP_IRQHandler(void)  { HAL_PCD_IRQHandler(&hpcd_USB_FS); }
