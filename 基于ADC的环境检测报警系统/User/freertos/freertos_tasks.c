/**
 * @file    freertos_tasks.c
 * @brief   FreeRTOS任务管理实现 - 环境检测报警系统
 * @author  环境检测系统开发团队
 * @date    2025-01-15
 * @version v1.0.0
 * 
 * @note    本文件实现FreeRTOS任务管理功能和系统控制
 */

/* 包含文件 */
#include "freertos_tasks.h"
#include "freertos_core.h"
#include "stm32f10x.h"
#include <string.h>
#include <stdio.h>

/* 私有变量 */
static uint8_t s_tasksInitialized = 0;          // 任务初始化标志
static uint8_t s_schedulerStarted = 0;          // 调度器启动标志
static SystemStats_t s_systemStats = {0};      // 系统统计信息

/* 私有函数声明 */
static void InitializeSystemStats(void);
static void UpdateSystemStats(void);
static BaseType_t CreateAllTasks(void);
static BaseType_t CreateAllQueues(void);
static BaseType_t CreateAllSemaphores(void);
static BaseType_t CreateAllTimers(void);
static void StartAllTimers(void);

/**
 * @brief   初始化所有FreeRTOS任务
 * @param   None
 * @retval  None
 * @note    创建所有任务、队列、信号量和定时器
 */
void Tasks_Init(void)
{
    BaseType_t xReturn = pdPASS;
    
    /* 检查是否已经初始化 */
    if (s_tasksInitialized) {
        return;
    }
    
    /* 初始化系统统计信息 */
    InitializeSystemStats();
    
    /* 创建队列 */
    xReturn = CreateAllQueues();
    if (xReturn != pdPASS) {
        System_HandleError(0x10);
        return;
    }
    
    /* 创建信号量 */
    xReturn = CreateAllSemaphores();
    if (xReturn != pdPASS) {
        System_HandleError(0x11);
        return;
    }
    
    /* 创建事件组 */
    xSystemEventGroup = xEventGroupCreate();
    if (xSystemEventGroup == NULL) {
        System_HandleError(0x12);
        return;
    }
    
    /* 创建任务 */
    xReturn = CreateAllTasks();
    if (xReturn != pdPASS) {
        System_HandleError(0x13);
        return;
    }
    
    /* 创建定时器 */
    xReturn = CreateAllTimers();
    if (xReturn != pdPASS) {
        System_HandleError(0x14);
        return;
    }
    
    /* 设置初始化完成标志 */
    s_tasksInitialized = 1;
    
    /* 设置系统状态为正常 */
    System_SetState(SYSTEM_STATE_NORMAL);
}

/**
 * @brief   启动FreeRTOS调度器
 * @param   None
 * @retval  None
 * @note    启动多任务调度
 */
void Tasks_Start(void)
{
    /* 检查任务是否已初始化 */
    if (!s_tasksInitialized) {
        System_HandleError(0x20);
        return;
    }
    
    /* 启动定时器 */
    StartAllTimers();
    
    /* 设置调度器启动标志 */
    s_schedulerStarted = 1;
    
    /* 启动调度器 */
    vTaskStartScheduler();
    
    /* 如果执行到这里，说明调度器启动失败 */
    System_HandleError(0x21);
}

/**
 * @brief   挂起所有用户任务
 * @param   None
 * @retval  None
 * @note    用于系统维护或低功耗模式
 */
void Tasks_SuspendAll(void)
{
    if (s_schedulerStarted) {
        /* 挂起所有用户任务 */
        if (xEnvironMonitorTaskHandle != NULL) {
            vTaskSuspend(xEnvironMonitorTaskHandle);
        }
        if (xADCTaskHandle != NULL) {
            vTaskSuspend(xADCTaskHandle);
        }
        if (xOLEDTaskHandle != NULL) {
            vTaskSuspend(xOLEDTaskHandle);
        }
        if (xAlarmTaskHandle != NULL) {
            vTaskSuspend(xAlarmTaskHandle);
        }
        if (xESP8266TaskHandle != NULL) {
            vTaskSuspend(xESP8266TaskHandle);
        }
        if (xSystemMonitorTaskHandle != NULL) {
            vTaskSuspend(xSystemMonitorTaskHandle);
        }
        
        /* 停止所有定时器 */
        if (xADCSampleTimer != NULL) {
            xTimerStop(xADCSampleTimer, 0);
        }
        if (xOLEDRefreshTimer != NULL) {
            xTimerStop(xOLEDRefreshTimer, 0);
        }
        if (xSystemMonitorTimer != NULL) {
            xTimerStop(xSystemMonitorTimer, 0);
        }
        if (xESP8266HeartbeatTimer != NULL) {
            xTimerStop(xESP8266HeartbeatTimer, 0);
        }
    }
}

