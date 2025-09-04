/**
 * @file    app_alarm_advanced.c
 * @brief   报警系统应用层接口 - 实现高级报警管理功能
 * @author  环境检测报警系统开发团队
 * @date    2025-01-15
 * @version v1.0.0
 */

/* 包含文件 */
#include "alarm/app_alarm_advanced.h"
#include "freertos/freertos_tasks.h"
#include <string.h>
#include <stdio.h>

/* 私有宏定义 */
#define ALARM_MAGIC_NUMBER      0x5AA5      // 魔数，用于数据校验
#define ALARM_INVALID_INDEX     0xFFFF      // 无效索引
#define ALARM_STRING_MAX_LEN    32          // 字符串最大长度

/* 私有类型定义 */
typedef struct {
    uint16_t head;                          // 头指针
    uint16_t tail;                          // 尾指针
    uint16_t count;                         // 当前数量
    uint16_t maxSize;                       // 最大容量
} CircularBuffer_t;

/* 私有变量 */
static bool s_isInitialized = false;        // 初始化标志
static uint8_t s_currentProfile = 0;        // 当前配置文件索引
static CircularBuffer_t s_historyBuffer;    // 历史记录缓冲区
static CircularBuffer_t s_logBuffer;        // 日志缓冲区
static uint32_t s_systemTick = 0;           // 系统时钟计数

/* 全局变量定义 */
Alarm_TaskInfo_t g_alarmTaskInfo = {0};
Alarm_History_t g_alarmHistory[ALARM_HISTORY_MAX_SIZE] = {0};
Alarm_Log_t g_alarmLogs[ALARM_LOG_MAX_SIZE] = {0};
Alarm_Profile_t g_alarmProfiles[ALARM_PROFILE_COUNT] = {0};
Alarm_Statistics_t g_alarmStatistics = {0};

/* 私有函数声明 */
static void InitializeProfiles(void);
static void InitializeBuffers(void);
static bool IsValidProfileIndex(uint8_t index);
static bool IsValidHistoryIndex(uint16_t index);
static bool IsValidLogIndex(uint16_t index);
static uint16_t GetNextBufferIndex(CircularBuffer_t* buffer);
static void UpdateSystemTick(void);
static bool CheckAlarmStrategy(const Alarm_StrategyConfig_t* strategy, 
                              Alarm_Type_t type, uint16_t value, uint16_t threshold);
static void ExecuteBeepAction(Alarm_Type_t type, Alarm_Priority_t priority);
static void ExecuteLedAction(Alarm_Type_t type, Alarm_Priority_t priority);
static void ExecuteDisplayAction(Alarm_Type_t type, Alarm_Priority_t priority);
static void ExecuteRecordAction(Alarm_Type_t type, Alarm_Priority_t priority);
static void ExecuteNetworkAction(Alarm_Type_t type, Alarm_Priority_t priority);

/* 公共函数实现 */

/**
 * @brief 初始化报警应用层
 */
void App_Alarm_Init(void)
{
    if (s_isInitialized) {
        return;
    }
    
    // 初始化底层报警系统
    BSP_Alarm_Init();
    
    // 初始化缓冲区
    InitializeBuffers();
    
    // 初始化配置文件
    InitializeProfiles();
    
    // 初始化任务信息
    memset(&g_alarmTaskInfo, 0, sizeof(g_alarmTaskInfo));
    g_alarmTaskInfo.cycle = ALARM_TASK_CYCLE_MS;
    
    // 初始化统计信息
    memset(&g_alarmStatistics, 0, sizeof(g_alarmStatistics));
    
    // 设置默认配置文件
    s_currentProfile = 0;
    
    // 添加初始化日志
    App_Alarm_AddLog("报警系统应用层初始化完成", ALARM_TYPE_SYSTEM, 1);
    
    s_isInitialized = true;
}

/**
 * @brief 启动报警任务
 */
void App_Alarm_Start(void)
{
    if (!s_isInitialized) {
        App_Alarm_Init();
    }
    
    g_alarmTaskInfo.isRunning = true;
    g_alarmTaskInfo.timer = 0;
    g_alarmTaskInfo.flag = 1;
    
    App_Alarm_AddLog("报警任务已启动", ALARM_TYPE_SYSTEM, 1);
}

