
#ifndef WATER_LEVEL_SENSOR_H
#define WATER_LEVEL_SENSOR_H

#include <Arduino.h>
#include "config.h"

// ==================== 水位传感器类 ====================
// 功能说明:
// - 读取模拟水位传感器数据
// - 转换为水位百分比
// - 低水位检测
// - 滤波处理减少干扰
// =====================================================

class WaterLevelSensor {
private:
    int lastRawValue;         // 上次原始AD值
    int filteredRawValue;     // 滤波后的原始值
    int lastPercent;          // 上次水位百分比
    bool isInitialized;       // 初始化标志
    unsigned long lastReadTime; // 上次读取时间
    
    // 滑动平均滤波参数
    static const int FILTER_SAMPLES = 5;  // 滤波采样数
    int filterBuffer[FILTER_SAMPLES];      // 滤波缓冲区
    int filterIndex;                        // 滤波缓冲区索引
    int filterCount;                        // 已采样数量
    
public:
    // ==================== 构造函数 ====================
    WaterLevelSensor();
    
    // ==================== 析构函数 ====================
    ~WaterLevelSensor();
    
    // ==================== 初始化函数 ====================
    // 功能: 初始化水位传感器引脚
    // 返回值: true=初始化成功
    bool begin();
    
    // ==================== 读取原始值函数 ====================
    // 功能: 读取传感器原始AD值
    // 返回值: 原始AD值 (0-1023)
    int readRawValue();
    
    // ==================== 读取水位百分比函数 ====================
    // 功能: 读取并计算水位百分比
    // 返回值: 水位百分比 (0-100)
    int readWaterLevelPercent();
    
    // ==================== 滑动平均滤波函数 ====================
    // 功能: 对AD值进行滑动平均滤波
    // 参数: newValue - 新的采样值
    // 返回值: 滤波后的值
    int applyFilter(int newValue);
    
    // ==================== AD值转百分比函数 ====================
    // 功能: 将AD值转换为水位百分比
    // 参数: rawValue - 原始AD值
    // 返回值: 水位百分比 (0-100)
    int rawToPercent(int rawValue);
    
    // ==================== 水位检查函数 ====================
    // 功能: 检查水位是否正常
    // 参数: percent - 水位百分比
    // 返回值: 系统状态 (NORMAL, WARNING_WATER_LOW)
    SystemState checkWaterLevel(int percent);
    
    // ==================== 获取函数 ====================
    int getLastRawValue() const { return lastRawValue; }
    int getLastPercent() const { return lastPercent; }
    bool isReady() const { return isInitialized; }
    
    // ==================== 调试输出函数 ====================
    void printDebugInfo();
};

#endif // WATER_LEVEL_SENSOR_H
