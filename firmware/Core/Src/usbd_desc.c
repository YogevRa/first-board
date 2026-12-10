/* USB descriptors: the board shows up as "first-board v1.0" virtual COM port. */
#include "usbd_core.h"
#include "usbd_desc.h"
#include "usbd_conf.h"
#include "usbd_ctlreq.h"

#define USBD_VID                0x0483   /* STMicroelectronics */
#define USBD_PID                0x5740   /* ST Virtual COM Port */
#define USBD_LANGID_STRING      1033
#define USBD_MANUFACTURER_STR   "Yogev Raz"
#define USBD_PRODUCT_STR        "first-board v1.0"
#define USBD_CONFIGURATION_STR  "CDC Config"
#define USBD_INTERFACE_STR      "CDC Interface"
#define USB_SIZ_STRING_SERIAL   0x1A

static uint8_t *DeviceDesc(USBD_SpeedTypeDef speed, uint16_t *length);
static uint8_t *LangIDDesc(USBD_SpeedTypeDef speed, uint16_t *length);
static uint8_t *ManufacturerDesc(USBD_SpeedTypeDef speed, uint16_t *length);
static uint8_t *ProductDesc(USBD_SpeedTypeDef speed, uint16_t *length);
static uint8_t *SerialDesc(USBD_SpeedTypeDef speed, uint16_t *length);
static uint8_t *ConfigDesc(USBD_SpeedTypeDef speed, uint16_t *length);
static uint8_t *InterfaceDesc(USBD_SpeedTypeDef speed, uint16_t *length);

USBD_DescriptorsTypeDef FS_Desc = {
  DeviceDesc, LangIDDesc, ManufacturerDesc, ProductDesc, SerialDesc, ConfigDesc, InterfaceDesc
};

__ALIGN_BEGIN static uint8_t DeviceDescBuf[USB_LEN_DEV_DESC] __ALIGN_END = {
  0x12, USB_DESC_TYPE_DEVICE, 0x00, 0x02,   /* bcdUSB 2.00 */
  0x02, 0x02, 0x00,                         /* class CDC, subclass ACM, protocol none */
  USB_MAX_EP0_SIZE,
  LOBYTE(USBD_VID), HIBYTE(USBD_VID), LOBYTE(USBD_PID), HIBYTE(USBD_PID),
  0x00, 0x02,                               /* bcdDevice 2.00 */
  USBD_IDX_MFC_STR, USBD_IDX_PRODUCT_STR, USBD_IDX_SERIAL_STR,
  USBD_MAX_NUM_CONFIGURATION
};
__ALIGN_BEGIN static uint8_t LangIDBuf[USB_LEN_LANGID_STR_DESC] __ALIGN_END = {
  USB_LEN_LANGID_STR_DESC, USB_DESC_TYPE_STRING, LOBYTE(USBD_LANGID_STRING), HIBYTE(USBD_LANGID_STRING)
};
__ALIGN_BEGIN static uint8_t StrDesc[USBD_MAX_STR_DESC_SIZ] __ALIGN_END;
__ALIGN_BEGIN static uint8_t SerialBuf[USB_SIZ_STRING_SERIAL] __ALIGN_END = { USB_SIZ_STRING_SERIAL, USB_DESC_TYPE_STRING };

static uint8_t *DeviceDesc(USBD_SpeedTypeDef speed, uint16_t *length) {
  (void)speed; *length = sizeof(DeviceDescBuf); return DeviceDescBuf;
}
static uint8_t *LangIDDesc(USBD_SpeedTypeDef speed, uint16_t *length) {
  (void)speed; *length = sizeof(LangIDBuf); return LangIDBuf;
}
static uint8_t *ManufacturerDesc(USBD_SpeedTypeDef speed, uint16_t *length) {
  (void)speed; USBD_GetString((uint8_t *)USBD_MANUFACTURER_STR, StrDesc, length); return StrDesc;
}
static uint8_t *ProductDesc(USBD_SpeedTypeDef speed, uint16_t *length) {
  (void)speed; USBD_GetString((uint8_t *)USBD_PRODUCT_STR, StrDesc, length); return StrDesc;
}
static uint8_t *ConfigDesc(USBD_SpeedTypeDef speed, uint16_t *length) {
  (void)speed; USBD_GetString((uint8_t *)USBD_CONFIGURATION_STR, StrDesc, length); return StrDesc;
}
static uint8_t *InterfaceDesc(USBD_SpeedTypeDef speed, uint16_t *length) {
  (void)speed; USBD_GetString((uint8_t *)USBD_INTERFACE_STR, StrDesc, length); return StrDesc;
}

/* Serial number = 12 hex digits made from the chip's unique ID (as CubeMX does). */
static void IntToUnicode(uint32_t value, uint8_t *pbuf, uint8_t len) {
  for (uint8_t i = 0; i < len; i++) {
    uint8_t d = (uint8_t)(value >> 28);
    pbuf[2 * i] = (d < 0xA) ? (uint8_t)(d + '0') : (uint8_t)(d + 'A' - 10);
    pbuf[2 * i + 1] = 0;
    value <<= 4;
  }
}
static uint8_t *SerialDesc(USBD_SpeedTypeDef speed, uint16_t *length) {
  (void)speed;
  uint32_t id0 = *(uint32_t *)(UID_BASE) + *(uint32_t *)(UID_BASE + 8U);
  uint32_t id1 = *(uint32_t *)(UID_BASE + 4U);
  IntToUnicode(id0, &SerialBuf[2], 8);
  IntToUnicode(id1, &SerialBuf[18], 4);
  *length = USB_SIZ_STRING_SERIAL;
  return SerialBuf;
}
