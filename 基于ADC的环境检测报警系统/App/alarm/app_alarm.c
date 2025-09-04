/**
  ******************************************************************************
  * @file    app_alarm.c
  * @author  DaBing
  * @version V1.0
  * @date    2025
  * @brief   报警应用层 - 实现文件
  ******************************************************************************
  * @attention
  * 报警应用层模块，提供环境检测和报警管理功能
  ******************************************************************************
  */

/* 包含文件 */
#include "app_alarm.h"
#include "systick/bsp_systick.h"
#include "filter/bsp_filter.h"
#include "app_led.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

/* 报警系统控制变量 */
ALARM_SystemControl_t alarm_system = {0};

/* 私有变量 */
static uint32_t system_tick = 0;                    // 系统滴答计数
static char display_buffer[128];                    // 显示缓冲区
static uint8_t calibration_mode = 0;                // 校准模式标志
static uint16_t calibration_samples[SENSOR_TYPE_COUNT][10]; // 校准样本
static uint8_t calibration_count = 0;               // 校准计数

/* 私有函数声明 */
static void ALARM_InitThresholds(void);
static void ALARM_ProcessSensorData(SENSOR_Type_t sensor_type);
static float ALARM_ConvertToConcentration(SENSOR_Type_t sensor_type, uint16_t adc_value);
static ALARM_State_t ALARM_EvaluateAlarmLevel(SENSOR_Type_t sensor_type, float value);
static void ALARM_TriggerAlarm(SENSOR_Type_t sensor_type, ALARM_State_t alarm_state);
static void ALARM_UpdateBeep(void);
static void ALARM_FormatDisplayData(void);
static const char* ALARM_GetSensorName(SENSOR_Type_t sensor_type);
static const char* ALARM_GetModeString(ALARM_Mode_t mode);
static const char* ALARM_GetStateString(ALARM_State_t state);

/**
  * @brief  报警系统初始化
  * @param  None
  * @retval None
  */
void APP_ALARM_Init(void)
{
    // 初始化硬件
    ADC_Init_Config();
    BEEP_Init();
    OLED_Init();
    
    // 初始化系统状态
    alarm_system.mode = ALARM_MODE_WORK;
    alarm_system.state = ALARM_STATE_NORMAL;
    alarm_system.is_muted = 0;
    alarm_system.is_alarm_active = 0;
    alarm_system.alarm_source = 0;
    alarm_system.alarm_count = 0;
    alarm_system.last_alarm_time = 0;
    alarm_system.alarm_timer = 0;
    alarm_system.update_timer = 0;
    
    // 初始化传感器数据
    for (int i = 0; i < SENSOR_TYPE_COUNT; i++) {
        memset(&alarm_system.sensor_data[i], 0, sizeof(SENSOR_Data_t));
        alarm_system.sensor_data[i].is_valid = 0;
    }
    
    // 初始化报警阈值
    ALARM_InitThresholds();
    
    // 显示初始化信息
    OLED_Clear();
    OLED_ShowString(0, 0, "Environment Monitor", 16);
    OLED_ShowString(0, 16, "System Initializing...", 12);
    OLED_Refresh_Gram();
    
    // 延时显示
    Delay_ms(2000);
    
    // 清屏准备正常显示
    OLED_Clear();
}

/**
  * @brief  报警系统主任务
  * @param  None
  * @retval None
  * @note   在主循环中调用
  */
void APP_ALARM_Task(void)
{
    system_tick++;
    
    // 传感器数据更新
    if (system_tick % ALARM_UPDATE_PERIOD == 0) {
        APP_ALARM_UpdateSensors();
    }
    
    // 报警检测
    if (system_tick % (ALARM_UPDATE_PERIOD / 2) == 0) {
        APP_ALARM_CheckAlarms();
    }
    
    // 显示更新
    if (system_tick % ALARM_DISPLAY_UPDATE_PERIOD == 0) {
        APP_ALARM_UpdateDisplay();
    }
    
    // 蜂鸣器控制
    if (system_tick % ALARM_BEEP_PERIOD == 0) {
        ALARM_UpdateBeep();
    }
    
    // 自动清除报警
    if (alarm_system.is_alarm_active && 
        (system_tick - alarm_system.last_alarm_time) > ALARM_AUTO_CLEAR_TIME) {
        APP_ALARM_ClearAlarm();
    }
}

/**
  * @brief  传感器数据更新任务
  * @param  None
  * @retval None
  */
