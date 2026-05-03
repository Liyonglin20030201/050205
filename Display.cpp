
#include "Display.h"

// ==================== 构造函数 ====================
Display::Display() {
    display = nullptr;
    isInitialized = false;
    currentPage = DisplayPage::MAIN;
    lastUpdateTime = 0;
    needRefresh = true;
    pageIndex = 0;
    pageSwitchTime = 0;
}

// ==================== 析构函数 ====================
Display::~Display() {
    if (display != nullptr) {
        delete display;
        display = nullptr;
    }
}

// ==================== 初始化函数 ====================
bool Display::begin() {
    DEBUG_PRINTLN("[显示系统] 开始初始化...");
    
#if ENABLE_OLED_DISPLAY
    // 创建SSD1306显示对象
    display = new Adafruit_SSD1306(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
    
    if (display == nullptr) {
        DEBUG_PRINTLN("[显示系统] 显示对象创建失败!");
        isInitialized = false;
        return false;
    }
    
    // 初始化OLED
    if (!display->begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDRESS)) {
        DEBUG_PRINTLN("[显示系统] OLED初始化失败! 请检查接线和I2C地址。");
        delete display;
        display = nullptr;
        isInitialized = false;
        return false;
    }
    
    // 清除显示
    display->clearDisplay();
    display->display();
    
    // 设置文本大小和颜色
    display->setTextSize(1);
    display->setTextColor(SSD1306_WHITE);
    
    isInitialized = true;
    
    DEBUG_PRINT("[显示系统] OLED分辨率: ");
    DEBUG_PRINT(SCREEN_WIDTH);
    DEBUG_PRINT("x");
    DEBUG_PRINTLN(SCREEN_HEIGHT);
    DEBUG_PRINT("[显示系统] I2C地址: 0x");
    DEBUG_PRINTLN(OLED_I2C_ADDRESS, HEX);
    DEBUG_PRINTLN("[显示系统] 初始化成功!");
    
    // 显示欢迎信息
    display->clearDisplay();
    display->setTextSize(2);
    printCentered("智能鱼缸", 10);
    display->setTextSize(1);
    printCentered("系统启动中...", 40);
    display->display();
    delay(2000);
    
#else
    DEBUG_PRINTLN("[显示系统] OLED显示已禁用");
    isInitialized = true;
#endif
    
    return true;
}

// ==================== 更新显示函数 ====================
void Display::update(const SystemData& data) {
    unsigned long currentTime = millis();
    
    // 检查更新间隔
    if (currentTime - lastUpdateTime < DISPLAY_UPDATE_INTERVAL && !needRefresh) {
        return;
    }
    
    lastUpdateTime = currentTime;
    needRefresh = false;
    
    // 串口输出
#if ENABLE_SERIAL_DEBUG
    outputToSerial(data);
#endif
    
    // OLED显示
#if ENABLE_OLED_DISPLAY
    if (!isInitialized || display == nullptr) {
        return;
    }
    
    // 根据当前页面显示不同内容
    switch (currentPage) {
        case DisplayPage::MAIN:
            showMainPage(data);
            break;
        case DisplayPage::FEED_TIMES:
            showFeedTimesPage(data);
            break;
        case DisplayPage::STATUS:
            showStatusPage(data);
            break;
        case DisplayPage::ALARM:
            showAlarmPage(data);
            break;
    }
    
    display->display();
#endif
}

// ==================== 显示主页面 ====================
void Display::showMainPage(const SystemData& data) {
    if (display == nullptr) return;
    
    display->clearDisplay();
    display->setTextSize(1);
    display->setCursor(0, 0);
    
    // 第一行: 时间
    char timeBuffer[20];
    sprintf(timeBuffer, "时间: %02d:%02d:%02d", 
            data.currentHour, data.currentMinute, data.currentSecond);
    display->println(timeBuffer);
    
    // 第二行: 分隔线
    display->println("--------------------");
    
    // 第三行: 温度
    char tempBuffer[30];
    if (data.temperature > -100) {  // 有效温度
        sprintf(tempBuffer, "水温: %.1f C", data.temperature);
    } else {
        sprintf(tempBuffer, "水温: 读取中...");
    }
    display->println(tempBuffer);
    
    // 第四行: 水位
    char levelBuffer[30];
    sprintf(levelBuffer, "水位: %d%%", data.waterLevelPercent);
    display->println(levelBuffer);
    
    // 第五行: 分隔线
    display->println("--------------------");
    
    // 第六行: 状态
    String statusStr = getStateString(data.systemState);
    if (data.isFeeding) {
        display->print("状态: 投喂中...");
    } else {
        display->print("状态: ");
        display->print(statusStr);
    }
    
    // 右下角显示页面号
    display->setCursor(100, 56);
    display->print("[1/4]");
}

