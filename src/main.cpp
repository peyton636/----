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

    int buf_size = 400 * 300 / 8;
    int row_bytes = 400 / 8; // 50 bytes per row

    // ---- 1. 构建 0x24 图案 ----
    uint8_t *buf = (uint8_t *)malloc(buf_size);
    memset(buf, 0xFF, buf_size); // 全白底 0xFF

    // 黑色矩形边框：上下横线
    memset(buf + 10 * row_bytes, 0x00, row_bytes);     // 上横线 y=10
    memset(buf + 289 * row_bytes, 0x00, row_bytes);     // 下横线 y=289

    // 左右竖线（逐行画）
    for (int y = 10; y <= 289; y++) {
        buf[y * row_bytes + 1] = 0x00;   // 左边 x=8~15（第2字节）
        buf[y * row_bytes + 47] = 0x00;  // 右边 x=376~383（第48字节）
    }

    // 模拟文字（几条粗横线在中间）
    for (int y = 120; y < 136; y++) memset(buf + y * row_bytes + 6, 0x00, 10);  // "test" bar
    for (int y = 155; y < 171; y++) memset(buf + y * row_bytes + 6, 0x00, 10);  // "refresh" bar

    // ---- 2. 上电 & 初始化 ----
    rawCmd(0x22); rawData(0xC0); rawCmd(0x20); delay(100);
    rawCmd(0x3C); rawData(0x81);   // 边框跟随源电压
    rawCmd(0x21); rawData(0x00); rawData(0x00);  // X/Y 起始地址
    rawCmd(0x11); rawData(0x03);
    rawCmd(0x44); rawData(0x00); rawData(0x31);
    rawCmd(0x45); rawData(0x00); rawData(0x00); rawData(0x2B); rawData(0x01);
    rawCmd(0x4E); rawData(0x00);
    rawCmd(0x4F); rawData(0x00); rawData(0x00);

    // ---- 3. 写 0x24 (BW) ----
    rawCmd(0x24);
    for (int i = 0; i < buf_size; i++) rawData(buf[i]);

    // ---- 4. 写 0x26 (RED) = 全 0x00，压制红粒子 ----
    rawCmd(0x4E); rawData(0x00);
    rawCmd(0x4F); rawData(0x00); rawData(0x00);
    rawCmd(0x26);
    for (int i = 0; i < buf_size; i++) rawData(0x00);

    free(buf);

    // ---- 5. 局刷专用 LUT：BW 正常驱动 + RED 永远 VSH(按到底) ----
    
    static const uint8_t lut_partial_suppress_red[] = {
            // ===== 电压设置（字节0~34，共35字节）=====
            // 每字节 bit[7:6]=PhaseA  bit[5:4]=PhaseB  bit[3:2]=PhaseC  bit[1:0]=PhaseD
            // 源极编码: 00=VSS(0V)  01=VSH1(+15V)  10=VSL(-15V)  11=VSH2(+5V)
            // VCOM编码: 00=DCVCOM(-2V)  01=VSH1+DCVCOM(+13V)  10=VSL+DCVCOM(-17V)  11=浮空

            // LUT0 变成黑色，
            0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

            // LUT1 变成白色
            0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

            // LUT2 红黑
         
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

            // LUT3 红白 
           
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

            // LUT4 基础vcom
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

            // ===== 时序设置（字节35~69，共35字节）=====
            // 每组5字节: TP[A] TP[B] TP[C] TP[D] RP[n]
            // TP=0跳过该相位, RP=0表示执行1次

            // Group0: PhaseA=40帧(清红驱白), PhaseB=25帧(驱黑), CD跳过 原来是 ox28 49帧
            0x28, 0x00, 0x00, 0x00, 0x02,

            // Group1~6: 全部跳过
            0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00,

            // ===== 驱动参数（字节70~75）=====
            0x17,  // VGH  = 20V   → 写入0x03
            0x41,  // VSH1 = 15V   → 写入0x04 byte1 原来是 0x41 15v 
            0xA8,  // VSH2 = 5V    → 写入0x04 byte2
            0x32,  // VSL  = -9V  → 写入0x04 byte3  原来是 0x1E -9v  0x32 -15v
            0x2C,  // 空白行 = 44  → 写入0x3A
            0x0A,  // 栅极行宽     → 写入0x3B
};
    rawCmd(0x32);
    for (int i = 0; i < sizeof(lut_partial_suppress_red); i++)
        rawData(lut_partial_suppress_red[i]);

    // ---- 6. 触发局刷 ----
    rawCmd(0x22); rawData(0xCF); rawCmd(0x20);
    delay(1000);  // 等待局刷完成

    // 下电
    rawCmd(0x22); rawData(0xC3); rawCmd(0x20); delay(250);

    unsigned long elapsed = millis() - t0;
    Serial.print(elapsed); Serial.println(" ms");
    lastTestMs = millis();
}




void testRedPolarity()
{
    Serial.println("=== 0x00 vs 0xFF 精确测试 ===");
    int buf_size = 400 * 300 / 8;

    // ---- 1. 上电 ----
    rawCmd(0x22); rawData(0xC0); rawCmd(0x20); delay(100);

    // ---- 2. 数据模式 & 窗口 ----
    rawCmd(0x3C); rawData(0x05);   // 跟随源电压（跟库一致）
    rawCmd(0x11); rawData(0x03);
    rawCmd(0x44); rawData(0x00); rawData(0x31);
    rawCmd(0x45); rawData(0x00); rawData(0x00); rawData(0x2B); rawData(0x01);
    rawCmd(0x4E); rawData(0x00);
    rawCmd(0x4F); rawData(0x00); rawData(0x00);

    // ---- 3. 写 0x24 = 全白 ----
    rawCmd(0x24);
    for (int i = 0; i < buf_size; i++) rawData(0xFF);

    // ---- 4. 写 0x26 = 左半边 0x00，右半边 0xFF ----
    rawCmd(0x4E); rawData(0x00);
    rawCmd(0x4F); rawData(0x00); rawData(0x00);
    rawCmd(0x26);
    for (int i = 0; i < buf_size / 2; i++) rawData(0xFF);  // 左半 = 0xFF
    for (int i = 0; i < buf_size / 2; i++) rawData(0xFF);  // 右半 = 0xFF

    // ---- 5. 用 OTP LUT 全刷（跟库 _Update_Full 完全一致）----
    // 不写 0x32，让 SSD1683 用内置三色波形
    rawCmd(0x1A); rawData(0x5A); rawData(0x00);  // 温度 = 90°C
    rawCmd(0x22); rawData(0x91); rawCmd(0x20);   // 加载温度补偿 LUT
    delay(2);
    rawCmd(0x22); rawData(0xC7); rawCmd(0x20);   // 全刷
    delay(25000);  // 等待 BUSY（全刷最长 25s）

    // 下电
    rawCmd(0x22); rawData(0xC3); rawCmd(0x20); delay(250);

    Serial.println("左半边: 0x26=0x00 | 右半边: 0x26=0xFF");
    Serial.println("哪边是红色，说明 0x26 那个值=红色");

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
        case ButtonEvent::BACK:
            Serial.println(">>> 红色极性测试 (0x00 vs 0xFF) <<<");
            testRedPolarity();
            break;
    }
}