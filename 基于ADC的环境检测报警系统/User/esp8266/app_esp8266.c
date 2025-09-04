/**
 * @file    app_esp8266.c
 * @brief   ESP8266 WiFi模块应用层实现 - 提供高级WiFi和MQTT管理功能
 * @author  环境检测报警系统开发团队
 * @date    2025-01-15
 * @version v1.0.0
 */

/* 包含文件 */
#include "esp8266/app_esp8266.h"
#include "esp8266/bsp_esp8266.h"
#include "freertos/freertos_core.h"
#include "string.h"
#include "stdio.h"
#include "stdlib.h"

/* 私有宏定义 */
#define APP_ESP8266_DEBUG               1       // 调试开关
#define APP_ESP8266_MAGIC_NUMBER        0x12345678  // 魔数

// 默认配置
#define DEFAULT_WIFI_SSID               "ESP8266_Test"
#define DEFAULT_WIFI_PASSWORD           "12345678"
#define DEFAULT_MQTT_SERVER             "192.168.1.100"
#define DEFAULT_MQTT_PORT               1883
#define DEFAULT_MQTT_CLIENT_ID          "ESP8266_Client"
#define DEFAULT_MQTT_USERNAME           "admin"
#define DEFAULT_MQTT_PASSWORD           "admin"

// 主题定义
#define TOPIC_SENSOR_DATA               "sensor/data"
#define TOPIC_ALARM_DATA                "alarm/data"
#define TOPIC_STATUS_DATA               "status/data"
#define TOPIC_LOG_DATA                  "log/data"
#define TOPIC_CONFIG_DATA               "config/data"

// 调试宏
#if APP_ESP8266_DEBUG
#define APP_ESP8266_LOG(fmt, ...)       printf("[APP_ESP8266] " fmt "\r\n", ##__VA_ARGS__)
#else
#define APP_ESP8266_LOG(fmt, ...)
#endif

/* 私有类型定义 */

/**
 * @brief 应用层控制结构体
 */
typedef struct {
    uint32_t magicNumber;                       // 魔数
    bool isInitialized;                         // 是否已初始化
    bool isRunning;                             // 是否运行中
    ESP8266_AppMode_t mode;                     // 工作模式
    ESP8266_AppState_t state;                   // 应用状态
    ESP8266_AppState_t lastState;               // 上一个状态
    uint32_t stateChangeTime;                   // 状态变化时间
    uint32_t lastActivityTime;                  // 最后活动时间
    bool autoReconnect;                         // 自动重连
    bool enableMonitor;                         // 启用监控
} APP_ESP8266_Control_t;

/**
 * @brief 配置文件管理结构体
 */
typedef struct {
    ESP8266_ConfigProfile_t profiles[ESP8266_CONFIG_MAX_PROFILES]; // 配置文件数组
    uint8_t profileCount;                       // 配置文件数量
    uint8_t activeProfileIndex;                 // 当前激活的配置文件索引
    bool hasActiveProfile;                      // 是否有激活的配置文件
} APP_ESP8266_ConfigManager_t;

/* 私有变量 */
static APP_ESP8266_Control_t s_appControl = {0};
static ESP8266_AppTaskInfo_t s_taskInfo = {0};
static ESP8266_AppStatistics_t s_statistics = {0};
static ESP8266_NetworkMonitor_t s_networkMonitor = {0};
static APP_ESP8266_ConfigManager_t s_configManager = {0};

// 回调函数指针
static ESP8266_AppStateCallback_t s_stateCallback = NULL;
static ESP8266_UploadCompleteCallback_t s_uploadCompleteCallback = NULL;
static ESP8266_NetworkStatusCallback_t s_networkStatusCallback = NULL;
static ESP8266_ConfigChangeCallback_t s_configChangeCallback = NULL;

// 上传队列缓冲区
static ESP8266_UploadItem_t s_uploadBuffer[ESP8266_UPLOAD_QUEUE_SIZE];

/* 私有函数声明 */
static bool APP_ESP8266_InitializeControl(void);
static void APP_ESP8266_DeinitializeControl(void);
static bool APP_ESP8266_CreateTasks(void);
static void APP_ESP8266_DestroyTasks(void);
static bool APP_ESP8266_CreateQueues(void);
static void APP_ESP8266_DestroyQueues(void);
static bool APP_ESP8266_CreateTimers(void);
static void APP_ESP8266_DestroyTimers(void);
static void APP_ESP8266_SetState(ESP8266_AppState_t newState);
static void APP_ESP8266_ProcessUploadQueue(void);
static bool APP_ESP8266_ProcessUploadItem(const ESP8266_UploadItem_t* item);
static void APP_ESP8266_HandleStateTransition(void);
static void APP_ESP8266_UpdateNetworkMonitor(void);
static void APP_ESP8266_CheckNetworkHealth(void);
static bool APP_ESP8266_ValidateUploadItem(const ESP8266_UploadItem_t* item);
static uint8_t APP_ESP8266_GetUploadPriorityValue(ESP8266_Priority_t priority);
static bool APP_ESP8266_AddToUploadQueue(const ESP8266_UploadItem_t* item);
static const char* APP_ESP8266_GetTopicByType(ESP8266_UploadType_t type);
static void APP_ESP8266_InitializeDefaultConfig(void);
static bool APP_ESP8266_ValidateConfigProfile(const ESP8266_ConfigProfile_t* profile);
static int8_t APP_ESP8266_FindConfigProfile(const char* name);
static void APP_ESP8266_UpdateConfigProfileStats(ESP8266_ConfigProfile_t* profile);
static uint32_t APP_ESP8266_GetSystemTick(void);
static void APP_ESP8266_DelayMs(uint32_t ms);

// 定时器回调函数
static void APP_ESP8266_PingTimerCallback(TimerHandle_t xTimer);
static void APP_ESP8266_ReconnectTimerCallback(TimerHandle_t xTimer);
static void APP_ESP8266_HealthCheckTimerCallback(TimerHandle_t xTimer);

/* 公共函数实现 */

/**
 * @brief 初始化ESP8266应用层
 */
