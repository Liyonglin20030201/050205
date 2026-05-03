
#include "TemperatureSensor.h"

// ==================== 构造函数 ====================
TemperatureSensor::TemperatureSensor() {
    oneWire = nullptr;
    sensors = nullptr;
    lastTemperature = TEMPERATURE_INVALID;
    isInitialized = false;
    lastReadTime = 0;
}

// ==================== 析构函数 ====================
TemperatureSensor::~TemperatureSensor() {
    if (sensors != nullptr) {
        delete sensors;
        sensors = nullptr;
    }
    if (oneWire != nullptr) {
        delete oneWire;
        oneWire = nullptr;
    }
}

// ==================== 初始化函数 ====================
bool TemperatureSensor::begin() {
    DEBUG_PRINTLN("[温度传感器] 开始初始化...");
    
    // 创建OneWire对象
    oneWire = new OneWire(PIN_TEMPERATURE_SENSOR);
    if (oneWire == nullptr) {
        DEBUG_PRINTLN("[温度传感器] OneWire对象创建失败!");
        return false;
    }
    
    // 创建DallasTemperature对象
    sensors = new DallasTemperature(oneWire);
    if (sensors == nullptr) {
        DEBUG_PRINTLN("[温度传感器] DallasTemperature对象创建失败!");
        delete oneWire;
        oneWire = nullptr;
        return false;
    }
    
    // 初始化传感器库
    sensors->begin();
    
    // 查找总线上的传感器数量
    int deviceCount = sensors->getDeviceCount();
    DEBUG_PRINT("[温度传感器] 找到 ");
    DEBUG_PRINT(deviceCount);
    DEBUG_PRINTLN(" 个温度传感器");
    
    if (deviceCount == 0) {
        DEBUG_PRINTLN("[温度传感器] 警告: 未找到任何温度传感器!");
        isInitialized = false;
        return false;
    }
    
    // 获取第一个传感器的地址
    if (sensors->getAddress(sensorAddress, 0)) {
        DEBUG_PRINTLN("[温度传感器] 传感器地址获取成功");
        
        // 设置传感器分辨率 (9-12位, 12位精度最高)
        sensors->setResolution(sensorAddress, 12);
        
        // 开启温度转换
        sensors->requestTemperatures();
        
        isInitialized = true;
        DEBUG_PRINTLN("[温度传感器] 初始化成功!");
        return true;
    } else {
        DEBUG_PRINTLN("[温度传感器] 获取传感器地址失败!");
        isInitialized = false;
        return false;
    }
}

// ==================== 读取温度函数 ====================
float TemperatureSensor::readTemperature() {
    unsigned long currentTime = millis();
    
    // 检查读取间隔
    if (currentTime - lastReadTime < TEMP_READ_INTERVAL) {
        return lastTemperature;
    }
    
    lastReadTime = currentTime;
    
    // 检查是否初始化
    if (!isInitialized || sensors == nullptr) {
        DEBUG_PRINTLN("[温度传感器] 传感器未初始化，无法读取!");
        return TEMPERATURE_INVALID;
    }
    
    // 请求温度转换
    sensors->requestTemperatures();
    
    // 等待转换完成 (对于12位分辨率，最多750ms)
    // 这里使用非阻塞方式，实际项目中可以根据需要调整
    
    // 读取温度
    float tempC = sensors->getTempC(sensorAddress);
    
    // 检查读取是否成功
    if (tempC == TEMPERATURE_INVALID) {
        DEBUG_PRINTLN("[温度传感器] 温度读取失败!");
        // 返回上次有效温度（如果有）
        return (lastTemperature != TEMPERATURE_INVALID) ? lastTemperature : TEMPERATURE_INVALID;
    }
    
    // 简单的滤波处理 - 温度变化不会太剧烈
    if (lastTemperature != TEMPERATURE_INVALID) {
        // 如果温度变化超过5度，可能是读数错误
        if (abs(tempC - lastTemperature) > 5.0) {
            DEBUG_PRINT("[温度传感器] 温度突变检测，使用上次值: ");
            DEBUG_PRINTLN(lastTemperature);
            return lastTemperature;
        }
    }
    
    lastTemperature = tempC;
    
    DEBUG_PRINT("[温度传感器] 当前温度: ");
    DEBUG_PRINT(tempC);
    DEBUG_PRINTLN(" °C");
    
    return tempC;
}

// ==================== 获取温度函数 ====================
float TemperatureSensor::getLastTemperature() const {
    return lastTemperature;
}

// ==================== 温度检查函数 ====================
SystemState TemperatureSensor::checkTemperature(float temp) {
    // 检查温度是否有效
    if (temp == TEMPERATURE_INVALID) {
        DEBUG_PRINTLN("[温度传感器] 温度值无效!");
        return SystemState::ERROR_SENSOR_FAILED;
    }
    
    // 检查温度范围
    if (temp < TEMP_MIN_THRESHOLD) {
        DEBUG_PRINT("[温度传感器] 温度过低! 当前: ");
        DEBUG_PRINT(temp);
        DEBUG_PRINT(" °C, 阈值: ");
        DEBUG_PRINT(TEMP_MIN_THRESHOLD);
        DEBUG_PRINTLN(" °C");
        return SystemState::WARNING_TEMP_LOW;
    }
    
    if (temp > TEMP_MAX_THRESHOLD) {
        DEBUG_PRINT("[温度传感器] 温度过高! 当前: ");
        DEBUG_PRINT(temp);
        DEBUG_PRINT(" °C, 阈值: ");
        DEBUG_PRINT(TEMP_MAX_THRESHOLD);
        DEBUG_PRINTLN(" °C");
        return SystemState::WARNING_TEMP_HIGH;
    }
    
    // 温度正常
    return SystemState::NORMAL;
}

// ==================== 调试输出函数 ====================
void TemperatureSensor::printDebugInfo() {
    DEBUG_PRINTLN("========== 温度传感器信息 ==========");
    DEBUG_PRINT("初始化状态: ");
    DEBUG_PRINTLN(isInitialized ? "已初始化" : "未初始化");
    DEBUG_PRINT("最近温度: ");
    if (lastTemperature != TEMPERATURE_INVALID) {
        DEBUG_PRINT(lastTemperature);
        DEBUG_PRINTLN(" °C");
    } else {
        DEBUG_PRINTLN("无效");
    }
    DEBUG_PRINT("读取间隔: ");
    DEBUG_PRINT(TEMP_READ_INTERVAL);
    DEBUG_PRINTLN(" ms");
    DEBUG_PRINT("温度阈值: ");
    DEBUG_PRINT(TEMP_MIN_THRESHOLD);
    DEBUG_PRINT(" - ");
    DEBUG_PRINT(TEMP_MAX_THRESHOLD);
    DEBUG_PRINTLN(" °C");
    DEBUG_PRINTLN("====================================");
}
