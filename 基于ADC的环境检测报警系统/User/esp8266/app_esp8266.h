/**
 * @file    app_esp8266.h
 * @brief   ESP8266 WiFi模块应用层接口 - 提供高级WiFi和MQTT管理功能
 * @author  环境检测报警系统开发团队
 * @date    2025-01-15
 * @version v1.0.0
 */

#ifndef __APP_ESP8266_H
#define __APP_ESP8266_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "esp8266/bsp_esp8266.h"
#include "freertos/freertos_core.h"

/* 宏定义 */
#define APP_ESP8266_VERSION             "1.0.0"
#define APP_ESP8266_TASK_PRIORITY       3
#define APP_ESP8266_TASK_STACK_SIZE     512
#define APP_ESP8266_TASK_PERIOD         100     // 任务周期(ms)

// 配置文件相关
#define ESP8266_CONFIG_MAX_PROFILES     5       // 最大配置文件数量
#define ESP8266_CONFIG_NAME_MAX_LEN     32      // 配置文件名最大长度
#define ESP8266_CONFIG_DESC_MAX_LEN     64      // 配置文件描述最大长度

// 数据上传相关
#define ESP8266_UPLOAD_QUEUE_SIZE       10      // 上传队列大小
#define ESP8266_UPLOAD_RETRY_MAX        3       // 最大重试次数
#define ESP8266_UPLOAD_TIMEOUT          5000    // 上传超时时间(ms)

// 网络监控相关
#define ESP8266_PING_INTERVAL           30000   // Ping间隔(ms)
#define ESP8266_RECONNECT_INTERVAL      10000   // 重连间隔(ms)
#define ESP8266_HEALTH_CHECK_INTERVAL   60000   // 健康检查间隔(ms)

/* 类型定义 */

/**
 * @brief ESP8266应用层工作模式
 */
typedef enum {
    ESP8266_APP_MODE_IDLE = 0,      // 空闲模式
    ESP8266_APP_MODE_STATION,       // 工作站模式
    ESP8266_APP_MODE_AP,            // 接入点模式
    ESP8266_APP_MODE_STATION_AP     // 工作站+接入点模式
} ESP8266_AppMode_t;

/**
 * @brief ESP8266应用层状态
 */
typedef enum {
    ESP8266_APP_STATE_INIT = 0,     // 初始化状态
    ESP8266_APP_STATE_READY,        // 就绪状态
    ESP8266_APP_STATE_CONNECTING,   // 连接中
    ESP8266_APP_STATE_CONNECTED,    // 已连接
    ESP8266_APP_STATE_UPLOADING,    // 上传中
    ESP8266_APP_STATE_ERROR,        // 错误状态
    ESP8266_APP_STATE_OFFLINE       // 离线状态
} ESP8266_AppState_t;

/**
 * @brief 数据上传类型
 */
typedef enum {
    ESP8266_UPLOAD_TYPE_SENSOR = 0, // 传感器数据
    ESP8266_UPLOAD_TYPE_ALARM,      // 报警数据
    ESP8266_UPLOAD_TYPE_STATUS,     // 状态数据
    ESP8266_UPLOAD_TYPE_LOG,        // 日志数据
    ESP8266_UPLOAD_TYPE_CONFIG      // 配置数据
} ESP8266_UploadType_t;

/**
 * @brief 数据上传优先级
 */
typedef enum {
    ESP8266_PRIORITY_LOW = 0,       // 低优先级
    ESP8266_PRIORITY_NORMAL,        // 普通优先级
    ESP8266_PRIORITY_HIGH,          // 高优先级
    ESP8266_PRIORITY_URGENT         // 紧急优先级
} ESP8266_Priority_t;

/**
 * @brief 网络连接策略
 */
typedef enum {
    ESP8266_CONNECT_STRATEGY_MANUAL = 0,    // 手动连接
    ESP8266_CONNECT_STRATEGY_AUTO,          // 自动连接
    ESP8266_CONNECT_STRATEGY_SMART,         // 智能连接
    ESP8266_CONNECT_STRATEGY_FAILOVER       // 故障转移
} ESP8266_ConnectStrategy_t;

/**
 * @brief WiFi网络信息
 */
