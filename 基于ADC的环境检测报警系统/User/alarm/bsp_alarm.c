/**
 * @file    bsp_alarm.c
 * @brief   双重报警系统驱动模块 - 实现文件
 * @author  环境检测报警系统开发团队
 * @date    2025-01-15
 * @version v1.0.0
 */

/* 包含文件 */
#include "alarm/bsp_alarm.h"
#include "systick/bsp_systick.h"

/* 私有宏定义 */
#define KEY_DEBOUNCE_TIME       50      // 按键消抖时间 (ms)
#define KEY_LONG_PRESS_TIME     2000    // 长按时间 (ms)
#define BEEP_TOGGLE_INTERVAL    500     // 蜂鸣器切换间隔 (ms)
#define LED_BLINK_INTERVAL      1000    // LED闪烁间隔 (ms)

/* 私有类型定义 */
typedef struct {
    uint32_t lastBeepToggle;    // 上次蜂鸣器切换时间
    uint32_t lastLEDToggle;     // 上次LED切换时间
    bool beepState;             // 蜂鸣器当前状态
    bool ledState;              // LED当前状态
} Alarm_Private_t;

/* 私有变量 */
static Alarm_Private_t s_alarmPrivate = {0};

/* 全局变量定义 */
Alarm_Config_t g_alarmConfig = {
    .tempThreshold = ALARM_TEMP_THRESHOLD,
    .humiThreshold = ALARM_HUMI_THRESHOLD,
    .gasThreshold = ALARM_GAS_THRESHOLD,
    .lightThreshold = ALARM_LIGHT_THRESHOLD,
    .triggerDelay = ALARM_TRIGGER_DELAY,
    .releaseDelay = ALARM_RELEASE_DELAY,
    .beepInterval = ALARM_BEEP_INTERVAL,
    .enableBeep = true,
    .enableLED = true
};

Alarm_Status_t g_alarmStatus = {
    .mode = ALARM_MODE_WORKING,
    .state = ALARM_STATE_NORMAL,
    .alarmTypes = ALARM_TYPE_NONE,
    .triggerTime = 0,
    .lastUpdateTime = 0,
    .isBeepActive = false,
    .isLEDActive = false,
    .alarmCount = 0,
    .keyPressTime = 0,
    .keyState = KEY_RELEASED
};

/* 私有函数声明 */
static void Alarm_GPIO_Config(void);
static void Alarm_UpdateIndicators(void);
static void Alarm_ProcessKeyEvent(void);
static bool Alarm_CheckThreshold(uint16_t value, uint16_t threshold, bool isHighTrigger);
static void Alarm_SetIndicators(bool beepState, bool ledRedState, bool ledBlueState);

/* 公共函数实现 */

/**
 * @brief 初始化报警系统
 * @param config 报警配置参数
 * @retval None
 */
void Alarm_Init(const Alarm_Config_t* config)
{
    // 配置GPIO
    Alarm_GPIO_Config();
    
    // 设置配置参数
    if (config != NULL) {
        g_alarmConfig = *config;
    }
    
    // 初始化状态
    g_alarmStatus.mode = ALARM_MODE_WORKING;
    g_alarmStatus.state = ALARM_STATE_NORMAL;
    g_alarmStatus.alarmTypes = ALARM_TYPE_NONE;
    g_alarmStatus.lastUpdateTime = SysTick_GetTick();
    
    // 初始化私有变量
    s_alarmPrivate.lastBeepToggle = 0;
    s_alarmPrivate.lastLEDToggle = 0;
    s_alarmPrivate.beepState = false;
    s_alarmPrivate.ledState = false;
    
    // 设置初始指示状态
    Alarm_SetIndicators(false, false, true);  // 蜂鸣器关闭，红灯关闭，蓝灯开启（工作模式）
}

/**
 * @brief 去初始化报警系统
 * @param None
 * @retval None
 */
void Alarm_DeInit(void)
{
    // 关闭所有指示器
    Alarm_SetIndicators(false, false, false);
    
    // 重置状态
    g_alarmStatus.state = ALARM_STATE_NORMAL;
    g_alarmStatus.alarmTypes = ALARM_TYPE_NONE;
    g_alarmStatus.isBeepActive = false;
    g_alarmStatus.isLEDActive = false;
}

/**
 * @brief 设置报警系统工作模式
 * @param mode 工作模式
 * @retval None
 */
