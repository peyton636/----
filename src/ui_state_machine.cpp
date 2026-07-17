// ============================================================
// ui_state_machine.cpp
// 状态机的具体实现
// ============================================================

#include "ui_state_machine.h"
#include <GxEPD2_3C.h>
#include <U8g2_for_Adafruit_GFX.h>

extern GxEPD2_3C<GxEPD2_420c_GDEY042Z98, GxEPD2_420c_GDEY042Z98::HEIGHT> display;
extern U8G2_FOR_ADAFRUIT_GFX u8g2Fonts;

ScreenStack screenStack;

static ListMenuState currentMenu;
static int lastMenuCursor = -1; // 记录上一次的光标位置，用于判断是否需要局部刷新

// ------------------------------------------------------------
// 菜单数据定义
// ------------------------------------------------------------
const MenuItem MAIN_MENU_ITEMS[] = {
  { "小说",     ScreenID::NOVEL_LIST },
  { "漫画",     ScreenID::COMIC_LIST },
  { "时钟",     ScreenID::CLOCK_MENU },
  { "日历",     ScreenID::CALENDAR_VIEW },
  { "单词背诵",  ScreenID::WORD_MENU },
  { "天气/待办", ScreenID::WEATHER_TODO },
  { "设置",     ScreenID::SETTINGS },
};
const int MAIN_MENU_ITEM_COUNT = sizeof(MAIN_MENU_ITEMS) / sizeof(MenuItem);

const MenuItem CLOCK_MENU_ITEMS[] = {
  { "正计时",   ScreenID::CLOCK_STOPWATCH },
  { "倒计时",   ScreenID::CLOCK_COUNTDOWN },
  { "历史记录",  ScreenID::CLOCK_HISTORY },
};
const int CLOCK_MENU_ITEM_COUNT = sizeof(CLOCK_MENU_ITEMS) / sizeof(MenuItem);

const MenuItem WORD_MENU_ITEMS[] = {
  { "选择词库",  ScreenID::WORD_BOOK_SELECT },
  { "开始背诵",  ScreenID::WORD_STUDY },
  { "背诵记录",  ScreenID::WORD_HISTORY },
};
const int WORD_MENU_ITEM_COUNT = sizeof(WORD_MENU_ITEMS) / sizeof(MenuItem);

// ------------------------------------------------------------
// 性能分析辅助宏：测量并打印某段操作的耗时（毫秒）
// ------------------------------------------------------------
static void logTiming(const char* label, unsigned long startMs) {
  unsigned long elapsed = millis() - startMs;
  Serial.print("[性能] ");
  Serial.print(label);
  Serial.print(": ");
  Serial.print(elapsed);
  Serial.println(" ms");
}


// ------------------------------------------------------------
// 画一行菜单项（用于局部刷新时复用，避免代码重复）
// i       : 行号
// y       : 该行文字基线 Y 坐标
// isCursor: 该行是否为当前光标所在行
// ------------------------------------------------------------
static void drawMenuItemRow(int i, int y, bool isCursor) {
  if (isCursor) {
    // 反色高亮
    display.fillRect(10, y - 20, display.width() - 20, 32, GxEPD_BLACK);
    u8g2Fonts.setForegroundColor(GxEPD_WHITE);
    u8g2Fonts.setBackgroundColor(GxEPD_BLACK);
    u8g2Fonts.setCursor(20, y);
    u8g2Fonts.print(currentMenu.items[i].label);
    // 恢复
    u8g2Fonts.setForegroundColor(GxEPD_BLACK);
    u8g2Fonts.setBackgroundColor(GxEPD_WHITE);
  } else {
    u8g2Fonts.setCursor(20, y);
    u8g2Fonts.print(currentMenu.items[i].label);
  }
}


// ------------------------------------------------------------
// 全局刷新：全屏重绘整个列表菜单
// 适用场景：首次进入菜单 / 跨屏幕切换
// ------------------------------------------------------------
static void renderListMenuFull(const ListMenuState& menu, const char* title) {
  unsigned long t0 = millis();

  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);

    u8g2Fonts.setFont(u8g2_font_wqy16_t_gb2312);
    u8g2Fonts.setForegroundColor(GxEPD_BLACK);
    u8g2Fonts.setBackgroundColor(GxEPD_WHITE);

    // 标题
    u8g2Fonts.setCursor(20, 40);
    u8g2Fonts.print(title);

    // 分隔线
    display.drawFastHLine(20, 50, display.width() - 40, GxEPD_BLACK);

    // 所有菜单项
    for (int i = 0; i < menu.itemCount; i++) {
      drawMenuItemRow(i, 80 + i * 40, i == menu.cursor);
    }
  } while (display.nextPage());

  logTiming("全局刷新", t0);
}


