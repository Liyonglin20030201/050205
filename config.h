
#ifndef CONFIG_H
#define CONFIG_H

// ==================== 系统配置 ====================
// 开启/关闭功能模块
#define ENABLE_OLED_DISPLAY    true    // 是否启用OLED显示
#define ENABLE_SERIAL_DEBUG    true    // 是否启用串口调试输出
#define ENABLE_ALARM           true    // 是否启用报警功能
#define ENABLE_EEPROM_SAVE     true    // 是否启用EEPROM保存配置
#define ENABLE_SERIAL_COMMANDS true    // 是否启用串口命令解析
#define ENABLE_SETTINGS_MODE    true    // 是否启用按键设置模式

// ==================== 引脚定义 ====================
// 温度传感器引脚 (DS18B20)
#define PIN_TEMPERATURE_SENSOR  2

// 水位传感器引脚 (模拟输入)
#define PIN_WATER_LEVEL_SENSOR  A0

// 舵机引脚 (投喂电机)
#define PIN_SERVO_FEEDER        9

// OLED I2C地址 (通常是0x3C或0x3D)
#define OLED_I2C_ADDRESS      0x3C

// 蜂鸣器报警引脚
#define PIN_ALARM_BUZZER       8

// 手动投喂按键引脚
#define PIN_FEED_BUTTON        3

// ==================== 温度传感器配置 ====================
// 温度报警阈值 (摄氏度)
#define TEMP_MIN_THRESHOLD     18.0    // 最低温度阈值，低于此值报警
#define TEMP_MAX_THRESHOLD     32.0    // 最高温度阈值，高于此值报警
#define TEMP_READ_INTERVAL     2000    // 温度读取间隔 (毫秒)

// ==================== 水位传感器配置 ====================
// 水位报警阈值 (根据实际传感器调整)
#define WATER_LEVEL_EMPTY       100     // 无水状态的模拟值
#define WATER_LEVEL_LOW         300     // 低水位阈值
#define WATER_LEVEL_FULL        800     // 满水位阈值
#define WATER_LEVEL_READ_INTERVAL  1000  // 水位读取间隔 (毫秒)

// ==================== 投喂配置 ====================
// 默认喂食时间 (24小时制)
#define DEFAULT_FEED_HOUR1      8       // 第一次喂食时间: 早上8点
#define DEFAULT_FEED_MINUTE1    0
#define DEFAULT_FEED_HOUR2      18      // 第二次喂食时间: 晚上6点
#define DEFAULT_FEED_MINUTE2    0

// 单次投喂量 (舵机角度，根据实际调整)
#define FEED_ANGLE_START        0       // 初始位置角度
#define FEED_ANGLE_END          90      // 投喂位置角度
#define FEED_DURATION           1000    // 投喂持续时间 (毫秒)
#define FEED_INTERVAL           30000   // 同一时间点的最小投喂间隔 (30秒防重复)

// 空投喂检测 (通过舵机电流或位置反馈，这里简化为定时检测)
#define FEED_BLOCKED_CHECK      true    // 启用投喂卡住检测
#define FEED_MAX_ATTEMPTS       3       // 最大尝试次数

// ==================== 鱼食余量配置 ====================
// 默认鱼食总量 (单位: 份, 根据实际情况调整)
#define DEFAULT_FOOD_CAPACITY   100     // 满容量 (可投喂100次)
#define FOOD_LOW_THRESHOLD       10      // 低余量阈值 (剩余10份时报警)
#define FOOD_EMPTY_THRESHOLD     0       // 空余量阈值
#define FOOD_PER_FEED            1       // 每次投喂消耗的份数

// ==================== 串口命令配置 ====================
#define SERIAL_BAUD_RATE         115200  // 串口波特率
#define SERIAL_BUFFER_SIZE        64      // 串口缓冲区大小
#define SERIAL_TIMEOUT            1000    // 串口超时时间(毫秒)

// ==================== 设置模式配置 ====================
#define SETTINGS_LONG_PRESS_TIME  3000    // 进入设置模式所需长按时间(毫秒)
#define SETTINGS_TIMEOUT          30000   // 设置模式超时时间(毫秒) - 30秒无操作自动退出

