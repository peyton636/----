// ============================================================
// ui_state_machine.h
// 主菜单网格导航 + 状态机定义
// ============================================================
#ifndef UI_STATE_MACHINE_H
#define UI_STATE_MACHINE_H

#include <Arduino.h>

// ==================== 引脚定义 ====================
// ---- 墨水屏 SPI ----
#define EPD_CS    10
#define EPD_DC     9
#define EPD_RST    8
#define EPD_BUSY   7
#define EPD_SCK   12
#define EPD_MOSI  11

// ---- 按键 ----
#define PIN_BTN_UP     14
#define PIN_BTN_DOWN   15
#define PIN_BTN_OK     16
#define PIN_BTN_BACK   17

// ==================== 按键事件 ====================
enum class ButtonEvent : uint8_t {
  NONE,
  UP,
  DOWN,
  LEFT,
  RIGHT,
  OK,
  BACK
};

// ==================== 屏幕ID（主页面 / 子页面） ====================
enum class ScreenID : uint8_t {
  MAIN_MENU,      // 主页面（3×3 网格图标）

  // 子页面（占位，暂空）
  NOVEL_READER,   // 小说阅读
  CLOCK_TIMER,    // 时钟/计时器
  COMIC_VIEWER,   // 漫画阅读
  CALENDAR_VIEW,  // 日历
  WEATHER_VIEW,   // 天气
  TODO_VIEW,      // 待办事项
  RANDOM_VIEW,    // 随机内容展示
  AI_CHAT_VIEW,   // AI 文字对话
  WORD_MENU,      // 英语单词背诵
};

// ==================== 主菜单网格项 ====================
struct GridItem {
  const char* label;   // 标签文字（2~3个字）
  ScreenID   target;   // 点击进入的子页面
};

// ==================== 网格菜单状态 ====================
struct GridMenuState {
  int cursor;      // 当前光标位置 (0~8)
  int cols;        // 列数（固定3）
  int rows;        // 行数（固定3）
};

// ==================== 屏幕栈（用于返回导航） ====================
struct ScreenStack {
  ScreenID screens[8];
  int depth;

  ScreenStack() : depth(0) { screens[0] = ScreenID::MAIN_MENU; }

  ScreenID current() const { return screens[depth]; }
  void push(ScreenID s) {
    if (depth < 7) {
      depth++;
      screens[depth] = s;
    }
  }
  void pop() {
    if (depth > 0) depth--;
  }
};

// ==================== 全局变量声明（供 main.cpp 引用） ====================
extern ScreenStack screenStack;
extern GridMenuState gridState;

// ==================== 公开函数 ====================
ButtonEvent  readButtonEvent();
void         dispatchButtonEvent(ButtonEvent evt);
void         renderCurrentScreen();

#endif
