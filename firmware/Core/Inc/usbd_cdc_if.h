#ifndef USBD_CDC_IF_H
#define USBD_CDC_IF_H
#include "usbd_cdc.h"
#include <stdint.h>

extern USBD_CDC_ItfTypeDef USBD_Interface_fops_FS;
extern USBD_HandleTypeDef hUsbDeviceFS;

void    MX_USB_Device_Init(void);
int     cdc_ready(void);              /* enumerated and a terminal has the port open (DTR) */
int     cdc_dtr_rising(void);         /* returns 1 once, after a terminal opens the port   */
void    cdc_write(const char *s);     /* blocking with timeout, drops text if no terminal  */
int     cdc_getc(void);               /* -1 if nothing received                            */
#endif