bool APP_ESP8266_Init(void)
{
    APP_ESP8266_LOG("Initializing ESP8266 application layer...");
    
    // 检查是否已经初始化
    if (s_appControl.isInitialized) {
        APP_ESP8266_LOG("ESP8266 application layer already initialized");
        return true;
    }
    
    // 初始化底层驱动
    if (!BSP_ESP8266_Init()) {
        APP_ESP8266_LOG("Failed to initialize ESP8266 BSP");
        return false;
    }
    
    // 初始化控制结构
    if (!APP_ESP8266_InitializeControl()) {
        APP_ESP8266_LOG("Failed to initialize control structure");
        BSP_ESP8266_DeInit();
        return false;
    }
    
    // 创建队列
    if (!APP_ESP8266_CreateQueues()) {
        APP_ESP8266_LOG("Failed to create queues");
        APP_ESP8266_DeinitializeControl();
        BSP_ESP8266_DeInit();
        return false;
    }
    
    // 创建定时器
    if (!APP_ESP8266_CreateTimers()) {
        APP_ESP8266_LOG("Failed to create timers");
        APP_ESP8266_DestroyQueues();
        APP_ESP8266_DeinitializeControl();
        BSP_ESP8266_DeInit();
        return false;
    }
    
    // 初始化默认配置
    APP_ESP8266_InitializeDefaultConfig();
    
    // 设置初始状态
    APP_ESP8266_SetState(ESP8266_APP_STATE_INIT);
    
    s_appControl.isInitialized = true;
    APP_ESP8266_LOG("ESP8266 application layer initialized successfully");
    
    return true;
}

/**
 * @brief 去初始化ESP8266应用层
 */
void APP_ESP8266_DeInit(void)
{
    APP_ESP8266_LOG("Deinitializing ESP8266 application layer...");
    
    if (!s_appControl.isInitialized) {
        return;
    }
    
    // 停止任务
    APP_ESP8266_Stop();
    
    // 销毁定时器
    APP_ESP8266_DestroyTimers();
    
    // 销毁队列
    APP_ESP8266_DestroyQueues();
    
    // 去初始化控制结构
    APP_ESP8266_DeinitializeControl();
    
    // 去初始化底层驱动
    BSP_ESP8266_DeInit();
    
    s_appControl.isInitialized = false;
    APP_ESP8266_LOG("ESP8266 application layer deinitialized");
}

/**
 * @brief 启动ESP8266应用层任务
 */
bool APP_ESP8266_Start(void)
{
    APP_ESP8266_LOG("Starting ESP8266 application layer task...");
    
    if (!s_appControl.isInitialized) {
        APP_ESP8266_LOG("ESP8266 application layer not initialized");
        return false;
    }
    
    if (s_appControl.isRunning) {
        APP_ESP8266_LOG("ESP8266 application layer already running");
        return true;
    }
    
    // 创建任务
    if (!APP_ESP8266_CreateTasks()) {
        APP_ESP8266_LOG("Failed to create tasks");
        return false;
    }
    
    // 启动定时器
    if (s_taskInfo.pingTimer) {
        xTimerStart(s_taskInfo.pingTimer, 0);
    }
    
    if (s_taskInfo.healthCheckTimer) {
        xTimerStart(s_taskInfo.healthCheckTimer, 0);
    }
    
    s_appControl.isRunning = true;
    s_taskInfo.isRunning = true;
    s_taskInfo.startTime = APP_ESP8266_GetSystemTick();
    
    APP_ESP8266_SetState(ESP8266_APP_STATE_READY);
    APP_ESP8266_LOG("ESP8266 application layer task started");
    
    return true;
}

/**
 * @brief 停止ESP8266应用层任务
 */
bool APP_ESP8266_Stop(void)
{
    APP_ESP8266_LOG("Stopping ESP8266 application layer task...");
    
    if (!s_appControl.isRunning) {
        APP_ESP8266_LOG("ESP8266 application layer not running");
        return true;
    }
    
    // 停止定时器
    if (s_taskInfo.pingTimer) {
        xTimerStop(s_taskInfo.pingTimer, 0);
    }
    
    if (s_taskInfo.reconnectTimer) {
        xTimerStop(s_taskInfo.reconnectTimer, 0);
    }
    
    if (s_taskInfo.healthCheckTimer) {
        xTimerStop(s_taskInfo.healthCheckTimer, 0);
    }
    
    // 销毁任务
    APP_ESP8266_DestroyTasks();
    
    s_appControl.isRunning = false;
    s_taskInfo.isRunning = false;
    
    APP_ESP8266_SetState(ESP8266_APP_STATE_INIT);
    APP_ESP8266_LOG("ESP8266 application layer task stopped");
    
    return true;
}

/**
 * @brief 重启ESP8266应用层
 */
bool APP_ESP8266_Restart(void)
{
    APP_ESP8266_LOG("Restarting ESP8266 application layer...");
    
    // 停止任务
    if (!APP_ESP8266_Stop()) {
        APP_ESP8266_LOG("Failed to stop ESP8266 application layer");
        return false;
    }
    
    // 延时等待
    APP_ESP8266_DelayMs(1000);
    
    // 重新启动
    if (!APP_ESP8266_Start()) {
        APP_ESP8266_LOG("Failed to start ESP8266 application layer");
        return false;
    }
    
    APP_ESP8266_LOG("ESP8266 application layer restarted successfully");
    return true;
}

/**
 * @brief ESP8266应用层任务处理函数
 */
