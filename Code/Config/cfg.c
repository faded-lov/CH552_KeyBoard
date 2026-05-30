/**
 * @file    cfg.c
 * @brief   配置管理源文件 - Data Flash 参数读写
 * @version 0.1
 * @date    2026-05-29
 */

#include "cfg.h"

/* ======================= 运行时配置缓存定义 ======================= */
UINT8X cfg_rgb_mode = 0;
UINT8X cfg_rgb_hue = 0;
UINT8X cfg_rgb_sat = 0;
UINT8X cfg_rgb_brightness = 0;

/* ======================= Data Flash 底层操作 ======================= */

/**
 * @brief 从 Data Flash 读取一个字节
 * @param offset 相对于 DATA_FLASH_ADDR 的偏移 (0-63)
 * @return 读取到的字节值
 */
static UINT8 df_read_byte(UINT8 offset)
{
    UINT16 addr = DATA_FLASH_ADDR + offset;
    ROM_ADDR_L = (UINT8)(addr << 1); // addr must be even
    ROM_ADDR_H = (UINT8)(addr >> 8);
    ROM_CTRL = ROM_CMD_READ;
    return ROM_DATA_L;
}

/**
 * @brief 向 Data Flash 写入一个字节
 * @param offset 相对于 DATA_FLASH_ADDR 的偏移 (0-63)
 * @param dat    要写入的字节
 * @note 写入前必须先擦除扇区, 否则只能将 0xFF 改为非 0xFF 的值
 *       重复写入（已非 0xFF 的位）无效
 */
static void df_write_byte(UINT8 offset, UINT8 dat)
{
    UINT16 addr = DATA_FLASH_ADDR + offset;

    EA = 0;  // 写 Flash 期间关中断

    // 使能 Data Flash 写操作
    SAFE_MOD = 0x55;
    SAFE_MOD = 0xAA;
    GLOBAL_CFG |= bDATA_WE;

    ROM_ADDR_L = (UINT8)(addr << 1); // addr must be even
    ROM_ADDR_H = (UINT8)(addr >> 8);
    ROM_DATA_L = dat;
    ROM_CTRL = ROM_CMD_WRITE;

    // 关闭 Data Flash 写保护
    SAFE_MOD = 0x55;
    SAFE_MOD = 0xAA;
    GLOBAL_CFG &= ~bDATA_WE;

    EA = 1;
}

/**
 * @brief 擦除 Data Flash 整个扇区
 * @note 擦除后所有字节恢复为 0xFF
 *       WCH CH552 的 Data Flash 扇区擦除命令为 0x5A
 */
static void df_erase(void)
{
    EA = 0;  // 擦除 Flash 期间关中断

    // 使能 Data Flash 和 Code Flash 擦除操作
    SAFE_MOD = 0x55;
    SAFE_MOD = 0xAA;
    GLOBAL_CFG |= bDATA_WE | bCODE_WE;

    ROM_ADDR_L = (UINT8)DATA_FLASH_ADDR;
    ROM_ADDR_H = (UINT8)(DATA_FLASH_ADDR >> 8);
    ROM_CTRL = 0x5A;

    // 关闭写保护
    SAFE_MOD = 0x55;
    SAFE_MOD = 0xAA;
    GLOBAL_CFG &= ~(bDATA_WE | bCODE_WE);

    EA = 1;
}

/* ======================= 配置加载 ======================= */

/**
 * @brief 从 Data Flash 加载配置
 * @return 1=配置加载成功, 0=Data Flash 无有效配置（使用编译期默认值）
 * @note 在 system_init() 中调用
 *       - 标志位为 CFG_TARGET_FLAG 时, 读取配置并覆盖运行时变量
 *       - 标志位不匹配时, 保留编译期默认值不变
 */
UINT8 cfg_load(void)
{
    UINT8X i;

    // 读取标志位
    if (df_read_byte(CFG_OFFSET_FLAG) != CFG_TARGET_FLAG)
    {
        return 0;
    }

    // ---- 读取 RGB 配置缓存 ----
    cfg_rgb_mode = df_read_byte(CFG_OFFSET_RGB_MODE);
    cfg_rgb_hue = df_read_byte(CFG_OFFSET_RGB_HUE);
    cfg_rgb_sat = df_read_byte(CFG_OFFSET_RGB_SAT);
    cfg_rgb_brightness = df_read_byte(CFG_OFFSET_RGB_BRIGHT);

    // ---- 读取按键配置, 同步到 keys[i].key_config ----
    for (i = 0; i < KEY_MAX_NUM; i++)
    {
        UINT8X off = CFG_OFFSET_KEYS + i * CFG_KEY_SIZE;
        keys[i].key_config.type = df_read_byte(off + 0);
        keys[i].key_config.keycode[0] = df_read_byte(off + 1);
        keys[i].key_config.keycode[1] = df_read_byte(off + 2);
    }

    return 1;
}

/* ======================= 配置保存 ======================= */

/**
 * @brief 将当前运行时配置保存到 Data Flash
 * @note 调用前会擦除整个 Data Flash 扇区
 *       写入后标志位被置为 CFG_TARGET_FLAG, 下次冷启动会加载
 */
void cfg_save(void)
{
    UINT8X i;

    // 先擦除扇区, 确保能写入新数据
    df_erase();

    // ---- 写入标志位 ----
    df_write_byte(CFG_OFFSET_FLAG,    CFG_TARGET_FLAG);
    df_write_byte(CFG_OFFSET_VERSION, 0x01);

    // ---- 写入 RGB 配置 ----
    df_write_byte(CFG_OFFSET_RGB_MODE,       cfg_rgb_mode);
    df_write_byte(CFG_OFFSET_RGB_HUE,        cfg_rgb_hue);
    df_write_byte(CFG_OFFSET_RGB_SAT,        cfg_rgb_sat);
    df_write_byte(CFG_OFFSET_RGB_BRIGHT,     cfg_rgb_brightness);

    // ---- 写入按键配置 ----
    for (i = 0; i < KEY_MAX_NUM; i++)
    {
        df_write_byte(CFG_OFFSET_KEYS + i * CFG_KEY_SIZE + 0, keys[i].key_config.type);
        df_write_byte(CFG_OFFSET_KEYS + i * CFG_KEY_SIZE + 1, keys[i].key_config.keycode[0]);
        df_write_byte(CFG_OFFSET_KEYS + i * CFG_KEY_SIZE + 2, keys[i].key_config.keycode[1]);
    }
}