/**
 * @file    freertos_tasks.h
 * @brief   FreeRTOS任务管理头文件 - 环境检测报警系统
 * @author  环境检测系统开发团队
 * @date    2025-01-15
 * @version v1.0.0
 * 
 * @note    本文件定义了环境检测系统的所有任务接口和管理功能
 */

#ifndef __FREERTOS_TASKS_H
#define __FREERTOS_TASKS_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "event_groups.h"
#include "timers.h"
#include "stm32f10x.h"

/* 任务优先级定义 */
#define TASK_PRIORITY_IDLE          (0)     // 空闲任务优先级
#define TASK_PRIORITY_LOW           (1)     // 低优先级
#define TASK_PRIORITY_NORMAL        (2)     // 普通优先级
#define TASK_PRIORITY_HIGH          (3)     // 高优先级
#define TASK_PRIORITY_CRITICAL      (4)     // 关键优先级

/* 具体任务优先级分配 */
#define ENVIRON_MONITOR_PRIORITY    TASK_PRIORITY_HIGH      // 环境监测任务
#define ADC_TASK_PRIORITY          TASK_PRIORITY_HIGH      // ADC采集任务
#define ALARM_TASK_PRIORITY        TASK_PRIORITY_CRITICAL  // 报警任务
#define OLED_TASK_PRIORITY         TASK_PRIORITY_NORMAL    // OLED显示任务
#define ESP8266_TASK_PRIORITY      TASK_PRIORITY_NORMAL    // ESP8266通信任务
#define SYSTEM_MONITOR_PRIORITY    TASK_PRIORITY_LOW       // 系统监控任务

/* 任务堆栈大小定义 */
#define ENVIRON_MONITOR_STACK_SIZE  (256)   // 环境监测任务堆栈
#define ADC_TASK_STACK_SIZE        (256)   // ADC采集任务堆栈
#define ALARM_TASK_STACK_SIZE      (256)   // 报警任务堆栈
#define OLED_TASK_STACK_SIZE       (512)   // OLED显示任务堆栈
#define ESP8266_TASK_STACK_SIZE    (512)   // ESP8266通信任务堆栈
#define SYSTEM_MONITOR_STACK_SIZE  (256)   // 系统监控任务堆栈

/* 队列长度定义 */
#define ADC_DATA_QUEUE_LENGTH      (10)    // ADC数据队列长度
#define ALARM_QUEUE_LENGTH         (5)     // 报警队列长度
#define OLED_QUEUE_LENGTH          (5)     // OLED显示队列长度
#define ESP8266_QUEUE_LENGTH       (8)     // ESP8266数据队列长度

/* 定时器周期定义 (毫秒) */
#define ADC_SAMPLE_TIMER_PERIOD    (1000)  // ADC采样定时器周期
#define OLED_REFRESH_TIMER_PERIOD  (500)   // OLED刷新定时器周期
#define SYSTEM_MONITOR_TIMER_PERIOD (10000) // 系统监控定时器周期
#define ESP8266_HEARTBEAT_TIMER_PERIOD (30000) // ESP8266心跳定时器周期

/* 事件组位定义 */
#define EVENT_ADC_COMPLETE         (1 << 0) // ADC采集完成事件
#define EVENT_ALARM_TRIGGERED      (1 << 1) // 报警触发事件
#define EVENT_OLED_UPDATE          (1 << 2) // OLED更新事件
#define EVENT_ESP8266_READY        (1 << 3) // ESP8266就绪事件
#define EVENT_SYSTEM_ERROR         (1 << 4) // 系统错误事件
#define EVENT_LOW_POWER            (1 << 5) // 低功耗事件
#define EVENT_CALIBRATION          (1 << 6) // 校准事件
#define EVENT_TEST_MODE            (1 << 7) // 测试模式事件

