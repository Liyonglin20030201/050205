
#include "Feeder.h"

// ==================== 构造函数 ====================
Feeder::Feeder() {
    currentState = FeederState::IDLE;
    isInitialized = false;
    currentAngle = FEED_ANGLE_START;
    targetAngle = FEED_ANGLE_START;
    feedStartTime = 0;
    lastFeedTime = 0;
    feedAttempts = 0;
    stateStartTime = 0;
}

// ==================== 析构函数 ====================
Feeder::~Feeder() {
    if (servo.attached()) {
        servo.detach();
    }
}

// ==================== 初始化函数 ====================
bool Feeder::begin() {
    DEBUG_PRINTLN("[投喂器] 开始初始化...");
    
    // 附加舵机引脚
    servo.attach(PIN_SERVO_FEEDER);
    
    if (!servo.attached()) {
        DEBUG_PRINTLN("[投喂器] 舵机附加失败!");
        isInitialized = false;
        return false;
    }
    
    // 设置到初始位置
    currentAngle = FEED_ANGLE_START;
    servo.write(currentAngle);
    
    isInitialized = true;
    currentState = FeederState::IDLE;
    
    DEBUG_PRINT("[投喂器] 使用引脚: ");
    DEBUG_PRINTLN(PIN_SERVO_FEEDER);
    DEBUG_PRINT("[投喂器] 初始角度: ");
    DEBUG_PRINT(FEED_ANGLE_START);
    DEBUG_PRINTLN("°");
    DEBUG_PRINT("[投喂器] 投喂角度: ");
    DEBUG_PRINT(FEED_ANGLE_END);
    DEBUG_PRINTLN("°");
    DEBUG_PRINT("[投喂器] 投喂持续时间: ");
    DEBUG_PRINT(FEED_DURATION);
    DEBUG_PRINTLN(" ms");
    DEBUG_PRINTLN("[投喂器] 初始化成功!");
    
    return true;
}

// ==================== 开始投喂函数 ====================
bool Feeder::startFeeding() {
    if (!isInitialized) {
        DEBUG_PRINTLN("[投喂器] 未初始化，无法投喂!");
        return false;
    }
    
    // 检查是否正在投喂
    if (currentState != FeederState::IDLE) {
        DEBUG_PRINTLN("[投喂器] 正在投喂中，跳过此次请求");
        return false;
    }
    
    // 检查是否可以投喂(防重复)
    if (!canFeed()) {
        DEBUG_PRINTLN("[投喂器] 距离上次投喂时间太短，跳过");
        return false;
    }
    
    // 开始投喂
    feedAttempts = 0;
    DEBUG_PRINTLN("[投喂器] 开始投喂...");
    changeState(FeederState::FEEDING);
    
    return true;
}

// ==================== 强制投喂函数 ====================
void Feeder::forceFeed() {
    if (!isInitialized) {
        DEBUG_PRINTLN("[投喂器] 未初始化，无法投喂!");
        return;
    }
    
    // 强制停止当前动作
    if (currentState != FeederState::IDLE) {
        reset();
    }
    
    DEBUG_PRINTLN("[投喂器] 执行强制投喂...");
    feedAttempts = 0;
    changeState(FeederState::FEEDING);
}

// ==================== 更新状态函数 ====================
void Feeder::update() {
    if (!isInitialized) {
        return;
    }
    
    // 根据当前状态处理
    switch (currentState) {
        case FeederState::IDLE:
            handleIdleState();
            break;
        case FeederState::FEEDING:
            handleFeedingState();
            break;
        case FeederState::RETURNING:
            handleReturningState();
            break;
        case FeederState::BLOCKED:
            handleBlockedState();
            break;
        case FeederState::ERROR:
            // 错误状态，保持不动
            break;
    }
}

// ==================== 重置函数 ====================
void Feeder::reset() {
    DEBUG_PRINTLN("[投喂器] 重置中...");
    
    // 返回初始位置
    if (servo.attached()) {
        servo.write(FEED_ANGLE_START);
        delay(500);  // 等待舵机到位
    }
    
    currentAngle = FEED_ANGLE_START;
    targetAngle = FEED_ANGLE_START;
    currentState = FeederState::IDLE;
    feedAttempts = 0;
    
    DEBUG_PRINTLN("[投喂器] 已重置");
}

// ==================== 检查卡住函数 ====================
bool Feeder::isBlocked() {
    // 简化版卡住检测: 通过超时判断
    // 实际应用中可以通过电流检测、位置反馈等更精确的方法
    
    // 如果投喂状态持续时间超过预期，认为可能卡住
    if (currentState == FeederState::FEEDING) {
        unsigned long elapsed = millis() - stateStartTime;
        // 预计时间: 舵机转动时间 + 投喂持续时间 + 余量
        unsigned long expectedTime = FEED_DURATION + 2000;
        
        if (elapsed > expectedTime * 2) {
            DEBUG_PRINT("[投喂器] 检测到可能卡住! 已用时: ");
            DEBUG_PRINT(elapsed);
            DEBUG_PRINTLN(" ms");
            return true;
        }
    }
    
    return false;
}

