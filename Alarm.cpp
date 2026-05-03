
#include "Alarm.h"

// ==================== 构造函数 ====================
Alarm::Alarm() {
    isInitialized = false;
    currentAlarm = AlarmType::NONE;
    currentMode = AlarmMode::BEEP_ONCE;
    isBeeping = false;
    lastBeepTime = 0;
    beepStartTime = 0;
}

// ==================== 析构函数 ====================
Alarm::~Alarm() {
    stopBeep();
}

// ==================== 初始化函数 ====================
bool Alarm::begin() {
    DEBUG_PRINTLN("[报警系统] 开始初始化...");
    
#if ENABLE_ALARM
    // 设置蜂鸣器引脚
    pinMode(PIN_ALARM_BUZZER, OUTPUT);
    
    // 初始化为低电平(不发声)
    digitalWrite(PIN_ALARM_BUZZER, LOW);
    
    isInitialized = true;
    
    DEBUG_PRINT("[报警系统] 使用引脚: ");
    DEBUG_PRINTLN(PIN_ALARM_BUZZER);
    DEBUG_PRINTLN("[报警系统] 初始化成功!");
    
    // 测试鸣叫一下
    beepOnce();
#else
    DEBUG_PRINTLN("[报警系统] 报警功能已禁用");
    isInitialized = true;
#endif
    
    return true;
}

// ==================== 触发报警函数 ====================
void Alarm::triggerAlarm(SystemState state) {
    if (!isInitialized) {
        return;
    }
    
    // 根据系统状态确定报警类型
    AlarmType alarmType = AlarmType::NONE;
    
    switch (state) {
        case SystemState::WARNING_TEMP_LOW:
            alarmType = AlarmType::TEMPERATURE_LOW;
            break;
        case SystemState::WARNING_TEMP_HIGH:
            alarmType = AlarmType::TEMPERATURE_HIGH;
            break;
        case SystemState::WARNING_WATER_LOW:
            alarmType = AlarmType::WATER_LEVEL_LOW;
            break;
        case SystemState::WARNING_FEED_BLOCKED:
            alarmType = AlarmType::FEED_BLOCKED;
            break;
        case SystemState::WARNING_NO_FOOD:
            alarmType = AlarmType::NO_FOOD;
            break;
        case SystemState::ERROR_RTC_FAILED:
            alarmType = AlarmType::RTC_ERROR;
            break;
        case SystemState::ERROR_SENSOR_FAILED:
            alarmType = AlarmType::SENSOR_ERROR;
            break;
        default:
            // NORMAL状态或其他状态，不报警
            if (currentAlarm != AlarmType::NONE) {
                stopAlarm();
            }
            return;
    }
    
    // 如果是新的报警类型
    if (alarmType != currentAlarm) {
        currentAlarm = alarmType;
        currentMode = getAlarmMode(alarmType);
        
        DEBUG_PRINT("[报警系统] 触发报警: ");
        switch (alarmType) {
            case AlarmType::TEMPERATURE_LOW:
                DEBUG_PRINTLN("温度过低");
                break;
            case AlarmType::TEMPERATURE_HIGH:
                DEBUG_PRINTLN("温度过高");
                break;
            case AlarmType::WATER_LEVEL_LOW:
                DEBUG_PRINTLN("水位过低");
                break;
            case AlarmType::FEED_BLOCKED:
                DEBUG_PRINTLN("投喂卡住");
                break;
            case AlarmType::NO_FOOD:
                DEBUG_PRINTLN("无鱼食");
                break;
            case AlarmType::RTC_ERROR:
                DEBUG_PRINTLN("RTC错误");
                break;
            case AlarmType::SENSOR_ERROR:
                DEBUG_PRINTLN("传感器错误");
                break;
            default:
                DEBUG_PRINTLN("未知");
                break;
        }
        
        // 根据模式开始报警
        switch (currentMode) {
            case AlarmMode::BEEP_ONCE:
                beepOnce();
                break;
            case AlarmMode::BEEP_INTERVAL:
                startIntervalBeep();
                break;
            case AlarmMode::CONTINUOUS:
                // 持续鸣叫在update中处理
                isBeeping = true;
                beepStartTime = millis();
                break;
        }
    }
}

// ==================== 停止报警函数 ====================
void Alarm::stopAlarm() {
    if (currentAlarm != AlarmType::NONE) {
        DEBUG_PRINTLN("[报警系统] 停止报警");
        currentAlarm = AlarmType::NONE;
        stopBeep();
    }
}