/* 系统状态枚举 */
typedef enum {
    SYSTEM_STATE_INIT = 0,      // 系统初始化状态
    SYSTEM_STATE_NORMAL,        // 正常工作状态
    SYSTEM_STATE_ALARM,         // 报警状态
    SYSTEM_STATE_TEST,          // 测试状态
    SYSTEM_STATE_CALIBRATION,   // 校准状态
    SYSTEM_STATE_LOW_POWER,     // 低功耗状态
    SYSTEM_STATE_ERROR,         // 错误状态
    SYSTEM_STATE_MAINTENANCE    // 维护状态
} SystemState_t;

/* 传感器数据结构体 */
typedef struct {
    uint16_t mq2_value;         // MQ2传感器值
    uint16_t mq7_value;         // MQ7传感器值
    uint16_t mq135_value;       // MQ135传感器值
    uint16_t mq9_value;         // MQ9传感器值
    uint32_t timestamp;         // 时间戳
    uint8_t data_valid;         // 数据有效标志
    uint8_t sensor_status;      // 传感器状态
    float temperature;          // 温度值
    float humidity;             // 湿度值
} SensorData_t;

/* 报警信息结构体 */
typedef struct {
    uint8_t alarm_type;         // 报警类型
    uint8_t alarm_level;        // 报警级别
    uint32_t alarm_time;        // 报警时间
    uint16_t sensor_value;      // 触发报警的传感器值
    uint8_t sensor_id;          // 传感器ID
    char description[32];       // 报警描述
} AlarmInfo_t;

/* OLED显示信息结构体 */
typedef struct {
    SensorData_t sensor_data;   // 传感器数据
    SystemState_t system_state; // 系统状态
    uint32_t update_time;       // 更新时间
    uint8_t display_mode;       // 显示模式
    uint8_t page_index;         // 页面索引
    char status_text[16];       // 状态文本
} DisplayInfo_t;

/* ESP8266通信数据结构体 */
typedef struct {
    uint8_t cmd_type;           // 命令类型
    uint8_t data_length;        // 数据长度
    uint8_t data[64];           // 数据内容
    uint32_t send_time;         // 发送时间
    uint8_t retry_count;        // 重试次数
    uint8_t ack_received;       // 应答接收标志
} ESP8266_Data_t;

/* 系统统计信息结构体 */
typedef struct {
    uint32_t total_runtime;     // 总运行时间
    uint32_t adc_sample_count;  // ADC采样次数
    uint32_t alarm_count;       // 报警次数
    uint32_t esp8266_tx_count;  // ESP8266发送次数
    uint32_t esp8266_rx_count;  // ESP8266接收次数
    uint32_t error_count;       // 错误次数
    size_t free_heap_size;      // 剩余堆大小
    uint16_t cpu_usage;         // CPU使用率
} SystemStats_t;

/* 任务句柄声明 */
extern TaskHandle_t xEnvironMonitorTaskHandle;
extern TaskHandle_t xADCTaskHandle;
extern TaskHandle_t xOLEDTaskHandle;
extern TaskHandle_t xAlarmTaskHandle;
extern TaskHandle_t xESP8266TaskHandle;
extern TaskHandle_t xSystemMonitorTaskHandle;

/* 队列句柄声明 */
extern QueueHandle_t xADCDataQueue;
extern QueueHandle_t xAlarmQueue;
extern QueueHandle_t xOLEDQueue;
extern QueueHandle_t xESP8266Queue;

/* 信号量句柄声明 */
extern SemaphoreHandle_t xADCMutex;
extern SemaphoreHandle_t xOLEDMutex;
extern SemaphoreHandle_t xESP8266Mutex;
extern SemaphoreHandle_t xSystemStateMutex;
extern SemaphoreHandle_t xADCCompleteSemaphore;
extern SemaphoreHandle_t xAlarmTriggerSemaphore;
extern SemaphoreHandle_t xESP8266ReadySemaphore;

/* 事件组句柄声明 */
extern EventGroupHandle_t xSystemEventGroup;

