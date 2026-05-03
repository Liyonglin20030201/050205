
/*
 * ============================================
 * 智能鱼缸控制系统 - Smart Aquarium System
 * ============================================
 * 
 * 功能列表:
 * --------
 * 1. 水温检测 (DS18B20温度传感器)
 *    - 实时读取水温
 *    - 温度超限报警 (过高/过低)
 *    - 软件滤波处理
 * 
 * 2. 水位检测 (模拟水位传感器)
 *    - 实时读取水位
 *    - 转换为百分比显示
 *    - 低水位报警
 *    - 滑动平均滤波
 * 
 * 3. 自动投喂系统 (舵机)
 *    - RTC定时投喂 (每天2次)
 *    - EEPROM保存喂食时间(掉电不丢失)
 *    - 手动投喂(按键触发)
 *    - 防重复投喂机制
 *    - 卡住检测和重试机制
 *    - 防止空投
 * 
 * 4. OLED显示系统
 *    - 多页面显示 (主页面/喂食时间/状态/报警)
 *    - 实时显示水温、水位、时间
 *    - 系统状态显示
 *    - 报警信息显示
 * 
 * 5. 串口调试输出
 *    - 实时调试信息输出
 *    - 系统状态监控
 * 
 * 6. 报警系统
 *    - 蜂鸣器报警
 *    - 不同报警类型不同模式
 *    - 温度异常: 间隔报警
 *    - 水位过低/系统错误: 持续报警
 * 
 * 7. 按键控制系统
 *    - 短按: 手动投喂
 *    - 长按: 切换显示页面
 *    - 软件消抖
 *    - 长按/短按/双击检测
 * 
 * 硬件连接 (Arduino Uno):
 * ------------------------
 * DS18B20温度传感器 -> 数字引脚 2
 * 水位传感器 -> 模拟引脚 A0
 * 舵机 -> 数字引脚 9 (PWM)
 * OLED (I2C) -> SDA/A4, SCL/A5
 * 蜂鸣器 -> 数字引脚 8
 * 按键 -> 数字引脚 3 (内部上拉)
 * DS3231 RTC (I2C) -> SDA/A4, SCL/A5
 * 
 * 依赖库 (需要通过库管理器安装):
 * ------------------------------
 * - OneWire (温度传感器通信)
 * - DallasTemperature (DS18B20驱动)
 * - RTClib (DS3231 RTC驱动)
 * - Adafruit GFX Library (OLED图形库)
 * - Adafruit SSD1306 (OLED驱动)
 * - EEPROM (Arduino内置)
 * - Servo (Arduino内置)
 * - Wire (Arduino内置)
 * 
 * ============================================
 */

// ==================== 包含头文件 ====================
#include "config.h"
#include "TemperatureSensor.h"
#include "WaterLevelSensor.h"
#include "RTCManager.h"
#include "Feeder.h"
#include "Alarm.h"
#include "Display.h"
#include "Button.h"

// ==================== 全局对象声明 ====================
TemperatureSensor tempSensor;    // 温度传感器对象
WaterLevelSensor waterSensor;    // 水位传感器对象
RTCManager rtcManager;            // RTC时钟管理对象
Feeder feeder;                      // 投喂器对象
Alarm alarmSystem;                 // 报警系统对象
Display displaySystem;             // 显示系统对象
Button feedButton;                  // 按键对象

// ==================== 全局数据结构 ====================
SystemData systemData;             // 系统数据

// ==================== 函数声明 ====================
void setup();                       // 初始化函数
void loop();                        // 主循环函数
void initializeModules();          // 初始化所有模块
void readSensors();                // 读取所有传感器
void checkFeedTime();              // 检查喂食时间
void checkSystemStatus();          // 检查系统状态
void handleButtonEvents();         // 处理按键事件
void updateAllModules();           // 更新所有模块

// ==================== setup() 初始化函数 ====================
// 功能: Arduino上电或复位时执行一次
// ============================================
void setup() {
    // 初始化串口调试
#if ENABLE_SERIAL_DEBUG
    Serial.begin(115200);
    while (!Serial) {
        ;  // 等待串口连接 (对于USB串口)
    }
    
    // 输出启动信息
    DEBUG_PRINTLN("");
    DEBUG_PRINTLN("============================================");
    DEBUG_PRINTLN("    智能鱼缸控制系统 v1.0");
    DEBUG_PRINTLN("    Smart Aquarium System");
    DEBUG_PRINTLN("============================================");
    DEBUG_PRINTLN("");
    DEBUG_PRINTLN("[系统] 正在初始化所有模块...");
    DEBUG_PRINTLN("");
#endif
    
    // 初始化系统数据结构
    memset(&systemData, 0, sizeof(systemData));
    systemData.temperature = -127.0;  // 初始化为无效值
    systemData.systemState = SystemState::NORMAL;
    systemData.isFeeding = false;
    systemData.lastFeedTime = 0;
    systemData.feedAttempts = 0;
    
    // 初始化所有模块
    initializeModules();
    
    DEBUG_PRINTLN("");
    DEBUG_PRINTLN("============================================");
    DEBUG_PRINTLN("    系统初始化完成!");
    DEBUG_PRINTLN("============================================");
    DEBUG_PRINTLN("");
    DEBUG_PRINTLN("[系统] 开始运行...");
    DEBUG_PRINTLN("");
}