void APP_ALARM_UpdateSensors(void)
{
    // 更新所有传感器数据
    for (SENSOR_Type_t i = 0; i < SENSOR_TYPE_COUNT; i++) {
        if (APP_ALARM_IsSensorEnabled(i)) {
            ALARM_ProcessSensorData(i);
        }
    }
}

/**
  * @brief  报警检测任务
  * @param  None
  * @retval None
  */
void APP_ALARM_CheckAlarms(void)
{
    ALARM_State_t highest_alarm = ALARM_STATE_NORMAL;
    SENSOR_Type_t alarm_source = SENSOR_TYPE_COUNT;
    
    // 检查所有启用的传感器
    for (SENSOR_Type_t i = 0; i < SENSOR_TYPE_COUNT; i++) {
        if (!APP_ALARM_IsSensorEnabled(i) || !alarm_system.sensor_data[i].is_valid) {
            continue;
        }
        
        float value;
        switch (i) {
            case SENSOR_TYPE_MQ2:
            case SENSOR_TYPE_MQ7:
            case SENSOR_TYPE_MQ135:
                value = alarm_system.sensor_data[i].concentration;
                break;
            case SENSOR_TYPE_TEMP:
                value = alarm_system.sensor_data[i].temperature;
                break;
            case SENSOR_TYPE_HUMIDITY:
                value = alarm_system.sensor_data[i].humidity;
                break;
            default:
                continue;
        }
        
        ALARM_State_t alarm_level = ALARM_EvaluateAlarmLevel(i, value);
        
        if (alarm_level > highest_alarm) {
            highest_alarm = alarm_level;
            alarm_source = i;
        }
    }
    
    // 更新系统状态
    if (highest_alarm != alarm_system.state) {
        alarm_system.state = highest_alarm;
        
        if (highest_alarm > ALARM_STATE_NORMAL) {
            ALARM_TriggerAlarm(alarm_source, highest_alarm);
        }
    }
}

/**
  * @brief  显示更新任务
  * @param  None
  * @retval None
  */
void APP_ALARM_UpdateDisplay(void)
{
    OLED_Clear();
    
    // 显示模式和状态
    sprintf(display_buffer, "Mode:%s", ALARM_GetModeString(alarm_system.mode));
    OLED_ShowString(0, 0, display_buffer, 12);
    
    sprintf(display_buffer, "State:%s", ALARM_GetStateString(alarm_system.state));
    OLED_ShowString(0, 12, display_buffer, 12);
    
    // 显示传感器数据
    int line = 24;
    for (SENSOR_Type_t i = 0; i < SENSOR_TYPE_COUNT && line < 64; i++) {
        if (APP_ALARM_IsSensorEnabled(i) && alarm_system.sensor_data[i].is_valid) {
            switch (i) {
                case SENSOR_TYPE_MQ2:
                    sprintf(display_buffer, "MQ2:%.0fppm", alarm_system.sensor_data[i].concentration);
                    break;
                case SENSOR_TYPE_MQ7:
                    sprintf(display_buffer, "MQ7:%.0fppm", alarm_system.sensor_data[i].concentration);
                    break;
                case SENSOR_TYPE_MQ135:
                    sprintf(display_buffer, "MQ135:%.0fppm", alarm_system.sensor_data[i].concentration);
                    break;
                case SENSOR_TYPE_TEMP:
                    sprintf(display_buffer, "Temp:%.1fC", alarm_system.sensor_data[i].temperature);
                    break;
                case SENSOR_TYPE_HUMIDITY:
                    sprintf(display_buffer, "Hum:%.1f%%", alarm_system.sensor_data[i].humidity);
                    break;
                default:
                    continue;
            }
            OLED_ShowString(0, line, display_buffer, 12);
            line += 12;
        }
    }
    
    // 显示报警信息
    if (alarm_system.is_alarm_active) {
        OLED_ShowString(80, 0, "ALARM!", 12);
        if (alarm_system.is_muted) {
            OLED_ShowString(80, 12, "MUTED", 12);
        }
    }
    
    OLED_Refresh_Gram();
}

/**
  * @brief  切换报警模式
  * @param  None
  * @retval None
  */
void APP_ALARM_SwitchMode(void)
{
    switch (alarm_system.mode) {
        case ALARM_MODE_WORK:
            APP_ALARM_SetMode(ALARM_MODE_TEST);
            break;
        case ALARM_MODE_TEST:
            APP_ALARM_SetMode(ALARM_MODE_WORK);
            break;
        case ALARM_MODE_CONFIG:
            APP_ALARM_SetMode(ALARM_MODE_WORK);
            break;
        case ALARM_MODE_SLEEP:
            APP_ALARM_SetMode(ALARM_MODE_WORK);
            break;
        default:
            APP_ALARM_SetMode(ALARM_MODE_WORK);
            break;
    }
}

