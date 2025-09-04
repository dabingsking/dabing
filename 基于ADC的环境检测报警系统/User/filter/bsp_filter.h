/**
 * @file    bsp_filter.h
 * @brief   数字滤波算法模块 - 提高传感器数据精度和稳定性
 * @author  STM32开发团队
 * @date    2025-01-17
 * @version v1.0.0
 * @copyright Copyright (c) 2025
 * 
 * @history
 * v1.0.0 - 2025-01-17 - 初始版本，支持多种滤波算法
 */

#ifndef __BSP_FILTER_H
#define __BSP_FILTER_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "stm32f10x.h"
#include "stdbool.h"
#include "string.h"

/* 版本信息 */
#define FILTER_VERSION          "1.0.0"
#define FILTER_BUILD_DATE       "2025-01-17"

/* 滤波器配置参数 */
#define FILTER_BUFFER_SIZE      16      // 滤波缓冲区大小
#define FILTER_MAX_CHANNELS     8       // 最大支持通道数
#define FILTER_SAMPLE_RATE      1000    // 采样率 (Hz)
#define FILTER_CUTOFF_FREQ      50      // 截止频率 (Hz)

/* 滤波器类型枚举 */
typedef enum {
    FILTER_TYPE_NONE = 0,           // 无滤波
    FILTER_TYPE_AVERAGE,            // 均值滤波
    FILTER_TYPE_MEDIAN,             // 中值滤波
    FILTER_TYPE_KALMAN,             // 卡尔曼滤波
    FILTER_TYPE_BUTTERWORTH,        // 巴特沃斯滤波
    FILTER_TYPE_MOVING_AVERAGE,     // 滑动平均滤波
    FILTER_TYPE_EXPONENTIAL,        // 指数滤波
    FILTER_TYPE_ADAPTIVE,           // 自适应滤波
    FILTER_TYPE_MAX
} Filter_Type_t;

/* 滤波器状态枚举 */
typedef enum {
    FILTER_STATE_IDLE = 0,          // 空闲状态
    FILTER_STATE_READY,             // 就绪状态
    FILTER_STATE_RUNNING,           // 运行状态
    FILTER_STATE_ERROR              // 错误状态
} Filter_State_t;

/* 滤波器配置结构体 */
typedef struct {
    Filter_Type_t type;             // 滤波器类型
    uint16_t buffer_size;           // 缓冲区大小
    float cutoff_freq;              // 截止频率
    float sample_rate;              // 采样率
    float alpha;                    // 滤波系数 (0.0-1.0)
    bool enable_outlier_removal;    // 是否启用异常值移除
    float outlier_threshold;        // 异常值阈值
    bool enable_auto_calibration;   // 是否启用自动校准
} Filter_Config_t;

/* 卡尔曼滤波器参数结构体 */
typedef struct {
    float Q;                        // 过程噪声协方差
    float R;                        // 测量噪声协方差
    float P;                        // 估计误差协方差
    float K;                        // 卡尔曼增益
    float X;                        // 状态估计值
} Kalman_Params_t;

/* 滤波器统计信息结构体 */
typedef struct {
    uint32_t sample_count;          // 采样计数
    uint32_t filter_count;          // 滤波计数
    uint32_t outlier_count;         // 异常值计数
    float min_value;                // 最小值
    float max_value;                // 最大值
    float mean_value;               // 平均值
    float variance;                 // 方差
    float snr;                      // 信噪比
    uint32_t last_update_time;      // 最后更新时间
} Filter_Stats_t;

/* 滤波器实例结构体 */
typedef struct {
    uint8_t channel_id;             // 通道ID
    Filter_Config_t config;         // 配置参数
    Filter_State_t state;           // 当前状态
    
    float *buffer;                  // 数据缓冲区
    uint16_t buffer_index;          // 缓冲区索引
    uint16_t buffer_count;          // 缓冲区数据计数
    
    float last_input;               // 上次输入值
    float last_output;              // 上次输出值
    
    Kalman_Params_t kalman;         // 卡尔曼滤波参数
    Filter_Stats_t stats;           // 统计信息
    
    bool is_initialized;            // 是否已初始化
    uint32_t init_time;             // 初始化时间
} Filter_Instance_t;

/* 滤波器回调函数类型 */
typedef void (*Filter_Callback_t)(uint8_t channel_id, float filtered_value, void *user_data);

