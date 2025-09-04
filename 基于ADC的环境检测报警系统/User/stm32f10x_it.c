/**
  ******************************************************************************
  * @file    stm32f10x_it.c
  * @author  DaBing
  * @version V1.0
  * @date    2025
  * @brief   环境检测报警系统 - 中断服务程序
  ******************************************************************************
  * @attention
  * 本文件包含所有异常处理程序和外设中断服务程序的模板
  ******************************************************************************
  */

/* 包含文件 */
#include "stm32f10x_it.h"
#include "main.h"

/* FreeRTOS相关 */
#if USE_FREERTOS
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#endif

/* 硬件驱动 */
#include "key/bsp_gpio_key.h"
#include "adc/bsp_adc.h"
#include "alarm/bsp_alarm.h"

/******************************************************************************/
/*            Cortex-M3 处理器异常处理程序                                    */
/******************************************************************************/

/**
  * @brief  NMI异常处理程序
  * @param  None
  * @retval None
  */
void NMI_Handler(void)
{
    /* NMI异常处理 */
}

/**
  * @brief  硬件错误异常处理程序
  * @param  None
  * @retval None
  */
void HardFault_Handler(void)
{
    /* 硬件错误时进入无限循环 */
    while (1)
    {
        /* 可以在这里添加错误指示，如LED闪烁 */
    }
}

/**
  * @brief  内存管理异常处理程序
  * @param  None
  * @retval None
  */
void MemManage_Handler(void)
{
    /* 内存管理异常时进入无限循环 */
    while (1)
    {
    }
}

/**
  * @brief  总线错误异常处理程序
  * @param  None
  * @retval None
  */
void BusFault_Handler(void)
{
    /* 总线错误异常时进入无限循环 */
    while (1)
    {
    }
}

/**
  * @brief  用法错误异常处理程序
  * @param  None
  * @retval None
  */
void UsageFault_Handler(void)
{
    /* 用法错误异常时进入无限循环 */
    while (1)
    {
    }
}

/**
  * @brief  SVCall异常处理程序
  * @param  None
  * @retval None
  * @note   FreeRTOS使用此中断进行任务切换
  */
void SVC_Handler(void)
{
#if USE_FREERTOS
    /* FreeRTOS的SVC处理 */
    vPortSVCHandler();
#endif
}

/**
  * @brief  调试监视器异常处理程序
  * @param  None
  * @retval None
  */
void DebugMon_Handler(void)
{
}

/**
  * @brief  PendSV异常处理程序
  * @param  None
  * @retval None
  * @note   FreeRTOS使用此中断进行上下文切换
  */
void PendSV_Handler(void)
{
#if USE_FREERTOS
    /* FreeRTOS的PendSV处理 */
    xPortPendSVHandler();
#endif
}

/**
  * @brief  系统滴答定时器中断处理程序
  * @param  None
  * @retval None
  * @note   FreeRTOS使用此中断进行时间片调度
  */
void SysTick_Handler(void)
{
#if USE_FREERTOS
    /* FreeRTOS的SysTick处理 */
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
    {
        xPortSysTickHandler();
    }
#else
    /* 非FreeRTOS环境下的SysTick处理 */
    // 可以在这里添加系统时钟计数等
#endif
}

/******************************************************************************/
/*                 STM32F10x 外设中断处理程序                                */
/*  在这里添加使用的外设中断处理程序，可用的外设中断处理程序名称请参考        */
/*  启动文件 (startup_stm32f10x_xx.s)                                        */
/******************************************************************************/

/**
  * @brief  按键1外部中断处理程序
  * @param  None
  * @retval None
  * @note   用于模式切换
  */
void EXTI0_IRQHandler(void)
{
    if(EXTI_GetITStatus(EXTI_Line0) == SET)
    {
        /* 按键1中断处理 - 模式切换 */
        BSP_Alarm_KeyPressed(ALARM_KEY_MODE);
        
        /* 清除中断标志位 */
        EXTI_ClearITPendingBit(EXTI_Line0);
    }
}

/**
  * @brief  按键2外部中断处理程序
  * @param  None
  * @retval None
  * @note   用于解除报警
  */
void EXTI1_IRQHandler(void)
{
    if(EXTI_GetITStatus(EXTI_Line1) == SET)
    {
        /* 按键2中断处理 - 解除报警 */
        BSP_Alarm_KeyPressed(ALARM_KEY_CANCEL);
        
        /* 清除中断标志位 */
        EXTI_ClearITPendingBit(EXTI_Line1);
    }
}

/**
  * @brief  ADC1中断处理程序
  * @param  None
  * @retval None
  * @note   ADC转换完成中断
  */
void ADC1_2_IRQHandler(void)
{
    if(ADC_GetITStatus(ADC1, ADC_IT_EOC) == SET)
    {
        /* ADC转换完成处理 */
        BSP_ADC_IRQHandler();
        
        /* 清除中断标志位 */
        ADC_ClearITPendingBit(ADC1, ADC_IT_EOC);
    }
}

/**
  * @brief  DMA1通道1中断处理程序
  * @param  None
  * @retval None
  * @note   ADC DMA传输完成中断
  */
void DMA1_Channel1_IRQHandler(void)
{
    if(DMA_GetITStatus(DMA1_IT_TC1) == SET)
    {
        /* DMA传输完成处理 */
        BSP_ADC_DMA_IRQHandler();
        
        /* 清除中断标志位 */
        DMA_ClearITPendingBit(DMA1_IT_TC1);
    }
}

/**
  * @brief  USART1中断处理程序
  * @param  None
  * @retval None
  * @note   ESP8266通信中断
  */
void USART1_IRQHandler(void)
{
    /* USART1中断处理 */
    // 这里可以添加ESP8266通信的中断处理
}

/**
  * @brief  定时器2中断处理程序
  * @param  None
  * @retval None
  * @note   用于系统定时任务
  */
void TIM2_IRQHandler(void)
{
    if(TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)
    {
        /* 定时器2更新中断处理 */
        // 可以在这里添加定时任务
        
        /* 清除中断标志位 */
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    }
}

/*****************************END OF FILE***************************************/