void Alarm_SetMode(Alarm_Mode_t mode)
{
    g_alarmStatus.mode = mode;
    
    // 根据模式设置蓝色LED状态
    if (mode == ALARM_MODE_WORKING) {
        // 工作模式：蓝灯常亮
        Alarm_LED_Control(ALARM_LED_BLUE_PORT, ALARM_LED_BLUE_PIN, true, LED_LOW_TRIGGER);
    } else {
        // 测试模式：蓝灯关闭
        Alarm_LED_Control(ALARM_LED_BLUE_PORT, ALARM_LED_BLUE_PIN, false, LED_LOW_TRIGGER);
    }
}

/**
 * @brief 获取当前工作模式
 * @param None
 * @retval Alarm_Mode_t 当前工作模式
 */
Alarm_Mode_t Alarm_GetMode(void)
{
    return g_alarmStatus.mode;
}

/**
 * @brief 切换工作模式
 * @param None
 * @retval None
 */
void Alarm_ToggleMode(void)
{
    if (g_alarmStatus.mode == ALARM_MODE_WORKING) {
        Alarm_SetMode(ALARM_MODE_TESTING);
    } else {
        Alarm_SetMode(ALARM_MODE_WORKING);
    }
}

/**
 * @brief 更新传感器数据并检查报警条件
 * @param sensorData 传感器数据
 * @retval None
 */
void Alarm_UpdateSensorData(const Sensor_Data_t* sensorData)
{
    if (sensorData == NULL || !sensorData->isDataValid) {
        return;
    }
    
    uint32_t currentTime = SysTick_GetTick();
    uint32_t newAlarmTypes = ALARM_TYPE_NONE;
    
    // 检查温度报警
    if (Alarm_CheckThreshold(sensorData->temperature, g_alarmConfig.tempThreshold, true)) {
        newAlarmTypes |= ALARM_TYPE_TEMPERATURE;
    }
    
    // 检查湿度报警
    if (Alarm_CheckThreshold(sensorData->humidity, g_alarmConfig.humiThreshold, true)) {
        newAlarmTypes |= ALARM_TYPE_HUMIDITY;
    }
    
    // 检查气体浓度报警
    if (Alarm_CheckThreshold(sensorData->gasConcentration, g_alarmConfig.gasThreshold, true)) {
        newAlarmTypes |= ALARM_TYPE_GAS;
    }
    
    // 检查光照强度报警（低光照报警）
    if (Alarm_CheckThreshold(sensorData->lightIntensity, g_alarmConfig.lightThreshold, false)) {
        newAlarmTypes |= ALARM_TYPE_LIGHT;
    }
    
    // 更新报警状态
    if (newAlarmTypes != ALARM_TYPE_NONE) {
        // 有新的报警条件
        if (g_alarmStatus.alarmTypes == ALARM_TYPE_NONE) {
            // 从无报警状态转为有报警状态
            g_alarmStatus.triggerTime = currentTime;
        }
        g_alarmStatus.alarmTypes = newAlarmTypes;
        
        // 根据报警类型设置报警级别
        if (newAlarmTypes & (ALARM_TYPE_GAS | ALARM_TYPE_TEMPERATURE)) {
            g_alarmStatus.state = ALARM_STATE_CRITICAL;
        } else {
            g_alarmStatus.state = ALARM_STATE_WARNING;
        }
        
        // 触发报警指示
        Alarm_Trigger((Alarm_Type_t)newAlarmTypes);
    } else {
        // 无报警条件
        if (g_alarmStatus.mode == ALARM_MODE_TESTING) {
            // 测试模式：自动解除报警
            Alarm_ReleaseAll();
        }
        // 工作模式：需要按键解除报警
    }
    
    g_alarmStatus.lastUpdateTime = currentTime;
}

/**
 * @brief 触发指定类型的报警
 * @param alarmType 报警类型
 * @retval None
 */
void Alarm_Trigger(Alarm_Type_t alarmType)
{
    g_alarmStatus.alarmTypes |= alarmType;
    g_alarmStatus.alarmCount++;
    
    // 设置报警状态
    if (alarmType & (ALARM_TYPE_GAS | ALARM_TYPE_TEMPERATURE)) {
        g_alarmStatus.state = ALARM_STATE_CRITICAL;
    } else if (g_alarmStatus.state == ALARM_STATE_NORMAL) {
        g_alarmStatus.state = ALARM_STATE_WARNING;
    }
    
    // 激活指示器
    g_alarmStatus.isBeepActive = g_alarmConfig.enableBeep;
    g_alarmStatus.isLEDActive = g_alarmConfig.enableLED;
}

