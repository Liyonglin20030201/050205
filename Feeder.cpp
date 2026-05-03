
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
    
    // 初始化鱼食相关变量
    foodRemaining = DEFAULT_FOOD_CAPACITY;
    foodCapacity = DEFAULT_FOOD_CAPACITY;
    foodPerFeed = FOOD_PER_FEED;
    foodLowThreshold = FOOD_LOW_THRESHOLD;
    foodEmptyThreshold = FOOD_EMPTY_THRESHOLD;
    foodConfigLoaded = false;
}

// ==================== 析构函数 ====================
Feeder::~Feeder() {
    if (servo.attached()) {
        servo.detach();
    }
}

// ==================== 辅助函数: 字节转整数 ====================
int Feeder::bytesToInt(byte lowByte, byte highByte) {
    return (int)((highByte << 8) | lowByte);
}

// ==================== 辅助函数: 整数转字节 ====================
void Feeder::intToBytes(int value, byte& lowByte, byte& highByte) {
    lowByte = (byte)(value & 0xFF);
    highByte = (byte)((value >> 8) & 0xFF);
}

// ==================== 检查EEPROM中是否有有效的鱼食配置 ====================
bool Feeder::hasValidFoodConfig() {
#if ENABLE_EEPROM_SAVE
    // 检查魔数是否存在
    byte magic = EEPROM.read(EEPROM_ADDR_MAGIC);
    return (magic == EEPROM_MAGIC_NUMBER);
#else
    return false;
#endif
}

// ==================== 从EEPROM加载鱼食配置 ====================
void Feeder::loadFoodConfig() {
#if ENABLE_EEPROM_SAVE
    DEBUG_PRINTLN("[投喂器] 从EEPROM加载鱼食配置...");
    
    if (hasValidFoodConfig()) {
        // 读取鱼食余量 (2字节)
        byte remainLow = EEPROM.read(EEPROM_ADDR_FOOD_REMAIN_LOW);
        byte remainHigh = EEPROM.read(EEPROM_ADDR_FOOD_REMAIN_HIGH);
        foodRemaining = bytesToInt(remainLow, remainHigh);
        
        // 读取鱼食容量 (2字节)
        byte capLow = EEPROM.read(EEPROM_ADDR_FOOD_CAPACITY_LOW);
        byte capHigh = EEPROM.read(EEPROM_ADDR_FOOD_CAPACITY_HIGH);
        foodCapacity = bytesToInt(capLow, capHigh);
        
        // 验证数据有效性
        if (foodCapacity <= 0) {
            foodCapacity = DEFAULT_FOOD_CAPACITY;
        }
        if (foodRemaining < 0) {
            foodRemaining = 0;
        }
        if (foodRemaining > foodCapacity) {
            foodRemaining = foodCapacity;
        }
        
        DEBUG_PRINT("[投喂器] 加载成功 - 剩余: ");
        DEBUG_PRINT(foodRemaining);
        DEBUG_PRINT("/");
        DEBUG_PRINT(foodCapacity);
        DEBUG_PRINTLN(" 份");
        
        foodConfigLoaded = true;
    } else {
        DEBUG_PRINTLN("[投喂器] EEPROM无有效配置，使用默认值");
        // 使用默认值
        foodRemaining = DEFAULT_FOOD_CAPACITY;
        foodCapacity = DEFAULT_FOOD_CAPACITY;
        foodPerFeed = FOOD_PER_FEED;
        foodLowThreshold = FOOD_LOW_THRESHOLD;
        
        // 保存默认配置
        saveFoodConfig();
    }
#else
    DEBUG_PRINTLN("[投喂器] EEPROM保存已禁用，使用默认值");
    foodRemaining = DEFAULT_FOOD_CAPACITY;
    foodCapacity = DEFAULT_FOOD_CAPACITY;
    foodPerFeed = FOOD_PER_FEED;
    foodLowThreshold = FOOD_LOW_THRESHOLD;
#endif
}

