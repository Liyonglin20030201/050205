
#ifndef FEEDER_H
#define FEEDER_H

#include <Servo.h>
#include <Arduino.h>
#include <EEPROM.h>
#include "config.h"

// ==================== 投喂器状态枚举 ====================
enum class FeederState {
    IDLE,           // 空闲状态
    FEEDING,        // 正在投喂
    RETURNING,      // 正在返回初始位置
    BLOCKED,        // 卡住状态
    ERROR           // 错误状态
};

// ==================== 舵机投喂器类 ====================
// 功能说明:
// - 控制舵机进行投喂动作
// - 防止空投(无鱼食或电机卡住检测)
// - 防重复投喂
// - 手动投喂支持
// - 鱼食余量管理和保存
// =====================================================

class Feeder {
private:
    Servo servo;              // 舵机对象
    FeederState currentState; // 当前状态
    bool isInitialized;       // 初始化标志
    
    int currentAngle;         // 当前舵机角度
    int targetAngle;          // 目标角度
    
    unsigned long feedStartTime;    // 投喂开始时间
    unsigned long lastFeedTime;     // 上次投喂时间
    int feedAttempts;               // 当前投喂尝试次数
    
    // 状态机变量
    unsigned long stateStartTime;   // 状态开始时间
    
    // ========== 鱼食余量管理 ==========
    int foodRemaining;         // 当前鱼食余量 (份数)
    int foodCapacity;          // 鱼食总容量 (份数)
    int foodPerFeed;           // 每次投喂消耗的份数
    int foodLowThreshold;      // 低余量阈值
    int foodEmptyThreshold;    // 空余量阈值
    
    bool foodConfigLoaded;     // 配置是否已从EEPROM加载
    
public:
    // ==================== 构造函数 ====================
    Feeder();
    
    // ==================== 析构函数 ====================
    ~Feeder();
    
    // ==================== 初始化函数 ====================
    // 功能: 初始化舵机和鱼食配置
    // 返回值: true=初始化成功
    bool begin();
    
    // ==================== EEPROM相关函数 ====================
    // 功能: 从EEPROM加载鱼食配置
    void loadFoodConfig();
    
    // 功能: 保存鱼食配置到EEPROM
    void saveFoodConfig();
    
    // 功能: 检查EEPROM中是否有有效的鱼食配置
    bool hasValidFoodConfig();
    
    // ==================== 开始投喂函数 ====================
    // 功能: 执行一次投喂动作(检查鱼食余量)
    // 返回值: true=开始投喂成功, false=正在投喂或无鱼食
    bool startFeeding();
    
    // ==================== 强制投喂函数 ====================
    // 功能: 安全手动投喂(检查鱼食余量和时间间隔)
    // 返回值: true=投喂成功, false=被拒绝(正在投喂/时间间隔不够/无鱼食)
    bool forceFeed();
    
    // ==================== 更新状态函数 ====================
    // 功能: 在loop中调用，更新投喂器状态机
    void update();
    
    // ==================== 重置函数 ====================
    // 功能: 重置投喂器到初始状态
    void reset();
    
    // ==================== 检查卡住函数 ====================
    // 功能: 检测舵机是否卡住(简化版，通过超时检测)
    // 返回值: true=检测到卡住
    bool isBlocked();
    
    // ==================== 检查是否可以投喂 ====================
    // 功能: 检查是否满足投喂条件(防重复)
    // 返回值: true=可以投喂
    bool canFeed();
    
    // ==================== 鱼食余量检查 ====================
    // 功能: 检查是否有足够鱼食
    // 返回值: true=有足够鱼食
    bool hasEnoughFood();
    
    // 功能: 检查是否鱼食为空
    // 返回值: true=鱼食为空
    bool isFoodEmpty();
    
    // 功能: 检查是否鱼余量低
    // 返回值: true=鱼食余量低
    bool isFoodLow();
    
    // ==================== 消耗鱼食 ====================
    // 功能: 消耗指定份数的鱼食
    // 参数: amount - 要消耗的份数(默认使用foodPerFeed)
    void consumeFood(int amount = -1);
    
    // ==================== 补充鱼食 ====================
    // 功能: 补充鱼食到满容量
    void refillFood();
    
    // 功能: 设置鱼食余量为指定值
    // 参数: amount - 鱼食份数
    void setFoodRemaining(int amount);
    
    // ==================== 配置鱼食参数 ====================
    // 功能: 设置鱼食总容量
    void setFoodCapacity(int capacity);
    
    // 功能: 设置每次投喂消耗份数
    void setFoodPerFeed(int perFeed);
    
    // 功能: 设置低余量阈值
    void setFoodLowThreshold(int threshold);
    
    // ==================== 获取鱼食信息 ====================
    int getFoodRemaining() const { return foodRemaining; }
    int getFoodCapacity() const { return foodCapacity; }
    int getFoodPerFeed() const { return foodPerFeed; }
    int getFoodLowThreshold() const { return foodLowThreshold; }
    
    // 功能: 获取鱼食百分比
    int getFoodPercent() const;
    
    // ==================== 获取当前状态 ====================
    FeederState getState() const { return currentState; }
    bool isFeeding() const { return currentState != FeederState::IDLE; }
    bool isReady() const { return isInitialized; }
    int getFeedAttempts() const { return feedAttempts; }
    unsigned long getLastFeedTime() const { return lastFeedTime; }
    
    // ==================== 调试输出函数 ====================
    void printDebugInfo();
    
private:
    // ==================== 内部状态处理函数 ====================
    void handleIdleState();
    void handleFeedingState();
    void handleReturningState();
    void handleBlockedState();
    
    // ==================== 设置舵机角度 ====================
    void setServoAngle(int angle);
    
    // ==================== 状态转换 ====================
    void changeState(FeederState newState);
    
    // ==================== 辅助函数 ====================
    // 功能: 从两个字节组合成整数
    int bytesToInt(byte lowByte, byte highByte);
    
    // 功能: 将整数拆分为两个字节
    void intToBytes(int value, byte& lowByte, byte& highByte);
};

#endif // FEEDER_H