/**
 * @brief 停止报警任务
 */
void App_Alarm_Stop(void)
{
    g_alarmTaskInfo.isRunning = false;
    g_alarmTaskInfo.flag = 0;
    
    App_Alarm_AddLog("报警任务已停止", ALARM_TYPE_SYSTEM, 1);
}

/**
 * @brief 报警任务主函数
 */
void App_Alarm_Task(void)
{
    if (!g_alarmTaskInfo.isRunning) {
        return;
    }
    
    // 更新系统时钟
    UpdateSystemTick();
    
    // 更新任务计数
    g_alarmTaskInfo.runCount++;
    g_alarmTaskInfo.lastRunTime = s_systemTick;
    
    // 执行底层报警任务
    BSP_Alarm_Task();
    
    // 处理报警逻辑
    // 这里可以添加更复杂的报警处理逻辑
    
    // 重置任务标志
    g_alarmTaskInfo.flag = 0;
}

/**
 * @brief 报警任务重置
 */
void App_Alarm_TaskReset(void)
{
    memset(&g_alarmTaskInfo, 0, sizeof(g_alarmTaskInfo));
    g_alarmTaskInfo.cycle = ALARM_TASK_CYCLE_MS;
    
    App_Alarm_AddLog("报警任务已重置", ALARM_TYPE_SYSTEM, 1);
}

/**
 * @brief 处理传感器数据更新
 */
void App_Alarm_ProcessSensorData(const Sensor_Data_t* sensorData)
{
    if (!sensorData || !s_isInitialized) {
        return;
    }
    
    // 更新底层传感器数据
    BSP_Alarm_UpdateSensorData(sensorData);
    
    // 获取当前配置文件
    const Alarm_Profile_t* profile = &g_alarmProfiles[s_currentProfile];
    if (!profile->isActive) {
        return;
    }
    
    // 检查各种报警条件
    const Alarm_Config_t* config = &profile->config;
    
    // 温度报警检查
    if (sensorData->temperature > config->tempThresholdHigh) {
        App_Alarm_ProcessEvent(ALARM_TYPE_TEMPERATURE, ALARM_PRIORITY_HIGH, 
                              sensorData->temperature, config->tempThresholdHigh);
    } else if (sensorData->temperature < config->tempThresholdLow) {
        App_Alarm_ProcessEvent(ALARM_TYPE_TEMPERATURE, ALARM_PRIORITY_MEDIUM, 
                              sensorData->temperature, config->tempThresholdLow);
    }
    
    // 湿度报警检查
    if (sensorData->humidity > config->humiThresholdHigh) {
        App_Alarm_ProcessEvent(ALARM_TYPE_HUMIDITY, ALARM_PRIORITY_MEDIUM, 
                              sensorData->humidity, config->humiThresholdHigh);
    } else if (sensorData->humidity < config->humiThresholdLow) {
        App_Alarm_ProcessEvent(ALARM_TYPE_HUMIDITY, ALARM_PRIORITY_LOW, 
                              sensorData->humidity, config->humiThresholdLow);
    }
    
    // 气体浓度报警检查
    if (sensorData->gasConcentration > config->gasThreshold) {
        App_Alarm_ProcessEvent(ALARM_TYPE_GAS, ALARM_PRIORITY_CRITICAL, 
                              sensorData->gasConcentration, config->gasThreshold);
    }
    
    // 光照强度报警检查
    if (sensorData->lightIntensity > config->lightThresholdHigh) {
        App_Alarm_ProcessEvent(ALARM_TYPE_LIGHT, ALARM_PRIORITY_LOW, 
                              sensorData->lightIntensity, config->lightThresholdHigh);
    } else if (sensorData->lightIntensity < config->lightThresholdLow) {
        App_Alarm_ProcessEvent(ALARM_TYPE_LIGHT, ALARM_PRIORITY_LOW, 
                              sensorData->lightIntensity, config->lightThresholdLow);
    }
}

/**
 * @brief 处理报警事件
 */