void APP_ESP8266_Task(void* pvParameters)
{
    APP_ESP8266_LOG("ESP8266 application task started");
    
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xFrequency = pdMS_TO_TICKS(ESP8266_TASK_PERIOD);
    
    while (s_taskInfo.isRunning) {
        // 更新最后活动时间
        s_taskInfo.lastActivityTime = APP_ESP8266_GetSystemTick();
        
        // 处理状态转换
        APP_ESP8266_HandleStateTransition();
        
        // 处理上传队列
        APP_ESP8266_ProcessUploadQueue();
        
        // 更新网络监控
        if (s_appControl.enableMonitor) {
            APP_ESP8266_UpdateNetworkMonitor();
        }
        
        // 检查网络健康状态
        APP_ESP8266_CheckNetworkHealth();
        
        // 等待下一个周期
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
    
    APP_ESP8266_LOG("ESP8266 application task ended");
    vTaskDelete(NULL);
}

/**
 * @brief 设置ESP8266应用层工作模式
 */
bool APP_ESP8266_SetMode(ESP8266_AppMode_t mode)
{
    if (!s_appControl.isInitialized) {
        return false;
    }
    
    if (s_taskInfo.mode == mode) {
        return true;
    }
    
    APP_ESP8266_LOG("Setting mode to %d", mode);
    
    // 根据模式设置底层驱动
    ESP8266_Mode_t bspMode;
    switch (mode) {
        case ESP8266_APP_MODE_STATION:
            bspMode = ESP8266_MODE_STATION;
            break;
        case ESP8266_APP_MODE_AP:
            bspMode = ESP8266_MODE_AP;
            break;
        case ESP8266_APP_MODE_STATION_AP:
            bspMode = ESP8266_MODE_STATION_AP;
            break;
        default:
            bspMode = ESP8266_MODE_STATION;
            break;
    }
    
    if (!BSP_ESP8266_SetMode(bspMode)) {
        APP_ESP8266_LOG("Failed to set BSP mode");
        return false;
    }
    
    s_taskInfo.mode = mode;
    APP_ESP8266_LOG("Mode set to %d successfully", mode);
    
    return true;
}

/**
 * @brief 获取ESP8266应用层工作模式
 */
ESP8266_AppMode_t APP_ESP8266_GetMode(void)
{
    return s_taskInfo.mode;
}

/**
 * @brief 获取ESP8266应用层状态
 */
ESP8266_AppState_t APP_ESP8266_GetState(void)
{
    return s_appControl.state;
}

/**
 * @brief 检查ESP8266应用层是否在线
 */
bool APP_ESP8266_IsOnline(void)
{
    return (s_appControl.state == ESP8266_APP_STATE_CONNECTED) && s_networkMonitor.isOnline;
}

/**
 * @brief 检查ESP8266应用层是否就绪
 */
bool APP_ESP8266_IsReady(void)
{
    return (s_appControl.state == ESP8266_APP_STATE_READY) || 
           (s_appControl.state == ESP8266_APP_STATE_CONNECTED);
}

/**
 * @brief 连接到WiFi网络
 */
bool APP_ESP8266_ConnectWiFi(const char* ssid, const char* password, ESP8266_ConnectStrategy_t strategy)
{
    if (!s_appControl.isInitialized || !ssid) {
        return false;
    }
    
    APP_ESP8266_LOG("Connecting to WiFi: %s", ssid);
    
    // 设置连接状态
    APP_ESP8266_SetState(ESP8266_APP_STATE_CONNECTING);
    
    // 配置WiFi参数
    WiFi_Config_t wifiConfig = {0};
    strncpy(wifiConfig.ssid, ssid, sizeof(wifiConfig.ssid) - 1);
    if (password) {
        strncpy(wifiConfig.password, password, sizeof(wifiConfig.password) - 1);
    }
    wifiConfig.mode = ESP8266_MODE_STATION;
    wifiConfig.autoConnect = (strategy == ESP8266_CONNECT_STRATEGY_AUTO);
    
    // 连接WiFi
    if (!BSP_ESP8266_ConnectWiFi(&wifiConfig)) {
        APP_ESP8266_LOG("Failed to connect to WiFi");
        APP_ESP8266_SetState(ESP8266_APP_STATE_ERROR);
        return false;
    }
    
    // 等待连接完成
    uint32_t timeout = 30000; // 30秒超时
    uint32_t startTime = APP_ESP8266_GetSystemTick();
    
    while ((APP_ESP8266_GetSystemTick() - startTime) < timeout) {
        if (BSP_ESP8266_GetConnectionStatus() == ESP8266_CONNECTED) {
            APP_ESP8266_SetState(ESP8266_APP_STATE_CONNECTED);
            APP_ESP8266_LOG("WiFi connected successfully");
            return true;
        }
        APP_ESP8266_DelayMs(100);
    }
    
    APP_ESP8266_LOG("WiFi connection timeout");
    APP_ESP8266_SetState(ESP8266_APP_STATE_ERROR);
    return false;
}

/**
 * @brief 断开WiFi连接
 */
bool APP_ESP8266_DisconnectWiFi(void)
{
    if (!s_appControl.isInitialized) {
        return false;
    }
    
    APP_ESP8266_LOG("Disconnecting WiFi...");
    
    if (!BSP_ESP8266_DisconnectWiFi()) {
        APP_ESP8266_LOG("Failed to disconnect WiFi");
        return false;
    }
    
    APP_ESP8266_SetState(ESP8266_APP_STATE_READY);
    APP_ESP8266_LOG("WiFi disconnected");
    
    return true;
}

/**
 * @brief 连接到MQTT服务器
 */
bool APP_ESP8266_ConnectMQTT(void)
{
    if (!s_appControl.isInitialized) {
        return false;
    }
    
    // 检查WiFi连接状态
    if (BSP_ESP8266_GetConnectionStatus() != ESP8266_CONNECTED) {
        APP_ESP8266_LOG("WiFi not connected, cannot connect MQTT");
        return false;
    }
    
    // 获取当前激活的配置文件
    const ESP8266_ConfigProfile_t* profile = APP_ESP8266_GetActiveConfigProfile();
    if (!profile) {
        APP_ESP8266_LOG("No active config profile for MQTT");
        return false;
    }
    
    APP_ESP8266_LOG("Connecting to MQTT server: %s:%d", 
                    profile->mqttConfig.server, profile->mqttConfig.port);
    
    // 连接MQTT
    if (!BSP_ESP8266_ConnectMQTT(&profile->mqttConfig)) {
        APP_ESP8266_LOG("Failed to connect to MQTT server");
        return false;
    }
    
    APP_ESP8266_LOG("MQTT connected successfully");
    return true;
}

/**
 * @brief 断开MQTT连接
 */
bool APP_ESP8266_DisconnectMQTT(void)
{
    if (!s_appControl.isInitialized) {
        return false;
    }
    
    APP_ESP8266_LOG("Disconnecting MQTT...");
    
    if (!BSP_ESP8266_DisconnectMQTT()) {
        APP_ESP8266_LOG("Failed to disconnect MQTT");
        return false;
    }
    
    APP_ESP8266_LOG("MQTT disconnected");
    return true;
}

/**
 * @brief 设置自动重连
 */
void APP_ESP8266_SetAutoReconnect(bool enable)
{
    s_appControl.autoReconnect = enable;
    s_taskInfo.autoReconnect = enable;
    APP_ESP8266_LOG("Auto reconnect %s", enable ? "enabled" : "disabled");
}

/**
 * @brief 手动重连
 */
bool APP_ESP8266_Reconnect(void)
{
    if (!s_appControl.isInitialized) {
        return false;
    }
    
    APP_ESP8266_LOG("Manual reconnecting...");
    
    // 断开现有连接
    BSP_ESP8266_DisconnectMQTT();
    BSP_ESP8266_DisconnectWiFi();
    
    // 延时等待
    APP_ESP8266_DelayMs(2000);
    
    // 获取当前激活的配置文件
    const ESP8266_ConfigProfile_t* profile = APP_ESP8266_GetActiveConfigProfile();
    if (!profile) {
        APP_ESP8266_LOG("No active config profile for reconnection");
        return false;
    }
    
    // 重新连接WiFi
    if (!APP_ESP8266_ConnectWiFi(profile->wifiConfig.ssid, 
                                profile->wifiConfig.password, 
                                profile->strategy)) {
        APP_ESP8266_LOG("Failed to reconnect WiFi");
        return false;
    }
    
    // 重新连接MQTT
    if (!APP_ESP8266_ConnectMQTT()) {
        APP_ESP8266_LOG("Failed to reconnect MQTT");
        return false;
    }
    
    // 更新统计信息
    s_statistics.networkMonitor.reconnectCount++;
    s_statistics.networkMonitor.lastReconnectTime = APP_ESP8266_GetSystemTick();
    
    APP_ESP8266_LOG("Reconnected successfully");
    return true;
}

/**
 * @brief 上传传感器数据
 */
bool APP_ESP8266_UploadSensorData(const uint8_t* sensorData, uint16_t dataLen, ESP8266_Priority_t priority)
{
    return APP_ESP8266_UploadCustomData(TOPIC_SENSOR_DATA, sensorData, dataLen, 
                                       ESP8266_UPLOAD_TYPE_SENSOR, priority, 0, false);
}

/**
 * @brief 上传报警数据
 */
bool APP_ESP8266_UploadAlarmData(const uint8_t* alarmData, uint16_t dataLen, ESP8266_Priority_t priority)
{
    return APP_ESP8266_UploadCustomData(TOPIC_ALARM_DATA, alarmData, dataLen, 
                                       ESP8266_UPLOAD_TYPE_ALARM, priority, 1, true);
}

/**
 * @brief 上传状态数据
 */
bool APP_ESP8266_UploadStatusData(const uint8_t* statusData, uint16_t dataLen, ESP8266_Priority_t priority)
{
    return APP_ESP8266_UploadCustomData(TOPIC_STATUS_DATA, statusData, dataLen, 
                                       ESP8266_UPLOAD_TYPE_STATUS, priority, 0, false);
}

/**
 * @brief 上传自定义数据
 */
bool APP_ESP8266_UploadCustomData(const char* topic, const uint8_t* data, uint16_t dataLen, 
                                  ESP8266_UploadType_t type, ESP8266_Priority_t priority, 
                                  uint8_t qos, bool retain)
{
    if (!s_appControl.isInitialized || !topic || !data || dataLen == 0) {
        return false;
    }
    
    // 创建上传项
    ESP8266_UploadItem_t item = {0};
    item.type = type;
    item.priority = priority;
    strncpy(item.topic, topic, sizeof(item.topic) - 1);
    item.dataLen = dataLen;
    item.timestamp = APP_ESP8266_GetSystemTick();
    item.retryCount = 0;
    item.isRetain = retain;
    item.qos = qos;
    
    // 分配数据内存
    item.data = (uint8_t*)malloc(dataLen);
    if (!item.data) {
        APP_ESP8266_LOG("Failed to allocate memory for upload data");
        return false;
    }
    memcpy(item.data, data, dataLen);
    
    // 验证上传项
    if (!APP_ESP8266_ValidateUploadItem(&item)) {
        free(item.data);
        return false;
    }
    
    // 添加到上传队列
    if (!APP_ESP8266_AddToUploadQueue(&item)) {
        free(item.data);
        return false;
    }
    
    APP_ESP8266_LOG("Upload item added to queue: %s", topic);
    return true;
}

/**
 * @brief 获取上传队列状态
 */
bool APP_ESP8266_GetUploadQueueStatus(uint16_t* queueSize, uint16_t* queueCount)
{
    if (!s_appControl.isInitialized || !queueSize || !queueCount) {
        return false;
    }
    
    if (!s_taskInfo.uploadQueue) {
        return false;
    }
    
    *queueSize = ESP8266_UPLOAD_QUEUE_SIZE;
    *queueCount = uxQueueMessagesWaiting(s_taskInfo.uploadQueue);
    
    return true;
}

/**
 * @brief 清空上传队列
 */
bool APP_ESP8266_ClearUploadQueue(void)
{
    if (!s_appControl.isInitialized || !s_taskInfo.uploadQueue) {
        return false;
    }
    
    ESP8266_UploadItem_t item;
    
    // 清空队列并释放内存
    while (xQueueReceive(s_taskInfo.uploadQueue, &item, 0) == pdTRUE) {
        if (item.data) {
            free(item.data);
        }
    }
    
    APP_ESP8266_LOG("Upload queue cleared");
    return true;
}

/* 私有函数实现 */

/**
 * @brief 初始化控制结构
 */
static bool APP_ESP8266_InitializeControl(void)
{
    memset(&s_appControl, 0, sizeof(s_appControl));
    memset(&s_taskInfo, 0, sizeof(s_taskInfo));
    memset(&s_statistics, 0, sizeof(s_statistics));
    memset(&s_networkMonitor, 0, sizeof(s_networkMonitor));
    memset(&s_configManager, 0, sizeof(s_configManager));
    
    s_appControl.magicNumber = APP_ESP8266_MAGIC_NUMBER;
    s_appControl.mode = ESP8266_APP_MODE_STATION;
    s_appControl.state = ESP8266_APP_STATE_INIT;
    s_appControl.lastState = ESP8266_APP_STATE_INIT;
    s_appControl.autoReconnect = true;
    s_appControl.enableMonitor = true;
    
    s_taskInfo.mode = ESP8266_APP_MODE_STATION;
    s_taskInfo.state = ESP8266_APP_STATE_INIT;
    s_taskInfo.autoReconnect = true;
    s_taskInfo.enableMonitor = true;
    
    // 初始化网络监控
    s_networkMonitor.minPingTime = 0xFFFFFFFF;
    
    return true;
}

/**
 * @brief 去初始化控制结构
 */
static void APP_ESP8266_DeinitializeControl(void)
{
    // 清空上传队列
    APP_ESP8266_ClearUploadQueue();
    
    // 清零结构体
    memset(&s_appControl, 0, sizeof(s_appControl));
    memset(&s_taskInfo, 0, sizeof(s_taskInfo));
    memset(&s_statistics, 0, sizeof(s_statistics));
    memset(&s_networkMonitor, 0, sizeof(s_networkMonitor));
    memset(&s_configManager, 0, sizeof(s_configManager));
}

/**
 * @brief 创建任务
 */
static bool APP_ESP8266_CreateTasks(void)
{
    BaseType_t result = xTaskCreate(
        APP_ESP8266_Task,
        "ESP8266_App",
        APP_ESP8266_TASK_STACK_SIZE,
        NULL,
        APP_ESP8266_TASK_PRIORITY,
        &s_taskInfo.taskHandle
    );
    
    if (result != pdPASS) {
        APP_ESP8266_LOG("Failed to create ESP8266 application task");
        return false;
    }
    
    return true;
}

/**
 * @brief 销毁任务
 */
static void APP_ESP8266_DestroyTasks(void)
{
    if (s_taskInfo.taskHandle) {
        vTaskDelete(s_taskInfo.taskHandle);
        s_taskInfo.taskHandle = NULL;
    }
}

/**
 * @brief 创建队列
 */
static bool APP_ESP8266_CreateQueues(void)
{
    // 创建上传队列
    s_taskInfo.uploadQueue = xQueueCreate(ESP8266_UPLOAD_QUEUE_SIZE, sizeof(ESP8266_UploadItem_t));
    if (!s_taskInfo.uploadQueue) {
        APP_ESP8266_LOG("Failed to create upload queue");
        return false;
    }
    
    // 创建互斥锁
    s_taskInfo.mutex = xSemaphoreCreateMutex();
    if (!s_taskInfo.mutex) {
        APP_ESP8266_LOG("Failed to create mutex");
        vQueueDelete(s_taskInfo.uploadQueue);
        s_taskInfo.uploadQueue = NULL;
        return false;
    }
    
    return true;
}

/**
 * @brief 销毁队列
 */
static void APP_ESP8266_DestroyQueues(void)
{
    if (s_taskInfo.uploadQueue) {
        vQueueDelete(s_taskInfo.uploadQueue);
        s_taskInfo.uploadQueue = NULL;
    }
    
    if (s_taskInfo.mutex) {
        vSemaphoreDelete(s_taskInfo.mutex);
        s_taskInfo.mutex = NULL;
    }
}

/**
 * @brief 创建定时器
 */
static bool APP_ESP8266_CreateTimers(void)
{
    // 创建Ping定时器
    s_taskInfo.pingTimer = xTimerCreate(
        "ESP8266_Ping",
        pdMS_TO_TICKS(ESP8266_PING_INTERVAL),
        pdTRUE,
        NULL,
        APP_ESP8266_PingTimerCallback
    );
    
    if (!s_taskInfo.pingTimer) {
        APP_ESP8266_LOG("Failed to create ping timer");
        return false;
    }
    
    // 创建重连定时器
    s_taskInfo.reconnectTimer = xTimerCreate(
        "ESP8266_Reconnect",
        pdMS_TO_TICKS(ESP8266_RECONNECT_INTERVAL),
        pdFALSE,
        NULL,
        APP_ESP8266_ReconnectTimerCallback
    );
    
    if (!s_taskInfo.reconnectTimer) {
        APP_ESP8266_LOG("Failed to create reconnect timer");
        xTimerDelete(s_taskInfo.pingTimer, 0);
        s_taskInfo.pingTimer = NULL;
        return false;
    }
    
    // 创建健康检查定时器
    s_taskInfo.healthCheckTimer = xTimerCreate(
        "ESP8266_Health",
        pdMS_TO_TICKS(ESP8266_HEALTH_CHECK_INTERVAL),
        pdTRUE,
        NULL,
        APP_ESP8266_HealthCheckTimerCallback
    );
    
    if (!s_taskInfo.healthCheckTimer) {
        APP_ESP8266_LOG("Failed to create health check timer");
        xTimerDelete(s_taskInfo.pingTimer, 0);
        xTimerDelete(s_taskInfo.reconnectTimer, 0);
        s_taskInfo.pingTimer = NULL;
        s_taskInfo.reconnectTimer = NULL;
        return false;
    }
    
    return true;
}

/**
 * @brief 销毁定时器
 */
static void APP_ESP8266_DestroyTimers(void)
{
    if (s_taskInfo.pingTimer) {
        xTimerDelete(s_taskInfo.pingTimer, 0);
        s_taskInfo.pingTimer = NULL;
    }
    
    if (s_taskInfo.reconnectTimer) {
        xTimerDelete(s_taskInfo.reconnectTimer, 0);
        s_taskInfo.reconnectTimer = NULL;
    }
    
    if (s_taskInfo.healthCheckTimer) {
        xTimerDelete(s_taskInfo.healthCheckTimer, 0);
        s_taskInfo.healthCheckTimer = NULL;
    }
}

/**
 * @brief 设置应用状态
 */
static void APP_ESP8266_SetState(ESP8266_AppState_t newState)
{
    if (s_appControl.state != newState) {
        ESP8266_AppState_t oldState = s_appControl.state;
        s_appControl.lastState = oldState;
        s_appControl.state = newState;
        s_taskInfo.state = newState;
        s_appControl.stateChangeTime = APP_ESP8266_GetSystemTick();
        
        APP_ESP8266_LOG("State changed: %d -> %d", oldState, newState);
        
        // 调用状态变化回调
        if (s_stateCallback) {
            s_stateCallback(oldState, newState);
        }
    }
}

/**
 * @brief 处理上传队列
 */
static void APP_ESP8266_ProcessUploadQueue(void)
{
    ESP8266_UploadItem_t item;
    
    // 检查是否有待上传的数据
    if (xQueueReceive(s_taskInfo.uploadQueue, &item, 0) == pdTRUE) {
        // 检查网络连接状态
        if (!APP_ESP8266_IsOnline()) {
            // 网络未连接，重新放回队列
            if (item.retryCount < ESP8266_UPLOAD_RETRY_MAX) {
                item.retryCount++;
                xQueueSendToBack(s_taskInfo.uploadQueue, &item, 0);
            } else {
                // 超过重试次数，丢弃数据
                if (item.data) {
                    free(item.data);
                }
                s_statistics.failUploadCount++;
                APP_ESP8266_LOG("Upload item discarded due to max retries");
            }
            return;
        }
        
        // 处理上传项
        uint32_t startTime = APP_ESP8266_GetSystemTick();
        bool success = APP_ESP8266_ProcessUploadItem(&item);
        uint32_t uploadTime = APP_ESP8266_GetSystemTick() - startTime;
        
        // 更新统计信息
        APP_ESP8266_UpdateStatistics(success, uploadTime, item.dataLen);
        
        // 调用上传完成回调
        if (s_uploadCompleteCallback) {
            s_uploadCompleteCallback(&item, success);
        }
        
        // 释放数据内存
        if (item.data) {
            free(item.data);
        }
        
        if (!success && item.retryCount < ESP8266_UPLOAD_RETRY_MAX) {
            // 上传失败，重新放回队列
            item.retryCount++;
            item.data = NULL; // 避免重复释放
            xQueueSendToBack(s_taskInfo.uploadQueue, &item, 0);
        }
    }
}

/**
 * @brief 处理上传项
 */
static bool APP_ESP8266_ProcessUploadItem(const ESP8266_UploadItem_t* item)
{
    if (!item || !item->data) {
        return false;
    }
    
    APP_ESP8266_LOG("Processing upload item: %s (%d bytes)", item->topic, item->dataLen);
    
    // 构建MQTT消息
    MQTT_Message_t message = {0};
    strncpy(message.topic, item->topic, sizeof(message.topic) - 1);
    message.payload = item->data;
    message.payloadLen = item->dataLen;
    message.qos = item->qos;
    message.retain = item->isRetain;
    
    // 发布MQTT消息
    if (!BSP_ESP8266_PublishMQTT(&message)) {
        APP_ESP8266_LOG("Failed to publish MQTT message");
        return false;
    }
    
    APP_ESP8266_LOG("Upload item processed successfully");
    return true;
}

/**
 * @brief 处理状态转换
 */
static void APP_ESP8266_HandleStateTransition(void)
{
    switch (s_appControl.state) {
        case ESP8266_APP_STATE_INIT:
            // 初始化状态，检查是否可以进入就绪状态
            if (BSP_ESP8266_IsReady()) {
                APP_ESP8266_SetState(ESP8266_APP_STATE_READY);
            }
            break;
            
        case ESP8266_APP_STATE_READY:
            // 就绪状态，检查是否有激活的配置文件
            if (s_configManager.hasActiveProfile) {
                const ESP8266_ConfigProfile_t* profile = APP_ESP8266_GetActiveConfigProfile();
                if (profile && profile->wifiConfig.autoConnect) {
                    // 自动连接WiFi
                    APP_ESP8266_ConnectWiFi(profile->wifiConfig.ssid, 
                                           profile->wifiConfig.password, 
                                           profile->strategy);
                }
            }
            break;
            
        case ESP8266_APP_STATE_CONNECTING:
            // 连接状态，检查连接结果
            if (BSP_ESP8266_GetConnectionStatus() == ESP8266_CONNECTED) {
                APP_ESP8266_SetState(ESP8266_APP_STATE_CONNECTED);
                // 自动连接MQTT
                APP_ESP8266_ConnectMQTT();
            } else if (BSP_ESP8266_GetConnectionStatus() == ESP8266_DISCONNECTED) {
                APP_ESP8266_SetState(ESP8266_APP_STATE_ERROR);
            }
            break;
            
        case ESP8266_APP_STATE_CONNECTED:
            // 已连接状态，检查连接是否断开
            if (BSP_ESP8266_GetConnectionStatus() != ESP8266_CONNECTED) {
                APP_ESP8266_SetState(ESP8266_APP_STATE_OFFLINE);
            }
            break;
            
        case ESP8266_APP_STATE_ERROR:
            // 错误状态，如果启用自动重连，尝试重连
            if (s_appControl.autoReconnect) {
                uint32_t currentTime = APP_ESP8266_GetSystemTick();
                if ((currentTime - s_appControl.stateChangeTime) > ESP8266_RECONNECT_INTERVAL) {
                    APP_ESP8266_Reconnect();
                }
            }
            break;
            
        case ESP8266_APP_STATE_OFFLINE:
            // 离线状态，如果启用自动重连，尝试重连
            if (s_appControl.autoReconnect) {
                if (!xTimerIsTimerActive(s_taskInfo.reconnectTimer)) {
                    xTimerStart(s_taskInfo.reconnectTimer, 0);
                }
            }
            break;
            
        default:
            break;
    }
}

/**
 * @brief 更新网络监控
 */
static void APP_ESP8266_UpdateNetworkMonitor(void)
{
    // 更新在线状态
    bool wasOnline = s_networkMonitor.isOnline;
    s_networkMonitor.isOnline = APP_ESP8266_IsOnline();
    
    uint32_t currentTime = APP_ESP8266_GetSystemTick();
    
    if (s_networkMonitor.isOnline) {
        if (!wasOnline) {
            // 从离线变为在线
            s_networkMonitor.offlineTime += (currentTime - s_networkMonitor.lastPingTime);
        }
        s_networkMonitor.onlineTime += (currentTime - s_networkMonitor.lastPingTime);
    } else {
        if (wasOnline) {
            // 从在线变为离线
            s_networkMonitor.onlineTime += (currentTime - s_networkMonitor.lastPingTime);
        }
        s_networkMonitor.offlineTime += (currentTime - s_networkMonitor.lastPingTime);
    }
    
    s_networkMonitor.lastPingTime = currentTime;
    
    // 如果网络状态发生变化，调用回调函数
    if (wasOnline != s_networkMonitor.isOnline && s_networkStatusCallback) {
        s_networkStatusCallback(s_networkMonitor.isOnline, &s_networkMonitor);
    }
}

/**
 * @brief 检查网络健康状态
 */
static void APP_ESP8266_CheckNetworkHealth(void)
{
    // 检查是否长时间无活动
    uint32_t currentTime = APP_ESP8266_GetSystemTick();
    uint32_t inactiveTime = currentTime - s_taskInfo.lastActivityTime;
    
    if (inactiveTime > (ESP8266_HEALTH_CHECK_INTERVAL * 2)) {
        APP_ESP8266_LOG("Network health check: long inactive time detected");
        
        // 如果启用自动重连，尝试重连
        if (s_appControl.autoReconnect && APP_ESP8266_IsOnline()) {
            APP_ESP8266_Reconnect();
        }
    }
}

/**
 * @brief 验证上传项
 */
static bool APP_ESP8266_ValidateUploadItem(const ESP8266_UploadItem_t* item)
{
    if (!item) {
        return false;
    }
    
    if (!item->data || item->dataLen == 0) {
        APP_ESP8266_LOG("Invalid upload item: no data");
        return false;
    }
    
    if (strlen(item->topic) == 0) {
        APP_ESP8266_LOG("Invalid upload item: no topic");
        return false;
    }
    
    if (item->qos > 2) {
        APP_ESP8266_LOG("Invalid upload item: invalid QoS");
        return false;
    }
    
    return true;
}

/**
 * @brief 获取上传优先级值
 */
static uint8_t APP_ESP8266_GetUploadPriorityValue(ESP8266_Priority_t priority)
{
    switch (priority) {
        case ESP8266_PRIORITY_LOW:      return 1;
        case ESP8266_PRIORITY_NORMAL:   return 2;
        case ESP8266_PRIORITY_HIGH:     return 3;
        case ESP8266_PRIORITY_URGENT:   return 4;
        default:                        return 2;
    }
}

/**
 * @brief 添加到上传队列
 */
static bool APP_ESP8266_AddToUploadQueue(const ESP8266_UploadItem_t* item)
{
    if (!item || !s_taskInfo.uploadQueue) {
        return false;
    }
    
    // 检查队列是否已满
    if (uxQueueSpacesAvailable(s_taskInfo.uploadQueue) == 0) {
        APP_ESP8266_LOG("Upload queue is full");
        s_statistics.queueOverflowCount++;
        
        // 如果是高优先级或紧急优先级，尝试移除低优先级项
        if (item->priority >= ESP8266_PRIORITY_HIGH) {
            ESP8266_UploadItem_t tempItem;
            bool foundLowPriority = false;
            
            // 查找低优先级项并移除
            for (int i = 0; i < ESP8266_UPLOAD_QUEUE_SIZE; i++) {
                if (xQueueReceive(s_taskInfo.uploadQueue, &tempItem, 0) == pdTRUE) {
                    if (tempItem.priority < ESP8266_PRIORITY_HIGH && !foundLowPriority) {
                        // 找到低优先级项，丢弃它
                        if (tempItem.data) {
                            free(tempItem.data);
                        }
                        foundLowPriority = true;
                        APP_ESP8266_LOG("Removed low priority item to make space");
                    } else {
                        // 重新放回队列
                        xQueueSendToBack(s_taskInfo.uploadQueue, &tempItem, 0);
                    }
                } else {
                    break;
                }
            }
            
            if (!foundLowPriority) {
                return false;
            }
        } else {
            return false;
        }
    }
    
    // 添加到队列
    if (xQueueSend(s_taskInfo.uploadQueue, item, 0) != pdTRUE) {
        APP_ESP8266_LOG("Failed to add item to upload queue");
        return false;
    }
    
    return true;
}

/**
 * @brief 根据类型获取主题
 */
static const char* APP_ESP8266_GetTopicByType(ESP8266_UploadType_t type)
{
    switch (type) {
        case ESP8266_UPLOAD_TYPE_SENSOR:    return TOPIC_SENSOR_DATA;
        case ESP8266_UPLOAD_TYPE_ALARM:     return TOPIC_ALARM_DATA;
        case ESP8266_UPLOAD_TYPE_STATUS:    return TOPIC_STATUS_DATA;
        case ESP8266_UPLOAD_TYPE_LOG:       return TOPIC_LOG_DATA;
        case ESP8266_UPLOAD_TYPE_CONFIG:    return TOPIC_CONFIG_DATA;
        default:                            return TOPIC_SENSOR_DATA;
    }
}

/**
 * @brief 初始化默认配置
 */
static void APP_ESP8266_InitializeDefaultConfig(void)
{
    // 创建默认配置文件
    WiFi_Config_t wifiConfig = {0};
    strncpy(wifiConfig.ssid, DEFAULT_WIFI_SSID, sizeof(wifiConfig.ssid) - 1);
    strncpy(wifiConfig.password, DEFAULT_WIFI_PASSWORD, sizeof(wifiConfig.password) - 1);
    wifiConfig.mode = ESP8266_MODE_STATION;
    wifiConfig.autoConnect = true;
    
    MQTT_Config_t mqttConfig = {0};
    strncpy(mqttConfig.server, DEFAULT_MQTT_SERVER, sizeof(mqttConfig.server) - 1);
    mqttConfig.port = DEFAULT_MQTT_PORT;
    strncpy(mqttConfig.clientId, DEFAULT_MQTT_CLIENT_ID, sizeof(mqttConfig.clientId) - 1);
    strncpy(mqttConfig.username, DEFAULT_MQTT_USERNAME, sizeof(mqttConfig.username) - 1);
    strncpy(mqttConfig.password, DEFAULT_MQTT_PASSWORD, sizeof(mqttConfig.password) - 1);
    mqttConfig.keepAlive = 60;
    mqttConfig.cleanSession = true;
    
    // 创建默认配置文件
    APP_ESP8266_CreateConfigProfile("Default", "Default configuration", 
                                   &wifiConfig, &mqttConfig, 
                                   ESP8266_CONNECT_STRATEGY_AUTO);
    
    // 激活默认配置文件
    APP_ESP8266_ActivateConfigProfile("Default");
}

/**
 * @brief 验证配置文件
 */
static bool APP_ESP8266_ValidateConfigProfile(const ESP8266_ConfigProfile_t* profile)
{
    if (!profile) {
        return false;
    }
    
    if (strlen(profile->name) == 0) {
        return false;
    }
    
    if (strlen(profile->wifiConfig.ssid) == 0) {
        return false;
    }
    
    if (strlen(profile->mqttConfig.server) == 0) {
        return false;
    }
    
    if (profile->mqttConfig.port == 0) {
        return false;
    }
    
    return true;
}

/**
 * @brief 查找配置文件
 */
static int8_t APP_ESP8266_FindConfigProfile(const char* name)
{
    if (!name) {
        return -1;
    }
    
    for (uint8_t i = 0; i < s_configManager.profileCount; i++) {
        if (strcmp(s_configManager.profiles[i].name, name) == 0) {
            return i;
        }
    }
    
    return -1;
}

/**
 * @brief 更新配置文件统计
 */
static void APP_ESP8266_UpdateConfigProfileStats(ESP8266_ConfigProfile_t* profile)
{
    if (!profile) {
        return;
    }
    
    profile->lastUseTime = APP_ESP8266_GetSystemTick();
    profile->useCount++;
}

/**
 * @brief 获取系统时钟
 */
static uint32_t APP_ESP8266_GetSystemTick(void)
{
    return xTaskGetTickCount();
}

/**
 * @brief 延时函数
 */
static void APP_ESP8266_DelayMs(uint32_t ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
}

/* 定时器回调函数实现 */

/**
 * @brief Ping定时器回调函数
 */
static void APP_ESP8266_PingTimerCallback(TimerHandle_t xTimer)
{
    (void)xTimer;
    
    if (!s_appControl.enableMonitor || !APP_ESP8266_IsOnline()) {
        return;
    }
    
    // 执行Ping测试
    uint32_t startTime = APP_ESP8266_GetSystemTick();
    bool pingResult = APP_ESP8266_PingHost("8.8.8.8");
    uint32_t pingTime = APP_ESP8266_GetSystemTick() - startTime;
    
    // 更新Ping统计
    s_networkMonitor.pingCount++;
    if (pingResult) {
        s_networkMonitor.pingSuccessCount++;
        
        // 更新Ping时间统计
        if (pingTime < s_networkMonitor.minPingTime) {
            s_networkMonitor.minPingTime = pingTime;
        }
        if (pingTime > s_networkMonitor.maxPingTime) {
            s_networkMonitor.maxPingTime = pingTime;
        }
        
        // 计算平均Ping时间
        s_networkMonitor.avgPingTime = 
            (s_networkMonitor.avgPingTime * (s_networkMonitor.pingSuccessCount - 1) + pingTime) / 
            s_networkMonitor.pingSuccessCount;
    } else {
        s_networkMonitor.pingFailCount++;
    }
    
    s_networkMonitor.lastPingTime = APP_ESP8266_GetSystemTick();
}

/**
 * @brief 重连定时器回调函数
 */
static void APP_ESP8266_ReconnectTimerCallback(TimerHandle_t xTimer)
{
    (void)xTimer;
    
    if (s_appControl.autoReconnect && !APP_ESP8266_IsOnline()) {
        APP_ESP8266_LOG("Auto reconnect triggered");
        APP_ESP8266_Reconnect();
    }
}

/**
 * @brief 健康检查定时器回调函数
 */
static void APP_ESP8266_HealthCheckTimerCallback(TimerHandle_t xTimer)
{
    (void)xTimer;
    
    APP_ESP8266_CheckNetworkHealth();
}

/* 配置文件管理函数实现 */

/**
 * @brief 创建配置文件
 */
bool APP_ESP8266_CreateConfigProfile(const char* name, const char* description,
                                    const WiFi_Config_t* wifiConfig, const MQTT_Config_t* mqttConfig,
                                    ESP8266_ConnectStrategy_t strategy)
{
    if (!name || !wifiConfig || !mqttConfig) {
        return false;
    }
    
    if (s_configManager.profileCount >= ESP8266_CONFIG_MAX_PROFILES) {
        APP_ESP8266_LOG("Maximum number of config profiles reached");
        return false;
    }
    
    // 检查是否已存在同名配置文件
    if (APP_ESP8266_FindConfigProfile(name) >= 0) {
        APP_ESP8266_LOG("Config profile already exists: %s", name);
        return false;
    }
    
    // 创建新配置文件
    ESP8266_ConfigProfile_t* profile = &s_configManager.profiles[s_configManager.profileCount];
    memset(profile, 0, sizeof(ESP8266_ConfigProfile_t));
    
    strncpy(profile->name, name, sizeof(profile->name) - 1);
    if (description) {
        strncpy(profile->description, description, sizeof(profile->description) - 1);
    }
    
    memcpy(&profile->wifiConfig, wifiConfig, sizeof(WiFi_Config_t));
    memcpy(&profile->mqttConfig, mqttConfig, sizeof(MQTT_Config_t));
    profile->strategy = strategy;
    profile->isActive = false;
    profile->createTime = APP_ESP8266_GetSystemTick();
    profile->lastUseTime = 0;
    profile->useCount = 0;
    
    // 验证配置文