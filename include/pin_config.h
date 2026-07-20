#ifndef PIN_CONFIG_H
#define PIN_CONFIG_H

// 墨水屏驱动板接线
#define EPD_SCK   12    // SPI 时钟
#define EPD_MOSI  11    // SPI MOSI (SDA)
#define EPD_CS    10    // 片选 (CS1)
#define EPD_DC    9     // 数据/命令
#define EPD_RST   8     // 复位
#define EPD_BUSY  7     // 忙碌状态

// 按键接线（INPUT_PULLUP 模式，按下拉低）
#define PIN_BTN_UP    14  // 上
#define PIN_BTN_DOWN  15  // 下
#define PIN_BTN_OK    16  // 确认
#define PIN_BTN_BACK  17  // 返回

#endif
