/**
  ******************************************************************************
  * @file    stm32f10x_conf.h
  * @author  DaBing
  * @version V1.0
  * @date    2025
  * @brief   环境检测报警系统 - 标准外设库配置文件
  ******************************************************************************
  * @attention
  * 本文件用于配置STM32F10x标准外设库
  ******************************************************************************
  */

/* 防止递归包含 */
#ifndef __STM32F10x_CONF_H
#define __STM32F10x_CONF_H

/* 包含文件 */
/* 取消注释/注释下面的行来启用/禁用外设头文件包含 */
#include "stm32f10x_adc.h"     // ADC模块 - 用于传感器数据采集
#include "stm32f10x_bkp.h"     // 备份寄存器
// #include "stm32f10x_can.h"     // CAN总线 - 暂不使用
// #include "stm32f10x_cec.h"     // CEC - 暂不使用
#include "stm32f10x_crc.h"     // CRC校验
// #include "stm32f10x_dac.h"     // DAC - 暂不使用
#include "stm32f10x_dbgmcu.h" // 调试MCU
#include "stm32f10x_dma.h"     // DMA - 用于ADC数据传输
#include "stm32f10x_exti.h"    // 外部中断 - 用于按键中断
#include "stm32f10x_flash.h"   // Flash存储器
// #include "stm32f10x_fsmc.h"    // FSMC - 暂不使用
#include "stm32f10x_gpio.h"    // GPIO - 用于LED、按键、传感器控制
#include "stm32f10x_i2c.h"     // I2C总线 - 用于OLED通信
#include "stm32f10x_iwdg.h"    // 独立看门狗
#include "stm32f10x_pwr.h"     // 电源管理
#include "stm32f10x_rcc.h"     // 复位和时钟控制
#include "stm32f10x_rtc.h"     // 实时时钟
// #include "stm32f10x_sdio.h"    // SDIO - 暂不使用
#include "stm32f10x_spi.h"     // SPI总线 - 用于ESP8266通信
#include "stm32f10x_tim.h"     // 定时器
#include "stm32f10x_usart.h"   // USART串口 - 用于调试和通信
#include "stm32f10x_wwdg.h"    // 窗口看门狗
#include "misc.h"              // NVIC和SysTick的高级函数

/* 导出类型 */
/* 导出常量 */

/* 系统配置宏 */
#define HSE_VALUE    ((uint32_t)8000000)  /*!< 外部高速晶振频率值 8MHz */

/* 调试配置 */
#ifdef DEBUG
    #define USE_FULL_ASSERT    1          /*!< 启用完整断言检查 */
#else
    // #define USE_FULL_ASSERT    1       /*!< 发布版本可选择禁用断言 */
#endif

/* 导出宏 */
#ifdef  USE_FULL_ASSERT

/**
  * @brief  assert_param宏用于函数参数检查
  * @param  expr: 如果expr为false，调用assert_failed函数报告
  *         源文件名和调用失败的源行号。如果expr为true，不返回值。
  * @retval None
  */
  #define assert_param(expr) ((expr) ? (void)0 : assert_failed((uint8_t *)__FILE__, __LINE__))

/* 导出函数 */
  void assert_failed(uint8_t* file, uint32_t line);
  
#else
  #define assert_param(expr) ((void)0)
#endif /* USE_FULL_ASSERT */

#endif /* __STM32F10x_CONF_H */
  