// ==================== 报警配置 ====================
#define ALARM_INTERVAL          500     // 蜂鸣器鸣叫间隔 (毫秒)
#define ALARM_DURATION          200     // 单次鸣叫时长 (毫秒)

// ==================== 显示配置 ====================
#define DISPLAY_UPDATE_INTERVAL 1000    // 显示更新间隔 (毫秒)

// ==================== EEPROM地址配置 ====================
#define EEPROM_MAGIC_NUMBER     0x5A    // 用于检测EEPROM是否已初始化
#define EEPROM_ADDR_MAGIC       0       // 魔数地址
#define EEPROM_ADDR_FEED_HOUR1  1       // 喂食时间1-小时
#define EEPROM_ADDR_FEED_MIN1   2       // 喂食时间1-分钟
#define EEPROM_ADDR_FEED_HOUR2  3       // 喂食时间2-小时
#define EEPROM_ADDR_FEED_MIN2   4       // 喂食时间2-分钟
#define EEPROM_ADDR_FEED_AMOUNT 5       // 投喂量
// 鱼食余量配置 (用2个字节存储，支持更大范围)
#define EEPROM_ADDR_FOOD_REMAIN_LOW   6   // 鱼食余量低字节
#define EEPROM_ADDR_FOOD_REMAIN_HIGH  7   // 鱼食余量高字节
#define EEPROM_ADDR_FOOD_CAPACITY_LOW 8   // 鱼食容量低字节
#define EEPROM_ADDR_FOOD_CAPACITY_HIGH 9  // 鱼食容量高字节

// ==================== 系统状态枚举 ====================
enum class SystemState {
    NORMAL,                 // 正常状态
    WARNING_TEMP_LOW,       // 温度过低警告
    WARNING_TEMP_HIGH,      // 温度过高警告
    WARNING_WATER_LOW,      // 水位过低警告
    WARNING_FEED_BLOCKED,   // 投喂卡住警告
    WARNING_NO_FOOD,        // 无鱼食警告
    WARNING_FOOD_LOW,       // 鱼食余量低警告
    ERROR_RTC_FAILED,       // RTC模块故障
    ERROR_SENSOR_FAILED     // 传感器故障
};

// ==================== 设置模式枚举 ====================
enum class SettingsMode {
    NORMAL,                 // 正常模式
    SET_HOUR1,              // 设置喂食时间1-小时
    SET_MINUTE1,            // 设置喂食时间1-分钟
    SET_HOUR2,              // 设置喂食时间2-小时
    SET_MINUTE2,            // 设置喂食时间2-分钟
    SET_FOOD_AMOUNT,        // 设置鱼食总量
    CONFIRM_EXIT            // 确认退出设置
};

// ==================== 全局数据结构 ====================
struct SystemData {
    float temperature;          // 当前水温
    int waterLevel;             // 当前水位值
    int waterLevelPercent;      // 水位百分比
    SystemState systemState;    // 系统状态
    bool isFeeding;             // 是否正在投喂
    unsigned long lastFeedTime; // 上次投喂时间
    int feedAttempts;           // 当前投喂尝试次数
    
    // 当前时间
    int currentHour;
    int currentMinute;
    int currentSecond;
    
    // 喂食时间设置
    int feedHour1;
    int feedMinute1;
    int feedHour2;
    int feedMinute2;
    
    // 鱼食余量相关
    int foodRemaining;          // 当前鱼食余量 (份数)
    int foodCapacity;           // 鱼食总容量 (份数)
    int foodLowThreshold;       // 低余量阈值
    int foodPerFeed;            // 每次投喂消耗份数
    
    // 设置模式相关
    SettingsMode settingsMode;  // 当前设置模式
    bool inSettingsMode;        // 是否处于设置模式
    int tempSettingValue;       // 临时设置值
    unsigned long settingsLastActivity; // 设置模式最后活动时间
};

// ==================== 调试宏定义 ====================
#if ENABLE_SERIAL_DEBUG
    #define DEBUG_PRINT(x)      Serial.print(x)
    #define DEBUG_PRINTLN(x)    Serial.println(x)
    #define DEBUG_PRINTF(...)   Serial.printf(__VA_ARGS__)
#else
    #define DEBUG_PRINT(x)
    #define DEBUG_PRINTLN(x)
    #define DEBUG_PRINTF(...)
#endif

#endif // CONFIG_H
