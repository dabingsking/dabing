/**
 * @file    bsp_alarm.h
 * @brief   双重报警系统驱动模块 - 提供工作模式和测试模式的报警控制
 * @author  环境检测报警系统开发团队
 * @date    2025-01-15
 * @version v1.0.0
 * @copyright Copyright (c) 2025
 * 
 * @history
 * v1.0.0 - 2025-01-15 - 初始版本，支持双重报警逻辑
 */

#ifndef __BSP_ALARM_H
#define __BSP_ALARM_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "stm32f10x.h"
#include "stdbool.h"

/* 宏定义 */
#define ALARM_VERSION           "1.0.0"

// LED报警指示灯配置
#define ALARM_LED_RED_PORT      GPIOA
#define ALARM_LED_RED_PIN       GPIO_Pin_1
#define ALARM_LED_RED_CLK       RCC_APB2Periph_GPIOA

#define ALARM_LED_BLUE_PORT     GPIOA
#define ALARM_LED_BLUE_PIN      GPIO_Pin_2
#define ALARM_LED_BLUE_CLK      RCC_APB2Periph_GPIOA

// 蜂鸣器配置
#define ALARM_BEEP_PORT         GPIOA
#define ALARM_BEEP_PIN          GPIO_Pin_6
#define ALARM_BEEP_CLK          RCC_APB2Periph_GPIOA

// 按键配置
#define ALARM_KEY_PORT          GPIOC
#define ALARM_KEY_PIN           GPIO_Pin_13
#define ALARM_KEY_CLK           RCC_APB2Periph_GPIOC

// 报警阈值配置
#define ALARM_TEMP_THRESHOLD    350     // 温度报警阈值 (35.0°C)
#define ALARM_HUMI_THRESHOLD    800     // 湿度报警阈值 (80.0%)
#define ALARM_GAS_THRESHOLD     500     // 气体浓度报警阈值
#define ALARM_LIGHT_THRESHOLD   200     // 光照强度报警阈值

// 报警延时配置
#define ALARM_TRIGGER_DELAY     3000    // 报警触发延时 (3秒)
#define ALARM_RELEASE_DELAY     1000    // 报警解除延时 (1秒)
#define ALARM_BEEP_INTERVAL     500     // 蜂鸣器间隔 (500ms)

/**
 * @brief 报警系统工作模式枚举
 */
typedef enum {
    ALARM_MODE_WORKING = 0,     // 工作模式：自动报警，需按键解除
    ALARM_MODE_TESTING = 1      // 测试模式：自动报警，自动解除
} Alarm_Mode_t;

/**
 * @brief 报警状态枚举
 */
typedef enum {
    ALARM_STATE_NORMAL = 0,     // 正常状态
    ALARM_STATE_WARNING = 1,    // 警告状态
    ALARM_STATE_CRITICAL = 2    // 严重报警状态
} Alarm_State_t;

/**
 * @brief 报警类型枚举
 */
typedef enum {
    ALARM_TYPE_NONE = 0,        // 无报警
    ALARM_TYPE_TEMPERATURE = 1, // 温度报警
    ALARM_TYPE_HUMIDITY = 2,    // 湿度报警
    ALARM_TYPE_GAS = 4,         // 气体报警
    ALARM_TYPE_LIGHT = 8,       // 光照报警
    ALARM_TYPE_SYSTEM = 16      // 系统报警
} Alarm_Type_t;

/**
 * @brief LED触发电平枚举
 */
typedef enum {
    LED_LOW_TRIGGER = 0,        // 低电平触发
    LED_HIGH_TRIGGER = 1        // 高电平触发
} LED_TriggerLevel_t;

/**
 * @brief 蜂鸣器触发电平枚举
 */
typedef enum {
    BEEP_LOW_TRIGGER = 0,       // 低电平触发
    BEEP_HIGH_TRIGGER = 1       // 高电平触发
} BEEP_TriggerLevel_t;

/**
 * @brief 按键状态枚举
 */
typedef enum {
    KEY_RELEASED = 0,           // 按键释放
    KEY_PRESSED = 1,            // 按键按下
    KEY_LONG_PRESSED = 2        // 按键长按
} Key_State_t;

/**
 * @brief 报警配置结构体
 */
typedef struct {
    uint16_t tempThreshold;     // 温度报警阈值
    uint16_t humiThreshold;     // 湿度报警阈值
    uint16_t gasThreshold;      // 气体报警阈值
    uint16_t lightThreshold;    // 光照报警阈值
    uint32_t triggerDelay;      // 报警触发延时
    uint32_t releaseDelay;      // 报警解除延时
    uint32_t beepInterval;      // 蜂鸣器间隔
    bool enableBeep;            // 是否启用蜂鸣器
    bool enableLED;             // 是否启用LED指示
} Alarm_Config_t;

/**
 * @brief 报警系统状态结构体
 */
typedef struct {
    Alarm_Mode_t mode;          // 当前工作模式
    Alarm_State_t state;        // 当前报警状态
    uint32_t alarmTypes;        // 当前报警类型（位掩码）
    uint32_t triggerTime;       // 报警触发时间
    uint32_t lastUpdateTime;    // 最后更新时间
    bool isBeepActive;          // 蜂鸣器是否激活
    bool isLEDActive;           // LED是否激活
    uint32_t alarmCount;        // 报警次数统计
    uint32_t keyPressTime;      // 按键按下时间
    Key_State_t keyState;       // 按键状态
} Alarm_Status_t;