// ------------------------------------------------------------
// 局部刷新：仅更新光标变化的两行区域
// 适用场景：同一菜单内 UP/DOWN 移动光标
// 原理：计算旧光标行和新光标行的包围矩形，
//       只对该区域做局部窗口刷新，速度远快于全屏刷新
// ------------------------------------------------------------
static void renderListMenuPartial(const ListMenuState& menu, int oldCursor, int newCursor) {
  unsigned long t0 = millis();

  // 计算需要刷新的垂直区域（覆盖旧光标行和新光标行）
  int rowMin = (oldCursor < newCursor) ? oldCursor : newCursor;
  int rowMax = (oldCursor > newCursor) ? oldCursor : newCursor;

  // 每行文字基线 Y = 80 + i*40
  // fillRect 高亮区域从 (y-20) 到 (y-20+32)
  // 所以第 i 行影响的像素范围是 [60 + i*40, 92 + i*40)
  int partialY = 60 + rowMin * 40;
  int partialH = (92 + rowMax * 40) - partialY;
  // 加上安全边距（防止边缘像素残留）
  partialY -= 4;
  partialH += 8;

  // 边界保护
  if (partialY < 0) partialY = 0;
  if (partialY + partialH > display.height()) partialH = display.height() - partialY;

  display.setPartialWindow(0, partialY, display.width(), partialH);
  display.firstPage();
  do {
    // 局部窗口内只重绘受影响的几行
    for (int i = rowMin; i <= rowMax; i++) {
      int y = 80 + i * 40;
      // 先清除该行区域（用白色填充）
      display.fillRect(10, y - 22, display.width() - 20, 34, GxEPD_WHITE);
      // 再绘制该行
      drawMenuItemRow(i, y, i == menu.cursor);
    }
  } while (display.nextPage());

  logTiming("局部刷新", t0);
}


// ------------------------------------------------------------
// 通用列表菜单事件处理器：处理按键（上下移动光标 / 确认进入 / 返回）
// 返回 true 表示需要重绘
// ------------------------------------------------------------
static bool handleListMenu(ListMenuState& menu, ButtonEvent evt) {
  switch (evt) {
    case ButtonEvent::UP:
      menu.cursor = (menu.cursor - 1 + menu.itemCount) % menu.itemCount;
      return true;

    case ButtonEvent::DOWN:
      menu.cursor = (menu.cursor + 1) % menu.itemCount;
      return true;

    case ButtonEvent::OK: {
      ScreenID target = menu.items[menu.cursor].target;
      screenStack.push(target);
      return true;
    }

    case ButtonEvent::BACK:
      screenStack.pop();
      return true;

    default:
      return false;
  }
}


// ------------------------------------------------------------
// 菜单数据绑定器
// ------------------------------------------------------------
static void bindMenuForScreen(ScreenID screen) {
  switch (screen) {
    case ScreenID::MAIN_MENU:
      currentMenu = { MAIN_MENU_ITEMS, MAIN_MENU_ITEM_COUNT, 0 };
      break;
    case ScreenID::CLOCK_MENU:
      currentMenu = { CLOCK_MENU_ITEMS, CLOCK_MENU_ITEM_COUNT, 0 };
      break;
    case ScreenID::WORD_MENU:
      currentMenu = { WORD_MENU_ITEMS, WORD_MENU_ITEM_COUNT, 0 };
      break;
    default:
      break;
  }
}


static bool isListMenuScreen(ScreenID s) {
  return s == ScreenID::MAIN_MENU ||
         s == ScreenID::CLOCK_MENU ||
         s == ScreenID::WORD_MENU;
}


// ------------------------------------------------------------
// 渲染当前界面（公开函数，初始化时或外部事件调用）
// ------------------------------------------------------------
void renderCurrentScreen() {
  ScreenID screen = screenStack.current();

  if (isListMenuScreen(screen)) {
    bindMenuForScreen(screen);
    const char* title = (screen == ScreenID::MAIN_MENU) ? "主菜单" :
                        (screen == ScreenID::CLOCK_MENU) ? "时钟" : "单词背诵";
    // 首次进入用全局刷新
    renderListMenuFull(currentMenu, title);
    lastMenuCursor = currentMenu.cursor;
  } else {
    unsigned long t0 = millis();
    display.setFullWindow();
    display.firstPage();
    do {
      display.fillScreen(GxEPD_WHITE);
      u8g2Fonts.setFont(u8g2_font_wqy16_t_gb2312);
      u8g2Fonts.setForegroundColor(GxEPD_BLACK);
      u8g2Fonts.setBackgroundColor(GxEPD_WHITE);
      u8g2Fonts.setCursor(20, 60);
      u8g2Fonts.print("开发中...");
      u8g2Fonts.setCursor(20, 120);
      u8g2Fonts.print("按 BACK 返回");
    } while (display.nextPage());
    logTiming("全局刷新(占位页)", t0);
  }
}


