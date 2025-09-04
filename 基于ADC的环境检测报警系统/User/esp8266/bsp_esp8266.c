/**
 * @file    bsp_esp8266.c
 * @brief   ESP8266 WiFi模块驱动 - 基于SPI接口的通信驱动实现
 * @author  环境检测报警系统开发团队
 * @date    2025-01-15
 * @version v1.0.0
 */

/* 包含文件 */
#include "bsp_esp8266.h"
#include "../freertos/freertos_core.h"
#include <stdio.h>
#include <stdlib.h>

/* 私有宏定义 */
#define ESP8266_MAGIC_NUMBER    0xE866      // 魔数，用于数据校验
#define ESP8266_SPI_DUMMY_BYTE  0xFF        // SPI虚拟字节
#define ESP8266_MAX_CMD_LEN     128         // 最大命令长度
#define ESP8266_MAX_RESP_LEN    256         // 最大响应长度

// AT命令字符串定义
#define AT_CMD_TEST             "AT\r\n"
#define AT_CMD_RESET            "AT+RST\r\n"
#define AT_CMD_VERSION          "AT+GMR\r\n"
#define AT_CMD_WIFI_MODE        "AT+CWMODE=%d\r\n"
#define AT_CMD_WIFI_CONNECT     "AT+CWJAP=\"%s\",\"%s\"\r\n"
#define AT_CMD_WIFI_DISCONNECT  "AT+CWQAP\r\n"
#define AT_CMD_GET_IP           "AT+CIFSR\r\n"
#define AT_CMD_TCP_CONNECT      "AT+CIPSTART=\"TCP\",\"%s\",%d\r\n"
#define AT_CMD_SEND_DATA        "AT+CIPSEND=%d\r\n"
#define AT_CMD_CLOSE_CONN       "AT+CIPCLOSE\r\n"
#define AT_CMD_MUX_MODE         "AT+CIPMUX=%d\r\n"
#define AT_CMD_SERVER_CONFIG    "AT+CIPSERVER=%d,%d\r\n"

// 响应字符串定义
#define AT_RESP_OK              "OK"
#define AT_RESP_ERROR           "ERROR"
#define AT_RESP_FAIL            "FAIL"
#define AT_RESP_READY           "ready"
#define AT_RESP_WIFI_CONNECTED  "WIFI CONNECTED"
#define AT_RESP_WIFI_GOT_IP     "WIFI GOT IP"
#define AT_RESP_WIFI_DISCONNECT "WIFI DISCONNECT"
#define AT_RESP_CONNECT         "CONNECT"
#define AT_RESP_CLOSED          "CLOSED"
#define AT_RESP_SEND_OK         "SEND OK"

/* 私有类型定义 */
typedef struct {
    uint8_t txBuffer[ESP8266_TX_BUFFER_SIZE];   // 发送缓冲区
    uint8_t rxBuffer[ESP8266_RX_BUFFER_SIZE];   // 接收缓冲区
    uint16_t txHead;                            // 发送缓冲区头指针
    uint16_t txTail;                            // 发送缓冲区尾指针
    uint16_t rxHead;                            // 接收缓冲区头指针
    uint16_t rxTail;                            // 接收缓冲区尾指针
    uint16_t txCount;                           // 发送缓冲区数据量
    uint16_t rxCount;                           // 接收缓冲区数据量
} ESP8266_Buffer_t;

typedef struct {
    bool isInitialized;                         // 初始化标志
    bool isEnabled;                             // 使能标志
    uint32_t lastCommandTime;                   // 最后命令时间
    uint32_t lastHeartbeatTime;                 // 最后心跳时间
    uint8_t retryCount;                         // 重试计数
    ESP8266_Command_t lastCommand;              // 最后发送的命令
} ESP8266_Control_t;

/* 私有变量 */
static ESP8266_Buffer_t s_esp8266Buffer = {0};
static ESP8266_Control_t s_esp8266Control = {0};
static char s_cmdBuffer[ESP8266_CMD_BUFFER_SIZE] = {0};
static char s_respBuffer[ESP8266_RESP_BUFFER_SIZE] = {0};

// 回调函数指针
static ESP8266_StatusCallback_t s_statusCallback = NULL;
static ESP8266_DataCallback_t s_dataCallback = NULL;
static ESP8266_ErrorCallback_t s_errorCallback = NULL;
static MQTT_MessageCallback_t s_mqttMessageCallback = NULL;
static MQTT_StatusCallback_t s_mqttStatusCallback = NULL;

/* 全局变量定义 */
ESP8266_StatusInfo_t g_esp8266Status = {0};
ESP8266_Statistics_t g_esp8266Statistics = {0};
WiFi_Config_t g_wifiConfig = {0};
MQTT_Config_t g_mqttConfig = {0};

/* 私有函数声明 */
static void InitGPIO(void);
static void InitSPI(void);
static void DeInitGPIO(void);
static void DeInitSPI(void);
static void SetCSPin(bool state);
static void SetRSTPin(bool state);
static void SetENPin(bool state);
static bool GetReadyPin(void);
static uint8_t SPITransferByte(uint8_t data);
static bool SPITransferBuffer(const uint8_t* txData, uint8_t* rxData, uint16_t len);
static bool SendATCommand(const char* cmd, char* response, uint16_t responseSize, uint32_t timeout);
static bool WaitForResponse(const char* expectedResp, char* response, uint16_t responseSize, uint32_t timeout);
static bool ParseIPAddress(const char* response, char* ip);
static bool ParseWiFiStatus(const char* response, ESP8266_StatusInfo_t* status);
static void UpdateStatistics(bool isTx, uint16_t bytes, bool isError);
static void ProcessReceivedData(const uint8_t* data, uint16_t len);
static void ProcessMQTTMessage(const uint8_t* data, uint16_t len);
static bool BuildMQTTConnectPacket(uint8_t* buffer, uint16_t* len);
static bool BuildMQTTPublishPacket(const char* topic, const uint8_t* payload, 
                                  uint16_t payloadLen, uint8_t qos, bool retain, 
                                  uint8_t* buffer, uint16_t* len);
