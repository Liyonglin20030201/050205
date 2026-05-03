
#ifndef FEEDER_H
#define FEEDER_H

#include <Servo.h>
#include <Arduino.h>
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
    
public:
    // ==================== 构造函数 ====================
    Feeder();
    
    // ==================== 析构函数 ====================
    ~Feeder();
    
    // ==================== 初始化函数 ====================
    // 功能: 初始化舵机
    // 返回值: true=初始化成功
    bool begin();
    
    // ==================== 开始投喂函数 ====================
    // 功能: 执行一次投喂动作
    // 返回值: true=开始投喂成功, false=正在投喂或错误
    bool startFeeding();
    
    // ==================== 强制投喂函数 ====================
    // 功能: 忽略状态检查，强制投喂(用于手动投喂)
    void forceFeed();
    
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
    
    // ==================== 获取当前状态 ====================
    FeederState getState() const { return currentState; }
    bool isFeeding() const { return currentState != FeederState::IDLE; }
    bool isReady() const { return isInitialized; }
    int getFeedAttempts() const { return feedAttempts; }
    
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
};

#endif // FEEDER_H
