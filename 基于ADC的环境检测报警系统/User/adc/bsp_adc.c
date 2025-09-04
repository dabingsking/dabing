/**
 * @file    bsp_adc.c
 * @brief   ADC+DMA气体传感器数据采集模块实现文件
 * @author  Trae AI Assistant
 * @date    2025-01-17
 * @version v1.0.0
 * @note    支持多通道MQ系列气体传感器数据采集
 *          使用ADC1+DMA1实现高效数据采集
 *          支持连续转换模式和扫描模式
 */

/* 包含文件 */
#include "bsp_adc.h"
#include "../delay/bsp_delay.h"
#include <string.h>
#include <math.h>

/* 私有宏定义 */
#define ADC_TIMEOUT_MS              1000    // ADC操作超时时间
#define ADC_CALIBRATION_SAMPLES     100     // 校准采样数
#define ADC_STABILIZATION_TIME      50      // 稳定时间(ms)

/* 私有变量 */
static bool s_adcInitialized = false;           // ADC初始化标志
static bool s_adcConverting = false;            // ADC转换状态
static ADC_ConfigTypeDef s_adcConfig;           // ADC配置
static ADC_StatisticsTypeDef s_adcStatistics;   // ADC统计信息

/* DMA缓冲区 */
static uint16_t s_dmaBuffer[DMA_BUFFER_SIZE];    // DMA数据缓冲区
static uint16_t s_filterBuffer[GAS_SENSOR_COUNT][ADC_FILTER_DEPTH];  // 滤波缓冲区
static uint8_t s_filterIndex[GAS_SENSOR_COUNT];  // 滤波索引

/* 校准数据 */
static float s_calibrationSlope[GAS_SENSOR_COUNT] = {1.0f, 1.0f, 1.0f, 1.0f};
static float s_calibrationOffset[GAS_SENSOR_COUNT] = {0.0f, 0.0f, 0.0f, 0.0f};

/* 回调函数指针 */
static ADC_ConversionCompleteCallback_t s_convCompleteCallback = NULL;
static ADC_ErrorCallback_t s_errorCallback = NULL;

/* 私有函数声明 */
static void ADC_GPIO_Config(void);
static void ADC_Config(void);
static void ADC_DMA_Config(void);
static void ADC_NVIC_Config(void);
static void ADC_Calibration(void);
static void ADC_ProcessDMAData(void);
static float ADC_GetSensorPPM(GasSensorType_t sensor, float voltage);
static void ADC_UpdateStatistics(const GasSensorData_t *pData);
static uint16_t ADC_ApplyFilter(GasSensorType_t sensor, uint16_t newValue);

/**
 * @brief   初始化ADC气体传感器模块
 * @param   None
 * @retval  ADC_STATUS_OK: 初始化成功
 *          ADC_STATUS_ERROR: 初始化失败
 * @note    配置ADC1、DMA1和相关GPIO
 */
ADC_StatusTypeDef ADC_GasSensor_Init(void)
{
    /* 检查是否已初始化 */
    if (s_adcInitialized) {
        return ADC_STATUS_OK;
    }
    
    /* 清零统计信息 */
    memset(&s_adcStatistics, 0, sizeof(s_adcStatistics));
    memset(s_filterBuffer, 0, sizeof(s_filterBuffer));
    memset(s_filterIndex, 0, sizeof(s_filterIndex));
    
    /* 配置默认参数 */
    s_adcConfig.mode = ADC_MODE_CONTINUOUS;
    s_adcConfig.channelCount = GAS_SENSOR_COUNT;
    s_adcConfig.sampleRate = 100;  // 100Hz
    s_adcConfig.enableDMA = true;
    s_adcConfig.enableInterrupt = true;
    s_adcConfig.filterDepth = ADC_FILTER_DEPTH;
    
    /* 配置GPIO */
    ADC_GPIO_Config();
    
    /* 配置ADC */
    ADC_Config();
    
    /* 配置DMA */
    if (s_adcConfig.enableDMA) {
        ADC_DMA_Config();
    }
    
    /* 配置中断 */
    if (s_adcConfig.enableInterrupt) {
        ADC_NVIC_Config();
    }
    
    /* ADC校准 */
    ADC_Calibration();
    
    /* 稳定延时 */
    Delay_ms(ADC_STABILIZATION_TIME);
    
    /* 设置初始化标志 */
    s_adcInitialized = true;
    
    ADC_DEBUG_PRINT("ADC Gas Sensor initialized successfully");
    
    return ADC_STATUS_OK;
}

/**
 * @brief   反初始化ADC气体传感器模块
 * @param   None
 * @retval  ADC_STATUS_OK: 反初始化成功
 * @note    关闭ADC、DMA和相关时钟
 */