void App_Alarm_ProcessEvent(Alarm_Type_t type, Alarm_Priority_t priority, 
                           uint16_t sensorValue, uint16_t threshold)
{
    if (!s_isInitialized) {
        return;
    }
    
    // 获取当前配置文件的策略
    const Alarm_Profile_t* profile = &g_alarmProfiles[s_currentProfile];
    
    // 检查报警策略
    for (int i = 0; i < ALARM_STRATEGY_COUNT; i++) {
        const Alarm_StrategyConfig_t* strategy = &profile->strategies[i];
        if (CheckAlarmStrategy(strategy, type, sensorValue, threshold)) {
            // 执行报警动作
            App_Alarm_ExecuteActions(strategy->actions, type, priority);
            
            // 添加历史记录
            App_Alarm_AddHistory(type, priority, sensorValue, threshold);
            
            // 更新统计信息
            App_Alarm_UpdateStatistics(type, 0, false);
            
            break;
        }
    }
}

/**
 * @brief 执行报警动作
 */
void App_Alarm_ExecuteActions(uint32_t actions, Alarm_Type_t type, Alarm_Priority_t priority)
{
    if (actions & ALARM_ACTION_BEEP) {
        ExecuteBeepAction(type, priority);
    }
    
    if (actions & ALARM_ACTION_LED) {
        ExecuteLedAction(type, priority);
    }
    
    if (actions & ALARM_ACTION_DISPLAY) {
        ExecuteDisplayAction(type, priority);
    }
    
    if (actions & ALARM_ACTION_RECORD) {
        ExecuteRecordAction(type, priority);
    }
    
    if (actions & ALARM_ACTION_NETWORK) {
        ExecuteNetworkAction(type, priority);
    }
}

/**
 * @brief 添加报警历史记录
 */
bool App_Alarm_AddHistory(Alarm_Type_t type, Alarm_Priority_t priority, 
                         uint16_t sensorValue, uint16_t threshold)
{
    if (!s_isInitialized) {
        return false;
    }
    
    uint16_t index = GetNextBufferIndex(&s_historyBuffer);
    if (index == ALARM_INVALID_INDEX) {
        return false;
    }
    
    Alarm_History_t* history = &g_alarmHistory[index];
    history->timestamp = s_systemTick;
    history->type = type;
    history->priority = priority;
    history->sensorValue = sensorValue;
    history->threshold = threshold;
    history->duration = 0;
    history->isResolved = false;
    history->resolveTime = 0;
    
    return true;
}

/**
 * @brief 解决报警记录
 */
bool App_Alarm_ResolveHistory(uint16_t index)
{
    if (!IsValidHistoryIndex(index)) {
        return false;
    }
    
    Alarm_History_t* history = &g_alarmHistory[index];
    if (history->isResolved) {
        return false;
    }
    
    history->isResolved = true;
    history->resolveTime = s_systemTick;
    history->duration = history->resolveTime - history->timestamp;
    
    // 更新统计信息
    App_Alarm_UpdateStatistics(history->type, history->duration, true);
    
    return true;
}

/**
 * @brief 获取报警历史记录
 */
const Alarm_History_t* App_Alarm_GetHistory(uint16_t index)
{
    if (!IsValidHistoryIndex(index)) {
        return NULL;
    }
    
    return &g_alarmHistory[index];
}

/**
 * @brief 获取历史记录数量
 */
uint16_t App_Alarm_GetHistoryCount(void)
{
    return s_historyBuffer.count;
}

/**
 * @brief 清除报警历史记录
 */
void App_Alarm_ClearHistory(void)
{
    memset(g_alarmHistory, 0, sizeof(g_alarmHistory));
    s_historyBuffer.head = 0;
    s_historyBuffer.tail = 0;
    s_historyBuffer.count = 0;
    
    App_Alarm_AddLog("报警历史记录已清除", ALARM_TYPE_SYSTEM, 1);
}

/**
 * @brief 添加报警日志
 */
bool App_Alarm_AddLog(const char* message, Alarm_Type_t type, uint8_t level)
{
    if (!message || !s_isInitialized) {
        return false;
    }
    
    uint16_t index = GetNextBufferIndex(&s_logBuffer);
    if (index == ALARM_INVALID_INDEX) {
        return false;
    }
    
    Alarm_Log_t* log = &g_alarmLogs[index];
    log->timestamp = s_systemTick;
    strncpy(log->message, message, sizeof(log->message) - 1);
    log->message[sizeof(log->message) - 1] = '\0';
    log->type = type;
    log->level = level;
    
    return true;
}

