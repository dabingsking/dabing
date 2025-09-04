/**
 * @file    bsp_adc.h
 * @brief   ADC+DMA气体传感器数据采集模块头文件
 * @author  Trae AI Assistant
 * @date    2025-01-17
 * @version v1.0.0
 * @note    支持多通道MQ系列气体传感器数据采集
 *          使用ADC1+DMA1实现高效数据采集
 *          支持连续转换模式和扫描模式
 */

#ifndef __BSP_ADC_H
#define __BSP_ADC_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "stm32f10x.h"
#include "stdbool.h"
#include "stdint.h"

/* ADC配置宏定义 */
#define ADC_MODULE_VERSION          "1.0.0"

/* ADC硬件配置 */
#define GAS_ADC                     ADC1                    // 使用ADC1
#define GAS_ADC_CLK                 RCC_APB2Periph_ADC1     // ADC1时钟
#define GAS_ADC_GPIO_CLK            RCC_APB2Periph_GPIOA    // GPIO时钟
#define GAS_ADC_GPIO_PORT           GPIOA                   // GPIO端口

/* DMA配置 */
#define GAS_ADC_DMA                 DMA1                    // 使用DMA1
#define GAS_ADC_DMA_CLK             RCC_AHBPeriph_DMA1      // DMA1时钟
#define GAS_ADC_DMA_CHANNEL         DMA1_Channel1           // DMA1通道1
#define GAS_ADC_DMA_IRQ             DMA1_Channel1_IRQn      // DMA中断

/* ADC通道配置 */
#define GAS_ADC_CHANNEL_COUNT       4                       // 支持4个气体传感器

/* MQ传感器通道分配 */
#define MQ2_ADC_CHANNEL             ADC_Channel_0           // PA0 - MQ2(可燃气体)
#define MQ2_GPIO_PIN                GPIO_Pin_0

#define MQ7_ADC_CHANNEL             ADC_Channel_1           // PA1 - MQ7(一氧化碳)
#define MQ7_GPIO_PIN                GPIO_Pin_1

#define MQ135_ADC_CHANNEL           ADC_Channel_2           // PA2 - MQ135(空气质量)
#define MQ135_GPIO_PIN              GPIO_Pin_2

#define MQ9_ADC_CHANNEL             ADC_Channel_3           // PA3 - MQ9(可燃气体/CO)
#define MQ9_GPIO_PIN                GPIO_Pin_3

/* ADC采样配置 */
#define ADC_SAMPLE_TIME             ADC_SampleTime_55Cycles5 // 采样时间
#define ADC_CONVERSION_MODE         ADC_Mode_Independent     // 独立模式
#define ADC_DATA_ALIGN              ADC_DataAlign_Right      // 右对齐
#define ADC_EXTERNAL_TRIGGER        ADC_ExternalTrigConv_None // 软件触发

/* DMA配置参数 */
#define DMA_BUFFER_SIZE             (GAS_ADC_CHANNEL_COUNT * 16)  // DMA缓冲区大小(每通道16个采样)
#define DMA_TRANSFER_SIZE           GAS_ADC_CHANNEL_COUNT          // 每次传输大小

/* 数据处理配置 */
#define ADC_RESOLUTION              4096                    // 12位ADC分辨率
#define ADC_REFERENCE_VOLTAGE       3.3f                    // 参考电压(V)
#define ADC_FILTER_DEPTH            16                      // 滤波深度

/* 气体传感器类型枚举 */
typedef enum {
    GAS_SENSOR_MQ2 = 0,     // MQ2 - 可燃气体传感器
    GAS_SENSOR_MQ7,         // MQ7 - 一氧化碳传感器
    GAS_SENSOR_MQ135,       // MQ135 - 空气质量传感器
    GAS_SENSOR_MQ9,         // MQ9 - 可燃气体/CO传感器
    GAS_SENSOR_COUNT        // 传感器总数
} GasSensorType_t;

/* ADC状态枚举 */
typedef enum {
    ADC_STATUS_OK = 0,      // 操作成功
    ADC_STATUS_ERROR,       // 操作失败
    ADC_STATUS_BUSY,        // ADC忙碌
    ADC_STATUS_TIMEOUT,     // 超时
    ADC_STATUS_NOT_INIT     // 未初始化
} ADC_StatusTypeDef;

/* ADC工作模式枚举 */
typedef enum {
    ADC_MODE_SINGLE = 0,    // 单次转换模式
    ADC_MODE_CONTINUOUS,    // 连续转换模式
    ADC_MODE_SCAN           // 扫描模式
} ADC_ModeTypeDef;

/* 气体传感器数据结构 */
typedef struct {
    uint16_t rawValue;      // 原始ADC值
    float voltage;          // 电压值(V)
    float concentration;    // 浓度值(ppm)
    uint32_t timestamp;     // 时间戳
    bool isValid;           // 数据有效标志
} GasSensorData_t;

/* ADC配置结构体 */
typedef struct {
    ADC_ModeTypeDef mode;           // 工作模式
    uint8_t channelCount;           // 通道数量
    uint16_t sampleRate;            // 采样率(Hz)
    bool enableDMA;                 // 使能DMA
    bool enableInterrupt;           // 使能中断
    uint8_t filterDepth;            // 滤波深度
} ADC_ConfigTypeDef;

