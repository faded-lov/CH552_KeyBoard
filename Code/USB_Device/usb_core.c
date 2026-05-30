#include "usb.h"
#include "../Public/DEBUG.H"

/* ======================= 端点缓冲区（固定地址） ======================= */

UINT8X ep0_buff[66] _at_(0);
UINT8X ep2_buff[66] _at_(66);

/* ======================= USB 全局标志 ======================= */

UINT8I SetupReq, SetupLen, Ready, Count, FLAG, UsbConfig;
PUINT8 pDescr;

/* ======================= HID 报告缓冲区 ======================= */

UINT8 xdata HIDKey[8] = {0};
UINT8 xdata HIDConsumer[2] = {0};

/* ======================= HID 报告发送函数 ======================= */

/* 静态 xdata 缓冲区，避免占用宝贵的 data 空间 */
static UINT8 xdata _hid_buf[9];

void USBDeviceInit(void)
{
    drv_usb_init();
}

void HIDValueHandle(void)
{
    _hid_buf[0] = 0x01;  // Report ID (keyboard)
    _hid_buf[1] = HIDKey[0];  // modifier
    _hid_buf[2] = HIDKey[1];  // reserved
    _hid_buf[3] = HIDKey[2];  // key0
    _hid_buf[4] = HIDKey[3];  // key1
    _hid_buf[5] = HIDKey[4];  // key2
    _hid_buf[6] = HIDKey[5];  // key3
    _hid_buf[7] = HIDKey[6];  // key4
    _hid_buf[8] = HIDKey[7];  // key5
    drv_usb_write_ep2(_hid_buf, 9);
}

void HIDValueHandleConsumer(void)
{
    _hid_buf[0] = 0x02;  // Report ID (consumer)
    _hid_buf[1] = HIDConsumer[0];  // consumer low byte
    _hid_buf[2] = HIDConsumer[1];  // consumer high byte
    drv_usb_write_ep2(_hid_buf, 3);
}

/**
 * @brief 消费者报告发送辅助函数
 * @param usage 消费者 Usage Code（低字节），高字节固定为 0
 * @note 自动处理 Ready/USBDeviceInit，发送后清空 HIDConsumer
 */
void drv_send_consumer(UINT8 usage)
{
    HIDConsumer[0] = usage;
    HIDConsumer[1] = 0;
    if (Ready)
        HIDValueHandleConsumer();
    else
        USBDeviceInit();
    HIDConsumer[0] = 0;
    HIDConsumer[1] = 0;
}

/* ======================= 键盘 LED 状态 ======================= */

UINT8I num_lock, caps_lock;

/* ======================= USB 初始化 ======================= */

void drv_usb_init(void)
{
    get_id_Serial(Ser_Des);

    SetupReq = 0;
    SetupLen = 0;
    Ready = 0;
    Count = 0;
    UsbConfig = 0;

    IE_USB = 0;       // 关闭USB使能
    USB_CTRL = 0x06;  // 清除USB控制寄存器
    UDEV_CTRL = 0x00;

    USB_CTRL = 0x00;  // 先设定USB设备模式
    UDEV_CTRL = 0x80;
    UDEV_CTRL |= bUD_PD_DIS;  // 禁止DP/DM下拉电阻

    UDEV_CTRL &= ~bUD_LOW_SPEED;  // 选择全速12M模式，默认方式
    USB_CTRL &= ~bUC_LOW_SPEED;

    UEP0_DMA = ep0_buff;  // 端点0数据传输地址
    UEP2_DMA = ep2_buff;  // 端点2数据传输地址

    UEP0_T_LEN = 0;  // 端点0清零
    UEP2_T_LEN = 0;  // 端点2清零

    UEP2_3_MOD |= bUEP2_TX_EN;     // 端点2发送使能
    UEP2_3_MOD &= ~bUEP2_BUF_MOD;  // 端点2单64字节发送缓冲区(IN)
    UEP2_CTRL = bUEP_AUTO_TOG | UEP_T_RES_NAK | UEP_R_RES_ACK;
    // 端点2自动翻转同步标志位，IN事务返回NAK，OUT返回ACK

    USB_DEV_AD = 0x00;
    USB_CTRL |= bUC_DEV_PU_EN | bUC_INT_BUSY | bUC_DMA_EN;
    // 启动USB设备及DMA，在中断期间中断标志未清除前自动返回NAK
    UDEV_CTRL |= bUD_PORT_EN;  // 允许USB端口
    USB_INT_FG = 0xFF;         // 清中断标志
    USB_INT_EN = bUIE_SUSPEND | bUIE_TRANSFER | bUIE_BUS_RST;
    IE_USB = 1;
}

