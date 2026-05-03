
#ifndef BUTTON_H
#define BUTTON_H

#include <Arduino.h>
#include "config.h"

// ==================== 按键事件枚举 ====================
enum class ButtonEvent {
    NONE,           // 无事件
    SHORT_PRESS,    // 短按 (< 1秒)
    LONG_PRESS,     // 长按 (1-3秒)
    VERY_LONG_PRESS,// 超长按 (>= 3秒) - 用于进入设置模式
    DOUBLE_CLICK    // 双击
};

// ==================== 按键管理类 ====================
// 功能说明:
// - 处理按键输入
// - 软件消抖
// - 短按/长按/双击检测
// - 用于手动投喂和页面切换
// =====================================================

class Button {
private:
    int pin;                      // 按键引脚
    bool isInitialized;           // 初始化标志
    
    // 按键状态
    bool lastState;               // 上次状态
    bool currentState;            // 当前状态
    unsigned long lastDebounceTime;  // 上次消抖时间
    unsigned long pressStartTime;     // 按下开始时间
    unsigned long lastReleaseTime;    // 上次释放时间
    
    // 消抖和长按参数
    static const unsigned long DEBOUNCE_DELAY = 50;      // 消抖延时(ms)
    static const unsigned long LONG_PRESS_DELAY = 1000;   // 长按判定时间(ms) - 1秒
    static const unsigned long VERY_LONG_PRESS_DELAY = 3000; // 超长按判定时间(ms) - 3秒
    static const unsigned long DOUBLE_CLICK_DELAY = 300;   // 双击间隔(ms)
    
    // 新增: 超长按是否已触发
    bool veryLongPressTriggered;
    
    // 点击计数
    int clickCount;
    
    // 事件标志
    ButtonEvent pendingEvent;
    
public:
    // ==================== 构造函数 ====================
    Button();
    
    // ==================== 析构函数 ====================
    ~Button();
    
    // ==================== 初始化函数 ====================
    // 功能: 初始化按键引脚
    // 参数: pinNumber - 按键引脚号
    // 返回值: true=初始化成功
    bool begin(int pinNumber = PIN_FEED_BUTTON);
    
    // ==================== 更新函数 ====================
    // 功能: 在loop中调用，更新按键状态
    void update();
    
    // ==================== 获取按键事件 ====================
    // 功能: 获取并清除待处理的按键事件
    // 返回值: 按键事件类型
    ButtonEvent getEvent();
    
    // ==================== 检查是否按下 ====================
    bool isPressed() const { return currentState == LOW; }  // 假设低电平有效
    
    // ==================== 初始化状态检查 ====================
    bool isReady() const { return isInitialized; }
    
    // ==================== 调试输出函数 ====================
    void printDebugInfo();
};

#endif // BUTTON_H
