
#include "Button.h"

// ==================== 构造函数 ====================
Button::Button() {
    pin = PIN_FEED_BUTTON;
    isInitialized = false;
    lastState = HIGH;  // 使用上拉电阻，未按下时为高电平
    currentState = HIGH;
    lastDebounceTime = 0;
    pressStartTime = 0;
    lastReleaseTime = 0;
    clickCount = 0;
    pendingEvent = ButtonEvent::NONE;
    veryLongPressTriggered = false;  // 新增: 超长按标志
}

// ==================== 析构函数 ====================
Button::~Button() {
}

// ==================== 初始化函数 ====================
bool Button::begin(int pinNumber) {
    pin = pinNumber;
    
    DEBUG_PRINTLN("[按键系统] 开始初始化...");
    
    pinMode(pin, INPUT_PULLUP);
    
    lastState = digitalRead(pin);
    currentState = lastState;
    
    isInitialized = true;
    
    DEBUG_PRINT("[按键系统] 使用引脚: ");
    DEBUG_PRINTLN(pin);
    DEBUG_PRINT("[按键系统] 消抖延时: ");
    DEBUG_PRINT(DEBOUNCE_DELAY);
    DEBUG_PRINTLN(" ms");
    DEBUG_PRINT("[按键系统] 短按: < ");
    DEBUG_PRINT(LONG_PRESS_DELAY);
    DEBUG_PRINTLN(" ms");
    DEBUG_PRINT("[按键系统] 长按: ");
    DEBUG_PRINT(LONG_PRESS_DELAY);
    DEBUG_PRINT(" - ");
    DEBUG_PRINT(VERY_LONG_PRESS_DELAY);
    DEBUG_PRINTLN(" ms");
    DEBUG_PRINT("[按键系统] 超长按: >= ");
    DEBUG_PRINT(VERY_LONG_PRESS_DELAY);
    DEBUG_PRINTLN(" ms");
    DEBUG_PRINT("[按键系统] 双击间隔: ");
    DEBUG_PRINT(DOUBLE_CLICK_DELAY);
    DEBUG_PRINTLN(" ms");
    DEBUG_PRINTLN("[按键系统] 初始化成功!");
    DEBUG_PRINTLN("");
    DEBUG_PRINTLN("[按键系统] 使用说明:");
    DEBUG_PRINTLN("[按键系统]   - 短按: 手动投喂 / 设置模式中+1");
    DEBUG_PRINTLN("[按键系统]   - 长按(1-3秒): 切换页面 / 设置模式中下一项");
    DEBUG_PRINTLN("[按键系统]   - 超长按(>=3秒): 进入/退出设置模式");
    DEBUG_PRINTLN("[按键系统]   - 双击: 停止报警 / 设置模式中取消");
    
    return true;
}

// ==================== 更新函数 ====================
void Button::update() {
    if (!isInitialized) {
        return;
    }
    
    unsigned long currentTime = millis();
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
                veryLongPressTriggered = false;  // 重置超长按标志
                DEBUG_PRINTLN("[按键系统] 按键按下");
            }
            // 处理释放事件 (高电平)
            else {
                unsigned long pressDuration = currentTime - pressStartTime;
                DEBUG_PRINT("[按键系统] 按键释放, 持续时间: ");
                DEBUG_PRINT(pressDuration);
                DEBUG_PRINTLN(" ms");
                
                // 如果已经触发了超长按，不处理普通事件
                if (veryLongPressTriggered) {
                    DEBUG_PRINTLN("[按键系统] 超长按已触发，忽略普通释放事件");
                    veryLongPressTriggered = false;
                }
                // 判断是长按还是短按
                else if (pressDuration >= LONG_PRESS_DELAY) {
                    // 长按 (但小于超长按)
                    DEBUG_PRINTLN("[按键系统] 检测到长按");
                    pendingEvent = ButtonEvent::LONG_PRESS;
                    clickCount = 0;
                } else {
                    // 短按，检查是否是双击
                    clickCount++;
                    
                    if (clickCount == 1) {
                        lastReleaseTime = currentTime;
                    } else if (clickCount >= 2) {
                        DEBUG_PRINTLN("[按键系统] 检测到双击");
                        pendingEvent = ButtonEvent::DOUBLE_CLICK;
                        clickCount = 0;
                    }
                }
            }
        }
        // 按键保持按下状态，检测超长按
        else if (currentState == LOW && !veryLongPressTriggered) {
            unsigned long pressDuration = currentTime - pressStartTime;
            
            // 检测超长按 (>= 3秒)
            if (pressDuration >= VERY_LONG_PRESS_DELAY) {
                DEBUG_PRINTLN("[按键系统] 检测到超长按 (>= 3秒)");
                pendingEvent = ButtonEvent::VERY_LONG_PRESS;
                veryLongPressTriggered = true;  // 标记已触发
                clickCount = 0;  // 重置点击计数
            }
        }
    }
    
    // 检查是否是单次短按（等待双击超时）
    if (clickCount == 1 && (currentTime - lastReleaseTime) > DOUBLE_CLICK_DELAY) {
        // 检查是否在这期间按下了超长按
        if (!veryLongPressTriggered) {
            DEBUG_PRINTLN("[按键系统] 检测到短按");
            pendingEvent = ButtonEvent::SHORT_PRESS;
        }
        clickCount = 0;
    }
    
    lastState = reading;
}

// ==================== 获取按键事件 ====================
ButtonEvent Button::getEvent() {
    ButtonEvent event = pendingEvent;
    pendingEvent = ButtonEvent::NONE;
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
    DEBUG_PRINT("超长按已触发: ");
    DEBUG_PRINTLN(veryLongPressTriggered ? "是" : "否");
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
        case ButtonEvent::VERY_LONG_PRESS:
            DEBUG_PRINTLN("超长按");
            break;
        case ButtonEvent::DOUBLE_CLICK:
            DEBUG_PRINTLN("双击");
            break;
    }
    DEBUG_PRINTLN("====================================");
}
