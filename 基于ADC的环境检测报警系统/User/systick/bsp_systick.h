/**
 * @file    bsp_systick.h
 * @brief   SysTick系统定时器模块 - 头文件
 * @author  环境检测系统开发组
 * @date    2025-01-15
 * @version v1.0.0
 */

#ifndef __BSP_SYSTICK_H
#define __BSP_SYSTICK_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "stm32f10x.h"

/* 函数声明 */

/**
 * @brief   初始化SysTick定时器
 * @param   None
 * @retval  None
 * @note    配置SysTick为1ms中断一次
 */
void SysTick_Init(void);

/**
 * @brief   获取系统时间戳
 * @param   None
 * @retval  uint32_t: 系统时间戳(ms)
 * @note    返回系统启动后的毫秒数
 */
uint32_t SysTick_GetTick(void);

/**
 * @brief   SysTick延时函数
 * @param   ms: 延时毫秒数
 * @retval  None
 * @note    基于SysTick的精确延时
 */
void SysTick_Delay_ms(uint32_t ms);

/**
 * @brief   检查是否超时
 * @param   start_time: 起始时间
 * @param   timeout: 超时时间(ms)
 * @retval  bool: true-超时, false-未超时
 * @note    用于超时检测
 */
bool SysTick_IsTimeout(uint32_t start_time, uint32_t timeout);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_SYSTICK_H */