// ==================== 更新函数 ====================
void Alarm::update() {
    if (!isInitialized || currentAlarm == AlarmType::NONE) {
        return;
    }
    
    unsigned long currentTime = millis();
    
    switch (currentMode) {
        case AlarmMode::BEEP_ONCE:
            // 单次鸣叫，什么都不做
            break;
            
        case AlarmMode::BEEP_INTERVAL:
            // 间隔鸣叫
            if (currentTime - lastBeepTime >= ALARM_INTERVAL) {
                beepOnce();
                lastBeepTime = currentTime;
            }
            break;
            
        case AlarmMode::CONTINUOUS:
            // 持续鸣叫 - 实际是快速间隔
            if (currentTime - lastBeepTime >= 100) {
                if (isBeeping) {
                    // 使用tone的持续鸣叫
#if ENABLE_ALARM
                    tone(PIN_ALARM_BUZZER, BEEP_FREQUENCY, ALARM_DURATION);
#endif
                }
                lastBeepTime = currentTime;
            }
            break;
    }
}

// ==================== 单次鸣叫函数 ====================
void Alarm::beepOnce() {
#if ENABLE_ALARM
    if (!isInitialized) {
        return;
    }
    
    tone(PIN_ALARM_BUZZER, BEEP_FREQUENCY, ALARM_DURATION);
    lastBeepTime = millis();
    
    DEBUG_PRINTLN("[报警系统] 鸣叫一次");
#endif
}

// ==================== 开始间隔鸣叫 ====================
void Alarm::startIntervalBeep() {
    isBeeping = true;
    lastBeepTime = 0;  // 立即触发第一次
    beepStartTime = millis();
}

// ==================== 停止鸣叫 ====================
void Alarm::stopBeep() {
#if ENABLE_ALARM
    noTone(PIN_ALARM_BUZZER);
#endif
    isBeeping = false;
}

// ==================== 根据报警类型获取报警模式 ====================
AlarmMode Alarm::getAlarmMode(AlarmType type) {
    // 不同报警类型使用不同的报警模式
    switch (type) {
        case AlarmType::TEMPERATURE_LOW:
        case AlarmType::TEMPERATURE_HIGH:
            // 温度问题 - 间隔报警
            return AlarmMode::BEEP_INTERVAL;
            
        case AlarmType::WATER_LEVEL_LOW:
            // 水位低 - 持续报警(严重)
            return AlarmMode::CONTINUOUS;
            
        case AlarmType::FEED_BLOCKED:
        case AlarmType::NO_FOOD:
            // 投喂问题 - 间隔报警
            return AlarmMode::BEEP_INTERVAL;
            
        case AlarmType::RTC_ERROR:
        case AlarmType::SENSOR_ERROR:
            // 系统错误 - 持续报警
            return AlarmMode::CONTINUOUS;
            
        default:
            return AlarmMode::BEEP_ONCE;
    }
}

// ==================== 调试输出函数 ====================
void Alarm::printDebugInfo() {
    DEBUG_PRINTLN("========== 报警系统信息 ==========");
    DEBUG_PRINT("初始化状态: ");
    DEBUG_PRINTLN(isInitialized ? "已初始化" : "未初始化");
    DEBUG_PRINT("当前报警: ");
    switch (currentAlarm) {
        case AlarmType::NONE:
            DEBUG_PRINTLN("无");
            break;
        case AlarmType::TEMPERATURE_LOW:
            DEBUG_PRINTLN("温度过低");
            break;
        case AlarmType::TEMPERATURE_HIGH:
            DEBUG_PRINTLN("温度过高");
            break;
        case AlarmType::WATER_LEVEL_LOW:
            DEBUG_PRINTLN("水位过低");
            break;
        case AlarmType::FEED_BLOCKED:
            DEBUG_PRINTLN("投喂卡住");
            break;
        case AlarmType::NO_FOOD:
            DEBUG_PRINTLN("无鱼食");
            break;
        case AlarmType::RTC_ERROR:
            DEBUG_PRINTLN("RTC错误");
            break;
        case AlarmType::SENSOR_ERROR:
            DEBUG_PRINTLN("传感器错误");
            break;
    }
    DEBUG_PRINT("报警模式: ");
    switch (currentMode) {
        case AlarmMode::BEEP_ONCE:
            DEBUG_PRINTLN("单次鸣叫");
            break;
        case AlarmMode::BEEP_INTERVAL:
            DEBUG_PRINTLN("间隔鸣叫");
            break;
        case AlarmMode::CONTINUOUS:
            DEBUG_PRINTLN("持续鸣叫");
            break;
    }
    DEBUG_PRINT("鸣叫间隔: ");
    DEBUG_PRINT(ALARM_INTERVAL);
    DEBUG_PRINTLN(" ms");
    DEBUG_PRINT("鸣叫时长: ");
    DEBUG_PRINT(ALARM_DURATION);
    DEBUG_PRINTLN(" ms");
    DEBUG_PRINTLN("====================================");
}
