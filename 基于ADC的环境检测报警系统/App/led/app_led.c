/**
  ******************************************************************************
  * @file    app_led.c
  * @author  DaBing
  * @version V1.0
  * @date    2025
  * @brief   LED应用层 - 实现文件
  ******************************************************************************
  * @attention
  * LED应用层模块，提供LED状态管理和任务调度功能
  ******************************************************************************
  */

/* 包含文件 */
#include "app_led.h"
#include "../../User/systick/bsp_systick.h"

/* 私有宏定义 */
#define LED_BLINK_FAST_PERIOD    100    // 快速闪烁周期(ms)
#define LED_BLINK_NORMAL_PERIOD  500    // 正常闪烁周期(ms)
#define LED_BREATH_PERIOD        2000   // 呼吸灯周期(ms)

/* 任务控制变量 */
LED_TaskControl_t program_run_led_task = {0};   // 程序运行指示灯任务
LED_TaskControl_t status_led_task = {0};        // 状态指示灯任务
LED_TaskControl_t alarm_led_task = {0};         // 报警指示灯任务

/* 私有函数声明 */
static void LED_ProcessMode(LED_TaskControl_t* led_task, GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin);
static void LED_UpdateTimer(LED_TaskControl_t* led_task);

/**
  * @brief  LED应用层初始化
  * @param  None
  * @retval None
  */
void APP_LED_Init(void)
{
    // 初始化LED硬件
    LED_GPIO_Config();
    
    // 初始化各LED任务
    ProgramRunLed_TaskInit(LED_BLINK_NORMAL_PERIOD);
    StatusLed_TaskInit(LED_BLINK_NORMAL_PERIOD);
    AlarmLed_TaskInit(LED_BLINK_FAST_PERIOD);
    
    // 启动程序运行指示灯
    APP_LED_SetMode(&program_run_led_task, LED_MODE_BLINK);
    APP_LED_StartTask(&program_run_led_task);
}

/**
  * @brief  程序运行指示灯任务初始化
  * @param  period 闪烁周期(ms)
  * @retval None
  */
void ProgramRunLed_TaskInit(uint32_t period)
{
    program_run_led_task.timer = 0;
    program_run_led_task.period = period;
    program_run_led_task.flag = 0;
    program_run_led_task.state = LED_TASK_IDLE;
    program_run_led_task.mode = LED_MODE_OFF;
    program_run_led_task.brightness = 100;
}

/**
  * @brief  程序运行指示灯任务处理
  * @param  None
  * @retval None
  * @note   在主循环中调用
  */
void ProgramRunLed_Task(void)
{
    if (program_run_led_task.state != LED_TASK_RUNNING) {
        return;
    }
    
    LED_UpdateTimer(&program_run_led_task);
    
    if (program_run_led_task.flag) {
        program_run_led_task.flag = 0;
        LED_ProcessMode(&program_run_led_task, GPIOC, GPIO_Pin_13);
    }
}

/**
  * @brief  状态指示灯任务初始化
  * @param  period 更新周期(ms)
  * @retval None
  */
void StatusLed_TaskInit(uint32_t period)
{
    status_led_task.timer = 0;
    status_led_task.period = period;
    status_led_task.flag = 0;
    status_led_task.state = LED_TASK_IDLE;
    status_led_task.mode = LED_MODE_OFF;
    status_led_task.brightness = 100;
}

/**
  * @brief  状态指示灯任务处理
  * @param  None
  * @retval None
  */
void StatusLed_Task(void)
{
    if (status_led_task.state != LED_TASK_RUNNING) {
        return;
    }
    
    LED_UpdateTimer(&status_led_task);
    
    if (status_led_task.flag) {
        status_led_task.flag = 0;
        LED_ProcessMode(&status_led_task, GPIOB, GPIO_Pin_5);
    }
}

/**
  * @brief  报警指示灯任务初始化
  * @param  period 闪烁周期(ms)
  * @retval None
  */
void AlarmLed_TaskInit(uint32_t period)
{
    alarm_led_task.timer = 0;
    alarm_led_task.period = period;
    alarm_led_task.flag = 0;
    alarm_led_task.state = LED_TASK_IDLE;
    alarm_led_task.mode = LED_MODE_OFF;
    alarm_led_task.brightness = 100;
}

/**
  * @brief  报警指示灯任务处理
  * @param  None
  * @retval None
  */
void AlarmLed_Task(void)
{
    if (alarm_led_task.state != LED_TASK_RUNNING) {
        return;
    }
    
    LED_UpdateTimer(&alarm_led_task);
    
    if (alarm_led_task.flag) {
        alarm_led_task.flag = 0;
        LED_ProcessMode(&alarm_led_task, GPIOA, GPIO_Pin_8);
    }
}

/**
  * @brief  设置LED模式
  * @param  led_task LED任务控制结构体指针
  * @param  mode LED模式
  * @retval None
  */
