/**
 * @file    ws2812b.c
 * @author  faded_lov (1524547645@qq.com)
 * @brief   WS2812B 驱动源文件 — 上层 API 封装
 * @version 0.2
 * @date    2026-05-26
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include "ws2812b.h"

/* ======================= 堆管理 ======================= */
#define RGB_HEAP_SIZE  512

static xdata UINT8 rgb_heap[RGB_HEAP_SIZE];
static UINT8I heap_inited = 0;

/* 初始化 malloc 堆池（仅执行一次），为 rgb_create 提供内存 */
static void rgb_heap_init(void)
{
    if (!heap_inited) {
        init_mempool(rgb_heap, RGB_HEAP_SIZE);
        heap_inited = 1;
    }
}

/* ======================= RGB 对象数组 ======================= */
xdata RGB_t* ws2812_leds[WS2812_LED_COUNT];

/* ======================= 初始化 / 销毁 ======================= */

/* 初始化所有 LED：先建堆，再为每颗灯调用 rgb_create */
void ws2812_init(void)
{
    UINT8 i;
    rgb_heap_init();
    for (i = 0; i < WS2812_LED_COUNT; i++) {
        ws2812_leds[i] = rgb_create();
    }
}

/* 反初始化：销毁每颗灯的 RGB_t 并清空指针 */
void ws2812_deinit(void)
{
    UINT8 i;
    for (i = 0; i < WS2812_LED_COUNT; i++) {
        if (ws2812_leds[i]) {
            rgb_destroy(ws2812_leds[i]);
            ws2812_leds[i] = 0;
        }
    }
}

/* ======================= 发送字节 ======================= */

/* 按 WS2812B 单总线协议发送一个字节：
   高位在前，SIGNAL1(~1us高+0.4us低) 表示 1，
   SIGNAL0(~0.4us高+0.8us低) 表示 0 */
void ws2812_sendByte(UINT8 dat)
{
    UINT8 i;
    for (i = 0; i < 8; i++)
    {
        if (dat & 0x80)
        {
            SIGNAL1;
        }
        else
        {
            SIGNAL0;
        }
        dat <<= 1;
    }
}

/* ======================= 批量处理 ======================= */

/* 对所有 LED 调用 rgb_tick，驱动各状态动画更新 color_curr */
void ws2812_tick_all(void)
{
    UINT8 i;
    for (i = 0; i < WS2812_LED_COUNT; i++) {
        if (ws2812_leds[i]) {
            rgb_tick(ws2812_leds[i]);
        }
    }
}

/* 将所有 LED 的 color_curr 按 GRB 顺序发送到物理灯带，
   发送期间关中断避免时序被破坏 */
void ws2812_send_all(void)
{
    UINT8 i;
    EA = 0;
    for (i = 0; i < WS2812_LED_COUNT; i++) {
        ws2812_sendByte(ws2812_leds[i]->color_curr.g);
        ws2812_sendByte(ws2812_leds[i]->color_curr.r);
        ws2812_sendByte(ws2812_leds[i]->color_curr.b);
    }
    EA = 1;
}

/* ======================= 单个 LED 特效 ======================= */

/* 设置指定灯的直出颜色并停止动画 */
void ws2812_set_color(UINT8 idx, Color_t color)
{
    if (idx >= WS2812_LED_COUNT || !ws2812_leds[idx]) return;
    rgb_set_color(ws2812_leds[idx], color);
}

/* 停止指定灯的动画，保持当前颜色 */
void ws2812_set_idle(UINT8 idx)
{
    if (idx >= WS2812_LED_COUNT || !ws2812_leds[idx]) return;
    rgb_set_idle(ws2812_leds[idx]);
}

/* 延时后显示一次颜色，然后停止 */
void ws2812_set_delay(UINT8 idx, HSV_t hsv, UINT16 delay)
{
    if (idx >= WS2812_LED_COUNT || !ws2812_leds[idx]) return;
    rgb_set_delay(ws2812_leds[idx], hsv, delay);
}

/* 颜色渐变：从当前色过渡到目标色 */
void ws2812_set_fade_to(UINT8 idx, HSV_t hsv, UINT16 delay)
{
    if (idx >= WS2812_LED_COUNT || !ws2812_leds[idx]) return;
    rgb_set_fade_to(ws2812_leds[idx], hsv, delay);
}

/* 单次渐入→渐出 */
void ws2812_set_fade_in_out(UINT8 idx, HSV_t hsv, UINT16 delay)
{
    if (idx >= WS2812_LED_COUNT || !ws2812_leds[idx]) return;
    rgb_set_fade_in_out(ws2812_leds[idx], hsv, delay);
}

/* 呼吸灯：亮度循环呼吸 */
void ws2812_set_breath(UINT8 idx, HSV_t hsv, UINT16 delay)
{
    if (idx >= WS2812_LED_COUNT || !ws2812_leds[idx]) return;
    rgb_set_breath(ws2812_leds[idx], hsv, delay);
}

/* 闪烁：按 half_period 交替亮灭 */
void ws2812_set_blink(UINT8 idx, HSV_t hsv, UINT16 delay, UINT16 half_period)
{
    if (idx >= WS2812_LED_COUNT || !ws2812_leds[idx]) return;
    rgb_set_blink(ws2812_leds[idx], hsv, delay, half_period);
}

/* 彩虹循环 */
void ws2812_set_rainbow(UINT8 idx, HSV_t hsv, UINT16 delay)
{
    if (idx >= WS2812_LED_COUNT || !ws2812_leds[idx]) return;
    rgb_set_rainbow(ws2812_leds[idx], hsv, delay);
}

/* ======================= 直接访问 ======================= */

/* 获取指定 LED 的 RGB_t 指针，用于精细控制内部字段 */
RGB_t* ws2812_get_rgb(UINT8 idx)
{
    if (idx >= WS2812_LED_COUNT) return 0;
    return ws2812_leds[idx];
}