ADC_StatusTypeDef ADC_GasSensor_DeInit(void)
{
    if (!s_adcInitialized) {
        return ADC_STATUS_NOT_INIT;
    }
    
    /* 停止转换 */
    ADC_GasSensor_StopConversion();
    
    /* 关闭ADC */
    ADC_Cmd(GAS_ADC, DISABLE);
    
    /* 关闭DMA */
    DMA_Cmd(GAS_ADC_DMA_CHANNEL, DISABLE);
    
    /* 关闭时钟 */
    RCC_APB2PeriphClockCmd(GAS_ADC_CLK, DISABLE);
    RCC_AHBPeriphClockCmd(GAS_ADC_DMA_CLK, DISABLE);
    
    /* 清除标志 */
    s_adcInitialized = false;
    s_adcConverting = false;
    
    ADC_DEBUG_PRINT("ADC Gas Sensor deinitialized");
    
    return ADC_STATUS_OK;
}

/**
 * @brief   配置ADC参数
 * @param   pConfig: 配置参数指针
 * @retval  ADC_STATUS_OK: 配置成功
 *          ADC_STATUS_ERROR: 配置失败
 * @note    动态配置ADC工作参数
 */
ADC_StatusTypeDef ADC_GasSensor_Config(const ADC_ConfigTypeDef *pConfig)
{
    ADC_CHECK_PARAM(pConfig != NULL);
    ADC_CHECK_INIT();
    
    /* 停止当前转换 */
    if (s_adcConverting) {
        ADC_GasSensor_StopConversion();
    }
    
    /* 更新配置 */
    memcpy(&s_adcConfig, pConfig, sizeof(ADC_ConfigTypeDef));
    
    /* 重新配置ADC */
    ADC_Config();
    
    ADC_DEBUG_PRINT("ADC configuration updated");
    
    return ADC_STATUS_OK;
}

/**
 * @brief   启动ADC气体传感器
 * @param   None
 * @retval  ADC_STATUS_OK: 启动成功
 *          ADC_STATUS_ERROR: 启动失败
 * @note    开始连续采集模式
 */
ADC_StatusTypeDef ADC_GasSensor_Start(void)
{
    ADC_CHECK_INIT();
    
    if (s_adcConverting) {
        return ADC_STATUS_BUSY;
    }
    
    /* 启动DMA */
    if (s_adcConfig.enableDMA) {
        DMA_Cmd(GAS_ADC_DMA_CHANNEL, ENABLE);
    }
    
    /* 启动ADC */
    ADC_Cmd(GAS_ADC, ENABLE);
    
    /* 开始转换 */
    return ADC_GasSensor_StartConversion();
}

/**
 * @brief   停止ADC气体传感器
 * @param   None
 * @retval  ADC_STATUS_OK: 停止成功
 * @note    停止连续采集模式
 */
ADC_StatusTypeDef ADC_GasSensor_Stop(void)
{
    ADC_CHECK_INIT();
    
    /* 停止转换 */
    ADC_GasSensor_StopConversion();
    
    /* 停止DMA */
    if (s_adcConfig.enableDMA) {
        DMA_Cmd(GAS_ADC_DMA_CHANNEL, DISABLE);
    }
    
    /* 停止ADC */
    ADC_Cmd(GAS_ADC, DISABLE);
    
    ADC_DEBUG_PRINT("ADC Gas Sensor stopped");
    
    return ADC_STATUS_OK;
}

/**
 * @brief   开始ADC转换
 * @param   None
 * @retval  ADC_STATUS_OK: 开始成功
 *          ADC_STATUS_ERROR: 开始失败
 * @note    启动软件触发转换
 */
ADC_StatusTypeDef ADC_GasSensor_StartConversion(void)
{
    ADC_CHECK_INIT();
    
    if (s_adcConverting) {
        return ADC_STATUS_BUSY;
    }
    
    /* 清除DMA标志 */
    ADC_DMA_ClearFlags();
    
    /* 启动软件转换 */
    ADC_SoftwareStartConvCmd(GAS_ADC, ENABLE);
    
    /* 设置转换状态 */
    s_adcConverting = true;
    
    ADC_DEBUG_PRINT("ADC conversion started");
    
    return ADC_STATUS_OK;
}

/**
 * @brief   停止ADC转换
 * @param   None
 * @retval  ADC_STATUS_OK: 停止成功
 * @note    停止软件触发转换
 */
ADC_StatusTypeDef ADC_GasSensor_StopConversion(void)
{
    ADC_CHECK_INIT();
    
    /* 停止软件转换 */
    ADC_SoftwareStartConvCmd(GAS_ADC, DISABLE);
    
    /* 清除转换状态 */
    s_adcConverting = false;
    
    ADC_DEBUG_PRINT("ADC conversion stopped");
    
    return ADC_STATUS_OK;
}

/**
 * @brief   获取单个传感器数据
 * @param   sensor: 传感器类型
 * @param   pData: 数据结构指针
 * @retval  ADC_STATUS_OK: 获取成功
 *          ADC_STATUS_ERROR: 获取失败
 * @note    获取指定传感器的最新数据
 */