static bool BuildMQTTSubscribePacket(const char* topic, uint8_t qos, uint8_t* buffer, uint16_t* len);
static void DelayMs(uint32_t ms);
static uint32_t GetSystemTick(void);

/* 公共函数实现 */

/**
 * @brief 初始化ESP8266模块
 */
bool BSP_ESP8266_Init(void)
{
    if (s_esp8266Control.isInitialized) {
        return true;
    }
    
    // 初始化GPIO
    InitGPIO();
    
    // 初始化SPI
    InitSPI();
    
    // 初始化缓冲区
    memset(&s_esp8266Buffer, 0, sizeof(s_esp8266Buffer));
    
    // 初始化控制结构
    memset(&s_esp8266Control, 0, sizeof(s_esp8266Control));
    
    // 初始化状态和统计信息
    memset(&g_esp8266Status, 0, sizeof(g_esp8266Status));
    memset(&g_esp8266Statistics, 0, sizeof(g_esp8266Statistics));
    
    // 禁用模块
    BSP_ESP8266_Disable();
    DelayMs(100);
    
    // 启用模块
    BSP_ESP8266_Enable();
    DelayMs(ESP8266_INIT_DELAY);
    
    // 复位模块
    if (!BSP_ESP8266_Reset()) {
        return false;
    }
    
    // 测试AT命令
    if (!BSP_ESP8266_SendCommand(ESP8266_CMD_AT, NULL, s_respBuffer, 
                                sizeof(s_respBuffer), ESP8266_CMD_TIMEOUT)) {
        return false;
    }
    
    // 设置WiFi模式为Station模式
    snprintf(s_cmdBuffer, sizeof(s_cmdBuffer), "%d", ESP8266_MODE_STATION);
    if (!BSP_ESP8266_SendCommand(ESP8266_CMD_CWMODE, s_cmdBuffer, s_respBuffer, 
                                sizeof(s_respBuffer), ESP8266_CMD_TIMEOUT)) {
        return false;
    }
    
    s_esp8266Control.isInitialized = true;
    g_esp8266Status.wifiStatus = ESP8266_STATUS_IDLE;
    g_esp8266Status.mqttStatus = MQTT_STATUS_DISCONNECTED;
    
    return true;
}

/**
 * @brief 去初始化ESP8266模块
 */
void BSP_ESP8266_DeInit(void)
{
    if (!s_esp8266Control.isInitialized) {
        return;
    }
    
    // 断开所有连接
    BSP_ESP8266_DisconnectMQTT();
    BSP_ESP8266_DisconnectWiFi();
    
    // 禁用模块
    BSP_ESP8266_Disable();
    
    // 去初始化SPI和GPIO
    DeInitSPI();
    DeInitGPIO();
    
    // 清除状态
    s_esp8266Control.isInitialized = false;
    s_esp8266Control.isEnabled = false;
}

/**
 * @brief 复位ESP8266模块
 */
bool BSP_ESP8266_Reset(void)
{
    // 硬件复位
    SetRSTPin(false);
    DelayMs(100);
    SetRSTPin(true);
    DelayMs(ESP8266_RESET_DELAY);
    
    // 等待模块就绪
    uint32_t startTime = GetSystemTick();
    while ((GetSystemTick() - startTime) < ESP8266_INIT_DELAY) {
        if (GetReadyPin()) {
            break;
        }
        DelayMs(10);
    }
    
    // 软件复位
    bool result = BSP_ESP8266_SendCommand(ESP8266_CMD_RST, NULL, s_respBuffer, 
                                         sizeof(s_respBuffer), ESP8266_CMD_TIMEOUT);
    
    if (result) {
        DelayMs(ESP8266_INIT_DELAY);
        g_esp8266Statistics.lastResetTime = GetSystemTick();
    }
    
    return result;
}

/**
 * @brief 启用ESP8266模块
 */
void BSP_ESP8266_Enable(void)
{
    SetENPin(true);
    s_esp8266Control.isEnabled = true;
    DelayMs(100);
}

/**
 * @brief 禁用ESP8266模块
 */
void BSP_ESP8266_Disable(void)
{
    SetENPin(false);
    s_esp8266Control.isEnabled = false;
    DelayMs(100);
}

/**
 * @brief 检查ESP8266模块就绪状态
 */
bool BSP_ESP8266_IsReady(void)
{
    return (s_esp8266Control.isEnabled && GetReadyPin());
}

/**
 * @brief 发送AT命令
 */
bool BSP_ESP8266_SendCommand(ESP8266_Command_t command, const char* params, 
                            char* response, uint16_t responseSize, uint32_t timeout)
{
    if (!s_esp8266Control.isInitialized || !s_esp8266Control.isEnabled) {
        return false;
    }
    
    const char* cmdTemplate = NULL;
    
    // 根据命令类型选择命令模板
    switch (command) {
        case ESP8266_CMD_AT:
            cmdTemplate = AT_CMD_TEST;
            break;
        case ESP8266_CMD_RST:
            cmdTemplate = AT_CMD_RESET;
            break;
        case ESP8266_CMD_GMR:
            cmdTemplate = AT_CMD_VERSION;
            break;
        case ESP8266_CMD_CWMODE:
            cmdTemplate = AT_CMD_WIFI_MODE;
            break;
        case ESP8266_CMD_CWJAP:
            cmdTemplate = AT_CMD_WIFI_CONNECT;
            break;
        case ESP8266_CMD_CWQAP:
            cmdTemplate = AT_CMD_WIFI_DISCONNECT;
            break;
        case ESP8266_CMD_CIFSR:
            cmdTemplate = AT_CMD_GET_IP;
            break;
        case ESP8266_CMD_CIPSTART:
            cmdTemplate = AT_CMD_TCP_CONNECT;
            break;
        case ESP8266_CMD_CIPSEND:
            cmdTemplate = AT_CMD_SEND_DATA;
            break;
        case ESP8266_CMD_CIPCLOSE:
            cmdTemplate = AT_CMD_CLOSE_CONN;
            break;
        case ESP8266_CMD_CIPMUX:
            cmdTemplate = AT_CMD_MUX_MODE;
            break;
        case ESP8266_CMD_CIPSERVER:
            cmdTemplate = AT_CMD_SERVER_CONFIG;
            break;
        default:
            return false;
    }
    
    // 构建完整命令
    if (params) {
        snprintf(s_cmdBuffer, sizeof(s_cmdBuffer), cmdTemplate, params);
    } else {
        strncpy(s_cmdBuffer, cmdTemplate, sizeof(s_cmdBuffer) - 1);
        s_cmdBuffer[sizeof(s_cmdBuffer) - 1] = '\0';
    }
    
    // 发送命令
    bool result = SendATCommand(s_cmdBuffer, response, responseSize, timeout);
    
    // 更新统计信息
    UpdateStatistics(true, strlen(s_cmdBuffer), !result);
    
    // 记录最后命令
    s_esp8266Control.lastCommand = command;
    s_esp8266Control.lastCommandTime = GetSystemTick();
    
    return result;
}

