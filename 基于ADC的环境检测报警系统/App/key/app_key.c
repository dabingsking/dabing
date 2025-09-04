/**
  ******************************************************************************
  * @file    app_key.c
  * @author  DaBing
  * @version V1.0
  * @date    2025
  * @brief   按键应用层 - 实现文件
  ******************************************************************************
  * @attention
  * 按键应用层模块，提供按键状态管理和事件处理功能
  ******************************************************************************
  */

/* 包含文件 */
#include "app_key.h"
#include "systick/bsp_systick.h"
#include "../alarm/app_alarm.h"

/* 任务控制变量 */
KEY_TaskControl_t key1_task = {0};      // 按键1任务控制
KEY_TaskControl_t key2_task = {0};      // 按键2任务控制

/* 私有函数声明 */
static void KEY_ProcessState(KEY_TaskControl_t* key_task, uint8_t key_value);
static void KEY_ProcessEvent(KEY_TaskControl_t* key_task);
static uint8_t KEY_ReadValue(uint8_t key_id);

/**
  * @brief  按键应用层初始化
  * @param  None
  * @retval None
  */
void APP_KEY_Init(void)
{
    // 初始化按键硬件
    Key_GPIO_Config();
    
    // 初始化按键任务
    KEY_TaskInit(&key1_task);
    KEY_TaskInit(&key2_task);
}

/**
  * @brief  按键任务初始化
  * @param  key_task 按键任务控制结构体指针
  * @retval None
  */
void KEY_TaskInit(KEY_TaskControl_t* key_task)
{
    if (key_task == NULL) {
        return;
    }
    
    key_task->timer = 0;
    key_task->press_time = 0;
    key_task->release_time = 0;
    key_task->flag = 0;
    key_task->state = KEY_STATE_IDLE;
    key_task->event = KEY_EVENT_NONE;
    key_task->click_count = 0;
    key_task->is_long_pressed = 0;
    key_task->last_key_value = 1;       // 默认高电平（未按下）
    key_task->current_key_value = 1;
}

/**
  * @brief  按键扫描任务
  * @param  None
  * @retval None
  * @note   在主循环或定时器中调用
  */
void KEY_ScanTask(void)
{
    static uint32_t scan_timer = 0;
    
    scan_timer++;
    
    // 按扫描周期执行
    if (scan_timer >= KEY_SCAN_PERIOD) {
        scan_timer = 0;
        
        // 扫描按键1
        KEY1_Task();
        
        // 扫描按键2
        KEY2_Task();
    }
}

/**
  * @brief  按键1任务处理
  * @param  None
  * @retval None
  */
void KEY1_Task(void)
{
    uint8_t key_value = KEY_ReadValue(1);
    
    KEY_ProcessState(&key1_task, key_value);
    KEY_ProcessEvent(&key1_task);
    
    // 处理按键事件
    KEY_Event_t event = APP_KEY_GetEvent(&key1_task);
    if (event != KEY_EVENT_NONE) {
        APP_KEY_EventCallback(1, event);
        APP_KEY_ClearEvent(&key1_task);
    }
}

/**
  * @brief  按键2任务处理
  * @param  None
  * @retval None
  */
void KEY2_Task(void)
{
    uint8_t key_value = KEY_ReadValue(2);
    
    KEY_ProcessState(&key2_task, key_value);
    KEY_ProcessEvent(&key2_task);
    
    // 处理按键事件
    KEY_Event_t event = APP_KEY_GetEvent(&key2_task);
    if (event != KEY_EVENT_NONE) {
        APP_KEY_EventCallback(2, event);
        APP_KEY_ClearEvent(&key2_task);
    }
}

/**
  * @brief  获取按键事件
  * @param  key_task 按键任务控制结构体指针
  * @retval KEY_Event_t 按键事件
  */
KEY_Event_t APP_KEY_GetEvent(KEY_TaskControl_t* key_task)
{
    if (key_task == NULL) {
        return KEY_EVENT_NONE;
    }
    
    return key_task->event;
}

/**
  * @brief  清除按键事件
  * @param  key_task 按键任务控制结构体指针
  * @retval None
  */
void APP_KEY_ClearEvent(KEY_TaskControl_t* key_task)
{
    if (key_task == NULL) {
        return;
    }
    
    key_task->event = KEY_EVENT_NONE;
}

/**
  * @brief  获取按键状态
  * @param  key_task 按键任务控制结构体指针
  * @retval KEY_State_t 按键状态
  */
KEY_State_t APP_KEY_GetState(KEY_TaskControl_t* key_task)
{
    if (key_task == NULL) {
        return KEY_STATE_IDLE;
    }
    
    return key_task->state;
}

/**
  * @brief  检查按键是否按下
  * @param  key_task 按键任务控制结构体指针
  * @retval uint8_t 1-按下，0-未按下
  */
uint8_t APP_KEY_IsPressed(KEY_TaskControl_t* key_task)
{
    if (key_task == NULL) {
        return 0;
    }
    
    return (key_task->state == KEY_STATE_PRESSED || key_task->state == KEY_STATE_LONG_PRESSED);
}

/**
  * @brief  检查按键是否长按
  * @param  key_task 按键任务控制结构体指针
  * @retval uint8_t 1-长按，0-非长按
  */
uint8_t APP_KEY_IsLongPressed(KEY_TaskControl_t* key_task)
{
    if (key_task == NULL) {
        return 0;
    }
    
    return key_task->is_long_pressed;
}

/**
  * @brief  按键事件回调函数
  * @param  key_id 按键ID（1或2）
  * @param  event 按键事件
  * @retval None
  * @note   用户可重写此函数处理按键事件
  */
