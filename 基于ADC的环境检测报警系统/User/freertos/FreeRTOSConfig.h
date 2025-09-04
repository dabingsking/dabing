/**
 * @file    FreeRTOSConfig.h
 * @brief   FreeRTOS配置文件 - 环境检测报警系统专用配置
 * @author  环境检测系统开发团队
 * @date    2025-01-15
 * @version v1.0.0
 * 
 * @note    本配置文件针对STM32F103C8T6进行优化，适配环境检测报警系统
 *          系统时钟：72MHz，支持多任务调度、队列、信号量等功能
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

/*-----------------------------------------------------------
 * 应用程序特定定义
 *
 * 这些定义应该根据应用程序的需求进行调整
 * 详细信息请参考 FreeRTOS.org 网站上的文档页面
 *----------------------------------------------------------*/

/* 基本配置 */
#define configUSE_PREEMPTION                    1           // 使用抢占式调度
#define configUSE_IDLE_HOOK                     0           // 不使用空闲任务钩子
#define configUSE_TICK_HOOK                     0           // 不使用时钟节拍钩子
#define configCPU_CLOCK_HZ                      72000000    // CPU时钟频率 72MHz
#define configTICK_RATE_HZ                      1000        // 时钟节拍频率 1000Hz (1ms)
#define configMAX_PRIORITIES                    5           // 最大优先级数量
#define configMINIMAL_STACK_SIZE                128         // 最小堆栈大小(字)
#define configTOTAL_HEAP_SIZE                   8192        // 总堆大小(字节) 8KB
#define configMAX_TASK_NAME_LEN                 16          // 任务名称最大长度
#define configUSE_TRACE_FACILITY                1           // 启用跟踪功能
#define configUSE_16_BIT_TICKS                  0           // 使用32位时钟节拍计数器
#define configIDLE_SHOULD_YIELD                 1           // 空闲任务让出CPU

/* 内存管理配置 */
#define configUSE_MALLOC_FAILED_HOOK            1           // 使用内存分配失败钩子
#define configCHECK_FOR_STACK_OVERFLOW          2           // 堆栈溢出检查方法2
#define configUSE_APPLICATION_TASK_TAG          0           // 不使用应用任务标签

/* 任务管理配置 */
#define configUSE_MUTEXES                       1           // 使用互斥量
#define configQUEUE_REGISTRY_SIZE               8           // 队列注册表大小
#define configUSE_RECURSIVE_MUTEXES             1           // 使用递归互斥量
#define configUSE_COUNTING_SEMAPHORES           1           // 使用计数信号量
#define configUSE_ALTERNATIVE_API               0           // 不使用替代API

/* 软件定时器配置 */
#define configUSE_TIMERS                        1           // 使用软件定时器
#define configTIMER_TASK_PRIORITY               3           // 定时器任务优先级
#define configTIMER_QUEUE_LENGTH                10          // 定时器队列长度
#define configTIMER_TASK_STACK_DEPTH            configMINIMAL_STACK_SIZE * 2

/* 协程配置 */
#define configUSE_CO_ROUTINES                   0           // 不使用协程
#define configMAX_CO_ROUTINE_PRIORITIES         2           // 协程最大优先级

/* 可选函数包含配置 */
#define INCLUDE_vTaskPrioritySet                1           // 包含设置任务优先级函数
#define INCLUDE_uxTaskPriorityGet               1           // 包含获取任务优先级函数
#define INCLUDE_vTaskDelete                     1           // 包含删除任务函数
#define INCLUDE_vTaskCleanUpResources           0           // 不包含任务清理资源函数
#define INCLUDE_vTaskSuspend                    1           // 包含挂起任务函数
#define INCLUDE_vTaskDelayUntil                 1           // 包含延时到指定时间函数
#define INCLUDE_vTaskDelay                      1           // 包含延时函数
#define INCLUDE_xTaskGetSchedulerState          1           // 包含获取调度器状态函数
#define INCLUDE_xTimerPendFunctionCall          1           // 包含定时器挂起函数调用
#define INCLUDE_xTaskGetCurrentTaskHandle       1           // 包含获取当前任务句柄函数
#define INCLUDE_uxTaskGetStackHighWaterMark     1           // 包含获取任务堆栈高水位标记函数
#define INCLUDE_xTaskGetIdleTaskHandle          1           // 包含获取空闲任务句柄函数