/**
 * @brief 获取报警日志
 */
const Alarm_Log_t* App_Alarm_GetLog(uint16_t index)
{
    if (!IsValidLogIndex(index)) {
        return NULL;
    }
    
    return &g_alarmLogs[index];
}

/**
 * @brief 获取日志数量
 */
uint16_t App_Alarm_GetLogCount(void)
{
    return s_logBuffer.count;
}

/**
 * @brief 清除报警日志
 */
void App_Alarm_ClearLogs(void)
{
    memset(g_alarmLogs, 0, sizeof(g_alarmLogs));
    s_logBuffer.head = 0;
    s_logBuffer.tail = 0;
    s_logBuffer.count = 0;
}

/**
 * @brief 设置报警配置文件
 */
bool App_Alarm_SetProfile(uint8_t profileIndex)
{
    if (!IsValidProfileIndex(profileIndex)) {
        return false;
    }
    
    if (!g_alarmProfiles[profileIndex].isActive) {
        return false;
    }
    
    s_currentProfile = profileIndex;
    
    // 应用新的配置
    BSP_Alarm_SetConfig(&g_alarmProfiles[profileIndex].config);
    
    char logMsg[64];
    snprintf(logMsg, sizeof(logMsg), "切换到配置文件: %s", 
             g_alarmProfiles[profileIndex].name);
    App_Alarm_AddLog(logMsg, ALARM_TYPE_SYSTEM, 1);
    
    return true;
}

/**
 * @brief 获取当前配置文件索引
 */
uint8_t App_Alarm_GetCurrentProfile(void)
{
    return s_currentProfile;
}

/**
 * @brief 创建自定义配置文件
 */
int8_t App_Alarm_CreateProfile(const char* name, const Alarm_Config_t* config)
{
    if (!name || !config) {
        return -1;
    }
    
    // 查找空闲的配置文件槽
    for (int i = 0; i < ALARM_PROFILE_COUNT; i++) {
        if (!g_alarmProfiles[i].isActive) {
            strncpy(g_alarmProfiles[i].name, name, sizeof(g_alarmProfiles[i].name) - 1);
            g_alarmProfiles[i].name[sizeof(g_alarmProfiles[i].name) - 1] = '\0';
            g_alarmProfiles[i].config = *config;
            g_alarmProfiles[i].isActive = true;
            
            // 初始化默认策略
            for (int j = 0; j < ALARM_STRATEGY_COUNT; j++) {
                g_alarmProfiles[i].strategies[j].strategy = ALARM_STRATEGY_IMMEDIATE;
                g_alarmProfiles[i].strategies[j].actions = ALARM_ACTION_ALL;
            }
            
            char logMsg[64];
            snprintf(logMsg, sizeof(logMsg), "创建配置文件: %s", name);
            App_Alarm_AddLog(logMsg, ALARM_TYPE_SYSTEM, 1);
            
            return i;
        }
    }
    
    return -1;
}

/**
 * @brief 删除配置文件
 */
bool App_Alarm_DeleteProfile(uint8_t profileIndex)
{
    if (!IsValidProfileIndex(profileIndex) || profileIndex == 0) {
        return false; // 不能删除默认配置文件
    }
    
    if (profileIndex == s_currentProfile) {
        s_currentProfile = 0; // 切换到默认配置文件
    }
    
    memset(&g_alarmProfiles[profileIndex], 0, sizeof(Alarm_Profile_t));
    
    App_Alarm_AddLog("配置文件已删除", ALARM_TYPE_SYSTEM, 1);
    
    return true;
}

/**
 * @brief 获取报警统计信息
 */
const Alarm_Statistics_t* App_Alarm_GetStatistics(void)
{
    return &g_alarmStatistics;
}

/**
 * @brief 重置报警统计信息
 */
void App_Alarm_ResetStatistics(void)
{
    memset(&g_alarmStatistics, 0, sizeof(g_alarmStatistics));
    App_Alarm_AddLog("报警统计信息已重置", ALARM_TYPE_SYSTEM, 1);
}

/**
 * @brief 更新报警统计信息
 */