void APP_KEY_EventCallback(uint8_t key_id, KEY_Event_t event)
{
    switch (key_id) {
        case 1:
            switch (event) {
                case KEY_EVENT_CLICK:
                    KEY1_ClickHandler();
                    break;
                case KEY_EVENT_DOUBLE_CLICK:
                    KEY1_DoubleClickHandler();
                    break;
                case KEY_EVENT_LONG_PRESS:
                    KEY1_LongPressHandler();
                    break;
                default:
                    break;
            }
            break;
            
        case 2:
            switch (event) {
                case KEY_EVENT_CLICK:
                    KEY2_ClickHandler();
                    break;
                case KEY_EVENT_DOUBLE_CLICK:
                    KEY2_DoubleClickHandler();
                    break;
                case KEY_EVENT_LONG_PRESS:
                    KEY2_LongPressHandler();
                    break;
                default:
                    break;
            }
            break;
            
        default:
            break;
    }
}

/**
  * @brief  按键1单击事件处理
  * @param  None
  * @retval None
  */
void KEY1_ClickHandler(void)
{
    // 切换报警模式
    APP_ALARM_SwitchMode();
}

/**
  * @brief  按键1双击事件处理
  * @param  None
  * @retval None
  */
void KEY1_DoubleClickHandler(void)
{
    // 重置系统
    APP_ALARM_Reset();
}

/**
  * @brief  按键1长按事件处理
  * @param  None
  * @retval None
  */
void KEY1_LongPressHandler(void)
{
    // 进入配置模式
    APP_ALARM_EnterConfigMode();
}

/**
  * @brief  按键2单击事件处理
  * @param  None
  * @retval None
  */
void KEY2_ClickHandler(void)
{
    // 解除当前报警
    APP_ALARM_ClearAlarm();
}

/**
  * @brief  按键2双击事件处理
  * @param  None
  * @retval None
  */
void KEY2_DoubleClickHandler(void)
{
    // 静音/取消静音
    APP_ALARM_ToggleMute();
}

/**
  * @brief  按键2长按事件处理
  * @param  None
  * @retval None
  */
void KEY2_LongPressHandler(void)
{
    // 校准传感器
    APP_ALARM_CalibrateSensors();
}

/**
  * @brief  处理按键状态
  * @param  key_task 按键任务控制结构体指针
  * @param  key_value 当前按键值
  * @retval None
  */
static void KEY_ProcessState(KEY_TaskControl_t* key_task, uint8_t key_value)
{
    if (key_task == NULL) {
        return;
    }
    
    key_task->current_key_value = key_value;
    
    // 状态机处理
    switch (key_task->state) {
        case KEY_STATE_IDLE:
            if (key_value == 0 && key_task->last_key_value == 1) {
                // 检测到按下
                key_task->state = KEY_STATE_PRESSED;
                key_task->press_time = 0;
                key_task->event = KEY_EVENT_PRESS;
            }
            break;
            
        case KEY_STATE_PRESSED:
            if (key_value == 0) {
                // 继续按下
                key_task->press_time++;
                
                // 检查是否达到长按时间
                if (key_task->press_time >= KEY_LONG_PRESS_TIME && !key_task->is_long_pressed) {
                    key_task->state = KEY_STATE_LONG_PRESSED;
                    key_task->is_long_pressed = 1;
                    key_task->event = KEY_EVENT_LONG_PRESS;
                }
            } else {
                // 按键释放
                key_task->state = KEY_STATE_RELEASED;
                key_task->release_time = 0;
                key_task->event = KEY_EVENT_RELEASE;
            }
            break;
            
        case KEY_STATE_LONG_PRESSED:
            if (key_value == 1) {
                // 长按后释放
                key_task->state = KEY_STATE_IDLE;
                key_task->is_long_pressed = 0;
                key_task->press_time = 0;
            } else {
                // 长按保持
                key_task->event = KEY_EVENT_LONG_PRESS_HOLD;
            }
            break;
            
        case KEY_STATE_RELEASED:
            key_task->release_time++;
            
            if (key_value == 0) {
                // 再次按下（可能是双击）
                key_task->click_count++;
                key_task->state = KEY_STATE_PRESSED;
                key_task->press_time = 0;
            } else if (key_task->release_time >= KEY_DOUBLE_CLICK_TIME) {
                // 超时，判断为单击或双击
                if (key_task->click_count == 0) {
                    key_task->event = KEY_EVENT_CLICK;
                } else if (key_task->click_count == 1) {
                    key_task->event = KEY_EVENT_DOUBLE_CLICK;
                }
                
                key_task->state = KEY_STATE_IDLE;
                key_task->click_count = 0;
            }
            break;
            
        default:
            key_task->state = KEY_STATE_IDLE;
            break;
    }
    
    key_task->last_key_value = key_value;
}

/**
  * @brief  处理按键事件
  * @param  key_task 按键任务控制结构体指针
  * @retval None
  */
static void KEY_ProcessEvent(KEY_TaskControl_t* key_task)
{
    // 事件处理逻辑已在状态机中完成
    // 此函数预留用于扩展事件处理功能
}

/**
  * @brief  读取按键值
  * @param  key_id 按键ID（1或2）
  * @retval uint8_t 按键值（0-按下，1-未按下）
  */
static uint8_t KEY_ReadValue(uint8_t key_id)
{
    switch (key_id) {
        case 1:
            return Key_Scan(KEY1_GPIO_PORT, KEY1_GPIO_PIN);
        case 2:
            return Key_Scan(KEY2_GPIO_PORT, KEY2_GPIO_PIN);
        default:
            return 1;  // 默认未按下
    }
}
