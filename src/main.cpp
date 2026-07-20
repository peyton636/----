// 刷新速度测试: UP=全刷, DOWN=局刷, OK=停止
#include <GxEPD2_3C.h>
#include "ui_state_machine.h"

GxEPD2_3C<GxEPD2_420c_GDEY042Z98, GxEPD2_420c_GDEY042Z98::HEIGHT> display(
    GxEPD2_420c_GDEY042Z98(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

static SPIClass *g_spi = nullptr;
static bool displayReady = false;
static unsigned long lastTestMs = 0;
static int testCount = 0;

// 裸 SPI 命令发送（代替 protected 的 _writeCommand/_writeData）
static void rawCmd(uint8_t c) {
    g_spi->beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
    digitalWrite(EPD_DC, LOW);
    digitalWrite(EPD_CS, LOW);
    g_spi->transfer(c);
    digitalWrite(EPD_CS, HIGH);
    digitalWrite(EPD_DC, HIGH);
    g_spi->endTransaction();
}
static void rawData(uint8_t d) {
    g_spi->beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
    digitalWrite(EPD_CS, LOW);
    g_spi->transfer(d);
    digitalWrite(EPD_CS, HIGH);
    g_spi->endTransaction();
}

void setup()
{
    Serial.begin(115200);
    delay(500);

    pinMode(PIN_BTN_UP, INPUT_PULLUP);
    pinMode(PIN_BTN_DOWN, INPUT_PULLUP);
    pinMode(PIN_BTN_OK, INPUT_PULLUP);
    pinMode(PIN_BTN_BACK, INPUT_PULLUP);

    SPIClass *spi = new SPIClass(SPI);
    spi->begin(EPD_SCK, -1, EPD_MOSI, EPD_CS);
    g_spi = spi;
    display.epd2.selectSPI(*spi, SPISettings(4000000, MSBFIRST, SPI_MODE0));

    display.init(115200, true, 2, false);
    display.setRotation(0);

    Serial.println("\n==============================");
    Serial.println(" 刷新速度测试");
    Serial.println(" UP  = 全局刷新");
    Serial.println(" DOWN = 局部刷新");
    Serial.println(" OK  = 停止");
    Serial.println("==============================\n");

    // 先画一个初始画面
    display.setFullWindow();
    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);
        display.setTextColor(GxEPD_BLACK);
        display.setTextSize(2);
        display.setCursor(50, 130);
        display.print("speed test ");
        display.drawRect(10, 10, 380, 280, GxEPD_BLACK);
    } while (display.nextPage());

    displayReady = true;
    lastTestMs = millis();
    Serial.println("初始画面完成，请按键测试");
}

void testFullRefresh()
{
    testCount++;
    unsigned long t0 = millis();
    Serial.print("[全刷 #"); Serial.print(testCount); Serial.print("] 开始... ");

    display.setFullWindow();
    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);
        display.setTextColor(GxEPD_BLACK);
        display.setTextSize(2);
        display.setCursor(50, 100);
        display.print("Full Refresh");
        display.setCursor(50, 150);
        display.print("#");
        display.print(testCount);
        display.drawRect(10, 10, 380, 280, GxEPD_BLACK);
    } while (display.nextPage());

    unsigned long elapsed = millis() - t0;
    Serial.print(elapsed); Serial.println(" ms");
    lastTestMs = millis();
}

void testPartialRefresh() 
{ 
    testCount++; 
    unsigned long t0 = millis(); 
    Serial.print("[局刷 #"); Serial.print(testCount); Serial.print("] 开始... "); 

    // 使用标准API的局部窗口 + nextPageBW() 实现快速局部更新
    display.setPartialWindow(0, 0, 400, 300);
    display.firstPage();
    Serial.print("COME OUT");
    do {
        display.fillScreen(GxEPD_WHITE);
        display.setTextColor(GxEPD_BLACK);
        display.setTextSize(2);
        display.setCursor(50, 130);
        display.print("refresh test");
        display.drawRect(10, 10, 380, 280, GxEPD_BLACK);
    } while (display.nextPageBW());

    unsigned long elapsed = millis() - t0;
    Serial.print(elapsed); Serial.println(" ms");
    lastTestMs = millis();
}

void loop()
{
    ButtonEvent evt = readButtonEvent();
    if (evt == ButtonEvent::NONE) return;

    switch (evt) {
        case ButtonEvent::UP:
            Serial.println(">>> 触发全局刷新测试 <<<");
            testFullRefresh();
            break;
        case ButtonEvent::DOWN:
            Serial.println(">>> 触发局部刷新测试 <<<");
            testPartialRefresh();
            break;
        case ButtonEvent::OK:
            Serial.println("\n===== 测试结束 =====");
            Serial.print("总测试次数: "); Serial.println(testCount);
            while(1) { delay(1000); }
            break;
        default:
            break;
    }
}