/**
 * @brief 发送自定义AT命令
 */
bool BSP_ESP8266_SendCustomCommand(const char* cmdStr, char* response, 
                                  uint16_t responseSize, uint32_t timeout)
{
    if (!cmdStr || !s_esp8266Control.isInitialized) {
        return false;
    }
    
    bool result = SendATCommand(cmdStr, response, responseSize, timeout);
    
    // 更新统计信息
    UpdateStatistics(true, strlen(cmdStr), !result);
    
    return result;
}

/**
 * @brief 配置WiFi参数
 */
bool BSP_ESP8266_ConfigWiFi(const WiFi_Config_t* config)
{
    if (!config || !s_esp8266Control.isInitialized) {
        return false;
    }
    
    // 保存配置
    g_wifiConfig = *config;
    
    // 设置WiFi模式
    snprintf(s_cmdBuffer, sizeof(s_cmdBuffer), "%d", config->mode);
    if (!BSP_ESP8266_SendCommand(ESP8266_CMD_CWMODE, s_cmdBuffer, s_respBuffer, 
                                sizeof(s_respBuffer), ESP8266_CMD_TIMEOUT)) {
        return false;
    }
    
    return true;
}

/**
 * @brief 连接WiFi网络
 */
bool BSP_ESP8266_ConnectWiFi(const char* ssid, const char* password)
{
    if (!ssid || !password || !s_esp8266Control.isInitialized) {
        return false;
    }
    
    g_esp8266Status.wifiStatus = ESP8266_STATUS_CONNECTING;
    
    // 构建连接命令参数
    snprintf(s_cmdBuffer, sizeof(s_cmdBuffer), "\"%s\",\"%s\"", ssid, password);
    
    // 发送连接命令
    bool result = BSP_ESP8266_SendCommand(ESP8266_CMD_CWJAP, s_cmdBuffer, s_respBuffer, 
                                         sizeof(s_respBuffer), ESP8266_CONNECT_TIMEOUT);
    
    if (result) {
        g_esp8266Status.wifiStatus = ESP8266_STATUS_CONNECTED;
        g_esp8266Status.connectTime = GetSystemTick();
        g_esp8266Statistics.connectCount++;
        
        // 获取IP地址信息
        BSP_ESP8266_GetIPInfo(g_esp8266Status.localIP, 
                             g_esp8266Status.gatewayIP, 
                             g_esp8266Status.netmask);
        
        // 保存WiFi配置
        strncpy(g_wifiConfig.ssid, ssid, sizeof(g_wifiConfig.ssid) - 1);
        strncpy(g_wifiConfig.password, password, sizeof(g_wifiConfig.password) - 1);
    } else {
        g_esp8266Status.wifiStatus = ESP8266_STATUS_ERROR;
        g_esp8266Status.errorCount++;
    }
    
    // 调用状态回调
    if (s_statusCallback) {
        s_statusCallback(g_esp8266Status);
    }
    
    return result;
}

/**
 * @brief 断开WiFi连接
 */
bool BSP_ESP8266_DisconnectWiFi(void)
{
    if (!s_esp8266Control.isInitialized) {
        return false;
    }
    
    bool result = BSP_ESP8266_SendCommand(ESP8266_CMD_CWQAP, NULL, s_respBuffer, 
                                         sizeof(s_respBuffer), ESP8266_CMD_TIMEOUT);
    
    if (result) {
        g_esp8266Status.wifiStatus = ESP8266_STATUS_DISCONNECTED;
        g_esp8266Statistics.disconnectCount++;
        
        // 清除IP地址信息
        memset(g_esp8266Status.localIP, 0, sizeof(g_esp8266Status.localIP));
        memset(g_esp8266Status.gatewayIP, 0, sizeof(g_esp8266Status.gatewayIP));
        memset(g_esp8266Status.netmask, 0, sizeof(g_esp8266Status.netmask));
    }
    
    // 调用状态回调
    if (s_statusCallback) {
        s_statusCallback(g_esp8266Status);
    }
    
    return result;
}

/**
 * @brief 获取WiFi连接状态
 */
ESP8266_Status_t BSP_ESP8266_GetWiFiStatus(void)
{
    return g_esp8266Status.wifiStatus;
}

/**
 * @brief 获取IP地址信息
 */
bool BSP_ESP8266_GetIPInfo(char* localIP, char* gateway, char* netmask)
{
    if (!localIP || !gateway || !netmask || !s_esp8266Control.isInitialized) {
        return false;
    }
    
    bool result = BSP_ESP8266_SendCommand(ESP8266_CMD_CIFSR, NULL, s_respBuffer, 
                                         sizeof(s_respBuffer), ESP8266_CMD_TIMEOUT);
    
    if (result) {
        // 解析IP地址信息
        // 这里需要根据ESP8266的实际响应格式来解析
        // 简化实现，实际应用中需要更复杂的解析逻辑
        ParseIPAddress(s_respBuffer, localIP);
        strcpy(gateway, "192.168.1.1");  // 默认网关
        strcpy(netmask, "255.255.255.0"); // 默认子网掩码
    }
    
    return result;
}

/**
 * @brief 获取信号强度
 */
int8_t BSP_ESP8266_GetRSSI(void)
{
    // 这里可以实现获取信号强度的逻辑
    // 简化实现，返回模拟值
    return g_esp8266Status.rssi;
}

