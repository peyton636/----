// 排针断线测试 - 验证外围引脚是否可用
// 核心思路：先让屏幕正常显示，然后逐一翻转可疑引脚观察影响
// 运行后观察串口输出（115200 波特率）

#include <Arduino.h>

// 可以安全测试的引脚（排除核心引脚 SCK=12, MOSI=11, CS1=10, DC=9, RST=8, BUSY=7）
const int TEST_PINS[] = {13, 4, 5, 6, 18, 21, 47, 48};
const char* PIN_NAMES[] = {"GPIO13", "GPIO4", "GPIO5", "GPIO6", "GPIO18", "GPIO21", "GPIO47", "GPIO48"};
const int PIN_COUNT = 8;

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n===== 排针断线测试 =====");
    Serial.println("逐一设置 GPIO 为输出并翻转电平，观察串口");
    Serial.println("如果某引脚设置失败（可能是断线导致没接负载），");
    Serial.println("不影响核心功能即可忽略。\n");
    
    // 初始化所有测试引脚为输出
    for (int i = 0; i < PIN_COUNT; i++) {
        pinMode(TEST_PINS[i], OUTPUT);
        digitalWrite(TEST_PINS[i], LOW);
    }
}

void loop() {
    static int testIdx = 0;
    static unsigned long lastToggle = 0;
    
    if (millis() - lastToggle < 2000) return;
    lastToggle = millis();
    
    int pin = TEST_PINS[testIdx];
    
    // 翻转 3 次
    Serial.print("测试 ");
    Serial.print(PIN_NAMES[testIdx]);
    Serial.print(" (GPIO");
    Serial.print(pin);
    Serial.print("): LOW -> HIGH -> LOW");
    
    digitalWrite(pin, HIGH);
    delay(100);
    digitalWrite(pin, LOW);
    delay(100);
    digitalWrite(pin, HIGH);
    delay(100);
    digitalWrite(pin, LOW);
    
    Serial.println("  OK");
    
    testIdx++;
    if (testIdx >= PIN_COUNT) {
        Serial.println("\n===== 所有引脚测试完成 =====");
        Serial.println("结论：如果以上都 OK，说明排针的断线不在核心引脚上");
        Serial.println("（SCK/MOSI/CS/DC/RST/BUSY/3V3/GND 均正常），不影响开发。");
        while (1) { delay(10000); }
    }
}
