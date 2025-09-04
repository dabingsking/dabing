/**
 * @file    bsp_i2c.h
 * @brief   I2C底层驱动模块 - 适配环境检测系统OLED显示
 * @author  Trae AI Assistant
 * @date    2025-01-17
 * @version v1.0.0
 * @note    基于桌面小摆件项目适配，I2C接口从I2C1(PB6/PB7)改为I2C2(PC10/PC11)
 *          避免与原环境检测项目的按键引脚冲突
 */

#ifndef __BSP_I2C_H
#define __BSP_I2C_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "stm32f10x.h"
#include "stdbool.h"

/* I2C配置宏定义 */
#define IIC_I2CX                    I2C2                    // 使用I2C2外设
#define IIC_I2CX_CLK                RCC_APB1Periph_I2C2     // I2C2时钟
#define IIC_I2CX_OWN_ADDRESS7       0x0A                    // STM32作为从机地址
#define IIC_SPEED                   400000                  // I2C通信速度 400kHz
#define CHECK_TIMES                 10                      // 设备检查次数

/* GPIO配置宏定义 - 适配新的引脚分配 */
#define IIC_I2CX_SCL_GPIO_PORT      GPIOC                   // SCL引脚端口
#define IIC_I2CX_SCL_GPIO_CLK       RCC_APB2Periph_GPIOC    // SCL引脚时钟
#define IIC_I2CX_SCL_GPIO_PIN       GPIO_Pin_10             // SCL引脚 PC10

#define IIC_I2CX_SDA_GPIO_PORT      GPIOC                   // SDA引脚端口
#define IIC_I2CX_SDA_GPIO_CLK       RCC_APB2Periph_GPIOC    // SDA引脚时钟
#define IIC_I2CX_SDA_GPIO_PIN       GPIO_Pin_11             // SDA引脚 PC11

/* I2C通信方向定义 */
#define IIC_WRITE                   0                       // 写操作
#define IIC_READ                    1                       // 读操作

/* I2C状态定义 */
typedef enum {
    IIC_OK = 0,                 // 操作成功
    IIC_ERROR,                  // 操作失败
    IIC_TIMEOUT,                // 超时错误
    IIC_DEVICE_NOT_FOUND        // 设备未找到
} IIC_Status_t;

/* GPIO操作宏定义 */
#define IIC_SCL_HIGH()              GPIO_SetBits(IIC_I2CX_SCL_GPIO_PORT, IIC_I2CX_SCL_GPIO_PIN)
#define IIC_SCL_LOW()               GPIO_ResetBits(IIC_I2CX_SCL_GPIO_PORT, IIC_I2CX_SCL_GPIO_PIN)
#define IIC_SDA_HIGH()              GPIO_SetBits(IIC_I2CX_SDA_GPIO_PORT, IIC_I2CX_SDA_GPIO_PIN)
#define IIC_SDA_LOW()               GPIO_ResetBits(IIC_I2CX_SDA_GPIO_PORT, IIC_I2CX_SDA_GPIO_PIN)
#define IIC_SDA_READ()              GPIO_ReadInputDataBit(IIC_I2CX_SDA_GPIO_PORT, IIC_I2CX_SDA_GPIO_PIN)

/* I2C工作模式定义 */
typedef enum {
    IIC_MODE_HARDWARE = 0,      // 硬件I2C模式
    IIC_MODE_SOFTWARE           // 软件I2C模式
} IIC_Mode_t;

/* I2C速度等级定义 */
typedef enum {
    IIC_SPEED_STANDARD = 100000,    // 标准模式 100kHz
    IIC_SPEED_FAST = 400000,        // 快速模式 400kHz
    IIC_SPEED_FAST_PLUS = 1000000   // 快速模式+ 1MHz
} IIC_Speed_t;

/* 基础功能函数 */
void IIC_GPIO_Config(void);
void IIC_Mode_Config(void);
void IIC_Init(void);
void IIC_Delay(void);

/* I2C通信控制函数 */
void IIC_Start(void);
void IIC_Stop(void);
uint8_t IIC_SendData(uint8_t data);
uint8_t IIC_AddressMatching(uint8_t address, uint8_t direction);
IIC_Status_t IIC_CheckDevice(uint8_t address);

/* 高级功能函数 */
uint8_t IIC_ReceiveData(void);
void IIC_SendAck(void);
void IIC_SendNack(void);
uint8_t IIC_WaitAck(void);

/* 总线状态管理函数 */
bool IIC_IsBusy(void);
void IIC_BusReset(void);
IIC_Status_t IIC_GetLastError(void);

/* 调试和诊断函数 */
void IIC_ScanDevices(void);
uint32_t IIC_GetTransferCount(void);
void IIC_ResetTransferCount(void);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_I2C_H */

