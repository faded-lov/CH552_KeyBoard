/**
 * @file    rgb.c
 * @author  faded_lov (1524547645@qq.com)
 * @brief   RGB LED 控制源文件
 * @version 0.3
 * @date    2026-05-26
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include "rgb.h"

/* C51 不支持结构体直接赋值，使用逐成员复制 */
void color_cpy(Color_t* dest, Color_t src)
{
    dest->r = src.r;
    dest->g = src.g;
    dest->b = src.b;
}

/* 分别设置颜色的 R/G/B 分量 */
void color_set(Color_t* dest, UINT8 r, UINT8 g, UINT8 b)
{
    dest->r = r;
    dest->g = g;
    dest->b = b;
}

/* 用 rand() 随机生成三个颜色分量 */
Color_t color_rand(void)
{
    Color_t c;
    c.r = (UINT8)rand();
    c.g = (UINT8)rand();
    c.b = (UINT8)rand();
    return c;
}

/* 设置随机种子，转发给 stdlib 的 srand */
void rgb_srand(UINT16 seed)
{
    srand(seed);
}

// clang-format off
/**
 * @brief HSV 转 RGB
 * @details HSV 转换为 RGB 颜色空间
 * 
 * @param h 色调，范围 0-255
 * @param s 饱和，范围 0-255
 * @param v 亮度，范围 0-255
 * @return Color_t 
 */
Color_t hsv2rgb(UINT16 h, UINT8 s, UINT8 v)
{
    Color_t color;
    UINT8 r, g, b;
    UINT8 i;
    UINT16 f, p, q, t;

    h = h & 0xFF;
    if (s == 0)
    {
        r = g = b = v;
    } else
    {
        i = (UINT8)((UINT16)h * 6 / 256);
        f = ((UINT16)h * 6) & 0xFF;
        p = ((UINT16)v * (255 - s) + 127) / 255;
        q = ((UINT16)v * (255 - ((UINT16)s * f / 256)) + 127) / 255;
        t = ((UINT16)v * (255 - ((UINT16)s * (256 - f) / 256)) + 127) / 255;

        switch (i)
        {
            case 0: r = v; g = t; b = p; break;
            case 1: r = q; g = v; b = p; break;
            case 2: r = p; g = v; b = t; break;
            case 3: r = p; g = q; b = v; break;
            case 4: r = t; g = p; b = v; break;
            case 5: r = v; g = p; b = q; break;
            default: r = v; g = p; b = q; break;
        }
    }

    color.r = r; color.g = g; color.b = b;
    return color;
}
// clang-format on

/* ======================= 创建 / 销毁 ======================= */

/* 在 xdata 上 malloc 分配 RGB_t，各字段设初值 */
RGB_t* rgb_create(void)
{
    RGB_t* rgb = (RGB_t*)malloc(sizeof(RGB_t));
    if (rgb)
    {
        color_set(&rgb->color_curr, 0, 0, 0);
        color_set(&rgb->color_step, 4, 255, 0);
        color_set(&rgb->delay_color, 0, 0, 0);
        rgb->hsv.h = 0;
        rgb->hsv.s = 255;
        rgb->hsv.val = 255;
        rgb->state = RGB_STATE_IDLE;
        rgb->pre_delay = 0;
        rgb->count = 0;
    }
    return rgb;
}

/* 释放 RGB_t 内存，若指针为空则忽略 */
void rgb_destroy(RGB_t* rgb)
{
    if (rgb) free(rgb);
}

/* ======================= RGB 状态处理 ======================= */

/*
 * 步进亮度：根据方向（delay_color.g）每 tick 增加或减少 color_step.r
 * 方向为 0 时增亮，到 255 后改为 1；
 * 方向为 1 时减暗，到 0 后不翻转（由各状态自行控制翻转时机）
 */
static UINT8 step_brightness(RGB_t* rgb, UINT8 brightness)
{
    UINT8 step = rgb->color_step.r;

    if (rgb->delay_color.g == 0) {
        brightness += step;
        if (brightness >= 255) {
            brightness = 255;
            rgb->delay_color.g = 1;
        }
    } else {
        if (brightness < step) {
            brightness = 0;
        } else {
            brightness -= step;
        }
    }
    return brightness;
}

/*
 * RGB 主状态处理。每次调用 count 加一；
 * 若 count <= pre_delay 则跳过处理（预延时等待）；
 * 根据 state 分支处理各动画状态，计算结果写入 color_curr
 */