/**
 * @brief 配置MQTT参数
 */
bool BSP_ESP8266_ConfigMQTT(const MQTT_Config_t* config)
{
    if (!config || !s_esp8266Control.isInitialized) {
        return false;
    }
    
    // 保存MQTT配置
    g_mqttConfig = *config;
    
    return true;
}

/**
 * @brief 连接MQTT服务器
 */
bool BSP_ESP8266_ConnectMQTT(void)
{
    if (!s_esp8266Control.isInitialized || 
        g_esp8266Status.wifiStatus != ESP8266_STATUS_CONNECTED) {
        return false;
    }
    
    g_esp8266Status.mqttStatus = MQTT_STATUS_CONNECTING;
    
    // 建立TCP连接到MQTT服务器
    snprintf(s_cmdBuffer, sizeof(s_cmdBuffer), "\"%s\",%d", 
             g_mqttConfig.server, g_mqttConfig.port);
    
    bool result = BSP_ESP8266_SendCommand(ESP8266_CMD_CIPSTART, s_cmdBuffer, s_respBuffer, 
                                         sizeof(s_respBuffer), ESP8266_CONNECT_TIMEOUT);
    
    if (result) {
        // 构建MQTT连接包
        uint8_t mqttPacket[256];
        uint16_t packetLen = 0;
        
        if (BuildMQTTConnectPacket(mqttPacket, &packetLen)) {
            // 发送MQTT连接包
            snprintf(s_cmdBuffer, sizeof(s_cmdBuffer), "%d", packetLen);
            if (BSP_ESP8266_SendCommand(ESP8266_CMD_CIPSEND, s_cmdBuffer, s_respBuffer, 
                                       sizeof(s_respBuffer), ESP8266_CMD_TIMEOUT)) {
                // 发送数据
                if (SPITransferBuffer(mqttPacket, NULL, packetLen)) {
                    g_esp8266Status.mqttStatus = MQTT_STATUS_CONNECTED;
                    result = true;
                } else {
                    result = false;
                }
            } else {
                result = false;
            }
        } else {
            result = false;
        }
    }
    
    if (!result) {
        g_esp8266Status.mqttStatus = MQTT_STATUS_ERROR;
    }
    
    // 调用MQTT状态回调
    if (s_mqttStatusCallback) {
        s_mqttStatusCallback(g_esp8266Status.mqttStatus);
    }
    
    return result;
}

/**
 * @brief 断开MQTT连接
 */
bool BSP_ESP8266_DisconnectMQTT(void)
{
    if (!s_esp8266Control.isInitialized) {
        return false;
    }
    
    bool result = BSP_ESP8266_SendCommand(ESP8266_CMD_CIPCLOSE, NULL, s_respBuffer, 
                                         sizeof(s_respBuffer), ESP8266_CMD_TIMEOUT);
    
    if (result) {
        g_esp8266Status.mqttStatus = MQTT_STATUS_DISCONNECTED;
    }
    
    // 调用MQTT状态回调
    if (s_mqttStatusCallback) {
        s_mqttStatusCallback(g_esp8266Status.mqttStatus);
    }
    
    return result;
}

/**
 * @brief 发布MQTT消息
 */
bool BSP_ESP8266_PublishMQTT(const char* topic, const uint8_t* payload, 
                            uint16_t payloadLen, uint8_t qos, bool retain)
{
    if (!topic || !payload || payloadLen == 0 || 
        !s_esp8266Control.isInitialized || 
        g_esp8266Status.mqttStatus != MQTT_STATUS_CONNECTED) {
        return false;
    }
    
    g_esp8266Status.mqttStatus = MQTT_STATUS_PUBLISHING;
    
    // 构建MQTT发布包
    uint8_t mqttPacket[512];
    uint16_t packetLen = 0;
    
    bool result = BuildMQTTPublishPacket(topic, payload, payloadLen, qos, retain, 
                                        mqttPacket, &packetLen);
    
    if (result) {
        // 发送数据长度
        snprintf(s_cmdBuffer, sizeof(s_cmdBuffer), "%d", packetLen);
        if (BSP_ESP8266_SendCommand(ESP8266_CMD_CIPSEND, s_cmdBuffer, s_respBuffer, 
                                   sizeof(s_respBuffer), ESP8266_CMD_TIMEOUT)) {
            // 发送MQTT包
            result = SPITransferBuffer(mqttPacket, NULL, packetLen);
            
            if (result) {
                g_esp8266Status.txCount++;
                g_esp8266Statistics.totalTxPackets++;
                g_esp8266Statistics.totalTxBytes += packetLen;
            }
        } else {
            result = false;
        }
    }
    
    g_esp8266Status.mqttStatus = MQTT_STATUS_CONNECTED;
    
    // 更新统计信息
    UpdateStatistics(true, packetLen, !result);
    
    return result;
}

/**
 * @brief 订阅MQTT主题
 */
bool BSP_ESP8266_SubscribeMQTT(const char* topic, uint8_t qos)
{
    if (!topic || !s_esp8266Control.isInitialized || 
        g_esp8266Status.mqttStatus != MQTT_STATUS_CONNECTED) {
        return false;
    }
    
    g_esp8266Status.mqttStatus = MQTT_STATUS_SUBSCRIBING;
    
    // 构建MQTT订阅包
    uint8_t mqttPacket[256];
    uint16_t packetLen = 0;
    
    bool result = BuildMQTTSubscribePacket(topic, qos, mqttPacket, &packetLen);
    
    if (result) {
        // 发送数据长度
        snprintf(s_cmdBuffer, sizeof(s_cmdBuffer), "%d", packetLen);
        if (BSP_ESP8266_SendCommand(ESP8266_CMD_CIPSEND, s_cmdBuffer, s_respBuffer, 
                                   sizeof(s_respBuffer), ESP8266_CMD_TIMEOUT)) {
            // 发送MQTT包
            result = SPITransferBuffer(mqttPacket, NULL, packetLen);
            
            if (result) {
                g_esp8266Status.mqttStatus = MQTT_STATUS_SUBSCRIBED;
            }
        } else {
            result = false;
        }
    }
    
    if (!result) {
        g_esp8266Status.mqttStatus = MQTT_STATUS_CONNECTED;
    }
    
    // 调用MQTT状态回调
    if (s_mqttStatusCallback) {
        s_mqttStatusCallback(g_esp8266Status.mqttStatus);
    }
    
    return result;
}

