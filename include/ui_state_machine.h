// 防止头文件重复包含（Include Guard）的宏定义
#ifndef UI_STATE_MACHINE_H
#define UI_STATE_MACHINE_H

#include <Arduino.h> // 引入 Arduino 核心库，以使用引脚控制函数、基础数据类型等

// ------------------ 硬件引脚定义 ------------------
#define PIN_BTN_UP    14 // 定义“向上”按键连接在 GPIO 14
#define PIN_BTN_DOWN  15 // 定义“向下”按键连接在 GPIO 15
#define PIN_BTN_OK    16 // 定义“确认”按键连接在 GPIO 16
#define PIN_BTN_BACK  17 // 定义“返回”按键连接在 GPIO 17

// ------------------ 枚举：所有屏幕/页面 ID ------------------
// 使用强类型枚举（enum class）避免命名冲突，用于标识当前处于哪个界面
enum class ScreenID {
    MAIN_MENU,        // 0: 主菜单界面
    NOVEL_LIST,       // 1: 小说列表界面
    COMIC_LIST,       // 2: 漫画列表界面
    CLOCK_MENU,       // 3: 时钟功能菜单界面
    CALENDAR_VIEW,    // 4: 日历查看界面
    WORD_MENU,        // 5: 单词功能菜单界面
    WEATHER_TODO,     // 6: 天气与待办事项界面
    SETTINGS,         // 7: 系统设置界面
    CLOCK_STOPWATCH,  // 8: 时钟子页面：秒表
    CLOCK_COUNTDOWN,  // 9: 时钟子页面：倒计时
    CLOCK_HISTORY,    // 10: 时钟子页面：历史记录/闹钟历史
    WORD_BOOK_SELECT, // 11: 单词子页面：选择词书（如四六级、考研词汇）
    WORD_STUDY,       // 12: 单词子页面：背单词主界面
    WORD_HISTORY,     // 13: 单词子页面：背词历史/错词本
    MAX_SCREENS       // 14: 标记位，表示总共有多少个屏幕页面（方便数组初始化和边界检查）
};

// ------------------ 枚举：按键事件 ------------------
// 标识当前用户按下了哪个键，或者没有按键
enum class ButtonEvent {
    NONE, // 没有按键按下（空闲状态）
    UP,   // 按下了“向上”键
    DOWN, // 按下了“向下”键
    OK,   // 按下了“确认”键
    BACK  // 按下了“返回”键
};

// ------------------ 结构体：菜单单项 ------------------
struct MenuItem {
    const char* label;  // 菜单显示的文字内容（例如 "背单词", "设置"）
    ScreenID target;    // 点击此项后，系统应该跳转到的目标页面 ID
};

// ------------------ 结构体：列表菜单状态 ------------------
struct ListMenuState {
    const MenuItem* items; // 指向菜单项数组的指针（存放当前菜单的所有选项）
    int itemCount;         // 当前菜单包含的选项总数
    int cursor;            // 当前光标指向第几个选项（0 代表第一项）
};

// =========================================================================
// 3. 页面历史记录栈类：ScreenStack（先进后出 LIFO 结构）
// =========================================================================
class ScreenStack {
private:
    ScreenID stack[10]; // 用一个大小为 10 的数组来模拟栈（最多支持连续点进 10 层页面）
    int top;            // 栈顶指针：记录当前处于数组的第几个位置（-1 代表栈为空）
public:
    // 构造函数：初始化时，将栈顶指针设为 -1（表示空栈）
    ScreenStack() : top(-1) {}

    // 重置栈：清空历史，并将传入的屏幕设为最底层的唯一页面
    void reset(ScreenID screen) {
        top = 0;              // 将指针指向第 0 个位置
        stack[top] = screen;  // 写入初始屏幕
    }

    // 页面压栈（进入新页面）：把新页面放到最上面
    void push(ScreenID screen) {
        if (top < 9) {            // 边界防溢出保护：如果栈还没满（最多到第 9 个元素）
            stack[++top] = screen; // 栈顶指针先加 1，然后把新屏幕存入
        }
    }

    // 页面出栈（退出当前页）：把最上面的页面拿掉，退回上一页
    void pop() {
        if (top >= 0) { // 边界保护：只要栈里还有页面
            top--;      // 直接将栈顶指针减 1（之前的数据就会被下次 push 覆盖）
        }
    }

    // 获取当前正在显示的页面 ID（也就是最上面的页面）
    ScreenID current() const {
        if (top >= 0) {            // 如果栈不为空
            return stack[top];     // 返回栈顶处的屏幕 ID
        }
        return ScreenID::MAIN_MENU; // 如果栈空了，默认返回主菜单（安全防护）
    }

    // 判断是否能够返回上一页
    bool canGoBack() const {
        return top > 0; // 只要栈里的页面数量大于 1（即 top 索引大于 0），就可以返回
    }

    // 判断栈是否为空
    bool isEmpty() const {
        return top < 0; // 如果 top 小于 0，说明栈内没有任何页面
    }
};

// 声明全局变量 screenStack（在 .cpp 文件中实例化），方便在项目的任何地方调用它来管理页面
extern ScreenStack screenStack;

// ------------------ 外部核心函数声明 ------------------
// 1. 事件分发器：根据传入的按键事件（如 OK、BACK），更新当前的 UI 状态和数据
void dispatchButtonEvent(ButtonEvent evt);

// 2. 按键扫描器：读取物理引脚状态，返回当前发生的按键事件（包含硬件消抖）
ButtonEvent readButtonEvent();

// 3. 屏幕渲染器：根据当前屏幕 ID（即 screenStack.current()），在墨水屏上绘制对应的画面
void renderCurrentScreen();

#endif // UI_STATE_MACHINE_H 的结尾