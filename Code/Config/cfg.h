/**
 * @file    cfg.h
 * @brief   配置管理头文件 - Data Flash 参数读写
 * @version 0.1
 * @date    2026-05-29
 */

#ifndef __CFG_H
#define __CFG_H

#include "../Public/CH552.H"
#include "../Key/key.h"
#include "../WS2812/rgb.h"

/* ======================= 配置有效标志 ======================= */
#define CFG_TARGET_FLAG     0x7A    // 写入此值表示 Data Flash 配置有效
                                    // 0xFF=未写入, 其他值=版本/内容不匹配

/* ======================= Data Flash 偏移地址定义 ======================= */
//
// 整体布局 (64 字节):
//   [0]     valid_flag  (1B)
//   [1]     version     (1B)
//   [2-3]   reserved0   (2B)
//   [4-9]   RGB 配置     (6B)
//   [10-13] reserved1   (4B)  ← 不同类配置间隔
//   [14-40] 按键配置     (27B, 9×3B)
//   [41-63] reserved2   (23B)
//
#define CFG_OFFSET_FLAG      0     // 有效标志
#define CFG_OFFSET_VERSION   1     // 版本号
#define CFG_OFFSET_RESV0     2     // 预留 (2B)

#define CFG_OFFSET_RGB_MODE      4  // RGB 灯效模式
#define CFG_OFFSET_RGB_HUE       5  // 色相
#define CFG_OFFSET_RGB_SAT       6  // 饱和度
#define CFG_OFFSET_RGB_BRIGHT    7  // 亮度
#define CFG_OFFSET_RGB_RESV0     8  // 预留 (2B)

#define CFG_OFFSET_RESV1     10    // 不同类配置间隔 (4B)

#define CFG_OFFSET_KEYS      14    // 按键配置起始, 每个键 3B
#define CFG_KEY_SIZE         3     // type(1) + keycode[0](1) + keycode[1](1)

#define CFG_OFFSET_RESV2     41    // 尾部预留 (23B)

#define CFG_TOTAL_SIZE       64    // 总大小

/* ======================= 运行时配置缓存 ======================= */
// 从 Data Flash 加载的 RGB 默认值, 供 ws2812 初始化时使用
extern UINT8X cfg_rgb_mode;
extern UINT8X cfg_rgb_hue;
extern UINT8X cfg_rgb_sat;
extern UINT8X cfg_rgb_brightness;

/* ======================= 函数声明 ======================= */
UINT8 cfg_load(void);   // 返回 1=已从 Data Flash 加载, 0=使用编译期默认值
void cfg_save(void);

#endif