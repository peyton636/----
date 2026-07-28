// ============================================================
// ui_state_machine.cpp
// 主页面：3×3 网格图标布局 + 子页面占位
// 导航：UP/DOWN 切换行（同行选中自动跟随），OK 进入子页面，BACK 返回
// ============================================================

#include "ui_state_machine.h"
#include <GxEPD2_3C.h>
#include <U8g2_for_Adafruit_GFX.h>

extern GxEPD2_3C<GxEPD2_420c_GDEY042Z98, GxEPD2_420c_GDEY042Z98::HEIGHT> display;
extern U8G2_FOR_ADAFRUIT_GFX u8g2Fonts;

// ==================== 全局状态 ====================
ScreenStack screenStack;
GridMenuState gridState;

// ==================== 主菜单 10 个功能项（2×5） ====================
static const GridItem GRID_ITEMS[] = {
  // row 0: 0     1       2       3       4
  { "小说",  ScreenID::NOVEL_READER  },   // 0
  { "时钟",  ScreenID::CLOCK_TIMER   },   // 1
  { "漫画",  ScreenID::COMIC_VIEWER   },   // 2
  { "日历",  ScreenID::CALENDAR_VIEW  },   // 3
  { "待办",  ScreenID::TODO_VIEW      },   // 4
  // row 1: 5     6       7       8       9
  { "天气",  ScreenID::WEATHER_VIEW   },   // 5
  { "随机",  ScreenID::RANDOM_VIEW    },   // 6
  { "AI",    ScreenID::AI_CHAT_VIEW   },   // 7
  { "单词",  ScreenID::WORD_MENU      },   // 8
  { "设置",  ScreenID::MAIN_MENU      },   // 9
};
static const int GRID_COUNT = 10;
static const int GRID_COLS  = 5;
static const int GRID_ROWS  = 2;

// ==================== 布局常量（400×300） ====================
static const int GRID_TOP   = 30;    // 网格区域起始 Y
static const int GRID_LEFT  = 6;     // 网格区域起始 X
static const int CELL_W     = 74;    // 每格宽
static const int CELL_H     = 108;   // 每格高
static const int CELL_GAP_X = 3;     // 水平间距
static const int CELL_GAP_Y = 12;    // 垂直间距

static inline int cellX(int col) { return GRID_LEFT + col * (CELL_W + CELL_GAP_X); }
static inline int cellY(int row) { return GRID_TOP  + row * (CELL_H + CELL_GAP_Y); }

// ==================== 性能计时 ====================
static void logTiming(const char* label, unsigned long startMs) {
  unsigned long elapsed = millis() - startMs;
  Serial.print("[性能] ");
  Serial.print(label);
  Serial.print(": ");
  Serial.print(elapsed);
  Serial.println(" ms");
}

// ==================== 图标绘制（简约线条风格） ====================

// 小说 —— 书本
static void drawIcon_Book(int cx, int cy, int size) {
  int hs = size / 2;
  // 封面矩形 + 中缝
  display.drawRect(cx - hs, cy - hs, size, size, GxEPD_BLACK);
  display.drawLine(cx, cy - hs, cx, cy + hs, GxEPD_BLACK);
  // 书名横线
  display.drawFastHLine(cx - hs + 4, cy - 2, hs - 6, GxEPD_BLACK);
  display.drawFastHLine(cx - hs + 4, cy + 4, hs - 6, GxEPD_BLACK);
}

// 时钟 —— 表盘 + 指针
static void drawIcon_Clock(int cx, int cy, int size) {
  int r = size / 2 - 1;
  display.drawCircle(cx, cy, r, GxEPD_BLACK);
  // 12 点标记
  display.drawFastVLine(cx, cy - r + 2, 4, GxEPD_BLACK);
  // 指针
  display.drawLine(cx, cy, cx + r * 2 / 3, cy, GxEPD_BLACK);
  display.drawLine(cx, cy, cx, cy - r * 2 / 3, GxEPD_BLACK);
  // 中心点
  display.fillCircle(cx, cy, 2, GxEPD_BLACK);
}