/* 全局变量声明 */
extern Filter_Instance_t g_filter_instances[FILTER_MAX_CHANNELS];
extern Filter_Callback_t g_filter_callback;
extern void *g_filter_user_data;

/* 基础功能函数 */

/**
 * @brief   初始化滤波器模块
 * @param   None
 * @retval  None
 * @note    初始化所有滤波器实例和相关资源
 */
void Filter_Init(void);

/**
 * @brief   去初始化滤波器模块
 * @param   None
 * @retval  None
 * @note    释放所有滤波器资源
 */
void Filter_DeInit(void);

/**
 * @brief   创建滤波器实例
 * @param   channel_id 通道ID (0-7)
 * @param   config 滤波器配置参数
 * @retval  true: 创建成功, false: 创建失败
 * @note    为指定通道创建滤波器实例
 */
bool Filter_Create(uint8_t channel_id, const Filter_Config_t *config);

/**
 * @brief   销毁滤波器实例
 * @param   channel_id 通道ID
 * @retval  true: 销毁成功, false: 销毁失败
 */
bool Filter_Destroy(uint8_t channel_id);

/**
 * @brief   启动滤波器
 * @param   channel_id 通道ID
 * @retval  true: 启动成功, false: 启动失败
 */
bool Filter_Start(uint8_t channel_id);

/**
 * @brief   停止滤波器
 * @param   channel_id 通道ID
 * @retval  true: 停止成功, false: 停止失败
 */
bool Filter_Stop(uint8_t channel_id);

/**
 * @brief   重置滤波器
 * @param   channel_id 通道ID
 * @retval  true: 重置成功, false: 重置失败
 * @note    清空缓冲区和统计信息
 */
bool Filter_Reset(uint8_t channel_id);

/* 数据处理函数 */

/**
 * @brief   处理单个数据点
 * @param   channel_id 通道ID
 * @param   input_value 输入值
 * @retval  滤波后的输出值
 * @note    对输入数据进行滤波处理
 */
float Filter_Process(uint8_t channel_id, float input_value);

/**
 * @brief   批量处理数据
 * @param   channel_id 通道ID
 * @param   input_data 输入数据数组
 * @param   output_data 输出数据数组
 * @param   data_count 数据个数
 * @retval  true: 处理成功, false: 处理失败
 */
bool Filter_ProcessBatch(uint8_t channel_id, const float *input_data, float *output_data, uint16_t data_count);

/**
 * @brief   获取滤波器输出值
 * @param   channel_id 通道ID
 * @retval  当前滤波输出值
 */
float Filter_GetOutput(uint8_t channel_id);

/**
 * @brief   获取原始输入值
 * @param   channel_id 通道ID
 * @retval  最后一次输入值
 */
float Filter_GetInput(uint8_t channel_id);

/* 配置管理函数 */

/**
 * @brief   设置滤波器配置
 * @param   channel_id 通道ID
 * @param   config 新的配置参数
 * @retval  true: 设置成功, false: 设置失败
 */
bool Filter_SetConfig(uint8_t channel_id, const Filter_Config_t *config);

/**
 * @brief   获取滤波器配置
 * @param   channel_id 通道ID
 * @param   config 配置参数输出缓冲区
 * @retval  true: 获取成功, false: 获取失败
 */
bool Filter_GetConfig(uint8_t channel_id, Filter_Config_t *config);

/**
 * @brief   设置滤波器类型
 * @param   channel_id 通道ID
 * @param   type 滤波器类型
 * @retval  true: 设置成功, false: 设置失败
 */
bool Filter_SetType(uint8_t channel_id, Filter_Type_t type);

/**
 * @brief   设置滤波系数
 * @param   channel_id 通道ID
 * @param   alpha 滤波系数 (0.0-1.0)
 * @retval  true: 设置成功, false: 设置失败
 */
bool Filter_SetAlpha(uint8_t channel_id, float alpha);

/**
 * @brief   设置截止频率
 * @param   channel_id 通道ID
 * @param   cutoff_freq 截止频率 (Hz)
 * @retval  true: 设置成功, false: 设置失败
 */
bool Filter_SetCutoffFreq(uint8_t channel_id, float cutoff_freq);

/* 状态查询函数 */

/**
 * @brief   获取滤波器状态
 * @param   channel_id 通道ID
 * @retval  滤波器状态
 */