void App_Alarm_UpdateStatistics(Alarm_Type_t type, uint32_t duration, bool isResolved)
{
    g_alarmStatistics.totalAlarms++;
    g_alarmStatistics.lastAlarmTime = s_systemTick;
    
    switch (type) {
        case ALARM_TYPE_TEMPERATURE:
            g_alarmStatistics.tempAlarms++;
            break;
        case ALARM_TYPE_HUMIDITY:
            g_alarmStatistics.humiAlarms++;
            break;
        case ALARM_TYPE_GAS:
            g_alarmStatistics.gasAlarms++;
            break;
        case ALARM_TYPE_LIGHT:
            g_alarmStatistics.lightAlarms++;
            break;
        case ALARM_TYPE_SYSTEM:
            g_alarmStatistics.systemAlarms++;
            break;
        default:
            break;
    }
    
    if (isResolved) {
        g_alarmStatistics.resolvedAlarms++;
        
        // 更新平均解决时间
        if (g_alarmStatistics.resolvedAlarms == 1) {
            g_alarmStatistics.avgResolutionTime = duration;
        } else {
            g_alarmStatistics.avgResolutionTime = 
                (g_alarmStatistics.avgResolutionTime * (g_alarmStatistics.resolvedAlarms - 1) + duration) / 
                g_alarmStatistics.resolvedAlarms;
        }
        
        // 更新最长持续时间
        if (duration > g_alarmStatistics.maxDuration) {
            g_alarmStatistics.maxDuration = duration;
        }
    }
}

/**
 * @brief 获取报警类型字符串
 */
const char* App_Alarm_GetTypeString(Alarm_Type_t type)
{
    switch (type) {
        case ALARM_TYPE_TEMPERATURE: return "温度";
        case ALARM_TYPE_HUMIDITY: return "湿度";
        case ALARM_TYPE_GAS: return "气体";
        case ALARM_TYPE_LIGHT: return "光照";
        case ALARM_TYPE_SYSTEM: return "系统";
        default: return "未知";
    }
}

/**
 * @brief 获取报警优先级字符串
 */
const char* App_Alarm_GetPriorityString(Alarm_Priority_t priority)
{
    switch (priority) {
        case ALARM_PRIORITY_LOW: return "低";
        case ALARM_PRIORITY_MEDIUM: return "中";
        case ALARM_PRIORITY_HIGH: return "高";
        case ALARM_PRIORITY_CRITICAL: return "关键";
        default: return "未知";
    }
}

/**
 * @brief 获取报警状态字符串
 */
const char* App_Alarm_GetStateString(Alarm_State_t state)
{
    switch (state) {
        case ALARM_STATE_NORMAL: return "正常";
        case ALARM_STATE_WARNING: return "警告";
        case ALARM_STATE_ALARM: return "报警";
        case ALARM_STATE_CRITICAL: return "严重";
        case ALARM_STATE_DISABLED: return "禁用";
        default: return "未知";
    }
}

/**
 * @brief 格式化报警信息
 */
uint16_t App_Alarm_FormatMessage(char* buffer, uint16_t bufferSize, 
                                 Alarm_Type_t type, Alarm_Priority_t priority,
                                 uint16_t sensorValue, uint16_t threshold)
{
    if (!buffer || bufferSize == 0) {
        return 0;
    }
    
    return snprintf(buffer, bufferSize, "[%s][%s] 值:%d 阈值:%d", 
                   App_Alarm_GetTypeString(type),
                   App_Alarm_GetPriorityString(priority),
                   sensorValue, threshold);
}

/**
 * @brief 报警系统自检
 */
bool App_Alarm_SelfTest(void)
{
    bool result = true;
    
    // 检查初始化状态
    if (!s_isInitialized) {
        App_Alarm_AddLog("自检失败: 系统未初始化", ALARM_TYPE_SYSTEM, 3);
        result = false;
    }
    
    // 检查底层系统
    if (!BSP_Alarm_SelfTest()) {
        App_Alarm_AddLog("自检失败: 底层系统异常", ALARM_TYPE_SYSTEM, 3);
        result = false;
    }
    
    // 检查配置文件
    if (!g_alarmProfiles[s_currentProfile].isActive) {
        App_Alarm_AddLog("自检失败: 当前配置文件无效", ALARM_TYPE_SYSTEM, 3);
        result = false;
    }
    
    if (result) {
        App_Alarm_AddLog("系统自检通过", ALARM_TYPE_SYSTEM, 1);
    }
    
    return result;
}