// ==================== loop() 主循环函数 ====================
// 功能: Arduino主循环，不断重复执行
// ============================================
void loop() {
    // 1. 读取所有传感器数据
    readSensors();
    
    // 2. 检查是否到达喂食时间
    checkFeedTime();
    
    // 3. 检查系统状态
    checkSystemStatus();
    
    // 4. 处理按键事件
    handleButtonEvents();
    
    // 5. 更新所有模块状态
    updateAllModules();
    
    // 6. 更新显示
    displaySystem.update(systemData);
    
    // 简短延时，让系统更稳定
    delay(10);
}

// ==================== initializeModules() 初始化模块 ====================
// 功能: 初始化所有硬件模块
// ============================================
void initializeModules() {
    bool allOk = true;
    
    // 1. 初始化温度传感器
    DEBUG_PRINTLN("[1/7] 初始化温度传感器...");
    if (tempSensor.begin()) {
        DEBUG_PRINTLN("[1/7] 温度传感器初始化成功!");
    } else {
        DEBUG_PRINTLN("[1/7] 警告: 温度传感器初始化失败!");
        allOk = false;
    }
    DEBUG_PRINTLN("");
    
    // 2. 初始化水位传感器
    DEBUG_PRINTLN("[2/7] 初始化水位传感器...");
    if (waterSensor.begin()) {
        DEBUG_PRINTLN("[2/7] 水位传感器初始化成功!");
    } else {
        DEBUG_PRINTLN("[2/7] 警告: 水位传感器初始化失败!");
        allOk = false;
    }
    DEBUG_PRINTLN("");
    
    // 3. 初始化RTC时钟
    DEBUG_PRINTLN("[3/7] 初始化RTC时钟模块...");
    if (rtcManager.begin()) {
        DEBUG_PRINTLN("[3/7] RTC时钟初始化成功!");
        
        // 读取默认喂食时间
        rtcManager.getFeedTime1(systemData.feedHour1, systemData.feedMinute1);
        rtcManager.getFeedTime2(systemData.feedHour2, systemData.feedMinute2);
    } else {
        DEBUG_PRINTLN("[3/7] 警告: RTC初始化失败，将无法定时投喂!");
        systemData.systemState = SystemState::ERROR_RTC_FAILED;
        allOk = false;
    }
    DEBUG_PRINTLN("");
    
    // 4. 初始化投喂器
    DEBUG_PRINTLN("[4/7] 初始化投喂器...");
    if (feeder.begin()) {
        DEBUG_PRINTLN("[4/7] 投喂器初始化成功!");
    } else {
        DEBUG_PRINTLN("[4/7] 警告: 投喂器初始化失败!");
        allOk = false;
    }
    DEBUG_PRINTLN("");
    
    // 5. 初始化报警系统
    DEBUG_PRINTLN("[5/7] 初始化报警系统...");
    if (alarmSystem.begin()) {
        DEBUG_PRINTLN("[5/7] 报警系统初始化成功!");
    } else {
        DEBUG_PRINTLN("[5/7] 警告: 报警系统初始化失败!");
        allOk = false;
    }
    DEBUG_PRINTLN("");
    
    // 6. 初始化显示系统
    DEBUG_PRINTLN("[6/7] 初始化显示系统...");
    if (displaySystem.begin()) {
        DEBUG_PRINTLN("[6/7] 显示系统初始化成功!");
    } else {
        DEBUG_PRINTLN("[6/7] 警告: 显示系统初始化失败!");
        allOk = false;
    }
    DEBUG_PRINTLN("");
    
    // 7. 初始化按键
    DEBUG_PRINTLN("[7/7] 初始化按键系统...");
    if (feedButton.begin()) {
        DEBUG_PRINTLN("[7/7] 按键系统初始化成功!");
    } else {
        DEBUG_PRINTLN("[7/7] 警告: 按键系统初始化失败!");
        allOk = false;
    }
    DEBUG_PRINTLN("");
    
    // 输出初始化总结
    if (allOk) {
        DEBUG_PRINTLN("[系统] 所有模块初始化成功!");
    } else {
        DEBUG_PRINTLN("[系统] 部分模块初始化失败，系统将尝试继续运行...");
    }
}