/* ADC统计信息结构体 */
typedef struct {
    uint32_t totalSamples;          // 总采样数
    uint32_t validSamples;          // 有效采样数
    uint32_t errorCount;            // 错误计数
    uint32_t dmaTransferCount;      // DMA传输计数
    float averageVoltage[GAS_SENSOR_COUNT];  // 平均电压
    float maxVoltage[GAS_SENSOR_COUNT];      // 最大电压
    float minVoltage[GAS_SENSOR_COUNT];      // 最小电压
} ADC_StatisticsTypeDef;

/* 回调函数类型定义 */
typedef void (*ADC_ConversionCompleteCallback_t)(GasSensorData_t *pData, uint8_t channelCount);
typedef void (*ADC_ErrorCallback_t)(ADC_StatusTypeDef errorCode);

/* 基础功能函数 */
ADC_StatusTypeDef ADC_GasSensor_Init(void);
ADC_StatusTypeDef ADC_GasSensor_DeInit(void);
ADC_StatusTypeDef ADC_GasSensor_Config(const ADC_ConfigTypeDef *pConfig);
ADC_StatusTypeDef ADC_GasSensor_Start(void);
ADC_StatusTypeDef ADC_GasSensor_Stop(void);

/* 数据采集函数 */
ADC_StatusTypeDef ADC_GasSensor_StartConversion(void);
ADC_StatusTypeDef ADC_GasSensor_StopConversion(void);
ADC_StatusTypeDef ADC_GasSensor_GetSingleValue(GasSensorType_t sensor, GasSensorData_t *pData);
ADC_StatusTypeDef ADC_GasSensor_GetAllValues(GasSensorData_t *pDataArray);
ADC_StatusTypeDef ADC_GasSensor_GetFilteredValue(GasSensorType_t sensor, GasSensorData_t *pData);

/* DMA相关函数 */
ADC_StatusTypeDef ADC_DMA_Init(void);
ADC_StatusTypeDef ADC_DMA_Start(uint16_t *pBuffer, uint16_t bufferSize);
ADC_StatusTypeDef ADC_DMA_Stop(void);
bool ADC_DMA_IsTransferComplete(void);
void ADC_DMA_ClearFlags(void);

/* 数据处理函数 */
float ADC_ConvertToVoltage(uint16_t adcValue);
float ADC_ConvertToPPM(GasSensorType_t sensor, float voltage);
void ADC_ApplyDigitalFilter(uint16_t *pRawData, uint16_t *pFilteredData, uint8_t depth);
void ADC_CalculateStatistics(const GasSensorData_t *pDataArray, uint8_t count, ADC_StatisticsTypeDef *pStats);

/* 校准函数 */
ADC_StatusTypeDef ADC_GasSensor_Calibrate(void);
ADC_StatusTypeDef ADC_GasSensor_SetCalibrationData(GasSensorType_t sensor, float slope, float offset);
ADC_StatusTypeDef ADC_GasSensor_GetCalibrationData(GasSensorType_t sensor, float *pSlope, float *pOffset);

/* 状态查询函数 */
bool ADC_GasSensor_IsInitialized(void);
bool ADC_GasSensor_IsConverting(void);
ADC_StatusTypeDef ADC_GasSensor_GetStatus(void);
void ADC_GasSensor_GetStatistics(ADC_StatisticsTypeDef *pStats);
uint32_t ADC_GasSensor_GetSampleRate(void);

/* 中断和回调函数 */
void ADC_GasSensor_RegisterCallback(ADC_ConversionCompleteCallback_t convCallback, ADC_ErrorCallback_t errCallback);
void ADC_GasSensor_IRQHandler(void);
void ADC_DMA_IRQHandler(void);

/* 电源管理函数 */
ADC_StatusTypeDef ADC_GasSensor_EnterLowPower(void);
ADC_StatusTypeDef ADC_GasSensor_ExitLowPower(void);
void ADC_GasSensor_EnableSensor(GasSensorType_t sensor, bool enable);

/* 诊断和调试函数 */
void ADC_GasSensor_SelfTest(void);
void ADC_GasSensor_PrintStatus(void);
void ADC_GasSensor_PrintStatistics(void);
ADC_StatusTypeDef ADC_GasSensor_TestChannel(GasSensorType_t sensor);

/* 配置宏 - 可根据需要调整 */
#define ADC_ENABLE_CALIBRATION      1       // 使能校准功能
#define ADC_ENABLE_STATISTICS       1       // 使能统计功能
#define ADC_ENABLE_FILTER           1       // 使能数字滤波
#define ADC_ENABLE_LOW_POWER        1       // 使能低功耗模式
#define ADC_ENABLE_SELF_TEST        1       // 使能自检功能

/* 调试宏 */
#ifdef DEBUG
#define ADC_DEBUG_PRINT(fmt, ...)   printf("[ADC] " fmt "\r\n", ##__VA_ARGS__)
#else
#define ADC_DEBUG_PRINT(fmt, ...)
#endif

/* 错误检查宏 */
#define ADC_CHECK_PARAM(expr)       do { if (!(expr)) return ADC_STATUS_ERROR; } while(0)
#define ADC_CHECK_INIT()            do { if (!ADC_GasSensor_IsInitialized()) return ADC_STATUS_NOT_INIT; } while(0)

#ifdef __cplusplus
}
#endif

#endif /* __BSP_ADC_H */

