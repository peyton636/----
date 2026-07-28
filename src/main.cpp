// #include <WiFi.h>
// #include <WebServer.h>
// #include <HTTPClient.h>
// #include <ESPmDNS.h>
#include <GxEPD2_3C.h>
#include <U8g2_for_Adafruit_GFX.h>
#include "ui_state_machine.h"
#include "web_page.h"

// ==================== WiFi 配置（STA 模式）【已注释】 ====================
// const char* WIFI_SSID     = "peyton";   // ← 填入 WiFi 名称
// const char* WIFI_PASSWORD = "Aa123456";   // ← 填入 WiFi 密码

// ==================== 云服务器配置【已注释】 ====================
// const char* SERVER_URL    = "http://47.97.5.78";
// const int POLL_INTERVAL   = 5000;        // 轮询间隔（毫秒）
// unsigned long lastPollTime = 0;
// int lastVersion = -1;

// ==================== 硬件初始化 ====================
GxEPD2_3C<GxEPD2_420c_GDEY042Z98, GxEPD2_420c_GDEY042Z98::HEIGHT> display(
    GxEPD2_420c_GDEY042Z98(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

U8G2_FOR_ADAFRUIT_GFX u8g2Fonts;

static SPIClass *g_spi = nullptr;
static bool displayReady = false;
static unsigned long lastTestMs = 0;
static int testCount = 0;

// ==================== HTTP 服务器【已注释】 ====================
// WebServer server(80);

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
        // 全刷会把 0x26 写满 0xFF（红色通道），若不同步，下一次局刷会以"全白"
        // 作为上一帧，旧文字无法被 BW 相位擦除 → 字体重叠。这里把刚画好的当前帧
        // 写入 0x26，作为下次局刷的差分基准。
        display.writeCurrentToPrevious();
    } else {
        // 后续：局刷，静默更新
        // 注意：不要调用 writeScreenBuffer，否则会清空芯片内部"上一帧"数据，
        // 导致 SSD1683 在 Normal 模式下无法正确判断像素过渡类型，造成字体重叠。
        // displayWindowBW 内部已完整处理：写当前帧→刷新→存上一帧。
        
        // 绘制新内容（fillScreen会先清除ESP32内存buffer）
        drawTodoContent();
        
        // 执行局部刷新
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

static int jsonExtractInt(const String& json, const String& key) {
    String k = "\"" + key + "\":";
    int start = json.indexOf(k);
    if (start < 0) return 0;
    start += k.length();
    // 跳过空格
    while (start < json.length() && (json[start] == ' ' || json[start] == '\t')) {
        start++;
    }
    int end = start;
    // 找到数字结束位置
    while (end < json.length() && (isdigit(json[end]) || json[end] == '-')) {
        end++;
    }
    return json.substring(start, end).toInt();
}

// void handleTodoPost() {
//     String body = server.arg("plain");
//     Serial.println("[HTTP] POST /api/todos");
//     Serial.println(body);
//     g_todoDate = jsonExtractString(body, "date");
//     g_todoCount = 0;
//     int arrStart = body.indexOf("[", body.indexOf("\"todos\":"));
//     int arrEnd   = body.lastIndexOf("]");
//     if (arrStart > 0 && arrEnd > arrStart) {
//         String arr = body.substring(arrStart + 1, arrEnd);
//         int pos = 0;
//         while (pos < arr.length() && g_todoCount < 5) {
//             int itemStart = arr.indexOf("\"", pos);
//             if (itemStart < 0) break;
//             int itemEnd = arr.indexOf("\"", itemStart + 1);
//             if (itemEnd < 0) break;
//             g_todoItems[g_todoCount++] = arr.substring(itemStart + 1, itemEnd);
//             pos = itemEnd + 1;
//         }
//     }
//     Serial.print("[HTTP] 收到 "); Serial.print(g_todoCount); Serial.println(" 条待办");
//     g_hasNewTodos = true;
//     server.send(200, "text/plain", "OK");
// }

// ==================== 云服务器轮询【已注释】 ====================
// void fetchTodos() {
//     if (WiFi.status() != WL_CONNECTED) {
//         Serial.println("[云服务] WiFi未连接，跳过轮询");
//         return;
//     }
//     Serial.println("[云服务] 正在获取: " + String(SERVER_URL) + "/api/todos");
//     WiFiClient client;
//     const int port = 80;
//     String host = String(SERVER_URL);
//     host.replace("http://", "");
//     Serial.print("[云服务] 连接到: "); Serial.println(host);
//     if (!client.connect(host.c_str(), port)) {
//         Serial.println("[云服务] 连接失败: connection refused");
//         return;
//     }
//     client.println("GET /api/todos HTTP/1.1");
//     client.println("Host: " + host);
//     client.println("Connection: close");
//     client.println();
//     client.flush();
//     unsigned long timeout = millis();
//     while (!client.available() && millis() - timeout < 3000) {
//         server.handleClient();
//         ButtonEvent netEvt = readButtonEvent();
//         if (netEvt != ButtonEvent::NONE) {
//             dispatchButtonEvent(netEvt);
//         }
//         delay(10);
//     }
//     if (!client.available()) {
//         Serial.println("[云服务] 超时: 服务器无响应");
//         client.stop();
//         return;
//     }
//     String payload = "";
//     while (client.available()) {
//         payload += client.readStringUntil('\n');
//     }
//     client.stop();
//     int httpCode = payload.substring(9, 12).toInt();
//     Serial.print("[云服务] HTTP码: "); Serial.println(httpCode);
//     if (httpCode == 200) {
//         int jsonStart = payload.indexOf("{");
//         int jsonEnd = payload.lastIndexOf("}") + 1;
//         if (jsonStart >= 0 && jsonEnd > jsonStart) {
//             String json = payload.substring(jsonStart, jsonEnd);
//             Serial.println("[云服务] 获取待办成功");
//             Serial.println("[云服务] 响应: " + json);
//             int version = jsonExtractInt(json, "version");
//             Serial.print("[云服务] 当前版本: "); Serial.print(lastVersion); 
//             Serial.print(", 服务器版本: "); Serial.println(version);
//             if (version != lastVersion) {
//                 Serial.println("[云服务] 版本变化，更新墨水屏");
//                 lastVersion = version;
//                 g_todoDate = jsonExtractString(json, "date");
//                 g_todoCount = 0;
//                 int arrStart = json.indexOf("[", json.indexOf("\"todos\":"));
//                 int arrEnd   = json.lastIndexOf("]");
//                 if (arrStart > 0 && arrEnd > arrStart) {
//                     String arr = json.substring(arrStart + 1, arrEnd);
//                     int pos = 0;
//                     while (pos < arr.length() && g_todoCount < 5) {
//                         int itemStart = arr.indexOf("\"", pos);
//                         if (itemStart < 0) break;
//                         int itemEnd = arr.indexOf("\"", itemStart + 1);
//                         if (itemEnd < 0) break;
//                         g_todoItems[g_todoCount++] = arr.substring(itemStart + 1, itemEnd);
//                         pos = itemEnd + 1;
//                     }
//                 }
//                 Serial.println("=== 新待办数据 (v" + String(version) + ") ===");
//                 Serial.println("日期: " + g_todoDate);
//                 for (int i = 0; i < g_todoCount; i++) {
//                     Serial.println(String(i+1) + ". " + g_todoItems[i]);
//                 }
//                 g_hasNewTodos = true;
//             } else {
//                 Serial.println("[云服务] 版本未变化，跳过更新");
//             }
//         } else {
//             Serial.println("[云服务] 响应格式错误");
//         }
//     } else {
//         Serial.print("[云服务] 获取待办失败，HTTP码: ");
//         Serial.println(httpCode);
//     }
// }

// void uploadStatus() {
//     if (WiFi.status() != WL_CONNECTED) {
//         return;
//     }
//     HTTPClient http;
//     String url = String(SERVER_URL) + "/api/upload";
//     String json = "{\"battery\": 85, \"ip\": \"" + WiFi.localIP().toString() + "\"}";
//     Serial.println("[云服务] 上传状态: " + url);
//     http.begin(url);
//     http.addHeader("Content-Type", "application/json");
//     int httpCode = http.POST(json);
//     if (httpCode == HTTP_CODE_OK) {
//         Serial.println("[云服务] 状态上传成功");
//     } else {
//         Serial.print("[云服务] 状态上传失败，HTTP码: ");
//         Serial.println(httpCode);
//     }
//     http.end();
// }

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
    // ---- 串口初始化（等待 USB CDC 就绪） ----
    Serial.begin(115200);
    // 等待串口监视器打开（USB CDC 模式下需要）
    while (!Serial) {
        delay(100);
    }
    delay(500);
    Serial.println("\n\n========================================");
    Serial.println("[DEBUG] 串口已就绪，开始初始化...");
    Serial.println("========================================");

    // ---- 按键 ----
    Serial.println("[1/5] 配置按键引脚...");
    pinMode(PIN_BTN_UP, INPUT_PULLUP);
    pinMode(PIN_BTN_DOWN, INPUT_PULLUP);
    pinMode(PIN_BTN_OK, INPUT_PULLUP);
    pinMode(PIN_BTN_BACK, INPUT_PULLUP);
    Serial.printf("      UP=%d DOWN=%d OK=%d BACK=%d\n",
        PIN_BTN_UP, PIN_BTN_DOWN, PIN_BTN_OK, PIN_BTN_BACK);

    // ---- SPI & 墨水屏 ----
    Serial.println("[2/5] 初始化 SPI 和墨水屏...");
    SPIClass *spi = new SPIClass(SPI);
    spi->begin(EPD_SCK, -1, EPD_MOSI, EPD_CS);
    g_spi = spi;
    display.epd2.selectSPI(*spi, SPISettings(4000000, MSBFIRST, SPI_MODE0));
    display.init(0, true, 2, false);  // 0 = 不使用硬件串口调试
    display.setRotation(0);
    u8g2Fonts.begin(display);
    Serial.println("      墨水屏初始化完成");

    // ---- 初始画面（全刷清屏，同步差分基准） ----
    Serial.println("[3/5] 清屏初始化...");
    display.setFullWindow();
    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);
    } while (display.nextPage());
    // 全刷后同步当前帧到 0x26（上一帧 RAM），否则第一次局刷差分基准为全白导致无变化
    display.writeCurrentToPrevious();
    Serial.println("      初始画面绘制完成");

    // ---- WiFi 连接【已注释】 ----
    // Serial.println("[4/5] 连接 WiFi...");
    // Serial.println("------------------------");
    // 
    // bool wifiOk = false;
    // if (strlen(WIFI_SSID) > 0) {
    //     Serial.print("WiFi: ");
    //     Serial.println(WIFI_SSID);
    //     WiFi.disconnect(true);
    //     delay(200);
    //     WiFi.mode(WIFI_STA);
    //     WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    //     Serial.print("连接中");
    //     int retry = 0;
    //     while (WiFi.status() != WL_CONNECTED && retry < 60) {
    //         delay(500);
    //         Serial.print(".");
    //         retry++;
    //     }
    //     wifiOk = (WiFi.status() == WL_CONNECTED);
    //     if (wifiOk) {
    //         Serial.println("\nWiFi 已连接!");
    //         Serial.print("IP: ");
    //         Serial.println(WiFi.localIP());
    //         if (MDNS.begin("inktodo")) {
    //             Serial.println("mDNS: http://inktodo.local");
    //         } else {
    //             Serial.println("mDNS 启动失败");
    //         }
    //     } else {
    //         Serial.print("\n连接失败，状态码: ");
    //         Serial.println(WiFi.status());
    //         Serial.println("常见原因: 1)热点是5GHz(需2.4GHz) 2)密码错误 3)信号太弱");
    //     }
    // } else {
    //     Serial.println("WiFi: (未配置)");
    // }

    // ---- HTTP 路由【已注释】 ----
    // Serial.println("------------------------");
    // Serial.println("[5/5] 启动 HTTP 服务器...");
    // server.on("/", []() {
    //     server.send(200, "text/html", HTML_PAGE);
    // });
    // server.on("/api/todos", HTTP_POST, handleTodoPost);
    // server.begin();
    // if (wifiOk) {
    //     Serial.print("HTTP 已启动: http://inktodo.local 或 http://");
    //     Serial.println(WiFi.localIP());
    // } else {
    //     Serial.println("HTTP 已启动 (WiFi 未连接)");
    // }

    displayReady = true;
    Serial.println("\n========================================");
    Serial.println("        初始化完成");
    Serial.println("========================================");

    // ---- 硬编码测试数据（用于调试待办页面） ----
    Serial.println("[调试] 设置测试待办数据...");
    g_todoDate = "2026年7月27日";
    g_todoItems[0] = "测试待办事项一";
    g_todoItems[1] = "测试待办事项二";
    g_todoItems[2] = "测试待办事项三";
    g_todoCount = 3;
    Serial.println("[调试] 测试数据已设置");

    // ---- 渲染主页面（2×5 网格） ----
    Serial.println("[菜单] 初始化网格状态...");
    gridState.cursor = 0;
    gridState.cols = 5;
    gridState.rows = 2;
    renderCurrentScreen();
    Serial.println("[菜单] 主页面渲染完成");

    // ---- 按键诊断开始 ----
    Serial.println("\n[按键诊断] 开始监听按键状态...");
    Serial.println("[按键诊断] 格式: UP DOWN OK BACK (0=按下,1=松开)");
}

