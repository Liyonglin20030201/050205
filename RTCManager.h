
#ifndef RTC_MANAGER_H
#define RTC_MANAGER_H

#include <Wire.h>
#include <RTClib.h>
#include <EEPROM.h>
#include "config.h"

// ==================== RTC时钟管理类 ====================
// 功能说明:
// - 初始化DS3231 RTC模块
// - 获取当前时间
// - 配置喂食时间
// - EEPROM保存喂食时间(掉电不丢失)
// - 检查是否到达喂食时间
// =====================================================

class RTCManager {
private:
    RTC_DS3231 rtc;            // DS3231 RTC对象
    bool isInitialized;        // 初始化标志
    
    // 喂食时间配置
    int feedHour1;
    int feedMinute1;
    int feedHour2;
    int feedMinute2;
    
    // 上次检查的时间(防止同一分钟内多次触发)
    int lastCheckedHour;
    int lastCheckedMinute;
    
public:
    // ==================== 构造函数 ====================
    RTCManager();
    
    // ==================== 析构函数 ====================
    ~RTCManager();
    
    // ==================== 初始化函数 ====================
    // 功能: 初始化RTC模块和EEPROM
    // 返回值: true=初始化成功, false=失败
    bool begin();
    
    // ==================== 检查EEPROM初始化状态 ====================
    // 功能: 检查EEPROM是否已经保存过配置
    // 返回值: true=已保存配置, false=首次使用
    bool isEEPROMConfigured();
    
    // ==================== 从EEPROM加载配置 ====================
    // 功能: 从EEPROM读取保存的喂食时间
    void loadFromEEPROM();
    
    // ==================== 保存配置到EEPROM ====================
    // 功能: 将当前喂食时间保存到EEPROM
    void saveToEEPROM();
    
    // ==================== 重置为默认配置 ====================
    // 功能: 恢复默认喂食时间
    void resetToDefaults();
    
    // ==================== 获取当前时间 ====================
    // 功能: 获取RTC的当前时间
    // 参数: hour, minute, second - 输出参数
    // 返回值: true=获取成功
    bool getCurrentTime(int& hour, int& minute, int& second);
    
    // ==================== 设置RTC时间 ====================
    // 功能: 设置RTC模块的时间
    // 参数: year, month, day, hour, minute, second
    // 返回值: true=设置成功
    bool setTime(int year, int month, int day, int hour, int minute, int second);
    
    // ==================== 设置喂食时间 ====================
    // 功能: 设置第一个喂食时间并保存到EEPROM
    void setFeedTime1(int hour, int minute);
    
    // ==================== 设置第二个喂食时间 ====================
    void setFeedTime2(int hour, int minute);
    
    // ==================== 获取喂食时间 ====================
    void getFeedTime1(int& hour, int& minute) const;
    void getFeedTime2(int& hour, int& minute) const;
    
    // ==================== 检查是否到达喂食时间 ====================
    // 功能: 检查当前时间是否与任一喂食时间匹配
    // 返回值: true=到达喂食时间
    bool isFeedTime();
    
    // ==================== 检查RTC是否正常运行 ====================
    bool isRunning();
    
    // ==================== 初始化状态检查 ====================
    bool isReady() const { return isInitialized; }
    
    // ==================== 调试输出函数 ====================
    void printDebugInfo();
};

#endif // RTC_MANAGER_H