typedef struct {
    char ssid[ESP8266_SSID_MAX_LEN];        // SSID
    char password[ESP8266_PASSWORD_MAX_LEN]; // 密码
    int8_t rssi;                            // 信号强度
    uint8_t channel;                        // 信道
    ESP8266_Encryption_t encryption;        // 加密方式
    bool isHidden;                          // 是否隐藏
    uint32_t lastConnectTime;               // 最后连接时间
    uint32_t connectCount;                  // 连接次数
    uint32_t failCount;                     // 失败次数
} ESP8266_NetworkInfo_t;

/**
 * @brief 数据上传项
 */
typedef struct {
    ESP8266_UploadType_t type;              // 数据类型
    ESP8266_Priority_t priority;            // 优先级
    char topic[ESP8266_TOPIC_MAX_LEN];      // MQTT主题
    uint8_t* data;                          // 数据指针
    uint16_t dataLen;                       // 数据长度
    uint32_t timestamp;                     // 时间戳
    uint8_t retryCount;                     // 重试次数
    bool isRetain;                          // 是否保留
    uint8_t qos;                            // QoS等级
} ESP8266_UploadItem_t;

/**
 * @brief ESP8266配置文件
 */
typedef struct {
    char name[ESP8266_CONFIG_NAME_MAX_LEN]; // 配置文件名
    char description[ESP8266_CONFIG_DESC_MAX_LEN]; // 描述
    WiFi_Config_t wifiConfig;               // WiFi配置
    MQTT_Config_t mqttConfig;               // MQTT配置
    ESP8266_ConnectStrategy_t strategy;     // 连接策略
    bool isActive;                          // 是否激活
    uint32_t createTime;                    // 创建时间
    uint32_t lastUseTime;                   // 最后使用时间
    uint32_t useCount;                      // 使用次数
} ESP8266_ConfigProfile_t;

/**
 * @brief 网络监控信息
 */
typedef struct {
    uint32_t pingCount;                     // Ping次数
    uint32_t pingSuccessCount;              // Ping成功次数
    uint32_t pingFailCount;                 // Ping失败次数
    uint32_t avgPingTime;                   // 平均Ping时间
    uint32_t maxPingTime;                   // 最大Ping时间
    uint32_t minPingTime;                   // 最小Ping时间
    uint32_t lastPingTime;                  // 最后Ping时间
    uint32_t reconnectCount;                // 重连次数
    uint32_t lastReconnectTime;             // 最后重连时间
    bool isOnline;                          // 是否在线
    uint32_t onlineTime;                    // 在线时间
    uint32_t offlineTime;                   // 离线时间
} ESP8266_NetworkMonitor_t;

/**
 * @brief ESP8266应用层统计信息
 */
typedef struct {
    uint32_t totalUploadCount;              // 总上传次数
    uint32_t successUploadCount;            // 成功上传次数
    uint32_t failUploadCount;               // 失败上传次数
    uint32_t totalUploadBytes;              // 总上传字节数
    uint32_t queueOverflowCount;            // 队列溢出次数
    uint32_t retryCount;                    // 重试次数
    uint32_t lastUploadTime;                // 最后上传时间
    uint32_t avgUploadTime;                 // 平均上传时间
    uint32_t maxUploadTime;                 // 最大上传时间
    uint32_t minUploadTime;                 // 最小上传时间
    ESP8266_NetworkMonitor_t networkMonitor; // 网络监控信息
} ESP8266_AppStatistics_t;

/**
 * @brief ESP8266应用层任务信息
 */
typedef struct {
    TaskHandle_t taskHandle;                // 任务句柄
    QueueHandle_t uploadQueue;              // 上传队列
    SemaphoreHandle_t mutex;                // 互斥锁
    TimerHandle_t pingTimer;                // Ping定时器
    TimerHandle_t reconnectTimer;           // 重连定时器
    TimerHandle_t healthCheckTimer;         // 健康检查定时器
    ESP8266_AppMode_t mode;                 // 工作模式
    ESP8266_AppState_t state;               // 应用状态
    ESP8266_ConfigProfile_t* activeProfile; // 当前激活的配置文件
    bool isRunning;                         // 是否运行中
    bool autoReconnect;                     // 是否自动重连
    bool enableMonitor;                     // 是否启用监控
    uint32_t startTime;                     // 启动时间
    uint32_t lastActivityTime;              // 最后活动时间
} ESP8266_AppTaskInfo_t;

/* 回调函数类型定义 */

/**
 * @brief 应用层状态变化回调函数类型
 */
