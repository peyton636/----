// 4.2寸 黑白红三色墨水屏 驱动示例（含图片显示）
// 硬件: ESP32-S3 + YuToo DIY 24P驱动板 v1.4
// 屏幕: HINK-E042A13-A0 (400x300, 黑白红三色)

#include <GxEPD2_3C.h>
#include <U8g2_for_Adafruit_GFX.h>
#include "ui_state_machine.h"

// ============================================================
// 如何显示自己的图片：
// 1. 用画图工具把图片缩小到 400x300 以内
// 2. 打开 https://javl.github.io/image2cpp/
// 3. 上传图片，设置画布大小，选 "Arduino code"
// 4. 生成代码后，把数组粘贴到下面
// 5. 用 display.drawBitmap() 或 drawImage() 显示
// ============================================================


// 4.2寸黑白红三色墨水屏驱动类
// GDEW042Z15 是 4.2寸黑白红三色的通用驱动型号
GxEPD2_3C<GxEPD2_420c_GDEY042Z98, GxEPD2_420c_GDEY042Z98::HEIGHT> display(
    GxEPD2_420c_GDEY042Z98(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

U8G2_FOR_ADAFRUIT_GFX u8g2Fonts;

void setup()
{
    Serial.begin(115200);
    Serial.println("墨水屏初始化中...");

    // 初始化按键引脚
    pinMode(PIN_BTN_UP, INPUT_PULLUP);
    pinMode(PIN_BTN_DOWN, INPUT_PULLUP);
    pinMode(PIN_BTN_OK, INPUT_PULLUP);
    pinMode(PIN_BTN_BACK, INPUT_PULLUP);// 上拉输入

    // 初始化 SPI（使用自定义引脚）
    SPIClass *spi = new SPIClass(SPI);
    spi->begin(EPD_SCK, -1, EPD_MOSI, EPD_CS);  // SCK, MISO(不用), MOSI, SS

    display.epd2.selectSPI(*spi, SPISettings(4000000, MSBFIRST, SPI_MODE0));// 配置和 墨水屏通信的spi接口 

    // 初始化墨水屏
    display.init(115200, true, 2, false);
    display.setRotation(0);  // 0=竖屏, 1=横屏

    // 初始化字体
    u8g2Fonts.begin(display);
    u8g2Fonts.setFontMode(1);
    u8g2Fonts.setFontDirection(0);
    u8g2Fonts.setForegroundColor(GxEPD_BLACK);
    u8g2Fonts.setBackgroundColor(GxEPD_WHITE);

    Serial.println("墨水屏初始化完成!");

    // 初始化状态机，显示主菜单
    screenStack.reset(ScreenID::MAIN_MENU);
    renderCurrentScreen();

    Serial.println("主菜单显示完成!");
}

void loop()
{
    ButtonEvent evt = readButtonEvent();
    if (evt != ButtonEvent::NONE) {
        Serial.print("按键事件: ");
        switch (evt) {
            case ButtonEvent::UP:    Serial.println("UP"); break;
            case ButtonEvent::DOWN:  Serial.println("DOWN"); break;
            case ButtonEvent::OK:    Serial.println("OK"); break;
            case ButtonEvent::BACK:  Serial.println("BACK"); break;
            default: break;
        }
        dispatchButtonEvent(evt);
    }
    // 注意：这里不再使用 delay()。
    // readButtonEvent() 内部用 millis() 非阻塞消抖，
    // loop 空转让 CPU 可以及时响应按键中断
}
