/**
 * @file    app_alarm_advanced.h
 * @brief   报警系统应用层接口 - 提供高级报警管理功能
 * @author  环境检测报警系统开发团队
 * @date    2025-01-15
 * @version v1.0.0
 * @copyright Copyright (c) 2025
 * 
 * @history
 * v1.0.0 - 2025-01-15 - 初始版本，提供应用层报警管理接口
 */

#ifndef __APP_ALARM_ADVANCED_H
#define __APP_ALARM_ADVANCED_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "alarm/bsp_alarm.h"
#include "freertos/freertos_core.h"

/* 宏定义 */
#define APP_ALARM_VERSION       "1.0.0"

// 报警任务配置
#define ALARM_TASK_PRIORITY     TASK_PRIORITY_HIGH
#define ALARM_TASK_STACK_SIZE   TASK_STACK_SIZE_ALARM
#define ALARM_TASK_CYCLE_MS     100     // 报警任务周期 (100ms)

// 报警历史记录配置
#define ALARM_HISTORY_MAX_SIZE  50      // 最大历史记录数量
#define ALARM_LOG_MAX_SIZE      100     // 最大日志记录数量

// 报警策略配置
#define ALARM_STRATEGY_COUNT    5       // 报警策略数量
#define ALARM_PROFILE_COUNT     3       // 报警配置文件数量

/**
 * @brief 报警优先级枚举
 */
typedef enum {
    ALARM_PRIORITY_LOW = 0,         // 低优先级
    ALARM_PRIORITY_MEDIUM = 1,      // 中优先级
    ALARM_PRIORITY_HIGH = 2,        // 高优先级
    ALARM_PRIORITY_CRITICAL = 3     // 关键优先级
} Alarm_Priority_t;

/**
 * @brief 报警策略枚举
 */
typedef enum {
    ALARM_STRATEGY_IMMEDIATE = 0,   // 立即报警
    ALARM_STRATEGY_DELAYED = 1,     // 延时报警
    ALARM_STRATEGY_THRESHOLD = 2,   // 阈值报警
    ALARM_STRATEGY_TREND = 3,       // 趋势报警
    ALARM_STRATEGY_COMBINED = 4     // 组合报警
} Alarm_Strategy_t;

/**
 * @brief 报警动作枚举
 */
typedef enum {
    ALARM_ACTION_NONE = 0,          // 无动作
    ALARM_ACTION_BEEP = 1,          // 蜂鸣器报警
    ALARM_ACTION_LED = 2,           // LED指示
    ALARM_ACTION_DISPLAY = 4,       // 显示报警信息
    ALARM_ACTION_RECORD = 8,        // 记录报警日志
    ALARM_ACTION_NETWORK = 16,      // 网络上报
    ALARM_ACTION_ALL = 31           // 所有动作
} Alarm_Action_t;

/**
 * @brief 报警历史记录结构体
 */
typedef struct {
    uint32_t timestamp;             // 时间戳
    Alarm_Type_t type;              // 报警类型
    Alarm_Priority_t priority;      // 报警优先级
    uint16_t sensorValue;           // 传感器值
    uint16_t threshold;             // 阈值
    uint32_t duration;              // 持续时间 (ms)
    bool isResolved;                // 是否已解决
    uint32_t resolveTime;           // 解决时间
} Alarm_History_t;

/**
 * @brief 报警日志结构体
 */
typedef struct {
    uint32_t timestamp;             // 时间戳
    char message[64];               // 日志消息
    Alarm_Type_t type;              // 相关报警类型
    uint8_t level;                  // 日志级别 (0-调试, 1-信息, 2-警告, 3-错误)
} Alarm_Log_t;

/**
 * @brief 报警策略配置结构体
 */
typedef struct {
    Alarm_Strategy_t strategy;      // 报警策略
    uint32_t delayTime;             // 延时时间 (ms)
    uint16_t thresholdCount;        // 阈值计数
    uint32_t timeWindow;            // 时间窗口 (ms)
    float trendRate;                // 趋势变化率
    uint32_t actions;               // 报警动作（位掩码）
} Alarm_StrategyConfig_t;

/**
 * @brief 报警配置文件结构体
 */
typedef struct {
    char name[16];                  // 配置文件名称
    Alarm_Config_t config;          // 基础配置
    Alarm_StrategyConfig_t strategies[ALARM_STRATEGY_COUNT]; // 策略配置
    bool isActive;                  // 是否激活
} Alarm_Profile_t;

