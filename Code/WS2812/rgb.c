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
        color_set(&rgb->color_step, 2, 255, 0);
        color_set(&rgb->from_color, 0, 0, 0);
        rgb->hsv.hue = 0;
        rgb->hsv.sat = 255;
        rgb->hsv.val = 50;
        rgb->state = RGB_STATE_IDLE;
        rgb->brightness = 0;
        rgb->direction = DIR_UP;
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
 * 步进亮度：根据 direction 每 tick 增加或减少 color_step.r
 * DIR_UP 时增亮，到 255 后改为 DIR_DOWN；
 * DIR_DOWN 时减暗，到 0 后不翻转（由各状态自行控制翻转时机）
 */
static void step_brightness(RGB_t* rgb)
{
    UINT8 step = rgb->color_step.r;
    UINT8 brightness = rgb->brightness;

    if (rgb->direction == DIR_UP) {
        if (brightness > (UINT8)(255 - step)) {
            rgb->brightness = 255;
            rgb->direction = DIR_DOWN;
        } else {
            rgb->brightness = brightness + step;
        }
    } else {
        if (brightness < step) {
            rgb->brightness = 0;
        } else {
            rgb->brightness = brightness - step;
        }
    }
}

/*
 * 线性插值: from + (to - from) * t / 255
 */
static UINT8 interpolate(UINT8 from, UINT8 to, UINT8 t)
{
    return from + (UINT8)((UINT16)(to - from) * t / 255);
}

/*
 * RGB 主状态处理。每次调用 count 加一；
 * 若 count <= pre_delay 则跳过处理（预延时等待）；
 * 根据 state 分支处理各动画状态，计算结果写入 color_curr
 */
void rgb_tick(RGB_t* rgb)
{
    UINT16 elapsed;
    Color_t target;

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
            rgb->color_curr = hsv2rgb(rgb->hsv.hue, rgb->hsv.sat, rgb->hsv.val);
            rgb->state = RGB_STATE_IDLE;
            break;

        case RGB_STATE_FADE_TO:
            /* 颜色渐变：从 from_color 过渡到目标 hsv 颜色，
               亮度作为进度 (0→255)，完成后切回 IDLE */
            step_brightness(rgb);
            {
                target = hsv2rgb(rgb->hsv.hue, rgb->hsv.sat, rgb->hsv.val);
                rgb->color_curr.r = interpolate(rgb->from_color.r, target.r, rgb->brightness);
                rgb->color_curr.g = interpolate(rgb->from_color.g, target.g, rgb->brightness);
                rgb->color_curr.b = interpolate(rgb->from_color.b, target.b, rgb->brightness);
            }
            if (rgb->brightness >= 255) {
                rgb->state = RGB_STATE_IDLE;
            }
            break;

        case RGB_STATE_FADE_IN_OUT:
            /* 单次渐入→渐出：亮度从 0→目标亮度→0，完成后切回 IDLE
               当亮度=0 且方向为减暗(direction=DIR_DOWN)时结束 */
            step_brightness(rgb);
            {
                UINT8 scaled = (UINT8)((UINT16)rgb->brightness * rgb->hsv.val / 255);
                rgb->color_curr = hsv2rgb(rgb->hsv.hue, rgb->hsv.sat, scaled);
            }
            if (rgb->brightness == 0 && rgb->direction == DIR_DOWN) {
                rgb->state = RGB_STATE_IDLE;
            }
            break;

        case RGB_STATE_BREATH:
            /* 呼吸灯：亮度在 0↔目标亮度 间循环 */
            step_brightness(rgb);
            {
                UINT8 scaled = (UINT8)((UINT16)rgb->brightness * rgb->hsv.val / 255);
                rgb->color_curr = hsv2rgb(rgb->hsv.hue, rgb->hsv.sat, scaled);
            }
            if (rgb->brightness == 0) {
                rgb->direction = DIR_UP;
            }
            break;

        case RGB_STATE_BLINK:
            /* 闪烁：以 half_period(color_step.r) 为半周期，
               elapsed / half_period 的奇偶决定亮灭 */
            elapsed = rgb->count - rgb->pre_delay - 1;
            if ((elapsed / rgb->color_step.r) & 1) {
                rgb->color_curr = hsv2rgb(rgb->hsv.hue, rgb->hsv.sat, 0);
            } else {
                rgb->color_curr = hsv2rgb(rgb->hsv.hue, rgb->hsv.sat, rgb->hsv.val);
            }
            break;

        case RGB_STATE_RAINBOW:
            /* 彩虹：每 tick 色相递增 color_step.r，色相循环 0→255 溢出后回到 0，
               配合饱和度/亮度固定，产生循环变色效果 */
            rgb->hsv.hue += rgb->color_step.r;
            rgb->color_curr = hsv2rgb(rgb->hsv.hue, rgb->hsv.sat, rgb->hsv.val);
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

/* 颜色渐变：从当前 color_curr 过渡到目标 hsv 颜色，
   进度从 0→255，完成后自动切回 IDLE */
void rgb_set_fade_to(RGB_t* rgb, HSV_t hsv, UINT16 delay)
{
    color_cpy(&rgb->from_color, rgb->color_curr);
    rgb->hsv = hsv;
    rgb->brightness = 0;
    rgb->direction = DIR_UP;
    rgb->pre_delay = delay;
    rgb->count = 0;
    rgb->state = RGB_STATE_FADE_TO;
}

/* 单次渐入渐出：亮度从 0→255→0 后停止，delay 为预延时 */
void rgb_set_fade_in_out(RGB_t* rgb, HSV_t hsv, UINT16 delay)
{
    rgb->hsv = hsv;
    rgb->brightness = 0;
    rgb->direction = DIR_UP;
    rgb->pre_delay = delay;
    rgb->count = 0;
    rgb->state = RGB_STATE_FADE_IN_OUT;
}

/* 呼吸灯：亮度在 0↔255 间循环呼吸，delay 为预延时 */
void rgb_set_breath(RGB_t* rgb, HSV_t hsv, UINT16 delay)
{
    rgb->hsv = hsv;
    rgb->brightness = 0;
    rgb->direction = DIR_UP;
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

/* 彩虹：色相从 hsv.hue 起步，每 tick 递增 4（可通过 color_step.r 调速），
   delay 为预延时 */
void rgb_set_rainbow(RGB_t* rgb, HSV_t hsv, UINT16 delay)
{
    rgb->hsv = hsv;
    rgb->color_step.r = 2;
    rgb->pre_delay = delay;
    rgb->count = 0;
    rgb->state = RGB_STATE_RAINBOW;
}