// 漫画 —— 网格面板
static void drawIcon_Comic(int cx, int cy, int size) {
  int hs = size / 2;
  // 外框
  display.drawRect(cx - hs, cy - hs, size, size, GxEPD_BLACK);
  // 十字分割
  display.drawFastVLine(cx, cy - hs + 2, size - 4, GxEPD_BLACK);
  display.drawFastHLine(cx - hs + 2, cy, size - 4, GxEPD_BLACK);
  // 小对⻆线（表示气泡）
  display.drawLine(cx - hs + 4, cy - hs + 4, cx - 4, cy - 4, GxEPD_BLACK);
}

// 日历 —— 小格子
static void drawIcon_Calendar(int cx, int cy, int size) {
  int hs = size / 2;
  display.drawRect(cx - hs, cy - hs, size, size, GxEPD_BLACK);
  // 顶部横条（月标）
  display.fillRect(cx - hs + 1, cy - hs + 1, size - 2, size / 3 - 1, GxEPD_BLACK);
  // 内部网格 2×3
  int innerL = cx - hs + 2;
  int innerT = cy - hs + size / 3 + 1;
  int innerW = size - 4;
  int innerH = size - size / 3 - 3;
  for (int i = 1; i <= 2; i++)
    display.drawFastVLine(innerL + innerW * i / 3, innerT, innerH, GxEPD_BLACK);
  for (int j = 1; j <= 1; j++)
    display.drawFastHLine(innerL, innerT + innerH * j / 2, innerW, GxEPD_BLACK);
}

// 待办 —— 复选框 + 勾
static void drawIcon_Checklist(int cx, int cy, int size) {
  int hs = size / 2;
  // 复选框
  display.drawRect(cx - hs, cy - 4, 10, 10, GxEPD_BLACK);
  // 勾
  display.drawLine(cx - hs + 1, cy + 1, cx - hs + 4, cy + 4, GxEPD_BLACK);
  display.drawLine(cx - hs + 4, cy + 4, cx - hs + 8, cy - 2, GxEPD_BLACK);
  // 两个横线（其他事项）
  display.drawFastHLine(cx - hs + 14, cy - 2, size - 20, GxEPD_BLACK);
  display.drawFastHLine(cx - hs + 14, cy + 4, size - 24, GxEPD_BLACK);
}

// 天气 —— 太阳 + 云
static void drawIcon_Weather(int cx, int cy, int size) {
  int hs = size / 2;
  // 太阳（左上角）
  display.drawCircle(cx - 6, cy - 6, 6, GxEPD_BLACK);
  // 太阳光线
  for (int a = 0; a < 8; a++) {
    int dx = (int)(cos(a * M_PI / 4) * 10);
    int dy = (int)(sin(a * M_PI / 4) * 10);
    display.drawPixel(cx - 6 + dx, cy - 6 + dy, GxEPD_BLACK);
  }
  // 云（右下）
  display.fillCircle(cx + 6, cy + 2, 7, GxEPD_BLACK);
  display.fillCircle(cx + 12, cy, 5, GxEPD_BLACK);
}

// 随机 —— 星形/骰子
static void drawIcon_Random(int cx, int cy, int size) {
  int hs = size / 2;
  // 骰子方框
  display.drawRect(cx - hs, cy - hs, size, size, GxEPD_BLACK);
  // 四个⻆点
  display.fillCircle(cx - 5, cy - 5, 2, GxEPD_BLACK);
  display.fillCircle(cx + 5, cy - 5, 2, GxEPD_BLACK);
  display.fillCircle(cx - 5, cy + 5, 2, GxEPD_BLACK);
  display.fillCircle(cx + 5, cy + 5, 2, GxEPD_BLACK);
  // 中心点
  display.fillCircle(cx, cy, 2, GxEPD_BLACK);
}