ADC_StatusTypeDef ADC_GasSensor_GetSingleValue(GasSensorType_t sensor, GasSensorData_t *pData)
{
    uint16_t adcValue;
    uint8_t channel;
    
    ADC_CHECK_PARAM(pData != NULL);
    ADC_CHECK_PARAM(sensor < GAS_SENSOR_COUNT);
    ADC_CHECK_INIT();
    
    /* 获取对应通道 */
    switch (sensor) {
        case GAS_SENSOR_MQ2:
            channel = 0;
            break;
        case GAS_SENSOR_MQ7:
            channel = 1;
            break;
        case GAS_SENSOR_MQ135:
            channel = 2;
            break;
        case GAS_SENSOR_MQ9:
            channel = 3;
            break;
        default:
            return ADC_STATUS_ERROR;
    }
    
    /* 从DMA缓冲区获取最新数据 */
    adcValue = s_dmaBuffer[channel];
    
    /* 应用数字滤波 */
    if (s_adcConfig.filterDepth > 1) {
        adcValue = ADC_ApplyFilter(sensor, adcValue);
    }
    
    /* 填充数据结构 */
    pData->rawValue = adcValue;
    pData->voltage = ADC_ConvertToVoltage(adcValue);
    pData->concentration = ADC_ConvertToPPM(sensor, pData->voltage);
    pData->timestamp = 0;  // 需要系统时钟支持
    pData->isValid = (adcValue > 0 && adcValue < ADC_RESOLUTION);
    
    /* 更新统计信息 */
    if (pData->isValid) {
        ADC_UpdateStatistics(pData);
    }
    
    return ADC_STATUS_OK;
}

/**
 * @brief   获取所有传感器数据
 * @param   pDataArray: 数据数组指针
 * @retval  ADC_STATUS_OK: 获取成功
 *          ADC_STATUS_ERROR: 获取失败
 * @note    一次性获取所有传感器数据
 */
ADC_StatusTypeDef ADC_GasSensor_GetAllValues(GasSensorData_t *pDataArray)
{
    ADC_StatusTypeDef status;
    uint8_t i;
    
    ADC_CHECK_PARAM(pDataArray != NULL);
    ADC_CHECK_INIT();
    
    /* 逐个获取传感器数据 */
    for (i = 0; i < GAS_SENSOR_COUNT; i++) {
        status = ADC_GasSensor_GetSingleValue((GasSensorType_t)i, &pDataArray[i]);
        if (status != ADC_STATUS_OK) {
            return status;
        }
    }
    
    return ADC_STATUS_OK;
}

/**
 * @brief   获取滤波后的传感器数据
 * @param   sensor: 传感器类型
 * @param   pData: 数据结构指针
 * @retval  ADC_STATUS_OK: 获取成功
 *          ADC_STATUS_ERROR: 获取失败
 * @note    返回经过数字滤波处理的数据
 */
ADC_StatusTypeDef ADC_GasSensor_GetFilteredValue(GasSensorType_t sensor, GasSensorData_t *pData)
{
    /* 直接调用单个传感器获取函数，内部已包含滤波 */
    return ADC_GasSensor_GetSingleValue(sensor, pData);
}

/**
 * @brief   初始化DMA
 * @param   None
 * @retval  ADC_STATUS_OK: 初始化成功
 * @note    配置DMA1通道1用于ADC数据传输
 */
ADC_StatusTypeDef ADC_DMA_Init(void)
{
    DMA_InitTypeDef DMA_InitStructure;
    
    /* 使能DMA1时钟 */
    RCC_AHBPeriphClockCmd(GAS_ADC_DMA_CLK, ENABLE);
    
    /* DMA1通道1配置 */
    DMA_DeInit(GAS_ADC_DMA_CHANNEL);
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&GAS_ADC->DR;  // ADC数据寄存器地址
    DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)s_dmaBuffer;       // 内存地址
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC;                  // 外设作为数据源
    DMA_InitStructure.DMA_BufferSize = DMA_TRANSFER_SIZE;               // 传输大小
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;    // 外设地址不递增
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;             // 内存地址递增
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;  // 外设数据宽度16位
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;          // 内存数据宽度16位
    DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;                     // 循环模式
    DMA_InitStructure.DMA_Priority = DMA_Priority_High;                 // 高优先级
    DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;                        // 非内存到内存
    DMA_Init(GAS_ADC_DMA_CHANNEL, &DMA_InitStructure);
    
    /* 使能DMA传输完成中断 */
    DMA_ITConfig(GAS_ADC_DMA_CHANNEL, DMA_IT_TC, ENABLE);
    
    return ADC_STATUS_OK;
}

/**
 * @brief   启动DMA传输
 * @param   pBuffer: 缓冲区指针
 * @param   bufferSize: 缓冲区大小
 * @retval  ADC_STATUS_OK: 启动成功
 * @note    开始DMA数据传输
 */
ADC_StatusTypeDef ADC_DMA_Start(uint16_t *pBuffer, uint16_t bufferSize)
{
    ADC_CHECK_PARAM(pBuffer != NULL);
    ADC_CHECK_PARAM(bufferSize > 0);
    
    /* 停止DMA */
    DMA_Cmd(GAS_ADC_DMA_CHANNEL, DISABLE);
    
    /* 设置新的缓冲区 */
    DMA_SetCurrDataCounter(GAS_ADC_DMA_CHANNEL, bufferSize);
    GAS_ADC_DMA_CHANNEL->CMAR = (uint32_t)pBuffer;
    
    /* 启动DMA */
    DMA_Cmd(GAS_ADC_DMA_CHANNEL, ENABLE);
    
    return ADC_STATUS_OK;
}

