/**
 * @file    freertos_core.c
 * @brief   FreeRTOS核心功能实现 - 环境检测报警系统
 * @author  环境检测系统开发团队
 * @date    2025-01-15
 * @version v1.0.0
 * 
 * @note    本文件实现FreeRTOS核心功能和环境检测系统的任务管理
 */

/* 包含文件 */
#include "freertos_core.h"
#include "stm32f10x.h"
#include "bsp_adc.h"
#include "bsp_i2c_oled.h"
#include <string.h>
#include <stdio.h>

/* 任务句柄定义 */
TaskHandle_t xEnvironMonitorTaskHandle = NULL;      // 环境监测任务句柄
TaskHandle_t xADCTaskHandle = NULL;                 // ADC采集任务句柄
TaskHandle_t xOLEDTaskHandle = NULL;                // OLED显示任务句柄
TaskHandle_t xAlarmTaskHandle = NULL;               // 报警任务句柄
TaskHandle_t xESP8266TaskHandle = NULL;             // ESP8266通信任务句柄
TaskHandle_t xSystemMonitorTaskHandle = NULL;       // 系统监控任务句柄

/* 队列句柄定义 */
QueueHandle_t xADCDataQueue = NULL;                 // ADC数据队列
QueueHandle_t xAlarmQueue = NULL;                   // 报警队列
QueueHandle_t xOLEDQueue = NULL;                    // OLED显示队列
QueueHandle_t xESP8266Queue = NULL;                 // ESP8266数据队列

/* 信号量句柄定义 */
SemaphoreHandle_t xADCMutex = NULL;                 // ADC互斥量
SemaphoreHandle_t xOLEDMutex = NULL;                // OLED互斥量
SemaphoreHandle_t xESP8266Mutex = NULL;             // ESP8266互斥量
SemaphoreHandle_t xSystemStateMutex = NULL;         // 系统状态互斥量

/* 二进制信号量句柄定义 */
SemaphoreHandle_t xADCCompleteSemaphore = NULL;     // ADC完成信号量
SemaphoreHandle_t xAlarmTriggerSemaphore = NULL;    // 报警触发信号量
SemaphoreHandle_t xESP8266ReadySemaphore = NULL;    // ESP8266就绪信号量

/* 事件组句柄定义 */
EventGroupHandle_t xSystemEventGroup = NULL;        // 系统事件组

/* 定时器句柄定义 */
TimerHandle_t xADCSampleTimer = NULL;               // ADC采样定时器
TimerHandle_t xOLEDRefreshTimer = NULL;             // OLED刷新定时器
TimerHandle_t xSystemMonitorTimer = NULL;           // 系统监控定时器
TimerHandle_t xESP8266HeartbeatTimer = NULL;        // ESP8266心跳定时器

/* 全局变量定义 */
SystemState_t g_systemState = SYSTEM_STATE_INIT;    // 全局系统状态
SensorData_t g_currentSensorData = {0};             // 当前传感器数据
uint32_t g_systemRunTime = 0;                       // 系统运行时间
uint8_t g_alarmEnabled = 1;                         // 报警使能标志

/* 私有变量 */
static uint32_t s_runTimeCounter = 0;               // 运行时计数器
static uint8_t s_systemInitialized = 0;             // 系统初始化标志

/**
 * @brief   FreeRTOS初始化函数
 * @param   None
 * @retval  None
 * @note    创建所有任务、队列、信号量和定时器
 */