// ==================== loop ====================
void loop() {
    // ---- 按键原始状态诊断（每 500ms 打印一次） ----
    static unsigned long lastBtnDiag = 0;
    if (millis() - lastBtnDiag >= 500) {
        lastBtnDiag = millis();
        Serial.printf("[按键] UP=%d DOWN=%d OK=%d BACK=%d\n",
            digitalRead(PIN_BTN_UP), digitalRead(PIN_BTN_DOWN),
            digitalRead(PIN_BTN_OK), digitalRead(PIN_BTN_BACK));
    }

    // ---- 按键（优先级最高，每轮必查） ----
    ButtonEvent evt = readButtonEvent();
    if (evt != ButtonEvent::NONE) {
        dispatchButtonEvent(evt);
        return; // 处理完按键立即返回，让下一次 loop 继续响应
    }

    // ---- 必须高频调用，处理 HTTP 请求【已注释】 ----
    // server.handleClient();

    // ---- 定时轮询云服务器【已注释】 ----
    // if (millis() - lastPollTime >= POLL_INTERVAL) {
    //     lastPollTime = millis();
    //     if (WiFi.status() == WL_CONNECTED) {
    //         fetchTodos();
    //         uploadStatus();
    //     } else {
    //         Serial.println("[云服务] WiFi 未连接，跳过轮询");
    //     }
    // }

    // ---- 检测新待办【已注释】 ----
    // if (g_hasNewTodos) {
    //     g_hasNewTodos = false;
    //     Serial.println("[云服务] 已更新待办数据（后台静默，未显示到屏幕）");
    //     Serial.print("  共 "); Serial.print(g_todoCount); Serial.println(" 条");
    //     for (int i = 0; i < g_todoCount; i++) {
    //         Serial.print("  "); Serial.println(g_todoItems[i]);
    //     }
    //     if (screenStack.current() == ScreenID::TODO_VIEW) {
    //         Serial.println("[渲染] 当前在待办页面，立即刷新");
    //         renderTodoScreen();
    //     }
    // }
}