/* 定时器句柄声明 */
extern TimerHandle_t xADCSampleTimer;
extern TimerHandle_t xOLEDRefreshTimer;
extern TimerHandle_t xSystemMonitorTimer;
extern TimerHandle_t xESP8266HeartbeatTimer;

/* 全局变量声明 */
extern SystemState_t g_systemState;
extern SensorData_t g_currentSensorData;
extern SystemStats_t g_systemStats;
extern uint32_t g_systemRunTime;
extern uint8_t g_alarmEnabled;

/* 任务管理函数声明 */

/**
 * @brief   初始化所有FreeRTOS任务
 * @param   None
 * @retval  None
 * @note    创建所有任务、队列、信号量和定时器
 */
void Tasks_Init(void);

/**
 * @brief   启动FreeRTOS调度器
 * @param   None
 * @retval  None
 * @note    启动多任务调度
 */
void Tasks_Start(void);

/**
 * @brief   挂起所有用户任务
 * @param   None
 * @retval  None
 * @note    用于系统维护或低功耗模式
 */
void Tasks_SuspendAll(void);

/**
 * @brief   恢复所有用户任务
 * @param   None
 * @retval  None
 * @note    从挂起状态恢复任务
 */
void Tasks_ResumeAll(void);

/**
 * @brief   删除所有用户任务
 * @param   None
 * @retval  None
 * @note    系统关闭时使用
 */
void Tasks_DeleteAll(void);

/* 任务函数声明 */

/**
 * @brief   环境监测主任务
 * @param   pvParameters 任务参数
 * @retval  None
 * @note    协调各个子任务的工作
 */
void vEnvironMonitorTask(void *pvParameters);

/**
 * @brief   ADC数据采集任务
 * @param   pvParameters 任务参数
 * @retval  None
 * @note    负责ADC数据采集和处理
 */
void vADCTask(void *pvParameters);

/**
 * @brief   OLED显示任务
 * @param   pvParameters 任务参数
 * @retval  None
 * @note    负责OLED显示更新
 */
void vOLEDTask(void *pvParameters);

/**
 * @brief   报警处理任务
 * @param   pvParameters 任务参数
 * @retval  None
 * @note    负责处理报警逻辑
 */
void vAlarmTask(void *pvParameters);

/**
 * @brief   ESP8266通信任务
 * @param   pvParameters 任务参数
 * @retval  None
 * @note    负责ESP8266通信处理
 */
void vESP8266Task(void *pvParameters);

/**
 * @brief   系统监控任务
 * @param   pvParameters 任务参数
 * @retval  None
 * @note    负责系统健康监控
 */
void vSystemMonitorTask(void *pvParameters);

/* 定时器回调函数声明 */

/**
 * @brief   ADC采样定时器回调函数
 * @param   xTimer 定时器句柄
 * @retval  None
 * @note    定时触发ADC采样
 */
void vADCSampleTimerCallback(TimerHandle_t xTimer);

/**
 * @brief   OLED刷新定时器回调函数
 * @param   xTimer 定时器句柄
 * @retval  None
 * @note    定时刷新OLED显示
 */
void vOLEDRefreshTimerCallback(TimerHandle_t xTimer);

/**
 * @brief   系统监控定时器回调函数
 * @param   xTimer 定时器句柄
 * @retval  None
 * @note    定时进行系统监控
 */
void vSystemMonitorTimerCallback(TimerHandle_t xTimer);

/**
 * @brief   ESP8266心跳定时器回调函数
 * @param   xTimer 定时器句柄
 * @retval  None
 * @note    定时发送心跳数据
 */
void vESP8266HeartbeatTimerCallback(TimerHandle_t xTimer);

/* 系统管理函数声明 */

/**
 * @brief   设置系统状态
 * @param   newState 新的系统状态
 * @retval  None
 * @note    线程安全的状态设置函数
 */
void System_SetState(SystemState_t newState);

/**
 * @brief   获取系统状态
 * @param   None
 * @retval  SystemState_t 当前系统状态
 * @note    线程安全的状态获取函数
 */
