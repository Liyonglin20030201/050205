
#ifndef ALARM_H
#define ALARM_H

#include <Arduino.h>
#include "config.h"

// ==================== 报警类型枚举 ====================
enum class AlarmType {
    NONE,               // 无报警
    TEMPERATURE_LOW,    // 温度过低
    TEMPERATURE_HIGH,   // 温度过高
    WATER_LEVEL_LOW,    // 水位过低
    FEED_BLOCKED,       // 投喂卡住
    NO_FOOD,            // 无鱼食
    RTC_ERROR,          // RTC错误
    SENSOR_ERROR        // 传感器错误
};

// ==================== 报警模式 ====================
enum class AlarmMode {
    BEEP_ONCE,      // 单次鸣叫
    BEEP_INTERVAL,  // 间隔鸣叫
    CONTINUOUS      // 持续鸣叫
};

// ==================== 报警管理类 ====================
// 功能说明:
// - 管理蜂鸣器报警
// - 不同报警类型不同的报警模式
// - 报警状态追踪
// =====================================================

class Alarm {
private:
    bool isInitialized;       // 初始化标志
    AlarmType currentAlarm;   // 当前报警类型
    AlarmMode currentMode;    // 当前报警模式
    
    bool isBeeping;           // 是否正在鸣叫
    unsigned long lastBeepTime;  // 上次鸣叫时间
    unsigned long beepStartTime; // 鸣叫开始时间
    
    // 报警配置
    static const int BEEP_FREQUENCY = 2000;  // 蜂鸣器频率
    
public:
    // ==================== 构造函数 ====================
    Alarm();
    
    // ==================== 析构函数 ====================
    ~Alarm();
    
    // ==================== 初始化函数 ====================
    // 功能: 初始化蜂鸣器引脚
    // 返回值: true=初始化成功
    bool begin();
    
    // ==================== 触发报警函数 ====================
    // 功能: 根据系统状态触发相应的报警
    // 参数: state - 系统状态
    void triggerAlarm(SystemState state);
    
    // ==================== 停止报警函数 ====================
    void stopAlarm();
    
    // ==================== 更新函数 ====================
    // 功能: 在loop中调用，处理间隔鸣叫等
    void update();
    
    // ==================== 单次鸣叫函数 ====================
    void beepOnce();
    
    // ==================== 开始间隔鸣叫 ====================
    void startIntervalBeep();
    
    // ==================== 停止鸣叫 ====================
    void stopBeep();
    
    // ==================== 根据报警类型获取报警模式 ====================
    AlarmMode getAlarmMode(AlarmType type);
    
    // ==================== 获取当前报警类型 ====================
    AlarmType getCurrentAlarm() const { return currentAlarm; }
    bool hasAlarm() const { return currentAlarm != AlarmType::NONE; }
    bool isReady() const { return isInitialized; }
    
    // ==================== 调试输出函数 ====================
    void printDebugInfo();
};

#endif // ALARM_H