void APP_LED_SetMode(LED_TaskControl_t* led_task, LED_Mode_t mode)
{
    if (led_task == NULL) {
        return;
    }
    
    led_task->mode = mode;
    
    // 根据模式调整周期
    switch (mode) {
        case LED_MODE_FAST_BLINK:
            led_task->period = LED_BLINK_FAST_PERIOD;
            break;
        case LED_MODE_BLINK:
            led_task->period = LED_BLINK_NORMAL_PERIOD;
            break;
        case LED_MODE_BREATH:
            led_task->period = LED_BREATH_PERIOD;
            break;
        default:
            break;
    }
}

/**
  * @brief  设置LED亮度
  * @param  led_task LED任务控制结构体指针
  * @param  brightness 亮度值(0-100)
  * @retval None
  */
void APP_LED_SetBrightness(LED_TaskControl_t* led_task, uint8_t brightness)
{
    if (led_task == NULL) {
        return;
    }
    
    if (brightness > 100) {
        brightness = 100;
    }
    
    led_task->brightness = brightness;
}

/**
  * @brief  启动LED任务
  * @param  led_task LED任务控制结构体指针
  * @retval None
  */
void APP_LED_StartTask(LED_TaskControl_t* led_task)
{
    if (led_task == NULL) {
        return;
    }
    
    led_task->state = LED_TASK_RUNNING;
    led_task->timer = 0;
    led_task->flag = 0;
}

/**
  * @brief  停止LED任务
  * @param  led_task LED任务控制结构体指针
  * @retval None
  */
void APP_LED_StopTask(LED_TaskControl_t* led_task)
{
    if (led_task == NULL) {
        return;
    }
    
    led_task->state = LED_TASK_IDLE;
    led_task->timer = 0;
    led_task->flag = 0;
}

/**
  * @brief  暂停LED任务
  * @param  led_task LED任务控制结构体指针
  * @retval None
  */
void APP_LED_PauseTask(LED_TaskControl_t* led_task)
{
    if (led_task == NULL) {
        return;
    }
    
    led_task->state = LED_TASK_PAUSED;
}

/**
  * @brief  恢复LED任务
  * @param  led_task LED任务控制结构体指针
  * @retval None
  */
void APP_LED_ResumeTask(LED_TaskControl_t* led_task)
{
    if (led_task == NULL) {
        return;
    }
    
    led_task->state = LED_TASK_RUNNING;
}

/**
  * @brief  获取LED任务状态
  * @param  led_task LED任务控制结构体指针
  * @retval LED_TaskState_t 任务状态
  */
LED_TaskState_t APP_LED_GetTaskState(LED_TaskControl_t* led_task)
{
    if (led_task == NULL) {
        return LED_TASK_IDLE;
    }
    
    return led_task->state;
}

/**
  * @brief  处理LED模式
  * @param  led_task LED任务控制结构体指针
  * @param  GPIOx GPIO端口
  * @param  GPIO_Pin GPIO引脚
  * @retval None
  */
static void LED_ProcessMode(LED_TaskControl_t* led_task, GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    static uint8_t blink_state = 0;
    static uint32_t breath_counter = 0;
    
    switch (led_task->mode) {
        case LED_MODE_OFF:
            GPIO_SetBits(GPIOx, GPIO_Pin);  // LED关闭（高电平）
            break;
            
        case LED_MODE_ON:
            GPIO_ResetBits(GPIOx, GPIO_Pin);  // LED开启（低电平）
            break;
            
        case LED_MODE_BLINK:
        case LED_MODE_FAST_BLINK:
            if (blink_state) {
                GPIO_ResetBits(GPIOx, GPIO_Pin);  // LED开启
                blink_state = 0;
            } else {
                GPIO_SetBits(GPIOx, GPIO_Pin);    // LED关闭
                blink_state = 1;
            }
            break;
            
        case LED_MODE_BREATH:
            // 呼吸灯效果（简化实现）
            breath_counter++;
            if (breath_counter < (led_task->period / 4)) {
                GPIO_ResetBits(GPIOx, GPIO_Pin);  // LED开启
            } else {
                GPIO_SetBits(GPIOx, GPIO_Pin);    // LED关闭
            }
            if (breath_counter >= led_task->period) {
                breath_counter = 0;
            }
            break;
            
        default:
            GPIO_SetBits(GPIOx, GPIO_Pin);  // 默认关闭
            break;
    }
}

/**
  * @brief  更新LED任务定时器
  * @param  led_task LED任务控制结构体指针
  * @retval None
  */
static void LED_UpdateTimer(LED_TaskControl_t* led_task)
{
    led_task->timer++;
    
    if (led_task->timer >= led_task->period) {
        led_task->timer = 0;
        led_task->flag = 1;
    }
}
