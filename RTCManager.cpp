
#include "RTCManager.h"

// ==================== 构造函数 ====================
RTCManager::RTCManager() {
    isInitialized = false;
    feedHour1 = DEFAULT_FEED_HOUR1;
    feedMinute1 = DEFAULT_FEED_MINUTE1;
    feedHour2 = DEFAULT_FEED_HOUR2;
    feedMinute2 = DEFAULT_FEED_MINUTE2;
    lastCheckedHour = -1;
    lastCheckedMinute = -1;
}

// ==================== 析构函数 ====================
RTCManager::~RTCManager() {
    // 不需要特别清理
}

// ==================== 初始化函数 ====================
bool RTCManager::begin() {
    DEBUG_PRINTLN("[RTC管理] 开始初始化...");
    
    // 初始化I2C
    Wire.begin();
    
    // 初始化RTC
    if (!rtc.begin()) {
        DEBUG_PRINTLN("[RTC管理] 无法找到RTC模块! 请检查接线。");
        isInitialized = false;
        return false;
    }
    
    // 检查RTC是否正在运行
    if (rtc.lostPower()) {
        DEBUG_PRINTLN("[RTC管理] RTC电源丢失! 需要设置时间。");
        // 设置一个默认时间 (2024年1月1日 00:00:00)
        rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
        DEBUG_PRINTLN("[RTC管理] 已使用编译时间设置RTC。");
    }
    
    isInitialized = true;
    
    // 初始化EEPROM
#if ENABLE_EEPROM_SAVE
    EEPROM.begin(64);  // 初始化64字节EEPROM
    DEBUG_PRINTLN("[RTC管理] EEPROM初始化完成。");
    
    // 检查是否需要加载配置
    if (isEEPROMConfigured()) {
        DEBUG_PRINTLN("[RTC管理] 检测到已保存的配置，从EEPROM加载...");
        loadFromEEPROM();
    } else {
        DEBUG_PRINTLN("[RTC管理] 首次使用，使用默认配置并保存到EEPROM...");
        resetToDefaults();
        saveToEEPROM();
    }
#else
    resetToDefaults();
#endif
    
    DEBUG_PRINTLN("[RTC管理] 初始化成功!");
    
    return true;
}

// ==================== 检查EEPROM初始化状态 ====================
bool RTCManager::isEEPROMConfigured() {
#if ENABLE_EEPROM_SAVE
    byte magic = EEPROM.read(EEPROM_ADDR_MAGIC);
    return (magic == EEPROM_MAGIC_NUMBER);
#else
    return false;
#endif
}

// ==================== 从EEPROM加载配置 ====================
void RTCManager::loadFromEEPROM() {
#if ENABLE_EEPROM_SAVE
    feedHour1 = EEPROM.read(EEPROM_ADDR_FEED_HOUR1);
    feedMinute1 = EEPROM.read(EEPROM_ADDR_FEED_MIN1);
    feedHour2 = EEPROM.read(EEPROM_ADDR_FEED_HOUR2);
    feedMinute2 = EEPROM.read(EEPROM_ADDR_FEED_MIN2);
    
    // 验证数据有效性
    feedHour1 = constrain(feedHour1, 0, 23);
    feedMinute1 = constrain(feedMinute1, 0, 59);
    feedHour2 = constrain(feedHour2, 0, 23);
    feedMinute2 = constrain(feedMinute2, 0, 59);
    
    DEBUG_PRINT("[RTC管理] 从EEPROM加载喂食时间1: ");
    DEBUG_PRINT(feedHour1);
    DEBUG_PRINT(":");
    DEBUG_PRINTLN(feedMinute1);
    DEBUG_PRINT("[RTC管理] 从EEPROM加载喂食时间2: ");
    DEBUG_PRINT(feedHour2);
    DEBUG_PRINT(":");
    DEBUG_PRINTLN(feedMinute2);
#endif
}

// ==================== 保存配置到EEPROM ====================
void RTCManager::saveToEEPROM() {
#if ENABLE_EEPROM_SAVE
    EEPROM.write(EEPROM_ADDR_MAGIC, EEPROM_MAGIC_NUMBER);
    EEPROM.write(EEPROM_ADDR_FEED_HOUR1, feedHour1);
    EEPROM.write(EEPROM_ADDR_FEED_MIN1, feedMinute1);
    EEPROM.write(EEPROM_ADDR_FEED_HOUR2, feedHour2);
    EEPROM.write(EEPROM_ADDR_FEED_MIN2, feedMinute2);
    
    // 提交更改
    EEPROM.commit();
    
    DEBUG_PRINTLN("[RTC管理] 配置已保存到EEPROM");
#endif
}

// ==================== 重置为默认配置 ====================
void RTCManager::resetToDefaults() {
    feedHour1 = DEFAULT_FEED_HOUR1;
    feedMinute1 = DEFAULT_FEED_MINUTE1;
    feedHour2 = DEFAULT_FEED_HOUR2;
    feedMinute2 = DEFAULT_FEED_MINUTE2;
    
    DEBUG_PRINTLN("[RTC管理] 已重置为默认配置");
}