// AI对话 —— 聊天气泡
static void drawIcon_Chat(int cx, int cy, int size) {
  int hs = size / 2;
  // 气泡主体（圆⻆矩形近似）
  display.drawRect(cx - hs + 2, cy - hs + 2, size - 4, size - 6, GxEPD_BLACK);
  // 三角尾巴（左下）
  int tailY = cy + hs - 7;
  display.drawLine(cx - hs + 2, tailY, cx - hs - 2, tailY + 4, GxEPD_BLACK);
  display.drawLine(cx - hs - 2, tailY + 4, cx - hs + 4, tailY + 4, GxEPD_BLACK);
  // 省略号文字
  display.fillCircle(cx - 4, cy, 2, GxEPD_BLACK);
  display.fillCircle(cx + 1, cy, 2, GxEPD_BLACK);
  display.fillCircle(cx + 6, cy, 2, GxEPD_BLACK);
}

// 设置 —— 齿轮
static void drawIcon_Settings(int cx, int cy, int size) {
  int hs = size / 2;
  display.drawCircle(cx, cy, hs - 2, GxEPD_BLACK);
  display.fillCircle(cx, cy, 4, GxEPD_WHITE);
  display.drawCircle(cx, cy, 4, GxEPD_BLACK);
}

// 单词 —— ABC 字母
static void drawIcon_Word(int cx, int cy, int size) {
  int hs = size / 2;
  display.drawRect(cx - hs, cy - hs, size, size, GxEPD_BLACK);
  // A 字
  display.drawLine(cx - 7, cy + hs - 4, cx - 4, cy - hs + 4, GxEPD_BLACK);
  display.drawLine(cx - 1, cy + hs - 4, cx - 4, cy - hs + 4, GxEPD_BLACK);
  display.drawFastHLine(cx - 7, cy - 2, 6, GxEPD_BLACK);
  // B 字
  display.drawLine(cx + 1, cy + hs - 4, cx + 1, cy - hs + 4, GxEPD_BLACK);
  display.drawLine(cx + 1, cy - hs + 4, cx + 7, cy - hs + 4, GxEPD_BLACK);
  display.drawLine(cx + 1, cy, cx + 7, cy, GxEPD_BLACK);
  display.drawLine(cx + 1, cy + hs - 4, cx + 7, cy + hs - 4, GxEPD_BLACK);
  display.drawLine(cx + 7, cy - hs + 4, cx + 7, cy, GxEPD_BLACK);
  display.drawLine(cx + 7, cy, cx + 7, cy + hs - 4, GxEPD_BLACK);
}

// ==================== 选择对应图标绘制函数 ====================
typedef void (*IconDrawFunc)(int, int, int);

static IconDrawFunc getIconFunc(int index) {
  switch (index) {
    case 0: return drawIcon_Book;
    case 1: return drawIcon_Clock;
    case 2: return drawIcon_Comic;
    case 3: return drawIcon_Calendar;
    case 4: return drawIcon_Checklist;
    case 5: return drawIcon_Weather;
    case 6: return drawIcon_Random;
    case 7: return drawIcon_Chat;
    case 8: return drawIcon_Word;
    default: return drawIcon_Settings;
  }
}

// ==================== 绘制单个网格格 ====================
static void drawCell(int idx, bool highlighted) {
  if (idx < 0 || idx >= GRID_COUNT) return;

  int row = idx / GRID_COLS;
  int col = idx % GRID_COLS;
  int x = cellX(col);
  int y = cellY(row);

  if (highlighted) {
    // 高亮：黑色背景 + 白色文字
    display.fillRect(x, y, CELL_W, CELL_H, GxEPD_BLACK);

    // 图标（白色）
    int cx = x + CELL_W / 2;
    int cy = y + CELL_H / 2 - 8;
    // 绘制图标时用白色（临时切前景色）
    // 改用白色填充
    display.setTextColor(GxEPD_WHITE);
    IconDrawFunc icon = getIconFunc(idx);
    if (icon) icon(cx, cy, 22);

    // 标签（白色）
    u8g2Fonts.setFont(u8g2_font_wqy16_t_gb2312);
    u8g2Fonts.setForegroundColor(GxEPD_WHITE);
    u8g2Fonts.setBackgroundColor(GxEPD_BLACK);
    u8g2Fonts.setCursor(x + (CELL_W - 32) / 2, y + CELL_H - 16);
    u8g2Fonts.print(GRID_ITEMS[idx].label);
  } else {
    // 正常：白色背景 + 黑色边框 + 黑色文字
    display.fillRect(x, y, CELL_W, CELL_H, GxEPD_WHITE);
    display.drawRect(x, y, CELL_W, CELL_H, GxEPD_BLACK);

    // 图标（黑色）
    int cx = x + CELL_W / 2;
    int cy = y + CELL_H / 2 - 8;
    IconDrawFunc icon = getIconFunc(idx);
    if (icon) icon(cx, cy, 22);

    // 标签（黑色）
    u8g2Fonts.setFont(u8g2_font_wqy16_t_gb2312);
    u8g2Fonts.setForegroundColor(GxEPD_BLACK);
    u8g2Fonts.setBackgroundColor(GxEPD_WHITE);
    u8g2Fonts.setCursor(x + (CELL_W - 32) / 2, y + CELL_H - 16);
    u8g2Fonts.print(GRID_ITEMS[idx].label);
  }
}

