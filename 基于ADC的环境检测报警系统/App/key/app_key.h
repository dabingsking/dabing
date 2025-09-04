/**
  ******************************************************************************
  * @file    app_key.h
  * @author  DaBing
  * @version V1.0
  * @date    2025
  * @brief   按键应用层 - 头文件
  ******************************************************************************
  * @attention
  * 按键应用层模块，提供按键状态管理和事件处理功能
  ******************************************************************************
  */

#ifndef __APP_KEY_H
#define __APP_KEY_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "stm32f10x.h"
#include "../../User/key/bsp_gpio_key.h"

/* 按键事件枚举 */
typedef enum {
    KEY_EVENT_NONE = 0,         // 无事件
    KEY_EVENT_PRESS,            // 按下事件
    KEY_EVENT_RELEASE,          // 释放事件
    KEY_EVENT_CLICK,            // 单击事件
    KEY_EVENT_DOUBLE_CLICK,     // 双击事件
    KEY_EVENT_LONG_PRESS,       // 长按事件
    KEY_EVENT_LONG_PRESS_HOLD   // 长按保持事件
} KEY_Event_t;

/* 按键状态枚举 */
typedef enum {
    KEY_STATE_IDLE = 0,         // 空闲状态
    KEY_STATE_PRESSED,          // 按下状态
    KEY_STATE_RELEASED,         // 释放状态
    KEY_STATE_LONG_PRESSED      // 长按状态
} KEY_State_t;

/* 按键任务控制结构体 */
typedef struct {
    uint32_t timer;             // 定时器计数
    uint32_t press_time;        // 按下时间计数
    uint32_t release_time;      // 释放时间计数
    uint8_t flag;               // 任务标志
    KEY_State_t state;          // 按键状态
    KEY_Event_t event;          // 按键事件
    uint8_t click_count;        // 点击计数
    uint8_t is_long_pressed;    // 长按标志
    uint8_t last_key_value;     // 上次按键值
    uint8_t current_key_value;  // 当前按键值
} KEY_TaskControl_t;

/* 按键配置参数 */
#define KEY_DEBOUNCE_TIME       20      // 消抖时间(ms)
#define KEY_LONG_PRESS_TIME     1000    // 长按时间(ms)
#define KEY_DOUBLE_CLICK_TIME   300     // 双击间隔时间(ms)
#define KEY_SCAN_PERIOD         10      // 按键扫描周期(ms)

/* 导出变量 */
extern KEY_TaskControl_t key1_task;     // 按键1任务控制
extern KEY_TaskControl_t key2_task;     // 按键2任务控制

/* 函数声明 */

/**
  * @brief  按键应用层初始化
  * @param  None
  * @retval None
  */
void APP_KEY_Init(void);

/**
  * @brief  按键任务初始化
  * @param  key_task 按键任务控制结构体指针
  * @retval None
  */
void KEY_TaskInit(KEY_TaskControl_t* key_task);

/**
  * @brief  按键扫描任务
  * @param  None
  * @retval None
  * @note   在主循环或定时器中调用
  */
void KEY_ScanTask(void);

/**
  * @brief  按键1任务处理
  * @param  None
  * @retval None
  */
void KEY1_Task(void);

/**
  * @brief  按键2任务处理
  * @param  None
  * @retval None
  */
void KEY2_Task(void);

/**
  * @brief  获取按键事件
  * @param  key_task 按键任务控制结构体指针
  * @retval KEY_Event_t 按键事件
  */
KEY_Event_t APP_KEY_GetEvent(KEY_TaskControl_t* key_task);

/**
  * @brief  清除按键事件
  * @param  key_task 按键任务控制结构体指针
  * @retval None
  */
void APP_KEY_ClearEvent(KEY_TaskControl_t* key_task);

/**
  * @brief  获取按键状态
  * @param  key_task 按键任务控制结构体指针
  * @retval KEY_State_t 按键状态
  */
KEY_State_t APP_KEY_GetState(KEY_TaskControl_t* key_task);

/**
  * @brief  检查按键是否按下
  * @param  key_task 按键任务控制结构体指针
  * @retval uint8_t 1-按下，0-未按下
  */
uint8_t APP_KEY_IsPressed(KEY_TaskControl_t* key_task);

/**
  * @brief  检查按键是否长按
  * @param  key_task 按键任务控制结构体指针
  * @retval uint8_t 1-长按，0-非长按
  */
uint8_t APP_KEY_IsLongPressed(KEY_TaskControl_t* key_task);

/**
  * @brief  按键事件回调函数
  * @param  key_id 按键ID（1或2）
  * @param  event 按键事件
  * @retval None
  * @note   用户可重写此函数处理按键事件
  */
void APP_KEY_EventCallback(uint8_t key_id, KEY_Event_t event);

/**
  * @brief  按键1单击事件处理
  * @param  None
  * @retval None
  */
void KEY1_ClickHandler(void);

/**
  * @brief  按键1双击事件处理
  * @param  None
  * @retval None
  */
void KEY1_DoubleClickHandler(void);

/**
  * @brief  按键1长按事件处理
  * @param  None
  * @retval None
  */
void KEY1_LongPressHandler(void);

/**
  * @brief  按键2单击事件处理
  * @param  None
  * @retval None
  */
void KEY2_ClickHandler(void);

/**
  * @brief  按键2双击事件处理
  * @param  None
  * @retval None
  */
void KEY2_DoubleClickHandler(void);

/**
  * @brief  按键2长按事件处理
  * @param  None
  * @retval None
  */
void KEY2_LongPressHandler(void);

#ifdef __cplusplus
}
#endif

#endif /* __APP_KEY_H */
