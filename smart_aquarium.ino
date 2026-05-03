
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
 *    - 鱼食余量管理 (新增!)
 * 
 * 4. OLED显示系统
 *    - 多页面显示 (主页面/喂食时间/状态/报警/鱼食/设置)
 *    - 实时显示水温、水位、时间、鱼食
 *    - 系统状态显示
 *    - 报警信息显示
 *    - 设置模式显示 (新增!)
 * 
 * 5. 串口命令系统 (新增!)
 *    - set_time1=8:00 - 设置第一次喂食时间
 *    - set_time2=18:00 - 设置第二次喂食时间
 *    - set_food=100 - 设置鱼食余量
 *    - set_capacity=100 - 设置鱼食总容量
 *    - feed_now - 立即投喂
 *    - status - 显示当前状态
 *    - help - 显示帮助信息
 * 
 * 6. 设置模式 (新增!)
 *    - 超长按(3秒)进入设置模式
 *    - 短按增加值，长按切换选项
 *    - 支持修改: 喂食时间1、喂食时间2、鱼食余量
 *    - 30秒无操作自动退出
 * 
 * 7. 鱼食余量管理 (新增!)
 *    - 虚拟变量模拟鱼食余量
 *    - 每喂一次减一份
 *    - 低于阈值报警
 *    - 可通过串口或按键设置
 *    - EEPROM保存(掉电不丢失)
 * 
 * 8. 报警系统
 *    - 蜂鸣器报警
 *    - 不同报警类型不同模式
 *    - 新增: 鱼食空/鱼食不足报警
 * 
 * 9. 按键控制系统
 *    - 短按: 手动投喂 / 设置模式中增加值
 *    - 长按: 切换显示页面 / 设置模式中切换选项
 *    - 超长按(3秒): 进入/退出设置模式
 *    - 双击: 停止报警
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

// ========== 新增: 串口命令相关变量 ==========
#if ENABLE_SERIAL_COMMANDS
String serialInputBuffer = "";     // 串口输入缓冲区
bool serialInputComplete = false;  // 串口输入完成标志
#endif

// ========== 新增: 设置模式相关变量 ==========
#if ENABLE_SETTINGS_MODE
bool isInSettingsMode = false;     // 是否在设置模式
SettingsMode currentSettingStep = SettingsMode::NORMAL;  // 当前设置步骤
int settingsTempValue = 0;         // 设置模式中的临时值
unsigned long settingsLastAction = 0;  // 设置模式最后操作时间
unsigned long longPressStartTime = 0;   // 长按开始时间
bool isLongPressDetected = false;       // 是否已检测到长按
#endif

// ==================== 函数声明 ====================
void setup();                       // 初始化函数
void loop();                        // 主循环函数
void initializeModules();          // 初始化所有模块
void readSensors();                // 读取所有传感器
void checkFeedTime();              // 检查喂食时间
void checkSystemStatus();          // 检查系统状态
void handleButtonEvents();         // 处理按键事件
void updateAllModules();           // 更新所有模块

// ========== 新增: 串口命令处理函数 ==========
#if ENABLE_SERIAL_COMMANDS
void handleSerialCommands();       // 处理串口命令
void processSerialCommand(String cmd);  // 处理单个命令
void printSerialHelp();            // 打印串口帮助
void printSystemStatus();          // 打印系统状态
#endif

// ========== 新增: 设置模式处理函数 ==========
#if ENABLE_SETTINGS_MODE
void enterSettingsMode();          // 进入设置模式
void exitSettingsMode();           // 退出设置模式
void handleSettingsModeButton(ButtonEvent event);  // 处理设置模式中的按键
void applySettingValue();          // 应用设置值
void updateSettingsDisplay();      // 更新设置模式显示
#endif