void rgb_tick(RGB_t* rgb)
{
    UINT16 elapsed;
    UINT8 brightness;

    rgb->count++;

    /* 预延时等待：延时期间不执行任何状态逻辑 */
    if (rgb->count <= rgb->pre_delay) {
        return;
    }

    switch (rgb->state)
    {
        case RGB_STATE_IDLE:
            /* 空闲态：无操作，保持当前颜色 */
            break;

        case RGB_STATE_DELAY:
            /* 延迟一次：延时结束后直接输出目标 HSV 颜色，切回 IDLE */
            rgb->color_curr = hsv2rgb(rgb->hsv.h, rgb->hsv.s, rgb->hsv.val);
            rgb->state = RGB_STATE_IDLE;
            break;

        case RGB_STATE_FADE:
            /* 循环渐变：亮度按 step_brightness 在 0↔255 间来回，
               当亮度回到 0 时将方向重置为增亮，形成无限循环 */
            brightness = step_brightness(rgb, rgb->delay_color.r);
            rgb->delay_color.r = brightness;
            rgb->color_curr = hsv2rgb(rgb->hsv.h, rgb->hsv.s, brightness);
            if (brightness == 0) {
                rgb->delay_color.g = 0;
            }
            break;

        case RGB_STATE_FADE_IN_OUT:
            /* 单次渐入→渐出：亮度从 0→255→0，完成后切回 IDLE
               当亮度=0 且方向为减暗(delay_color.g=1)时结束 */
            brightness = step_brightness(rgb, rgb->delay_color.r);
            rgb->delay_color.r = brightness;
            rgb->color_curr = hsv2rgb(rgb->hsv.h, rgb->hsv.s, brightness);
            if (brightness == 0 && rgb->delay_color.g == 1) {
                rgb->state = RGB_STATE_IDLE;
            }
            break;

        case RGB_STATE_BREATH:
            /* 呼吸灯：与 FADE 相同逻辑，亮度在 0↔255 间循环，
               不同在于语义上为"呼吸"（较慢的步进值） */
            brightness = step_brightness(rgb, rgb->delay_color.r);
            rgb->delay_color.r = brightness;
            rgb->color_curr = hsv2rgb(rgb->hsv.h, rgb->hsv.s, brightness);
            if (brightness == 0) {
                rgb->delay_color.g = 0;
            }
            break;

        case RGB_STATE_BLINK:
            /* 闪烁：以 half_period(color_step.r) 为半周期，
               elapsed / half_period 的奇偶决定亮灭 */
            elapsed = rgb->count - rgb->pre_delay - 1;
            if ((elapsed / rgb->color_step.r) & 1) {
                rgb->color_curr = hsv2rgb(rgb->hsv.h, rgb->hsv.s, 0);
            } else {
                rgb->color_curr = hsv2rgb(rgb->hsv.h, rgb->hsv.s, 255);
            }
            break;

        case RGB_STATE_RAINBOW:
            /* 彩虹：每 tick 色相递增 color_step.r，色相循环 0→255 溢出后回到 0，
               配合饱和度/亮度固定，产生循环变色效果 */
            rgb->hsv.h += rgb->color_step.r;
            rgb->color_curr = hsv2rgb(rgb->hsv.h, rgb->hsv.s, rgb->hsv.val);
            break;
    }
}

/* ======================= 状态设置辅助函数 ======================= */

/* 直接设置 color_curr 并进入 IDLE 状态，取消所有动画 */
void rgb_set_color(RGB_t* rgb, Color_t color)
{
    color_cpy(&rgb->color_curr, color);
    rgb->state = RGB_STATE_IDLE;
    rgb->pre_delay = 0;
    rgb->count = 0;
}

/* 进入空闲状态，停止当前动画，保留上次的 color_curr */
void rgb_set_idle(RGB_t* rgb)
{
    rgb->state = RGB_STATE_IDLE;
    rgb->pre_delay = 0;
    rgb->count = 0;
}

/* 延时：等待 delay 个 tick 后输出一次 hsv 颜色，然后自动切回 IDLE */
void rgb_set_delay(RGB_t* rgb, HSV_t hsv, UINT16 delay)
{
    rgb->hsv = hsv;
    rgb->pre_delay = delay;
    rgb->count = 0;
    rgb->state = RGB_STATE_DELAY;
}

/* 循环渐变：亮度从 0 开始，按步进在 0↔255 之间循环，
   初始化亮度=0，方向=增亮 */
void rgb_set_fade(RGB_t* rgb, HSV_t hsv, UINT16 delay)
{
    rgb->hsv = hsv;
    rgb->delay_color.r = 0;
    rgb->delay_color.g = 0;
    rgb->pre_delay = delay;
    rgb->count = 0;
    rgb->state = RGB_STATE_FADE;
}

/* 单次渐入渐出：亮度从 0→255→0 后停止，delay 为预延时 */
void rgb_set_fade_in_out(RGB_t* rgb, HSV_t hsv, UINT16 delay)
{
    rgb->hsv = hsv;
    rgb->delay_color.r = 0;
    rgb->delay_color.g = 0;
    rgb->pre_delay = delay;
    rgb->count = 0;
    rgb->state = RGB_STATE_FADE_IN_OUT;
}

/* 呼吸灯：亮度在 0↔255 间循环呼吸，delay 为预延时 */
void rgb_set_breath(RGB_t* rgb, HSV_t hsv, UINT16 delay)
{
    rgb->hsv = hsv;
    rgb->delay_color.r = 0;
    rgb->delay_color.g = 0;
    rgb->pre_delay = delay;
    rgb->count = 0;
    rgb->state = RGB_STATE_BREATH;
}

/* 闪烁：half_period 为半周期（亮或灭的 tick 数），
   delay 为预延时后开始闪烁 */
void rgb_set_blink(RGB_t* rgb, HSV_t hsv, UINT16 delay, UINT16 half_period)
{
    rgb->hsv = hsv;
    rgb->color_step.r = (UINT8)half_period;
    rgb->pre_delay = delay;
    rgb->count = 0;
    rgb->state = RGB_STATE_BLINK;
}

/* 彩虹：色相从 hsv.h 起步，每 tick 递增 4（可通过 color_step.r 调速），
   delay 为预延时 */
void rgb_set_rainbow(RGB_t* rgb, HSV_t hsv, UINT16 delay)
{
    rgb->hsv = hsv;
    rgb->color_step.r = 4;
    rgb->pre_delay = delay;
    rgb->count = 0;
    rgb->state = RGB_STATE_RAINBOW;
}