/**
 * @brief   恢复所有用户任务
 * @param   None
 * @retval  None
 * @note    从挂起状态恢复任务
 */
void Tasks_ResumeAll(void)
{
    if (s_schedulerStarted) {
        /* 恢复所有用户任务 */
        if (xEnvironMonitorTaskHandle != NULL) {
            vTaskResume(xEnvironMonitorTaskHandle);
        }
        if (xADCTaskHandle != NULL) {
            vTaskResume(xADCTaskHandle);
        }
        if (xOLEDTaskHandle != NULL) {
            vTaskResume(xOLEDTaskHandle);
        }
        if (xAlarmTaskHandle != NULL) {
            vTaskResume(xAlarmTaskHandle);
        }
        if (xESP8266TaskHandle != NULL) {
            vTaskResume(xESP8266TaskHandle);
        }
        if (xSystemMonitorTaskHandle != NULL) {
            vTaskResume(xSystemMonitorTaskHandle);
        }
        
        /* 重新启动所有定时器 */
        StartAllTimers();
    }
}

/**
 * @brief   删除所有用户任务
 * @param   None
 * @retval  None
 * @note    系统关闭时使用
 */
void Tasks_DeleteAll(void)
{
    /* 停止所有定时器 */
    if (xADCSampleTimer != NULL) {
        xTimerStop(xADCSampleTimer, 0);
        xTimerDelete(xADCSampleTimer, 0);
        xADCSampleTimer = NULL;
    }
    if (xOLEDRefreshTimer != NULL) {
        xTimerStop(xOLEDRefreshTimer, 0);
        xTimerDelete(xOLEDRefreshTimer, 0);
        xOLEDRefreshTimer = NULL;
    }
    if (xSystemMonitorTimer != NULL) {
        xTimerStop(xSystemMonitorTimer, 0);
        xTimerDelete(xSystemMonitorTimer, 0);
        xSystemMonitorTimer = NULL;
    }
    if (xESP8266HeartbeatTimer != NULL) {
        xTimerStop(xESP8266HeartbeatTimer, 0);
        xTimerDelete(xESP8266HeartbeatTimer, 0);
        xESP8266HeartbeatTimer = NULL;
    }
    
    /* 删除所有任务 */
    if (xEnvironMonitorTaskHandle != NULL) {
        vTaskDelete(xEnvironMonitorTaskHandle);
        xEnvironMonitorTaskHandle = NULL;
    }
    if (xADCTaskHandle != NULL) {
        vTaskDelete(xADCTaskHandle);
        xADCTaskHandle = NULL;
    }
    if (xOLEDTaskHandle != NULL) {
        vTaskDelete(xOLEDTaskHandle);
        xOLEDTaskHandle = NULL;
    }
    if (xAlarmTaskHandle != NULL) {
        vTaskDelete(xAlarmTaskHandle);
        xAlarmTaskHandle = NULL;
    }
    if (xESP8266TaskHandle != NULL) {
        vTaskDelete(xESP8266TaskHandle);
        xESP8266TaskHandle = NULL;
    }
    if (xSystemMonitorTaskHandle != NULL) {
        vTaskDelete(xSystemMonitorTaskHandle);
        xSystemMonitorTaskHandle = NULL;
    }
    
    /* 删除队列 */
    if (xADCDataQueue != NULL) {
        vQueueDelete(xADCDataQueue);
        xADCDataQueue = NULL;
    }
    if (xAlarmQueue != NULL) {
        vQueueDelete(xAlarmQueue);
        xAlarmQueue = NULL;
    }
    if (xOLEDQueue != NULL) {
        vQueueDelete(xOLEDQueue);
        xOLEDQueue = NULL;
    }
    if (xESP8266Queue != NULL) {
        vQueueDelete(xESP8266Queue);
        xESP8266Queue = NULL;
    }
    
    /* 删除信号量 */
    if (xADCMutex != NULL) {
        vSemaphoreDelete(xADCMutex);
        xADCMutex = NULL;
    }
    if (xOLEDMutex != NULL) {
        vSemaphoreDelete(xOLEDMutex);
        xOLEDMutex = NULL;
    }
    if (xESP8266Mutex != NULL) {
        vSemaphoreDelete(xESP8266Mutex);
        xESP8266Mutex = NULL;
    }
    if (xSystemStateMutex != NULL) {
        vSemaphoreDelete(xSystemStateMutex);
        xSystemStateMutex = NULL;
    }
    if (xADCCompleteSemaphore != NULL) {
        vSemaphoreDelete(xADCCompleteSemaphore);
        xADCCompleteSemaphore = NULL;
    }
    if (xAlarmTriggerSemaphore != NULL) {
        vSemaphoreDelete(xAlarmTriggerSemaphore);
        xAlarmTriggerSemaphore = NULL;
    }
    if (xESP8266ReadySemaphore != NULL) {
        vSemaphoreDelete(xESP8266ReadySemaphore);
        xESP8266ReadySemaphore = NULL;
    }
    
    /* 删除事件组 */
    if (xSystemEventGroup != NULL) {
        vEventGroupDelete(xSystemEventGroup);
        xSystemEventGroup = NULL;
    }
    
    /* 重置标志 */
    s_tasksInitialized = 0;
    s_schedulerStarted = 0;
}

