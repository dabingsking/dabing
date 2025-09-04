/**
 * @file    freertos_core.h
 * @brief   FreeRTOS核心功能头文件 - 环境检测报警系统
 * @author  环境检测系统开发团队
 * @date    2025-01-15
 * @version v1.0.0
 * 
 * @note    本文件包含FreeRTOS核心功能的声明和环境检测系统的任务定义
 */

#ifndef __FREERTOS_CORE_H
#define __FREERTOS_CORE_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "timers.h"
#include "event_groups.h"
#include "stream_buffer.h"
#include "message_buffer.h"

/* 系统状态定义 */
typedef enum {
    SYSTEM_STATE_INIT = 0,          // 系统初始化状态
    SYSTEM_STATE_NORMAL,            // 正常工作状态
    SYSTEM_STATE_ALARM,             // 报警状态
    SYSTEM_STATE_TEST,              // 测试状态
    SYSTEM_STATE_ERROR,             // 错误状态
    SYSTEM_STATE_SLEEP              // 休眠状态
} SystemState_t;

/* 传感器数据结构 */
typedef struct {
    uint16_t mq2_value;             // MQ2气体传感器值
    uint16_t mq7_value;             // MQ7气体传感器值
    uint16_t mq135_value;           // MQ135气体传感器值
    uint16_t mq9_value;             // MQ9气体传感器值
    float temperature;              // 温度值
    float humidity;                 // 湿度值
    uint32_t timestamp;             // 时间戳
    uint8_t data_valid;             // 数据有效标志
} SensorData_t;

/* 报警信息结构 */
typedef struct {
    uint8_t alarm_type;             // 报警类型
    uint8_t alarm_level;            // 报警级别
    uint16_t sensor_value;          // 传感器值
    uint32_t alarm_time;            // 报警时间
    char description[32];           // 报警描述
} AlarmInfo_t;

/* OLED显示信息结构 */
typedef struct {
    uint8_t display_mode;           // 显示模式
    SensorData_t sensor_data;       // 传感器数据
    SystemState_t system_state;     // 系统状态
    uint8_t wifi_status;            // WiFi状态
    uint8_t battery_level;          // 电池电量
    uint32_t update_time;           // 更新时间
} DisplayInfo_t;

/* ESP8266通信数据结构 */
typedef struct {
    uint8_t cmd_type;               // 命令类型
    uint8_t data_length;            // 数据长度
    uint8_t data[64];               // 数据内容
    uint32_t send_time;             // 发送时间
} ESP8266_Data_t;

/* 任务句柄声明 */
extern TaskHandle_t xEnvironMonitorTaskHandle;      // 环境监测任务句柄
extern TaskHandle_t xADCTaskHandle;                 // ADC采集任务句柄
extern TaskHandle_t xOLEDTaskHandle;                // OLED显示任务句柄
extern TaskHandle_t xAlarmTaskHandle;               // 报警任务句柄
extern TaskHandle_t xESP8266TaskHandle;             // ESP8266通信任务句柄
extern TaskHandle_t xSystemMonitorTaskHandle;       // 系统监控任务句柄

/* 队列句柄声明 */
extern QueueHandle_t xADCDataQueue;                 // ADC数据队列
extern QueueHandle_t xAlarmQueue;                   // 报警队列
extern QueueHandle_t xOLEDQueue;                    // OLED显示队列
extern QueueHandle_t xESP8266Queue;                 // ESP8266数据队列

/* 信号量句柄声明 */
extern SemaphoreHandle_t xADCMutex;                 // ADC互斥量
extern SemaphoreHandle_t xOLEDMutex;                // OLED互斥量
extern SemaphoreHandle_t xESP8266Mutex;             // ESP8266互斥量
extern SemaphoreHandle_t xSystemStateMutex;         // 系统状态互斥量

/* 二进制信号量句柄声明 */
extern SemaphoreHandle_t xADCCompleteSemaphore;     // ADC完成信号量
extern SemaphoreHandle_t xAlarmTriggerSemaphore;    // 报警触发信号量
extern SemaphoreHandle_t xESP8266ReadySemaphore;    // ESP8266就绪信号量

/* 事件组句柄声明 */
extern EventGroupHandle_t xSystemEventGroup;        // 系统事件组