/**
 * @brief 传感器数据结构体
 */
typedef struct {
    uint16_t temperature;       // 温度值 (0.1°C)
    uint16_t humidity;          // 湿度值 (0.1%)
    uint16_t gasConcentration;  // 气体浓度
    uint16_t lightIntensity;    // 光照强度
    bool isDataValid;           // 数据是否有效
} Sensor_Data_t;

/* 全局变量声明 */
extern Alarm_Config_t g_alarmConfig;
extern Alarm_Status_t g_alarmStatus;

/* 函数声明 */

/**
 * @brief 初始化报警系统
 * @param config 报警配置参数
 * @retval None
 * @note 配置GPIO、定时器等硬件资源
 */
void Alarm_Init(const Alarm_Config_t* config);

/**
 * @brief 去初始化报警系统
 * @param None
 * @retval None
 */
void Alarm_DeInit(void);

/**
 * @brief 设置报警系统工作模式
 * @param mode 工作模式
 * @retval None
 */
void Alarm_SetMode(Alarm_Mode_t mode);

/**
 * @brief 获取当前工作模式
 * @param None
 * @retval Alarm_Mode_t 当前工作模式
 */
Alarm_Mode_t Alarm_GetMode(void);

/**
 * @brief 切换工作模式
 * @param None
 * @retval None
 * @note 在工作模式和测试模式之间切换
 */
void Alarm_ToggleMode(void);

/**
 * @brief 更新传感器数据并检查报警条件
 * @param sensorData 传感器数据
 * @retval None
 */
void Alarm_UpdateSensorData(const Sensor_Data_t* sensorData);

/**
 * @brief 触发指定类型的报警
 * @param alarmType 报警类型
 * @retval None
 */
void Alarm_Trigger(Alarm_Type_t alarmType);

/**
 * @brief 解除指定类型的报警
 * @param alarmType 报警类型
 * @retval None
 */
void Alarm_Release(Alarm_Type_t alarmType);

/**
 * @brief 解除所有报警
 * @param None
 * @retval None
 */
void Alarm_ReleaseAll(void);

/**
 * @brief 获取当前报警状态
 * @param None
 * @retval Alarm_State_t 当前报警状态
 */
Alarm_State_t Alarm_GetState(void);

/**
 * @brief 获取当前报警类型
 * @param None
 * @retval uint32_t 当前报警类型（位掩码）
 */
uint32_t Alarm_GetTypes(void);

/**
 * @brief 检查是否有指定类型的报警
 * @param alarmType 报警类型
 * @retval bool true-有报警，false-无报警
 */
bool Alarm_HasType(Alarm_Type_t alarmType);

/**
 * @brief 按键扫描和处理
 * @param None
 * @retval None
 * @note 应在主循环或定时器中调用
 */
void Alarm_KeyScan(void);

/**
 * @brief 报警系统任务处理
 * @param None
 * @retval None
 * @note 应在主循环或FreeRTOS任务中调用
 */
void Alarm_Task(void);

/**
 * @brief 设置报警配置
 * @param config 报警配置参数
 * @retval None
 */
void Alarm_SetConfig(const Alarm_Config_t* config);

/**
 * @brief 获取报警配置
 * @param None
 * @retval const Alarm_Config_t* 报警配置参数
 */
const Alarm_Config_t* Alarm_GetConfig(void);

/**
 * @brief 获取报警状态信息
 * @param None
 * @retval const Alarm_Status_t* 报警状态信息
 */
const Alarm_Status_t* Alarm_GetStatus(void);

/**
 * @brief 重置报警统计信息
 * @param None
 * @retval None
 */
void Alarm_ResetStatistics(void);

/**
 * @brief LED控制函数
 * @param port GPIO端口
 * @param pin GPIO引脚
 * @param state LED状态（开/关）
 * @param triggerLevel 触发电平
 * @retval None
 */
void Alarm_LED_Control(GPIO_TypeDef* port, uint16_t pin, bool state, LED_TriggerLevel_t triggerLevel);

/**
 * @brief 蜂鸣器控制函数
 * @param port GPIO端口
 * @param pin GPIO引脚
 * @param state 蜂鸣器状态（开/关）
 * @param triggerLevel 触发电平
 * @retval None
 */
void Alarm_BEEP_Control(GPIO_TypeDef* port, uint16_t pin, bool state, BEEP_TriggerLevel_t triggerLevel);

/**
 * @brief 读取按键状态
 * @param port GPIO端口
 * @param pin GPIO引脚
 * @retval bool 按键状态（按下/释放）
 */
bool Alarm_KEY_Read(GPIO_TypeDef* port, uint16_t pin);

/**
 * @brief 报警系统自检
 * @param None
 * @retval bool true-自检通过，false-自检失败
 */
bool Alarm_SelfTest(void);

/**
 * @brief 获取报警系统版本信息
 * @param None
 * @retval const char* 版本字符串
 */
const char* Alarm_GetVersion(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_ALARM_H */