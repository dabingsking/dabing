/**
  ******************************************************************************
  * @file    main.c
  * @author  DaBing
  * @version V1.0
  * @date    2025
  * @brief   环境检测报警系统 - 主程序文件
  ******************************************************************************
  * @attention
  * 基于STM32F103的环境检测报警系统，集成多种传感器和通信模块
  ******************************************************************************
  */

#include "main.h"
#include "stm32f10x.h"

// 硬件驱动层
#include "led/bsp_gpio_led.h"
#include "delay/bsp_delay.h"
#include "key/bsp_gpio_key.h"
#include "beep/bsp_gpio_beep.h"
#include "adc/bsp_adc.h"
#include "i2c/bsp_i2c.h"
#include "oled/bsp_i2c_oled.h"
#include "filter/bsp_filter.h"

// 应用层
#include "freertos/freertos_core.h"
#include "../App/alarm/app_alarm.h"

/**
  ******************************************************************************
  * 系统功能说明：
  * 1. 程序正常运行指示灯：核心板绿灯500ms翻转一次
  * 2. 环境检测功能：ADC采集MQ系列气体传感器数据
  * 3. OLED显示：实时显示传感器数据和系统状态
  * 4. 报警系统：
  *    - 工作模式：手动解除报警
  *    - 测试模式：自动解除报警
  *    - 按键切换模式和解除报警
  * 5. 数据上传：通过ESP8266上传到云端
  * 6. FreeRTOS多任务调度
  ******************************************************************************
  */

int main(void)
{
    // 配置NVIC中断优先级分组
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
    
    // 初始化基础硬件
    LED_GPIO_Config();          // LED指示灯
    KEY_GPIO_Config();          // 按键
    BEEP_GPIO_Config();         // 蜂鸣器
    
    // 初始化ADC和传感器
    BSP_ADC_Init();             // ADC初始化
    BSP_Filter_Init();          // 数字滤波器初始化
    
    // 初始化I2C和OLED
    BSP_I2C_Init();             // I2C总线初始化
    BSP_OLED_Init();            // OLED显示屏初始化
    
    // 初始化延时系统
    BSP_Delay_Init();           // 系统延时初始化
    
    // 初始化报警系统
    BSP_Alarm_Init();           // 底层报警系统初始化
    APP_Alarm_Init();           // 应用层报警系统初始化
    
    // 启动FreeRTOS
    FreeRTOS_Core_Init();       // FreeRTOS核心初始化
    FreeRTOS_Tasks_Create();    // 创建所有任务
    
    // 启动调度器（此后不会返回）
    vTaskStartScheduler();
    
    // 如果调度器启动失败，会执行到这里
    while(1)
    {
        // 错误处理：LED快速闪烁表示系统错误
        LED_RED_ON();
        BSP_Delay_ms(100);
        LED_RED_OFF();
        BSP_Delay_ms(100);
    }
}

/*****************************END OF FILE***************************************/
