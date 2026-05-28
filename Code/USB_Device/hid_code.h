#ifndef __HID_CODE_H
#define __HID_CODE_H

/* ======================= 修饰键 (Modifier Keys) ======================= */
/* 位于键盘报告第 1 字节，多键可用 | 组合 */
#define KEY_Left_Control    0x01
#define KEY_Left_Shift      0x02
#define KEY_Left_Alt        0x04
#define KEY_Left_GUI        0x08
#define KEY_Right_Control   0x10
#define KEY_Right_Shift     0x20
#define KEY_Right_Alt       0x40
#define KEY_Right_GUI       0x80

/* ======================= 系统控制键 (System Control) ======================= */
/* 对应 USB HID Usage 0x01 (System Control), Usage ID 0x81-0x83 */
#define KEY_SYS_POWEROFF    0x81  // 关机 (System Power Down)
#define KEY_SYS_SLEEP       0x82  // 休眠 (System Sleep)
#define KEY_SYS_WAKE        0x83  // 唤醒 (System Wake Up)

/* ======================= 多媒体键 (Consumer Page) ======================= */
/* 发送实际 HID Consumer Usage Code (16位，低字节在前) */
/* 对应报告描述符 Array 模式：发送 Usage ID 而非位掩码 */
/* 对应 USB HID Usage Table 0x0C (Consumer Device) */
#define KEY_MUL_VOL_DOWN    0xEA  // 音量减 (HID Usage: 0x00EA Volume Decrement)
#define KEY_MUL_VOL_UP      0xE9  // 音量加 (HID Usage: 0x00E9 Volume Increment)
#define KEY_MUL_VOL_ZERO    0xE2  // 静音 (HID Usage: 0x00E2 Mute)
#define KEY_MUL_EMAIL       0x8A  // 打开邮件 (HID Usage: 0x008A Email Reader)
#define KEY_MUL_MEDIA       0x83  // 打开媒体播放器 (HID Usage: 0x0083 Media Select)
#define KEY_MUL_BROWSER     0x94  // 打开浏览器 (HID Usage: 0x0094 Web Browser)
#define KEY_MUL_PAUSE       0xCD  // 暂停/播放 (HID Usage: 0x00CD Play/Pause)
#define KEY_MUL_STOP        0xB7  // 停止 (HID Usage: 0x00B7 Stop)
#define KEY_MUL_PRE         0xB6  // 上一曲 (HID Usage: 0x00B6 Scan Previous Track)
#define KEY_MUL_NEXT        0xB5  // 下一曲 (HID Usage: 0x00B5 Scan Next Track)
#define KEY_MUL_LGT_ADD     0x6F  // 亮度增加 (HID Usage: 0x006F Brightness Increment)
#define KEY_MUL_LGH_SUB     0x70  // 亮度减少 (HID Usage: 0x0070 Brightness Decrement)

/* ======================= HID 标准键盘键码 ======================= */
/* 以下码值对应 USB HID Usage Table 0x07 (Keyboard/Keypad) */

/* ---- 字母键 (Keyboard Letters, 0x04-0x1D) ---- */
#define KEY_NULL            0x00
#define KEY_A               0x04
#define KEY_B               0x05
#define KEY_C               0x06
#define KEY_D               0x07
#define KEY_E               0x08
#define KEY_F               0x09
#define KEY_G               0x0A
#define KEY_H               0x0B
#define KEY_I               0x0C
#define KEY_J               0x0D
#define KEY_K               0x0E
#define KEY_L               0x0F
#define KEY_M               0x10
#define KEY_N               0x11
#define KEY_O               0x12
#define KEY_P               0x13
#define KEY_Q               0x14
#define KEY_R               0x15
#define KEY_S               0x16
#define KEY_T               0x17
#define KEY_U               0x18
#define KEY_V               0x19
#define KEY_W               0x1A
#define KEY_X               0x1B
#define KEY_Y               0x1C
#define KEY_Z               0x1D