/**
 * @brief   停止DMA传输
 * @param   None
 * @retval  ADC_STATUS_OK: 停止成功
 * @note    停止DMA数据传输
 */
ADC_StatusTypeDef ADC_DMA_Stop(void)
{
    /* 停止DMA */
    DMA_Cmd(GAS_ADC_DMA_CHANNEL, DISABLE);
    
    return ADC_STATUS_OK;
}

/**
 * @brief   检查DMA传输是否完成
 * @param   None
 * @retval  true: 传输完成, false: 传输未完成
 * @note    检查DMA传输完成标志
 */
bool ADC_DMA_IsTransferComplete(void)
{
    return (DMA_GetFlagStatus(DMA1_FLAG_TC1) == SET);
}

/**
 * @brief   清除DMA标志
 * @param   None
 * @retval  None
 * @note    清除DMA相关标志位
 */
void ADC_DMA_ClearFlags(void)
{
    DMA_ClearFlag(DMA1_FLAG_GL1 | DMA1_FLAG_TC1 | DMA1_FLAG_HT1 | DMA1_FLAG_TE1);
}

/**
 * @brief   将ADC值转换为电压
 * @param   adcValue: ADC原始值
 * @retval  电压值(V)
 * @note    根据ADC分辨率和参考电压计算
 */
float ADC_ConvertToVoltage(uint16_t adcValue)
{
    return ((float)adcValue * ADC_REFERENCE_VOLTAGE) / ADC_RESOLUTION;
}

/**
 * @brief   将电压转换为PPM浓度
 * @param   sensor: 传感器类型
 * @param   voltage: 电压值
 * @retval  浓度值(ppm)
 * @note    根据传感器特性曲线计算浓度
 */
float ADC_ConvertToPPM(GasSensorType_t sensor, float voltage)
{
    float ppm = 0.0f;
    
    /* 应用校准参数 */
    voltage = voltage * s_calibrationSlope[sensor] + s_calibrationOffset[sensor];
    
    /* 根据传感器类型计算PPM */
    switch (sensor) {
        case GAS_SENSOR_MQ2:
            /* MQ2传感器特性曲线 - 可燃气体 */
            ppm = ADC_GetSensorPPM(sensor, voltage);
            break;
            
        case GAS_SENSOR_MQ7:
            /* MQ7传感器特性曲线 - 一氧化碳 */
            ppm = ADC_GetSensorPPM(sensor, voltage);
            break;
            
        case GAS_SENSOR_MQ135:
            /* MQ135传感器特性曲线 - 空气质量 */
            ppm = ADC_GetSensorPPM(sensor, voltage);
            break;
            
        case GAS_SENSOR_MQ9:
            /* MQ9传感器特性曲线 - 可燃气体/CO */
            ppm = ADC_GetSensorPPM(sensor, voltage);
            break;
            
        default:
            ppm = 0.0f;
            break;
    }
    
    return ppm;
}

/**
 * @brief   应用数字滤波
 * @param   pRawData: 原始数据指针
 * @param   pFilteredData: 滤波后数据指针
 * @param   depth: 滤波深度
 * @retval  None
 * @note    使用移动平均滤波算法
 */
void ADC_ApplyDigitalFilter(uint16_t *pRawData, uint16_t *pFilteredData, uint8_t depth)
{
    uint8_t i, j;
    uint32_t sum;
    
    if (pRawData == NULL || pFilteredData == NULL || depth == 0) {
        return;
    }
    
    for (i = 0; i < GAS_SENSOR_COUNT; i++) {
        sum = 0;
        for (j = 0; j < depth; j++) {
            sum += pRawData[i * depth + j];
        }
        pFilteredData[i] = sum / depth;
    }
}

/**
 * @brief   计算统计信息
 * @param   pDataArray: 数据数组指针
 * @param   count: 数据数量
 * @param   pStats: 统计信息指针
 * @retval  None
 * @note    计算平均值、最大值、最小值等统计信息
 */
void ADC_CalculateStatistics(const GasSensorData_t *pDataArray, uint8_t count, ADC_StatisticsTypeDef *pStats)
{
    uint8_t i;
    
    if (pDataArray == NULL || pStats == NULL || count == 0) {
        return;
    }
    
    /* 初始化统计数据 */
    for (i = 0; i < GAS_SENSOR_COUNT; i++) {
        pStats->averageVoltage[i] = 0.0f;
        pStats->maxVoltage[i] = 0.0f;
        pStats->minVoltage[i] = ADC_REFERENCE_VOLTAGE;
    }
    
    /* 计算统计信息 */
    for (i = 0; i < count && i < GAS_SENSOR_COUNT; i++) {
        if (pDataArray[i].isValid) {
            pStats->averageVoltage[i] = pDataArray[i].voltage;
            
            if (pDataArray[i].voltage > pStats->maxVoltage[i]) {
                pStats->maxVoltage[i] = pDataArray[i].voltage;
            }
            
            if (pDataArray[i].voltage < pStats->minVoltage[i]) {
                pStats->minVoltage[i] = pDataArray[i].voltage;
            }
            
            pStats->validSamples++;
        }
        pStats->totalSamples++;
    }
}