// ==================== readSensors() 读取传感器 ====================
// 功能: 读取所有传感器数据并更新系统数据
// ============================================
void readSensors() {
    // 1. 读取温度传感器
    if (tempSensor.isReady()) {
        float temp = tempSensor.readTemperature();
        if (temp != -127.0) {  // 如果读取成功
            systemData.temperature = temp;
        }
    }
    
    // 2. 读取水位传感器
    if (waterSensor.isReady()) {
        systemData.waterLevel = waterSensor.readRawValue();
        systemData.waterLevelPercent = waterSensor.readWaterLevelPercent();
    }
    
    // 3. 读取RTC时间
    if (rtcManager.isReady()) {
        rtcManager.getCurrentTime(
            systemData.currentHour,
            systemData.currentMinute,
            systemData.currentSecond
        );
    }
    
    // 4. 更新投喂状态
    systemData.isFeeding = feeder.isFeeding();
    systemData.feedAttempts = feeder.getFeedAttempts();
}

// ==================== checkFeedTime() 检查喂食时间 ====================
// 功能: 检查是否到达喂食时间，触发自动投喂
// ============================================
void checkFeedTime() {
    // 只有RTC正常时才检查定时投喂
    if (!rtcManager.isReady()) {
        return;
    }
    
    // 检查是否到达喂食时间
    if (rtcManager.isFeedTime()) {
        DEBUG_PRINTLN("[系统] 到达喂食时间，执行自动投喂...");
        
        // 开始投喂
        if (feeder.startFeeding()) {
            DEBUG_PRINTLN("[系统] 自动投喂已开始");
        } else {
            DEBUG_PRINTLN("[系统] 自动投喂启动失败(可能正在投喂中)");
        }
    }
}

// ==================== checkSystemStatus() 检查系统状态 ====================
// 功能: 检查所有系统状态，触发报警
// ============================================
void checkSystemStatus() {
    SystemState newState = SystemState::NORMAL;
    SystemState tempState = SystemState::NORMAL;
    SystemState waterState = SystemState::NORMAL;
    
    // 1. 检查温度
    if (tempSensor.isReady()) {
        tempState = tempSensor.checkTemperature(systemData.temperature);
    }
    
    // 2. 检查水位
    if (waterSensor.isReady()) {
        waterState = waterSensor.checkWaterLevel(systemData.waterLevelPercent);
    }
    
    // 3. 检查投喂器状态
    if (feeder.isBlocked()) {
        newState = SystemState::WARNING_FEED_BLOCKED;
    }
    
    // 4. 优先级处理 (高优先级覆盖低优先级)
    // 优先级: 系统错误 > 水位异常 > 温度异常
    if (newState == SystemState::NORMAL) {
        if (waterState != SystemState::NORMAL) {
            newState = waterState;
        } else if (tempState != SystemState::NORMAL) {
            newState = tempState;
        }
    }
    
    // 5. 检查RTC状态
    if (!rtcManager.isReady()) {
        newState = SystemState::ERROR_RTC_FAILED;
    }
    
    // 6. 更新系统状态
    if (newState != systemData.systemState) {
        systemData.systemState = newState;
        
        // 触发报警
        if (newState != SystemState::NORMAL) {
            alarmSystem.triggerAlarm(newState);
            // 切换到报警页面
            displaySystem.setPage(DisplayPage::ALARM);
        } else {
            alarmSystem.stopAlarm();
            // 返回主页面
            displaySystem.setPage(DisplayPage::MAIN);
        }
    }
}

// ==================== handleButtonEvents() 处理按键事件 ====================
// 功能: 检测并处理按键事件
// ============================================
void handleButtonEvents() {
    if (!feedButton.isReady()) {
        return;
    }
    
    // 更新按键状态
    feedButton.update();
    
    // 获取按键事件
    ButtonEvent event = feedButton.getEvent();
    
    // 处理事件
    switch (event) {
        case ButtonEvent::SHORT_PRESS:
            DEBUG_PRINTLN("[按键] 检测到短按 - 执行手动投喂");
            // 短按: 手动投喂
            feeder.forceFeed();
            break;
            
        case ButtonEvent::LONG_PRESS:
            DEBUG_PRINTLN("[按键] 检测到长按 - 切换显示页面");
            // 长按: 切换显示页面
            displaySystem.nextPage();
            break;
            
        case ButtonEvent::DOUBLE_CLICK:
            DEBUG_PRINTLN("[按键] 检测到双击");
            // 双击: 可以用于其他功能，如重置报警
            if (alarmSystem.hasAlarm()) {
                DEBUG_PRINTLN("[按键] 双击停止报警");
                alarmSystem.stopAlarm();
                // 恢复正常状态
                systemData.systemState = SystemState::NORMAL;
            }
            break;
            
        case ButtonEvent::NONE:
        default:
            // 无事件，什么都不做
            break;
    }
}

// ==================== updateAllModules() 更新所有模块 ====================
// 功能: 更新所有需要在loop中运行的模块
// ============================================
void updateAllModules() {
    // 1. 更新投喂器状态机
    feeder.update();
    
    // 2. 更新报警系统
    alarmSystem.update();
}