// ==================== 保存鱼食配置到EEPROM ====================
void Feeder::saveFoodConfig() {
#if ENABLE_EEPROM_SAVE && ENABLE_EEPROM_SAVE
    DEBUG_PRINTLN("[投喂器] 保存鱼食配置到EEPROM...");
    
    // 限制范围
    foodRemaining = constrain(foodRemaining, 0, foodCapacity);
    
    // 保存鱼食余量
    byte remainLow, remainHigh;
    intToBytes(foodRemaining, remainLow, remainHigh);
    EEPROM.write(EEPROM_ADDR_FOOD_REMAIN_LOW, remainLow);
    EEPROM.write(EEPROM_ADDR_FOOD_REMAIN_HIGH, remainHigh);
    
    // 保存鱼食容量
    byte capLow, capHigh;
    intToBytes(foodCapacity, capLow, capHigh);
    EEPROM.write(EEPROM_ADDR_FOOD_CAPACITY_LOW, capLow);
    EEPROM.write(EEPROM_ADDR_FOOD_CAPACITY_HIGH, capHigh);
    
    // 提交更改
    EEPROM.commit();
    
    DEBUG_PRINT("[投喂器] 保存成功 - 剩余: ");
    DEBUG_PRINT(foodRemaining);
    DEBUG_PRINT("/");
    DEBUG_PRINT(foodCapacity);
    DEBUG_PRINTLN(" 份");
#endif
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
    
    // 加载鱼食配置
    loadFoodConfig();
    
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
    DEBUG_PRINT("[投喂器] 鱼食容量: ");
    DEBUG_PRINT(foodCapacity);
    DEBUG_PRINTLN(" 份");
    DEBUG_PRINT("[投喂器] 当前余量: ");
    DEBUG_PRINT(foodRemaining);
    DEBUG_PRINTLN(" 份");
    DEBUG_PRINTLN("[投喂器] 初始化成功!");
    
    return true;
}

// ==================== 鱼食余量检查 ====================
bool Feeder::hasEnoughFood() {
    return (foodRemaining >= foodPerFeed);
}

bool Feeder::isFoodEmpty() {
    return (foodRemaining <= foodEmptyThreshold);
}

bool Feeder::isFoodLow() {
    return (foodRemaining <= foodLowThreshold && foodRemaining > foodEmptyThreshold);
}

// ==================== 获取鱼食百分比 ====================
int Feeder::getFoodPercent() const {
    if (foodCapacity <= 0) {
        return 0;
    }
    int percent = (foodRemaining * 100) / foodCapacity;
    return constrain(percent, 0, 100);
}

// ==================== 消耗鱼食 ====================
void Feeder::consumeFood(int amount) {
    int consumeAmount = (amount < 0) ? foodPerFeed : amount;
    
    if (foodRemaining >= consumeAmount) {
        foodRemaining -= consumeAmount;
        DEBUG_PRINT("[投喂器] 消耗鱼食: ");
        DEBUG_PRINT(consumeAmount);
        DEBUG_PRINT(" 份, 剩余: ");
        DEBUG_PRINT(foodRemaining);
        DEBUG_PRINT("/");
        DEBUG_PRINT(foodCapacity);
        DEBUG_PRINTLN(" 份");
        
        // 保存到EEPROM
        saveFoodConfig();
        
        // 检查鱼食状态
        if (isFoodEmpty()) {
            DEBUG_PRINTLN("[投喂器] 警告: 鱼食已空!");
        } else if (isFoodLow()) {
            DEBUG_PRINT("[投喂器] 警告: 鱼食余量低! 剩余: ");
            DEBUG_PRINT(foodRemaining);
            DEBUG_PRINTLN(" 份");
        }
    } else {
        DEBUG_PRINTLN("[投喂器] 鱼食不足，无法消耗!");
    }
}

// ==================== 补充鱼食 ====================
void Feeder::refillFood() {
    foodRemaining = foodCapacity;
    DEBUG_PRINT("[投喂器] 鱼食已补充! 当前: ");
    DEBUG_PRINT(foodRemaining);
    DEBUG_PRINT("/");
    DEBUG_PRINT(foodCapacity);
    DEBUG_PRINTLN(" 份");
    saveFoodConfig();
}

