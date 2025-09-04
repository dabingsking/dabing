/**
 * @file    bsp_delay.h
 * @brief   延时模块 - 头文件
 * @author  环境检测系统开发组
 * @date    2025-01-15
 * @version v1.0.0
 */

#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "stm32f10x.h"

/* 函数声明 */

/**
 * @brief   初始化延时模块
 * @param   None
 * @retval  None
 * @note    基于SysTick定时器实现精确延时
 */
void Delay_Init(void);

/**
 * @brief   毫秒级延时
 * @param   ms: 延时毫秒数
 * @retval  None
 * @note    精确的毫秒级延时函数
 */
void Delay_ms(uint32_t ms);

/**
 * @brief   微秒级延时
 * @param   us: 延时微秒数
 * @retval  None
 * @note    精确的微秒级延时函数
 */
void Delay_us(uint32_t us);

/**
 * @brief   获取系统运行时间
 * @param   None
 * @retval  uint32_t: 系统运行时间(ms)
 * @note    返回系统启动后的运行时间
 */
uint32_t GetSysTime_ms(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_DELAY_H */