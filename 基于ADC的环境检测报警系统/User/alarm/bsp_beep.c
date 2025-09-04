/**
  ******************************************************************************
  * @file    bsp_beep.c
  * @author  DaBing
  * @version V1.0
  * @date    2025
  * @brief   蜂鸣器驱动模块 - 实现文件
  ******************************************************************************
  * @attention
  * 蜂鸣器硬件抽象层，提供蜂鸣器控制的底层接口实现
  ******************************************************************************
  */

/* 包含文件 */
#include "alarm/bsp_beep.h"

/* 私有宏定义 */
#define BEEP_PULSE_TIMER_MAX    65535   // 脉冲定时器最大值

/* 私有类型定义 */
typedef struct {
    uint8_t pulse_count;        // 剩余脉冲次数
    uint16_t pulse_duration;    // 脉冲持续时间(ms)
    uint16_t pulse_interval;    // 脉冲间隔时间(ms)
    uint16_t timer_counter;     // 定时器计数器
    BEEP_State_t current_state; // 当前状态
    bool is_pulsing;           // 是否在脉冲模式
    bool pulse_phase;          // 脉冲相位(true=响, false=静)
} BEEP_Control_t;

/* 私有变量 */
static BEEP_Control_t s_beep_ctrl = {
    .pulse_count = 0,
    .pulse_duration = 0,
    .pulse_interval = 0,
    .timer_counter = 0,
    .current_state = BEEP_STATE_OFF,
    .is_pulsing = false,
    .pulse_phase = false
};

/* 私有函数声明 */
static void BEEP_GPIO_Config(void);
static void BEEP_SetGPIO(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, BEEP_State_t state);

/* 公共函数实现 */

/**
 * @brief   初始化蜂鸣器GPIO
 * @param   None
 * @retval  None
 * @note    配置GPIO为推挽输出模式，初始状态为关闭
 */
void BEEP_Init(void)
{
    BEEP_GPIO_Config();
    
    // 初始化控制结构体
    s_beep_ctrl.current_state = BEEP_STATE_OFF;
    s_beep_ctrl.is_pulsing = false;
    s_beep_ctrl.pulse_phase = false;
    s_beep_ctrl.timer_counter = 0;
    
    // 确保蜂鸣器初始状态为关闭
    BEEP_SetState(BEEP_STATE_OFF);
}

/**
 * @brief   开启蜂鸣器
 * @param   GPIOx GPIO端口
 * @param   GPIO_Pin GPIO引脚
 * @param   trigger_level 触发电平
 * @retval  None
 */
void BEEP_ON(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, BEEP_TriggerLevel_t trigger_level)
{
    if (trigger_level == BEEP_LOW_TRIGGER) {
        GPIO_ResetBits(GPIOx, GPIO_Pin);
    } else {
        GPIO_SetBits(GPIOx, GPIO_Pin);
    }
    s_beep_ctrl.current_state = BEEP_STATE_ON;
}

/**
 * @brief   关闭蜂鸣器
 * @param   GPIOx GPIO端口
 * @param   GPIO_Pin GPIO引脚
 * @param   trigger_level 触发电平
 * @retval  None
 */
void BEEP_OFF(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, BEEP_TriggerLevel_t trigger_level)
{
    if (trigger_level == BEEP_LOW_TRIGGER) {
        GPIO_SetBits(GPIOx, GPIO_Pin);
    } else {
        GPIO_ResetBits(GPIOx, GPIO_Pin);
    }
    s_beep_ctrl.current_state = BEEP_STATE_OFF;
}

/**
 * @brief   翻转蜂鸣器状态
 * @param   GPIOx GPIO端口
 * @param   GPIO_Pin GPIO引脚
 * @retval  None
 */
void BEEP_Toggle(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    GPIOx->ODR ^= GPIO_Pin;
    
    // 更新状态
    if (s_beep_ctrl.current_state == BEEP_STATE_OFF) {
        s_beep_ctrl.current_state = BEEP_STATE_ON;
    } else {
        s_beep_ctrl.current_state = BEEP_STATE_OFF;
    }
}

/**
 * @brief   设置蜂鸣器状态
 * @param   state 蜂鸣器状态
 * @retval  None
 * @note    使用默认配置的GPIO端口和引脚
 */