// ==================== 设置鱼食余量 ====================
void Feeder::setFoodRemaining(int amount) {
    foodRemaining = constrain(amount, 0, foodCapacity);
    DEBUG_PRINT("[投喂器] 鱼食余量已设置为: ");
    DEBUG_PRINT(foodRemaining);
    DEBUG_PRINTLN(" 份");
    saveFoodConfig();
}

// ==================== 配置鱼食参数 ====================
void Feeder::setFoodCapacity(int capacity) {
    if (capacity > 0) {
        foodCapacity = capacity;
        // 如果当前余量超过新容量，调整余量
        if (foodRemaining > foodCapacity) {
            foodRemaining = foodCapacity;
        }
        DEBUG_PRINT("[投喂器] 鱼食容量已设置为: ");
        DEBUG_PRINT(foodCapacity);
        DEBUG_PRINTLN(" 份");
        saveFoodConfig();
    }
}

void Feeder::setFoodPerFeed(int perFeed) {
    if (perFeed > 0) {
        foodPerFeed = perFeed;
        DEBUG_PRINT("[投喂器] 每次投喂量已设置为: ");
        DEBUG_PRINT(foodPerFeed);
        DEBUG_PRINTLN(" 份");
    }
}

void Feeder::setFoodLowThreshold(int threshold) {
    if (threshold >= 0) {
        foodLowThreshold = threshold;
        DEBUG_PRINT("[投喂器] 低余量阈值已设置为: ");
        DEBUG_PRINT(foodLowThreshold);
        DEBUG_PRINTLN(" 份");
    }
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
    
    // ========== 新增: 检查鱼食余量 ==========
    if (isFoodEmpty()) {
        DEBUG_PRINTLN("[投喂器] 鱼食已空，无法投喂! (空投报警)");
        // 这里不返回false，而是让系统状态检测来触发报警
        // 但实际不执行投喂动作
        return false;
    }
    
    if (!hasEnoughFood()) {
        DEBUG_PRINTLN("[投喂器] 鱼食不足，无法完成完整投喂!");
        // 可以选择投喂剩余的，或者完全不投
        // 这里选择不投，触发报警
        return false;
    }
    
    DEBUG_PRINT("[投喂器] 鱼食充足，开始投喂... 剩余: ");
    DEBUG_PRINT(foodRemaining);
    DEBUG_PRINTLN(" 份");
    
    // 开始投喂
    feedAttempts = 0;
    changeState(FeederState::FEEDING);
    
    return true;
}

// ==================== 强制投喂函数 ====================
bool Feeder::forceFeed() {
    if (!isInitialized) {
        DEBUG_PRINTLN("[投喂器] 未初始化，无法投喂!");
        return false;
    }
    
    // 检查是否正在投喂
    if (currentState != FeederState::IDLE) {
        DEBUG_PRINTLN("[投喂器] 正在投喂中，跳过手动投喂请求");
        return false;
    }
    
    // 检查是否可以投喂(防重复，30秒间隔)
    if (!canFeed()) {
        DEBUG_PRINT("[投喂器] 距离上次投喂时间太短，请等待 ");
        unsigned long remaining = FEED_INTERVAL - (millis() - lastFeedTime);
        DEBUG_PRINT(remaining / 1000);
        DEBUG_PRINTLN(" 秒后再试");
        return false;
    }
    
    // ========== 检查鱼食余量 ==========
    if (isFoodEmpty()) {
        DEBUG_PRINTLN("[投喂器] 鱼食已空，无法手动投喂! (请补充鱼食)");
        // 返回false，让主程序触发报警
        return false;
    }
    
    if (!hasEnoughFood()) {
        DEBUG_PRINTLN("[投喂器] 鱼食不足，无法完成完整投喂!");
        return false;
    }
    
    // 所有检查通过，执行投喂
    DEBUG_PRINT("[投喂器] 执行手动投喂... 剩余鱼食: ");
    DEBUG_PRINT(foodRemaining);
    DEBUG_PRINT(" 份，将消耗: ");
    DEBUG_PRINT(foodPerFeed);
    DEBUG_PRINTLN(" 份");
    
    feedAttempts = 0;
    changeState(FeederState::FEEDING);
    
    return true;
}

