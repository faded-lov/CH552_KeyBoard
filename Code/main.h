/**
 * @file    main.h
 * @author  faded_lov (1524547645@qq.com)
 * @brief   主程序头文件 - 包含全局宏定义、结构体、IO配置和函数声明
 * @version 0.1
 * @date    2026-05-26
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef _MAIN_H_
#define _MAIN_H_

#include "./Public/CH552.H"
#include "./Public/DEBUG.H"

#include "./WS2812/ws2812b.h"
#include "./USB_Device/usb.h"

/* ======================= 任务调度器 ======================= */
/**
 * @brief 任务结构体 - 用于伪多线程调度
 */
typedef struct {
    void (*task)(void);        // 任务函数指针
    unsigned int cycle_length; // 任务周期长度(ms)
    unsigned char enable;      // 任务使能标志
    unsigned int last_run;     // 上次运行时间戳
} task_t;

#endif /* _MAIN_H_ */