/**
  * @brief  设置报警模式
  * @param  mode 报警模式
  * @retval None
  */
void APP_ALARM_SetMode(ALARM_Mode_t mode)
{
    alarm_system.mode = mode;
    
    // 根据模式调整LED状态
    switch (mode) {
        case ALARM_MODE_WORK:
            APP_LED_SetMode(&status_led_task, LED_MODE_ON);
            APP_LED_StartTask(&status_led_task);
            break;
        case ALARM_MODE_TEST:
            APP_LED_SetMode(&status_led_task, LED_MODE_BLINK);
            APP_LED_StartTask(&status_led_task);
            break;
        case ALARM_MODE_CONFIG:
            APP_LED_SetMode(&status_led_task, LED_MODE_FAST_BLINK);
            APP_LED_StartTask(&status_led_task);
            break;
        case ALARM_MODE_SLEEP:
            APP_LED_StopTask(&status_led_task);
            break;
        default:
            break;
    }
}

/**
  * @brief  获取当前报警模式
  * @param  None
  * @retval ALARM_Mode_t 当前模式
  */
ALARM_Mode_t APP_ALARM_GetMode(void)
{
    return alarm_system.mode;
}

/**
  * @brief  获取当前报警状态
  * @param  None
  * @retval ALARM_State_t 当前状态
  */
ALARM_State_t APP_ALARM_GetState(void)
{
    return alarm_system.state;
}

/**
  * @brief  清除当前报警
  * @param  None
  * @retval None
  */
void APP_ALARM_ClearAlarm(void)
{
    alarm_system.is_alarm_active = 0;
    alarm_system.state = ALARM_STATE_NORMAL;
    alarm_system.alarm_source = 0;
    
    // 停止报警LED
    APP_LED_StopTask(&alarm_led_task);
    
    // 停止蜂鸣器
    BEEP_Off();
}

/**
  * @brief  重置报警系统
  * @param  None
  * @retval None
  */
void APP_ALARM_Reset(void)
{
    // 清除所有报警
    APP_ALARM_ClearAlarm();
    
    // 重置计数器
    alarm_system.alarm_count = 0;
    alarm_system.last_alarm_time = 0;
    
    // 重置模式
    APP_ALARM_SetMode(ALARM_MODE_WORK);
    
    // 取消静音
    alarm_system.is_muted = 0;
}

/**
  * @brief  进入配置模式
  * @param  None
  * @retval None
  */
void APP_ALARM_EnterConfigMode(void)
{
    APP_ALARM_SetMode(ALARM_MODE_CONFIG);
    
    // 显示配置界面
    OLED_Clear();
    OLED_ShowString(0, 0, "Configuration Mode", 12);
    OLED_ShowString(0, 16, "Press KEY2 to exit", 12);
    OLED_Refresh_Gram();
}

/**
  * @brief  切换静音状态
  * @param  None
  * @retval None
  */
void APP_ALARM_ToggleMute(void)
{
    alarm_system.is_muted = !alarm_system.is_muted;
    
    if (alarm_system.is_muted) {
        BEEP_Off();
    }
}

/**
  * @brief  校准传感器
  * @param  None
  * @retval None
  */
void APP_ALARM_CalibrateSensors(void)
{
    calibration_mode = 1;
    calibration_count = 0;
    
    OLED_Clear();
    OLED_ShowString(0, 0, "Calibrating...", 12);
    OLED_ShowString(0, 16, "Please wait", 12);
    OLED_Refresh_Gram();
    
    // 采集校准样本
    for (int i = 0; i < 10; i++) {
        for (SENSOR_Type_t j = 0; j < SENSOR_TYPE_COUNT; j++) {
            calibration_samples[j][i] = ADC_GetValue(j);
        }
        Delay_ms(100);
    }
    
    calibration_mode = 0;
    
    OLED_Clear();
    OLED_ShowString(0, 0, "Calibration Done", 12);
    OLED_Refresh_Gram();
    Delay_ms(1000);
}

/**
  * @brief  获取传感器数据
  * @param  sensor_type 传感器类型
  * @retval SENSOR_Data_t* 传感器数据指针
  */
