/**
  ******************************************************************************
  * @file    app_alarm.h
  * @author  DaBing
  * @version V1.0
  * @date    2025
  * @brief   报警应用层 - 头文件
  ******************************************************************************
  * @attention
  * 报警应用层模块，提供环境检测和报警管理功能
  ******************************************************************************
  */

#ifndef __APP_ALARM_H
#define __APP_ALARM_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "stm32f10x.h"
#include "../../User/adc/bsp_adc.h"
#include "../../User/alarm/bsp_beep.h"
#include "../../User/oled/bsp_i2c_oled.h"

/* 报警模式枚举 */
typedef enum {
    ALARM_MODE_WORK = 0,        // 工作模式
    ALARM_MODE_TEST,            // 测试模式
    ALARM_MODE_CONFIG,          // 配置模式
    ALARM_MODE_SLEEP            // 休眠模式
} ALARM_Mode_t;

/* 报警状态枚举 */
typedef enum {
    ALARM_STATE_NORMAL = 0,     // 正常状态
    ALARM_STATE_WARNING,        // 警告状态
    ALARM_STATE_ALARM,          // 报警状态
    ALARM_STATE_CRITICAL        // 严重报警状态
} ALARM_State_t;

/* 传感器类型枚举 */
typedef enum {
    SENSOR_TYPE_MQ2 = 0,        // MQ-2 可燃气体传感器
    SENSOR_TYPE_MQ7,            // MQ-7 一氧化碳传感器
    SENSOR_TYPE_MQ135,          // MQ-135 空气质量传感器
    SENSOR_TYPE_TEMP,           // 温度传感器
    SENSOR_TYPE_HUMIDITY,       // 湿度传感器
    SENSOR_TYPE_COUNT           // 传感器总数
} SENSOR_Type_t;

/* 传感器数据结构体 */
typedef struct {
    uint16_t raw_value;         // 原始ADC值
    float voltage;              // 电压值(V)
    float concentration;        // 浓度值
    float temperature;          // 温度值(°C)
    float humidity;             // 湿度值(%RH)
    uint32_t timestamp;         // 时间戳
    uint8_t is_valid;           // 数据有效标志
} SENSOR_Data_t;

/* 报警阈值结构体 */
typedef struct {
    float warning_threshold;    // 警告阈值
    float alarm_threshold;      // 报警阈值
    float critical_threshold;   // 严重报警阈值
    uint8_t enable;             // 使能标志
} ALARM_Threshold_t;

/* 报警系统控制结构体 */
typedef struct {
    ALARM_Mode_t mode;                              // 当前模式
    ALARM_State_t state;                            // 当前状态
    SENSOR_Data_t sensor_data[SENSOR_TYPE_COUNT];   // 传感器数据
    ALARM_Threshold_t thresholds[SENSOR_TYPE_COUNT]; // 报警阈值
    uint32_t alarm_timer;                           // 报警计时器
    uint32_t update_timer;                          // 更新计时器
    uint8_t is_muted;                               // 静音标志
    uint8_t is_alarm_active;                        // 报警激活标志
    uint8_t alarm_source;                           // 报警源
    uint32_t alarm_count;                           // 报警次数
    uint32_t last_alarm_time;                       // 上次报警时间
} ALARM_SystemControl_t;

/* 系统配置参数 */
#define ALARM_UPDATE_PERIOD         1000    // 数据更新周期(ms)
#define ALARM_BEEP_PERIOD           500     // 蜂鸣器响声周期(ms)
#define ALARM_DISPLAY_UPDATE_PERIOD 200     // 显示更新周期(ms)
#define ALARM_AUTO_CLEAR_TIME       30000   // 自动清除报警时间(ms)
#define ALARM_SENSOR_TIMEOUT        5000    // 传感器超时时间(ms)

/* 默认阈值定义 */
#define MQ2_WARNING_THRESHOLD       300.0f  // MQ-2警告阈值(ppm)
#define MQ2_ALARM_THRESHOLD         500.0f  // MQ-2报警阈值(ppm)
#define MQ2_CRITICAL_THRESHOLD      1000.0f // MQ-2严重报警阈值(ppm)

#define MQ7_WARNING_THRESHOLD       50.0f   // MQ-7警告阈值(ppm)
#define MQ7_ALARM_THRESHOLD         100.0f  // MQ-7报警阈值(ppm)
#define MQ7_CRITICAL_THRESHOLD      200.0f  // MQ-7严重报警阈值(ppm)

#define MQ135_WARNING_THRESHOLD     100.0f  // MQ-135警告阈值(ppm)
#define MQ135_ALARM_THRESHOLD       200.0f  // MQ-135报警阈值(ppm)
#define MQ135_CRITICAL_THRESHOLD    400.0f  // MQ-135严重报警阈值(ppm)

#define TEMP_WARNING_THRESHOLD      35.0f   // 温度警告阈值(°C)
#define TEMP_ALARM_THRESHOLD        40.0f   // 温度报警阈值(°C)
#define TEMP_CRITICAL_THRESHOLD     50.0f   // 温度严重报警阈值(°C)