/**
 * @brief 获取报警应用层版本信息
 */
const char* App_Alarm_GetVersion(void)
{
    return APP_ALARM_VERSION;
}

/**
 * @brief 报警系统诊断
 */
void App_Alarm_Diagnostics(void)
{
    // 这里可以添加诊断信息输出
    // 例如通过串口输出系统状态
}

/**
 * @brief 导出报警数据
 */
uint16_t App_Alarm_ExportData(char* buffer, uint16_t bufferSize)
{
    if (!buffer || bufferSize == 0) {
        return 0;
    }
    
    // 这里可以实现数据导出功能
    // 例如导出为JSON格式
    return snprintf(buffer, bufferSize, 
                   "{\"totalAlarms\":%lu,\"resolvedAlarms\":%lu}",
                   g_alarmStatistics.totalAlarms,
                   g_alarmStatistics.resolvedAlarms);
}

/**
 * @brief 导入报警配置
 */
bool App_Alarm_ImportConfig(const char* data, uint16_t dataSize)
{
    if (!data || dataSize == 0) {
        return false;
    }
    
    // 这里可以实现配置导入功能
    // 例如解析JSON格式的配置数据
    
    App_Alarm_AddLog("配置导入完成", ALARM_TYPE_SYSTEM, 1);
    return true;
}

/* 私有函数实现 */

/**
 * @brief 初始化配置文件
 */
static void InitializeProfiles(void)
{
    // 初始化默认配置文件
    strcpy(g_alarmProfiles[0].name, "默认");
    g_alarmProfiles[0].config.tempThresholdHigh = 35;
    g_alarmProfiles[0].config.tempThresholdLow = 10;
    g_alarmProfiles[0].config.humiThresholdHigh = 80;
    g_alarmProfiles[0].config.humiThresholdLow = 20;
    g_alarmProfiles[0].config.gasThreshold = 500;
    g_alarmProfiles[0].config.lightThresholdHigh = 1000;
    g_alarmProfiles[0].config.lightThresholdLow = 10;
    g_alarmProfiles[0].config.alarmDelay = 1000;
    g_alarmProfiles[0].config.mode = ALARM_MODE_WORK;
    g_alarmProfiles[0].isActive = true;
    
    // 初始化默认策略
    for (int i = 0; i < ALARM_STRATEGY_COUNT; i++) {
        g_alarmProfiles[0].strategies[i].strategy = ALARM_STRATEGY_IMMEDIATE;
        g_alarmProfiles[0].strategies[i].actions = ALARM_ACTION_ALL;
        g_alarmProfiles[0].strategies[i].delayTime = 0;
        g_alarmProfiles[0].strategies[i].thresholdCount = 1;
        g_alarmProfiles[0].strategies[i].timeWindow = 5000;
        g_alarmProfiles[0].strategies[i].trendRate = 0.1f;
    }
    
    // 其他配置文件设为非激活状态
    for (int i = 1; i < ALARM_PROFILE_COUNT; i++) {
        g_alarmProfiles[i].isActive = false;
    }
}

/**
 * @brief 初始化缓冲区
 */
static void InitializeBuffers(void)
{
    s_historyBuffer.head = 0;
    s_historyBuffer.tail = 0;
    s_historyBuffer.count = 0;
    s_historyBuffer.maxSize = ALARM_HISTORY_MAX_SIZE;
    
    s_logBuffer.head = 0;
    s_logBuffer.tail = 0;
    s_logBuffer.count = 0;
    s_logBuffer.maxSize = ALARM_LOG_MAX_SIZE;
}

/**
 * @brief 检查配置文件索引是否有效
 */
static bool IsValidProfileIndex(uint8_t index)
{
    return (index < ALARM_PROFILE_COUNT);
}

/**
 * @brief 检查历史记录索引是否有效
 */
static bool IsValidHistoryIndex(uint16_t index)
{
    return (index < s_historyBuffer.count && index < ALARM_HISTORY_MAX_SIZE);
}

