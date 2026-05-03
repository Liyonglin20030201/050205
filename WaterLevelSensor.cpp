
#include "WaterLevelSensor.h"

// ==================== 构造函数 ====================
WaterLevelSensor::WaterLevelSensor() {
    lastRawValue = 0;
    filteredRawValue = 0;
    lastPercent = 0;
    isInitialized = false;
    lastReadTime = 0;
    filterIndex = 0;
    filterCount = 0;
    
    // 初始化滤波缓冲区
    for (int i = 0; i < FILTER_SAMPLES; i++) {
        filterBuffer[i] = 0;
    }
}

// ==================== 析构函数 ====================
WaterLevelSensor::~WaterLevelSensor() {
    // 不需要特别清理
}

// ==================== 初始化函数 ====================
bool WaterLevelSensor::begin() {
    DEBUG_PRINTLN("[水位传感器] 开始初始化...");
    
    // 设置模拟输入引脚
    pinMode(PIN_WATER_LEVEL_SENSOR, INPUT);
    
    isInitialized = true;
    
    DEBUG_PRINT("[水位传感器] 使用引脚: A");
    DEBUG_PRINTLN(PIN_WATER_LEVEL_SENSOR - A0);
    DEBUG_PRINT("[水位传感器] 低水位阈值: ");
    DEBUG_PRINT(WATER_LEVEL_LOW);
    DEBUG_PRINTLN(" (AD值)");
    DEBUG_PRINT("[水位传感器] 满水位值: ");
    DEBUG_PRINT(WATER_LEVEL_FULL);
    DEBUG_PRINTLN(" (AD值)");
    DEBUG_PRINTLN("[水位传感器] 初始化成功!");
    
    return true;
}

// ==================== 读取原始值函数 ====================
int WaterLevelSensor::readRawValue() {
    unsigned long currentTime = millis();
    
    // 检查读取间隔
    if (currentTime - lastReadTime < WATER_LEVEL_READ_INTERVAL) {
        return filteredRawValue;
    }
    
    lastReadTime = currentTime;
    
    if (!isInitialized) {
        DEBUG_PRINTLN("[水位传感器] 传感器未初始化!");
        return lastRawValue;
    }
    
    // 读取AD值
    int rawValue = analogRead(PIN_WATER_LEVEL_SENSOR);
    
    // 应用滤波
    filteredRawValue = applyFilter(rawValue);
    lastRawValue = filteredRawValue;
    
    DEBUG_PRINT("[水位传感器] 原始AD值: ");
    DEBUG_PRINT(rawValue);
    DEBUG_PRINT(", 滤波后: ");
    DEBUG_PRINTLN(filteredRawValue);
    
    return filteredRawValue;
}

// ==================== 读取水位百分比函数 ====================
int WaterLevelSensor::readWaterLevelPercent() {
    int rawValue = readRawValue();
    int percent = rawToPercent(rawValue);
    lastPercent = percent;
    
    DEBUG_PRINT("[水位传感器] 水位: ");
    DEBUG_PRINT(percent);
    DEBUG_PRINTLN("%");
    
    return percent;
}

// ==================== 滑动平均滤波函数 ====================
int WaterLevelSensor::applyFilter(int newValue) {
    // 将新值放入缓冲区
    filterBuffer[filterIndex] = newValue;
    filterIndex = (filterIndex + 1) % FILTER_SAMPLES;
    
    if (filterCount < FILTER_SAMPLES) {
        filterCount++;
    }
    
    // 计算平均值
    long sum = 0;
    for (int i = 0; i < filterCount; i++) {
        sum += filterBuffer[i];
    }
    
    return (int)(sum / filterCount);
}

// ==================== AD值转百分比函数 ====================
int WaterLevelSensor::rawToPercent(int rawValue) {
    // 限制范围
    if (rawValue <= WATER_LEVEL_EMPTY) {
        return 0;
    }
    
    if (rawValue >= WATER_LEVEL_FULL) {
        return 100;
    }
    
    // 线性映射
    // 公式: percent = (rawValue - min) / (max - min) * 100
    long numerator = (long)(rawValue - WATER_LEVEL_EMPTY) * 100;
    int denominator = WATER_LEVEL_FULL - WATER_LEVEL_EMPTY;
    
    if (denominator <= 0) {
        DEBUG_PRINTLN("[水位传感器] 警告: 水位阈值配置错误!");
        return 50;  // 返回默认值防止除零
    }
    
    int percent = (int)(numerator / denominator);
    
    // 再次限制范围
    percent = constrain(percent, 0, 100);
    
    return percent;
}

// ==================== 水位检查函数 ====================
SystemState WaterLevelSensor::checkWaterLevel(int percent) {
    // 将百分比转换回AD值进行比较，或者直接比较百分比
    // 这里使用百分比
    
    // 计算低水位对应的百分比
    int lowPercent = rawToPercent(WATER_LEVEL_LOW);
    
    if (percent < lowPercent) {
        DEBUG_PRINT("[水位传感器] 水位过低! 当前: ");
        DEBUG_PRINT(percent);
        DEBUG_PRINT("%, 阈值: ");
        DEBUG_PRINT(lowPercent);
        DEBUG_PRINTLN("%");
        return SystemState::WARNING_WATER_LOW;
    }
    
    return SystemState::NORMAL;
}

// ==================== 调试输出函数 ====================
void WaterLevelSensor::printDebugInfo() {
    DEBUG_PRINTLN("========== 水位传感器信息 ==========");
    DEBUG_PRINT("初始化状态: ");
    DEBUG_PRINTLN(isInitialized ? "已初始化" : "未初始化");
    DEBUG_PRINT("最近原始值: ");
    DEBUG_PRINTLN(lastRawValue);
    DEBUG_PRINT("最近百分比: ");
    DEBUG_PRINT(lastPercent);
    DEBUG_PRINTLN("%");
    DEBUG_PRINT("无水AD值: ");
    DEBUG_PRINTLN(WATER_LEVEL_EMPTY);
    DEBUG_PRINT("低水位AD值: ");
    DEBUG_PRINTLN(WATER_LEVEL_LOW);
    DEBUG_PRINT("满水位AD值: ");
    DEBUG_PRINTLN(WATER_LEVEL_FULL);
    DEBUG_PRINT("读取间隔: ");
    DEBUG_PRINT(WATER_LEVEL_READ_INTERVAL);
    DEBUG_PRINTLN(" ms");
    DEBUG_PRINTLN("====================================");
}
