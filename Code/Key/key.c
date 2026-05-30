/**
 * @file    key.c
 * @author  faded_lov (1524547645@qq.com)
 * @brief   按键模块源文件 - 支持多键同时识别与处理
 * @version 0.2
 * @date    2026-05-28
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include "key.h"

/* ======================= 按键状态变量 ======================= */
// clang-format off
/**
 * @brief 按键按下状态数组 (1:按下, 0:松开)
 * @note 索引 0-5: D1-D6 按键, 6: EC11_DOWN, 7: EC11_CW, 8: EC11_CCW
 */
UINT8X key_pressed[KEY_MAX_NUM] = {0};
UINT8I key_state_changed = 0;     // 普通键状态变化标志 (idata, 避免占用 data 栈空间)
UINT8I media_state_changed = 0;   // 媒体键状态变化标志 (idata, 避免占用 data 栈空间)
UINT8X ec11_rotated = 0;         // EC11 旋转方向 (0=无, EC11_CW, EC11_CCW)

/**
 * @brief 全局按键状态管理
 */
xdata Key_t keys[KEY_MAX_NUM];
static const KeyConfig_t key_default[KEY_MAX_NUM] = { // 默认按键映射表,格式与codeflash内一致
    /*      type, keycode0, keycode1            */
    {KEY_TYPE_NORMAL, 0x00, KEY_Q               },
    {KEY_TYPE_NORMAL, 0x00, KEY_W               },
    {KEY_TYPE_NORMAL, 0x00, KEY_E               },
    {KEY_TYPE_NORMAL, 0x00, KEY_A               },
    {KEY_TYPE_NORMAL, 0x00, KEY_S               },
    {KEY_TYPE_NORMAL, 0x00, KEY_D               },
    {KEY_TYPE_MEDIA,  0x00, KEY_MUL_VOL_ZERO    },
    {KEY_TYPE_MEDIA,  0x00, KEY_MUL_VOL_UP      },
    {KEY_TYPE_MEDIA,  0x00, KEY_MUL_VOL_DOWN    },
};
// clang-format on

/**按键扫描函数**/
void key_scan(void)
{
    UINT8X i;
    static UINT8X ec11_debounce = 0;

    // ---- EC11 旋转检测（含去抖） ----
    if (ec11_debounce)
    {
        ec11_debounce--;
    }
    else
    {
        keys[EC11_CW].state_last = keys[EC11_CW].state_now;
        keys[EC11_CW].state_now = EC11_B;
        if (!keys[EC11_CW].state_now && keys[EC11_CW].state_last)
        {
            // EC11_B 下降沿 (1→0)，检测到旋转
            ec11_rotated = EC11_A ? EC11_CW : EC11_CCW;
            ec11_debounce = 3;  // 跳过接下来 3 次扫描 (30ms) 防止触点抖动
        }
    }

    // ---- 物理按键扫描 (D1-D6, EC11_DOWN) ----
    for (i = 0; i < 7; i++)
    {
        keys[i].state_last = keys[i].state_now;
        keys[i].state_now = GET_KEY_PIN(i);

        if (!keys[i].state_now && keys[i].state_last)
        {
            key_pressed[i] = 1;
            if (keys[i].key_config.type == KEY_TYPE_MEDIA)
                media_state_changed = 1;
            else
                key_state_changed = 1;
        }
        else if (keys[i].state_now && !keys[i].state_last)
        {
            key_pressed[i] = 0;
            if (keys[i].key_config.type == KEY_TYPE_MEDIA)
                media_state_changed = 1;
            else
                key_state_changed = 1;
        }
    }
}

/**
 * @brief 根据当前所有按键状态生成并发送 HID 报告（键盘 + 消费者）
 * @note 每 10ms 由 task_key 调用，内部判断是否需要实际发送 USB 数据
 */
void key_send_report(void)
{
    UINT8X i;
    UINT8X key_idx;
    UINT8X modifier;
    UINT8X has_normal;
    UINT8X has_media;
    static bit need_consumer_release = 0;

    modifier = 0;
    has_normal = 0;
    has_media = 0;

    // ---- 清空键码区，准备重建报告 ----
    for (key_idx = 2; key_idx < 8; key_idx++)
        HIDKey[key_idx] = 0;

    // ---- 收集所有按下的按键（普通+媒体） ----
    for (i = 0; i < 7; i++)
    {
        if (key_pressed[i])
        {
            if (keys[i].key_config.type == KEY_TYPE_MEDIA)
            {
                has_media = 1;
                HIDConsumer[0] = keys[i].key_config.keycode[1];
                HIDConsumer[1] = 0;
            }
            else
            {
                modifier |= keys[i].key_config.keycode[0];
                if (keys[i].key_config.keycode[1] != 0)
                {
                    for (key_idx = 2; key_idx < 8; key_idx++)
                    {
                        if (HIDKey[key_idx] == keys[i].key_config.keycode[1])
                            break;
                        if (HIDKey[key_idx] == 0)
                        {
                            HIDKey[key_idx] = keys[i].key_config.keycode[1];
                            break;
                        }
                    }
                }
                has_normal = 1;
            }
        }
    }

    // ---- 消费者报告处理 ----
    // 1. EC11 旋转事件（单次瞬态，优先级最高）
    if (ec11_rotated)
    {
        UINT8X dir = ec11_rotated;
        ec11_rotated = 0;
        drv_send_consumer(keys[dir].key_config.keycode[1]);
        need_consumer_release = 1;
    }
    // 2. EC11 旋转后释放（上次旋转码值已发送，本次发零值）
    else if (need_consumer_release && !has_media && !has_normal)
    {
        need_consumer_release = 0;
        drv_send_consumer(0);
    }
    // 3. 媒体键按下（仅在首次检测到时发送，避免持续重复）
    else if (has_media && media_state_changed)
    {
        media_state_changed = 0;
        need_consumer_release = 0;
        drv_send_consumer(HIDConsumer[0]);
    }
    // 4. 媒体键释放（状态变化但无键按下 → 发零值）
    else if (!has_media && media_state_changed)
    {
        media_state_changed = 0;
        drv_send_consumer(0);
    }

    // ---- 键盘报告处理 ----
    HIDKey[0] = modifier;

    if (has_normal)
    {
        if (Ready)
            HIDValueHandle();
        else
            USBDeviceInit();
    }
    else if (key_state_changed)
    {
        key_state_changed = 0;
        if (Ready)
        {
            HIDKey[0] = 0;
            for (key_idx = 2; key_idx < 8; key_idx++)
                HIDKey[key_idx] = 0;
            HIDValueHandle();
        }
    }
}

/**
 * @brief 按键模块初始化
 */
void key_init(void)
{
    UINT8X temp_i;

    key1 = 1;
    key2 = 1;
    key3 = 1;
    key4 = 1;
    key5 = 1;
    key6 = 1;

    EC11_A = 1;
    EC11_B = 1;
    EC11_D = 1;

    for (temp_i = 0; temp_i < KEY_MAX_NUM; temp_i++)
    {
        keys[temp_i].state_now = 1;
        keys[temp_i].state_last = 1;
        keys[temp_i].key_config.type = key_default[temp_i].type;
        keys[temp_i].key_config.keycode[0] = key_default[temp_i].keycode[0];
        keys[temp_i].key_config.keycode[1] = key_default[temp_i].keycode[1];
    }

    for (temp_i = 0; temp_i < KEY_MAX_NUM; temp_i++)
    {
        key_pressed[temp_i] = 0;
    }
    key_state_changed = 0;
}