// ==================== 全刷主页面（2×5 网格） ====================
static void renderMainMenuFull() {
  unsigned long t0 = millis();

  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);

    // ---- 绘制所有 10 格 ----
    for (int i = 0; i < GRID_COUNT; i++) {
      drawCell(i, i == gridState.cursor);
    }

    // ---- 底部工具栏 ----
    u8g2Fonts.setFont(u8g2_font_wqy16_t_gb2312);
    u8g2Fonts.setForegroundColor(GxEPD_BLACK);
    u8g2Fonts.setBackgroundColor(GxEPD_WHITE);
    u8g2Fonts.setCursor(10, 295);
    u8g2Fonts.print(u8"\u2191 \u2193 选择  OK 打开  BACK 返回");

  } while (display.nextPage());

  // 全刷后必须同步 0x26（上一帧 RAM），否则下次 displayWindowBW 差分基准错误
  display.writeCurrentToPrevious();

  logTiming("主页面全刷", t0);
}

// ==================== 局刷主页面：用 displayWindowBW 简化实现 ====================
static void renderMainMenuPartial(int oldCursor, int newCursor) {
  if (oldCursor == newCursor) return;
  unsigned long t0 = millis();

  // 计算旧格 + 新格的边界区域
  int r1 = oldCursor / GRID_COLS, c1 = oldCursor % GRID_COLS;
  int r2 = newCursor / GRID_COLS, c2 = newCursor % GRID_COLS;
  int minRow = (r1 < r2) ? r1 : r2;
  int maxRow = (r1 > r2) ? r1 : r2;
  int minCol = (c1 < c2) ? c1 : c2;
  int maxCol = (c1 > c2) ? c1 : c2;

  int px = cellX(minCol);
  int py = cellY(minRow);
  int pw = (maxCol - minCol + 1) * (CELL_W + CELL_GAP_X) - CELL_GAP_X;
  int ph = (maxRow - minRow + 1) * (CELL_H + CELL_GAP_Y) - CELL_GAP_Y;

  if (px < 0) { pw += px; px = 0; }
  if (py < 0) { ph += py; py = 0; }
  if (px + pw > 400) pw = 400 - px;
  if (py + ph > 300) ph = 300 - py;
  if (pw <= 0 || ph <= 0) return;

  // 必须调 firstPage() 激活 buffer（否则 _current_page==-1，drawPixel 全部跳过）
  // 不能调 nextPage()，否则触发全刷
  display.firstPage();
  display.fillRect(px, py, pw, ph, GxEPD_WHITE);
  for (int r = minRow; r <= maxRow; r++) {
    for (int c = minCol; c <= maxCol; c++) {
      int idx = r * GRID_COLS + c;
      drawCell(idx, (idx == newCursor));
    }
  }
  // displayWindowBW：写入 0x24 → refresh_bw（真正局刷）→ 写入 0x26 同步差分基准
  display.displayWindowBW(px, py, pw, ph);

  logTiming("主页面局刷(displayWindowBW)", t0);
}

