/**
 * @file    key.h
 * @author  faded_lov (1524547645@qq.com)
 * @brief   按键模块头文件 - 包含按键相关类型定义、结构体、枚举和函数声明
 * @version 0.1
 * @date    2026-05-28
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#ifndef _KEY_H_
#define _KEY_H_

#include "../Public/CH552.H"
#include "../Public/DEBUG.H"
#include "../USB_Device/usb.h"

/* ======================= 按键数量定义 ======================= */
#define KEY_MAX_NUM 9 // 最大按键数量

/* ======================= 按键消息枚举 ======================= */
/**
 * @brief 按键消息定义 (索引号)
 */
typedef enum {
    KEY_D1 = 0, // 按键1
    KEY_D2,     // 按键2
    KEY_D3,     // 按键3
    KEY_D4,     // 按键4
    KEY_D5,     // 按键5
    KEY_D6,     // 按键6
    EC11_DOWN,  // 按键7 (EC11按下)
    EC11_CW,    // EC11顺时针
    EC11_CCW,   // EC11逆时针
} KeyMsg_t;

/* ======================= 按键类型枚举 ======================= */
/**
 * @brief 按键类型定义
 */
typedef enum {
    KEY_TYPE_NORMAL = 1, // 普通按键
    KEY_TYPE_MEDIA,      // 多媒体键
} KeyType_t;

/**
 * @brief 按键按下状态枚举
 */
typedef enum {
    KEY_DOWN = 0, // 按键按下
    KEY_UP   = 1, // 按键松开
} KeyDown_t;

/* ======================= 按键状态结构体 ======================= */
typedef struct {
    KeyType_t type;   // 当前按键类型
    UINT8 keycode[2]; // 键码值 [0]: 组合键(normal)/无功能(media) [1]: 键值
} KeyConfig_t;

/**
 * @brief 按键状态管理结构体
 */
typedef struct {
    UINT8 state_now;  // 按键当前状态
    UINT8 state_last; // 按键上次状态
    KeyConfig_t key_config; // 按键配置
} xdata Key_t;

/* ======================= 按键引脚定义 ======================= */
/**
 * @brief 矩阵按键引脚定义
 */
sbit key1 = P3 ^ 2;
sbit key2 = P1 ^ 4;
sbit key3 = P1 ^ 5;
sbit key4 = P1 ^ 6;
sbit key5 = P1 ^ 7;
sbit key6 = P1 ^ 1;

/**
 * @brief EC11 旋转编码器引脚
 */
sbit EC11_D = P3 ^ 3;
sbit EC11_B = P3 ^ 0;
sbit EC11_A = P3 ^ 1;

#define GET_KEY_PIN(i) \
    ((i)==0 ? key1 : (i)==1 ? key2 : (i)==2 ? key3 : \
     (i)==3 ? key4 : (i)==4 ? key5 : (i)==5 ? key6 : \
     (i)==6 ? EC11_D : (i)==7 ? EC11_B : (i)==8 ? EC11_A :1)

/* ======================= 按键状态变量 ======================= */
extern xdata Key_t keys[KEY_MAX_NUM];
extern UINT8X key_pressed[KEY_MAX_NUM];     // 按键按下状态数组, 1:按下, 0:松开
extern UINT8I key_state_changed;            // 普通键状态变化标志 (idata)
extern UINT8I media_state_changed;          // 媒体键状态变化标志 (idata)
extern UINT8X ec11_rotated;                // EC11 旋转方向 (0=无, EC11_CW, EC11_CCW)

/* ======================= 函数声明 ======================= */

void key_init(void);
void key_scan(void);
void key_send_report(void);

#endif /* _KEY_H_ */