Filter_State_t Filter_GetState(uint8_t channel_id);

/**
 * @brief   检查滤波器是否就绪
 * @param   channel_id 通道ID
 * @retval  true: 就绪, false: 未就绪
 */
bool Filter_IsReady(uint8_t channel_id);

/**
 * @brief   检查滤波器是否运行中
 * @param   channel_id 通道ID
 * @retval  true: 运行中, false: 未运行
 */
bool Filter_IsRunning(uint8_t channel_id);

/**
 * @brief   获取统计信息
 * @param   channel_id 通道ID
 * @param   stats 统计信息输出缓冲区
 * @retval  true: 获取成功, false: 获取失败
 */
bool Filter_GetStats(uint8_t channel_id, Filter_Stats_t *stats);

/**
 * @brief   重置统计信息
 * @param   channel_id 通道ID
 * @retval  true: 重置成功, false: 重置失败
 */
bool Filter_ResetStats(uint8_t channel_id);

/* 回调函数管理 */

/**
 * @brief   注册滤波器回调函数
 * @param   callback 回调函数指针
 * @param   user_data 用户数据指针
 * @retval  None
 * @note    当滤波器输出新数据时调用回调函数
 */
void Filter_RegisterCallback(Filter_Callback_t callback, void *user_data);

/**
 * @brief   注销滤波器回调函数
 * @param   None
 * @retval  None
 */
void Filter_UnregisterCallback(void);

/* 高级功能函数 */

/**
 * @brief   自动校准滤波器
 * @param   channel_id 通道ID
 * @param   calibration_samples 校准样本数
 * @retval  true: 校准成功, false: 校准失败
 * @note    根据输入数据自动调整滤波参数
 */
bool Filter_AutoCalibrate(uint8_t channel_id, uint16_t calibration_samples);

/**
 * @brief   检测异常值
 * @param   channel_id 通道ID
 * @param   value 待检测值
 * @retval  true: 是异常值, false: 正常值
 */
bool Filter_IsOutlier(uint8_t channel_id, float value);

/**
 * @brief   计算信噪比
 * @param   channel_id 通道ID
 * @retval  信噪比 (dB)
 */
float Filter_CalculateSNR(uint8_t channel_id);

/**
 * @brief   获取滤波器延迟
 * @param   channel_id 通道ID
 * @retval  滤波器延迟 (采样点数)
 */
uint16_t Filter_GetDelay(uint8_t channel_id);

/* 调试和诊断函数 */

/**
 * @brief   打印滤波器信息
 * @param   channel_id 通道ID
 * @retval  None
 * @note    通过串口打印滤波器详细信息
 */
void Filter_PrintInfo(uint8_t channel_id);

/**
 * @brief   打印所有滤波器状态
 * @param   None
 * @retval  None
 */
void Filter_PrintAllStatus(void);

/**
 * @brief   导出滤波器数据
 * @param   channel_id 通道ID
 * @param   buffer 数据缓冲区
 * @param   buffer_size 缓冲区大小
 * @retval  实际导出的数据长度
 * @note    导出滤波器内部数据用于分析
 */
uint16_t Filter_ExportData(uint8_t channel_id, float *buffer, uint16_t buffer_size);

/**
 * @brief   运行自检程序
 * @param   None
 * @retval  true: 自检通过, false: 自检失败
 */
bool Filter_SelfTest(void);

/**
 * @brief   获取模块版本信息
 * @param   None
 * @retval  版本字符串指针
 */
const char* Filter_GetVersion(void);

/* 内联函数 - 快速访问 */

/**
 * @brief   快速均值滤波
 * @param   value 输入值
 * @param   last_value 上次值
 * @param   alpha 滤波系数
 * @retval  滤波后的值
 */
static inline float Filter_QuickAverage(float value, float last_value, float alpha)
{
    return (alpha * value + (1.0f - alpha) * last_value);
}

/**
 * @brief   快速限幅滤波
 * @param   value 输入值
 * @param   min_val 最小值
 * @param   max_val 最大值
 * @retval  限幅后的值
 */
static inline float Filter_QuickClamp(float value, float min_val, float max_val)
{
    if (value < min_val) return min_val;
    if (value > max_val) return max_val;
    return value;
}

#ifdef __cplusplus
}
#endif

#endif /* __BSP_FILTER_H */