/**
 * @brief 解除指定类型的报警
 * @param alarmType 报警类型
 * @retval None
 */
void Alarm_Release(Alarm_Type_t alarmType)
{
    g_alarmStatus.alarmTypes &= ~alarmType;
    
    // 如果没有其他报警，则设置为正常状态
    if (g_alarmStatus.alarmTypes == ALARM_TYPE_NONE) {
        g_alarmStatus.state = ALARM_STATE_NORMAL;
        g_alarmStatus.isBeepActive = false;
        g_alarmStatus.isLEDActive = false;
        
        // 关闭报警指示
        Alarm_SetIndicators(false, false, (g_alarmStatus.mode == ALARM_MODE_WORKING));
    }
}

/**
 * @brief 解除所有报警
 * @param None
 * @retval None
 */
void Alarm_ReleaseAll(void)
{
    g_alarmStatus.alarmTypes = ALARM_TYPE_NONE;
    g_alarmStatus.state = ALARM_STATE_NORMAL;
    g_alarmStatus.isBeepActive = false;
    g_alarmStatus.isLEDActive = false;
    
    // 关闭报警指示，保持模式指示
    Alarm_SetIndicators(false, false, (g_alarmStatus.mode == ALARM_MODE_WORKING));
}

/**
 * @brief 获取当前报警状态
 * @param None
 * @retval Alarm_State_t 当前报警状态
 */
Alarm_State_t Alarm_GetState(void)
{
    return g_alarmStatus.state;
}

/**
 * @brief 获取当前报警类型
 * @param None
 * @retval uint32_t 当前报警类型（位掩码）
 */
uint32_t Alarm_GetTypes(void)
{
    return g_alarmStatus.alarmTypes;
}

/**
 * @brief 检查是否有指定类型的报警
 * @param alarmType 报警类型
 * @retval bool true-有报警，false-无报警
 */
bool Alarm_HasType(Alarm_Type_t alarmType)
{
    return (g_alarmStatus.alarmTypes & alarmType) != 0;
}

/**
 * @brief 按键扫描和处理
 * @param None
 * @retval None
 */
void Alarm_KeyScan(void)
{
    static uint32_t lastKeyTime = 0;
    uint32_t currentTime = SysTick_GetTick();
    bool keyPressed = Alarm_KEY_Read(ALARM_KEY_PORT, ALARM_KEY_PIN);
    
    // 按键消抖
    if ((currentTime - lastKeyTime) < KEY_DEBOUNCE_TIME) {
        return;
    }
    
    // 检测按键状态变化
    if (keyPressed && g_alarmStatus.keyState == KEY_RELEASED) {
        // 按键按下
        g_alarmStatus.keyState = KEY_PRESSED;
        g_alarmStatus.keyPressTime = currentTime;
        lastKeyTime = currentTime;
    } else if (!keyPressed && g_alarmStatus.keyState != KEY_RELEASED) {
        // 按键释放
        uint32_t pressDuration = currentTime - g_alarmStatus.keyPressTime;
        
        if (pressDuration >= KEY_LONG_PRESS_TIME) {
            // 长按释放：解除报警（仅在工作模式下）
            if (g_alarmStatus.mode == ALARM_MODE_WORKING && 
                g_alarmStatus.state != ALARM_STATE_NORMAL) {
                Alarm_ReleaseAll();
            }
        } else {
            // 短按释放：切换工作模式
            Alarm_ToggleMode();
        }
        
        g_alarmStatus.keyState = KEY_RELEASED;
        lastKeyTime = currentTime;
    } else if (keyPressed && g_alarmStatus.keyState == KEY_PRESSED) {
        // 检查是否达到长按时间
        uint32_t pressDuration = currentTime - g_alarmStatus.keyPressTime;
        if (pressDuration >= KEY_LONG_PRESS_TIME) {
            g_alarmStatus.keyState = KEY_LONG_PRESSED;
        }
    }
}

/**
 * @brief 报警系统任务处理
 * @param None
 * @retval None
 */
void Alarm_Task(void)
{
    // 按键扫描
    Alarm_KeyScan();
    
    // 更新指示器
    Alarm_UpdateIndicators();
}

/**
 * @brief 设置报警配置
 * @param config 报警配置参数
 * @retval None
 */