// ==================== 获取当前时间 ====================
bool RTCManager::getCurrentTime(int& hour, int& minute, int& second) {
    if (!isInitialized) {
        DEBUG_PRINTLN("[RTC管理] RTC未初始化!");
        hour = 0;
        minute = 0;
        second = 0;
        return false;
    }
    
    DateTime now = rtc.now();
    hour = now.hour();
    minute = now.minute();
    second = now.second();
    
    return true;
}

// ==================== 设置RTC时间 ====================
bool RTCManager::setTime(int year, int month, int day, int hour, int minute, int second) {
    if (!isInitialized) {
        DEBUG_PRINTLN("[RTC管理] RTC未初始化!");
        return false;
    }
    
    rtc.adjust(DateTime(year, month, day, hour, minute, second));
    
    DEBUG_PRINT("[RTC管理] 时间已设置为: ");
    DEBUG_PRINT(year);
    DEBUG_PRINT("-");
    DEBUG_PRINT(month);
    DEBUG_PRINT("-");
    DEBUG_PRINT(day);
    DEBUG_PRINT(" ");
    DEBUG_PRINT(hour);
    DEBUG_PRINT(":");
    DEBUG_PRINT(minute);
    DEBUG_PRINT(":");
    DEBUG_PRINTLN(second);
    
    return true;
}

// ==================== 设置喂食时间 ====================
void RTCManager::setFeedTime1(int hour, int minute) {
    // 限制有效范围
    feedHour1 = constrain(hour, 0, 23);
    feedMinute1 = constrain(minute, 0, 59);
    
    DEBUG_PRINT("[RTC管理] 喂食时间1已设置为: ");
    DEBUG_PRINT(feedHour1);
    DEBUG_PRINT(":");
    DEBUG_PRINTLN(feedMinute1);
    
#if ENABLE_EEPROM_SAVE
    saveToEEPROM();
#endif
}

void RTCManager::setFeedTime2(int hour, int minute) {
    feedHour2 = constrain(hour, 0, 23);
    feedMinute2 = constrain(minute, 0, 59);
    
    DEBUG_PRINT("[RTC管理] 喂食时间2已设置为: ");
    DEBUG_PRINT(feedHour2);
    DEBUG_PRINT(":");
    DEBUG_PRINTLN(feedMinute2);
    
#if ENABLE_EEPROM_SAVE
    saveToEEPROM();
#endif
}

// ==================== 获取喂食时间 ====================
void RTCManager::getFeedTime1(int& hour, int& minute) const {
    hour = feedHour1;
    minute = feedMinute1;
}

void RTCManager::getFeedTime2(int& hour, int& minute) const {
    hour = feedHour2;
    minute = feedMinute2;
}

// ==================== 检查是否到达喂食时间 ====================
bool RTCManager::isFeedTime() {
    int currentHour, currentMinute, currentSecond;
    
    if (!getCurrentTime(currentHour, currentMinute, currentSecond)) {
        return false;
    }
    
    // 检查是否是同一分钟(防止同一分钟内多次触发)
    if (currentHour == lastCheckedHour && currentMinute == lastCheckedMinute) {
        return false;
    }
    
    // 检查是否到达第一个喂食时间
    if (currentHour == feedHour1 && currentMinute == feedMinute1) {
        lastCheckedHour = currentHour;
        lastCheckedMinute = currentMinute;
        DEBUG_PRINTLN("[RTC管理] 到达喂食时间1!");
        return true;
    }
    
    // 检查是否到达第二个喂食时间
    if (currentHour == feedHour2 && currentMinute == feedMinute2) {
        lastCheckedHour = currentHour;
        lastCheckedMinute = currentMinute;
        DEBUG_PRINTLN("[RTC管理] 到达喂食时间2!");
        return true;
    }
    
    return false;
}

// ==================== 检查RTC是否正常运行 ====================
bool RTCManager::isRunning() {
    return isInitialized && !rtc.lostPower();
}

// ==================== 调试输出函数 ====================
void RTCManager::printDebugInfo() {
    int hour, minute, second;
    getCurrentTime(hour, minute, second);
    
    DEBUG_PRINTLN("========== RTC管理信息 ==========");
    DEBUG_PRINT("初始化状态: ");
    DEBUG_PRINTLN(isInitialized ? "已初始化" : "未初始化");
    DEBUG_PRINT("当前时间: ");
    DEBUG_PRINT(hour);
    DEBUG_PRINT(":");
    DEBUG_PRINT(minute);
    DEBUG_PRINT(":");
    DEBUG_PRINTLN(second);
    DEBUG_PRINT("喂食时间1: ");
    DEBUG_PRINT(feedHour1);
    DEBUG_PRINT(":");
    DEBUG_PRINTLN(feedMinute1);
    DEBUG_PRINT("喂食时间2: ");
    DEBUG_PRINT(feedHour2);
    DEBUG_PRINT(":");
    DEBUG_PRINTLN(feedMinute2);
#if ENABLE_EEPROM_SAVE
    DEBUG_PRINT("EEPROM状态: ");
    DEBUG_PRINTLN(isEEPROMConfigured() ? "已配置" : "未配置");
#endif
    DEBUG_PRINTLN("====================================");
}