/* ---- 数字与符号键 (Keyboard Numbers & Symbols, 0x1E-0x38) ---- */
/* 按住 Shift 时输出上方符号 */
#define KEY_1               0x1E  // 1 and !
#define KEY_2               0x1F  // 2 and @
#define KEY_3               0x20  // 3 and #
#define KEY_4               0x21  // 4 and $
#define KEY_5               0x22  // 5 and %
#define KEY_6               0x23  // 6 and ^
#define KEY_7               0x24  // 7 and &
#define KEY_8               0x25  // 8 and *
#define KEY_9               0x26  // 9 and (
#define KEY_0               0x27  // 0 and )
#define KEY_ENTER           0x28  // ENTER (Return)
#define KEY_ESC             0x29  // ESC (Escape)
#define KEY_BACKSPACE       0x2A  // BACKSPACE (Delete)
#define KEY_TAB             0x2B  // TAB
#define KEY_SPACE           0x2C  // SPACE
#define KEY_MINUS           0x2D  // - and _  (Minus/Underscore)
#define KEY_EQUAL           0x2E  // = and +  (Equal/Plus)
#define KEY_LEFT_BRACKET    0x2F  // [ and {
#define KEY_RIGHT_BRACKET   0x30  // ] and }
#define KEY_BACKSLASH       0x31  // \ and |  (Backslash/Pipe)
#define KEY_NON_US_HASH     0x32  // Non-US # and ~ (ISO 键盘)
#define KEY_SEMICOLON       0x33  // ; and :
#define KEY_QUOTE           0x34  // ' and "  (Apostrophe/Quote)
#define KEY_GRAVE           0x35  // ` and ~  (Grave Accent/Tilde)
#define KEY_COMMA           0x36  // , and <
#define KEY_DOT             0x37  // . and >
#define KEY_SLASH           0x38  // / and ?  (Slash/Question)

/* ---- 功能控制键 (Keyboard Lock & Control, 0x39-0x45) ---- */
#define KEY_CAPS_LOCK       0x39  // CAPS (Caps Lock)
#define KEY_F1              0x3A
#define KEY_F2              0x3B
#define KEY_F3              0x3C
#define KEY_F4              0x3D
#define KEY_F5              0x3E
#define KEY_F6              0x3F
#define KEY_F7              0x40
#define KEY_F8              0x41
#define KEY_F9              0x42
#define KEY_F10             0x43
#define KEY_F11             0x44
#define KEY_F12             0x45

/* ---- 导航与编辑键 (Navigation & Editing, 0x46-0x52) ---- */
#define KEY_PRT_SCR         0x46  // Print Screen
#define KEY_SCROLL_LOCK     0x47  // Scroll Lock
#define KEY_PAUSE           0x48  // Pause/Break
#define KEY_INS             0x49  // Insert
#define KEY_HOME            0x4A  // Home
#define KEY_PAGEUP          0x4B  // Page Up
#define KEY_DEL             0x4C  // Delete Forward
#define KEY_END             0x4D  // End
#define KEY_PAGEDOWN        0x4E  // Page Down
#define KEY_RIGHT_ARROW     0x4F  // Right Arrow
#define KEY_LEFT_ARROW      0x50  // Left Arrow
#define KEY_DOWN_ARROW      0x51  // Down Arrow
#define KEY_UP_ARROW        0x52  // Up Arrow

/* ---- 数字小键盘 (Keypad, 0x53-0x63) ---- */
#define KEY_PAD_NUMLOCK     0x53  // Num Lock
#define KEY_PAD_DIV         0x54  // Keypad /
#define KEY_PAD_MUL         0x55  // Keypad *
#define KEY_PAD_SUB         0x56  // Keypad -
#define KEY_PAD_ADD         0x57  // Keypad +
#define KEY_PAD_ENTER       0x58  // Keypad Enter
#define KEY_PAD_1           0x59  // Keypad 1 (End)
#define KEY_PAD_2           0x5A  // Keypad 2 (Down Arrow)
#define KEY_PAD_3           0x5B  // Keypad 3 (Page Down)
#define KEY_PAD_4           0x5C  // Keypad 4 (Left Arrow)
#define KEY_PAD_5           0x5D  // Keypad 5
#define KEY_PAD_6           0x5E  // Keypad 6 (Right Arrow)
#define KEY_PAD_7           0x5F  // Keypad 7 (Home)
#define KEY_PAD_8           0x60  // Keypad 8 (Up Arrow)
#define KEY_PAD_9           0x61  // Keypad 9 (Page Up)
#define KEY_PAD_0           0x62  // Keypad 0 (Insert)
#define KEY_PAD_DOT         0x63  // Keypad . (Delete)

/* ---- 扩展键 (Extended, 0x64-0x65) ---- */
#define KEY_NON_US_BACKSLASH 0x64 // Non-US \ and | (ISO 102 键盘)
#define KEY_MENU            0x65  // Application / Menu（右键菜单）

/* ======================= 按键事件状态 ======================= */
#define KEY_PRESSED         0x00  // 按下
#define KEY_RELEASED        0x01  // 松开

#endif