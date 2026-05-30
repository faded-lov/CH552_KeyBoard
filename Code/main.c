/**
 * @file    main.c
 * @author  faded_lov (1524547645@qq.com)
 * @brief   主程序源文件
 * @version 0.1
 * @date    2026-05-26
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "main.h"

#include "./Key/key.h"
#include "./Config/cfg.h"

/* ======================= 任务调度表 ======================= */
#define TASK_NUM (4) // 任务数量

static void task_key(void);
static void task_rgb(void);
static void task_wdg(void);
static void task_temp(void);

// clang-format off
/**
 * @brief 系统任务调度表
 */
static task_t tasks_list[TASK_NUM] = {
    /* 任务函数,     任务周期, 任务使能, 上次运行时间 */
    {task_key,       10,        1,          0},
    {task_rgb,       20,        1,          0},
    {task_wdg,       50,        1,          0},
    {task_temp,      1000,      0,          0},
};
// clang-format on

/**
 * @brief 按键处理任务
 * @note 每 10ms 扫描一次按键状态，状态变化时发送 HID 报告
 */
static void task_key(void)
{
    key_scan();
    key_send_report();
}

/**
 * @brief RGB更新任务
 */
static void task_rgb(void)
{
    ws2812_tick_all();
    ws2812_send_all();
}

/**
 * @brief 看门狗任务
 */
static void task_wdg(void)
{
    CH552WDTFeed(0);
}

/**
 * @brief 
 */
static void task_temp(void)
{
    HSV_t hsv_temp;

    hsv_temp.hue = (UINT8)rand();
    hsv_temp.sat = 255;
    hsv_temp.val = 50;
    ws2812_set_fade_to(5, hsv_temp, 0);

    if (Ready)
    {
        ws2812_set_fade_to(6, hsv_temp, 0);
    }
    
}

/* ======================= 伪线程调度器 ======================= */
volatile unsigned int systime_ms = 0; // 系统时间计数器（软件定时器基准）
static unsigned char scheduler_idx;   // 任务调度器索引

/**
 * @brief 任务调度器主函数
 * @note 遍历所有任务，根据时间差判断是否执行
 */
static void scheduler_tick(void)
{
    unsigned char i;
    for (i = 0; i < TASK_NUM; i++)
    {
        if (tasks_list[i].enable) // 任务已启用，检查是否到达调度周期
        {
            if (systime_ms - tasks_list[i].last_run >= tasks_list[i].cycle_length)
            {
                tasks_list[i].last_run = systime_ms;
                tasks_list[i].task();
            }
        }
        else // 任务禁用，更新时间戳避免恢复时立即执行
        {
            tasks_list[i].last_run = systime_ms;
        }
    }
}

/**
 * @brief 使能指定任务
 */
static void task_on(unsigned char id)
{
    if (id < TASK_NUM)
        tasks_list[id].enable = 1;
}

/**
 * @brief 禁用指定任务
 */
static void task_off(unsigned char id)
{
    if (id < TASK_NUM)
        tasks_list[id].enable = 0;
}

/* ======================= 主函数 ======================= */

/**
 * @brief 系统初始化函数
 */
void system_init(void)
{
    HSV_t hsv;
    UINT8X i;

    CfgFsys();     // CH552时钟选择24M配置
    mDelaymS(100); // 修改主频等待内部晶振稳定,必加
    drv_usb_init();    // USB 设备模式初始化
    EA = 1; // 允许单片机中断
    PCON = 1;

    ws2812_init();
    rgb_srand(0x1234);
    key_init();

    // 从 Data Flash 加载配置（覆盖按键键值和 RGB 默认值）
    if (cfg_load())
    {
        // Data Flash 有有效配置 → 应用保存的 RGB 灯效
        HSV_t hsv_cfg;
        hsv_cfg.hue = cfg_rgb_hue;
        hsv_cfg.sat = cfg_rgb_sat;
        hsv_cfg.val = cfg_rgb_brightness;

        for (i = 0; i < WS2812_LED_COUNT; i++)
        {
            switch (cfg_rgb_mode)
            {
            case RGB_STATE_RAINBOW:
                ws2812_set_rainbow(i, hsv_cfg, 10 * i);
                break;
            case RGB_STATE_BREATH:
                ws2812_set_breath(i, hsv_cfg, 0);
                break;
            case RGB_STATE_FADE_TO:
                ws2812_set_fade_to(i, hsv_cfg, 0);
                break;
            case RGB_STATE_FADE_IN_OUT:
                ws2812_set_fade_in_out(i, hsv_cfg, 0);
                break;
            case RGB_STATE_BLINK:
                ws2812_set_blink(i, hsv_cfg, 0, 20);
                break;
            default:
                // IDLE 或 DELAY: 直接显示颜色
                ws2812_set_color(i, hsv2rgb(hsv_cfg.hue, hsv_cfg.sat, cfg_rgb_brightness));
                break;
            }
        }
        
    }
    else
    {
        // Data Flash 无有效配置 → 使用编译期默认 RGB 效果
        hsv.hue = 0;   hsv.sat = 255; hsv.val = 20;
        for (i = 0; i < WS2812_LED_COUNT; i++)
        {
            ws2812_set_rainbow(i, hsv, 10 * i);
        }
    }

    CH554WDTModeSelect(1); // 看门狗模式选择
}

/**
 * @brief 主函数 - 系统入口
 */
void main(void)
{
    system_init();

    while (1)
    {
        mDelaymS(1); // 1ms定时基准
        systime_ms++;

        // 超时检测
        if (systime_ms > 40000)
        {
            systime_ms = 0;
            if (!Ready) drv_usb_init();
        }

        scheduler_tick(); // 任务调度
    }
}