/**
 * @brief   ADC校准
 * @param   None
 * @retval  ADC_STATUS_OK: 校准成功
 *          ADC_STATUS_ERROR: 校准失败
 * @note    执行ADC硬件校准
 */
ADC_StatusTypeDef ADC_GasSensor_Calibrate(void)
{
    uint32_t timeout = 0;
    
    ADC_CHECK_INIT();
    
    /* 复位校准寄存器 */
    ADC_ResetCalibration(GAS_ADC);
    
    /* 等待校准寄存器复位完成 */
    timeout = ADC_TIMEOUT_MS * 1000;
    while (ADC_GetResetCalibrationStatus(GAS_ADC) && timeout--) {
        if (timeout == 0) {
            return ADC_STATUS_TIMEOUT;
        }
    }
    
    /* 开始校准 */
    ADC_StartCalibration(GAS_ADC);
    
    /* 等待校准完成 */
    timeout = ADC_TIMEOUT_MS * 1000;
    while (ADC_GetCalibrationStatus(GAS_ADC) && timeout--) {
        if (timeout == 0) {
            return ADC_STATUS_TIMEOUT;
        }
    }
    
    ADC_DEBUG_PRINT("ADC calibration completed");
    
    return ADC_STATUS_OK;
}

/**
 * @brief   设置传感器校准数据
 * @param   sensor: 传感器类型
 * @param   slope: 斜率
 * @param   offset: 偏移量
 * @retval  ADC_STATUS_OK: 设置成功
 *          ADC_STATUS_ERROR: 设置失败
 * @note    设置传感器的校准参数
 */
ADC_StatusTypeDef ADC_GasSensor_SetCalibrationData(GasSensorType_t sensor, float slope, float offset)
{
    ADC_CHECK_PARAM(sensor < GAS_SENSOR_COUNT);
    
    s_calibrationSlope[sensor] = slope;
    s_calibrationOffset[sensor] = offset;
    
    ADC_DEBUG_PRINT("Calibration data set for sensor %d: slope=%.3f, offset=%.3f", sensor, slope, offset);
    
    return ADC_STATUS_OK;
}

/**
 * @brief   获取传感器校准数据
 * @param   sensor: 传感器类型
 * @param   pSlope: 斜率指针
 * @param   pOffset: 偏移量指针
 * @retval  ADC_STATUS_OK: 获取成功
 *          ADC_STATUS_ERROR: 获取失败
 * @note    获取传感器的校准参数
 */
ADC_StatusTypeDef ADC_GasSensor_GetCalibrationData(GasSensorType_t sensor, float *pSlope, float *pOffset)
{
    ADC_CHECK_PARAM(sensor < GAS_SENSOR_COUNT);
    ADC_CHECK_PARAM(pSlope != NULL && pOffset != NULL);
    
    *pSlope = s_calibrationSlope[sensor];
    *pOffset = s_calibrationOffset[sensor];
    
    return ADC_STATUS_OK;
}

/**
 * @brief   检查ADC是否已初始化
 * @param   None
 * @retval  true: 已初始化, false: 未初始化
 * @note    返回ADC初始化状态
 */
bool ADC_GasSensor_IsInitialized(void)
{
    return s_adcInitialized;
}

/**
 * @brief   检查ADC是否正在转换
 * @param   None
 * @retval  true: 正在转换, false: 未转换
 * @note    返回ADC转换状态
 */
bool ADC_GasSensor_IsConverting(void)
{
    return s_adcConverting;
}

/**
 * @brief   获取ADC状态
 * @param   None
 * @retval  ADC状态
 * @note    返回当前ADC工作状态
 */
ADC_StatusTypeDef ADC_GasSensor_GetStatus(void)
{
    if (!s_adcInitialized) {
        return ADC_STATUS_NOT_INIT;
    }
    
    if (s_adcConverting) {
        return ADC_STATUS_BUSY;
    }
    
    return ADC_STATUS_OK;
}

/**
 * @brief   获取统计信息
 * @param   pStats: 统计信息指针
 * @retval  None
 * @note    获取ADC运行统计信息
 */
void ADC_GasSensor_GetStatistics(ADC_StatisticsTypeDef *pStats)
{
    if (pStats != NULL) {
        memcpy(pStats, &s_adcStatistics, sizeof(ADC_StatisticsTypeDef));
    }
}

/**
 * @brief   获取采样率
 * @param   None
 * @retval  采样率(Hz)
 * @note    返回当前配置的采样率
 */
uint32_t ADC_GasSensor_GetSampleRate(void)
{
    return s_adcConfig.sampleRate;
}

/**
 * @brief   注册回调函数
 * @param   convCallback: 转换完成回调函数
 * @param   errCallback: 错误回调函数
 * @retval  None
 * @note    注册ADC事件回调函数
 */
void ADC_GasSensor_RegisterCallback(ADC_ConversionCompleteCallback_t convCallback, ADC_ErrorCallback_t errCallback)
{
    s_convCompleteCallback = convCallback;
    s_errorCallback = errCallback;
}