// ==================== 显示喂食时间页面 ====================
void Display::showFeedTimesPage(const SystemData& data) {
    if (display == nullptr) return;
    
    display->clearDisplay();
    display->setTextSize(1);
    display->setCursor(0, 0);
    
    // 标题
    display->println("=== 喂食时间 ===");
    display->println();
    
    // 第一次喂食时间
    char feed1Buffer[30];
    sprintf(feed1Buffer, "第一次: %02d:%02d", 
            data.feedHour1, data.feedMinute1);
    display->println(feed1Buffer);
    
    // 第二次喂食时间
    char feed2Buffer[30];
    sprintf(feed2Buffer, "第二次: %02d:%02d", 
            data.feedHour2, data.feedMinute2);
    display->println(feed2Buffer);
    
    display->println();
    display->println("当前时间:");
    
    char timeBuffer[20];
    sprintf(timeBuffer, "%02d:%02d:%02d", 
            data.currentHour, data.currentMinute, data.currentSecond);
    display->println(timeBuffer);
    
    // 右下角显示页面号
    display->setCursor(100, 56);
    display->print("[2/4]");
}

// ==================== 显示状态页面 ====================
void Display::showStatusPage(const SystemData& data) {
    if (display == nullptr) return;
    
    display->clearDisplay();
    display->setTextSize(1);
    display->setCursor(0, 0);
    
    // 标题
    display->println("=== 系统状态 ===");
    display->println();
    
    // 温度状态
    display->print("温度: ");
    if (data.temperature < TEMP_MIN_THRESHOLD) {
        display->println("过低!");
    } else if (data.temperature > TEMP_MAX_THRESHOLD) {
        display->println("过高!");
    } else {
        display->println("正常");
    }
    
    // 水位状态
    display->print("水位: ");
    int lowPercent = map(WATER_LEVEL_LOW, WATER_LEVEL_EMPTY, WATER_LEVEL_FULL, 0, 100);
    if (data.waterLevelPercent < lowPercent) {
        display->println("过低!");
    } else {
        display->println("正常");
    }
    
    // 投喂状态
    display->print("投喂: ");
    if (data.isFeeding) {
        display->println("进行中");
    } else {
        display->println("空闲");
    }
    
    // 尝试次数
    display->print("尝试次数: ");
    display->println(data.feedAttempts);
    
    // 右下角显示页面号
    display->setCursor(100, 56);
    display->print("[3/4]");
}

// ==================== 显示报警页面 ====================
void Display::showAlarmPage(const SystemData& data) {
    if (display == nullptr) return;
    
    display->clearDisplay();
    display->setTextSize(1);
    display->setCursor(0, 0);
    
    // 标题
    display->println("=== 报警信息 ===");
    display->println();
    
    // 根据状态显示不同内容
    switch (data.systemState) {
        case SystemState::NORMAL:
            display->println("系统运行正常");
            display->println();
            display->println("无报警信息");
            break;
            
        case SystemState::WARNING_TEMP_LOW:
            display->println("警告: 温度过低!");
            display->println();
            display->print("当前: ");
            display->print(data.temperature);
            display->println(" C");
            display->print("阈值: ");
            display->print(TEMP_MIN_THRESHOLD);
            display->println(" C");
            break;
            
        case SystemState::WARNING_TEMP_HIGH:
            display->println("警告: 温度过高!");
            display->println();
            display->print("当前: ");
            display->print(data.temperature);
            display->println(" C");
            display->print("阈值: ");
            display->print(TEMP_MAX_THRESHOLD);
            display->println(" C");
            break;
            
        case SystemState::WARNING_WATER_LOW:
            display->println("警告: 水位过低!");
            display->println();
            display->print("当前: ");
            display->print(data.waterLevelPercent);
            display->println("%");
            break;
            
        case SystemState::WARNING_FEED_BLOCKED:
            display->println("警告: 投喂卡住!");
            display->println();
            display->println("请检查投喂电机");
            break;
            
        case SystemState::WARNING_NO_FOOD:
            display->println("警告: 无鱼食!");
            display->println();
            display->println("请添加鱼食");
            break;
            
        case SystemState::ERROR_RTC_FAILED:
            display->println("错误: RTC故障!");
            display->println();
            display->println("请检查RTC模块");
            break;
            
        case SystemState::ERROR_SENSOR_FAILED:
            display->println("错误: 传感器故障!");
            display->println();
            display->println("请检查传感器");
            break;
    }
    
    // 右下角显示页面号
    display->setCursor(100, 56);
    display->print("[4/4]");
}

