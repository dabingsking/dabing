/**
 * @file    bsp_fonts.h
 * @brief   OLED字体库头文件 - 包含ASCII字符和中文字符点阵数据
 * @author  Trae AI Assistant
 * @date    2025-01-17
 * @version v1.0.0
 * @note    基于桌面小摆件项目字体库适配到环境检测系统
 *          支持6x8和8x16 ASCII字符，16x16中文字符
 */

#ifndef __BSP_FONTS_H
#define __BSP_FONTS_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "stm32f10x.h"
#include "string.h"

/* 字体数组声明 */
extern const uint8_t ascll_code_6x8[][6];       // 6x8 ASCII字符点阵
extern const uint8_t ascll_code_8x16[][16];     // 8x16 ASCII字符点阵
extern const uint8_t chinese_library_16x16[][16]; // 16x16中文字符点阵

/* 图标和位图数组声明 */
extern const uint8_t fire_logo[];               // 野火logo
extern const uint8_t music1[];                  // 音乐图标
extern const uint8_t home[];                    // 主页图标

/* 环境检测系统专用图标 */
extern const uint8_t gas_icon[];                // 气体传感器图标
extern const uint8_t wifi_icon[];               // WiFi图标
extern const uint8_t alarm_icon[];              // 报警图标
extern const uint8_t temperature_icon[];        // 温度图标
extern const uint8_t humidity_icon[];           // 湿度图标
extern const uint8_t battery_icon[];            // 电池图标

#ifdef __cplusplus
}
#endif

#endif /* __BSP_FONTS_H */
