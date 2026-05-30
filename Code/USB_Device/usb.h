#ifndef _USB_H_
#define _USB_H_

#include <string.h>

#include "../Public/CH552.H"
#include "hid_code.h"

/* ======================= USB 字节序转换 ======================= */

#define HBYTE(c)    (((c) >> 8) & 0xff)
#define LBYTE(c)    ((c) & 0xff)
#define TO2BYTES(c) LBYTE((c)), HBYTE((c))

/* ======================= VID & PID & 版本号 ======================= */

#define VID         (0X3062)
#define PID         (0X4702)
#define VER         (0X0120)

/* ======================= 端点大小 ======================= */

#define EP0_SIZE    (64)
#define EP2_SIZE    (64)

/* ======================= 端点缓冲区 ======================= */

extern UINT8X ep0_buff[66];
extern UINT8X ep2_buff[66];

#define UsbSetupBuf ((PUSB_SETUP_REQ)ep0_buff)

/* ======================= USB 状态标志 ======================= */

extern UINT8I SetupReq, SetupLen, Ready, Count, FLAG, UsbConfig;
extern PUINT8 pDescr;

/* ======================= 键盘 LED 状态 ======================= */

extern UINT8I num_lock, caps_lock;

/* ======================= 描述符大小常量 ======================= */
/* 注：使用常量而非 sizeof 操作 extern 数组，避免 C51 编译器 warning C198 */

#define DESC_DEVICE_SIZE    (18)
#define DESC_CONFIG_SIZE    (34)       // 9 + 9 + 9 + 7
#define DESC_REPORT_SIZE    (90)       // 65 (Key) + 25 (Consumer)
#define DESC_LANG_SIZE      (4)
#define DESC_MANUF_SIZE     (10)
#define DESC_PRODUCE_SIZE   (30)

/* ======================= 描述符外部声明 ======================= */

extern char code desc_device[];
extern char code desc_config[];
extern char code desc_report[];
extern char code desc_lang[];
extern char code desc_manuf[];
extern char code desc_produce[];
extern UINT8X Ser_Des[30];

/* ======================= 芯片 ID 读取 ======================= */
/* 从 Code Flash 指定地址读取芯片唯一 ID */
#define CHIP_ID_CODE  (*((UINT8 code *)ROM_CHIP_ID_HX))

/* ======================= 函数声明 ======================= */

void get_id_Serial(UINT8 *p);
void drv_usb_init(void);
void drv_usb_write_ep2(char *buf, unsigned char len);
void usb_handler(void);

/* ======================= HID 报告缓冲区 ======================= */
/* HID 键盘报告 (8字节): [modifier, reserved, key0, key1, key2, key3, key4, key5] */
extern UINT8 xdata HIDKey[8];
/* HID 消费者报告 (2字节): 16 位 consumer usage value */
extern UINT8 xdata HIDConsumer[2];

void HIDValueHandle(void);
void HIDValueHandleConsumer(void);
void drv_send_consumer(UINT8 usage);
void USBDeviceInit(void);

#endif