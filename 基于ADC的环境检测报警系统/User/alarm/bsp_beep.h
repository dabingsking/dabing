/**
  ******************************************************************************
  * @file    bsp_beep.h
  * @author  DaBing
  * @version V1.0
  * @date    2025
  * @brief   蜂鸣器驱动模块 - 头文件
  ******************************************************************************
  * @attention
  * 蜂鸣器硬件抽象层，提供蜂鸣器控制的底层接口
  ******************************************************************************
  */

#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "stm32f10x.h"
#include "stdbool.h"

/* 蜂鸣器硬件配置 */
#define BEEP_GPIO_PORT          GPIOA                       // GPIO端口
#define BEEP_GPIO_PIN           GPIO_Pin_6                  // 对应PIN脚
#define BEEP_GPIO_CLK_PORT      RCC_APB2Periph_GPIOA        // GPIO端口时钟

/* 蜂鸣器触发电平枚举 */
typedef enum {
    BEEP_LOW_TRIGGER  = 0,      // 低电平触发
    BEEP_HIGH_TRIGGER = 1       // 高电平触发
} BEEP_TriggerLevel_t;

/* 蜂鸣器状态枚举 */
typedef enum {
    BEEP_STATE_OFF = 0,         // 蜂鸣器关闭
    BEEP_STATE_ON  = 1          // 蜂鸣器开启
} BEEP_State_t;

/* 蜂鸣器模式枚举 */
typedef enum {
    BEEP_MODE_CONTINUOUS = 0,   // 连续响
    BEEP_MODE_PULSE,            // 脉冲响
    BEEP_MODE_PATTERN           // 模式响
} BEEP_Mode_t;

/**
 * @brief   初始化蜂鸣器GPIO
 * @param   None
 * @retval  None
 * @note    配置GPIO为推挽输出模式，初始状态为关闭
 */
void BEEP_Init(void);

/**
 * @brief   开启蜂鸣器
 * @param   GPIOx GPIO端口
 * @param   GPIO_Pin GPIO引脚
 * @param   trigger_level 触发电平
 * @retval  None
 */
void BEEP_ON(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, BEEP_TriggerLevel_t trigger_level);

/**
 * @brief   关闭蜂鸣器
 * @param   GPIOx GPIO端口
 * @param   GPIO_Pin GPIO引脚
 * @param   trigger_level 触发电平
 * @retval  None
 */
void BEEP_OFF(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, BEEP_TriggerLevel_t trigger_level);

/**
 * @brief   翻转蜂鸣器状态
 * @param   GPIOx GPIO端口
 * @param   GPIO_Pin GPIO引脚
 * @retval  None
 */
void BEEP_Toggle(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin);

/**
 * @brief   设置蜂鸣器状态
 * @param   state 蜂鸣器状态
 * @retval  None
 * @note    使用默认配置的GPIO端口和引脚
 */
void BEEP_SetState(BEEP_State_t state);

/**
 * @brief   获取蜂鸣器状态
 * @param   None
 * @retval  BEEP_State_t 当前蜂鸣器状态
 */
BEEP_State_t BEEP_GetState(void);

/**
 * @brief   蜂鸣器脉冲响
 * @param   pulse_count 脉冲次数
 * @param   pulse_duration 脉冲持续时间(ms)
 * @param   pulse_interval 脉冲间隔时间(ms)
 * @retval  None
 * @note    非阻塞函数，需要在主循环中调用BEEP_Process()处理
 */
void BEEP_Pulse(uint8_t pulse_count, uint16_t pulse_duration, uint16_t pulse_interval);

/**
 * @brief   蜂鸣器处理函数
 * @param   None
 * @retval  None
 * @note    需要在主循环中定期调用，处理脉冲模式
 */
void BEEP_Process(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_BEEP_H */