typedef void (*ESP8266_AppStateCallback_t)(ESP8266_AppState_t oldState, ESP8266_AppState_t newState);

/**
 * @brief 数据上传完成回调函数类型
 */
typedef void (*ESP8266_UploadCompleteCallback_t)(const ESP8266_UploadItem_t* item, bool success);

/**
 * @brief 网络状态变化回调函数类型
 */
typedef void (*ESP8266_NetworkStatusCallback_t)(bool isOnline, const ESP8266_NetworkMonitor_t* monitor);

/**
 * @brief 配置文件变化回调函数类型
 */
typedef void (*ESP8266_ConfigChangeCallback_t)(const ESP8266_ConfigProfile_t* profile);

/* 函数声明 */

/* 应用层初始化和管理 */

/**
 * @brief 初始化ESP8266应用层
 * @param None
 * @retval bool 初始化结果
 */
bool APP_ESP8266_Init(void);

/**
 * @brief 去初始化ESP8266应用层
 * @param None
 * @retval None
 */
void APP_ESP8266_DeInit(void);

/**
 * @brief 启动ESP8266应用层任务
 * @param None
 * @retval bool 启动结果
 */
bool APP_ESP8266_Start(void);

/**
 * @brief 停止ESP8266应用层任务
 * @param None
 * @retval bool 停止结果
 */
bool APP_ESP8266_Stop(void);

/**
 * @brief 重启ESP8266应用层
 * @param None
 * @retval bool 重启结果
 */
bool APP_ESP8266_Restart(void);

/**
 * @brief ESP8266应用层任务处理函数
 * @param pvParameters 任务参数
 * @retval None
 */
void APP_ESP8266_Task(void* pvParameters);

/* 模式和状态管理 */

/**
 * @brief 设置ESP8266应用层工作模式
 * @param mode 工作模式
 * @retval bool 设置结果
 */
bool APP_ESP8266_SetMode(ESP8266_AppMode_t mode);

/**
 * @brief 获取ESP8266应用层工作模式
 * @param None
 * @retval ESP8266_AppMode_t 当前工作模式
 */
ESP8266_AppMode_t APP_ESP8266_GetMode(void);

/**
 * @brief 获取ESP8266应用层状态
 * @param None
 * @retval ESP8266_AppState_t 当前状态
 */
ESP8266_AppState_t APP_ESP8266_GetState(void);

/**
 * @brief 检查ESP8266应用层是否在线
 * @param None
 * @retval bool 在线状态
 */
bool APP_ESP8266_IsOnline(void);

/**
 * @brief 检查ESP8266应用层是否就绪
 * @param None
 * @retval bool 就绪状态
 */
bool APP_ESP8266_IsReady(void);

/* 网络连接管理 */

/**
 * @brief 连接到WiFi网络
 * @param ssid WiFi网络名称
 * @param password WiFi密码
 * @param strategy 连接策略
 * @retval bool 连接结果
 */
bool APP_ESP8266_ConnectWiFi(const char* ssid, const char* password, ESP8266_ConnectStrategy_t strategy);

/**
 * @brief 断开WiFi连接
 * @param None
 * @retval bool 断开结果
 */
bool APP_ESP8266_DisconnectWiFi(void);

/**
 * @brief 连接到MQTT服务器
 * @param None
 * @retval bool 连接结果
 */
bool APP_ESP8266_ConnectMQTT(void);

/**
 * @brief 断开MQTT连接
 * @param None
 * @retval bool 断开结果
 */
bool APP_ESP8266_DisconnectMQTT(void);

/**
 * @brief 设置自动重连
 * @param enable 是否启用自动重连
 * @retval None
 */
void APP_ESP8266_SetAutoReconnect(bool enable);

/**
 * @brief 手动重连
 * @param None
 * @retval bool 重连结果
 */
bool APP_ESP8266_Reconnect(void);

/* 数据上传管理 */

/**
 * @brief 上传传感器数据
 * @param sensorData 传感器数据
 * @param dataLen 数据长度
 * @param priority 优先级
 * @retval bool 上传结果
 */
bool APP_ESP8266_UploadSensorData(const uint8_t* sensorData, uint16_t dataLen, ESP8266_Priority_t priority);

/**
 * @brief 上传报警数据
 * @param alarmData 报警数据
 * @param dataLen 数据长度
 * @param priority 优先级
 * @retval bool 上传结果
 */
