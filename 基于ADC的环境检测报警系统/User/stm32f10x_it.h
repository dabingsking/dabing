/**
  ******************************************************************************
  * @file    stm32f10x_it.h
  * @author  DaBing
  * @version V1.0
  * @date    2025
  * @brief   环境检测报警系统 - 中断处理程序头文件
  ******************************************************************************
  * @attention
  * 本文件包含中断处理程序的声明
  ******************************************************************************
  */

/* 防止递归包含 */
#ifndef __STM32F10x_IT_H
#define __STM32F10x_IT_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "stm32f10x.h"

/* 导出类型 */
/* 导出常量 */
/* 导出宏 */
/* 导出函数 */

/* Cortex-M3处理器异常处理程序 */
void NMI_Handler(void);
void HardFault_Handler(void);
void MemManage_Handler(void);
void BusFault_Handler(void);
void UsageFault_Handler(void);
void SVC_Handler(void);
void DebugMon_Handler(void);
void PendSV_Handler(void);
void SysTick_Handler(void);

/* STM32F10x外设中断处理程序 */
void EXTI0_IRQHandler(void);        // 按键1外部中断
void EXTI1_IRQHandler(void);        // 按键2外部中断
void ADC1_2_IRQHandler(void);       // ADC1中断
void DMA1_Channel1_IRQHandler(void); // DMA1通道1中断
void USART1_IRQHandler(void);       // USART1中断
void TIM2_IRQHandler(void);         // 定时器2中断

#ifdef __cplusplus
}
#endif

#endif /* __STM32F10x_IT_H */