/**
 * @brief 报警统计信息结构体
 */
typedef struct {
    uint32_t totalAlarms;           // 总报警次数
    uint32_t tempAlarms;            // 温度报警次数
    uint32_t humiAlarms;            // 湿度报警次数
    uint32_t gasAlarms;             // 气体报警次数
    uint32_t lightAlarms;           // 光照报警次数
    uint32_t systemAlarms;          // 系统报警次数
    uint32_t resolvedAlarms;        // 已解决报警次数
    uint32_t avgResolutionTime;     // 平均解决时间 (ms)
    uint32_t maxDuration;           // 最长持续时间 (ms)
    uint32_t lastAlarmTime;         // 最后报警时间
} Alarm_Statistics_t;

/**
 * @brief 报警任务信息结构体
 */
typedef struct {
    uint32_t cycle;                 // 任务周期
    uint32_t timer;                 // 定时器
    uint8_t flag;                   // 任务标志
    bool isRunning;                 // 是否运行中
    uint32_t runCount;              // 运行次数
    uint32_t lastRunTime;           // 最后运行时间
} Alarm_TaskInfo_t;

/* 全局变量声明 */
extern Alarm_TaskInfo_t g_alarmTaskInfo;
extern Alarm_History_t g_alarmHistory[ALARM_HISTORY_MAX_SIZE];
extern Alarm_Log_t g_alarmLogs[ALARM_LOG_MAX_SIZE];
extern Alarm_Profile_t g_alarmProfiles[ALARM_PROFILE_COUNT];
extern Alarm_Statistics_t g_alarmStatistics;

/* 函数声明 */

/**
 * @brief 初始化报警应用层
 * @param None
 * @retval None
 */
void App_Alarm_Init(void);

/**
 * @brief 启动报警任务
 * @param None
 * @retval None
 */
void App_Alarm_Start(void);

/**
 * @brief 停止报警任务
 * @param None
 * @retval None
 */
void App_Alarm_Stop(void);

/**
 * @brief 报警任务主函数
 * @param None
 * @retval None
 * @note 在FreeRTOS任务中调用
 */
void App_Alarm_Task(void);

/**
 * @brief 报警任务重置
 * @param None
 * @retval None
 */
void App_Alarm_TaskReset(void);

/**
 * @brief 处理传感器数据更新
 * @param sensorData 传感器数据
 * @retval None
 */
void App_Alarm_ProcessSensorData(const Sensor_Data_t* sensorData);

/**
 * @brief 处理报警事件
 * @param type 报警类型
 * @param priority 报警优先级
 * @param sensorValue 传感器值
 * @param threshold 阈值
 * @retval None
 */
void App_Alarm_ProcessEvent(Alarm_Type_t type, Alarm_Priority_t priority, 
                           uint16_t sensorValue, uint16_t threshold);

/**
 * @brief 执行报警动作
 * @param actions 报警动作（位掩码）
 * @param type 报警类型
 * @param priority 报警优先级
 * @retval None
 */
void App_Alarm_ExecuteActions(uint32_t actions, Alarm_Type_t type, Alarm_Priority_t priority);

/**
 * @brief 添加报警历史记录
 * @param type 报警类型
 * @param priority 报警优先级
 * @param sensorValue 传感器值
 * @param threshold 阈值
 * @retval bool true-添加成功，false-添加失败
 */
bool App_Alarm_AddHistory(Alarm_Type_t type, Alarm_Priority_t priority, 
                         uint16_t sensorValue, uint16_t threshold);

/**
 * @brief 解决报警记录
 * @param index 历史记录索引
 * @retval bool true-解决成功，false-解决失败
 */
bool App_Alarm_ResolveHistory(uint16_t index);

/**
 * @brief 获取报警历史记录
 * @param index 记录索引
 * @retval const Alarm_History_t* 历史记录指针，NULL表示无效索引
 */
const Alarm_History_t* App_Alarm_GetHistory(uint16_t index);

/**
 * @brief 获取历史记录数量
 * @param None
 * @retval uint16_t 历史记录数量
 */
uint16_t App_Alarm_GetHistoryCount(void);

/**
 * @brief 清除报警历史记录
 * @param None
 * @retval None
 */
void App_Alarm_ClearHistory(void);

/**
 * @brief 添加报警日志
 * @param message 日志消息
 * @param type 相关报警类型
 * @param level 日志级别
 * @retval bool true-添加成功，false-添加失败
 */