void FreeRTOS_Init(void)
{
    BaseType_t xReturn = pdPASS;
    
    /* 创建互斥量 */
    xADCMutex = xSemaphoreCreateMutex();
    xOLEDMutex = xSemaphoreCreateMutex();
    xESP8266Mutex = xSemaphoreCreateMutex();
    xSystemStateMutex = xSemaphoreCreateMutex();
    
    /* 创建二进制信号量 */
    xADCCompleteSemaphore = xSemaphoreCreateBinary();
    xAlarmTriggerSemaphore = xSemaphoreCreateBinary();
    xESP8266ReadySemaphore = xSemaphoreCreateBinary();
    
    /* 创建事件组 */
    xSystemEventGroup = xEventGroupCreate();
    
    /* 创建队列 */
    xADCDataQueue = xQueueCreate(configADC_QUEUE_LENGTH, sizeof(SensorData_t));
    xAlarmQueue = xQueueCreate(configALARM_QUEUE_LENGTH, sizeof(AlarmInfo_t));
    xOLEDQueue = xQueueCreate(configOLED_QUEUE_LENGTH, sizeof(DisplayInfo_t));
    xESP8266Queue = xQueueCreate(configESP8266_QUEUE_LENGTH, sizeof(ESP8266_Data_t));
    
    /* 检查创建结果 */
    if (xADCMutex == NULL || xOLEDMutex == NULL || xESP8266Mutex == NULL ||
        xSystemStateMutex == NULL || xADCCompleteSemaphore == NULL ||
        xAlarmTriggerSemaphore == NULL || xESP8266ReadySemaphore == NULL ||
        xSystemEventGroup == NULL || xADCDataQueue == NULL ||
        xAlarmQueue == NULL || xOLEDQueue == NULL || xESP8266Queue == NULL) {
        /* 创建失败，进入错误处理 */
        System_HandleError(0x01);
        return;
    }
    
    /* 创建任务 */
    xReturn = xTaskCreate(vEnvironMonitorTask,
                         "EnvironMonitor",
                         configENVIRON_MONITOR_STACK_SIZE,
                         NULL,
                         configENVIRON_MONITOR_TASK_PRIORITY,
                         &xEnvironMonitorTaskHandle);
    
    xReturn &= xTaskCreate(vADCTask,
                          "ADCTask",
                          configADC_TASK_STACK_SIZE,
                          NULL,
                          configADC_TASK_PRIORITY,
                          &xADCTaskHandle);
    
    xReturn &= xTaskCreate(vOLEDTask,
                          "OLEDTask",
                          configOLED_TASK_STACK_SIZE,
                          NULL,
                          configOLED_TASK_PRIORITY,
                          &xOLEDTaskHandle);
    
    xReturn &= xTaskCreate(vAlarmTask,
                          "AlarmTask",
                          configALARM_TASK_STACK_SIZE,
                          NULL,
                          configALARM_TASK_PRIORITY,
                          &xAlarmTaskHandle);
    
    xReturn &= xTaskCreate(vESP8266Task,
                          "ESP8266Task",
                          configESP8266_TASK_STACK_SIZE,
                          NULL,
                          configESP8266_TASK_PRIORITY,
                          &xESP8266TaskHandle);
    
    xReturn &= xTaskCreate(vSystemMonitorTask,
                          "SystemMonitor",
                          configSYSTEM_MONITOR_STACK_SIZE,
                          NULL,
                          configSYSTEM_MONITOR_TASK_PRIORITY,
                          &xSystemMonitorTaskHandle);
    
    /* 检查任务创建结果 */
    if (xReturn != pdPASS) {
        System_HandleError(0x02);
        return;
    }
    
    /* 创建软件定时器 */
    xADCSampleTimer = xTimerCreate("ADCSampleTimer",
                                  pdMS_TO_TICKS(configADC_SAMPLE_TIMER_PERIOD),
                                  pdTRUE,
                                  (void *)0,
                                  vADCSampleTimerCallback);
    
    xOLEDRefreshTimer = xTimerCreate("OLEDRefreshTimer",
                                    pdMS_TO_TICKS(configOLED_REFRESH_TIMER_PERIOD),
                                    pdTRUE,
                                    (void *)1,
                                    vOLEDRefreshTimerCallback);
    
    xSystemMonitorTimer = xTimerCreate("SystemMonitorTimer",
                                      pdMS_TO_TICKS(configSYSTEM_MONITOR_TIMER_PERIOD),
                                      pdTRUE,
                                      (void *)2,
                                      vSystemMonitorTimerCallback);
    
    xESP8266HeartbeatTimer = xTimerCreate("ESP8266HeartbeatTimer",
                                         pdMS_TO_TICKS(configESP8266_HEARTBEAT_TIMER_PERIOD),
                                         pdTRUE,
                                         (void *)3,
                                         vESP8266HeartbeatTimerCallback);
    
    /* 检查定时器创建结果 */
    if (xADCSampleTimer == NULL || xOLEDRefreshTimer == NULL ||
        xSystemMonitorTimer == NULL || xESP8266HeartbeatTimer == NULL) {
        System_HandleError(0x03);
        return;
    }
    
    /* 启动定时器 */
    xTimerStart(xADCSampleTimer, 0);
    xTimerStart(xOLEDRefreshTimer, 0);
    xTimerStart(xSystemMonitorTimer, 0);
    xTimerStart(xESP8266HeartbeatTimer, 0);
    
    /* 设置系统初始化完成标志 */
    s_systemInitialized = 1;
    
    /* 设置系统状态为正常 */
    System_SetState(SYSTEM_STATE_NORMAL);
}

