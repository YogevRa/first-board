/* USB CDC (virtual COM port) interface: line state, RX ring buffer, blocking TX. */
#include "main.h"
#include "usbd_core.h"
#include "usbd_desc.h"
#include "usbd_cdc_if.h"
#include <string.h>

USBD_HandleTypeDef hUsbDeviceFS;

static uint8_t rx_pkt[CDC_DATA_FS_MAX_PACKET_SIZE];
static uint8_t tx_buf[CDC_DATA_FS_MAX_PACKET_SIZE];

#define RX_RING 128U
static volatile uint8_t  rx_ring[RX_RING];
static volatile uint16_t rx_head, rx_tail;

static volatile uint8_t dtr;
static volatile uint8_t dtr_event;
static uint8_t line_coding[7] = { 0x00, 0xC2, 0x01, 0x00, 0x00, 0x00, 0x08 }; /* 115200 8N1 */

static int8_t CDC_Init_FS(void) {
  USBD_CDC_SetTxBuffer(&hUsbDeviceFS, tx_buf, 0);
  USBD_CDC_SetRxBuffer(&hUsbDeviceFS, rx_pkt);
  return USBD_OK;
}
static int8_t CDC_DeInit_FS(void) { dtr = 0; return USBD_OK; }

static int8_t CDC_Control_FS(uint8_t cmd, uint8_t *pbuf, uint16_t length) {
  (void)length;
  switch (cmd) {
    case CDC_SET_LINE_CODING:
      memcpy(line_coding, pbuf, sizeof(line_coding));
      break;
    case CDC_GET_LINE_CODING:
      memcpy(pbuf, line_coding, sizeof(line_coding));
      break;
    case CDC_SET_CONTROL_LINE_STATE: {
      /* zero-length request: pbuf points to the setup packet, DTR = bit 0 of wValue */
      USBD_SetupReqTypedef *req = (USBD_SetupReqTypedef *)pbuf;
      uint8_t new_dtr = (uint8_t)(req->wValue & 0x0001U);
      if (new_dtr && !dtr) dtr_event = 1;
      dtr = new_dtr;
      break;
    }
    default:
      break;
  }
  return USBD_OK;
}

static int8_t CDC_Receive_FS(uint8_t *Buf, uint32_t *Len) {
  for (uint32_t i = 0; i < *Len; i++) {
    uint16_t next = (uint16_t)((rx_head + 1U) % RX_RING);
    if (next == rx_tail) break;               /* ring full: drop the rest */
    rx_ring[rx_head] = Buf[i];
    rx_head = next;
  }
  USBD_CDC_SetRxBuffer(&hUsbDeviceFS, rx_pkt);
  USBD_CDC_ReceivePacket(&hUsbDeviceFS);
  return USBD_OK;
}

static int8_t CDC_TransmitCplt_FS(uint8_t *Buf, uint32_t *Len, uint8_t epnum) {
  (void)Buf; (void)Len; (void)epnum;
  return USBD_OK;
}

USBD_CDC_ItfTypeDef USBD_Interface_fops_FS = {
  CDC_Init_FS, CDC_DeInit_FS, CDC_Control_FS, CDC_Receive_FS, CDC_TransmitCplt_FS
};

void MX_USB_Device_Init(void) {
  if (USBD_Init(&hUsbDeviceFS, &FS_Desc, DEVICE_FS) != USBD_OK) Error_Handler();
  if (USBD_RegisterClass(&hUsbDeviceFS, &USBD_CDC) != USBD_OK) Error_Handler();
  if (USBD_CDC_RegisterInterface(&hUsbDeviceFS, &USBD_Interface_fops_FS) != USBD_OK) Error_Handler();
  if (USBD_Start(&hUsbDeviceFS) != USBD_OK) Error_Handler();
}

int cdc_ready(void) {
  return (hUsbDeviceFS.dev_state == USBD_STATE_CONFIGURED) && dtr;
}

int cdc_dtr_rising(void) {
  if (dtr_event) { dtr_event = 0; return 1; }
  return 0;
}

static USBD_CDC_HandleTypeDef *cdc_handle(void) {
  return (USBD_CDC_HandleTypeDef *)hUsbDeviceFS.pClassData;
}

/* Send text in 64-byte packets. Gives up after 50 ms per packet so a stuck
   host can never freeze the main loop. */
void cdc_write(const char *s) {
  uint32_t len = strlen(s);
  while (len > 0U) {
    if (!cdc_ready()) return;
    USBD_CDC_HandleTypeDef *h = cdc_handle();
    if (h == NULL) return;
    uint32_t t0 = HAL_GetTick();
    while (h->TxState != 0U) {
      if ((HAL_GetTick() - t0) > 50U) return;
    }
    uint32_t n = (len > sizeof(tx_buf)) ? sizeof(tx_buf) : len;
    memcpy(tx_buf, s, n);
    USBD_CDC_SetTxBuffer(&hUsbDeviceFS, tx_buf, n);
    if (USBD_CDC_TransmitPacket(&hUsbDeviceFS) != USBD_OK) return;
    s += n;
    len -= n;
  }
}

int cdc_getc(void) {
  if (rx_head == rx_tail) return -1;
  uint8_t c = rx_ring[rx_tail];
  rx_tail = (uint16_t)((rx_tail + 1U) % RX_RING);
  return c;
}
