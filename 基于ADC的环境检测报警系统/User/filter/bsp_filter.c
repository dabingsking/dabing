/**
 * @file    bsp_filter.c
 * @brief   数字滤波算法模块 - 实现文件
 * @author  STM32开发团队
 * @date    2025-01-17
 * @version v1.0.0
 */

/* 包含文件 */
#include "bsp_filter.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <float.h>

/* 私有宏定义 */
#define FILTER_MAGIC_NUMBER     0x46494C54  // "FILT"
#define FILTER_MIN_ALPHA        0.001f      // 最小滤波系数
#define FILTER_MAX_ALPHA        0.999f      // 最大滤波系数
#define FILTER_DEFAULT_ALPHA    0.1f        // 默认滤波系数
#define FILTER_OUTLIER_FACTOR   3.0f        // 异常值检测因子
#define FILTER_SNR_MIN_SAMPLES  10          // 计算SNR的最小样本数

/* 私有类型定义 */
typedef struct {
    uint32_t magic;                     // 魔数，用于验证数据完整性
    bool is_module_initialized;         // 模块是否已初始化
    uint32_t init_timestamp;            // 初始化时间戳
    uint32_t total_samples_processed;   // 总处理样本数
    uint32_t active_channels;           // 活跃通道数
} Filter_Module_t;

/* 私有变量 */
static Filter_Module_t s_filter_module = {0};
static float s_filter_buffers[FILTER_MAX_CHANNELS][FILTER_BUFFER_SIZE] = {0};

/* 全局变量定义 */
Filter_Instance_t g_filter_instances[FILTER_MAX_CHANNELS] = {0};
Filter_Callback_t g_filter_callback = NULL;
void *g_filter_user_data = NULL;

/* 私有函数声明 */
static bool Filter_ValidateChannelId(uint8_t channel_id);
static bool Filter_ValidateConfig(const Filter_Config_t *config);
static void Filter_InitInstance(Filter_Instance_t *instance, uint8_t channel_id);
static float Filter_ProcessAverage(Filter_Instance_t *instance, float input);
static float Filter_ProcessMedian(Filter_Instance_t *instance, float input);
static float Filter_ProcessKalman(Filter_Instance_t *instance, float input);
static float Filter_ProcessButterworth(Filter_Instance_t *instance, float input);
static float Filter_ProcessMovingAverage(Filter_Instance_t *instance, float input);
static float Filter_ProcessExponential(Filter_Instance_t *instance, float input);
static float Filter_ProcessAdaptive(Filter_Instance_t *instance, float input);
static void Filter_UpdateStats(Filter_Instance_t *instance, float input, float output);
static float Filter_MedianOfArray(float *array, uint16_t size);
static void Filter_SortArray(float *array, uint16_t size);
static uint32_t Filter_GetSystemTime(void);

/* 基础功能函数实现 */

/**
 * @brief   初始化滤波器模块
 */
void Filter_Init(void)
{
    // 检查是否已经初始化
    if (s_filter_module.is_module_initialized) {
        return;
    }
    
    // 初始化模块结构体
    s_filter_module.magic = FILTER_MAGIC_NUMBER;
    s_filter_module.is_module_initialized = true;
    s_filter_module.init_timestamp = Filter_GetSystemTime();
    s_filter_module.total_samples_processed = 0;
    s_filter_module.active_channels = 0;
    
    // 初始化所有滤波器实例
    for (uint8_t i = 0; i < FILTER_MAX_CHANNELS; i++) {
        Filter_InitInstance(&g_filter_instances[i], i);
        g_filter_instances[i].buffer = s_filter_buffers[i];
    }
    
    // 清空回调函数
    g_filter_callback = NULL;
    g_filter_user_data = NULL;
}

/**
 * @brief   去初始化滤波器模块
 */
void Filter_DeInit(void)
{
    // 停止所有活跃的滤波器
    for (uint8_t i = 0; i < FILTER_MAX_CHANNELS; i++) {
        if (g_filter_instances[i].state == FILTER_STATE_RUNNING) {
            Filter_Stop(i);
        }
        Filter_Destroy(i);
    }
    
    // 清空模块状态
    memset(&s_filter_module, 0, sizeof(Filter_Module_t));
    
    // 清空回调函数
    g_filter_callback = NULL;
    g_filter_user_data = NULL;
}

/**
 * @brief   创建滤波器实例
 */