/**
 * @brief 取消订阅MQTT主题
 */
bool BSP_ESP8266_UnsubscribeMQTT(const char* topic)
{
    if (!topic || !s_esp8266Control.isInitialized) {
        return false;
    }
    
    // 这里可以实现取消订阅的逻辑
    // 简化实现
    return true;
}

/**
 * @brief 获取MQTT连接状态
 */
MQTT_Status_t BSP_ESP8266_GetMQTTStatus(void)
{
    return g_esp8266Status.mqttStatus;
}

/**
 * @brief 发送心跳包
 */
bool BSP_ESP8266_SendHeartbeat(void)
{
    if (!s_esp8266Control.isInitialized || 
        g_esp8266Status.mqttStatus != MQTT_STATUS_CONNECTED) {
        return false;
    }
    
    // 构建MQTT心跳包
    uint8_t pingPacket[] = {0xC0, 0x00}; // PINGREQ包
    
    // 发送心跳包
    snprintf(s_cmdBuffer, sizeof(s_cmdBuffer), "%d", sizeof(pingPacket));
    if (BSP_ESP8266_SendCommand(ESP8266_CMD_CIPSEND, s_cmdBuffer, s_respBuffer, 
                               sizeof(s_respBuffer), ESP8266_CMD_TIMEOUT)) {
        bool result = SPITransferBuffer(pingPacket, NULL, sizeof(pingPacket));
        
        if (result) {
            g_esp8266Status.lastHeartbeat = GetSystemTick();
        }
        
        return result;
    }
    
    return false;
}

/**
 * @brief ESP8266任务处理函数
 */
void BSP_ESP8266_Task(void)
{
    if (!s_esp8266Control.isInitialized) {
        return;
    }
    
    uint32_t currentTime = GetSystemTick();
    
    // 检查心跳超时
    if (g_esp8266Status.mqttStatus == MQTT_STATUS_CONNECTED) {
        if ((currentTime - g_esp8266Status.lastHeartbeat) > (g_mqttConfig.keepAlive * 1000)) {
            BSP_ESP8266_SendHeartbeat();
        }
    }
    
    // 处理接收到的数据
    if (s_esp8266Buffer.rxCount > 0) {
        ProcessReceivedData(s_esp8266Buffer.rxBuffer, s_esp8266Buffer.rxCount);
        s_esp8266Buffer.rxCount = 0;
        s_esp8266Buffer.rxHead = 0;
        s_esp8266Buffer.rxTail = 0;
    }
    
    // 更新运行时间
    g_esp8266Statistics.uptime = currentTime - g_esp8266Statistics.lastResetTime;
}

/**
 * @brief 设置状态回调函数
 */
void BSP_ESP8266_SetStatusCallback(ESP8266_StatusCallback_t callback)
{
    s_statusCallback = callback;
}

/**
 * @brief 设置数据回调函数
 */
void BSP_ESP8266_SetDataCallback(ESP8266_DataCallback_t callback)
{
    s_dataCallback = callback;
}

/**
 * @brief 设置错误回调函数
 */
void BSP_ESP8266_SetErrorCallback(ESP8266_ErrorCallback_t callback)
{
    s_errorCallback = callback;
}

/**
 * @brief 设置MQTT消息回调函数
 */
void BSP_ESP8266_SetMQTTMessageCallback(MQTT_MessageCallback_t callback)
{
    s_mqttMessageCallback = callback;
}

/**
 * @brief 设置MQTT状态回调函数
 */
void BSP_ESP8266_SetMQTTStatusCallback(MQTT_StatusCallback_t callback)
{
    s_mqttStatusCallback = callback;
}

/**
 * @brief 获取ESP8266状态信息
 */
const ESP8266_StatusInfo_t* BSP_ESP8266_GetStatus(void)
{
    return &g_esp8266Status;
}

/**
 * @brief 获取ESP8266统计信息
 */
const ESP8266_Statistics_t* BSP_ESP8266_GetStatistics(void)
{
    return &g_esp8266Statistics;
}

/**
 * @brief 重置ESP8266统计信息
 */
void BSP_ESP8266_ResetStatistics(void)
{
    memset(&g_esp8266Statistics, 0, sizeof(g_esp8266Statistics));
    g_esp8266Statistics.lastResetTime = GetSystemTick();
}

/**
 * @brief ESP8266自检
 */
bool BSP_ESP8266_SelfTest(void)
{
    if (!s_esp8266Control.isInitialized) {
        return false;
    }
    
    // 测试AT命令
    bool result = BSP_ESP8266_SendCommand(ESP8266_CMD_AT, NULL, s_respBuffer, 
                                         sizeof(s_respBuffer), ESP8266_CMD_TIMEOUT);
    
    if (result) {
        // 获取版本信息
        result = BSP_ESP8266_SendCommand(ESP8266_CMD_GMR, NULL, s_respBuffer, 
                                        sizeof(s_respBuffer), ESP8266_CMD_TIMEOUT);
    }
    
    return result;
}

/**
 * @brief 获取ESP8266版本信息
 */
const char* BSP_ESP8266_GetVersion(void)
{
    return ESP8266_VERSION;
}

/**
 * @brief ESP8266诊断信息
 */
void BSP_ESP8266_Diagnostics(void)
{
    // 这里可以输出诊断信息
    // 例如通过串口输出状态信息
}

/**
 * @brief 导出ESP8266配置
 */
uint16_t BSP_ESP8266_ExportConfig(char* buffer, uint16_t bufferSize)
{
    if (!buffer || bufferSize == 0) {
        return 0;
    }
    
    // 导出配置为JSON格式
    return snprintf(buffer, bufferSize, 
                   "{\"wifi\":{\"ssid\":\"%s\"},\"mqtt\":{\"server\":\"%s\",\"port\":%d}}",
                   g_wifiConfig.ssid, g_mqttConfig.server, g_mqttConfig.port);
}

