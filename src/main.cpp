#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <GxEPD2_3C.h>
#include <U8g2_for_Adafruit_GFX.h>
#include "ui_state_machine.h"
#include "web_page.h"

// ==================== WiFi 配置（STA 模式） ====================
const char* WIFI_SSID     = "peyton";   // ← 填入 WiFi 名称
const char* WIFI_PASSWORD = "Aa123456";   // ← 填入 WiFi 密码

// ==================== 硬件初始化 ====================
GxEPD2_3C<GxEPD2_420c_GDEY042Z98, GxEPD2_420c_GDEY042Z98::HEIGHT> display(
    GxEPD2_420c_GDEY042Z98(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

U8G2_FOR_ADAFRUIT_GFX u8g2Fonts;

static SPIClass *g_spi = nullptr;
static bool displayReady = false;
static unsigned long lastTestMs = 0;
static int testCount = 0;

// ==================== HTTP 服务器 ====================
WebServer server(80);

// ==================== 待办数据 ====================
static String g_todoDate = "";
static String g_todoItems[5];
static int    g_todoCount = 0;
static bool   g_hasNewTodos = false;
static bool   g_firstTodoUpdate = true;  // 首次用全刷清屏，后续用局刷

// ==================== 裸 SPI（保留供测试用） ====================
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

// ==================== 待办渲染 ====================
void drawTodoContent() {
    int w = display.width();
    int h = display.height();

    display.fillScreen(GxEPD_WHITE);

    // ---- 标题栏（黑底白字） ----
    display.fillRect(0, 0, w, 50, GxEPD_BLACK);
    u8g2Fonts.setFont(u8g2_font_wqy16_t_gb2312);
    u8g2Fonts.setForegroundColor(GxEPD_WHITE);
    u8g2Fonts.setBackgroundColor(GxEPD_BLACK);
    u8g2Fonts.setCursor(16, 34);
    u8g2Fonts.print("今日待办");

    // ---- 日期（标题栏右侧） ----
    if (g_todoDate.length() > 0) {
        u8g2Fonts.setCursor(w - 130, 34);
        u8g2Fonts.print(g_todoDate.c_str());
    }

    // ---- 分隔线 ----
    display.drawFastHLine(10, 62, w - 20, GxEPD_BLACK);

    // ---- 待办事项列表 ----
    u8g2Fonts.setForegroundColor(GxEPD_BLACK);
    u8g2Fonts.setBackgroundColor(GxEPD_WHITE);

    for (int i = 0; i < g_todoCount; i++) {
        int y = 90 + i * 36;
        // 圆点符号
        display.fillCircle(20, y - 4, 3, GxEPD_BLACK);
        // 事项文字
        u8g2Fonts.setCursor(36, y);
        u8g2Fonts.print(g_todoItems[i].c_str());
    }

    // ---- 底线 ----
    display.drawFastHLine(10, h - 10, w - 20, GxEPD_BLACK);
}

void renderTodoScreen() {
    unsigned long t0 = millis();
    Serial.print("[待办] 渲染中... ");

    if (g_firstTodoUpdate) {
        // 首次：全刷，确保清干净旧画面
        g_firstTodoUpdate = false;
        display.setFullWindow();
        display.firstPage();
        do {
            drawTodoContent();
        } while (display.nextPage());
    } else {
        // 后续：局刷，静默更新
        drawTodoContent();
        display.displayWindowBW(0, 0, display.width(), display.height());
    }

    unsigned long elapsed = millis() - t0;
    Serial.print(elapsed); Serial.println(" ms");
    lastTestMs = millis();
}

// ==================== JSON 解析（轻量，不依赖第三方库） ====================
static String jsonExtractString(const String& json, const String& key) {
    String k = "\"" + key + "\":\"";
    int start = json.indexOf(k);
    if (start < 0) return "";
    start += k.length();
    int end = json.indexOf("\"", start);
    if (end < 0) return "";
    return json.substring(start, end);
}

void handleTodoPost() {
    String body = server.arg("plain");
    Serial.println("[HTTP] POST /api/todos");
    Serial.println(body);

    // 解析日期
    g_todoDate = jsonExtractString(body, "date");

    // 解析 todos 数组: "todos":["a","b","c"]
    g_todoCount = 0;
    int arrStart = body.indexOf("[", body.indexOf("\"todos\":"));
    int arrEnd   = body.lastIndexOf("]");
    if (arrStart > 0 && arrEnd > arrStart) {
        String arr = body.substring(arrStart + 1, arrEnd);
        int pos = 0;
        while (pos < arr.length() && g_todoCount < 5) {
            int itemStart = arr.indexOf("\"", pos);
            if (itemStart < 0) break;
            int itemEnd = arr.indexOf("\"", itemStart + 1);
            if (itemEnd < 0) break;
            g_todoItems[g_todoCount++] = arr.substring(itemStart + 1, itemEnd);
            pos = itemEnd + 1;
        }
    }

    Serial.print("[HTTP] 收到 "); Serial.print(g_todoCount); Serial.println(" 条待办");
    g_hasNewTodos = true;

    server.send(200, "text/plain", "OK");
}

// ==================== 保留的测试函数 ====================
void testFullRefresh() {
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

void testPartialRefresh() {
    testCount++;
    unsigned long t0 = millis();
    Serial.print("[局刷 #"); Serial.print(testCount); Serial.print("] 开始... ");

    display.fillScreen(GxEPD_WHITE);
    display.setTextColor(GxEPD_BLACK);
    display.setTextSize(2);
    display.drawRect(10, 10, 380, 280, GxEPD_BLACK);
    display.setCursor(50, 120);
    display.print("Refresh");
    display.setCursor(50, 155);
    display.print("Test");

    display.displayWindowBW(0, 0, display.width(), display.height());

    unsigned long elapsed = millis() - t0;
    Serial.print(elapsed); Serial.println(" ms");
    lastTestMs = millis();
}

void testRedPolarity() {
    Serial.println("=== 0x00 vs 0xFF 精确测试 ===");
    int buf_size = 400 * 300 / 8;

    rawCmd(0x22); rawData(0xC0); rawCmd(0x20); delay(100);
    rawCmd(0x3C); rawData(0x05);
    rawCmd(0x11); rawData(0x03);
    rawCmd(0x44); rawData(0x00); rawData(0x31);
    rawCmd(0x45); rawData(0x00); rawData(0x00); rawData(0x2B); rawData(0x01);
    rawCmd(0x4E); rawData(0x00);
    rawCmd(0x4F); rawData(0x00); rawData(0x00);

    rawCmd(0x24);
    for (int i = 0; i < buf_size; i++) rawData(0xFF);

    rawCmd(0x4E); rawData(0x00);
    rawCmd(0x4F); rawData(0x00); rawData(0x00);
    rawCmd(0x26);
    for (int i = 0; i < buf_size; i++) rawData(0xFF);

    rawCmd(0x1A); rawData(0x5A); rawData(0x00);
    rawCmd(0x22); rawData(0x91); rawCmd(0x20);
    delay(2);
    rawCmd(0x22); rawData(0xC7); rawCmd(0x20);
    delay(25000);

    rawCmd(0x22); rawData(0xC3); rawCmd(0x20); delay(250);
    Serial.println("测试完成");
    lastTestMs = millis();
}

// ==================== setup ====================
void setup() {
    Serial.begin(115200);
    delay(500);

    // ---- 按键 ----
    pinMode(PIN_BTN_UP, INPUT_PULLUP);
    pinMode(PIN_BTN_DOWN, INPUT_PULLUP);
    pinMode(PIN_BTN_OK, INPUT_PULLUP);
    pinMode(PIN_BTN_BACK, INPUT_PULLUP);

    // ---- SPI & 墨水屏 ----
    SPIClass *spi = new SPIClass(SPI);
    spi->begin(EPD_SCK, -1, EPD_MOSI, EPD_CS);
    g_spi = spi;
    display.epd2.selectSPI(*spi, SPISettings(4000000, MSBFIRST, SPI_MODE0));
    display.init(115200, true, 2, false);
    display.setRotation(0);
    u8g2Fonts.begin(display);

    // ---- 初始画面（全刷，显示启动信息） ----
    display.setFullWindow();
    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);
        display.drawRect(10, 10, 380, 280, GxEPD_BLACK);
        display.setTextSize(2);
        display.setTextColor(GxEPD_BLACK);
        display.setCursor(100, 120);
        display.print("InkTodo");
        display.setTextSize(1);
        display.setCursor(70, 160);
        display.print("Starting WiFi...");
    } while (display.nextPage());

    // ---- WiFi 连接 ----
    Serial.println("\n==============================");
    Serial.println(" 墨水屏待办助手");
    Serial.println("==============================");

    bool wifiOk = false;
    if (strlen(WIFI_SSID) > 0) {
        Serial.print("WiFi: ");
        Serial.println(WIFI_SSID);

        // 清除之前的连接状态
        WiFi.disconnect(true);
        delay(200);
        WiFi.mode(WIFI_STA);
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

        Serial.print("连接中");
        int retry = 0;
        while (WiFi.status() != WL_CONNECTED && retry < 60) {
            delay(500);
            Serial.print(".");
            retry++;
        }
        wifiOk = (WiFi.status() == WL_CONNECTED);

        if (wifiOk) {
            Serial.println("\nWiFi 已连接!");
            Serial.print("IP: ");
            Serial.println(WiFi.localIP());

            // mDNS: 让设备可以用 http://inktodo.local 访问
            if (MDNS.begin("inktodo")) {
                Serial.println("mDNS: http://inktodo.local");
            } else {
                Serial.println("mDNS 启动失败");
            }
        } else {
            Serial.print("\n连接失败，状态码: ");
            Serial.println(WiFi.status());
            Serial.println("常见原因: 1)热点是5GHz(需2.4GHz) 2)密码错误 3)信号太弱");
            // 扫描周边 WiFi 看看能不能搜到
            Serial.println("扫描周边 WiFi:");
            int n = WiFi.scanNetworks();
            for (int i = 0; i < n && i < 10; i++) {
                Serial.print("  ");
                Serial.print(WiFi.SSID(i));
                Serial.print(" (");
                Serial.print(WiFi.RSSI(i));
                Serial.println(" dBm)");
            }
        }
    } else {
        Serial.println("WiFi: (未配置，请在代码中填入 SSID 和密码)");
    }

    // ---- HTTP 路由 ----
    server.on("/", []() {
        server.send(200, "text/html", HTML_PAGE);
    });
    server.on("/api/todos", HTTP_POST, handleTodoPost);
    server.begin();

    if (wifiOk) {
        Serial.print("HTTP 已启动: http://inktodo.local 或 http://");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("HTTP 已启动 (WiFi 未连接，无法外部访问)");
    }

    // ---- 更新画面：显示 IP 状态（局刷，快！） ----
    display.fillScreen(GxEPD_WHITE);
    display.drawRect(10, 10, 380, 280, GxEPD_BLACK);
    display.setTextSize(2);
    display.setTextColor(GxEPD_BLACK);
    display.setCursor(100, 80);
    display.print("InkTodo");

    u8g2Fonts.setFont(u8g2_font_wqy16_t_gb2312);
    u8g2Fonts.setForegroundColor(GxEPD_BLACK);
    u8g2Fonts.setBackgroundColor(GxEPD_WHITE);

    if (wifiOk) {
        u8g2Fonts.setCursor(40, 120);
        u8g2Fonts.print("浏览器打开:");
        display.setTextSize(2);
        display.setTextColor(GxEPD_BLACK);
        display.setCursor(40, 155);
        display.print("inktodo.local");
        display.setTextSize(1);
        u8g2Fonts.setCursor(40, 195);
        u8g2Fonts.print("或访问 IP:");
        display.setCursor(40, 215);
        display.print(WiFi.localIP());
    } else {
        u8g2Fonts.setCursor(40, 130);
        u8g2Fonts.print("WiFi 未连接");
        u8g2Fonts.setCursor(40, 170);
        u8g2Fonts.print("请填入 SSID 和密码");
        u8g2Fonts.setCursor(40, 210);
        u8g2Fonts.print("按 BACK 键测试红显");
    }

    display.displayWindowBW(0, 0, display.width(), display.height());

    displayReady = true;
    lastTestMs = millis();
    Serial.println("初始化完成");
}

// ==================== loop ====================
void loop() {
    // ---- 必须高频调用，处理 HTTP 请求 ----
    server.handleClient();

    // ---- 检测新待办 → 渲染到墨水屏 ----
    if (g_hasNewTodos) {
        g_hasNewTodos = false;
        renderTodoScreen();
    }

    // ---- 按键（保留测试功能：UP=全刷 DOWN=局刷 BACK=红色测试） ----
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
            while (1) { delay(1000); }
            break;
        case ButtonEvent::BACK:
            Serial.println(">>> 红色极性测试 (0x00 vs 0xFF) <<<");
            testRedPolarity();
            break;
    }
}