/**
 * @brief   获取传感器数据
 * @param   pData 传感器数据指针
 * @retval  None
 * @note    获取当前传感器数据
 */
void System_GetSensorData(SensorData_t *pData)
{
    if (pData != NULL) {
        memcpy(pData, &g_currentSensorData, sizeof(SensorData_t));
    }
}

/**
 * @brief   获取系统统计信息
 * @param   pStats 统计信息指针
 * @retval  None
 * @note    获取系统运行统计信息
 */
void System_GetStats(SystemStats_t *pStats)
{
    if (pStats != NULL) {
        /* 更新统计信息 */
        UpdateSystemStats();
        
        /* 复制统计信息 */
        memcpy(pStats, &s_systemStats, sizeof(SystemStats_t));
    }
}

/**
 * @brief   重置系统统计信息
 * @param   None
 * @retval  None
 * @note    重置系统统计计数器
 */
void System_ResetStats(void)
{
    memset(&s_systemStats, 0, sizeof(SystemStats_t));
    InitializeSystemStats();
}

/* 钩子函数实现 */
void vApplicationIdleHook(void)
{
    /* 空闲任务钩子 - 可以在这里实现低功耗模式 */
    __WFI(); // 等待中断
}

void vApplicationTickHook(void)
{
    /* 时钟节拍钩子 - 每个时钟节拍调用 */
    static uint32_t tickCount = 0;
    
    tickCount++;
    
    /* 每1000个时钟节拍更新一次统计信息 */
    if (tickCount >= 1000) {
        tickCount = 0;
        s_systemStats.total_runtime++;
    }
}

/* 调试和诊断函数实现 */
void Debug_PrintTaskInfo(void)
{
    /* 打印任务信息 */
    char buffer[256];
    
    sprintf(buffer, "\r\n=== Task Information ===\r\n");
    // TODO: 实现串口输出
    
    sprintf(buffer, "EnvironMonitor: %s\r\n", 
            (xEnvironMonitorTaskHandle != NULL) ? "Running" : "Stopped");
    // TODO: 实现串口输出
    
    sprintf(buffer, "ADC Task: %s\r\n", 
            (xADCTaskHandle != NULL) ? "Running" : "Stopped");
    // TODO: 实现串口输出
    
    sprintf(buffer, "OLED Task: %s\r\n", 
            (xOLEDTaskHandle != NULL) ? "Running" : "Stopped");
    // TODO: 实现串口输出
    
    sprintf(buffer, "Alarm Task: %s\r\n", 
            (xAlarmTaskHandle != NULL) ? "Running" : "Stopped");
    // TODO: 实现串口输出
    
    sprintf(buffer, "ESP8266 Task: %s\r\n", 
            (xESP8266TaskHandle != NULL) ? "Running" : "Stopped");
    // TODO: 实现串口输出
    
    sprintf(buffer, "System Monitor: %s\r\n", 
            (xSystemMonitorTaskHandle != NULL) ? "Running" : "Stopped");
    // TODO: 实现串口输出
}

void Debug_PrintSystemInfo(void)
{
    /* 打印系统信息 */
    char buffer[256];
    SystemStats_t stats;
    
    System_GetStats(&stats);
    
    sprintf(buffer, "\r\n=== System Information ===\r\n");
    // TODO: 实现串口输出
    
    sprintf(buffer, "System State: %d\r\n", g_systemState);
    // TODO: 实现串口输出
    
    sprintf(buffer, "Runtime: %lu seconds\r\n", stats.total_runtime);
    // TODO: 实现串口输出
    
    sprintf(buffer, "ADC Samples: %lu\r\n", stats.adc_sample_count);
    // TODO: 实现串口输出
    
    sprintf(buffer, "Alarm Count: %lu\r\n", stats.alarm_count);
    // TODO: 实现串口输出
    
    sprintf(buffer, "Error Count: %lu\r\n", stats.error_count);
    // TODO: 实现串口输出
}