/**
 * @brief 导入ESP8266配置
 */
bool BSP_ESP8266_ImportConfig(const char* data, uint16_t dataSize)
{
    if (!data || dataSize == 0) {
        return false;
    }
    
    // 这里可以实现配置导入功能
    // 例如解析JSON格式的配置数据
    
    return true;
}

/* 私有函数实现 */

/**
 * @brief 初始化GPIO
 */
static void InitGPIO(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 使能GPIO时钟
    RCC_APB2PeriphClockCmd(ESP8266_SPI_GPIO_CLK | ESP8266_RST_CLK | 
                          ESP8266_EN_CLK | ESP8266_READY_CLK, ENABLE);
    
    // 配置SPI引脚
    GPIO_InitStructure.GPIO_Pin = ESP8266_SPI_SCK_PIN | ESP8266_SPI_MOSI_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(ESP8266_SPI_SCK_PORT, &GPIO_InitStructure);
    
    GPIO_InitStructure.GPIO_Pin = ESP8266_SPI_MISO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(ESP8266_SPI_MISO_PORT, &GPIO_InitStructure);
    
    // 配置CS引脚
    GPIO_InitStructure.GPIO_Pin = ESP8266_SPI_CS_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(ESP8266_SPI_CS_PORT, &GPIO_InitStructure);
    
    // 配置控制引脚
    GPIO_InitStructure.GPIO_Pin = ESP8266_RST_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(ESP8266_RST_PORT, &GPIO_InitStructure);
    
    GPIO_InitStructure.GPIO_Pin = ESP8266_EN_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(ESP8266_EN_PORT, &GPIO_InitStructure);
    
    // 配置状态引脚
    GPIO_InitStructure.GPIO_Pin = ESP8266_READY_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(ESP8266_READY_PORT, &GPIO_InitStructure);
    
    // 设置初始状态
    SetCSPin(true);   // CS高电平
    SetRSTPin(true);  // RST高电平
    SetENPin(false);  // EN低电平
}

/**
 * @brief 初始化SPI
 */
static void InitSPI(void)
{
    SPI_InitTypeDef SPI_InitStructure;
    
    // 使能SPI时钟
    RCC_APB1PeriphClockCmd(ESP8266_SPI_CLK, ENABLE);
    
    // 配置SPI
    SPI_InitStructure.SPI_Direction = SPI_Direction_2Lines_FullDuplex;
    SPI_InitStructure.SPI_Mode = SPI_Mode_Master;
    SPI_InitStructure.SPI_DataSize = SPI_DataSize_8b;
    SPI_InitStructure.SPI_CPOL = SPI_CPOL_Low;
    SPI_InitStructure.SPI_CPHA = SPI_CPHA_1Edge;
    SPI_InitStructure.SPI_NSS = SPI_NSS_Soft;
    SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_16;
    SPI_InitStructure.SPI_FirstBit = SPI_FirstBit_MSB;
    SPI_InitStructure.SPI_CRCPolynomial = 7;
    
    SPI_Init(ESP8266_SPI, &SPI_InitStructure);
    
    // 使能SPI
    SPI_Cmd(ESP8266_SPI, ENABLE);
}

/**
 * @brief 去初始化GPIO
 */
static void DeInitGPIO(void)
{
    // 将GPIO配置为默认状态
    GPIO_InitTypeDef GPIO_InitStructure;
    
    GPIO_InitStructure.GPIO_Pin = ESP8266_SPI_SCK_PIN | ESP8266_SPI_MISO_PIN | 
                                 ESP8266_SPI_MOSI_PIN | ESP8266_SPI_CS_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(ESP8266_SPI_SCK_PORT, &GPIO_InitStructure);
    
    GPIO_InitStructure.GPIO_Pin = ESP8266_RST_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(ESP8266_RST_PORT, &GPIO_InitStructure);
    
    GPIO_InitStructure.GPIO_Pin = ESP8266_EN_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(ESP8266_EN_PORT, &GPIO_InitStructure);
}

/**
 * @brief 去初始化SPI
 */
static void DeInitSPI(void)
{
    SPI_Cmd(ESP8266_SPI, DISABLE);
}

/**
 * @brief 设置CS引脚状态
 */
static void SetCSPin(bool state)
{
    if (state) {
        GPIO_SetBits(ESP8266_SPI_CS_PORT, ESP8266_SPI_CS_PIN);
    } else {
        GPIO_ResetBits(ESP8266_SPI_CS_PORT, ESP8266_SPI_CS_PIN);
    }
}

/**
 * @brief 设置RST引脚状态
 */
static void SetRSTPin(bool state)
{
    if (state) {
        GPIO_SetBits(ESP8266_RST_PORT, ESP8266_RST_PIN);
    } else {
        GPIO_ResetBits(ESP8266_RST_PORT, ESP8266_RST_PIN);
    }
}

/**
 * @brief 设置EN引脚状态
 */
static void SetENPin(bool state)
{
    if (state) {
        GPIO_SetBits(ESP8266_EN_PORT, ESP8266_EN_PIN);
    } else {
        GPIO_ResetBits(ESP8266_EN_PORT, ESP8266_EN_PIN);
    }
}

/**
 * @brief 获取READY引脚状态
 */
static bool GetReadyPin(void)
{
    return (GPIO_ReadInputDataBit(ESP8266_READY_PORT, ESP8266_READY_PIN) == Bit_SET);
}

/**
 * @brief SPI传输单个字节
 */
static uint8_t SPITransferByte(uint8_t data)
{
    // 等待发送缓冲区空
    while (SPI_I2S_GetFlagStatus(ESP8266_SPI, SPI_I2S_FLAG_TXE) == RESET);
    
    // 发送数据
    SPI_I2S_SendData(ESP8266_SPI, data);
    
    // 等待接收缓冲区非空
    while (SPI_I2S_GetFlagStatus(ESP8266_SPI, SPI_I2S_FLAG_RXNE) == RESET);
    
    // 返回接收到的数据
    return SPI_I2S_ReceiveData(ESP8266_SPI);
}

/**
 * @brief SPI传输缓冲区
 */