// ==================== setup() 初始化函数 ====================
void setup() {
    // 初始化串口
#if ENABLE_SERIAL_DEBUG || ENABLE_SERIAL_COMMANDS
    Serial.begin(SERIAL_BAUD_RATE);
    while (!Serial) {
        ;  // 等待串口连接
    }
    
    // 输出启动信息
    DEBUG_PRINTLN("");
    DEBUG_PRINTLN("============================================");
    DEBUG_PRINTLN("    智能鱼缸控制系统 v1.1");
    DEBUG_PRINTLN("    Smart Aquarium System");
    DEBUG_PRINTLN("============================================");
    DEBUG_PRINTLN("");
    DEBUG_PRINTLN("[系统] 正在初始化所有模块...");
    DEBUG_PRINTLN("");
    
#if ENABLE_SERIAL_COMMANDS
    serialInputBuffer.reserve(SERIAL_BUFFER_SIZE);
    DEBUG_PRINTLN("[系统] 串口命令系统已启用");
    DEBUG_PRINTLN("[系统] 输入 'help' 查看可用命令");
    DEBUG_PRINTLN("");
#endif
#endif
    
    // 初始化系统数据结构
    memset(&systemData, 0, sizeof(systemData));
    systemData.temperature = -127.0;
    systemData.systemState = SystemState::NORMAL;
    systemData.isFeeding = false;
    systemData.lastFeedTime = 0;
    systemData.feedAttempts = 0;
    
    // 新增: 初始化鱼食相关数据
    systemData.foodRemaining = DEFAULT_FOOD_CAPACITY;
    systemData.foodCapacity = DEFAULT_FOOD_CAPACITY;
    systemData.foodLowThreshold = FOOD_LOW_THRESHOLD;
    systemData.foodPerFeed = FOOD_PER_FEED;
    
    // 新增: 初始化设置模式相关
    systemData.inSettingsMode = false;
    systemData.settingsMode = SettingsMode::NORMAL;
    systemData.tempSettingValue = 0;
    systemData.settingsLastActivity = 0;
    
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
void loop() {
    // 1. 读取所有传感器数据
    readSensors();
    
    // 2. 检查是否到达喂食时间
    checkFeedTime();
    
    // 3. 检查系统状态
    checkSystemStatus();
    
    // 4. 处理按键事件
    handleButtonEvents();
    
    // 5. 处理串口命令 (新增!)
#if ENABLE_SERIAL_COMMANDS
    handleSerialCommands();
#endif
    
    // 6. 检查设置模式超时 (新增!)
#if ENABLE_SETTINGS_MODE
    if (isInSettingsMode) {
        unsigned long currentTime = millis();
        if (currentTime - settingsLastAction > SETTINGS_TIMEOUT) {
            DEBUG_PRINTLN("[设置] 超时自动退出设置模式");
            exitSettingsMode();
        }
    }
#endif
    
    // 7. 更新所有模块状态
    updateAllModules();
    
    // 8. 更新显示
    displaySystem.update(systemData);
    
    // 简短延时
    delay(10);
}

// ==================== initializeModules() 初始化模块 ====================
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
        
        rtcManager.getFeedTime1(systemData.feedHour1, systemData.feedMinute1);
        rtcManager.getFeedTime2(systemData.feedHour2, systemData.feedMinute2);
    } else {
        DEBUG_PRINTLN("[3/7] 警告: RTC初始化失败，将无法定时投喂!");
        systemData.systemState = SystemState::ERROR_RTC_FAILED;
        allOk = false;
    }
    DEBUG_PRINTLN("");
    
    // 4. 初始化投喂器 (包含鱼食配置加载)
    DEBUG_PRINTLN("[4/7] 初始化投喂器...");
    if (feeder.begin()) {
        DEBUG_PRINTLN("[4/7] 投喂器初始化成功!");
        
        // 从feeder同步鱼食数据到systemData
        systemData.foodRemaining = feeder.getFoodRemaining();
        systemData.foodCapacity = feeder.getFoodCapacity();
        systemData.foodLowThreshold = feeder.getFoodLowThreshold();
        systemData.foodPerFeed = feeder.getFoodPerFeed();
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
        DEBUG_PRINTLN("");
        DEBUG_PRINTLN("[按键] 使用说明:");
        DEBUG_PRINTLN("[按键]   - 短按: 手动投喂 / 设置模式中+1");
        DEBUG_PRINTLN("[按键]   - 长按(1秒): 切换页面 / 设置模式中下一项");
        DEBUG_PRINTLN("[按键]   - 超长按(3秒): 进入/退出设置模式");
        DEBUG_PRINTLN("[按键]   - 双击: 停止报警");
    } else {
        DEBUG_PRINTLN("[7/7] 警告: 按键系统初始化失败!");
        allOk = false;
    }
    DEBUG_PRINTLN("");
    
    if (allOk) {
        DEBUG_PRINTLN("[系统] 所有模块初始化成功!");
    } else {
        DEBUG_PRINTLN("[系统] 部分模块初始化失败，系统将尝试继续运行...");
    }
}