// ==================== 内部状态处理函数: 投喂完成 ====================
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
        // ========== 新增: 投喂完成后消耗鱼食 ==========
        // 只有在正常投喂(非错误)时才消耗
        if (feedAttempts < FEED_MAX_ATTEMPTS) {
            consumeFood();  // 消耗鱼食
        }
        
        // 投喂完成
        lastFeedTime = millis();
        DEBUG_PRINTLN("[投喂器] 投喂周期完成");
        changeState(FeederState::IDLE);
    }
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

// ==================== 其他未修改的函数保持不变 ====================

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

bool Feeder::isBlocked() {
    if (currentState == FeederState::FEEDING) {
        unsigned long elapsed = millis() - stateStartTime;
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

bool Feeder::canFeed() {
    unsigned long currentTime = millis();
    
    if (currentTime < lastFeedTime) {
        lastFeedTime = 0;
    }
    
    if (currentTime - lastFeedTime < FEED_INTERVAL) {
        return false;
    }
    
    return true;
}

void Feeder::handleIdleState() {
}

void Feeder::handleFeedingState() {
    unsigned long currentTime = millis();
    unsigned long elapsed = currentTime - stateStartTime;
    
    if (elapsed < 500) {
        if (currentAngle != FEED_ANGLE_END) {
            setServoAngle(FEED_ANGLE_END);
            DEBUG_PRINTLN("[投喂器] 舵机转动到投喂位置");
        }
        return;
    }
    
    if (elapsed < 500 + FEED_DURATION) {
        return;
    }
    
    DEBUG_PRINTLN("[投喂器] 投喂完成，返回初始位置");
    changeState(FeederState::RETURNING);
}

void Feeder::handleBlockedState() {
    feedAttempts++;
    
    DEBUG_PRINT("[投喂器] 投喂尝试 #");
    DEBUG_PRINTLN(feedAttempts);
    
    if (feedAttempts >= FEED_MAX_ATTEMPTS) {
        DEBUG_PRINTLN("[投喂器] 超过最大尝试次数，进入错误状态");
        currentState = FeederState::ERROR;
        return;
    }
    
    reset();
    changeState(FeederState::FEEDING);
}

void Feeder::setServoAngle(int angle) {
    angle = constrain(angle, 0, 180);
    
    if (servo.attached()) {
        servo.write(angle);
        currentAngle = angle;
    }
}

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
    
    // ========== 新增: 鱼食信息 ==========
    DEBUG_PRINTLN("");
    DEBUG_PRINTLN("--- 鱼食信息 ---");
    DEBUG_PRINT("当前余量: ");
    DEBUG_PRINT(foodRemaining);
    DEBUG_PRINT(" 份 (");
    DEBUG_PRINT(getFoodPercent());
    DEBUG_PRINTLN("%)");
    DEBUG_PRINT("总容量: ");
    DEBUG_PRINT(foodCapacity);
    DEBUG_PRINTLN(" 份");
    DEBUG_PRINT("每次投喂: ");
    DEBUG_PRINT(foodPerFeed);
    DEBUG_PRINTLN(" 份");
    DEBUG_PRINT("低余量阈值: ");
    DEBUG_PRINT(foodLowThreshold);
    DEBUG_PRINTLN(" 份");
    DEBUG_PRINT("鱼食状态: ");
    if (isFoodEmpty()) {
        DEBUG_PRINTLN("已空");
    } else if (isFoodLow()) {
        DEBUG_PRINTLN("余量低");
    } else if (hasEnoughFood()) {
        DEBUG_PRINTLN("充足");
    } else {
        DEBUG_PRINTLN("不足");
    }
    
    DEBUG_PRINTLN("====================================");
}
