/**
 * @file    main.c
 * @author  faded_lov
 * @brief   主程序源文件
 * @version 0.1
 * @date    2026-05-26
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "main.h"

/* ======================= 任务调度表 ======================= */
#define TASK_NUM (3) // 任务数量

static void task_key(void);
static void task_rgb(void);
static void task_wdg(void);

/**
 * @brief 系统任务调度表
 */
static task_t tasks_list[TASK_NUM] = {
    /* 任务函数,     任务周期, 任务使能, 上次运行时间 */
    {task_key,      100 ,       1,          0},
    {task_rgb,      1000,       1,          0},
    {task_wdg,      500 ,       1,          0},
};

/**
 * @brief 按键处理任务
 */
static void task_key(void)
{
}

/**
 * @brief RGB更新任务
 */
static void task_rgb(void)
{
}

/**
 * @brief 看门狗任务
 */
static void task_wdg(void)
{
    CH552WDTFeed(0);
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
void System_Init(void)
{
    CfgFsys();     // CH552时钟选择24M配置
    mDelaymS(100); // 修改主频等待内部晶振稳定,必加
    // USBDeviceInit();    // USB设备模式初始化
    EA = 1; // 允许单片机中断
    PCON = 1;

    CH554WDTModeSelect(1); // 看门狗模式选择
}

/**
 * @brief 主函数 - 系统入口
 */
void main(void)
{
    System_Init();

    while (1)
    {
        mDelaymS(1); // 1ms定时基准
        systime_ms++;

        // 超时检测
        if (systime_ms > 40000)
        {
            systime_ms = 0;
            // if (!Ready) USBDeviceInit();
        }

        scheduler_tick(); // 任务调度
    }
}