// ==================== 串口输出调试信息 ====================
void Display::outputToSerial(const SystemData& data) {
    // 只有在需要时输出，避免刷屏
    static unsigned long lastSerialTime = 0;
    unsigned long currentTime = millis();
    
    if (currentTime - lastSerialTime < 5000) {  // 每5秒输出一次
        return;
    }
    lastSerialTime = currentTime;
    
    DEBUG_PRINTLN("");
    DEBUG_PRINTLN("========== 系统状态 ==========");
    DEBUG_PRINT("时间: ");
    DEBUG_PRINT(data.currentHour);
    DEBUG_PRINT(":");
    DEBUG_PRINT(data.currentMinute);
    DEBUG_PRINT(":");
    DEBUG_PRINTLN(data.currentSecond);
    
    DEBUG_PRINT("水温: ");
    if (data.temperature > -100) {
        DEBUG_PRINT(data.temperature);
        DEBUG_PRINTLN(" C");
    } else {
        DEBUG_PRINTLN("读取中...");
    }
    
    DEBUG_PRINT("水位: ");
    DEBUG_PRINT(data.waterLevelPercent);
    DEBUG_PRINTLN("%");
    
    DEBUG_PRINT("状态: ");
    DEBUG_PRINTLN(getStateString(data.systemState));
    
    DEBUG_PRINT("投喂状态: ");
    DEBUG_PRINTLN(data.isFeeding ? "投喂中" : "空闲");
    
    DEBUG_PRINTLN("================================");
    DEBUG_PRINTLN("");
}

// ==================== 切换页面 ====================
void Display::nextPage() {
    pageIndex++;
    if (pageIndex > 3) {
        pageIndex = 0;
    }
    
    switch (pageIndex) {
        case 0:
            currentPage = DisplayPage::MAIN;
            break;
        case 1:
            currentPage = DisplayPage::FEED_TIMES;
            break;
        case 2:
            currentPage = DisplayPage::STATUS;
            break;
        case 3:
            currentPage = DisplayPage::ALARM;
            break;
    }
    
    needRefresh = true;
    
    DEBUG_PRINT("[显示系统] 切换到页面: ");
    DEBUG_PRINTLN(pageIndex + 1);
}

void Display::setPage(DisplayPage page) {
    currentPage = page;
    needRefresh = true;
}

// ==================== 辅助函数: 居中显示文本 ====================
void Display::printCentered(const String& text, int y) {
    if (display == nullptr) return;
    
    int16_t x1, y1;
    uint16_t w, h;
    
    display->getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
    int x = (SCREEN_WIDTH - w) / 2;
    
    display->setCursor(x, y);
    display->print(text);
}

// ==================== 辅助函数: 获取状态字符串 ====================
String Display::getStateString(SystemState state) {
    switch (state) {
        case SystemState::NORMAL:
            return "正常";
        case SystemState::WARNING_TEMP_LOW:
            return "温度低";
        case SystemState::WARNING_TEMP_HIGH:
            return "温度高";
        case SystemState::WARNING_WATER_LOW:
            return "水位低";
        case SystemState::WARNING_FEED_BLOCKED:
            return "投喂卡";
        case SystemState::WARNING_NO_FOOD:
            return "无鱼食";
        case SystemState::ERROR_RTC_FAILED:
            return "RTC错";
        case SystemState::ERROR_SENSOR_FAILED:
            return "传感器错";
        default:
            return "未知";
    }
}

// ==================== 调试输出函数 ====================
void Display::printDebugInfo() {
    DEBUG_PRINTLN("========== 显示系统信息 ==========");
    DEBUG_PRINT("初始化状态: ");
    DEBUG_PRINTLN(isInitialized ? "已初始化" : "未初始化");
    DEBUG_PRINT("当前页面: ");
    DEBUG_PRINTLN(pageIndex + 1);
    DEBUG_PRINT("更新间隔: ");
    DEBUG_PRINT(DISPLAY_UPDATE_INTERVAL);
    DEBUG_PRINTLN(" ms");
#if ENABLE_OLED_DISPLAY
    DEBUG_PRINT("OLED分辨率: ");
    DEBUG_PRINT(SCREEN_WIDTH);
    DEBUG_PRINT("x");
    DEBUG_PRINTLN(SCREEN_HEIGHT);
#endif
    DEBUG_PRINTLN("====================================");
}