/**
 * @brief   FreeRTOS启动函数
 * @param   None
 * @retval  None
 * @note    启动FreeRTOS调度器
 */
void FreeRTOS_Start(void)
{
    if (s_systemInitialized) {
        /* 启动调度器 */
        vTaskStartScheduler();
    } else {
        /* 系统未初始化，进入错误处理 */
        System_HandleError(0x04);
    }
}

/**
 * @brief   环境监测任务
 * @param   pvParameters 任务参数
 * @retval  None
 * @note    主要负责协调各个子任务的工作
 */
void vEnvironMonitorTask(void *pvParameters)
{
    TickType_t xLastWakeTime;
    const TickType_t xFrequency = pdMS_TO_TICKS(1000); // 1秒周期
    
    /* 初始化上次唤醒时间 */
    xLastWakeTime = xTaskGetTickCount();
    
    for (;;) {
        /* 等待下一个周期 */
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
        
        /* 检查系统状态 */
        if (xSemaphoreTake(xSystemStateMutex, portMAX_DELAY) == pdTRUE) {
            switch (g_systemState) {
                case SYSTEM_STATE_NORMAL:
                    /* 正常工作模式 */
                    xEventGroupSetBits(xSystemEventGroup, EVENT_ADC_COMPLETE);
                    break;
                    
                case SYSTEM_STATE_ALARM:
                    /* 报警模式 */
                    xEventGroupSetBits(xSystemEventGroup, EVENT_ALARM_TRIGGERED);
                    break;
                    
                case SYSTEM_STATE_TEST:
                    /* 测试模式 */
                    break;
                    
                case SYSTEM_STATE_ERROR:
                    /* 错误模式 */
                    System_EnterSafeMode();
                    break;
                    
                default:
                    break;
            }
            xSemaphoreGive(xSystemStateMutex);
        }
        
        /* 更新系统运行时间 */
        g_systemRunTime++;
    }
}

/**
 * @brief   ADC采集任务
 * @param   pvParameters 任务参数
 * @retval  None
 * @note    负责ADC数据采集和处理
 */