/* 事件组位定义 */
#define EVENT_ADC_COMPLETE          (1 << 0)    // ADC采集完成事件
#define EVENT_ALARM_TRIGGERED       (1 << 1)    // 报警触发事件
#define EVENT_OLED_UPDATE           (1 << 2)    // OLED更新事件
#define EVENT_ESP8266_CONNECTED     (1 << 3)    // ESP8266连接事件
#define EVENT_SYSTEM_ERROR          (1 << 4)    // 系统错误事件
#define EVENT_LOW_POWER             (1 << 5)    // 低功耗事件
#define EVENT_USER_INPUT            (1 << 6)    // 用户输入事件
#define EVENT_CALIBRATION           (1 << 7)    // 校准事件

/* 定时器句柄声明 */
extern TimerHandle_t xADCSampleTimer;               // ADC采样定时器
extern TimerHandle_t xOLEDRefreshTimer;             // OLED刷新定时器
extern TimerHandle_t xSystemMonitorTimer;           // 系统监控定时器
extern TimerHandle_t xESP8266HeartbeatTimer;        // ESP8266心跳定时器

/* 全局变量声明 */
extern SystemState_t g_systemState;                 // 全局系统状态
extern SensorData_t g_currentSensorData;            // 当前传感器数据
extern uint32_t g_systemRunTime;                    // 系统运行时间
extern uint8_t g_alarmEnabled;                      // 报警使能标志

/* 任务函数声明 */
void vEnvironMonitorTask(void *pvParameters);        // 环境监测任务
void vADCTask(void *pvParameters);                   // ADC采集任务
void vOLEDTask(void *pvParameters);                  // OLED显示任务
void vAlarmTask(void *pvParameters);                 // 报警任务
void vESP8266Task(void *pvParameters);               // ESP8266通信任务
void vSystemMonitorTask(void *pvParameters);         // 系统监控任务

/* 定时器回调函数声明 */
void vADCSampleTimerCallback(TimerHandle_t xTimer);  // ADC采样定时器回调
void vOLEDRefreshTimerCallback(TimerHandle_t xTimer);// OLED刷新定时器回调
void vSystemMonitorTimerCallback(TimerHandle_t xTimer);// 系统监控定时器回调
void vESP8266HeartbeatTimerCallback(TimerHandle_t xTimer);// ESP8266心跳定时器回调

/* 钩子函数声明 */
void vApplicationMallocFailedHook(void);             // 内存分配失败钩子
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName); // 堆栈溢出钩子
void vApplicationIdleHook(void);                     // 空闲任务钩子
void vApplicationTickHook(void);                     // 时钟节拍钩子

/* 系统管理函数声明 */
void FreeRTOS_Init(void);                            // FreeRTOS初始化
void FreeRTOS_Start(void);                           // FreeRTOS启动
void System_SetState(SystemState_t newState);       // 设置系统状态
SystemState_t System_GetState(void);                 // 获取系统状态
void System_ProcessAlarm(AlarmInfo_t *pAlarmInfo);   // 处理报警信息
void System_UpdateSensorData(SensorData_t *pData);   // 更新传感器数据
void System_SendToESP8266(ESP8266_Data_t *pData);    // 发送数据到ESP8266
void System_UpdateOLEDDisplay(DisplayInfo_t *pInfo); // 更新OLED显示

/* 运行时统计函数声明 */
void vConfigureTimerForRunTimeStats(void);           // 配置运行时统计定时器
unsigned long ulGetRunTimeCounterValue(void);        // 获取运行时计数器值
void vGetRunTimeStats(char *pcWriteBuffer);          // 获取运行时统计信息
void vTaskGetRunTimeStats(char *pcWriteBuffer);      // 获取任务运行时统计

/* 调试和诊断函数声明 */
void System_PrintTaskInfo(void);                     // 打印任务信息
void System_PrintMemoryInfo(void);                   // 打印内存信息
void System_PrintQueueInfo(void);                    // 打印队列信息
void System_CheckSystemHealth(void);                 // 检查系统健康状态

/* 错误处理函数声明 */
void System_HandleError(uint32_t errorCode);          // 系统错误处理
void System_Reset(void);                             // 系统复位
void System_EnterSafeMode(void);                     // 进入安全模式

/* 电源管理函数声明 */
void System_EnterLowPowerMode(void);                 // 进入低功耗模式
void System_ExitLowPowerMode(void);                  // 退出低功耗模式
void System_SuspendNonCriticalTasks(void);           // 挂起非关键任务
void System_ResumeNonCriticalTasks(void);            // 恢复非关键任务

/* 配置和校准函数声明 */
void System_LoadConfiguration(void);                 // 加载系统配置
void System_SaveConfiguration(void);                 // 保存系统配置
void System_StartCalibration(void);                  // 开始校准
void System_FinishCalibration(void);                 // 完成校准

#ifdef __cplusplus
}
#endif

#endif /* __FREERTOS_CORE_H */