SENSOR_Data_t* APP_ALARM_GetSensorData(SENSOR_Type_t sensor_type)
{
    if (sensor_type >= SENSOR_TYPE_COUNT) {
        return NULL;
    }
    
    return &alarm_system.sensor_data[sensor_type];
}

/**
  * @brief  设置报警阈值
  * @param  sensor_type 传感器类型
  * @param  threshold 阈值结构体指针
  * @retval None
  */
void APP_ALARM_SetThreshold(SENSOR_Type_t sensor_type, ALARM_Threshold_t* threshold)
{
    if (sensor_type >= SENSOR_TYPE_COUNT || threshold == NULL) {
        return;
    }
    
    alarm_system.thresholds[sensor_type] = *threshold;
}

/**
  * @brief  获取报警阈值
  * @param  sensor_type 传感器类型
  * @retval ALARM_Threshold_t* 阈值结构体指针
  */
ALARM_Threshold_t* APP_ALARM_GetThreshold(SENSOR_Type_t sensor_type)
{
    if (sensor_type >= SENSOR_TYPE_COUNT) {
        return NULL;
    }
    
    return &alarm_system.thresholds[sensor_type];
}

/**
  * @brief  启用/禁用传感器
  * @param  sensor_type 传感器类型
  * @param  enable 使能标志
  * @retval None
  */
void APP_ALARM_EnableSensor(SENSOR_Type_t sensor_type, uint8_t enable)
{
    if (sensor_type >= SENSOR_TYPE_COUNT) {
        return;
    }
    
    alarm_system.thresholds[sensor_type].enable = enable;
}

/**
  * @brief  检查传感器是否启用
  * @param  sensor_type 传感器类型
  * @retval uint8_t 1-启用，0-禁用
  */
uint8_t APP_ALARM_IsSensorEnabled(SENSOR_Type_t sensor_type)
{
    if (sensor_type >= SENSOR_TYPE_COUNT) {
        return 0;
    }
    
    return alarm_system.thresholds[sensor_type].enable;
}

/**
  * @brief  获取报警次数
  * @param  None
  * @retval uint32_t 报警次数
  */
uint32_t APP_ALARM_GetAlarmCount(void)
{
    return alarm_system.alarm_count;
}

/**
  * @brief  获取上次报警时间
  * @param  None
  * @retval uint32_t 上次报警时间戳
  */
uint32_t APP_ALARM_GetLastAlarmTime(void)
{
    return alarm_system.last_alarm_time;
}

/**
  * @brief  检查是否有活动报警
  * @param  None
  * @retval uint8_t 1-有报警，0-无报警
  */
uint8_t APP_ALARM_IsAlarmActive(void)
{
    return alarm_system.is_alarm_active;
}

/**
  * @brief  检查是否静音
  * @param  None
  * @retval uint8_t 1-静音，0-非静音
  */
uint8_t APP_ALARM_IsMuted(void)
{
    return alarm_system.is_muted;
}

/**
  * @brief  报警事件回调函数
  * @param  sensor_type 触发报警的传感器类型
  * @param  alarm_state 报警状态
  * @retval None
  * @note   用户可重写此函数处理报警事件
  */
void APP_ALARM_EventCallback(SENSOR_Type_t sensor_type, ALARM_State_t alarm_state)
{
    // 默认实现：记录报警信息
    alarm_system.alarm_count++;
    alarm_system.last_alarm_time = system_tick;
    
    // 可在此处添加其他报警处理逻辑
    // 如：发送网络通知、记录日志等
}

/* 私有函数实现 */

/**
  * @brief  初始化报警阈值
  * @param  None
  * @retval None
  */