/**
 * @brief   ADC中断处理函数
 * @param   None
 * @retval  None
 * @note    处理ADC相关中断
 */
void ADC_GasSensor_IRQHandler(void)
{
    /* 处理ADC中断 */
    if (ADC_GetITStatus(GAS_ADC, ADC_IT_EOC) == SET) {
        ADC_ClearITPendingBit(GAS_ADC, ADC_IT_EOC);
        
        /* 处理转换完成 */
        ADC_ProcessDMAData();
    }
}

/**
 * @brief   DMA中断处理函数
 * @param   None
 * @retval  None
 * @note    处理DMA传输完成中断
 */
void ADC_DMA_IRQHandler(void)
{
    /* 检查DMA传输完成中断 */
    if (DMA_GetITStatus(DMA1_IT_TC1) == SET) {
        DMA_ClearITPendingBit(DMA1_IT_TC1);
        
        /* 更新统计信息 */
        s_adcStatistics.dmaTransferCount++;
        
        /* 处理DMA数据 */
        ADC_ProcessDMAData();
        
        /* 调用回调函数 */
        if (s_convCompleteCallback != NULL) {
            GasSensorData_t dataArray[GAS_SENSOR_COUNT];
            if (ADC_GasSensor_GetAllValues(dataArray) == ADC_STATUS_OK) {
                s_convCompleteCallback(dataArray, GAS_SENSOR_COUNT);
            }
        }
    }
    
    /* 检查DMA错误中断 */
    if (DMA_GetITStatus(DMA1_IT_TE1) == SET) {
        DMA_ClearITPendingBit(DMA1_IT_TE1);
        
        /* 更新错误计数 */
        s_adcStatistics.errorCount++;
        
        /* 调用错误回调函数 */
        if (s_errorCallback != NULL) {
            s_errorCallback(ADC_STATUS_ERROR);
        }
    }
}

/**
 * @brief   进入低功耗模式
 * @param   None
 * @retval  ADC_STATUS_OK: 进入成功
 * @note    关闭ADC以降低功耗
 */
ADC_StatusTypeDef ADC_GasSensor_EnterLowPower(void)
{
    ADC_CHECK_INIT();
    
    /* 停止转换 */
    ADC_GasSensor_StopConversion();
    
    /* 关闭ADC */
    ADC_Cmd(GAS_ADC, DISABLE);
    
    ADC_DEBUG_PRINT("ADC entered low power mode");
    
    return ADC_STATUS_OK;
}

/**
 * @brief   退出低功耗模式
 * @param   None
 * @retval  ADC_STATUS_OK: 退出成功
 * @note    重新启动ADC
 */
ADC_StatusTypeDef ADC_GasSensor_ExitLowPower(void)
{
    ADC_CHECK_INIT();
    
    /* 启动ADC */
    ADC_Cmd(GAS_ADC, ENABLE);
    
    /* 稳定延时 */
    Delay_ms(10);
    
    /* 重新校准 */
    ADC_GasSensor_Calibrate();
    
    ADC_DEBUG_PRINT("ADC exited low power mode");
    
    return ADC_STATUS_OK;
}

/**
 * @brief   使能/禁用传感器
 * @param   sensor: 传感器类型
 * @param   enable: 使能标志
 * @retval  None
 * @note    控制单个传感器的使能状态
 */
void ADC_GasSensor_EnableSensor(GasSensorType_t sensor, bool enable)
{
    /* 这里可以添加传感器电源控制逻辑 */
    /* 例如通过GPIO控制传感器的电源开关 */
    
    ADC_DEBUG_PRINT("Sensor %d %s", sensor, enable ? "enabled" : "disabled");
}

/**
 * @brief   ADC自检
 * @param   None
 * @retval  None
 * @note    执行ADC系统自检
 */
void ADC_GasSensor_SelfTest(void)
{
    GasSensorData_t testData;
    uint8_t i;
    bool testPassed = true;
    
    ADC_DEBUG_PRINT("Starting ADC self test...");
    
    /* 检查初始化状态 */
    if (!ADC_GasSensor_IsInitialized()) {
        ADC_DEBUG_PRINT("Self test failed: ADC not initialized");
        return;
    }
    
    /* 测试每个通道 */
    for (i = 0; i < GAS_SENSOR_COUNT; i++) {
        if (ADC_GasSensor_TestChannel((GasSensorType_t)i) != ADC_STATUS_OK) {
            ADC_DEBUG_PRINT("Self test failed: Channel %d error", i);
            testPassed = false;
        }
    }
    
    /* 测试DMA */
    if (!ADC_DMA_IsTransferComplete()) {
        ADC_DEBUG_PRINT("Self test warning: DMA not active");
    }
    
    ADC_DEBUG_PRINT("ADC self test %s", testPassed ? "PASSED" : "FAILED");
}

/**
 * @brief   打印ADC状态
 * @param   None
 * @retval  None
 * @note    打印当前ADC工作状态
 */