void BEEP_SetState(BEEP_State_t state)
{
    if (state == BEEP_STATE_ON) {
        BEEP_ON(BEEP_GPIO_PORT, BEEP_GPIO_PIN, BEEP_HIGH_TRIGGER);
    } else {
        BEEP_OFF(BEEP_GPIO_PORT, BEEP_GPIO_PIN, BEEP_HIGH_TRIGGER);
    }
}

/**
 * @brief   获取蜂鸣器状态
 * @param   None
 * @retval  BEEP_State_t 当前蜂鸣器状态
 */
BEEP_State_t BEEP_GetState(void)
{
    return s_beep_ctrl.current_state;
}

/**
 * @brief   蜂鸣器脉冲响
 * @param   pulse_count 脉冲次数
 * @param   pulse_duration 脉冲持续时间(ms)
 * @param   pulse_interval 脉冲间隔时间(ms)
 * @retval  None
 * @note    非阻塞函数，需要在主循环中调用BEEP_Process()处理
 */
void BEEP_Pulse(uint8_t pulse_count, uint16_t pulse_duration, uint16_t pulse_interval)
{
    if (pulse_count == 0) {
        return;
    }
    
    s_beep_ctrl.pulse_count = pulse_count;
    s_beep_ctrl.pulse_duration = pulse_duration;
    s_beep_ctrl.pulse_interval = pulse_interval;
    s_beep_ctrl.timer_counter = 0;
    s_beep_ctrl.is_pulsing = true;
    s_beep_ctrl.pulse_phase = true;  // 开始时为响的相位
    
    // 立即开始第一个脉冲
    BEEP_SetState(BEEP_STATE_ON);
}

/**
 * @brief   蜂鸣器处理函数
 * @param   None
 * @retval  None
 * @note    需要在主循环中定期调用，处理脉冲模式
 */
void BEEP_Process(void)
{
    if (!s_beep_ctrl.is_pulsing) {
        return;
    }
    
    s_beep_ctrl.timer_counter++;
    
    if (s_beep_ctrl.pulse_phase) {
        // 当前在响的相位
        if (s_beep_ctrl.timer_counter >= s_beep_ctrl.pulse_duration) {
            // 响的时间到，切换到静的相位
            BEEP_SetState(BEEP_STATE_OFF);
            s_beep_ctrl.pulse_phase = false;
            s_beep_ctrl.timer_counter = 0;
            s_beep_ctrl.pulse_count--;
        }
    } else {
        // 当前在静的相位
        if (s_beep_ctrl.timer_counter >= s_beep_ctrl.pulse_interval) {
            s_beep_ctrl.timer_counter = 0;
            
            if (s_beep_ctrl.pulse_count > 0) {
                // 还有脉冲，切换到响的相位
                BEEP_SetState(BEEP_STATE_ON);
                s_beep_ctrl.pulse_phase = true;
            } else {
                // 脉冲完成，结束脉冲模式
                s_beep_ctrl.is_pulsing = false;
                BEEP_SetState(BEEP_STATE_OFF);
            }
        }
    }
}

/* 私有函数实现 */

/**
 * @brief   配置蜂鸣器GPIO
 * @param   None
 * @retval  None
 * @note    私有函数，配置GPIO为推挽输出模式
 */
static void BEEP_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 使能GPIO时钟
    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK_PORT, ENABLE);
    
    // 初始化GPIO为低电平
    GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN);
    
    // 配置GPIO为推挽输出，50MHz
    GPIO_InitStructure.GPIO_Pin = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);
}

/**
 * @brief   设置GPIO状态
 * @param   GPIOx GPIO端口
 * @param   GPIO_Pin GPIO引脚
 * @param   state 蜂鸣器状态
 * @retval  None
 * @note    私有函数，根据状态设置GPIO
 */
static void BEEP_SetGPIO(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, BEEP_State_t state)
{
    if (state == BEEP_STATE_ON) {
        GPIO_SetBits(GPIOx, GPIO_Pin);
    } else {
        GPIO_ResetBits(GPIOx, GPIO_Pin);
    }
}

/*************************END OF FILE********************************/