// ------------------------------------------------------------
// 主分发函数：整个项目按键处理的总入口
// 核心改进：同一菜单内光标移动 → 局部刷新；
//           跨屏幕切换 → 全局刷新
// ------------------------------------------------------------
void dispatchButtonEvent(ButtonEvent evt) {
  if (evt == ButtonEvent::NONE) return;

  // 记录按键前状态
  ScreenID before = screenStack.current();
  int oldCursor = currentMenu.cursor;

  bool needRedraw = false;

  if (isListMenuScreen(before)) {
    needRedraw = handleListMenu(currentMenu, evt);
  } else {
    if (evt == ButtonEvent::BACK) {
      screenStack.pop();
      needRedraw = true;
    }
  }

  ScreenID after = screenStack.current();
  bool screenChanged = (before != after);

  // 跨屏幕切换时重新绑定菜单数据
  if (screenChanged && isListMenuScreen(after)) {
    bindMenuForScreen(after);
  }

  if (needRedraw) {
    if (isListMenuScreen(after)) {
      // 判断：是同一菜单内的光标移动，还是跨屏幕切换
      if (!screenChanged && isListMenuScreen(before)) {
        // 同一菜单内光标移动 → 局部刷新
        int newCursor = currentMenu.cursor;
        renderListMenuPartial(currentMenu, oldCursor, newCursor);
      } else {
        // 跨屏幕切换（包含首次进入菜单）→ 全局刷新
        const char* title = (after == ScreenID::MAIN_MENU) ? "主菜单" :
                            (after == ScreenID::CLOCK_MENU) ? "时钟" : "单词背诵";
        renderListMenuFull(currentMenu, title);
      }
    } else {
      // 非菜单界面
      unsigned long t0 = millis();
      display.setFullWindow();
      display.firstPage();
      do {
        display.fillScreen(GxEPD_WHITE);
        u8g2Fonts.setFont(u8g2_font_wqy16_t_gb2312);
        u8g2Fonts.setForegroundColor(GxEPD_BLACK);
        u8g2Fonts.setBackgroundColor(GxEPD_WHITE);
        u8g2Fonts.setCursor(20, 60);
        u8g2Fonts.print("开发中...");
        u8g2Fonts.setCursor(20, 120);
        u8g2Fonts.print("按 BACK 返回");
      } while (display.nextPage());
      logTiming("全局刷新(占位页)", t0);
    }
  }

  // 更新最后光标记录
  lastMenuCursor = currentMenu.cursor;
}


// ------------------------------------------------------------
// 按键物理读取（含软件消抖）
// 改进：消抖延时从 200ms 降至 50ms，提升按键响应速度
// ------------------------------------------------------------
ButtonEvent readButtonEvent() {
  static bool lastUp = HIGH, lastDown = HIGH, lastOk = HIGH, lastBack = HIGH;
  static unsigned long lastDebounceTime = 0;
  const unsigned long DEBOUNCE_DELAY = 50; // 已优化：200ms → 50ms

  unsigned long now = millis();
  if (now - lastDebounceTime < DEBOUNCE_DELAY) {
    return ButtonEvent::NONE;
  }

  bool up = digitalRead(PIN_BTN_UP);
  bool down = digitalRead(PIN_BTN_DOWN);
  bool ok = digitalRead(PIN_BTN_OK);
  bool back = digitalRead(PIN_BTN_BACK);

  ButtonEvent evt = ButtonEvent::NONE;

  if (lastUp == HIGH && up == LOW) {
    evt = ButtonEvent::UP;
    lastDebounceTime = now;
  } else if (lastDown == HIGH && down == LOW) {
    evt = ButtonEvent::DOWN;
    lastDebounceTime = now;
  } else if (lastOk == HIGH && ok == LOW) {
    evt = ButtonEvent::OK;
    lastDebounceTime = now;
  } else if (lastBack == HIGH && back == LOW) {
    evt = ButtonEvent::BACK;
    lastDebounceTime = now;
  }

  lastUp = up;
  lastDown = down;
  lastOk = ok;
  lastBack = back;

  return evt;
}
