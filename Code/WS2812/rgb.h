/**
 * @file    rgb.h
 * @author  faded_lov (1524547645@qq.com)
 * @brief   RGB控制头文件
 * @version 0.3
 * @date    2026-05-26
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#ifndef __RGB_H
#define __RGB_H

#include <stdlib.h>

#include "Public/CH552.H"

/* ======================= RGB LED 状态定义 ======================= */

/**
 * @brief 亮度变化方向
 */
#define DIR_UP      0   /**< 方向：增亮 */
#define DIR_DOWN    1   /**< 方向：减暗 */

/**
 * @brief RGB 颜色结构体
 * @note 用于表示 LED 的颜色值，每个分量范围 0-255
 */
typedef struct {
    UINT8 r;  /**< 红色分量 (0-255) */
    UINT8 g;  /**< 绿色分量 (0-255) */
    UINT8 b;  /**< 蓝色分量 (0-255) */
} Color_t;

/**
 * @brief HSV 颜色规格结构体
 * @note 用于外部传入颜色规格，内部处理时转换为实际 RGB
 */
typedef struct {
    UINT8 hue;  /**< 色相 (0-255) */
    UINT8 sat;  /**< 饱和度 (0-255) */
    UINT8 val;  /**< 亮度 (0-255) */
} HSV_t;

/**
 * @brief RGB LED 动画状态枚举
 */
typedef enum {
    RGB_STATE_IDLE = 0,    /**< 空闲状态 */
    RGB_STATE_DELAY,       /**< 延迟状态 */
    RGB_STATE_FADE_TO,     /**< 颜色渐变（从当前色过渡到目标色） */
    RGB_STATE_FADE_IN_OUT, /**< 渐入→渐出（一次性） */
    RGB_STATE_BREATH,      /**< 呼吸灯状态（连续渐亮渐灭） */
    RGB_STATE_BLINK,       /**< 闪烁状态 */
    RGB_STATE_RAINBOW,     /**< 彩虹状态 */
} RGB_State_t;

/**
 * @brief RGB LED 控制结构体
 * @note 所有动画均基于 HSV 颜色规格实现:
 *       hsv          - 目标 HSV 颜色规格 (色相/饱和度/亮度)
 *       color_step.r - 亮度步进值（每 tick 增减量）
 *       color_step.g - 闪烁半周期 / 彩虹步进
 *       brightness    - 当前亮度 (0-255)
 *       direction    - 亮度变化方向 (DIR_UP=增亮, DIR_DOWN=减暗)
 */
typedef struct {
    Color_t color_curr;     /**< 当前颜色（实时输出） */
    Color_t color_step;     /**< 亮度步进 / 其他步进参数 */
    Color_t from_color;     /**< FADE_TO 起始颜色 */
    HSV_t   hsv;            /**< 目标 HSV 颜色规格 */
    RGB_State_t state;      /**< 当前状态 */
    UINT8 brightness;       /**< 当前亮度 / FADE_TO 进度 (0-255) */
    UINT8 direction;        /**< 亮度变化方向 (DIR_UP/DIR_DOWN) */

    UINT16 pre_delay;       /**< 状态预延时（tick 数，等待后执行状态切换） */
    UINT16 count;           /**< 调用计数 */
} RGB_t;

/* ======================= 颜色工具函数 ======================= */

void color_cpy(Color_t* dest, Color_t src);
void color_set(Color_t* dest, UINT8 r, UINT8 g, UINT8 b);
Color_t color_rand(void);
void rgb_srand(UINT16 seed);
Color_t hsv2rgb(UINT16 h, UINT8 s, UINT8 v);

/* ======================= 创建 / 销毁 ======================= */

RGB_t* rgb_create(void);
void rgb_destroy(RGB_t* rgb);

/* ======================= 状态处理 ======================= */

void rgb_tick(RGB_t* rgb);
void rgb_set_color(RGB_t* rgb, Color_t color);
void rgb_set_idle(RGB_t* rgb);
void rgb_set_delay(RGB_t* rgb, HSV_t hsv, UINT16 delay);
void rgb_set_fade_to(RGB_t* rgb, HSV_t hsv, UINT16 delay);
void rgb_set_fade_in_out(RGB_t* rgb, HSV_t hsv, UINT16 delay);
void rgb_set_breath(RGB_t* rgb, HSV_t hsv, UINT16 delay);
void rgb_set_blink(RGB_t* rgb, HSV_t hsv, UINT16 delay, UINT16 half_period);
void rgb_set_rainbow(RGB_t* rgb, HSV_t hsv, UINT16 delay);

#endif