/* Cortex-M特定定义 */
#ifdef __NVIC_PRIO_BITS
    /* __BVIC_PRIO_BITS 在 CMSIS 中定义 */
    #define configPRIO_BITS         __NVIC_PRIO_BITS
#else
    #define configPRIO_BITS         4        // STM32F103 使用4位优先级
#endif

/* 中断优先级配置 */
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY         15      // 最低中断优先级
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY    5       // 系统调用最大中断优先级

/* 将优先级值映射到硬件 */
#define configKERNEL_INTERRUPT_PRIORITY         ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY    ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS) )

/* 中断服务程序宏定义 */
#define configASSERT( x ) if( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); for( ;; ); }

/* 环境检测系统特定配置 */
#define configENVIRON_MONITOR_TASK_PRIORITY     4           // 环境监测任务优先级(最高)
#define configADC_TASK_PRIORITY                 3           // ADC采集任务优先级
#define configOLED_TASK_PRIORITY                2           // OLED显示任务优先级
#define configALARM_TASK_PRIORITY               4           // 报警任务优先级(最高)
#define configESP8266_TASK_PRIORITY             2           // ESP8266通信任务优先级
#define configSYSTEM_MONITOR_TASK_PRIORITY      1           // 系统监控任务优先级(最低)

/* 任务堆栈大小定义 */
#define configENVIRON_MONITOR_STACK_SIZE        256         // 环境监测任务堆栈
#define configADC_TASK_STACK_SIZE               256         // ADC采集任务堆栈
#define configOLED_TASK_STACK_SIZE              512         // OLED显示任务堆栈(需要更多空间)
#define configALARM_TASK_STACK_SIZE             128         // 报警任务堆栈
#define configESP8266_TASK_STACK_SIZE           512         // ESP8266通信任务堆栈
#define configSYSTEM_MONITOR_STACK_SIZE         128         // 系统监控任务堆栈

/* 队列和信号量配置 */
#define configADC_QUEUE_LENGTH                  10          // ADC数据队列长度
#define configALARM_QUEUE_LENGTH                5           // 报警队列长度
#define configOLED_QUEUE_LENGTH                 8           // OLED显示队列长度
#define configESP8266_QUEUE_LENGTH              5           // ESP8266数据队列长度

/* 定时器配置 */
#define configADC_SAMPLE_TIMER_PERIOD           100         // ADC采样定时器周期(ms)
#define configOLED_REFRESH_TIMER_PERIOD         500         // OLED刷新定时器周期(ms)
#define configSYSTEM_MONITOR_TIMER_PERIOD       1000        // 系统监控定时器周期(ms)
#define configESP8266_HEARTBEAT_TIMER_PERIOD    30000       // ESP8266心跳定时器周期(ms)

/* 调试配置 */
#define configGENERATE_RUN_TIME_STATS           1           // 生成运行时统计信息
#define configUSE_STATS_FORMATTING_FUNCTIONS    1           // 使用统计格式化函数

/* 运行时统计时钟配置 */
extern void vConfigureTimerForRunTimeStats(void);
extern unsigned long ulGetRunTimeCounterValue(void);
#define portCONFIGURE_TIMER_FOR_RUN_TIME_STATS() vConfigureTimerForRunTimeStats()
#define portGET_RUN_TIME_COUNTER_VALUE() ulGetRunTimeCounterValue()

/* 钩子函数声明 */
void vApplicationMallocFailedHook(void);
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName);

#ifdef __cplusplus
}
#endif

#endif /* FREERTOS_CONFIG_H */