// ==================== 子页面占位 ====================
static void renderSubPage(const char* title) {
  unsigned long t0 = millis();

  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);

    // 标题
    u8g2Fonts.setFont(u8g2_font_wqy16_t_gb2312);
    u8g2Fonts.setForegroundColor(GxEPD_BLACK);
    u8g2Fonts.setBackgroundColor(GxEPD_WHITE);
    display.fillRect(0, 0, display.width(), 40, GxEPD_BLACK);
    u8g2Fonts.setForegroundColor(GxEPD_WHITE);
    u8g2Fonts.setBackgroundColor(GxEPD_BLACK);
    u8g2Fonts.setCursor(16, 28);
    u8g2Fonts.print(title);

    // 正文占位
    u8g2Fonts.setForegroundColor(GxEPD_BLACK);
    u8g2Fonts.setBackgroundColor(GxEPD_WHITE);
    u8g2Fonts.setCursor(20, 100);
    u8g2Fonts.print("该功能开发中...");
    u8g2Fonts.setCursor(20, 160);
    u8g2Fonts.print(u8"按 BACK 返回主页面");

    // 分隔线
    display.drawFastHLine(10, 50, display.width() - 20, GxEPD_BLACK);

  } while (display.nextPage());

  logTiming("子页面全刷", t0);
}

// ==================== 子页面占位（局刷版） ====================
static void renderSubPagePartial(const char* title) {
  unsigned long t0 = millis();

  display.fillScreen(GxEPD_WHITE);

  u8g2Fonts.setFont(u8g2_font_wqy16_t_gb2312);
  display.fillRect(0, 0, display.width(), 40, GxEPD_BLACK);
  u8g2Fonts.setForegroundColor(GxEPD_WHITE);
  u8g2Fonts.setBackgroundColor(GxEPD_BLACK);
  u8g2Fonts.setCursor(16, 28);
  u8g2Fonts.print(title);

  u8g2Fonts.setForegroundColor(GxEPD_BLACK);
  u8g2Fonts.setBackgroundColor(GxEPD_WHITE);
  u8g2Fonts.setCursor(20, 100);
  u8g2Fonts.print("按 BACK 返回");

  display.drawFastHLine(10, 50, display.width() - 20, GxEPD_BLACK);

  display.displayWindowBW(0, 0, display.width(), display.height());

  logTiming("子页面局刷", t0);
}

// ==================== 主菜单局刷（整屏）====================
static void renderMainMenuPartialFull() {
  unsigned long t0 = millis();

  display.fillScreen(GxEPD_WHITE);

  for (int i = 0; i < GRID_COUNT; i++) {
    drawCell(i, i == gridState.cursor);
  }

  u8g2Fonts.setFont(u8g2_font_wqy16_t_gb2312);
  u8g2Fonts.setForegroundColor(GxEPD_BLACK);
  u8g2Fonts.setBackgroundColor(GxEPD_WHITE);
  u8g2Fonts.setCursor(10, 295);
  u8g2Fonts.print(u8"\u2191 \u2193 选择  OK 打开  BACK 返回");

  display.displayWindowBW(0, 0, display.width(), display.height());

  logTiming("主页面局刷(整屏)", t0);
}

// ==================== 渲染当前屏幕 ====================
// 页面切换和初次渲染用全刷（建立干净基准），光标移动用局刷（见 dispatchButtonEvent）
void renderCurrentScreen() {
  ScreenID screen = screenStack.current();

  if (screen == ScreenID::MAIN_MENU) {
    // 全刷主菜单，并同步 0x26 作为后续局刷的差分基准
    renderMainMenuFull();
  } else {
    const char* title = "";
    switch (screen) {
      case ScreenID::NOVEL_READER:  title = "小说阅读"; break;
      case ScreenID::CLOCK_TIMER:   title = "时钟/计时器"; break;
      case ScreenID::COMIC_VIEWER:  title = "漫画阅读"; break;
      case ScreenID::CALENDAR_VIEW: title = "日历"; break;
      case ScreenID::WEATHER_VIEW:  title = "天气"; break;
      case ScreenID::TODO_VIEW:     title = "待办事项"; break;
      case ScreenID::RANDOM_VIEW:   title = "随机内容"; break;
      case ScreenID::AI_CHAT_VIEW:  title = "AI 对话"; break;
      case ScreenID::WORD_MENU:     title = "单词背诵"; break;
      default:                      title = "功能";
    }
    // 子页面全刷，完成后同步 0x26
    renderSubPage(title);
    display.writeCurrentToPrevious();
  }
}