void Alarm_SetConfig(const Alarm_Config_t* config)
{
    if (config != NULL) {
        g_alarmConfig = *config;
    }
}

/**
 * @brief 获取报警配置
 * @param None
 * @retval const Alarm_Config_t* 报警配置参数
 */
const Alarm_Config_t* Alarm_GetConfig(void)
{
    return &g_alarmConfig;
}

/**
 * @brief 获取报警状态信息
 * @param None
 * @retval const Alarm_Status_t* 报警状态信息
 */
const Alarm_Status_t* Alarm_GetStatus(void)
{
    return &g_alarmStatus;
}

/**
 * @brief 重置报警统计信息
 * @param None
 * @retval None
 */
void Alarm_ResetStatistics(void)
{
    g_alarmStatus.alarmCount = 0;
}

/**
 * @brief LED控制函数
 * @param port GPIO端口
 * @param pin GPIO引脚
 * @param state LED状态（开/关）
 * @param triggerLevel 触发电平
 * @retval None
 */
void Alarm_LED_Control(GPIO_TypeDef* port, uint16_t pin, bool state, LED_TriggerLevel_t triggerLevel)
{
    if (state) {
        if (triggerLevel == LED_HIGH_TRIGGER) {
            GPIO_SetBits(port, pin);
        } else {
            GPIO_ResetBits(port, pin);
        }
    } else {
        if (triggerLevel == LED_HIGH_TRIGGER) {
            GPIO_ResetBits(port, pin);
        } else {
            GPIO_SetBits(port, pin);
        }
    }
}

/**
 * @brief 蜂鸣器控制函数
 * @param port GPIO端口
 * @param pin GPIO引脚
 * @param state 蜂鸣器状态（开/关）
 * @param triggerLevel 触发电平
 * @retval None
 */
void Alarm_BEEP_Control(GPIO_TypeDef* port, uint16_t pin, bool state, BEEP_TriggerLevel_t triggerLevel)
{
    if (state) {
        if (triggerLevel == BEEP_HIGH_TRIGGER) {
            GPIO_SetBits(port, pin);
        } else {
            GPIO_ResetBits(port, pin);
        }
    } else {
        if (triggerLevel == BEEP_HIGH_TRIGGER) {
            GPIO_ResetBits(port, pin);
        } else {
            GPIO_SetBits(port, pin);
        }
    }
}

/**
 * @brief 读取按键状态
 * @param port GPIO端口
 * @param pin GPIO引脚
 * @retval bool 按键状态（按下/释放）
 */
bool Alarm_KEY_Read(GPIO_TypeDef* port, uint16_t pin)
{
    return (GPIO_ReadInputDataBit(port, pin) == Bit_SET);
}

/**
 * @brief 报警系统自检
 * @param None
 * @retval bool true-自检通过，false-自检失败
 */
bool Alarm_SelfTest(void)
{
    // 测试LED
    Alarm_LED_Control(ALARM_LED_RED_PORT, ALARM_LED_RED_PIN, true, LED_LOW_TRIGGER);
    SysTick_Delay_ms(100);
    Alarm_LED_Control(ALARM_LED_RED_PORT, ALARM_LED_RED_PIN, false, LED_LOW_TRIGGER);
    
    Alarm_LED_Control(ALARM_LED_BLUE_PORT, ALARM_LED_BLUE_PIN, true, LED_LOW_TRIGGER);
    SysTick_Delay_ms(100);
    Alarm_LED_Control(ALARM_LED_BLUE_PORT, ALARM_LED_BLUE_PIN, false, LED_LOW_TRIGGER);
    
    // 测试蜂鸣器
    Alarm_BEEP_Control(ALARM_BEEP_PORT, ALARM_BEEP_PIN, true, BEEP_HIGH_TRIGGER);
    SysTick_Delay_ms(100);
    Alarm_BEEP_Control(ALARM_BEEP_PORT, ALARM_BEEP_PIN, false, BEEP_HIGH_TRIGGER);
    
    // 恢复正常状态
    Alarm_SetIndicators(false, false, (g_alarmStatus.mode == ALARM_MODE_WORKING));
    
    return true;
}

/**
 * @brief 获取报警系统版本信息
 * @param None
 * @retval const char* 版本字符串
 */
const char* Alarm_GetVersion(void)
{
    return ALARM_VERSION;
}

/* 私有函数实现 */

/**
 * @brief 配置GPIO
 * @param None
 * @retval None
 */