#define HUMIDITY_WARNING_THRESHOLD  80.0f   // 湿度警告阈值(%RH)
#define HUMIDITY_ALARM_THRESHOLD    90.0f   // 湿度报警阈值(%RH)
#define HUMIDITY_CRITICAL_THRESHOLD 95.0f   // 湿度严重报警阈值(%RH)

/* 导出变量 */
extern ALARM_SystemControl_t alarm_system;

/* 函数声明 */

/**
  * @brief  报警系统初始化
  * @param  None
  * @retval None
  */
void APP_ALARM_Init(void);

/**
  * @brief  报警系统主任务
  * @param  None
  * @retval None
  * @note   在主循环中调用
  */
void APP_ALARM_Task(void);

/**
  * @brief  传感器数据更新任务
  * @param  None
  * @retval None
  */
void APP_ALARM_UpdateSensors(void);

/**
  * @brief  报警检测任务
  * @param  None
  * @retval None
  */
void APP_ALARM_CheckAlarms(void);

/**
  * @brief  显示更新任务
  * @param  None
  * @retval None
  */
void APP_ALARM_UpdateDisplay(void);

/**
  * @brief  切换报警模式
  * @param  None
  * @retval None
  */
void APP_ALARM_SwitchMode(void);

/**
  * @brief  设置报警模式
  * @param  mode 报警模式
  * @retval None
  */
void APP_ALARM_SetMode(ALARM_Mode_t mode);

/**
  * @brief  获取当前报警模式
  * @param  None
  * @retval ALARM_Mode_t 当前模式
  */
ALARM_Mode_t APP_ALARM_GetMode(void);

/**
  * @brief  获取当前报警状态
  * @param  None
  * @retval ALARM_State_t 当前状态
  */
ALARM_State_t APP_ALARM_GetState(void);

/**
  * @brief  清除当前报警
  * @param  None
  * @retval None
  */
void APP_ALARM_ClearAlarm(void);

/**
  * @brief  重置报警系统
  * @param  None
  * @retval None
  */
void APP_ALARM_Reset(void);

/**
  * @brief  进入配置模式
  * @param  None
  * @retval None
  */
void APP_ALARM_EnterConfigMode(void);

/**
  * @brief  切换静音状态
  * @param  None
  * @retval None
  */
void APP_ALARM_ToggleMute(void);

/**
  * @brief  校准传感器
  * @param  None
  * @retval None
  */
void APP_ALARM_CalibrateSensors(void);

/**
  * @brief  获取传感器数据
  * @param  sensor_type 传感器类型
  * @retval SENSOR_Data_t* 传感器数据指针
  */
SENSOR_Data_t* APP_ALARM_GetSensorData(SENSOR_Type_t sensor_type);

/**
  * @brief  设置报警阈值
  * @param  sensor_type 传感器类型
  * @param  threshold 阈值结构体指针
  * @retval None
  */
void APP_ALARM_SetThreshold(SENSOR_Type_t sensor_type, ALARM_Threshold_t* threshold);

/**
  * @brief  获取报警阈值
  * @param  sensor_type 传感器类型
  * @retval ALARM_Threshold_t* 阈值结构体指针
  */
ALARM_Threshold_t* APP_ALARM_GetThreshold(SENSOR_Type_t sensor_type);

/**
  * @brief  启用/禁用传感器
  * @param  sensor_type 传感器类型
  * @param  enable 使能标志
  * @retval None
  */
void APP_ALARM_EnableSensor(SENSOR_Type_t sensor_type, uint8_t enable);

/**
  * @brief  检查传感器是否启用
  * @param  sensor_type 传感器类型
  * @retval uint8_t 1-启用，0-禁用
  */
uint8_t APP_ALARM_IsSensorEnabled(SENSOR_Type_t sensor_type);

/**
  * @brief  获取报警次数
  * @param  None
  * @retval uint32_t 报警次数
  */
uint32_t APP_ALARM_GetAlarmCount(void);

/**
  * @brief  获取上次报警时间
  * @param  None
  * @retval uint32_t 上次报警时间戳
  */
uint32_t APP_ALARM_GetLastAlarmTime(void);

/**
  * @brief  检查是否有活动报警
  * @param  None
  * @retval uint8_t 1-有报警，0-无报警
  */
uint8_t APP_ALARM_IsAlarmActive(void);

/**
  * @brief  检查是否静音
  * @param  None
  * @retval uint8_t 1-静音，0-非静音
  */
uint8_t APP_ALARM_IsMuted(void);

/**
  * @brief  报警事件回调函数
  * @param  sensor_type 触发报警的传感器类型
  * @param  alarm_state 报警状态
  * @retval None
  * @note   用户可重写此函数处理报警事件
  */
void APP_ALARM_EventCallback(SENSOR_Type_t sensor_type, ALARM_State_t alarm_state);

#ifdef __cplusplus
}
#endif

#endif /* __APP_ALARM_H */