// ==================== 导航事件处理 ====================
void dispatchButtonEvent(ButtonEvent evt) {
  if (evt == ButtonEvent::NONE) return;

  ScreenID screen = screenStack.current();

  // ---- 主页面：网格导航（线性浏览，循环） ----
  if (screen == ScreenID::MAIN_MENU) {
    int oldCursor = gridState.cursor;

    switch (evt) {
      case ButtonEvent::UP:
        // 上一个（左→右循环，行末→上一行末）
        if (gridState.cursor > 0) gridState.cursor--;
        else gridState.cursor = GRID_COUNT - 1;
        break;
      case ButtonEvent::DOWN:
        // 下一个（行末→下一行首）
        if (gridState.cursor < GRID_COUNT - 1) gridState.cursor++;
        else gridState.cursor = 0;
        break;
      case ButtonEvent::OK: {
        // 进入对应子页面
        ScreenID target = GRID_ITEMS[gridState.cursor].target;
        if (target != ScreenID::MAIN_MENU) {
          screenStack.push(target);
          renderCurrentScreen();
        }
        return;
      }
      case ButtonEvent::BACK:
        // 已经在主页面，无需操作
        break;
      default:
        break;
    }

    int newCursor = gridState.cursor;
    Serial.printf("[导航] 光标 %d→%d, 局刷区域已计算\n", oldCursor, newCursor);
    if (newCursor != oldCursor) {
      renderMainMenuPartial(oldCursor, newCursor);
    }
    return;
  }

  // ---- 子页面：BACK 返回主页面 ----
  if (evt == ButtonEvent::BACK) {
    screenStack.pop();
    renderCurrentScreen();
    return;
  }

  // ---- 其他按键在子页面暂不处理 ----
}

// ==================== 按键读取 ====================
// 简单去抖：首次检测到按下时开始计时，稳定后返回事件，释放后才允许下一次
ButtonEvent readButtonEvent() {
  static unsigned long pressStartMs = 0;
  static ButtonEvent pendingEvent = ButtonEvent::NONE;
  static bool waitingForRelease = false;
  const unsigned long debounceMs = 30;  // 30ms 去抖

  // 读当前引脚状态（LOW = 按下）
  bool up   = digitalRead(PIN_BTN_UP);
  bool down = digitalRead(PIN_BTN_DOWN);
  bool ok   = digitalRead(PIN_BTN_OK);
  bool back = digitalRead(PIN_BTN_BACK);

  unsigned long now = millis();

  // ---- 等待释放阶段 ----
  if (waitingForRelease) {
    if (up && down && ok && back) {
      waitingForRelease = false;  // 全部松开
    }
    return ButtonEvent::NONE;
  }

  // ---- 等待去抖稳定 ----
  if (pendingEvent != ButtonEvent::NONE) {
    if (now - pressStartMs >= debounceMs) {
      ButtonEvent evt = pendingEvent;
      pendingEvent = ButtonEvent::NONE;
      waitingForRelease = true;
      Serial.print("[按键] 检测到: ");
      switch (evt) {
        case ButtonEvent::UP:   Serial.println("UP"); break;
        case ButtonEvent::DOWN: Serial.println("DOWN"); break;
        case ButtonEvent::OK:   Serial.println("OK"); break;
        case ButtonEvent::BACK: Serial.println("BACK"); break;
        default:                Serial.println("?"); break;
      }
      return evt;
    }
    return ButtonEvent::NONE;  // 去抖中，继续等待
  }

  // ---- 检测新的按键按下 ----
  ButtonEvent detected = ButtonEvent::NONE;
  if (!up)   detected = ButtonEvent::UP;
  else if (!down) detected = ButtonEvent::DOWN;
  else if (!ok)   detected = ButtonEvent::OK;
  else if (!back) detected = ButtonEvent::BACK;

  if (detected != ButtonEvent::NONE) {
    pressStartMs = now;
    pendingEvent = detected;
  }

  return ButtonEvent::NONE;  // 等去抖完再返回
}