static void ALARM_InitThresholds(void)
{
    // MQ-2传感器阈值
    alarm_system.thresholds[SENSOR_TYPE_MQ2].warning_threshold = MQ2_WARNING_THRESHOLD;
    alarm_system.thresholds[SENSOR_TYPE_MQ2].alarm_threshold = MQ2_ALARM_THRESHOLD;
    alarm_system.thresholds[SENSOR_TYPE_MQ2].critical_threshold = MQ2_CRITICAL_THRESHOLD;
    alarm_system.thresholds[SENSOR_TYPE_MQ2].enable = 1;
    
    // MQ-7传感器阈值
    alarm_system.thresholds[SENSOR_TYPE_MQ7].warning_threshold = MQ7_WARNING_THRESHOLD;
    alarm_system.thresholds[SENSOR_TYPE_MQ7].alarm_threshold = MQ7_ALARM_THRESHOLD;
    alarm_system.thresholds[SENSOR_TYPE_MQ7].critical_threshold = MQ7_CRITICAL_THRESHOLD;
    alarm_system.thresholds[SENSOR_TYPE_MQ7].enable = 1;
    
    // MQ-135传感器阈值
    alarm_system.thresholds[SENSOR_TYPE_MQ135].warning_threshold = MQ135_WARNING_THRESHOLD;
    alarm_system.thresholds[SENSOR_TYPE_MQ135].alarm_threshold = MQ135_ALARM_THRESHOLD;
    alarm_system.thresholds[SENSOR_TYPE_MQ135].critical_threshold = MQ135_CRITICAL_THRESHOLD;
    alarm_system.thresholds[SENSOR_TYPE_MQ135].enable = 1;
    
    // 温度传感器阈值
    alarm_system.thresholds[SENSOR_TYPE_TEMP].warning_threshold = TEMP_WARNING_THRESHOLD;
    alarm_system.thresholds[SENSOR_TYPE_TEMP].alarm_threshold = TEMP_ALARM_THRESHOLD;
    alarm_system.thresholds[SENSOR_TYPE_TEMP].critical_threshold = TEMP_CRITICAL_THRESHOLD;
    alarm_system.thresholds[SENSOR_TYPE_TEMP].enable = 1;
    
    // 湿度传感器阈值
    alarm_system.thresholds[SENSOR_TYPE_HUMIDITY].warning_threshold = HUMIDITY_WARNING_THRESHOLD;
    alarm_system.thresholds[SENSOR_TYPE_HUMIDITY].alarm_threshold = HUMIDITY_ALARM_THRESHOLD;
    alarm_system.thresholds[SENSOR_TYPE_HUMIDITY].critical_threshold = HUMIDITY_CRITICAL_THRESHOLD;
    alarm_system.thresholds[SENSOR_TYPE_HUMIDITY].enable = 1;
}

/**
  * @brief  处理传感器数据
  * @param  sensor_type 传感器类型
  * @retval None
  */
static void ALARM_ProcessSensorData(SENSOR_Type_t sensor_type)
{
    if (sensor_type >= SENSOR_TYPE_COUNT) {
        return;
    }
    
    // 读取ADC原始值
    uint16_t raw_value = ADC_GetValue(sensor_type);
    
    // 数字滤波
    raw_value = Filter_Process(sensor_type, raw_value);
    
    // 更新传感器数据
    SENSOR_Data_t* sensor = &alarm_system.sensor_data[sensor_type];
    sensor->raw_value = raw_value;
    sensor->voltage = (float)raw_value * 3.3f / 4096.0f;
    sensor->timestamp = system_tick;
    sensor->is_valid = 1;
    
    // 转换为实际物理量
    switch (sensor_type) {
        case SENSOR_TYPE_MQ2:
        case SENSOR_TYPE_MQ7:
        case SENSOR_TYPE_MQ135:
            sensor->concentration = ALARM_ConvertToConcentration(sensor_type, raw_value);
            break;
        case SENSOR_TYPE_TEMP:
            // 温度转换公式（根据实际传感器调整）
            sensor->temperature = (sensor->voltage - 0.5f) * 100.0f;
            break;
        case SENSOR_TYPE_HUMIDITY:
            // 湿度转换公式（根据实际传感器调整）
            sensor->humidity = sensor->voltage * 100.0f / 3.3f;
            break;
        default:
            break;
    }
}

/**
  * @brief  转换为浓度值
  * @param  sensor_type 传感器类型
  * @param  adc_value ADC值
  * @retval float 浓度值
  */
static float ALARM_ConvertToConcentration(SENSOR_Type_t sensor_type, uint16_t adc_value)
{
    float voltage = (float)adc_value * 3.3f / 4096.0f;
    float concentration = 0.0f;
    
    // 根据传感器类型进行转换（简化的线性转换）
    switch (sensor_type) {
        case SENSOR_TYPE_MQ2:
            // MQ-2可燃气体传感器转换公式
            concentration = voltage * 1000.0f;  // 简化转换
            break;
        case SENSOR_TYPE_MQ7:
            // MQ-7一氧化碳传感器转换公式
            concentration = voltage * 200.0f;   // 简化转换
            break;
        case SENSOR_TYPE_MQ135:
            // MQ-135空气质量传感器转换公式
            concentration = voltage * 500.0f;   // 简化转换
            break;
        default:
            break;
    }
    
    return concentration;
}

/**
  * @brief  评估报警级别
  * @param  sensor_type 传感器类型
  * @param  value 传感器值
  * @retval ALARM_State_t 报警级别
  */