void vADCTask(void *pvParameters)
{
    SensorData_t sensorData;
    EventBits_t uxBits;
    
    for (;;) {
        /* 等待ADC采样事件 */
        uxBits = xEventGroupWaitBits(xSystemEventGroup,
                                    EVENT_ADC_COMPLETE,
                                    pdTRUE,
                                    pdFALSE,
                                    portMAX_DELAY);
        
        if (uxBits & EVENT_ADC_COMPLETE) {
            /* 获取ADC互斥量 */
            if (xSemaphoreTake(xADCMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                /* 读取传感器数据 */
                sensorData.mq2_value = ADC_GetSensorData(GAS_SENSOR_MQ2);
                sensorData.mq7_value = ADC_GetSensorData(GAS_SENSOR_MQ7);
                sensorData.mq135_value = ADC_GetSensorData(GAS_SENSOR_MQ135);
                sensorData.mq9_value = ADC_GetSensorData(GAS_SENSOR_MQ9);
                sensorData.timestamp = xTaskGetTickCount();
                sensorData.data_valid = 1;
                
                /* 释放ADC互斥量 */
                xSemaphoreGive(xADCMutex);
                
                /* 发送数据到队列 */
                if (xQueueSend(xADCDataQueue, &sensorData, pdMS_TO_TICKS(10)) != pdTRUE) {
                    /* 队列满，丢弃旧数据 */
                    SensorData_t tempData;
                    xQueueReceive(xADCDataQueue, &tempData, 0);
                    xQueueSend(xADCDataQueue, &sensorData, 0);
                }
                
                /* 更新全局传感器数据 */
                System_UpdateSensorData(&sensorData);
                
                /* 检查是否需要报警 */
                if (sensorData.mq2_value > 2000 || sensorData.mq7_value > 1500 ||
                    sensorData.mq135_value > 1800 || sensorData.mq9_value > 1600) {
                    xSemaphoreGive(xAlarmTriggerSemaphore);
                }
            }
        }
    }
}

/**
 * @brief   OLED显示任务
 * @param   pvParameters 任务参数
 * @retval  None
 * @note    负责OLED显示更新
 */
void vOLEDTask(void *pvParameters)
{
    DisplayInfo_t displayInfo;
    TickType_t xLastWakeTime;
    const TickType_t xFrequency = pdMS_TO_TICKS(500); // 500ms周期
    
    /* 初始化OLED */
    OLED_Init();
    
    /* 初始化上次唤醒时间 */
    xLastWakeTime = xTaskGetTickCount();
    
    for (;;) {
        /* 等待下一个周期或队列消息 */
        if (xQueueReceive(xOLEDQueue, &displayInfo, xFrequency) == pdTRUE) {
            /* 收到显示更新消息 */
            if (xSemaphoreTake(xOLEDMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                System_UpdateOLEDDisplay(&displayInfo);
                xSemaphoreGive(xOLEDMutex);
            }
        } else {
            /* 超时，执行定期刷新 */
            if (xSemaphoreTake(xOLEDMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                /* 准备显示信息 */
                displayInfo.sensor_data = g_currentSensorData;
                displayInfo.system_state = g_systemState;
                displayInfo.update_time = xTaskGetTickCount();
                
                System_UpdateOLEDDisplay(&displayInfo);
                xSemaphoreGive(xOLEDMutex);
            }
        }
    }
}

/**
 * @brief   报警任务
 * @param   pvParameters 任务参数
 * @retval  None
 * @note    负责处理报警逻辑
 */
void vAlarmTask(void *pvParameters)
{
    AlarmInfo_t alarmInfo;
    
    for (;;) {
        /* 等待报警触发信号量 */
        if (xSemaphoreTake(xAlarmTriggerSemaphore, portMAX_DELAY) == pdTRUE) {
            /* 检查报警是否使能 */
            if (g_alarmEnabled) {
                /* 处理报警 */
                if (xQueueReceive(xAlarmQueue, &alarmInfo, pdMS_TO_TICKS(10)) == pdTRUE) {
                    System_ProcessAlarm(&alarmInfo);
                } else {
                    /* 没有具体报警信息，使用默认处理 */
                    alarmInfo.alarm_type = 1;
                    alarmInfo.alarm_level = 2;
                    alarmInfo.alarm_time = xTaskGetTickCount();
                    strcpy(alarmInfo.description, "Gas Level High");
                    System_ProcessAlarm(&alarmInfo);
                }
                
                /* 设置系统状态为报警 */
                System_SetState(SYSTEM_STATE_ALARM);
                
                /* 设置报警事件 */
                xEventGroupSetBits(xSystemEventGroup, EVENT_ALARM_TRIGGERED);
            }
        }
    }
}

/**
 * @brief   ESP8266通信任务
 * @param   pvParameters 任务参数
 * @retval  None
 * @note    负责ESP8266通信处理
 */
void vESP8266Task(void *pvParameters)
{
    ESP8266_Data_t esp8266Data;
    TickType_t xLastWakeTime;
    const TickType_t xFrequency = pdMS_TO_TICKS(5000); // 5秒周期
    
    /* 初始化上次唤醒时间 */
    xLastWakeTime = xTaskGetTickCount();
    
    for (;;) {
        /* 等待ESP8266数据或超时 */
        if (xQueueReceive(xESP8266Queue, &esp8266Data, xFrequency) == pdTRUE) {
            /* 处理接收到的数据 */
            if (xSemaphoreTake(xESP8266Mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                /* 处理ESP8266数据 */
                // TODO: 实现ESP8266数据处理逻辑
                xSemaphoreGive(xESP8266Mutex);
            }
        } else {
            /* 超时，发送心跳数据 */
            if (xSemaphoreTake(xESP8266Mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                /* 准备心跳数据 */
                esp8266Data.cmd_type = 0x01; // 心跳命令
                esp8266Data.data_length = sizeof(SensorData_t);
                memcpy(esp8266Data.data, &g_currentSensorData, sizeof(SensorData_t));
                esp8266Data.send_time = xTaskGetTickCount();
                
                System_SendToESP8266(&esp8266Data);
                xSemaphoreGive(xESP8266Mutex);
            }
        }
    }
}

/**
 * @brief   系统监控任务
 * @param   pvParameters 任务参数
 * @retval  None
 * @note    负责系统健康监控
 */
void vSystemMonitorTask(void *pvParameters)
{
    TickType_t xLastWakeTime;
    const TickType_t xFrequency = pdMS_TO_TICKS(10000); // 10秒周期
    
    /* 初始化上次唤醒时间 */
    xLastWakeTime = xTaskGetTickCount();
    
    for (;;) {
        /* 等待下一个周期 */
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
        
        /* 检查系统健康状态 */
        System_CheckSystemHealth();
        
        /* 检查内存使用情况 */
        size_t freeHeapSize = xPortGetFreeHeapSize();
        if (freeHeapSize < 1024) { // 小于1KB时报警
            System_HandleError(0x10);
        }
        
        /* 检查任务堆栈使用情况 */
        UBaseType_t uxHighWaterMark;
        uxHighWaterMark = uxTaskGetStackHighWaterMark(xADCTaskHandle);
        if (uxHighWaterMark < 32) { // 堆栈剩余小于32字时报警
            System_HandleError(0x11);
        }
    }
}

/* 定时器回调函数实现 */
void vADCSampleTimerCallback(TimerHandle_t xTimer)
{
    /* 触发ADC采样 */
    xEventGroupSetBits(xSystemEventGroup, EVENT_ADC_COMPLETE);
}

void vOLEDRefreshTimerCallback(TimerHandle_t xTimer)
{
    /* 触发OLED刷新 */
    xEventGroupSetBits(xSystemEventGroup, EVENT_OLED_UPDATE);
}

void vSystemMonitorTimerCallback(TimerHandle_t xTimer)
{
    /* 系统监控定时器回调 */
    // 在系统监控任务中处理
}

void vESP8266HeartbeatTimerCallback(TimerHandle_t xTimer)
{
    /* ESP8266心跳定时器回调 */
    // 在ESP8266任务中处理
}

/* 系统管理函数实现 */
void System_SetState(SystemState_t newState)
{
    if (xSemaphoreTake(xSystemStateMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        g_systemState = newState;
        xSemaphoreGive(xSystemStateMutex);
    }
}

SystemState_t System_GetState(void)
{
    SystemState_t state = SYSTEM_STATE_ERROR;
    if (xSemaphoreTake(xSystemStateMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        state = g_systemState;
        xSemaphoreGive(xSystemStateMutex);
    }
    return state;
}

void System_UpdateSensorData(SensorData_t *pData)
{
    if (pData != NULL) {
        memcpy(&g_currentSensorData, pData, sizeof(SensorData_t));
    }
}

void System_ProcessAlarm(AlarmInfo_t *pAlarmInfo)
{
    if (pAlarmInfo != NULL) {
        /* 处理报警逻辑 */
        // TODO: 实现具体的报警处理
    }
}

void System_SendToESP8266(ESP8266_Data_t *pData)
{
    if (pData != NULL) {
        /* 发送数据到ESP8266 */
        // TODO: 实现ESP8266通信
    }
}

void System_UpdateOLEDDisplay(DisplayInfo_t *pInfo)
{
    if (pInfo != NULL) {
        /* 更新OLED显示 */
        char buffer[32];
        
        OLED_Clear();
        
        /* 显示标题 */
        OLED_ShowString(0, 0, "Environment Monitor", 6);
        
        /* 显示传感器数据 */
        sprintf(buffer, "MQ2:%d", pInfo->sensor_data.mq2_value);
        OLED_ShowString(0, 16, buffer, 6);
        
        sprintf(buffer, "MQ7:%d", pInfo->sensor_data.mq7_value);
        OLED_ShowString(0, 32, buffer, 6);
        
        sprintf(buffer, "State:%d", pInfo->system_state);
        OLED_ShowString(0, 48, buffer, 6);
    }
}

void System_HandleError(uint32_t errorCode)
{
    /* 错误处理 */
    System_SetState(SYSTEM_STATE_ERROR);
    
    /* 根据错误代码进行处理 */
    switch (errorCode) {
        case 0x01:
            /* FreeRTOS对象创建失败 */
            break;
        case 0x02:
            /* 任务创建失败 */
            break;
        case 0x03:
            /* 定时器创建失败 */
            break;
        case 0x04:
            /* 系统未初始化 */
            break;
        default:
            break;
    }
}

void System_CheckSystemHealth(void)
{
    /* 检查系统健康状态 */
    // TODO: 实现系统健康检查
}

void System_EnterSafeMode(void)
{
    /* 进入安全模式 */
    // TODO: 实现安全模式
}

/* 钩子函数实现 */
void vApplicationMallocFailedHook(void)
{
    /* 内存分配失败钩子 */
    System_HandleError(0x20);
    taskDISABLE_INTERRUPTS();
    for (;;);
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    /* 堆栈溢出钩子 */
    (void)xTask;
    (void)pcTaskName;
    System_HandleError(0x21);
    taskDISABLE_INTERRUPTS();
    for (;;);
}

/* 运行时统计函数实现 */
void vConfigureTimerForRunTimeStats(void)
{
    /* 配置运行时统计定时器 */
    s_runTimeCounter = 0;
}

unsigned long ulGetRunTimeCounterValue(void)
{
    /* 获取运行时计数器值 */
    return s_runTimeCounter++;
}