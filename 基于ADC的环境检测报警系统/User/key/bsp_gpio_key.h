/**
 * @file    bsp_gpio_key.h
 * @brief   GPIO按键驱动模块 - 头文件
 * @author  环境检测系统开发组
 * @date    2025-01-15
 * @version v1.0.0
 */

#ifndef __BSP_GPIO_KEY_H
#define __BSP_GPIO_KEY_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "stm32f10x.h"
#include "stdbool.h"

/* 按键GPIO定义 */
//KEY1 - 核心板载按键1
#define KEY1_GPIO_PORT          GPIOA                       /*GPIO端口*/
#define KEY1_GPIO_PIN           GPIO_Pin_0                  /*对应PIN脚*/
#define KEY1_GPIO_CLK_PORT      RCC_APB2Periph_GPIOA        /*GPIO端口时钟*/

//KEY2 - 核心板载按键2
#define KEY2_GPIO_PORT          GPIOC                       /*GPIO端口*/
#define KEY2_GPIO_PIN           GPIO_Pin_13                 /*对应PIN脚*/
#define KEY2_GPIO_CLK_PORT      RCC_APB2Periph_GPIOC        /*GPIO端口时钟*/

/* 按键触发电平枚举 */
typedef enum {
    KEY_LOW_TRIGGER  = 0,       // 低电平触发
    KEY_HIGH_TRIGGER = 1        // 高电平触发
} KEY_TriggerLevel_t;

/* 按键状态枚举 */
typedef enum {
    KEY_UP   = 0,               // 按键释放
    KEY_DOWN = 1,               // 按键按下
    KEY_INIT = 2                // 按键初始状态
} KEY_Status_t;

/* 函数声明 */

/**
 * @brief   初始化按键GPIO
 * @param   None
 * @retval  None
 * @note    配置按键GPIO为浮空输入模式
 */
void KEY_GPIO_Config(void);

/**
 * @brief   扫描按键状态
 * @param   GPIOx: GPIO端口
 * @param   GPIO_Pin: GPIO引脚
 * @param   key_presstatus: 按键触发电平
 * @retval  KEY_Status_t: 按键状态
 * @note    带消抖功能的按键扫描
 */
KEY_Status_t KEY_Scan(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, KEY_TriggerLevel_t key_presstatus);

/**
 * @brief   初始化按键模块
 * @param   None
 * @retval  None
 * @note    完整的按键模块初始化
 */
void KEY_Init(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_GPIO_KEY_H */