SystemState_t System_GetState(void);

/**
 * @brief   更新传感器数据
 * @param   pData 传感器数据指针
 * @retval  None
 * @note    更新全局传感器数据
 */
void System_UpdateSensorData(SensorData_t *pData);

/**
 * @brief   获取传感器数据
 * @param   pData 传感器数据指针
 * @retval  None
 * @note    获取当前传感器数据
 */
void System_GetSensorData(SensorData_t *pData);

/**
 * @brief   处理报警信息
 * @param   pAlarmInfo 报警信息指针
 * @retval  None
 * @note    处理报警逻辑
 */
void System_ProcessAlarm(AlarmInfo_t *pAlarmInfo);

/**
 * @brief   发送数据到ESP8266
 * @param   pData ESP8266数据指针
 * @retval  None
 * @note    发送数据到ESP8266模块
 */
void System_SendToESP8266(ESP8266_Data_t *pData);

/**
 * @brief   更新OLED显示
 * @param   pInfo 显示信息指针
 * @retval  None
 * @note    更新OLED显示内容
 */
void System_UpdateOLEDDisplay(DisplayInfo_t *pInfo);

/**
 * @brief   系统错误处理
 * @param   errorCode 错误代码
 * @retval  None
 * @note    处理系统错误
 */
void System_HandleError(uint32_t errorCode);

/**
 * @brief   检查系统健康状态
 * @param   None
 * @retval  None
 * @note    检查系统各模块健康状态
 */
void System_CheckSystemHealth(void);

/**
 * @brief   进入安全模式
 * @param   None
 * @retval  None
 * @note    系统进入安全模式
 */
void System_EnterSafeMode(void);

/**
 * @brief   获取系统统计信息
 * @param   pStats 统计信息指针
 * @retval  None
 * @note    获取系统运行统计信息
 */
void System_GetStats(SystemStats_t *pStats);

/**
 * @brief   重置系统统计信息
 * @param   None
 * @retval  None
 * @note    重置系统统计计数器
 */
void System_ResetStats(void);

/* 钩子函数声明 */

/**
 * @brief   内存分配失败钩子函数
 * @param   None
 * @retval  None
 * @note    当内存分配失败时调用
 */
void vApplicationMallocFailedHook(void);

/**
 * @brief   堆栈溢出钩子函数
 * @param   xTask 任务句柄
 * @param   pcTaskName 任务名称
 * @retval  None
 * @note    当任务堆栈溢出时调用
 */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName);

/**
 * @brief   空闲任务钩子函数
 * @param   None
 * @retval  None
 * @note    空闲任务执行时调用
 */
void vApplicationIdleHook(void);

/**
 * @brief   时钟节拍钩子函数
 * @param   None
 * @retval  None
 * @note    每个时钟节拍调用
 */
void vApplicationTickHook(void);

/* 运行时统计函数声明 */

/**
 * @brief   配置运行时统计定时器
 * @param   None
 * @retval  None
 * @note    初始化运行时统计功能
 */
void vConfigureTimerForRunTimeStats(void);

/**
 * @brief   获取运行时计数器值
 * @param   None
 * @retval  unsigned long 计数器值
 * @note    获取当前运行时计数器值
 */
unsigned long ulGetRunTimeCounterValue(void);

/* 调试和诊断函数声明 */

/**
 * @brief   打印任务信息
 * @param   None
 * @retval  None
 * @note    打印所有任务的状态信息
 */
void Debug_PrintTaskInfo(void);

/**
 * @brief   打印系统信息
 * @param   None
 * @retval  None
 * @note    打印系统运行信息
 */
void Debug_PrintSystemInfo(void);

/**
 * @brief   打印内存使用信息
 * @param   None
 * @retval  None
 * @note    打印内存使用情况
 */
void Debug_PrintMemoryInfo(void);

#ifdef __cplusplus
}
#endif

#endif /* __FREERTOS_TASKS_H */