/* ======================= 端点 2 数据发送 ======================= */

void drv_usb_write_ep2(char *buf, unsigned char len)
{
    UINT16 timeout = 0;
    while ((UEP2_CTRL & MASK_UEP_T_RES) == UEP_T_RES_ACK)
    {
        if (++timeout > 30000)
            break;
        if ((timeout & 0xFF) == 0)
            CH552WDTFeed(0);  // 防止超时等待期间看门狗复位
    }
    len = (len > EP2_SIZE) ? EP2_SIZE : len;
    memcpy(ep2_buff, buf, len);
    UEP2_T_LEN = len;
    UEP2_CTRL = UEP2_CTRL & ~MASK_UEP_T_RES | UEP_T_RES_ACK;
    CH552WDTFeed(0);  // 发送后及时喂狗
}

/* ======================= USB 中断处理 ======================= */

void usb_handler(void) interrupt INT_NO_USB using 1
{
    UINT8 len;

    if (UIF_TRANSFER)  // USB传输完成标志
    {
        switch (USB_INT_ST & (MASK_UIS_TOKEN | MASK_UIS_ENDP))
        {
            case UIS_TOKEN_IN | 2:  // endpoint 2# 端点批量上传
                UEP2_T_LEN = 0;     // 预使用发送长度一定要清空
                UEP2_CTRL = UEP2_CTRL & ~MASK_UEP_T_RES | UEP_T_RES_NAK;
                FLAG = 1;
                break;

            case UIS_TOKEN_OUT | 2:  // endpoint 2# 端点批量下传
                if (U_TOG_OK)        // 不同步的数据包将丢弃
                {
                }
                break;

            case UIS_TOKEN_SETUP | 0:  // SETUP事务
                len = USB_RX_LEN;

                if (len == (sizeof(USB_SETUP_REQ)))
                {
                    if (UsbSetupBuf->wLengthH)  // 请求可能会超255
                        SetupLen = 0xff;
                    else
                        SetupLen = UsbSetupBuf->wLengthL;
                    len = 0;  // 默认为成功并且上传0长度
                    SetupReq = UsbSetupBuf->bRequest;

                    if ((UsbSetupBuf->bRequestType & USB_REQ_TYP_MASK) !=
                        USB_REQ_TYP_STANDARD) /* HID类命令 */
                    {
                        switch (SetupReq)
                        {
                            case HID_GET_REPORT:
                                break;
                            case HID_GET_IDLE:
                                break;
                            case HID_GET_PROTOCOL:
                                break;
                            case HID_SET_REPORT:
                                break;
                            case HID_SET_IDLE:
                                UEP0_T_LEN = 0;
                                break;
                            case HID_SET_PROTOCOL:
                                break;
                            default:
                                len = 0xFF; /* 命令不支持 */
                                break;
                        }

                        if (SetupLen > len) {
                            SetupLen = len;  // 限制总长度
                        }
                    }
                    else  // 标准请求
                    {
                        switch (SetupReq)  // 请求码
                        {
                            case USB_GET_DESCRIPTOR:
                                switch (UsbSetupBuf->wValueH)
                                {
                                    case 1:  // 设备描述符
                                        pDescr = desc_device;
                                        len = DESC_DEVICE_SIZE;
                                        break;

                                    case 2:  // 配置描述符
                                        pDescr = desc_config;
                                        len = DESC_CONFIG_SIZE;
                                        break;

                                    case 3:  // 字符串描述符
                                        switch (UsbSetupBuf->wValueL)
                                        {
                                            case 0:  // 语言描述符
                                                pDescr = desc_lang;
                                                len = DESC_LANG_SIZE;
                                                break;
                                            case 1:  // 制造商描述符
                                                pDescr = desc_manuf;
                                                len = DESC_MANUF_SIZE;
                                                break;
                                            case 2:  // 产品描述字符串
                                                pDescr = desc_produce;
                                                len = DESC_PRODUCE_SIZE;
                                                break;
                                            default:  // 产品序列号
                                                pDescr = Ser_Des;
                                                len = sizeof(Ser_Des);
                                                break;
                                        }
                                        break;

                                    case 0x22:  // 报表描述符
                                        pDescr = desc_report;
                                        len = DESC_REPORT_SIZE;
                                        break;

                                    default:
                                        len = 0xff;  // 不支持的命令或者出错
                                        break;
                                }

                                if (SetupLen > len) {
                                    SetupLen = len;  // 限制总长度
                                }

                                len = SetupLen >= EP0_SIZE
                                          ? EP0_SIZE
                                          : SetupLen;  // 本次传输长度
                                memcpy(ep0_buff, pDescr, len);  // 加载上传数据
                                SetupLen -= len;
                                pDescr += len;
                                break;

                            case USB_SET_ADDRESS:
                                SetupLen = UsbSetupBuf->wValueL;  // 暂存USB设备地址
                                break;

                            case USB_GET_CONFIGURATION:
                                ep0_buff[0] = UsbConfig;
                                if (SetupLen >= 1) {
                                    len = 1;
                                }
                                break;

                            case USB_SET_CONFIGURATION:
                                UsbConfig = UsbSetupBuf->wValueL;
                                if (UsbConfig) Ready = 1;  // 枚举完成
                                break;

                            case USB_GET_STATUS:
                                ep0_buff[0] = 0x00;
                                ep0_buff[1] = 0x00;
                                len = (SetupLen >= 2) ? 2 : SetupLen;
                                break;

                            case 0x0A:
                                break;

                            case USB_CLEAR_FEATURE:  // Clear Feature
                                if ((UsbSetupBuf->bRequestType &
                                     USB_REQ_RECIP_MASK) ==
                                    USB_REQ_RECIP_ENDP)  // 端点
                                {
                                    switch (UsbSetupBuf->wIndexL)
                                    {
                                        case 0x82:
                                            UEP2_CTRL =
                                                UEP2_CTRL & ~(bUEP_T_TOG |
                                                              MASK_UEP_T_RES) |
                                                UEP_T_RES_NAK;
                                            break;
                                        case 0x02:
                                            UEP2_CTRL =
                                                UEP2_CTRL & ~(bUEP_T_TOG |
                                                              MASK_UEP_T_RES) |
                                                UEP_T_RES_NAK;
                                            break;
                                        default:
                                            len = 0xFF;
                                            break;
                                    }
                                } else {
                                    len = 0xFF;
                                }
                                break;

                            case USB_SET_FEATURE:  // Set Feature
                                if ((UsbSetupBuf->bRequestType & 0x1F) == 0x00)
                                {
                                    if ((((UINT16)UsbSetupBuf->wValueH << 8) |
                                         UsbSetupBuf->wValueL) == 0x01)
                                    {
                                        if (desc_config[7] & 0x20) {
                                            /* 设置唤醒使能标志 */
                                        } else {
                                            len = 0xFF;
                                        }
                                    } else {
                                        len = 0xFF;
                                    }
                                }
                                else if ((UsbSetupBuf->bRequestType & 0x1F) ==
                                         0x02)
                                {
                                    if ((((UINT16)UsbSetupBuf->wValueH << 8) |
                                         UsbSetupBuf->wValueL) == 0x00)
                                    {
                                        switch (
                                            ((UINT16)UsbSetupBuf->wIndexH << 8) |
                                            UsbSetupBuf->wIndexL)
                                        {
                                            case 0x82:
                                                UEP2_CTRL =
                                                    UEP2_CTRL & (~bUEP_T_TOG) |
                                                    UEP_T_RES_STALL;
                                                break;
                                            case 0x02:
                                                UEP2_CTRL =
                                                    UEP2_CTRL & (~bUEP_R_TOG) |
                                                    UEP_R_RES_STALL;
                                                break;
                                            default:
                                                len = 0xFF;
                                                break;
                                        }
                                    } else {
                                        len = 0xFF;
                                    }
                                } else {
                                    len = 0xFF;
                                }
                                break;

                            default:
                                len = 0xFF;
                                break;
                        }
                    }

                    /* SETUP 处理结果响应：
                       len==0xFF → STALL；
                       len<=EP0_SIZE → 上传数据或0长度状态包；
                       否则 → 预置0长度包，等待后续IN/OUT */
                    if (len == 0xFF) {
                        SetupReq = 0xFF;
                        UEP0_CTRL = bUEP_R_TOG | bUEP_T_TOG |
                                    UEP_R_RES_STALL | UEP_T_RES_STALL;
                    } else if (len <= EP0_SIZE) {
                        UEP0_T_LEN = len;
                        UEP0_CTRL = bUEP_R_TOG | bUEP_T_TOG |
                                    UEP_R_RES_ACK | UEP_T_RES_ACK;
                    } else {
                        UEP0_T_LEN = 0;
                        UEP0_CTRL = bUEP_R_TOG | bUEP_T_TOG |
                                    UEP_R_RES_ACK | UEP_T_RES_ACK;
                    }
                } else {
                    UEP0_T_LEN = 0xFF;
                    UEP0_CTRL = bUEP_R_TOG | bUEP_T_TOG |
                                UEP_R_RES_STALL | UEP_T_RES_STALL;
                }
                break;

            case UIS_TOKEN_IN | 0:  // endpoint 0 IN
                switch (SetupReq)
                {
                    case USB_GET_DESCRIPTOR:
                    case HID_GET_REPORT:
                        len = SetupLen >= EP0_SIZE ? EP0_SIZE : SetupLen;
                        memcpy(ep0_buff, pDescr, len);
                        SetupLen -= len;
                        pDescr += len;
                        UEP0_T_LEN = len;
                        UEP0_CTRL ^= bUEP_T_TOG;
                        break;

                    case USB_SET_ADDRESS:
                        USB_DEV_AD = USB_DEV_AD & bUDA_GP_BIT | SetupLen;
                        UEP0_CTRL = UEP_R_RES_ACK | UEP_T_RES_NAK;
                        break;

                    default:
                        UEP0_T_LEN = 0;
                        UEP0_CTRL = UEP_R_RES_ACK | UEP_T_RES_NAK;
                        break;
                }
                break;

            case UIS_TOKEN_OUT | 0:  // endpoint 0 OUT
                if (USB_RX_LEN == 2 && ep0_buff[0] == 1)
                {
                    if (ep0_buff[1] & 1) { num_lock = 1; }  // Num Lock
                    else                 { num_lock = 0; }

                    if (ep0_buff[1] & 2) { caps_lock = 1; }  // Caps Lock
                    else                 { caps_lock = 0; }
                }
                UEP0_CTRL ^= bUEP_R_TOG;
                break;

            default:
                break;
        }

        UIF_TRANSFER = 0;  // 清中断标志
    }

    if (UIF_BUS_RST)  // USB总线复位
    {
        UEP0_CTRL = UEP_R_RES_ACK | UEP_T_RES_NAK;
        UEP2_CTRL = bUEP_AUTO_TOG | UEP_T_RES_NAK | UEP_R_RES_ACK;
        USB_DEV_AD = 0x00;
        Ready = 0;     // 清除就绪状态，等待重新枚举
        UIF_SUSPEND = 0;
        UIF_TRANSFER = 0;
        UIF_BUS_RST = 0;
    }

    if (UIF_SUSPEND)  // USB总线挂起/唤醒完成
    {
        UIF_SUSPEND = 0;
    } else {
        USB_INT_FG = 0xFF;  // 清所有中断标志
    }
}