static bool SPITransferBuffer(const uint8_t* txData, uint8_t* rxData, uint16_t len)
{
    if (!txData || len == 0) {
        return false;
    }
    
    SetCSPin(false); // 选中设备
    
    for (uint16_t i = 0; i < len; i++) {
        uint8_t rxByte = SPITransferByte(txData[i]);
        if (rxData) {
            rxData[i] = rxByte;
        }
    }
    
    SetCSPin(true); // 取消选中
    
    return true;
}

/**
 * @brief 发送AT命令
 */
static bool SendATCommand(const char* cmd, char* response, uint16_t responseSize, uint32_t timeout)
{
    if (!cmd) {
        return false;
    }
    
    // 发送命令
    uint16_t cmdLen = strlen(cmd);
    if (!SPITransferBuffer((const uint8_t*)cmd, NULL, cmdLen)) {
        return false;
    }
    
    // 等待响应
    return WaitForResponse(AT_RESP_OK, response, responseSize, timeout);
}

/**
 * @brief 等待响应
 */
static bool WaitForResponse(const char* expectedResp, char* response, uint16_t responseSize, uint32_t timeout)
{
    if (!expectedResp) {
        return false;
    }
    
    uint32_t startTime = GetSystemTick();
    uint16_t responseIndex = 0;
    
    while ((GetSystemTick() - startTime) < timeout) {
        // 检查是否有数据可读
        if (s_esp8266Buffer.rxCount > 0) {
            for (uint16_t i = 0; i < s_esp8266Buffer.rxCount; i++) {
                if (response && responseIndex < (responseSize - 1)) {
                    response[responseIndex++] = s_esp8266Buffer.rxBuffer[i];
                }
            }
            
            if (response && responseIndex > 0) {
                response[responseIndex] = '\0';
                
                // 检查是否包含期望的响应
                if (strstr(response, expectedResp) != NULL) {
                    return true;
                }
                
                // 检查是否包含错误响应
                if (strstr(response, AT_RESP_ERROR) != NULL || 
                    strstr(response, AT_RESP_FAIL) != NULL) {
                    return false;
                }
            }
            
            s_esp8266Buffer.rxCount = 0;
        }
        
        DelayMs(10);
    }
    
    return false;
}

/**
 * @brief 解析IP地址
 */
static bool ParseIPAddress(const char* response, char* ip)
{
    if (!response || !ip) {
        return false;
    }
    
    // 简化实现，实际应用中需要更复杂的解析逻辑
    const char* ipStart = strstr(response, "STAIP,\"");
    if (ipStart) {
        ipStart += 7; // 跳过"STAIP,\""
        const char* ipEnd = strchr(ipStart, '\"');
        if (ipEnd) {
            size_t ipLen = ipEnd - ipStart;
            if (ipLen < ESP8266_IP_MAX_LEN) {
                strncpy(ip, ipStart, ipLen);
                ip[ipLen] = '\0';
                return true;
            }
        }
    }
    
    return false;
}

/**
 * @brief 解析WiFi状态
 */
static bool ParseWiFiStatus(const char* response, ESP8266_StatusInfo_t* status)
{
    if (!response || !status) {
        return false;
    }
    
    // 简化实现，实际应用中需要更复杂的解析逻辑
    if (strstr(response, AT_RESP_WIFI_CONNECTED)) {
        status->wifiStatus = ESP8266_STATUS_CONNECTED;
        return true;
    } else if (strstr(response, AT_RESP_WIFI_DISCONNECT)) {
        status->wifiStatus = ESP8266_STATUS_DISCONNECTED;
        return true;
    }
    
    return false;
}

/**
 * @brief 更新统计信息
 */
static void UpdateStatistics(bool isTx, uint16_t bytes, bool isError)
{
    if (isTx) {
        g_esp8266Statistics.totalTxBytes += bytes;
        g_esp8266Statistics.totalTxPackets++;
    } else {
        g_esp8266Statistics.totalRxBytes += bytes;
        g_esp8266Statistics.totalRxPackets++;
    }
    
    if (isError) {
        g_esp8266Statistics.totalErrors++;
        g_esp8266Status.errorCount++;
    }
}

/**
 * @brief 处理接收到的数据
 */
static void ProcessReceivedData(const uint8_t* data, uint16_t len)
{
    if (!data || len == 0) {
        return;
    }
    
    // 更新统计信息
    UpdateStatistics(false, len, false);
    g_esp8266Status.rxCount++;
    
    // 检查是否为MQTT消息
    if (g_esp8266Status.mqttStatus == MQTT_STATUS_CONNECTED || 
        g_esp8266Status.mqttStatus == MQTT_STATUS_SUBSCRIBED) {
        ProcessMQTTMessage(data, len);
    }
    
    // 调用数据回调
    if (s_dataCallback) {
        s_dataCallback(data, len);
    }
}

/**
 * @brief 处理MQTT消息
 */
static void ProcessMQTTMessage(const uint8_t* data, uint16_t len)
{
    if (!data || len < 2) {
        return;
    }
    
    // 解析MQTT消息类型
    uint8_t messageType = (data[0] >> 4) & 0x0F;
    
    switch (messageType) {
        case MQTT_MSG_CONNACK:
            // 连接确认
            if (len >= 4 && data[3] == 0) {
                g_esp8266Status.mqttStatus = MQTT_STATUS_CONNECTED;
            } else {
                g_esp8266Status.mqttStatus = MQTT_STATUS_ERROR;
            }
            break;
            
        case MQTT_MSG_PUBLISH:
            // 发布消息
            if (s_mqttMessageCallback) {
                // 简化实现，实际应用中需要完整解析MQTT包
                MQTT_Message_t message = {0};
                strcpy(message.topic, "received");
                message.payload = (uint8_t*)(data + 2);
                message.payloadLen = len - 2;
                s_mqttMessageCallback(&message);
            }
            break;
            
        case MQTT_MSG_SUBACK:
            // 订阅确认
            g_esp8266Status.mqttStatus = MQTT_STATUS_SUBSCRIBED;
            break;
            
        case MQTT_MSG_PINGRESP:
            // 心跳响应
            g_esp8266Status.lastHeartbeat = GetSystemTick();
            break;
            
        default:
            break;
    }
    
    // 调用MQTT状态回调
    if (s_mqttStatusCallback) {
        s_mqttStatusCallback(g_esp8266Status.mqttStatus);
    }
}

