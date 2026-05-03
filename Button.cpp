
#include "Button.h"

// ==================== 构造函数 ====================
Button::Button() {
    pin = PIN_FEED_BUTTON;
    isInitialized = false;
    lastState = HIGH;  // 假设使用上拉电阻，未按下时为高电平
    currentState = HIGH;
    lastDebounceTime = 0;
    pressStartTime = 0;
    lastReleaseTime = 0;
    clickCount = 0;
    pendingEvent = ButtonEvent::NONE;
}

// ==================== 析构函数 ====================
Button::~Button() {
    // 不需要特别清理
}

// ==================== 初始化函数 ====================
bool Button::begin(int pinNumber) {
    pin = pinNumber;
    
    DEBUG_PRINTLN("[按键系统] 开始初始化...");
    
    // 设置引脚为输入模式，使用内部上拉电阻
    pinMode(pin, INPUT_PULLUP);
    
    // 读取初始状态
    lastState = digitalRead(pin);
    currentState = lastState;
    
    isInitialized = true;
    
    DEBUG_PRINT("[按键系统] 使用引脚: ");
    DEBUG_PRINTLN(pin);
    DEBUG_PRINT("[按键系统] 消抖延时: ");
    DEBUG_PRINT(DEBOUNCE_DELAY);
    DEBUG_PRINTLN(" ms");
    DEBUG_PRINT("[按键系统] 长按判定: ");
    DEBUG_PRINT(LONG_PRESS_DELAY);
    DEBUG_PRINTLN(" ms");
    DEBUG_PRINT("[按键系统] 双击间隔: ");
    DEBUG_PRINT(DOUBLE_CLICK_DELAY);
    DEBUG_PRINTLN(" ms");
    DEBUG_PRINTLN("[按键系统] 初始化成功!");
    DEBUG_PRINTLN("[按键系统] 使用说明:");
    DEBUG_PRINTLN("[按键系统]   - 短按: 手动投喂");
    DEBUG_PRINTLN("[按键系统]   - 长按: 切换显示页面");
    
    return true;
}

// ==================== 更新函数 ====================
void Button::update() {
    if (!isInitialized) {
        return;
    }
    
    unsigned long currentTime = millis();
    
    // 读取当前引脚状态
    bool reading = digitalRead(pin);
    
    // 如果状态改变（可能是抖动）
    if (reading != lastState) {
        lastDebounceTime = currentTime;
    }
    
    // 如果状态稳定了一段时间
    if ((currentTime - lastDebounceTime) > DEBOUNCE_DELAY) {
        // 状态确实改变了
        if (reading != currentState) {
            currentState = reading;
            
            // 处理按下事件 (低电平)
            if (currentState == LOW) {
                pressStartTime = currentTime;
                DEBUG_PRINTLN("[按键系统] 按键按下");
            }
            // 处理释放事件 (高电平)
            else {
                unsigned long pressDuration = currentTime - pressStartTime;
                DEBUG_PRINT("[按键系统] 按键释放, 持续时间: ");
                DEBUG_PRINT(pressDuration);
                DEBUG_PRINTLN(" ms");
                
                // 判断是长按还是短按
                if (pressDuration >= LONG_PRESS_DELAY) {
                    // 长按
                    DEBUG_PRINTLN("[按键系统] 检测到长按");
                    pendingEvent = ButtonEvent::LONG_PRESS;
                    clickCount = 0;  // 长按后重置点击计数
                } else {
                    // 短按，检查是否是双击
                    clickCount++;
                    
                    if (clickCount == 1) {
                        // 第一次点击，记录时间
                        lastReleaseTime = currentTime;
                    } else if (clickCount >= 2) {
                        // 双击
                        DEBUG_PRINTLN("[按键系统] 检测到双击");
                        pendingEvent = ButtonEvent::DOUBLE_CLICK;
                        clickCount = 0;
                    }
                }
            }
        }
    }
    
    // 检查是否是单次短按（等待双击超时）
    if (clickCount == 1 && (currentTime - lastReleaseTime) > DOUBLE_CLICK_DELAY) {
        DEBUG_PRINTLN("[按键系统] 检测到短按");
        pendingEvent = ButtonEvent::SHORT_PRESS;
        clickCount = 0;
    }
    
    // 更新上次状态
    lastState = reading;
}

// ==================== 获取按键事件 ====================
ButtonEvent Button::getEvent() {
    ButtonEvent event = pendingEvent;
    pendingEvent = ButtonEvent::NONE;  // 清除事件
    return event;
}

// ==================== 调试输出函数 ====================
void Button::printDebugInfo() {
    DEBUG_PRINTLN("========== 按键系统信息 ==========");
    DEBUG_PRINT("初始化状态: ");
    DEBUG_PRINTLN(isInitialized ? "已初始化" : "未初始化");
    DEBUG_PRINT("使用引脚: ");
    DEBUG_PRINTLN(pin);
    DEBUG_PRINT("当前状态: ");
    DEBUG_PRINTLN(currentState == LOW ? "按下" : "释放");
    DEBUG_PRINT("点击计数: ");
    DEBUG_PRINTLN(clickCount);
    DEBUG_PRINT("待处理事件: ");
    switch (pendingEvent) {
        case ButtonEvent::NONE:
            DEBUG_PRINTLN("无");
            break;
        case ButtonEvent::SHORT_PRESS:
            DEBUG_PRINTLN("短按");
            break;
        case ButtonEvent::LONG_PRESS:
            DEBUG_PRINTLN("长按");
            break;
        case ButtonEvent::DOUBLE_CLICK:
            DEBUG_PRINTLN("双击");
            break;
    }
    DEBUG_PRINTLN("====================================");
}