void ADC_GasSensor_PrintStatus(void)
{
    ADC_DEBUG_PRINT("=== ADC Gas Sensor Status ===");
    ADC_DEBUG_PRINT("Initialized: %s", s_adcInitialized ? "Yes" : "No");
    ADC_DEBUG_PRINT("Converting: %s", s_adcConverting ? "Yes" : "No");
    ADC_DEBUG_PRINT("Mode: %d", s_adcConfig.mode);
    ADC_DEBUG_PRINT("Channels: %d", s_adcConfig.channelCount);
    ADC_DEBUG_PRINT("Sample Rate: %d Hz", s_adcConfig.sampleRate);
    ADC_DEBUG_PRINT("DMA Enabled: %s", s_adcConfig.enableDMA ? "Yes" : "No");
    ADC_DEBUG_PRINT("Filter Depth: %d", s_adcConfig.filterDepth);
}

/**
 * @brief   打印统计信息
 * @param   None
 * @retval  None
 * @note    打印ADC运行统计信息
 */
void ADC_GasSensor_PrintStatistics(void)
{
    uint8_t i;
    
    ADC_DEBUG_PRINT("=== ADC Statistics ===");
    ADC_DEBUG_PRINT("Total Samples: %lu", s_adcStatistics.totalSamples);
    ADC_DEBUG_PRINT("Valid Samples: %lu", s_adcStatistics.validSamples);
    ADC_DEBUG_PRINT("Error Count: %lu", s_adcStatistics.errorCount);
    ADC_DEBUG_PRINT("DMA Transfers: %lu", s_adcStatistics.dmaTransferCount);
    
    for (i = 0; i < GAS_SENSOR_COUNT; i++) {
        ADC_DEBUG_PRINT("Channel %d - Avg: %.3fV, Max: %.3fV, Min: %.3fV", 
                       i, s_adcStatistics.averageVoltage[i], 
                       s_adcStatistics.maxVoltage[i], 
                       s_adcStatistics.minVoltage[i]);
    }
}

/**
 * @brief   测试ADC通道
 * @param   sensor: 传感器类型
 * @retval  ADC_STATUS_OK: 测试通过
 *          ADC_STATUS_ERROR: 测试失败
 * @note    测试指定ADC通道的功能
 */
ADC_StatusTypeDef ADC_GasSensor_TestChannel(GasSensorType_t sensor)
{
    GasSensorData_t testData;
    ADC_StatusTypeDef status;
    
    /* 获取传感器数据 */
    status = ADC_GasSensor_GetSingleValue(sensor, &testData);
    if (status != ADC_STATUS_OK) {
        return status;
    }
    
    /* 检查数据有效性 */
    if (!testData.isValid) {
        return ADC_STATUS_ERROR;
    }
    
    /* 检查电压范围 */
    if (testData.voltage < 0.0f || testData.voltage > ADC_REFERENCE_VOLTAGE) {
        return ADC_STATUS_ERROR;
    }
    
    return ADC_STATUS_OK;
}

/* 私有函数实现 */

/**
 * @brief   配置ADC相关GPIO
 * @param   None
 * @retval  None
 * @note    配置PA0-PA3为模拟输入
 */
static void ADC_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    /* 使能GPIO时钟 */
    RCC_APB2PeriphClockCmd(GAS_ADC_GPIO_CLK, ENABLE);
    
    /* 配置ADC通道对应的GPIO */
    GPIO_InitStructure.GPIO_Pin = MQ2_GPIO_PIN | MQ7_GPIO_PIN | MQ135_GPIO_PIN | MQ9_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;  // 模拟输入模式
    GPIO_Init(GAS_ADC_GPIO_PORT, &GPIO_InitStructure);
}

/**
 * @brief   配置ADC
 * @param   None
 * @retval  None
 * @note    配置ADC1的工作参数
 */
static void ADC_Config(void)
{
    ADC_InitTypeDef ADC_InitStructure;
    
    /* 使能ADC1时钟 */
    RCC_APB2PeriphClockCmd(GAS_ADC_CLK, ENABLE);
    
    /* 配置ADC时钟 */
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);  // ADC时钟为PCLK2/6 = 72MHz/6 = 12MHz
    
    /* ADC1配置 */
    ADC_InitStructure.ADC_Mode = ADC_CONVERSION_MODE;           // 独立模式
    ADC_InitStructure.ADC_ScanConvMode = ENABLE;                // 扫描模式
    ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;          // 连续转换模式
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_EXTERNAL_TRIGGER; // 软件触发
    ADC_InitStructure.ADC_DataAlign = ADC_DATA_ALIGN;           // 右对齐
    ADC_InitStructure.ADC_NbrOfChannel = GAS_ADC_CHANNEL_COUNT; // 转换通道数
    ADC_Init(GAS_ADC, &ADC_InitStructure);
    
    /* 配置ADC通道 */
    ADC_RegularChannelConfig(GAS_ADC, MQ2_ADC_CHANNEL, 1, ADC_SAMPLE_TIME);
    ADC_RegularChannelConfig(GAS_ADC, MQ7_ADC_CHANNEL, 2, ADC_SAMPLE_TIME);
    ADC_RegularChannelConfig(GAS_ADC, MQ135_ADC_CHANNEL, 3, ADC_SAMPLE_TIME);
    ADC_RegularChannelConfig(GAS_ADC, MQ9_ADC_CHANNEL, 4, ADC_SAMPLE_TIME);
    
    /* 使能ADC的DMA请求 */
    if (s_adcConfig.enableDMA) {
        ADC_DMACmd(GAS_ADC, ENABLE);
    }
    
    /* 使能ADC */
    ADC_Cmd(GAS_ADC, ENABLE);
}

