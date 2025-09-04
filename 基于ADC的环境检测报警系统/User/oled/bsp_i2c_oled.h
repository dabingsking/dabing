/**
 * @file    bsp_i2c_oled.h
 * @brief   OLED显示驱动模块 - 基于I2C接口的0.96寸128x64 OLED屏
 * @author  Trae AI Assistant
 * @date    2025-01-17
 * @version v1.0.0
 * @note    基于桌面小摆件项目适配到环境检测系统
 *          I2C接口: I2C2, SCL->PC10, SDA->PC11
 *          支持SSD1306控制器的OLED显示屏
 */

#ifndef __BSP_I2C_OLED_H
#define __BSP_I2C_OLED_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "stm32f10x.h"
#include "bsp_i2c.h"
#include "stdbool.h"

/* OLED设备地址和命令定义 */
#define OLED_ADDRESS        0x3C    // OLED设备地址 (7位地址)
#define OLED_CMD            0x00    // 命令模式
#define OLED_DATA           0x40    // 数据模式

/* OLED显示参数定义 */
#define OLED_WIDTH          128     // OLED宽度(像素)
#define OLED_HEIGHT         64      // OLED高度(像素)
#define OLED_PAGES          8       // OLED页数 (64/8=8)
#define OLED_COLUMNS        128     // OLED列数

/* 字体大小定义 */
#define FONT_SIZE_6x8       0       // 6x8字体
#define FONT_SIZE_8x16      1       // 8x16字体

/* 显示区域定义 */
#define OLED_AREA_FULL      0       // 全屏显示
#define OLED_AREA_UPPER     1       // 上半屏显示
#define OLED_AREA_LOWER     2       // 下半屏显示

/* OLED状态定义 */
typedef enum {
    OLED_OK = 0,                // 操作成功
    OLED_ERROR,                 // 操作失败
    OLED_DEVICE_NOT_FOUND,      // 设备未找到
    OLED_INIT_FAILED            // 初始化失败
} OLED_Status_t;

/* OLED显示模式定义 */
typedef enum {
    OLED_MODE_NORMAL = 0,       // 正常显示
    OLED_MODE_INVERSE           // 反色显示
} OLED_DisplayMode_t;

/* 基础功能函数 */
OLED_Status_t OLED_CheckDevice(void);
OLED_Status_t OLED_WriteByte(uint8_t data, uint8_t mode);
OLED_Status_t OLED_WriteBuffer(uint8_t *buffer, uint16_t length, uint8_t mode);
void OLED_SetPos(uint8_t x, uint8_t y);
void OLED_Fill(uint8_t fill_data);
OLED_Status_t OLED_Init(void);

/* 显示控制函数 */
void OLED_Clear(void);
void OLED_On(void);
void OLED_Off(void);
void OLED_SetDisplayMode(OLED_DisplayMode_t mode);
void OLED_SetContrast(uint8_t contrast);
void OLED_SetStartLine(uint8_t line);

/* 文字显示函数 */
void OLED_ShowChinese(uint8_t x, uint8_t y, uint8_t index);
void OLED_ShowChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t size);
void OLED_ShowString(uint8_t x, uint8_t y, char *str, uint8_t size);
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size);
void OLED_ShowFloat(uint8_t x, uint8_t y, float num, uint8_t len, uint8_t decimal, uint8_t size);

/* 图形显示函数 */
void OLED_DrawBMP(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, const uint8_t *bmp);
void OLED_DrawPoint(uint8_t x, uint8_t y, uint8_t mode);
void OLED_DrawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t mode);
void OLED_DrawRectangle(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t mode);
void OLED_DrawCircle(uint8_t x, uint8_t y, uint8_t radius, uint8_t mode);

/* 环境检测系统专用显示函数 */
void OLED_ShowTitle(const char *title);
void OLED_ShowGasConcentration(const char *gasName, float concentration, const char *unit);
void OLED_ShowAlarmStatus(bool isAlarm, const char *alarmType);
void OLED_ShowWiFiStatus(bool isConnected, const char *ssid);
void OLED_ShowSystemTime(uint8_t hour, uint8_t minute, uint8_t second);
void OLED_ShowTemperature(float temperature);
void OLED_ShowHumidity(float humidity);
void OLED_ShowSystemInfo(const char *version, uint32_t uptime);
void OLED_ShowProgressBar(uint8_t x, uint8_t y, uint8_t width, uint8_t height, uint8_t progress);
void OLED_ShowBatteryLevel(uint8_t level);

/* 高级显示功能 */
void OLED_ScrollDisplay(uint8_t direction, uint8_t speed);
void OLED_StopScroll(void);
void OLED_FadeDisplay(uint8_t fadeMode);
void OLED_BlinkDisplay(uint16_t interval);

/* 调试和诊断函数 */
void OLED_TestPattern(void);
void OLED_ShowDebugInfo(void);
OLED_Status_t OLED_SelfTest(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_I2C_OLED_H */