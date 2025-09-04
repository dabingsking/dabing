/**
 * @file    bsp_delay.c
 * @brief   延时模块 - 实现文件
 * @author  环境检测系统开发组
 * @date    2025-01-15
 * @version v1.0.0
 */

/* 包含文件 */
#include "bsp_delay.h"

/* 私有变量 */
static __IO uint32_t s_sysTickCounter = 0;      // SysTick计数器
static uint32_t s_sysTickFreq = 0;              // SysTick频率

/**
 * @brief   SysTick中断处理函数
 * @param   None
 * @retval  None
 * @note    每1ms触发一次
 */
void SysTick_Handler(void)
{
    s_sysTickCounter++;
}

/**
 * @brief   初始化延时模块
 * @param   None
 * @retval  None
 * @note    基于SysTick定时器实现精确延时
 */
void Delay_Init(void)
{
    // 获取系统时钟频率
    SystemCoreClockUpdate();
    
    // 配置SysTick定时器，1ms中断一次
    if (SysTick_Config(SystemCoreClock / 1000)) {
        // 配置失败，进入死循环
        while (1);
    }
    
    s_sysTickFreq = SystemCoreClock / 1000;
    s_sysTickCounter = 0;
}

/**
 * @brief   毫秒级延时
 * @param   ms: 延时毫秒数
 * @retval  None
 * @note    精确的毫秒级延时函数
 */
void Delay_ms(uint32_t ms)
{
    uint32_t startTime = s_sysTickCounter;
    
    // 等待指定时间
    while ((s_sysTickCounter - startTime) < ms) {
        __NOP();
    }
}

/**
 * @brief   微秒级延时
 * @param   us: 延时微秒数
 * @retval  None
 * @note    精确的微秒级延时函数
 */
void Delay_us(uint32_t us)
{
    uint32_t ticks;
    uint32_t told, tnow, tcnt = 0;
    uint32_t reload = SysTick->LOAD;
    
    ticks = us * (SystemCoreClock / 1000000);   // 需要的时钟数
    told = SysTick->VAL;                        // 刚进入时的计数器值
    
    while (1) {
        tnow = SysTick->VAL;
        if (tnow != told) {
            if (tnow < told) {
                tcnt += told - tnow;
            } else {
                tcnt += reload - tnow + told;
            }
            told = tnow;
            if (tcnt >= ticks) {
                break;
            }
        }
    }
}

/**
 * @brief   获取系统运行时间
 * @param   None
 * @retval  uint32_t: 系统运行时间(ms)
 * @note    返回系统启动后的运行时间
 */
uint32_t GetSysTime_ms(void)
{
    return s_sysTickCounter;
}

/* 文件结束 */