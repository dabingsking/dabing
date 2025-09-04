/**
  ******************************************************************************
  * @file    app_led.h
  * @author  DaBing
  * @version V1.0
  * @date    2025
  * @brief   LED应用层 - 头文件
  ******************************************************************************
  * @attention
  * LED应用层模块，提供LED状态管理和任务调度功能
  ******************************************************************************
  */

#ifndef __APP_LED_H
#define __APP_LED_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "stm32f10x.h"
#include "../../User/led/bsp_gpio_led.h"

/* LED任务状态枚举 */
typedef enum {
    LED_TASK_IDLE = 0,      // 任务空闲
    LED_TASK_RUNNING,       // 任务运行中
    LED_TASK_PAUSED         // 任务暂停
} LED_TaskState_t;

/* LED模式枚举 */
typedef enum {
    LED_MODE_OFF = 0,       // 关闭
    LED_MODE_ON,            // 常亮
    LED_MODE_BLINK,         // 闪烁
    LED_MODE_BREATH,        // 呼吸灯
    LED_MODE_FAST_BLINK     // 快速闪烁
} LED_Mode_t;

/* LED任务控制结构体 */
typedef struct {
    uint32_t timer;         // 定时器计数
    uint32_t period;        // 周期时间(ms)
    uint8_t flag;           // 任务标志
    LED_TaskState_t state;  // 任务状态
    LED_Mode_t mode;        // LED模式
    uint8_t brightness;     // 亮度(0-100)
} LED_TaskControl_t;

/* 导出变量 */
extern LED_TaskControl_t program_run_led_task;  // 程序运行指示灯任务
extern LED_TaskControl_t status_led_task;       // 状态指示灯任务
extern LED_TaskControl_t alarm_led_task;        // 报警指示灯任务

/* 函数声明 */

/**
  * @brief  LED应用层初始化
  * @param  None
  * @retval None
  */
void APP_LED_Init(void);

/**
  * @brief  程序运行指示灯任务初始化
  * @param  period 闪烁周期(ms)
  * @retval None
  */
void ProgramRunLed_TaskInit(uint32_t period);

/**
  * @brief  程序运行指示灯任务处理
  * @param  None
  * @retval None
  * @note   在主循环中调用
  */
void ProgramRunLed_Task(void);

/**
  * @brief  状态指示灯任务初始化
  * @param  period 更新周期(ms)
  * @retval None
  */
void StatusLed_TaskInit(uint32_t period);

/**
  * @brief  状态指示灯任务处理
  * @param  None
  * @retval None
  */
void StatusLed_Task(void);

/**
  * @brief  报警指示灯任务初始化
  * @param  period 闪烁周期(ms)
  * @retval None
  */
void AlarmLed_TaskInit(uint32_t period);

/**
  * @brief  报警指示灯任务处理
  * @param  None
  * @retval None
  */
void AlarmLed_Task(void);

/**
  * @brief  设置LED模式
  * @param  led_task LED任务控制结构体指针
  * @param  mode LED模式
  * @retval None
  */
void APP_LED_SetMode(LED_TaskControl_t* led_task, LED_Mode_t mode);

/**
  * @brief  设置LED亮度
  * @param  led_task LED任务控制结构体指针
  * @param  brightness 亮度值(0-100)
  * @retval None
  */
void APP_LED_SetBrightness(LED_TaskControl_t* led_task, uint8_t brightness);

/**
  * @brief  启动LED任务
  * @param  led_task LED任务控制结构体指针
  * @retval None
  */
void APP_LED_StartTask(LED_TaskControl_t* led_task);

/**
  * @brief  停止LED任务
  * @param  led_task LED任务控制结构体指针
  * @retval None
  */
void APP_LED_StopTask(LED_TaskControl_t* led_task);

/**
  * @brief  暂停LED任务
  * @param  led_task LED任务控制结构体指针
  * @retval None
  */
void APP_LED_PauseTask(LED_TaskControl_t* led_task);

/**
  * @brief  恢复LED任务
  * @param  led_task LED任务控制结构体指针
  * @retval None
  */
void APP_LED_ResumeTask(LED_TaskControl_t* led_task);

/**
  * @brief  获取LED任务状态
  * @param  led_task LED任务控制结构体指针
  * @retval LED_TaskState_t 任务状态
  */
LED_TaskState_t APP_LED_GetTaskState(LED_TaskControl_t* led_task);

#ifdef __cplusplus
}
#endif

#endif /* __APP_LED_H */