// ==================== 检查是否可以投喂 ====================
bool Feeder::canFeed() {
    // 检查是否在最小间隔内
    unsigned long currentTime = millis();
    
    // 处理millis()溢出的情况
    if (currentTime < lastFeedTime) {
        lastFeedTime = 0;  // 溢出，重置上次时间
    }
    
    if (currentTime - lastFeedTime < FEED_INTERVAL) {
        return false;
    }
    
    return true;
}

// ==================== 内部状态处理函数 ====================
void Feeder::handleIdleState() {
    // 空闲状态，什么都不做
}

void Feeder::handleFeedingState() {
    unsigned long currentTime = millis();
    unsigned long elapsed = currentTime - stateStartTime;
    
    // 第一阶段: 转动到投喂角度
    if (elapsed < 500) {
        if (currentAngle != FEED_ANGLE_END) {
            setServoAngle(FEED_ANGLE_END);
            DEBUG_PRINTLN("[投喂器] 舵机转动到投喂位置");
        }
        return;
    }
    
    // 第二阶段: 保持投喂位置一段时间
    if (elapsed < 500 + FEED_DURATION) {
        // 等待投喂完成
        return;
    }
    
    // 第三阶段: 返回初始位置
    DEBUG_PRINTLN("[投喂器] 投喂完成，返回初始位置");
    changeState(FeederState::RETURNING);
}

void Feeder::handleReturningState() {
    unsigned long currentTime = millis();
    unsigned long elapsed = currentTime - stateStartTime;
    
    // 转动到初始角度
    if (elapsed < 500) {
        if (currentAngle != FEED_ANGLE_START) {
            setServoAngle(FEED_ANGLE_START);
            DEBUG_PRINTLN("[投喂器] 舵机返回初始位置");
        }
        return;
    }
    
    // 等待到位并完成
    if (elapsed >= 1000) {
        // 投喂完成
        lastFeedTime = millis();
        DEBUG_PRINTLN("[投喂器] 投喂周期完成");
        changeState(FeederState::IDLE);
    }
}

void Feeder::handleBlockedState() {
    feedAttempts++;
    
    DEBUG_PRINT("[投喂器] 投喂尝试 #");
    DEBUG_PRINTLN(feedAttempts);
    
    // 检查是否超过最大尝试次数
    if (feedAttempts >= FEED_MAX_ATTEMPTS) {
        DEBUG_PRINTLN("[投喂器] 超过最大尝试次数，进入错误状态");
        currentState = FeederState::ERROR;
        return;
    }
    
    // 重置并重新尝试
    reset();
    changeState(FeederState::FEEDING);
}

// ==================== 设置舵机角度 ====================
void Feeder::setServoAngle(int angle) {
    angle = constrain(angle, 0, 180);
    
    if (servo.attached()) {
        servo.write(angle);
        currentAngle = angle;
    }
}

// ==================== 状态转换 ====================
void Feeder::changeState(FeederState newState) {
    currentState = newState;
    stateStartTime = millis();
    
    DEBUG_PRINT("[投喂器] 状态改变: ");
    switch (newState) {
        case FeederState::IDLE:
            DEBUG_PRINTLN("IDLE");
            break;
        case FeederState::FEEDING:
            DEBUG_PRINTLN("FEEDING");
            break;
        case FeederState::RETURNING:
            DEBUG_PRINTLN("RETURNING");
            break;
        case FeederState::BLOCKED:
            DEBUG_PRINTLN("BLOCKED");
            break;
        case FeederState::ERROR:
            DEBUG_PRINTLN("ERROR");
            break;
    }
}

// ==================== 调试输出函数 ====================
void Feeder::printDebugInfo() {
    DEBUG_PRINTLN("========== 投喂器信息 ==========");
    DEBUG_PRINT("初始化状态: ");
    DEBUG_PRINTLN(isInitialized ? "已初始化" : "未初始化");
    DEBUG_PRINT("当前状态: ");
    switch (currentState) {
        case FeederState::IDLE:
            DEBUG_PRINTLN("IDLE (空闲)");
            break;
        case FeederState::FEEDING:
            DEBUG_PRINTLN("FEEDING (投喂中)");
            break;
        case FeederState::RETURNING:
            DEBUG_PRINTLN("RETURNING (返回中)");
            break;
        case FeederState::BLOCKED:
            DEBUG_PRINTLN("BLOCKED (卡住)");
            break;
        case FeederState::ERROR:
            DEBUG_PRINTLN("ERROR (错误)");
            break;
    }
    DEBUG_PRINT("当前角度: ");
    DEBUG_PRINT(currentAngle);
    DEBUG_PRINTLN("°");
    DEBUG_PRINT("投喂尝试次数: ");
    DEBUG_PRINTLN(feedAttempts);
    DEBUG_PRINT("最大尝试次数: ");
    DEBUG_PRINTLN(FEED_MAX_ATTEMPTS);
    DEBUG_PRINT("最小投喂间隔: ");
    DEBUG_PRINT(FEED_INTERVAL);
    DEBUG_PRINTLN(" ms");
    DEBUG_PRINTLN("====================================");
}