/**
 * @brief   配置DMA
 * @param   None
 * @retval  None
 * @note    配置DMA1通道1
 */
static void ADC_DMA_Config(void)
{
    ADC_DMA_Init();
    
    /* 启动DMA */
    ADC_DMA_Start(s_dmaBuffer, DMA_TRANSFER_SIZE);
}

/**
 * @brief   配置NVIC
 * @param   None
 * @retval  None
 * @note    配置ADC和DMA中断
 */
static void ADC_NVIC_Config(void)
{
    NVIC_InitTypeDef NVIC_InitStructure;
    
    /* 配置DMA中断 */
    NVIC_InitStructure.NVIC_IRQChannel = GAS_ADC_DMA_IRQ;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

/**
 * @brief   ADC校准
 * @param   None
 * @retval  None
 * @note    执行ADC硬件校准
 */
static void ADC_Calibration(void)
{
    /* 复位校准寄存器 */
    ADC_ResetCalibration(GAS_ADC);
    while (ADC_GetResetCalibrationStatus(GAS_ADC));
    
    /* 开始校准 */
    ADC_StartCalibration(GAS_ADC);
    while (ADC_GetCalibrationStatus(GAS_ADC));
}

/**
 * @brief   处理DMA数据
 * @param   None
 * @retval  None
 * @note    处理DMA传输的ADC数据
 */
static void ADC_ProcessDMAData(void)
{
    /* 这里可以添加数据处理逻辑 */
    /* 例如数据滤波、异常检测等 */
    
    /* 更新统计信息 */
    s_adcStatistics.totalSamples += GAS_SENSOR_COUNT;
}

/**
 * @brief   获取传感器PPM值
 * @param   sensor: 传感器类型
 * @param   voltage: 电压值
 * @retval  PPM浓度值
 * @note    根据传感器特性曲线计算PPM
 */
static float ADC_GetSensorPPM(GasSensorType_t sensor, float voltage)
{
    float ppm = 0.0f;
    float ratio;
    
    /* 计算电压比值 */
    ratio = voltage / ADC_REFERENCE_VOLTAGE;
    
    /* 根据传感器类型使用不同的转换公式 */
    switch (sensor) {
        case GAS_SENSOR_MQ2:
            /* MQ2传感器转换公式 (示例) */
            if (ratio > 0.1f) {
                ppm = powf(10, (log10f(ratio) - 0.3f) / -0.5f) * 100;
            }
            break;
            
        case GAS_SENSOR_MQ7:
            /* MQ7传感器转换公式 (示例) */
            if (ratio > 0.1f) {
                ppm = powf(10, (log10f(ratio) - 0.2f) / -0.6f) * 50;
            }
            break;
            
        case GAS_SENSOR_MQ135:
            /* MQ135传感器转换公式 (示例) */
            if (ratio > 0.1f) {
                ppm = powf(10, (log10f(ratio) - 0.25f) / -0.55f) * 75;
            }
            break;
            
        case GAS_SENSOR_MQ9:
            /* MQ9传感器转换公式 (示例) */
            if (ratio > 0.1f) {
                ppm = powf(10, (log10f(ratio) - 0.28f) / -0.52f) * 80;
            }
            break;
            
        default:
            ppm = 0.0f;
            break;
    }
    
    /* 限制PPM范围 */
    if (ppm < 0.0f) ppm = 0.0f;
    if (ppm > 10000.0f) ppm = 10000.0f;
    
    return ppm;
}

/**
 * @brief   更新统计信息
 * @param   pData: 传感器数据指针
 * @retval  None
 * @note    更新ADC运行统计信息
 */
static void ADC_UpdateStatistics(const GasSensorData_t *pData)
{
    /* 这里可以添加统计信息更新逻辑 */
    /* 例如计算移动平均值、检测异常值等 */
    
    if (pData != NULL && pData->isValid) {
        s_adcStatistics.validSamples++;
    }
}

/**
 * @brief   应用滤波器
 * @param   sensor: 传感器类型
 * @param   newValue: 新的ADC值
 * @retval  滤波后的值
 * @note    使用移动平均滤波
 */
static uint16_t ADC_ApplyFilter(GasSensorType_t sensor, uint16_t newValue)
{
    uint32_t sum = 0;
    uint8_t i;
    
    if (sensor >= GAS_SENSOR_COUNT) {
        return newValue;
    }
    
    /* 更新滤波缓冲区 */
    s_filterBuffer[sensor][s_filterIndex[sensor]] = newValue;
    s_filterIndex[sensor] = (s_filterIndex[sensor] + 1) % ADC_FILTER_DEPTH;
    
    /* 计算移动平均值 */
    for (i = 0; i < ADC_FILTER_DEPTH; i++) {
        sum += s_filterBuffer[sensor][i];
    }
    
    return (uint16_t)(sum / ADC_FILTER_DEPTH);
}
