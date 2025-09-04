/**
  ******************************************************************************
  * @file    main.h
  * @author  DaBing
  * @version V1.0
  * @date    2025
  * @brief   环境检测报警系统 - 主程序头文件
  ******************************************************************************
  */

#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "stm32f10x.h"
#include "stm32f10x_conf.h"

/* 系统版本信息 */
#define SYSTEM_VERSION      "v2.0.0"
#define SYSTEM_BUILD_DATE   __DATE__
#define SYSTEM_BUILD_TIME   __TIME__

/* 系统配置宏 */
#define USE_FREERTOS        1       // 使用FreeRTOS
#define USE_OLED_DISPLAY    1       // 使用OLED显示
#define USE_ESP8266_WIFI    1       // 使用ESP8266 WiFi
#define USE_DIGITAL_FILTER  1       // 使用数字滤波
#define USE_ALARM_SYSTEM    1       // 使用报警系统

/* 硬件配置宏 */
#define SYSTEM_CLOCK_FREQ   72000000UL  // 系统时钟频率 72MHz
#define ADC_SAMPLE_FREQ     1000        // ADC采样频率 1kHz
#define OLED_UPDATE_FREQ    10          // OLED更新频率 10Hz

/* 调试配置 */
#ifdef DEBUG
    #define DEBUG_PRINTF(...)   printf(__VA_ARGS__)
#else
    #define DEBUG_PRINTF(...)
#endif

/* 应用层模块包含 */
#include "../App/led/app_led.h"
#include "../App/key/app_key.h"
#include "../App/alarm/app_alarm.h"

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