void Debug_PrintMemoryInfo(void)
{
    /* 打印内存使用信息 */
    char buffer[256];
    size_t freeHeapSize = xPortGetFreeHeapSize();
    size_t minEverFreeHeapSize = xPortGetMinimumEverFreeHeapSize();
    
    sprintf(buffer, "\r\n=== Memory Information ===\r\n");
    // TODO: 实现串口输出
    
    sprintf(buffer, "Free Heap: %u bytes\r\n", (unsigned int)freeHeapSize);
    // TODO: 实现串口输出
    
    sprintf(buffer, "Min Free Heap: %u bytes\r\n", (unsigned int)minEverFreeHeapSize);
    // TODO: 实现串口输出
    
    /* 打印各任务堆栈使用情况 */
    if (xADCTaskHandle != NULL) {
        UBaseType_t uxHighWaterMark = uxTaskGetStackHighWaterMark(xADCTaskHandle);
        sprintf(buffer, "ADC Task Stack: %u words remaining\r\n", 
                (unsigned int)uxHighWaterMark);
        // TODO: 实现串口输出
    }
    
    if (xOLEDTaskHandle != NULL) {
        UBaseType_t uxHighWaterMark = uxTaskGetStackHighWaterMark(xOLEDTaskHandle);
        sprintf(buffer, "OLED Task Stack: %u words remaining\r\n", 
                (unsigned int)uxHighWaterMark);
        // TODO: 实现串口输出
    }
}

/* 私有函数实现 */
static void InitializeSystemStats(void)
{
    memset(&s_systemStats, 0, sizeof(SystemStats_t));
    s_systemStats.free_heap_size = xPortGetFreeHeapSize();
}

static void UpdateSystemStats(void)
{
    s_systemStats.free_heap_size = xPortGetFreeHeapSize();
    s_systemStats.total_runtime = g_systemRunTime;
    
    /* 计算CPU使用率 (简化实现) */
    static uint32_t lastIdleTime = 0;
    uint32_t currentIdleTime = 0; // TODO: 实现空闲时间统计
    
    if (currentIdleTime > lastIdleTime) {
        uint32_t idleDelta = currentIdleTime - lastIdleTime;
        s_systemStats.cpu_usage = (uint16_t)(100 - (idleDelta * 100 / 1000));
    }
    lastIdleTime = currentIdleTime;
}

static BaseType_t CreateAllTasks(void)
{
    BaseType_t xReturn = pdPASS;
    
    /* 创建环境监测任务 */
    xReturn = xTaskCreate(vEnvironMonitorTask,
                         "EnvironMonitor",
                         ENVIRON_MONITOR_STACK_SIZE,
                         NULL,
                         ENVIRON_MONITOR_PRIORITY,
                         &xEnvironMonitorTaskHandle);
    if (xReturn != pdPASS) return xReturn;
    
    /* 创建ADC采集任务 */
    xReturn = xTaskCreate(vADCTask,
                         "ADCTask",
                         ADC_TASK_STACK_SIZE,
                         NULL,
                         ADC_TASK_PRIORITY,
                         &xADCTaskHandle);
    if (xReturn != pdPASS) return xReturn;
    
    /* 创建OLED显示任务 */
    xReturn = xTaskCreate(vOLEDTask,
                         "OLEDTask",
                         OLED_TASK_STACK_SIZE,
                         NULL,
                         OLED_TASK_PRIORITY,
                         &xOLEDTaskHandle);
    if (xReturn != pdPASS) return xReturn;
    
    /* 创建报警任务 */
    xReturn = xTaskCreate(vAlarmTask,
                         "AlarmTask",
                         ALARM_TASK_STACK_SIZE,
                         NULL,
                         ALARM_TASK_PRIORITY,
                         &xAlarmTaskHandle);
    if (xReturn != pdPASS) return xReturn;
    
    /* 创建ESP8266通信任务 */
    xReturn = xTaskCreate(vESP8266Task,
                         "ESP8266Task",
                         ESP8266_TASK_STACK_SIZE,
                         NULL,
                         ESP8266_TASK_PRIORITY,
                         &xESP8266TaskHandle);
    if (xReturn != pdPASS) return xReturn;
    
    /* 创建系统监控任务 */
    xReturn = xTaskCreate(vSystemMonitorTask,
                         "SystemMonitor",
                         SYSTEM_MONITOR_STACK_SIZE,
                         NULL,
                         SYSTEM_MONITOR_PRIORITY,
                         &xSystemMonitorTaskHandle);
    
    return xReturn;
}