bool APP_ESP8266_UploadAlarmData(const uint8_t* alarmData, uint16_t dataLen, ESP8266_Priority_t priority);

/**
 * @brief 上传状态数据
 * @param statusData 状态数据
 * @param dataLen 数据长度
 * @param priority 优先级
 * @retval bool 上传结果
 */
bool APP_ESP8266_UploadStatusData(const uint8_t* statusData, uint16_t dataLen, ESP8266_Priority_t priority);

/**
 * @brief 上传自定义数据
 * @param topic MQTT主题
 * @param data 数据
 * @param dataLen 数据长度
 * @param type 数据类型
 * @param priority 优先级
 * @param qos QoS等级
 * @param retain 是否保留
 * @retval bool 上传结果
 */
bool APP_ESP8266_UploadCustomData(const char* topic, const uint8_t* data, uint16_t dataLen, 
                                  ESP8266_UploadType_t type, ESP8266_Priority_t priority, 
                                  uint8_t qos, bool retain);

/**
 * @brief 获取上传队列状态
 * @param queueSize 队列大小指针
 * @param queueCount 队列当前数量指针
 * @retval bool 获取结果
 */
bool APP_ESP8266_GetUploadQueueStatus(uint16_t* queueSize, uint16_t* queueCount);

/**
 * @brief 清空上传队列
 * @param None
 * @retval bool 清空结果
 */
bool APP_ESP8266_ClearUploadQueue(void);

/* 配置文件管理 */

/**
 * @brief 创建配置文件
 * @param name 配置文件名
 * @param description 描述
 * @param wifiConfig WiFi配置
 * @param mqttConfig MQTT配置
 * @param strategy 连接策略
 * @retval bool 创建结果
 */
bool APP_ESP8266_CreateConfigProfile(const char* name, const char* description,
                                    const WiFi_Config_t* wifiConfig, const MQTT_Config_t* mqttConfig,
                                    ESP8266_ConnectStrategy_t strategy);

/**
 * @brief 删除配置文件
 * @param name 配置文件名
 * @retval bool 删除结果
 */
bool APP_ESP8266_DeleteConfigProfile(const char* name);

/**
 * @brief 激活配置文件
 * @param name 配置文件名
 * @retval bool 激活结果
 */
bool APP_ESP8266_ActivateConfigProfile(const char* name);

/**
 * @brief 获取配置文件
 * @param name 配置文件名
 * @retval const ESP8266_ConfigProfile_t* 配置文件指针
 */
const ESP8266_ConfigProfile_t* APP_ESP8266_GetConfigProfile(const char* name);

/**
 * @brief 获取当前激活的配置文件
 * @param None
 * @retval const ESP8266_ConfigProfile_t* 配置文件指针
 */
const ESP8266_ConfigProfile_t* APP_ESP8266_GetActiveConfigProfile(void);

/**
 * @brief 列出所有配置文件
 * @param profiles 配置文件数组
 * @param maxCount 最大数量
 * @retval uint8_t 实际数量
 */
uint8_t APP_ESP8266_ListConfigProfiles(ESP8266_ConfigProfile_t* profiles, uint8_t maxCount);

/* 网络监控和诊断 */

/**
 * @brief 启用网络监控
 * @param enable 是否启用
 * @retval None
 */
void APP_ESP8266_EnableNetworkMonitor(bool enable);

/**
 * @brief 执行网络Ping测试
 * @param host 目标主机
 * @retval bool Ping结果
 */
bool APP_ESP8266_PingHost(const char* host);

/**
 * @brief 获取网络监控信息
 * @param None
 * @retval const ESP8266_NetworkMonitor_t* 监控信息指针
 */
const ESP8266_NetworkMonitor_t* APP_ESP8266_GetNetworkMonitor(void);

/**
 * @brief 重置网络监控统计
 * @param None
 * @retval None
 */
void APP_ESP8266_ResetNetworkMonitor(void);

/**
 * @brief 执行网络诊断
 * @param None
 * @retval bool 诊断结果
 */
bool APP_ESP8266_NetworkDiagnostics(void);

/* 统计信息管理 */

/**
 * @brief 获取应用层统计信息
 * @param None
 * @retval const ESP8266_AppStatistics_t* 统计信息指针
 */
const ESP8266_AppStatistics_t* APP_ESP8266_GetStatistics(void);