// ==================== readSensors() 读取传感器 ====================
void readSensors() {
    // 1. 读取温度传感器
    if (tempSensor.isReady()) {
        float temp = tempSensor.readTemperature();
        if (temp != -127.0) {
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
    
    // 5. 同步鱼食数据 (新增!)
    systemData.foodRemaining = feeder.getFoodRemaining();
    systemData.foodCapacity = feeder.getFoodCapacity();
}

// ==================== checkFeedTime() 检查喂食时间 ====================
void checkFeedTime() {
    if (!rtcManager.isReady()) {
        return;
    }
    
    // 新增: 如果在设置模式，跳过定时投喂检查
#if ENABLE_SETTINGS_MODE
    if (isInSettingsMode) {
        return;
    }
#endif
    
    if (rtcManager.isFeedTime()) {
        DEBUG_PRINTLN("[系统] 到达喂食时间，执行自动投喂...");
        
        // 新增: 先检查鱼食余量
        if (feeder.isFoodEmpty()) {
            DEBUG_PRINTLN("[系统] 鱼食已空，跳过自动投喂!");
            return;
        }
        
        if (feeder.startFeeding()) {
            DEBUG_PRINTLN("[系统] 自动投喂已开始");
        } else {
            DEBUG_PRINTLN("[系统] 自动投喂启动失败(可能正在投喂中或鱼食不足)");
        }
    }
}

// ==================== checkSystemStatus() 检查系统状态 ====================
void checkSystemStatus() {
    SystemState newState = SystemState::NORMAL;
    SystemState tempState = SystemState::NORMAL;
    SystemState waterState = SystemState::NORMAL;
    SystemState foodState = SystemState::NORMAL;  // 新增: 鱼食状态
    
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
    
    // 4. 新增: 检查鱼食状态
    if (feeder.isReady()) {
        if (feeder.isFoodEmpty()) {
            foodState = SystemState::WARNING_NO_FOOD;
        } else if (feeder.isFoodLow()) {
            foodState = SystemState::WARNING_FOOD_LOW;
        }
    }
    
    // 5. 优先级处理
    // 优先级: 系统错误 > 水位异常 > 鱼食空 > 鱼食低 > 温度异常
    if (newState == SystemState::NORMAL) {
        if (waterState != SystemState::NORMAL) {
            newState = waterState;
        } else if (foodState != SystemState::NORMAL) {
            newState = foodState;
        } else if (tempState != SystemState::NORMAL) {
            newState = tempState;
        }
    }
    
    // 6. 检查RTC状态
    if (!rtcManager.isReady()) {
        newState = SystemState::ERROR_RTC_FAILED;
    }
    
    // 7. 更新系统状态
    if (newState != systemData.systemState) {
        systemData.systemState = newState;
        
        if (newState != SystemState::NORMAL) {
            alarmSystem.triggerAlarm(newState);
#if ENABLE_SETTINGS_MODE
            if (!isInSettingsMode) {
                displaySystem.setPage(DisplayPage::ALARM);
            }
#endif
        } else {
            alarmSystem.stopAlarm();
#if ENABLE_SETTINGS_MODE
            if (!isInSettingsMode) {
                displaySystem.setPage(DisplayPage::MAIN);
            }
#endif
        }
    }
}

// ==================== handleButtonEvents() 处理按键事件 ====================
void handleButtonEvents() {
    if (!feedButton.isReady()) {
        return;
    }
    
    feedButton.update();
    ButtonEvent event = feedButton.getEvent();
    
#if ENABLE_SETTINGS_MODE
    // 如果在设置模式，使用特殊处理
    if (isInSettingsMode) {
        handleSettingsModeButton(event);
        return;
    }
#endif
    
    // 正常模式处理
    switch (event) {
        case ButtonEvent::SHORT_PRESS:
            DEBUG_PRINTLN("[按键] 短按 - 手动投喂");
            if (!feeder.forceFeed()) {
                DEBUG_PRINTLN("[按键] 手动投喂被拒绝");
            }
            break;
            
        case ButtonEvent::LONG_PRESS:
            DEBUG_PRINTLN("[按键] 长按 - 切换页面");
            displaySystem.nextPage();
            break;
            
        case ButtonEvent::VERY_LONG_PRESS:
            DEBUG_PRINTLN("[按键] 超长按 - 进入设置模式");
#if ENABLE_SETTINGS_MODE
            enterSettingsMode();
#endif
            break;
            
        case ButtonEvent::DOUBLE_CLICK:
            DEBUG_PRINTLN("[按键] 双击");
            if (alarmSystem.hasAlarm()) {
                DEBUG_PRINTLN("[按键] 停止报警");
                alarmSystem.stopAlarm();
                systemData.systemState = SystemState::NORMAL;
            }
            break;
            
        default:
            break;
    }
}

// ==================== updateAllModules() 更新所有模块 ====================
void updateAllModules() {
    feeder.update();
    alarmSystem.update();
}

// ========== 新增: 串口命令处理函数 ==========
#if ENABLE_SERIAL_COMMANDS

void handleSerialCommands() {
    while (Serial.available() > 0) {
        char inChar = (char)Serial.read();
        
        if (inChar == '\n' || inChar == '\r') {
            if (serialInputBuffer.length() > 0) {
                serialInputComplete = true;
            }
        } else {
            serialInputBuffer += inChar;
        }
    }
    
    if (serialInputComplete) {
        DEBUG_PRINT("[串口] 收到命令: ");
        DEBUG_PRINTLN(serialInputBuffer);
        
        processSerialCommand(serialInputBuffer);
        
        serialInputBuffer = "";
        serialInputComplete = false;
    }
}

void processSerialCommand(String cmd) {
    // 转为小写便于比较
    cmd.toLowerCase();
    cmd.trim();
    
    // 帮助命令
    if (cmd == "help" || cmd == "?") {
        printSerialHelp();
        return;
    }
    
    // 状态命令
    if (cmd == "status" || cmd == "info") {
        printSystemStatus();
        return;
    }
    
    // 立即投喂
    if (cmd == "feed" || cmd == "feed_now") {
        DEBUG_PRINTLN("[串口] 执行手动投喂");
        if (feeder.forceFeed()) {
            Serial.println("OK: 已执行投喂");
        } else {
            if (feeder.isFeeding()) {
                Serial.println("ERROR: 正在投喂中，请等待");
            } else if (!feeder.canFeed()) {
                unsigned long remaining = FEED_INTERVAL - (millis() - feeder.getLastFeedTime());
                Serial.print("ERROR: 投喂间隔限制，请等待 ");
                Serial.print(remaining / 1000);
                Serial.println(" 秒");
            } else if (feeder.isFoodEmpty()) {
                Serial.println("ERROR: 鱼食已空，请补充鱼食 (使用 'refill' 或 'set_food=N')");
            } else if (!feeder.hasEnoughFood()) {
                Serial.println("ERROR: 鱼食不足");
            } else {
                Serial.println("ERROR: 投喂被拒绝");
            }
        }
        return;
    }
    
    // 补充鱼食
    if (cmd == "refill" || cmd == "fill") {
        feeder.refillFood();
        systemData.foodRemaining = feeder.getFoodRemaining();
        Serial.print("OK: 鱼食已补充至 ");
        Serial.print(systemData.foodRemaining);
        Serial.println(" 份");
        return;
    }
    
    // 解析带参数的命令: set_time1=8:00
    int eqPos = cmd.indexOf('=');
    if (eqPos > 0) {
        String key = cmd.substring(0, eqPos);
        String value = cmd.substring(eqPos + 1);
        key.trim();
        value.trim();
        
        // 设置喂食时间1: set_time1=8:00
        if (key == "set_time1" || key == "time1") {
            int colonPos = value.indexOf(':');
            if (colonPos > 0) {
                int hour = value.substring(0, colonPos).toInt();
                int minute = value.substring(colonPos + 1).toInt();
                
                hour = constrain(hour, 0, 23);
                minute = constrain(minute, 0, 59);
                
                rtcManager.setFeedTime1(hour, minute);
                systemData.feedHour1 = hour;
                systemData.feedMinute1 = minute;
                
                Serial.print("OK: 喂食时间1已设置为 ");
                Serial.print(hour);
                Serial.print(":");
                Serial.println(minute);
                return;
            }
        }
        
        // 设置喂食时间2: set_time2=18:00
        if (key == "set_time2" || key == "time2") {
            int colonPos = value.indexOf(':');
            if (colonPos > 0) {
                int hour = value.substring(0, colonPos).toInt();
                int minute = value.substring(colonPos + 1).toInt();
                
                hour = constrain(hour, 0, 23);
                minute = constrain(minute, 0, 59);
                
                rtcManager.setFeedTime2(hour, minute);
                systemData.feedHour2 = hour;
                systemData.feedMinute2 = minute;
                
                Serial.print("OK: 喂食时间2已设置为 ");
                Serial.print(hour);
                Serial.print(":");
                Serial.println(minute);
                return;
            }
        }
        
        // 设置鱼食余量: set_food=100
        if (key == "set_food" || key == "food") {
            int amount = value.toInt();
            if (amount >= 0) {
                feeder.setFoodRemaining(amount);
                systemData.foodRemaining = feeder.getFoodRemaining();
                
                Serial.print("OK: 鱼食余量已设置为 ");
                Serial.print(systemData.foodRemaining);
                Serial.println(" 份");
                return;
            }
        }
        
        // 设置鱼食容量: set_capacity=200
        if (key == "set_capacity" || key == "capacity") {
            int capacity = value.toInt();
            if (capacity > 0) {
                feeder.setFoodCapacity(capacity);
                systemData.foodCapacity = feeder.getFoodCapacity();
                systemData.foodRemaining = feeder.getFoodRemaining();
                
                Serial.print("OK: 鱼食容量已设置为 ");
                Serial.print(systemData.foodCapacity);
                Serial.println(" 份");
                return;
            }
        }
        
        // 设置低阈值: set_threshold=10
        if (key == "set_threshold" || key == "threshold") {
            int threshold = value.toInt();
            if (threshold >= 0) {
                feeder.setFoodLowThreshold(threshold);
                systemData.foodLowThreshold = feeder.getFoodLowThreshold();
                
                Serial.print("OK: 低余量阈值已设置为 ");
                Serial.print(systemData.foodLowThreshold);
                Serial.println(" 份");
                return;
            }
        }
    }
    
    // 未知命令
    Serial.println("ERROR: 未知命令。输入 'help' 查看帮助");
}

void printSerialHelp() {
    Serial.println("");
    Serial.println("========== 可用串口命令 ==========");
    Serial.println("");
    Serial.println("帮助信息:");
    Serial.println("  help / ?          - 显示此帮助信息");
    Serial.println("  status / info     - 显示当前系统状态");
    Serial.println("");
    Serial.println("控制命令:");
    Serial.println("  feed / feed_now   - 立即执行一次投喂");
    Serial.println("  refill / fill     - 补充鱼食至满容量");
    Serial.println("");
    Serial.println("设置命令:");
    Serial.println("  set_time1=H:M     - 设置第一次喂食时间 (如: set_time1=8:00)");
    Serial.println("  set_time2=H:M     - 设置第二次喂食时间 (如: set_time2=18:00)");
    Serial.println("  set_food=N        - 设置鱼食余量 (如: set_food=100)");
    Serial.println("  set_capacity=N    - 设置鱼食总容量 (如: set_capacity=200)");
    Serial.println("  set_threshold=N   - 设置低余量阈值 (如: set_threshold=10)");
    Serial.println("");
    Serial.println("注意: 所有设置会自动保存到EEPROM");
    Serial.println("====================================");
    Serial.println("");
}

void printSystemStatus() {
    Serial.println("");
    Serial.println("========== 系统状态 ==========");
    
    Serial.print("时间: ");
    Serial.print(systemData.currentHour);
    Serial.print(":");
    Serial.print(systemData.currentMinute);
    Serial.print(":");
    Serial.println(systemData.currentSecond);
    
    Serial.print("水温: ");
    if (systemData.temperature > -100) {
        Serial.print(systemData.temperature);
        Serial.println(" C");
    } else {
        Serial.println("读取中");
    }
    
    Serial.print("水位: ");
    Serial.print(systemData.waterLevelPercent);
    Serial.println("%");
    
    Serial.println("");
    Serial.println("--- 喂食时间 ---");
    Serial.print("第一次: ");
    Serial.print(systemData.feedHour1);
    Serial.print(":");
    Serial.println(systemData.feedMinute1);
    Serial.print("第二次: ");
    Serial.print(systemData.feedHour2);
    Serial.print(":");
    Serial.println(systemData.feedMinute2);
    
    Serial.println("");
    Serial.println("--- 鱼食信息 ---");
    Serial.print("当前余量: ");
    Serial.print(systemData.foodRemaining);
    Serial.print("/");
    Serial.print(systemData.foodCapacity);
    Serial.print(" 份 (");
    Serial.print(feeder.getFoodPercent());
    Serial.println("%)");
    Serial.print("低阈值: ");
    Serial.print(systemData.foodLowThreshold);
    Serial.println(" 份");
    Serial.print("每次投喂: ");
    Serial.print(systemData.foodPerFeed);
    Serial.println(" 份");
    
    Serial.print("状态: ");
    if (feeder.isFoodEmpty()) {
        Serial.println("已空!");
    } else if (feeder.isFoodLow()) {
        Serial.println("余量低");
    } else {
        Serial.println("充足");
    }
    
    Serial.println("");
    Serial.print("系统状态: ");
    if (systemData.systemState == SystemState::NORMAL) {
        Serial.println("正常");
    } else {
        switch (systemData.systemState) {
            case SystemState::WARNING_TEMP_LOW:
                Serial.println("温度过低");
                break;
            case SystemState::WARNING_TEMP_HIGH:
                Serial.println("温度过高");
                break;
            case SystemState::WARNING_WATER_LOW:
                Serial.println("水位过低");
                break;
            case SystemState::WARNING_FEED_BLOCKED:
                Serial.println("投喂卡住");
                break;
            case SystemState::WARNING_NO_FOOD:
                Serial.println("无鱼食");
                break;
            case SystemState::WARNING_FOOD_LOW:
                Serial.println("鱼食不足");
                break;
            case SystemState::ERROR_RTC_FAILED:
                Serial.println("RTC故障");
                break;
            case SystemState::ERROR_SENSOR_FAILED:
                Serial.println("传感器故障");
                break;
            default:
                Serial.println("未知");
                break;
        }
    }
    
    Serial.println("================================");
    Serial.println("");
}

#endif

// ========== 新增: 设置模式处理函数 ==========
#if ENABLE_SETTINGS_MODE

void enterSettingsMode() {
    isInSettingsMode = true;
    currentSettingStep = SettingsMode::SET_HOUR1;
    settingsLastAction = millis();
    
    systemData.inSettingsMode = true;
    systemData.settingsMode = currentSettingStep;
    
    // 初始化临时值为当前值
    settingsTempValue = systemData.feedHour1;
    systemData.tempSettingValue = settingsTempValue;
    
    // 切换显示到设置页面
    displaySystem.setPage(DisplayPage::SETTINGS);
    
    DEBUG_PRINTLN("");
    DEBUG_PRINTLN("[设置] ========== 进入设置模式 ==========");
    DEBUG_PRINTLN("[设置] 操作说明:");
    DEBUG_PRINTLN("[设置]   - 短按: 数值+1");
    DEBUG_PRINTLN("[设置]   - 长按: 下一个选项");
    DEBUG_PRINTLN("[设置]   - 超长按(3秒): 保存并退出");
    DEBUG_PRINTLN("[设置]   - 30秒无操作: 自动退出(不保存)");
    DEBUG_PRINTLN("");
    DEBUG_PRINT("[设置] 当前选项: 喂食时间1 - 小时 (");
    DEBUG_PRINT(settingsTempValue);
    DEBUG_PRINTLN(")");
}

void exitSettingsMode() {
    isInSettingsMode = false;
    currentSettingStep = SettingsMode::NORMAL;
    
    systemData.inSettingsMode = false;
    systemData.settingsMode = SettingsMode::NORMAL;
    
    // 返回主页面
    displaySystem.setPage(DisplayPage::MAIN);
    
    DEBUG_PRINTLN("[设置] ========== 退出设置模式 ==========");
    DEBUG_PRINTLN("");
}

void handleSettingsModeButton(ButtonEvent event) {
    settingsLastAction = millis();
    
    switch (event) {
        case ButtonEvent::SHORT_PRESS:
            // 短按: 数值+1
            switch (currentSettingStep) {
                case SettingsMode::SET_HOUR1:
                case SettingsMode::SET_HOUR2:
                    settingsTempValue = (settingsTempValue + 1) % 24;
                    break;
                case SettingsMode::SET_MINUTE1:
                case SettingsMode::SET_MINUTE2:
                    settingsTempValue = (settingsTempValue + 1) % 60;
                    break;
                case SettingsMode::SET_FOOD_AMOUNT:
                    settingsTempValue = constrain(settingsTempValue + 5, 0, systemData.foodCapacity);
                    break;
                default:
                    break;
            }
            systemData.tempSettingValue = settingsTempValue;
            
            DEBUG_PRINT("[设置] 数值+1: ");
            DEBUG_PRINTLN(settingsTempValue);
            break;
            
        case ButtonEvent::LONG_PRESS:
            // 长按: 下一个选项
            // 先保存当前选项的值
            applySettingValue();
            
            // 切换到下一选项
            switch (currentSettingStep) {
                case SettingsMode::SET_HOUR1:
                    currentSettingStep = SettingsMode::SET_MINUTE1;
                    settingsTempValue = systemData.feedMinute1;
                    DEBUG_PRINT("[设置] 切换到: 喂食时间1 - 分钟 (");
                    break;
                case SettingsMode::SET_MINUTE1:
                    currentSettingStep = SettingsMode::SET_HOUR2;
                    settingsTempValue = systemData.feedHour2;
                    DEBUG_PRINT("[设置] 切换到: 喂食时间2 - 小时 (");
                    break;
                case SettingsMode::SET_HOUR2:
                    currentSettingStep = SettingsMode::SET_MINUTE2;
                    settingsTempValue = systemData.feedMinute2;
                    DEBUG_PRINT("[设置] 切换到: 喂食时间2 - 分钟 (");
                    break;
                case SettingsMode::SET_MINUTE2:
                    currentSettingStep = SettingsMode::SET_FOOD_AMOUNT;
                    settingsTempValue = systemData.foodRemaining;
                    DEBUG_PRINT("[设置] 切换到: 鱼食余量 (");
                    break;
                case SettingsMode::SET_FOOD_AMOUNT:
                    currentSettingStep = SettingsMode::CONFIRM_EXIT;
                    settingsTempValue = 0;
                    DEBUG_PRINT("[设置] 切换到: 确认并保存 (");
                    break;
                case SettingsMode::CONFIRM_EXIT:
                    // 循环回到第一个选项
                    currentSettingStep = SettingsMode::SET_HOUR1;
                    settingsTempValue = systemData.feedHour1;
                    DEBUG_PRINT("[设置] 切换到: 喂食时间1 - 小时 (");
                    break;
                default:
                    break;
            }
            
            systemData.settingsMode = currentSettingStep;
            systemData.tempSettingValue = settingsTempValue;
            
            DEBUG_PRINT(settingsTempValue);
            DEBUG_PRINTLN(")");
            break;
            
        case ButtonEvent::VERY_LONG_PRESS:
            // 超长按: 保存并退出
            DEBUG_PRINTLN("[设置] 超长按 - 保存并退出");
            // 先保存当前选项
            applySettingValue();
            exitSettingsMode();
            break;
            
        case ButtonEvent::DOUBLE_CLICK:
            // 双击: 退出不保存
            DEBUG_PRINTLN("[设置] 双击 - 退出不保存");
            exitSettingsMode();
            break;
            
        default:
            break;
    }
}

void applySettingValue() {
    switch (currentSettingStep) {
        case SettingsMode::SET_HOUR1:
            systemData.feedHour1 = settingsTempValue;
            rtcManager.setFeedTime1(systemData.feedHour1, systemData.feedMinute1);
            DEBUG_PRINT("[设置] 保存: 喂食时间1小时 = ");
            DEBUG_PRINTLN(settingsTempValue);
            break;
        case SettingsMode::SET_MINUTE1:
            systemData.feedMinute1 = settingsTempValue;
            rtcManager.setFeedTime1(systemData.feedHour1, systemData.feedMinute1);
            DEBUG_PRINT("[设置] 保存: 喂食时间1分钟 = ");
            DEBUG_PRINTLN(settingsTempValue);
            break;
        case SettingsMode::SET_HOUR2:
            systemData.feedHour2 = settingsTempValue;
            rtcManager.setFeedTime2(systemData.feedHour2, systemData.feedMinute2);
            DEBUG_PRINT("[设置] 保存: 喂食时间2小时 = ");
            DEBUG_PRINTLN(settingsTempValue);
            break;
        case SettingsMode::SET_MINUTE2:
            systemData.feedMinute2 = settingsTempValue;
            rtcManager.setFeedTime2(systemData.feedHour2, systemData.feedMinute2);
            DEBUG_PRINT("[设置] 保存: 喂食时间2分钟 = ");
            DEBUG_PRINTLN(settingsTempValue);
            break;
        case SettingsMode::SET_FOOD_AMOUNT:
            feeder.setFoodRemaining(settingsTempValue);
            systemData.foodRemaining = feeder.getFoodRemaining();
            DEBUG_PRINT("[设置] 保存: 鱼食余量 = ");
            DEBUG_PRINT(settingsTempValue);
            DEBUG_PRINTLN(" 份");
            break;
        case SettingsMode::CONFIRM_EXIT:
            DEBUG_PRINTLN("[设置] 确认保存所有设置并退出");
            exitSettingsMode();
            break;
        default:
            break;
    }
}

#endif
