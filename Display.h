
#ifndef DISPLAY_H
#define DISPLAY_H

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include "config.h"

// ==================== OLED屏幕尺寸定义 ====================
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64

// ==================== 显示页面枚举 ====================
enum class DisplayPage {
    MAIN,           // 主页面(温度、水位、时间、鱼食)
    FEED_TIMES,     // 喂食时间页面
    STATUS,         // 状态页面
    ALARM,          // 报警页面
    FOOD_INFO,      // 鱼食信息页面
    SETTINGS        // 设置模式页面
};

// ==================== 显示管理类 ====================
// 功能说明:
// - 管理OLED显示
// - 串口调试输出
// - 多页面显示切换
// - 显示系统数据
// =====================================================

class Display {
private:
    Adafruit_SSD1306* display;  // OLED显示对象
    bool isInitialized;          // 初始化标志
    DisplayPage currentPage;     // 当前显示页面
    
    unsigned long lastUpdateTime; // 上次更新时间
    bool needRefresh;            // 是否需要刷新
    
    // 页面切换相关
    int pageIndex;               // 当前页面索引
    unsigned long pageSwitchTime; // 页面切换时间
    
public:
    // ==================== 构造函数 ====================
    Display();
    
    // ==================== 析构函数 ====================
    ~Display();
    
    // ==================== 初始化函数 ====================
    // 功能: 初始化OLED显示
    // 返回值: true=初始化成功
    bool begin();
    
    // ==================== 更新显示函数 ====================
    // 功能: 更新显示内容(在loop中调用)
    // 参数: data - 系统数据
    void update(const SystemData& data);
    
    // ==================== 显示主页面 ====================
    void showMainPage(const SystemData& data);
    
    // ==================== 显示喂食时间页面 ====================
    void showFeedTimesPage(const SystemData& data);
    
    // ==================== 显示状态页面 ====================
    void showStatusPage(const SystemData& data);
    
    // ==================== 显示报警页面 ====================
    void showAlarmPage(const SystemData& data);
    
    // ==================== 显示鱼食信息页面 ====================
    void showFoodInfoPage(const SystemData& data);
    
    // ==================== 显示设置模式页面 ====================
    void showSettingsPage(const SystemData& data);
    
    // ==================== 串口输出调试信息 ====================
    void outputToSerial(const SystemData& data);
    
    // ==================== 切换页面 ====================
    void nextPage();
    void setPage(DisplayPage page);
    
    // ==================== 获取当前页面 ====================
    DisplayPage getCurrentPage() const { return currentPage; }
    bool isReady() const { return isInitialized; }
    
    // ==================== 强制刷新 ====================
    void forceRefresh() { needRefresh = true; }
    
    // ==================== 调试输出函数 ====================
    void printDebugInfo();
    
private:
    // ==================== 辅助函数 ====================
    void printCentered(const String& text, int y);
    void printStatusIcon(SystemState state);
    String getStateString(SystemState state);
};

#endif // DISPLAY_H