/**
 * @brief 重置应用层统计信息
 * @param None
 * @retval None
 */
void APP_ESP8266_ResetStatistics(void);

/**
 * @brief 更新统计信息
 * @param uploadSuccess 上传是否成功
 * @param uploadTime 上传时间
 * @param uploadBytes 上传字节数
 * @retval None
 */
void APP_ESP8266_UpdateStatistics(bool uploadSuccess, uint32_t uploadTime, uint32_t uploadBytes);

/* 回调函数管理 */

/**
 * @brief 设置应用层状态变化回调函数
 * @param callback 回调函数
 * @retval None
 */
void APP_ESP8266_SetStateCallback(ESP8266_AppStateCallback_t callback);

/**
 * @brief 设置数据上传完成回调函数
 * @param callback 回调函数
 * @retval None
 */
void APP_ESP8266_SetUploadCompleteCallback(ESP8266_UploadCompleteCallback_t callback);

/**
 * @brief 设置网络状态变化回调函数
 * @param callback 回调函数
 * @retval None
 */
void APP_ESP8266_SetNetworkStatusCallback(ESP8266_NetworkStatusCallback_t callback);

/**
 * @brief 设置配置文件变化回调函数
 * @param callback 回调函数
 * @retval None
 */
void APP_ESP8266_SetConfigChangeCallback(ESP8266_ConfigChangeCallback_t callback);

/* 系统管理 */

/**
 * @brief 应用层自检
 * @param None
 * @retval bool 自检结果
 */
bool APP_ESP8266_SelfTest(void);

/**
 * @brief 获取应用层版本信息
 * @param None
 * @retval const char* 版本字符串
 */
const char* APP_ESP8266_GetVersion(void);

/**
 * @brief 应用层诊断信息
 * @param None
 * @retval None
 */
void APP_ESP8266_Diagnostics(void);

/**
 * @brief 导出应用层配置
 * @param buffer 缓冲区
 * @param bufferSize 缓冲区大小
 * @retval uint16_t 实际导出的数据长度
 */
uint16_t APP_ESP8266_ExportConfig(char* buffer, uint16_t bufferSize);

/**
 * @brief 导入应用层配置
 * @param data 配置数据
 * @param dataSize 数据大小
 * @retval bool 导入结果
 */
bool APP_ESP8266_ImportConfig(const char* data, uint16_t dataSize);

/**
 * @brief 获取任务信息
 * @param None
 * @retval const ESP8266_AppTaskInfo_t* 任务信息指针
 */
const ESP8266_AppTaskInfo_t* APP_ESP8266_GetTaskInfo(void);

/* 工具函数 */

/**
 * @brief 获取上传类型字符串
 * @param type 上传类型
 * @retval const char* 类型字符串
 */
const char* APP_ESP8266_GetUploadTypeString(ESP8266_UploadType_t type);

/**
 * @brief 获取优先级字符串
 * @param priority 优先级
 * @retval const char* 优先级字符串
 */
const char* APP_ESP8266_GetPriorityString(ESP8266_Priority_t priority);

/**
 * @brief 获取应用状态字符串
 * @param state 应用状态
 * @retval const char* 状态字符串
 */
const char* APP_ESP8266_GetStateString(ESP8266_AppState_t state);

/**
 * @brief 获取连接策略字符串
 * @param strategy 连接策略
 * @retval const char* 策略字符串
 */
const char* APP_ESP8266_GetStrategyString(ESP8266_ConnectStrategy_t strategy);

/**
 * @brief 格式化上传项信息
 * @param item 上传项
 * @param buffer 缓冲区
 * @param bufferSize 缓冲区大小
 * @retval uint16_t 格式化后的字符串长度
 */
uint16_t APP_ESP8266_FormatUploadItem(const ESP8266_UploadItem_t* item, char* buffer, uint16_t bufferSize);

/**
 * @brief 格式化网络监控信息
 * @param monitor 监控信息
 * @param buffer 缓冲区
 * @param bufferSize 缓冲区大小
 * @retval uint16_t 格式化后的字符串长度
 */
uint16_t APP_ESP8266_FormatNetworkMonitor(const ESP8266_NetworkMonitor_t* monitor, char* buffer, uint16_t bufferSize);

#ifdef __cplusplus
}
#endif

#endif /* __APP_ESP8266_H */