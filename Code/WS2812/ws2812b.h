/**
 * @file    ws2812b.h
 * @author  faded_lov (1524547645@qq.com)
 * @brief   WS2812B 驱动头文件 — 上层 API 封装
 * @version 0.2
 * @date    2026-05-26
 * 
 * @copyright Copyright (c) 2026
 * 
 */
#ifndef __WS2812B_H
#define __WS2812B_H

#include <intrins.h>
#include <stdlib.h>

#include "rgb.h"

/* ======================= 硬件配置 ======================= */
#define WS2812_LED_COUNT  9
sbit rgb_pin = P3 ^ 4;

/* ======================= 单总线时序宏 ======================= */
#define SIGNAL1 rgb_pin = 1;\
_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();\
_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();\
rgb_pin = 0;\
_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();

#define SIGNAL0 rgb_pin = 1;\
_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();\
rgb_pin = 0;\
_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();\
_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();_nop_();

/* ======================= RGB 对象数组 ======================= */
extern xdata RGB_t* ws2812_leds[WS2812_LED_COUNT];

/* ======================= 初始化 / 销毁 ======================= */

void ws2812_init(void);
void ws2812_deinit(void);

/* ======================= 批量处理 ======================= */

void ws2812_tick_all(void);
void ws2812_send_all(void);

/* ======================= 单个 LED 特效 ======================= */

void ws2812_set_color(UINT8 idx, Color_t color);
void ws2812_set_idle(UINT8 idx);
void ws2812_set_delay(UINT8 idx, HSV_t hsv, UINT16 delay);
void ws2812_set_fade_to(UINT8 idx, HSV_t hsv, UINT16 delay);
void ws2812_set_fade_in_out(UINT8 idx, HSV_t hsv, UINT16 delay);
void ws2812_set_breath(UINT8 idx, HSV_t hsv, UINT16 delay);
void ws2812_set_blink(UINT8 idx, HSV_t hsv, UINT16 delay, UINT16 half_period);
void ws2812_set_rainbow(UINT8 idx, HSV_t hsv, UINT16 delay);

/* ======================= 直接访问 ======================= */

RGB_t* ws2812_get_rgb(UINT8 idx);

#endif