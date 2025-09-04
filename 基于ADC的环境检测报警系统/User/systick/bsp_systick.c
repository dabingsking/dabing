/**
 * @file    bsp_systick.c
 * @brief   SysTick系统定时器模块 - 实现文件
 * @author  环境检测系统开发组
 * @date    2025-01-15
 * @version v1.0.0
 */

/* 包含文件 */
#include "bsp_systick.h"
#include "stdbool.h"

/* 私有变量 */
static __IO uint32_t s_tickCounter = 0;     // SysTick计数器

/**
 * @brief   SysTick中断处理函数
 * @param   None
 * @retval  None
 * @note    每1ms触发一次，更新计数器
 */
void SysTick_Handler(void)
{
    s_tickCounter++;
}

/**
 * @brief   初始化SysTick定时器
 * @param   None
 * @retval  None
 * @note    配置SysTick为1ms中断一次
 */
void SysTick_Init(void)
{
    // 获取系统时钟频率
    SystemCoreClockUpdate();
    
    // 配置SysTick定时器，1ms中断一次
    if (SysTick_Config(SystemCoreClock / 1000)) {
        // 配置失败，进入死循环
        while (1);
    }
    
    // 初始化计数器
    s_tickCounter = 0;
}

/**
 * @brief   获取系统时间戳
 * @param   None
 * @retval  uint32_t: 系统时间戳(ms)
 * @note    返回系统启动后的毫秒数
 */
uint32_t SysTick_GetTick(void)
{
    return s_tickCounter;
}

/**
 * @brief   SysTick延时函数
 * @param   ms: 延时毫秒数
 * @retval  None
 * @note    基于SysTick的精确延时
 */
void SysTick_Delay_ms(uint32_t ms)
{
    uint32_t start_time = s_tickCounter;
    
    // 等待指定时间
    while ((s_tickCounter - start_time) < ms) {
        __NOP();
    }
}

/**
 * @brief   检查是否超时
 * @param   start_time: 起始时间
 * @param   timeout: 超时时间(ms)
 * @retval  bool: true-超时, false-未超时
 * @note    用于超时检测
 */
bool SysTick_IsTimeout(uint32_t start_time, uint32_t timeout)
{
    uint32_t current_time = s_tickCounter;
    
    // 处理计数器溢出的情况
    if (current_time >= start_time) {
        return (current_time - start_time) >= timeout;
    } else {
        // 计数器溢出
        return ((0xFFFFFFFF - start_time) + current_time + 1) >= timeout;
    }
}

/* 文件结束 */