static BaseType_t CreateAllQueues(void)
{
    /* 创建ADC数据队列 */
    xADCDataQueue = xQueueCreate(ADC_DATA_QUEUE_LENGTH, sizeof(SensorData_t));
    if (xADCDataQueue == NULL) return pdFAIL;
    
    /* 创建报警队列 */
    xAlarmQueue = xQueueCreate(ALARM_QUEUE_LENGTH, sizeof(AlarmInfo_t));
    if (xAlarmQueue == NULL) return pdFAIL;
    
    /* 创建OLED显示队列 */
    xOLEDQueue = xQueueCreate(OLED_QUEUE_LENGTH, sizeof(DisplayInfo_t));
    if (xOLEDQueue == NULL) return pdFAIL;
    
    /* 创建ESP8266数据队列 */
    xESP8266Queue = xQueueCreate(ESP8266_QUEUE_LENGTH, sizeof(ESP8266_Data_t));
    if (xESP8266Queue == NULL) return pdFAIL;
    
    return pdPASS;
}

static BaseType_t CreateAllSemaphores(void)
{
    /* 创建互斥量 */
    xADCMutex = xSemaphoreCreateMutex();
    if (xADCMutex == NULL) return pdFAIL;
    
    xOLEDMutex = xSemaphoreCreateMutex();
    if (xOLEDMutex == NULL) return pdFAIL;
    
    xESP8266Mutex = xSemaphoreCreateMutex();
    if (xESP8266Mutex == NULL) return pdFAIL;
    
    xSystemStateMutex = xSemaphoreCreateMutex();
    if (xSystemStateMutex == NULL) return pdFAIL;
    
    /* 创建二进制信号量 */
    xADCCompleteSemaphore = xSemaphoreCreateBinary();
    if (xADCCompleteSemaphore == NULL) return pdFAIL;
    
    xAlarmTriggerSemaphore = xSemaphoreCreateBinary();
    if (xAlarmTriggerSemaphore == NULL) return pdFAIL;
    
    xESP8266ReadySemaphore = xSemaphoreCreateBinary();
    if (xESP8266ReadySemaphore == NULL) return pdFAIL;
    
    return pdPASS;
}

static BaseType_t CreateAllTimers(void)
{
    /* 创建ADC采样定时器 */
    xADCSampleTimer = xTimerCreate("ADCSampleTimer",
                                  pdMS_TO_TICKS(ADC_SAMPLE_TIMER_PERIOD),
                                  pdTRUE,
                                  (void *)0,
                                  vADCSampleTimerCallback);
    if (xADCSampleTimer == NULL) return pdFAIL;
    
    /* 创建OLED刷新定时器 */
    xOLEDRefreshTimer = xTimerCreate("OLEDRefreshTimer",
                                    pdMS_TO_TICKS(OLED_REFRESH_TIMER_PERIOD),
                                    pdTRUE,
                                    (void *)1,
                                    vOLEDRefreshTimerCallback);
    if (xOLEDRefreshTimer == NULL) return pdFAIL;
    
    /* 创建系统监控定时器 */
    xSystemMonitorTimer = xTimerCreate("SystemMonitorTimer",
                                      pdMS_TO_TICKS(SYSTEM_MONITOR_TIMER_PERIOD),
                                      pdTRUE,
                                      (void *)2,
                                      vSystemMonitorTimerCallback);
    if (xSystemMonitorTimer == NULL) return pdFAIL;
    
    /* 创建ESP8266心跳定时器 */
    xESP8266HeartbeatTimer = xTimerCreate("ESP8266HeartbeatTimer",
                                         pdMS_TO_TICKS(ESP8266_HEARTBEAT_TIMER_PERIOD),
                                         pdTRUE,
                                         (void *)3,
                                         vESP8266HeartbeatTimerCallback);
    if (xESP8266HeartbeatTimer == NULL) return pdFAIL;
    
    return pdPASS;
}

static void StartAllTimers(void)
{
    /* 启动所有定时器 */
    if (xADCSampleTimer != NULL) {
        xTimerStart(xADCSampleTimer, 0);
    }
    if (xOLEDRefreshTimer != NULL) {
        xTimerStart(xOLEDRefreshTimer, 0);
    }
    if (xSystemMonitorTimer != NULL) {
        xTimerStart(xSystemMonitorTimer, 0);
    }
    if (xESP8266HeartbeatTimer != NULL) {
        xTimerStart(xESP8266HeartbeatTimer, 0);
    }
}