static ALARM_State_t ALARM_EvaluateAlarmLevel(SENSOR_Type_t sensor_type, float value)
{
    if (sensor_type >= SENSOR_TYPE_COUNT) {
        return ALARM_STATE_NORMAL;
    }
    
    ALARM_Threshold_t* threshold = &alarm_system.thresholds[sensor_type];
    
    if (value >= threshold->critical_threshold) {
        return ALARM_STATE_CRITICAL;
    } else if (value >= threshold->alarm_threshold) {
        return ALARM_STATE_ALARM;
    } else if (value >= threshold->warning_threshold) {
        return ALARM_STATE_WARNING;
    } else {
        return ALARM_STATE_NORMAL;
    }
}

/**
  * @brief  触发报警
  * @param  sensor_type 传感器类型
  * @param  alarm_state 报警状态
  * @retval None
  */
static void ALARM_TriggerAlarm(SENSOR_Type_t sensor_type, ALARM_State_t alarm_state)
{
    alarm_system.is_alarm_active = 1;
    alarm_system.alarm_source = sensor_type;
    alarm_system.last_alarm_time = system_tick;
    
    // 启动报警LED
    switch (alarm_state) {
        case ALARM_STATE_WARNING:
            APP_LED_SetMode(&alarm_led_task, LED_MODE_BLINK);
            break;
        case ALARM_STATE_ALARM:
            APP_LED_SetMode(&alarm_led_task, LED_MODE_FAST_BLINK);
            break;
        case ALARM_STATE_CRITICAL:
            APP_LED_SetMode(&alarm_led_task, LED_MODE_ON);
            break;
        default:
            break;
    }
    APP_LED_StartTask(&alarm_led_task);
    
    // 调用事件回调
    APP_ALARM_EventCallback(sensor_type, alarm_state);
}

/**
  * @brief  更新蜂鸣器状态
  * @param  None
  * @retval None
  */
static void ALARM_UpdateBeep(void)
{
    if (!alarm_system.is_alarm_active || alarm_system.is_muted) {
        BEEP_Off();
        return;
    }
    
    // 根据报警级别调整蜂鸣器模式
    switch (alarm_system.state) {
        case ALARM_STATE_WARNING:
            // 慢速蜂鸣
            if ((system_tick / ALARM_BEEP_PERIOD) % 4 == 0) {
                BEEP_On();
            } else {
                BEEP_Off();
            }
            break;
        case ALARM_STATE_ALARM:
            // 快速蜂鸣
            if ((system_tick / (ALARM_BEEP_PERIOD / 2)) % 2 == 0) {
                BEEP_On();
            } else {
                BEEP_Off();
            }
            break;
        case ALARM_STATE_CRITICAL:
            // 连续蜂鸣
            BEEP_On();
            break;
        default:
            BEEP_Off();
            break;
    }
}

/**
  * @brief  获取传感器名称
  * @param  sensor_type 传感器类型
  * @retval const char* 传感器名称
  */
static const char* ALARM_GetSensorName(SENSOR_Type_t sensor_type)
{
    switch (sensor_type) {
        case SENSOR_TYPE_MQ2:     return "MQ-2";
        case SENSOR_TYPE_MQ7:     return "MQ-7";
        case SENSOR_TYPE_MQ135:   return "MQ-135";
        case SENSOR_TYPE_TEMP:    return "Temperature";
        case SENSOR_TYPE_HUMIDITY: return "Humidity";
        default:                  return "Unknown";
    }
}

/**
  * @brief  获取模式字符串
  * @param  mode 报警模式
  * @retval const char* 模式字符串
  */
static const char* ALARM_GetModeString(ALARM_Mode_t mode)
{
    switch (mode) {
        case ALARM_MODE_WORK:   return "Work";
        case ALARM_MODE_TEST:   return "Test";
        case ALARM_MODE_CONFIG: return "Config";
        case ALARM_MODE_SLEEP:  return "Sleep";
        default:                return "Unknown";
    }
}

/**
  * @brief  获取状态字符串
  * @param  state 报警状态
  * @retval const char* 状态字符串
  */
static const char* ALARM_GetStateString(ALARM_State_t state)
{
    switch (state) {
        case ALARM_STATE_NORMAL:   return "Normal";
        case ALARM_STATE_WARNING:  return "Warning";
        case ALARM_STATE_ALARM:    return "Alarm";
        case ALARM_STATE_CRITICAL: return "Critical";
        default:                   return "Unknown";
    }
}
