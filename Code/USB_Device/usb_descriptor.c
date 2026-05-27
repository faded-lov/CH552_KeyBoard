#include "usb.h"

/* ======================= 报告描述符 ======================= */

char code desc_report[] = {
    /* keyboared */
    0x05, 0x01,  // USAGE_PAGE (Generic Desktop)
    0x09, 0x06,  // USAGE (Keyboard)
    0xa1, 0x01,  // COLLECTION (Application)
    0x85, 0x01,  // Report ID (1) <-- 之后的上报键值依赖此 ID
    0x05, 0x07,  // USAGE_PAGE (Keyboard)
    0x19, 0xe0,  // USAGE_MINIMUM (Keyboard LeftControl)
    0x29, 0xe7,  // USAGE_MAXIMUM (Keyboard Right GUI)
    0x15, 0x00,  // LOGICAL_MINIMUM (0)
    0x25, 0x01,  // LOGICAL_MAXIMUM (1)
    0x75, 0x01,  // REPORT_SIZE (1)
    0x95, 0x08,  // REPORT_COUNT (8)
    0x81, 0x02,  // INPUT (Data,Var,Abs)
    0x95, 0x01,  // REPORT_COUNT (1)
    0x75, 0x08,  // REPORT_SIZE (8)
    0x81, 0x03,  // INPUT (Cnst,Var,Abs)
    0x95, 0x05,  // REPORT_COUNT (5)
    0x75, 0x01,  // REPORT_SIZE (1)
    0x05, 0x08,  // USAGE_PAGE (LEDs)
    0x19, 0x01,  // USAGE_MINIMUM (Num Lock)
    0x29, 0x05,  // USAGE_MAXIMUM (Kana)
    0x91, 0x02,  // OUTPUT (Data,Var,Abs)
    0x95, 0x01,  // REPORT_COUNT (1)
    0x75, 0x03,  // REPORT_SIZE (3)
    0x91, 0x03,  // OUTPUT (Cnst,Var,Abs)
    0x95, 0x06,  // REPORT_COUNT (6)
    0x75, 0x08,  // REPORT_SIZE (8)
    0x15, 0x00,  // LOGICAL_MINIMUM (0)
    0x25, 0xFF,  // LOGICAL_MAXIMUM (255)
    0x05, 0x07,  // USAGE_PAGE (Keyboard)
    0x19, 0x00,  // USAGE_MINIMUM (Reserved (no event indicated))
    0x29, 0x65,  // USAGE_MAXIMUM (Keyboard Application)
    0x81, 0x00,  // INPUT (Data,Ary,Abs)
    0xc0,        // END_COLLECTION    /* 65 */

    /* consumer */
    0x05, 0x0c,        // USAGE_PAGE (Consumer Devices)
    0x09, 0x01,        // USAGE (Consumer Control)
    0xa1, 0x01,        // COLLECTION (Application)
    0x85, 0x02,        // REPORT_ID (2) <-- 之后的上报键值依赖此 ID
    0x19, 0x00,        // USAGE_MINIMUM (Unassigned)
    0x2a, 0x3c, 0x03,  // USAGE_MAXIMUM
    0x15, 0x00,        // LOGICAL_MINIMUM (0)
    0x26, 0x3c, 0x03,  // LOGICAL_MAXIMUM (828)
    0x95, 0x01,        // REPORT_COUNT (1)
    0x75, 0x10,        // REPORT_SIZE (16)
    0x81, 0x00,        // INPUT (Data,Ary,Abs)
    0xc0,              // END_COLLECTION  /* 25 */

    /* dial */
    0x05, 0x01,  // USAGE_PAGE
    0x09, 0x0e,  // USAGE (dial)
    0xa1, 0x01,  // COLLECTION (Application)
    0x85, 0x03,  // REPORT_ID (3) <-- 之后的上报键值依赖此 ID
    0x05, 0x0d,  //
    0x09, 0x21,  //
    0xa1, 0x00,  //
    0x05, 0x09,  //
    0x09, 0x01,  //
    0x95, 0x01,  //
    0x75, 0x01,  //
    0x15, 0x00,  //
    0x25, 0x01,  //
    0x81, 0x02,  //
    0x05, 0x01,  //
    0x09, 0x37,  //
    0x95, 0x01,  //
    0x75, 0x0f,  //
    0x55, 0x0f,  //
    0x65, 0x14,  //
    0x36, 0xf0,  //
    0xf1, 0x46,  //
    0x10, 0x0e,  //
    0x16, 0xf0,  //
    0xf1, 0x26,  //
    0x10, 0x0e,  //
    0x81, 0x06,  //
    0xc0, 0xC0,  /* 56 */
};

/* ======================= 设备描述符 ======================= */