bool Filter_Create(uint8_t channel_id, const Filter_Config_t *config)
{
    // 参数验证
    if (!Filter_ValidateChannelId(channel_id) || !Filter_ValidateConfig(config)) {
        return false;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    // 检查实例是否已经创建
    if (instance->is_initialized) {
        Filter_Destroy(channel_id);
    }
    
    // 初始化实例
    Filter_InitInstance(instance, channel_id);
    
    // 复制配置参数
    memcpy(&instance->config, config, sizeof(Filter_Config_t));
    
    // 分配缓冲区（已在模块初始化时分配）
    instance->buffer = s_filter_buffers[channel_id];
    memset(instance->buffer, 0, sizeof(float) * FILTER_BUFFER_SIZE);
    
    // 初始化卡尔曼滤波参数
    instance->kalman.Q = 0.01f;  // 过程噪声
    instance->kalman.R = 0.1f;   // 测量噪声
    instance->kalman.P = 1.0f;   // 初始估计误差
    instance->kalman.K = 0.0f;   // 卡尔曼增益
    instance->kalman.X = 0.0f;   // 初始状态估计
    
    // 设置状态
    instance->state = FILTER_STATE_READY;
    instance->is_initialized = true;
    instance->init_time = Filter_GetSystemTime();
    
    // 更新活跃通道计数
    s_filter_module.active_channels++;
    
    return true;
}

/**
 * @brief   销毁滤波器实例
 */
bool Filter_Destroy(uint8_t channel_id)
{
    if (!Filter_ValidateChannelId(channel_id)) {
        return false;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    if (!instance->is_initialized) {
        return true; // 已经销毁
    }
    
    // 停止滤波器
    if (instance->state == FILTER_STATE_RUNNING) {
        Filter_Stop(channel_id);
    }
    
    // 清空实例数据
    memset(instance, 0, sizeof(Filter_Instance_t));
    instance->state = FILTER_STATE_IDLE;
    
    // 更新活跃通道计数
    if (s_filter_module.active_channels > 0) {
        s_filter_module.active_channels--;
    }
    
    return true;
}

/**
 * @brief   启动滤波器
 */
bool Filter_Start(uint8_t channel_id)
{
    if (!Filter_ValidateChannelId(channel_id)) {
        return false;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    if (!instance->is_initialized || instance->state != FILTER_STATE_READY) {
        return false;
    }
    
    // 重置缓冲区和统计信息
    Filter_Reset(channel_id);
    
    // 设置运行状态
    instance->state = FILTER_STATE_RUNNING;
    
    return true;
}

/**
 * @brief   停止滤波器
 */
bool Filter_Stop(uint8_t channel_id)
{
    if (!Filter_ValidateChannelId(channel_id)) {
        return false;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    if (instance->state == FILTER_STATE_RUNNING) {
        instance->state = FILTER_STATE_READY;
    }
    
    return true;
}

/**
 * @brief   重置滤波器
 */
bool Filter_Reset(uint8_t channel_id)
{
    if (!Filter_ValidateChannelId(channel_id)) {
        return false;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    if (!instance->is_initialized) {
        return false;
    }
    
    // 清空缓冲区
    memset(instance->buffer, 0, sizeof(float) * instance->config.buffer_size);
    instance->buffer_index = 0;
    instance->buffer_count = 0;
    
    // 重置输入输出值
    instance->last_input = 0.0f;
    instance->last_output = 0.0f;
    
    // 重置卡尔曼滤波参数
    instance->kalman.P = 1.0f;
    instance->kalman.K = 0.0f;
    instance->kalman.X = 0.0f;
    
    // 重置统计信息
    memset(&instance->stats, 0, sizeof(Filter_Stats_t));
    instance->stats.min_value = INFINITY;
    instance->stats.max_value = -INFINITY;
    instance->stats.last_update_time = Filter_GetSystemTime();
    
    return true;
}

/* 数据处理函数实现 */

/**
 * @brief   处理单个数据点
 */
float Filter_Process(uint8_t channel_id, float input_value)
{
    if (!Filter_ValidateChannelId(channel_id)) {
        return input_value;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    if (!instance->is_initialized || instance->state != FILTER_STATE_RUNNING) {
        return input_value;
    }
    
    float output_value = input_value;
    
    // 异常值检测
    if (instance->config.enable_outlier_removal && Filter_IsOutlier(channel_id, input_value)) {
        instance->stats.outlier_count++;
        return instance->last_output; // 返回上次输出值
    }
    
    // 根据滤波器类型进行处理
    switch (instance->config.type) {
        case FILTER_TYPE_AVERAGE:
            output_value = Filter_ProcessAverage(instance, input_value);
            break;
            
        case FILTER_TYPE_MEDIAN:
            output_value = Filter_ProcessMedian(instance, input_value);
            break;
            
        case FILTER_TYPE_KALMAN:
            output_value = Filter_ProcessKalman(instance, input_value);
            break;
            
        case FILTER_TYPE_BUTTERWORTH:
            output_value = Filter_ProcessButterworth(instance, input_value);
            break;
            
        case FILTER_TYPE_MOVING_AVERAGE:
            output_value = Filter_ProcessMovingAverage(instance, input_value);
            break;
            
        case FILTER_TYPE_EXPONENTIAL:
            output_value = Filter_ProcessExponential(instance, input_value);
            break;
            
        case FILTER_TYPE_ADAPTIVE:
            output_value = Filter_ProcessAdaptive(instance, input_value);
            break;
            
        case FILTER_TYPE_NONE:
        default:
            output_value = input_value;
            break;
    }
    
    // 更新统计信息
    Filter_UpdateStats(instance, input_value, output_value);
    
    // 更新输入输出值
    instance->last_input = input_value;
    instance->last_output = output_value;
    
    // 更新全局统计
    s_filter_module.total_samples_processed++;
    
    // 调用回调函数
    if (g_filter_callback != NULL) {
        g_filter_callback(channel_id, output_value, g_filter_user_data);
    }
    
    return output_value;
}

/**
 * @brief   批量处理数据
 */
bool Filter_ProcessBatch(uint8_t channel_id, const float *input_data, float *output_data, uint16_t data_count)
{
    if (!Filter_ValidateChannelId(channel_id) || input_data == NULL || output_data == NULL || data_count == 0) {
        return false;
    }
    
    for (uint16_t i = 0; i < data_count; i++) {
        output_data[i] = Filter_Process(channel_id, input_data[i]);
    }
    
    return true;
}

/**
 * @brief   获取滤波器输出值
 */
float Filter_GetOutput(uint8_t channel_id)
{
    if (!Filter_ValidateChannelId(channel_id)) {
        return 0.0f;
    }
    
    return g_filter_instances[channel_id].last_output;
}

/**
 * @brief   获取原始输入值
 */
float Filter_GetInput(uint8_t channel_id)
{
    if (!Filter_ValidateChannelId(channel_id)) {
        return 0.0f;
    }
    
    return g_filter_instances[channel_id].last_input;
}

/* 配置管理函数实现 */

/**
 * @brief   设置滤波器配置
 */
bool Filter_SetConfig(uint8_t channel_id, const Filter_Config_t *config)
{
    if (!Filter_ValidateChannelId(channel_id) || !Filter_ValidateConfig(config)) {
        return false;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    if (!instance->is_initialized) {
        return false;
    }
    
    // 如果滤波器正在运行，先停止
    bool was_running = (instance->state == FILTER_STATE_RUNNING);
    if (was_running) {
        Filter_Stop(channel_id);
    }
    
    // 更新配置
    memcpy(&instance->config, config, sizeof(Filter_Config_t));
    
    // 重置滤波器
    Filter_Reset(channel_id);
    
    // 如果之前在运行，重新启动
    if (was_running) {
        Filter_Start(channel_id);
    }
    
    return true;
}

/**
 * @brief   获取滤波器配置
 */
bool Filter_GetConfig(uint8_t channel_id, Filter_Config_t *config)
{
    if (!Filter_ValidateChannelId(channel_id) || config == NULL) {
        return false;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    if (!instance->is_initialized) {
        return false;
    }
    
    memcpy(config, &instance->config, sizeof(Filter_Config_t));
    return true;
}

/**
 * @brief   设置滤波器类型
 */
bool Filter_SetType(uint8_t channel_id, Filter_Type_t type)
{
    if (!Filter_ValidateChannelId(channel_id) || type >= FILTER_TYPE_MAX) {
        return false;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    if (!instance->is_initialized) {
        return false;
    }
    
    instance->config.type = type;
    Filter_Reset(channel_id);
    
    return true;
}

/**
 * @brief   设置滤波系数
 */
bool Filter_SetAlpha(uint8_t channel_id, float alpha)
{
    if (!Filter_ValidateChannelId(channel_id) || alpha < FILTER_MIN_ALPHA || alpha > FILTER_MAX_ALPHA) {
        return false;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    if (!instance->is_initialized) {
        return false;
    }
    
    instance->config.alpha = alpha;
    return true;
}

/**
 * @brief   设置截止频率
 */
bool Filter_SetCutoffFreq(uint8_t channel_id, float cutoff_freq)
{
    if (!Filter_ValidateChannelId(channel_id) || cutoff_freq <= 0.0f) {
        return false;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    if (!instance->is_initialized) {
        return false;
    }
    
    instance->config.cutoff_freq = cutoff_freq;
    
    // 重新计算滤波系数
    float rc = 1.0f / (2.0f * 3.14159f * cutoff_freq);
    float dt = 1.0f / instance->config.sample_rate;
    instance->config.alpha = dt / (rc + dt);
    
    return true;
}

/* 状态查询函数实现 */

/**
 * @brief   获取滤波器状态
 */
Filter_State_t Filter_GetState(uint8_t channel_id)
{
    if (!Filter_ValidateChannelId(channel_id)) {
        return FILTER_STATE_ERROR;
    }
    
    return g_filter_instances[channel_id].state;
}

/**
 * @brief   检查滤波器是否就绪
 */
bool Filter_IsReady(uint8_t channel_id)
{
    return (Filter_GetState(channel_id) == FILTER_STATE_READY);
}

/**
 * @brief   检查滤波器是否运行中
 */
bool Filter_IsRunning(uint8_t channel_id)
{
    return (Filter_GetState(channel_id) == FILTER_STATE_RUNNING);
}

/**
 * @brief   获取统计信息
 */
bool Filter_GetStats(uint8_t channel_id, Filter_Stats_t *stats)
{
    if (!Filter_ValidateChannelId(channel_id) || stats == NULL) {
        return false;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    if (!instance->is_initialized) {
        return false;
    }
    
    memcpy(stats, &instance->stats, sizeof(Filter_Stats_t));
    return true;
}

/**
 * @brief   重置统计信息
 */
bool Filter_ResetStats(uint8_t channel_id)
{
    if (!Filter_ValidateChannelId(channel_id)) {
        return false;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    if (!instance->is_initialized) {
        return false;
    }
    
    memset(&instance->stats, 0, sizeof(Filter_Stats_t));
    instance->stats.min_value = INFINITY;
    instance->stats.max_value = -INFINITY;
    instance->stats.last_update_time = Filter_GetSystemTime();
    
    return true;
}

/* 回调函数管理实现 */

/**
 * @brief   注册滤波器回调函数
 */
void Filter_RegisterCallback(Filter_Callback_t callback, void *user_data)
{
    g_filter_callback = callback;
    g_filter_user_data = user_data;
}

/**
 * @brief   注销滤波器回调函数
 */
void Filter_UnregisterCallback(void)
{
    g_filter_callback = NULL;
    g_filter_user_data = NULL;
}

/* 高级功能函数实现 */

/**
 * @brief   自动校准滤波器
 */
bool Filter_AutoCalibrate(uint8_t channel_id, uint16_t calibration_samples)
{
    if (!Filter_ValidateChannelId(channel_id) || calibration_samples < 10) {
        return false;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    if (!instance->is_initialized || instance->buffer_count < calibration_samples) {
        return false;
    }
    
    // 计算数据的统计特性
    float sum = 0.0f;
    float sum_sq = 0.0f;
    uint16_t count = (calibration_samples > instance->buffer_count) ? instance->buffer_count : calibration_samples;
    
    for (uint16_t i = 0; i < count; i++) {
        float value = instance->buffer[i];
        sum += value;
        sum_sq += value * value;
    }
    
    float mean = sum / count;
    float variance = (sum_sq / count) - (mean * mean);
    float std_dev = sqrtf(variance);
    
    // 根据噪声水平调整滤波参数
    if (std_dev > 0.0f) {
        // 噪声越大，滤波系数越小（滤波越强）
        float noise_ratio = std_dev / fabsf(mean);
        if (noise_ratio > 0.1f) {
            instance->config.alpha = 0.05f; // 强滤波
        } else if (noise_ratio > 0.05f) {
            instance->config.alpha = 0.1f;  // 中等滤波
        } else {
            instance->config.alpha = 0.2f;  // 轻滤波
        }
        
        // 设置异常值阈值
        instance->config.outlier_threshold = mean + FILTER_OUTLIER_FACTOR * std_dev;
    }
    
    return true;
}

/**
 * @brief   检测异常值
 */
bool Filter_IsOutlier(uint8_t channel_id, float value)
{
    if (!Filter_ValidateChannelId(channel_id)) {
        return false;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    if (!instance->is_initialized || !instance->config.enable_outlier_removal) {
        return false;
    }
    
    // 如果缓冲区数据不足，不进行异常值检测
    if (instance->buffer_count < 3) {
        return false;
    }
    
    // 简单的基于阈值的异常值检测
    if (instance->config.outlier_threshold > 0.0f) {
        return (fabsf(value - instance->stats.mean_value) > instance->config.outlier_threshold);
    }
    
    // 基于标准差的异常值检测
    float std_dev = sqrtf(instance->stats.variance);
    return (fabsf(value - instance->stats.mean_value) > FILTER_OUTLIER_FACTOR * std_dev);
}

/**
 * @brief   计算信噪比
 */
float Filter_CalculateSNR(uint8_t channel_id)
{
    if (!Filter_ValidateChannelId(channel_id)) {
        return 0.0f;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    if (!instance->is_initialized || instance->buffer_count < FILTER_SNR_MIN_SAMPLES) {
        return 0.0f;
    }
    
    // 计算信号功率和噪声功率
    float signal_power = instance->stats.mean_value * instance->stats.mean_value;
    float noise_power = instance->stats.variance;
    
    if (noise_power <= 0.0f) {
        return INFINITY; // 无噪声
    }
    
    // 计算SNR (dB)
    float snr_linear = signal_power / noise_power;
    float snr_db = 10.0f * log10f(snr_linear);
    
    instance->stats.snr = snr_db;
    return snr_db;
}

/**
 * @brief   获取滤波器延迟
 */
uint16_t Filter_GetDelay(uint8_t channel_id)
{
    if (!Filter_ValidateChannelId(channel_id)) {
        return 0;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    if (!instance->is_initialized) {
        return 0;
    }
    
    // 根据滤波器类型返回延迟
    switch (instance->config.type) {
        case FILTER_TYPE_MEDIAN:
            return instance->config.buffer_size / 2;
            
        case FILTER_TYPE_MOVING_AVERAGE:
            return instance->config.buffer_size / 2;
            
        case FILTER_TYPE_BUTTERWORTH:
            return 2; // 二阶滤波器
            
        case FILTER_TYPE_KALMAN:
        case FILTER_TYPE_EXPONENTIAL:
        case FILTER_TYPE_ADAPTIVE:
            return 1;
            
        case FILTER_TYPE_AVERAGE:
        case FILTER_TYPE_NONE:
        default:
            return 0;
    }
}

/* 调试和诊断函数实现 */

/**
 * @brief   打印滤波器信息
 */
void Filter_PrintInfo(uint8_t channel_id)
{
    if (!Filter_ValidateChannelId(channel_id)) {
        printf("[FILTER] Invalid channel ID: %d\r\n", channel_id);
        return;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    printf("\r\n=== Filter Channel %d Info ===\r\n", channel_id);
    printf("Initialized: %s\r\n", instance->is_initialized ? "Yes" : "No");
    
    if (!instance->is_initialized) {
        return;
    }
    
    printf("State: ");
    switch (instance->state) {
        case FILTER_STATE_IDLE:    printf("IDLE"); break;
        case FILTER_STATE_READY:   printf("READY"); break;
        case FILTER_STATE_RUNNING: printf("RUNNING"); break;
        case FILTER_STATE_ERROR:   printf("ERROR"); break;
        default:                   printf("UNKNOWN"); break;
    }
    printf("\r\n");
    
    printf("Type: ");
    switch (instance->config.type) {
        case FILTER_TYPE_NONE:          printf("NONE"); break;
        case FILTER_TYPE_AVERAGE:       printf("AVERAGE"); break;
        case FILTER_TYPE_MEDIAN:        printf("MEDIAN"); break;
        case FILTER_TYPE_KALMAN:        printf("KALMAN"); break;
        case FILTER_TYPE_BUTTERWORTH:   printf("BUTTERWORTH"); break;
        case FILTER_TYPE_MOVING_AVERAGE: printf("MOVING_AVERAGE"); break;
        case FILTER_TYPE_EXPONENTIAL:   printf("EXPONENTIAL"); break;
        case FILTER_TYPE_ADAPTIVE:      printf("ADAPTIVE"); break;
        default:                        printf("UNKNOWN"); break;
    }
    printf("\r\n");
    
    printf("Alpha: %.3f\r\n", instance->config.alpha);
    printf("Cutoff Freq: %.1f Hz\r\n", instance->config.cutoff_freq);
    printf("Sample Rate: %.1f Hz\r\n", instance->config.sample_rate);
    printf("Buffer Size: %d\r\n", instance->config.buffer_size);
    printf("Buffer Count: %d\r\n", instance->buffer_count);
    printf("Last Input: %.3f\r\n", instance->last_input);
    printf("Last Output: %.3f\r\n", instance->last_output);
    
    printf("\r\n--- Statistics ---\r\n");
    printf("Sample Count: %lu\r\n", instance->stats.sample_count);
    printf("Filter Count: %lu\r\n", instance->stats.filter_count);
    printf("Outlier Count: %lu\r\n", instance->stats.outlier_count);
    printf("Min Value: %.3f\r\n", instance->stats.min_value);
    printf("Max Value: %.3f\r\n", instance->stats.max_value);
    printf("Mean Value: %.3f\r\n", instance->stats.mean_value);
    printf("Variance: %.6f\r\n", instance->stats.variance);
    printf("SNR: %.2f dB\r\n", instance->stats.snr);
    printf("Delay: %d samples\r\n", Filter_GetDelay(channel_id));
}

/**
 * @brief   打印所有滤波器状态
 */
void Filter_PrintAllStatus(void)
{
    printf("\r\n=== Filter Module Status ===\r\n");
    printf("Module Initialized: %s\r\n", s_filter_module.is_module_initialized ? "Yes" : "No");
    printf("Active Channels: %lu\r\n", s_filter_module.active_channels);
    printf("Total Samples Processed: %lu\r\n", s_filter_module.total_samples_processed);
    printf("Module Version: %s\r\n", FILTER_VERSION);
    
    for (uint8_t i = 0; i < FILTER_MAX_CHANNELS; i++) {
        if (g_filter_instances[i].is_initialized) {
            printf("\r\nChannel %d: ", i);
            switch (g_filter_instances[i].state) {
                case FILTER_STATE_IDLE:    printf("IDLE"); break;
                case FILTER_STATE_READY:   printf("READY"); break;
                case FILTER_STATE_RUNNING: printf("RUNNING"); break;
                case FILTER_STATE_ERROR:   printf("ERROR"); break;
                default:                   printf("UNKNOWN"); break;
            }
            printf(" - Samples: %lu", g_filter_instances[i].stats.sample_count);
        }
    }
    printf("\r\n");
}

/**
 * @brief   导出滤波器数据
 */
uint16_t Filter_ExportData(uint8_t channel_id, float *buffer, uint16_t buffer_size)
{
    if (!Filter_ValidateChannelId(channel_id) || buffer == NULL || buffer_size == 0) {
        return 0;
    }
    
    Filter_Instance_t *instance = &g_filter_instances[channel_id];
    
    if (!instance->is_initialized) {
        return 0;
    }
    
    uint16_t copy_count = (buffer_size < instance->buffer_count) ? buffer_size : instance->buffer_count;
    memcpy(buffer, instance->buffer, copy_count * sizeof(float));
    
    return copy_count;
}

/**
 * @brief   运行自检程序
 */
bool Filter_SelfTest(void)
{
    printf("\r\n=== Filter Self Test ===\r\n");
    
    // 检查模块初始化状态
    if (!s_filter_module.is_module_initialized) {
        printf("FAIL: Module not initialized\r\n");
        return false;
    }
    
    if (s_filter_module.magic != FILTER_MAGIC_NUMBER) {
        printf("FAIL: Magic number mismatch\r\n");
        return false;
    }
    
    // 测试滤波器创建和销毁
    Filter_Config_t test_config = {
        .type = FILTER_TYPE_AVERAGE,
        .buffer_size = 8,
        .cutoff_freq = 10.0f,
        .sample_rate = 100.0f,
        .alpha = 0.1f,
        .enable_outlier_removal = false,
        .outlier_threshold = 0.0f,
        .enable_auto_calibration = false
    };
    
    if (!Filter_Create(0, &test_config)) {
        printf("FAIL: Cannot create test filter\r\n");
        return false;
    }
    
    if (!Filter_Start(0)) {
        printf("FAIL: Cannot start test filter\r\n");
        Filter_Destroy(0);
        return false;
    }
    
    // 测试数据处理
    float test_data[] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f};
    for (uint8_t i = 0; i < 5; i++) {
        float output = Filter_Process(0, test_data[i]);
        if (output < 0.0f || output > 10.0f) {
            printf("FAIL: Invalid filter output: %.3f\r\n", output);
            Filter_Destroy(0);
            return false;
        }
    }
    
    // 清理测试资源
    Filter_Destroy(0);
    
    printf("PASS: All tests completed successfully\r\n");
    return true;
}

/**
 * @brief   获取模块版本信息
 */
const char* Filter_GetVersion(void)
{
    return FILTER_VERSION;
}

/* 私有函数实现 */

/**
 * @brief   验证通道ID
 */
static bool Filter_ValidateChannelId(uint8_t channel_id)
{
    return (channel_id < FILTER_MAX_CHANNELS);
}

/**
 * @brief   验证配置参数
 */
static bool Filter_ValidateConfig(const Filter_Config_t *config)
{
    if (config == NULL) {
        return false;
    }
    
    if (config->type >= FILTER_TYPE_MAX) {
        return false;
    }
    
    if (config->buffer_size == 0 || config->buffer_size > FILTER_BUFFER_SIZE) {
        return false;
    }
    
    if (config->sample_rate <= 0.0f || config->cutoff_freq <= 0.0f) {
        return false;
    }
    
    if (config->alpha < FILTER_MIN_ALPHA || config->alpha > FILTER_MAX_ALPHA) {
        return false;
    }
    
    return true;
}

/**
 * @brief   初始化滤波器实例
 */
static void Filter_InitInstance(Filter_Instance_t *instance, uint8_t channel_id)
{
    memset(instance, 0, sizeof(Filter_Instance_t));
    instance->channel_id = channel_id;
    instance->state = FILTER_STATE_IDLE;
    instance->is_initialized = false;
    
    // 设置默认配置
    instance->config.type = FILTER_TYPE_AVERAGE;
    instance->config.buffer_size = 8;
    instance->config.cutoff_freq = FILTER_CUTOFF_FREQ;
    instance->config.sample_rate = FILTER_SAMPLE_RATE;
    instance->config.alpha = FILTER_DEFAULT_ALPHA;
    instance->config.enable_outlier_removal = false;
    instance->config.outlier_threshold = 0.0f;
    instance->config.enable_auto_calibration = false;
    
    // 初始化统计信息
    instance->stats.min_value = INFINITY;
    instance->stats.max_value = -INFINITY;
}

/**
 * @brief   均值滤波处理
 */
static float Filter_ProcessAverage(Filter_Instance_t *instance, float input)
{
    return Filter_QuickAverage(input, instance->last_output, instance->config.alpha);
}

/**
 * @brief   中值滤波处理
 */
static float Filter_ProcessMedian(Filter_Instance_t *instance, float input)
{
    // 添加新数据到缓冲区
    instance->buffer[instance->buffer_index] = input;
    instance->buffer_index = (instance->buffer_index + 1) % instance->config.buffer_size;
    
    if (instance->buffer_count < instance->config.buffer_size) {
        instance->buffer_count++;
    }
    
    // 如果缓冲区未满，返回简单平均值
    if (instance->buffer_count < 3) {
        return input;
    }
    
    // 计算中值
    return Filter_MedianOfArray(instance->buffer, instance->buffer_count);
}

/**
 * @brief   卡尔曼滤波处理
 */
static float Filter_ProcessKalman(Filter_Instance_t *instance, float input)
{
    Kalman_Params_t *k = &instance->kalman;
    
    // 预测步骤
    // X(k|k-1) = X(k-1|k-1)
    // P(k|k-1) = P(k-1|k-1) + Q
    k->P = k->P + k->Q;
    
    // 更新步骤
    // K(k) = P(k|k-1) / (P(k|k-1) + R)
    k->K = k->P / (k->P + k->R);
    
    // X(k|k) = X(k|k-1) + K(k) * (Z(k) - X(k|k-1))
    k->X = k->X + k->K * (input - k->X);
    
    // P(k|k) = (1 - K(k)) * P(k|k-1)
    k->P = (1.0f - k->K) * k->P;
    
    return k->X;
}

/**
 * @brief   巴特沃斯滤波处理
 */
static float Filter_ProcessButterworth(Filter_Instance_t *instance, float input)
{
    // 简化的一阶巴特沃斯低通滤波器
    float rc = 1.0f / (2.0f * 3.14159f * instance->config.cutoff_freq);
    float dt = 1.0f / instance->config.sample_rate;
    float alpha = dt / (rc + dt);
    
    return Filter_QuickAverage(input, instance->last_output, alpha);
}

/**
 * @brief   滑动平均滤波处理
 */
static float Filter_ProcessMovingAverage(Filter_Instance_t *instance, float input)
{
    // 添加新数据到缓冲区
    instance->buffer[instance->buffer_index] = input;
    instance->buffer_index = (instance->buffer_index + 1) % instance->config.buffer_size;
    
    if (instance->buffer_count < instance->config.buffer_size) {
        instance->buffer_count++;
    }
    
    // 计算平均值
    float sum = 0.0f;
    for (uint16_t i = 0; i < instance->buffer_count; i++) {
        sum += instance->buffer[i];
    }
    
    return sum / instance->buffer_count;
}

/**
 * @brief   指数滤波处理
 */
static float Filter_ProcessExponential(Filter_Instance_t *instance, float input)
{
    return Filter_QuickAverage(input, instance->last_output, instance->config.alpha);
}

/**
 * @brief   自适应滤波处理
 */
static float Filter_ProcessAdaptive(Filter_Instance_t *instance, float input)
{
    // 根据输入变化率自适应调整滤波系数
    float change_rate = fabsf(input - instance->last_input);
    float adaptive_alpha = instance->config.alpha;
    
    // 如果变化率大，增加滤波系数（减少滤波强度）
    if (change_rate > instance->stats.variance) {
        adaptive_alpha = instance->config.alpha * 2.0f;
        if (adaptive_alpha > FILTER_MAX_ALPHA) {
            adaptive_alpha = FILTER_MAX_ALPHA;
        }
    }
    
    return Filter_QuickAverage(input, instance->last_output, adaptive_alpha);
}

/**
 * @brief   更新统计信息
 */
static void Filter_UpdateStats(Filter_Instance_t *instance, float input, float output)
{
    Filter_Stats_t *stats = &instance->stats;
    
    stats->sample_count++;
    stats->filter_count++;
    
    // 更新最值
    if (input < stats->min_value) {
        stats->min_value = input;
    }
    if (input > stats->max_value) {
        stats->max_value = input;
    }
    
    // 更新均值和方差（在线算法）
    float delta = input - stats->mean_value;
    stats->mean_value += delta / stats->sample_count;
    float delta2 = input - stats->mean_value;
    stats->variance += (delta * delta2 - stats->variance) / stats->sample_count;
    
    stats->last_update_time = Filter_GetSystemTime();
}

/**
 * @brief   计算数组中值
 */
static float Filter_MedianOfArray(float *array, uint16_t size)
{
    if (size == 0) {
        return 0.0f;
    }
    
    // 创建临时数组进行排序
    float temp_array[FILTER_BUFFER_SIZE];
    memcpy(temp_array, array, size * sizeof(float));
    
    // 排序
    Filter_SortArray(temp_array, size);
    
    // 返回中值
    if (size % 2 == 1) {
        return temp_array[size / 2];
    } else {
        return (temp_array[size / 2 - 1] + temp_array[size / 2]) / 2.0f;
    }
}

/**
 * @brief   数组排序（冒泡排序）
 */
static void Filter_SortArray(float *array, uint16_t size)
{
    for (uint16_t i = 0; i < size - 1; i++) {
        for (uint16_t j = 0; j < size - i - 1; j++) {
            if (array[j] > array[j + 1]) {
                float temp = array[j];
                array[j] = array[j + 1];
                array[j + 1] = temp;
            }
        }
    }
}

/**
 * @brief   获取系统时间
 */
static uint32_t Filter_GetSystemTime(void)
{
    // 这里应该返回系统时钟，暂时返回0
    // 在实际应用中可以使用SysTick或RTC
    return 0;
}