/**
 * @brief 构建MQTT连接包
 */
static bool BuildMQTTConnectPacket(uint8_t* buffer, uint16_t* len)
{
    if (!buffer || !len) {
        return false;
    }
    
    uint16_t index = 0;
    
    // 固定头部
    buffer[index++] = 0x10; // CONNECT消息类型
    
    // 可变头部长度（暂时设为0，后面计算）
    uint16_t lengthIndex = index++;
    
    // 协议名称
    buffer[index++] = 0x00;
    buffer[index++] = 0x04;
    buffer[index++] = 'M';
    buffer[index++] = 'Q';
    buffer[index++] = 'T';
    buffer[index++] = 'T';
    
    // 协议版本
    buffer[index++] = 0x04;
    
    // 连接标志
    uint8_t connectFlags = 0x02; // Clean Session
    if (strlen(g_mqttConfig.username) > 0) {
        connectFlags |= 0x80; // User Name Flag
    }
    if (strlen(g_mqttConfig.password) > 0) {
        connectFlags |= 0x40; // Password Flag
    }
    buffer[index++] = connectFlags;
    
    // 保持连接时间
    buffer[index++] = (g_mqttConfig.keepAlive >> 8) & 0xFF;
    buffer[index++] = g_mqttConfig.keepAlive & 0xFF;
    
    // 客户端ID
    uint16_t clientIdLen = strlen(g_mqttConfig.clientId);
    buffer[index++] = (clientIdLen >> 8) & 0xFF;
    buffer[index++] = clientIdLen & 0xFF;
    memcpy(&buffer[index], g_mqttConfig.clientId, clientIdLen);
    index += clientIdLen;
    
    // 用户名
    if (connectFlags & 0x80) {
        uint16_t usernameLen = strlen(g_mqttConfig.username);
        buffer[index++] = (usernameLen >> 8) & 0xFF;
        buffer[index++] = usernameLen & 0xFF;
        memcpy(&buffer[index], g_mqttConfig.username, usernameLen);
        index += usernameLen;
    }
    
    // 密码
    if (connectFlags & 0x40) {
        uint16_t passwordLen = strlen(g_mqttConfig.password);
        buffer[index++] = (passwordLen >> 8) & 0xFF;
        buffer[index++] = passwordLen & 0xFF;
        memcpy(&buffer[index], g_mqttConfig.password, passwordLen);
        index += passwordLen;
    }
    
    // 设置剩余长度
    buffer[lengthIndex] = index - 2;
    
    *len = index;
    return true;
}

/**
 * @brief 构建MQTT发布包
 */
static bool BuildMQTTPublishPacket(const char* topic, const uint8_t* payload, 
                                  uint16_t payloadLen, uint8_t qos, bool retain, 
                                  uint8_t* buffer, uint16_t* len)
{
    if (!topic || !payload || !buffer || !len) {
        return false;
    }
    
    uint16_t index = 0;
    uint16_t topicLen = strlen(topic);
    
    // 固定头部
    uint8_t fixedHeader = 0x30; // PUBLISH消息类型
    if (retain) {
        fixedHeader |= 0x01;
    }
    fixedHeader |= (qos & 0x03) << 1;
    buffer[index++] = fixedHeader;
    
    // 剩余长度
    uint16_t remainingLength = 2 + topicLen + payloadLen;
    if (qos > 0) {
        remainingLength += 2; // 消息ID
    }
    buffer[index++] = remainingLength & 0x7F;
    if (remainingLength > 127) {
        buffer[index - 1] |= 0x80;
        buffer[index++] = (remainingLength >> 7) & 0x7F;
    }
    
    // 主题长度和主题
    buffer[index++] = (topicLen >> 8) & 0xFF;
    buffer[index++] = topicLen & 0xFF;
    memcpy(&buffer[index], topic, topicLen);
    index += topicLen;
    
    // 消息ID（如果QoS > 0）
    if (qos > 0) {
        static uint16_t messageId = 1;
        buffer[index++] = (messageId >> 8) & 0xFF;
        buffer[index++] = messageId & 0xFF;
        messageId++;
    }
    
    // 载荷
    memcpy(&buffer[index], payload, payloadLen);
    index += payloadLen;
    
    *len = index;
    return true;
}

/**
 * @brief 构建MQTT订阅包
 */
static bool BuildMQTTSubscribePacket(const char* topic, uint8_t qos, uint8_t* buffer, uint16_t* len)
{
    if (!topic || !buffer || !len) {
        return false;
    }
    
    uint16_t index = 0;
    uint16_t topicLen = strlen(topic);
    static uint16_t messageId = 1;
    
    // 固定头部
    buffer[index++] = 0x82; // SUBSCRIBE消息类型
    
    // 剩余长度
    uint16_t remainingLength = 2 + 2 + topicLen + 1; // 消息ID + 主题长度 + 主题 + QoS
    buffer[index++] = remainingLength & 0x7F;
    if (remainingLength > 127) {
        buffer[index - 1] |= 0x80;
        buffer[index++] = (remainingLength >> 7) & 0x7F;
    }
    
    // 消息ID
    buffer[index++] = (messageId >> 8) & 0xFF;
    buffer[index++] = messageId & 0xFF;
    messageId++;
    
    // 主题长度和主题
    buffer[index++] = (topicLen >> 8) & 0xFF;
    buffer[index++] = topicLen & 0xFF;
    memcpy(&buffer[index], topic, topicLen);
    index += topicLen;
    
    // QoS
    buffer[index++] = qos;
    
    *len = index;
    return true;
}

/**
 * @brief 延时函数
 */
static void DelayMs(uint32_t ms)
{
    // 使用FreeRTOS延时函数
    vTaskDelay(pdMS_TO_TICKS(ms));
}

/**
 * @brief 获取系统时钟
 */
static uint32_t GetSystemTick(void)
{
    // 使用FreeRTOS系统时钟
    return xTaskGetTickCount() * portTICK_PERIOD_MS;
}