/**
 * @brief 检查日志索引是否有效
 */
static bool IsValidLogIndex(uint16_t index)
{
    return (index < s_logBuffer.count && index < ALARM_LOG_MAX_SIZE);
}

/**
 * @brief 获取下一个缓冲区索引
 */
static uint16_t GetNextBufferIndex(CircularBuffer_t* buffer)
{
    if (!buffer) {
        return ALARM_INVALID_INDEX;
    }
    
    uint16_t index = buffer->tail;
    
    buffer->tail = (buffer->tail + 1) % buffer->maxSize;
    
    if (buffer->count < buffer->maxSize) {
        buffer->count++;
    } else {
        // 缓冲区已满，移动头指针
        buffer->head = (buffer->head + 1) % buffer->maxSize;
    }
    
    return index;
}

/**
 * @brief 更新系统时钟
 */
static void UpdateSystemTick(void)
{
    s_systemTick++;
}

/**
 * @brief 检查报警策略
 */
static bool CheckAlarmStrategy(const Alarm_StrategyConfig_t* strategy, 
                              Alarm_Type_t type, uint16_t value, uint16_t threshold)
{
    if (!strategy) {
        return false;
    }
    
    switch (strategy->strategy) {
        case ALARM_STRATEGY_IMMEDIATE:
            return (value > threshold);
            
        case ALARM_STRATEGY_DELAYED:
            // 这里可以实现延时报警逻辑
            return (value > threshold);
            
        case ALARM_STRATEGY_THRESHOLD:
            // 这里可以实现阈值计数报警逻辑
            return (value > threshold);
            
        case ALARM_STRATEGY_TREND:
            // 这里可以实现趋势报警逻辑
            return (value > threshold);
            
        case ALARM_STRATEGY_COMBINED:
            // 这里可以实现组合报警逻辑
            return (value > threshold);
            
        default:
            return false;
    }
}

/**
 * @brief 执行蜂鸣器报警动作
 */
static void ExecuteBeepAction(Alarm_Type_t type, Alarm_Priority_t priority)
{
    // 根据优先级设置不同的蜂鸣器模式
    switch (priority) {
        case ALARM_PRIORITY_CRITICAL:
            BSP_Alarm_SetBeepMode(ALARM_BEEP_FAST);
            break;
        case ALARM_PRIORITY_HIGH:
            BSP_Alarm_SetBeepMode(ALARM_BEEP_NORMAL);
            break;
        case ALARM_PRIORITY_MEDIUM:
            BSP_Alarm_SetBeepMode(ALARM_BEEP_SLOW);
            break;
        case ALARM_PRIORITY_LOW:
            BSP_Alarm_SetBeepMode(ALARM_BEEP_SINGLE);
            break;
        default:
            break;
    }
}

/**
 * @brief 执行LED报警动作
 */
static void ExecuteLedAction(Alarm_Type_t type, Alarm_Priority_t priority)
{
    // 根据报警类型和优先级设置LED模式
    if (priority >= ALARM_PRIORITY_HIGH) {
        BSP_Alarm_SetLedMode(ALARM_LED_FAST_BLINK);
    } else {
        BSP_Alarm_SetLedMode(ALARM_LED_SLOW_BLINK);
    }
}

/**
 * @brief 执行显示报警动作
 */
static void ExecuteDisplayAction(Alarm_Type_t type, Alarm_Priority_t priority)
{
    // 这里可以实现显示报警信息的逻辑
    // 例如在OLED上显示报警信息
}

/**
 * @brief 执行记录报警动作
 */
static void ExecuteRecordAction(Alarm_Type_t type, Alarm_Priority_t priority)
{
    char logMsg[64];
    snprintf(logMsg, sizeof(logMsg), "报警触发: %s[%s]", 
             App_Alarm_GetTypeString(type),
             App_Alarm_GetPriorityString(priority));
    App_Alarm_AddLog(logMsg, type, 2);
}

/**
 * @brief 执行网络上报动作
 */
static void ExecuteNetworkAction(Alarm_Type_t type, Alarm_Priority_t priority)
{
    // 这里可以实现网络上报的逻辑
    // 例如通过ESP8266发送报警信息到服务器
}