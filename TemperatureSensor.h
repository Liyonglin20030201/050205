
#ifndef TEMPERATURE_SENSOR_H
#define TEMPERATURE_SENSOR_H

#include <OneWire.h>
#include <DallasTemperature.h>
#include "config.h"

// ==================== 温度传感器类 ====================
// 功能说明:
// - 初始化DS18B20温度传感器
// - 读取当前水温
// - 温度滤波处理
// - 温度超限检测
// =====================================================

class TemperatureSensor {
private:
    OneWire* oneWire;              // OneWire通信对象
    DallasTemperature* sensors;    // DallasTemperature库对象
    DeviceAddress sensorAddress;   // 传感器地址
    
    float lastTemperature;         // 上次读取的温度值
    bool isInitialized;            // 初始化标志
    unsigned long lastReadTime;    // 上次读取时间
    
    const float TEMPERATURE_INVALID = -127.0;  // 无效温度值
    
public:
    // ==================== 构造函数 ====================
    TemperatureSensor();
    
    // ==================== 析构函数 ====================
    ~TemperatureSensor();
    
    // ==================== 初始化函数 ====================
    // 功能: 初始化OneWire和温度传感器
    // 返回值: true=初始化成功, false=失败
    bool begin();
    
    // ==================== 读取温度函数 ====================
    // 功能: 读取当前水温
    // 返回值: 当前温度值(摄氏度), 读取失败返回TEMPERATURE_INVALID
    float readTemperature();
    
    // ==================== 获取温度函数 ====================
    // 功能: 获取最近一次有效的温度值
    // 返回值: 最近的有效温度值
    float getLastTemperature() const;
    
    // ==================== 温度检查函数 ====================
    // 功能: 检查温度是否在正常范围内
    // 参数: temp - 要检查的温度值
    // 返回值: 系统状态 (NORMAL, WARNING_TEMP_LOW, WARNING_TEMP_HIGH)
    SystemState checkTemperature(float temp);
    
    // ==================== 初始化状态检查 ====================
    bool isReady() const { return isInitialized; }
    
    // ==================== 调试输出函数 ====================
    void printDebugInfo();
};

#endif // TEMPERATURE_SENSOR_H
