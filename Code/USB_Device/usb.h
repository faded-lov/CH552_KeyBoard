#ifndef _USB_H_
#define _USB_H_

#include <string.h>

#include "../Public/CH552.H"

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

extern UINT8 SetupReq, SetupLen, Ready, Count, FLAG, UsbConfig;
extern PUINT8 pDescr;

/* ======================= 键盘 LED 状态 ======================= */

extern UINT8 num_lock, caps_lock;

/* ======================= 描述符大小常量 ======================= */
/* 注：使用常量而非 sizeof 操作 extern 数组，避免 C51 编译器 warning C198 */

#define DESC_DEVICE_SIZE    (18)
#define DESC_CONFIG_SIZE    (34)       // 9 + 9 + 9 + 7
#define DESC_REPORT_SIZE    (146)      // 65 (Key) + 25 (Consumer) + 56 (Dial)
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

#endif