bool App_Alarm_AddLog(const char* message, Alarm_Type_t type, uint8_t level);

/**
 * @brief 获取报警日志
 * @param index 日志索引
 * @retval const Alarm_Log_t* 日志指针，NULL表示无效索引
 */
const Alarm_Log_t* App_Alarm_GetLog(uint16_t index);

/**
 * @brief 获取日志数量
 * @param None
 * @retval uint16_t 日志数量
 */
uint16_t App_Alarm_GetLogCount(void);

/**
 * @brief 清除报警日志
 * @param None
 * @retval None
 */
void App_Alarm_ClearLogs(void);

/**
 * @brief 设置报警配置文件
 * @param profileIndex 配置文件索引
 * @retval bool true-设置成功，false-设置失败
 */
bool App_Alarm_SetProfile(uint8_t profileIndex);

/**
 * @brief 获取当前配置文件索引
 * @param None
 * @retval uint8_t 配置文件索引
 */
uint8_t App_Alarm_GetCurrentProfile(void);

/**
 * @brief 创建自定义配置文件
 * @param name 配置文件名称
 * @param config 基础配置
 * @retval int8_t 配置文件索引，-1表示创建失败
 */
int8_t App_Alarm_CreateProfile(const char* name, const Alarm_Config_t* config);

/**
 * @brief 删除配置文件
 * @param profileIndex 配置文件索引
 * @retval bool true-删除成功，false-删除失败
 */
bool App_Alarm_DeleteProfile(uint8_t profileIndex);

/**
 * @brief 获取报警统计信息
 * @param None
 * @retval const Alarm_Statistics_t* 统计信息指针
 */
const Alarm_Statistics_t* App_Alarm_GetStatistics(void);

/**
 * @brief 重置报警统计信息
 * @param None
 * @retval None
 */
void App_Alarm_ResetStatistics(void);

/**
 * @brief 更新报警统计信息
 * @param type 报警类型
 * @param duration 持续时间
 * @param isResolved 是否已解决
 * @retval None
 */
void App_Alarm_UpdateStatistics(Alarm_Type_t type, uint32_t duration, bool isResolved);

/**
 * @brief 获取报警类型字符串
 * @param type 报警类型
 * @retval const char* 类型字符串
 */
const char* App_Alarm_GetTypeString(Alarm_Type_t type);

/**
 * @brief 获取报警优先级字符串
 * @param priority 报警优先级
 * @retval const char* 优先级字符串
 */
const char* App_Alarm_GetPriorityString(Alarm_Priority_t priority);

/**
 * @brief 获取报警状态字符串
 * @param state 报警状态
 * @retval const char* 状态字符串
 */
const char* App_Alarm_GetStateString(Alarm_State_t state);

/**
 * @brief 格式化报警信息
 * @param buffer 输出缓冲区
 * @param bufferSize 缓冲区大小
 * @param type 报警类型
 * @param priority 报警优先级
 * @param sensorValue 传感器值
 * @param threshold 阈值
 * @retval uint16_t 格式化后的字符串长度
 */
uint16_t App_Alarm_FormatMessage(char* buffer, uint16_t bufferSize, 
                                 Alarm_Type_t type, Alarm_Priority_t priority,
                                 uint16_t sensorValue, uint16_t threshold);

/**
 * @brief 报警系统自检
 * @param None
 * @retval bool true-自检通过，false-自检失败
 */
bool App_Alarm_SelfTest(void);

/**
 * @brief 获取报警应用层版本信息
 * @param None
 * @retval const char* 版本字符串
 */
const char* App_Alarm_GetVersion(void);

/**
 * @brief 报警系统诊断
 * @param None
 * @retval None
 * @note 输出诊断信息到调试接口
 */
void App_Alarm_Diagnostics(void);

/**
 * @brief 导出报警数据
 * @param buffer 输出缓冲区
 * @param bufferSize 缓冲区大小
 * @retval uint16_t 导出的数据长度
 */
uint16_t App_Alarm_ExportData(char* buffer, uint16_t bufferSize);

/**
 * @brief 导入报警配置
 * @param data 配置数据
 * @param dataSize 数据大小
 * @retval bool true-导入成功，false-导入失败
 */
bool App_Alarm_ImportConfig(const char* data, uint16_t dataSize);

#ifdef __cplusplus
}
#endif

#endif /* __APP_ALARM_ADVANCED_H */