char code desc_device[] = {
    0x12,              // bLength         :描述符大小．固定0x12
    0x01,              // bDescriptorType :设备描述符类型．固定0x01
    TO2BYTES(0x0200),  // bcdUSB          :USB版本：1.1--0x0110 2.0--0x0200
    0x00,              // bDeviceClass    :类型代码（由USB指定）
    0x00,              // bDeviceSubClass :子类型代码（由USB分配）
    0x00,              // bDeviceProtocol :协议代码（由USB分配）
    EP0_SIZE,          // bMaxPacketSize0 :端点0最大包的大小，全速64
    TO2BYTES(VID),     // idVendor VID    :供应商ID（由USB分配）
    TO2BYTES(PID),     // idProduct PID   :产品ID（由厂商分配）
    TO2BYTES(VER),     // bcdDevice       :设备出产编码．由厂家自行设置
    0x01,              // iManufacturer   :厂商描述符字符串索引
    0x02,              // iProduct        :产品描述符字符串索引
    0x03,              // iSerialNumber   :设备序列号字符串索引
    0x01,              // bNumConfigurations :配置数．定义设备以当前速度支持的配置数量
};

/* ======================= 配置描述符 ======================= */

char code desc_config[DESC_CONFIG_SIZE] = {
    /* 配置描述符 */
    0x09,  // bLength         :配置描述符的长度，固定0x09
    0x02,  // bDescriptorType :配置描述符编号，固定0x02
    TO2BYTES(DESC_CONFIG_SIZE),  // wTotalLength  :配置描述符集合的总长度
    0x01,               // bNumInterfaces  :该配置包含的接口数
    0x01,  // bConfiguration  :作为Set Configuration的一个参数选择配置值
    0x01,  // iConfigurationz :该配置的字符串索引。
    0xA0,  // bmAttributes    :Bit4-0保留，D7:总线供电，D6:自供电，D5:远程唤醒
    0x5A,  // bMaxPower       :最大电流量。每单位电流 2 mA

    /* 接口描述符 1 */
    0x09,  // bLength            :设备描述符的字节数大小，为0x09
    0x04,  // bDescriptorType    :描述符类型编号，固定为0x04
    0x00,  // bInterfaceNumber   :接口的编号
    0x00,  // bAlternateSetting  :备用的接口描述符编号
    0x01,  // bNumEndpoints      :该接口使用端点数，不包括端点0
    0x03,  // bInterfaceClass    :接口类型 (HID固定为3)
    0x00,  // bInterfaceSubClass :接口子类型
    0x00,  // bInterfaceProtocol :接口所遵循的协议
    0x00,  // iInterface         :描述该接口的字符串索引值

    /* HID 描述符 1 */
    0x09,              // bLength         :描述符字节数
    0x21,              // bDescriptorType :0x21 = HID描述符
    TO2BYTES(0x0111),  // bcdHID          :HID规范版本号（BCD 1.11）
    0x00,  // bCountryCode      :硬件设备所在国家的国家代码
    0x01,  // bNumDescriptors   :类别描述符数目（至少有一个报表描述符）
    0x22,  // bDescriptorType   :该类别描述符的类型 (0x22 键盘)
    TO2BYTES(DESC_REPORT_SIZE),  // wDescriptorLength:该类别描述符的总长度

    /* 端点描述符 1 */
    0x07,  // bLength          :设备描述符的字节数大小，为0x7
    0x05,  // bDescriptorType  :描述符类型编号，为0x05
    0x82,  // bEndpointAddress :端点地址及输入输出属性 IN 端点 2
    0x03,  // bmAttribute      :端点的传输类型属性 (0b11中断)
    TO2BYTES(EP2_SIZE),  // wMaxPacketSize   :端点收、发的最大包的大小
    0x01,                // bInterval        :主机查询端点的时间间隔
};

/* ======================= 字符串描述符 ======================= */

char code desc_lang[] = {0x04, 0x03, 0x09, 0x04};

char code desc_manuf[] = {0x0A, 0x03, 0xCB, 0x7A, 0x1B,
                          0x52, 0x00, 0x5F, 0x90, 0x6E};

char code desc_produce[] = {
    0x1e, 0x03, 0x70, 0x00, 0x6f, 0x00, 0x6d, 0x00, 0x69, 0x00,
    0x6e, 0x00, 0x20, 0x00, 0x6b, 0x00, 0x65, 0x00, 0x79, 0x00,
    0x62, 0x00, 0x6f, 0x00, 0x61, 0x00, 0x72, 0x00, 0x64, 0x00,
};

UINT8X Ser_Des[30];  // 由单片机唯一ID生成的设备序列号字符串

/* ======================= 序列号生成 ======================= */

/* HEX 数字转 ASCII 字符 */
static UINT8 dec2hex(UINT8 num)
{
    return (num < 10) ? num + '0' : num + '7';
}

/* 利用芯片内部唯一 ID 生成 USB 序列号字符串（UNICODE 编码） */
void get_id_Serial(UINT8 *p)
{
    UINT8 code *id;
    UINT8 i;
    id = ROM_CHIP_ID_HX;

    p[0] = 0x1E;
    p[1] = 0x03;

    p[2] = dec2hex(CHIP_ID_CODE >> 4);
    p[3] = 0;
    p[4] = dec2hex(CHIP_ID_CODE & 0x0f);
    p[5] = 0;
    for (i = 0; i < 6; i++) {
        p[6 + 4 * i + 0] = dec2hex(id[i] >> 4);
        p[6 + 4 * i + 1] = 0;
        p[6 + 4 * i + 2] = dec2hex(id[i] & 0x0f);
        p[6 + 4 * i + 3] = 0;
    }
}