static void Alarm_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 使能GPIO时钟
    RCC_APB2PeriphClockCmd(ALARM_LED_RED_CLK | ALARM_LED_BLUE_CLK | 
                          ALARM_BEEP_CLK | ALARM_KEY_CLK, ENABLE);
    
    // 配置LED GPIO（推挽输出）
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    
    // 红色LED
    GPIO_InitStructure.GPIO_Pin = ALARM_LED_RED_PIN;
    GPIO_Init(ALARM_LED_RED_PORT, &GPIO_InitStructure);
    
    // 蓝色LED
    GPIO_InitStructure.GPIO_Pin = ALARM_LED_BLUE_PIN;
    GPIO_Init(ALARM_LED_BLUE_PORT, &GPIO_InitStructure);
    
    // 蜂鸣器
    GPIO_InitStructure.GPIO_Pin = ALARM_BEEP_PIN;
    GPIO_Init(ALARM_BEEP_PORT, &GPIO_InitStructure);
    
    // 配置按键GPIO（浮空输入）
    GPIO_InitStructure.GPIO_Pin = ALARM_KEY_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(ALARM_KEY_PORT, &GPIO_InitStructure);
}

/**
 * @brief 更新指示器状态
 * @param None
 * @retval None
 */
static void Alarm_UpdateIndicators(void)
{
    uint32_t currentTime = SysTick_GetTick();
    
    if (g_alarmStatus.state != ALARM_STATE_NORMAL) {
        // 有报警时的指示器控制
        
        // 蜂鸣器控制（间歇响）
        if (g_alarmStatus.isBeepActive && g_alarmConfig.enableBeep) {
            if ((currentTime - s_alarmPrivate.lastBeepToggle) >= g_alarmConfig.beepInterval) {
                s_alarmPrivate.beepState = !s_alarmPrivate.beepState;
                Alarm_BEEP_Control(ALARM_BEEP_PORT, ALARM_BEEP_PIN, 
                                 s_alarmPrivate.beepState, BEEP_HIGH_TRIGGER);
                s_alarmPrivate.lastBeepToggle = currentTime;
            }
        }
        
        // LED控制
        if (g_alarmStatus.isLEDActive && g_alarmConfig.enableLED) {
            if (g_alarmStatus.state == ALARM_STATE_CRITICAL) {
                // 严重报警：红灯常亮
                Alarm_LED_Control(ALARM_LED_RED_PORT, ALARM_LED_RED_PIN, true, LED_LOW_TRIGGER);
            } else {
                // 警告报警：红灯闪烁
                if ((currentTime - s_alarmPrivate.lastLEDToggle) >= LED_BLINK_INTERVAL) {
                    s_alarmPrivate.ledState = !s_alarmPrivate.ledState;
                    Alarm_LED_Control(ALARM_LED_RED_PORT, ALARM_LED_RED_PIN, 
                                    s_alarmPrivate.ledState, LED_LOW_TRIGGER);
                    s_alarmPrivate.lastLEDToggle = currentTime;
                }
            }
        }
    }
}

/**
 * @brief 检查阈值
 * @param value 当前值
 * @param threshold 阈值
 * @param isHighTrigger 是否为高电平触发
 * @retval bool true-超过阈值，false-未超过阈值
 */
static bool Alarm_CheckThreshold(uint16_t value, uint16_t threshold, bool isHighTrigger)
{
    if (isHighTrigger) {
        return (value > threshold);
    } else {
        return (value < threshold);
    }
}

/**
 * @brief 设置指示器状态
 * @param beepState 蜂鸣器状态
 * @param ledRedState 红色LED状态
 * @param ledBlueState 蓝色LED状态
 * @retval None
 */
static void Alarm_SetIndicators(bool beepState, bool ledRedState, bool ledBlueState)
{
    Alarm_BEEP_Control(ALARM_BEEP_PORT, ALARM_BEEP_PIN, beepState, BEEP_HIGH_TRIGGER);
    Alarm_LED_Control(ALARM_LED_RED_PORT, ALARM_LED_RED_PIN, ledRedState, LED_LOW_TRIGGER);
    Alarm_LED_Control(ALARM_LED_BLUE_PORT, ALARM_LED_BLUE_PIN, ledBlueState, LED_LOW_TRIGGER);
    
    s_alarmPrivate.beepState = beepState;
    s_alarmPrivate.ledState = ledRedState;
}

/*****************************END OF FILE***************************************/