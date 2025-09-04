/**
 * @file    bsp_esp8266.h
 * @brief   ESP8266 WiFi模块驱动 - 基于SPI接口的通信驱动
 * @author  环境检测报警系统开发团队
 * @date    2025-01-15
 * @version v1.0.0
 * @copyright Copyright (c) 2025
 * 
 * @history
 * v1.0.0 - 2025-01-15 - 初始版本，提供ESP8266 SPI通信接口
 */

#ifndef __BSP_ESP8266_H
#define __BSP_ESP8266_H

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 */
#include "stm32f10x.h"
#include "stdbool.h"
#include <stdint.h>
#include <string.h>

/* 宏定义 */
#define ESP8266_VERSION         "1.0.0"

// ESP8266 SPI接口配置
#define ESP8266_SPI             SPI2
#define ESP8266_SPI_CLK         RCC_APB1Periph_SPI2
#define ESP8266_SPI_GPIO_CLK    RCC_APB2Periph_GPIOB

// ESP8266 SPI引脚定义
#define ESP8266_SPI_SCK_PORT    GPIOB
#define ESP8266_SPI_SCK_PIN     GPIO_Pin_13
#define ESP8266_SPI_MISO_PORT   GPIOB
#define ESP8266_SPI_MISO_PIN    GPIO_Pin_14
#define ESP8266_SPI_MOSI_PORT   GPIOB
#define ESP8266_SPI_MOSI_PIN    GPIO_Pin_15
#define ESP8266_SPI_CS_PORT     GPIOB
#define ESP8266_SPI_CS_PIN      GPIO_Pin_12

// ESP8266 控制引脚定义
#define ESP8266_RST_PORT        GPIOA
#define ESP8266_RST_PIN         GPIO_Pin_8
#define ESP8266_RST_CLK         RCC_APB2Periph_GPIOA
#define ESP8266_EN_PORT         GPIOA
#define ESP8266_EN_PIN          GPIO_Pin_9
#define ESP8266_EN_CLK          RCC_APB2Periph_GPIOA

// ESP8266 状态引脚定义
#define ESP8266_READY_PORT      GPIOA
#define ESP8266_READY_PIN       GPIO_Pin_10
#define ESP8266_READY_CLK       RCC_APB2Periph_GPIOA

// SPI通信参数
#define ESP8266_SPI_TIMEOUT     5000        // SPI超时时间 (ms)
#define ESP8266_CMD_TIMEOUT     10000       // 命令超时时间 (ms)
#define ESP8266_CONNECT_TIMEOUT 30000       // 连接超时时间 (ms)

// 数据缓冲区大小
#define ESP8266_TX_BUFFER_SIZE  512         // 发送缓冲区大小
#define ESP8266_RX_BUFFER_SIZE  1024        // 接收缓冲区大小
#define ESP8266_CMD_BUFFER_SIZE 256         // 命令缓冲区大小
#define ESP8266_RESP_BUFFER_SIZE 512        // 响应缓冲区大小

// WiFi配置参数
#define ESP8266_SSID_MAX_LEN    32          // SSID最大长度
#define ESP8266_PASSWORD_MAX_LEN 64         // 密码最大长度
#define ESP8266_IP_MAX_LEN      16          // IP地址最大长度

// MQTT配置参数
#define ESP8266_MQTT_CLIENT_ID_MAX_LEN  32  // MQTT客户端ID最大长度
#define ESP8266_MQTT_TOPIC_MAX_LEN      64  // MQTT主题最大长度
#define ESP8266_MQTT_USERNAME_MAX_LEN   32  // MQTT用户名最大长度
#define ESP8266_MQTT_PASSWORD_MAX_LEN   32  // MQTT密码最大长度
#define ESP8266_MQTT_SERVER_MAX_LEN     64  // MQTT服务器地址最大长度

// 重试次数配置
#define ESP8266_MAX_RETRY_COUNT 3           // 最大重试次数
#define ESP8266_RESET_DELAY     1000        // 复位延时 (ms)
#define ESP8266_INIT_DELAY      2000        // 初始化延时 (ms)

/**
 * @brief ESP8266工作模式枚举
 */
typedef enum {
    ESP8266_MODE_STATION = 1,           // 客户端模式
    ESP8266_MODE_AP = 2,                // 接入点模式
    ESP8266_MODE_STATION_AP = 3         // 混合模式
} ESP8266_Mode_t;

/**
 * @brief ESP8266连接状态枚举
 */
typedef enum {
    ESP8266_STATUS_IDLE = 0,            // 空闲状态
    ESP8266_STATUS_CONNECTING = 1,      // 连接中
    ESP8266_STATUS_CONNECTED = 2,       // 已连接
    ESP8266_STATUS_DISCONNECTED = 3,    // 已断开
    ESP8266_STATUS_ERROR = 4            // 错误状态
} ESP8266_Status_t;

/**
 * @brief ESP8266命令类型枚举
 */
typedef enum {
    ESP8266_CMD_AT = 0,                 // AT测试命令
    ESP8266_CMD_RST = 1,                // 复位命令
    ESP8266_CMD_GMR = 2,                // 版本信息
    ESP8266_CMD_CWMODE = 3,             // 设置WiFi模式
    ESP8266_CMD_CWJAP = 4,              // 连接WiFi
    ESP8266_CMD_CWQAP = 5,              // 断开WiFi
    ESP8266_CMD_CIFSR = 6,              // 查询IP地址
    ESP8266_CMD_CIPSTART = 7,           // 建立TCP/UDP连接
    ESP8266_CMD_CIPSEND = 8,            // 发送数据
    ESP8266_CMD_CIPCLOSE = 9,           // 关闭连接
    ESP8266_CMD_CIPMUX = 10,            // 多连接模式
    ESP8266_CMD_CIPSERVER = 11,         // 配置服务器
    ESP8266_CMD_CUSTOM = 12             // 自定义命令
} ESP8266_Command_t;

/**
 * @brief MQTT连接状态枚举
 */
typedef enum {
    MQTT_STATUS_DISCONNECTED = 0,       // 未连接
    MQTT_STATUS_CONNECTING = 1,         // 连接中
    MQTT_STATUS_CONNECTED = 2,          // 已连接
    MQTT_STATUS_SUBSCRIBING = 3,        // 订阅中
    MQTT_STATUS_SUBSCRIBED = 4,         // 已订阅
    MQTT_STATUS_PUBLISHING = 5,         // 发布中
    MQTT_STATUS_ERROR = 6               // 错误状态
} MQTT_Status_t;

/**
 * @brief MQTT消息类型枚举
 */
typedef enum {
    MQTT_MSG_CONNECT = 1,               // 连接消息
    MQTT_MSG_CONNACK = 2,               // 连接确认
    MQTT_MSG_PUBLISH = 3,               // 发布消息
    MQTT_MSG_PUBACK = 4,                // 发布确认
    MQTT_MSG_SUBSCRIBE = 8,             // 订阅消息
    MQTT_MSG_SUBACK = 9,                // 订阅确认
    MQTT_MSG_UNSUBSCRIBE = 10,          // 取消订阅
    MQTT_MSG_UNSUBACK = 11,             // 取消订阅确认
    MQTT_MSG_PINGREQ = 12,              // 心跳请求
    MQTT_MSG_PINGRESP = 13,             // 心跳响应
    MQTT_MSG_DISCONNECT = 14            // 断开连接
} MQTT_MessageType_t;

/**
 * @brief WiFi配置结构体
 */
typedef struct {
    char ssid[ESP8266_SSID_MAX_LEN];            // WiFi名称
    char password[ESP8266_PASSWORD_MAX_LEN];    // WiFi密码
    ESP8266_Mode_t mode;                        // 工作模式
    bool autoConnect;                           // 自动连接
    uint8_t channel;                            // 信道
    uint8_t encryption;                         // 加密方式
} WiFi_Config_t;

/**
 * @brief MQTT配置结构体
 */
typedef struct {
    char server[ESP8266_MQTT_SERVER_MAX_LEN];       // 服务器地址
    uint16_t port;                                  // 服务器端口
    char clientId[ESP8266_MQTT_CLIENT_ID_MAX_LEN];  // 客户端ID
    char username[ESP8266_MQTT_USERNAME_MAX_LEN];   // 用户名
    char password[ESP8266_MQTT_PASSWORD_MAX_LEN];   // 密码
    uint16_t keepAlive;                             // 心跳间隔 (秒)
    bool cleanSession;                              // 清除会话
    uint8_t qos;                                    // 服务质量等级
} MQTT_Config_t;

/**
 * @brief MQTT消息结构体
 */
typedef struct {
    char topic[ESP8266_MQTT_TOPIC_MAX_LEN];     // 主题
    uint8_t* payload;                           // 消息内容
    uint16_t payloadLen;                        // 消息长度
    uint8_t qos;                                // 服务质量等级
    bool retain;                                // 保留消息
    uint16_t messageId;                         // 消息ID
} MQTT_Message_t;

/**
 * @brief ESP8266状态信息结构体
 */
typedef struct {
    ESP8266_Status_t wifiStatus;                // WiFi连接状态
    MQTT_Status_t mqttStatus;                   // MQTT连接状态
    char localIP[ESP8266_IP_MAX_LEN];           // 本地IP地址
    char gatewayIP[ESP8266_IP_MAX_LEN];         // 网关IP地址
    char netmask[ESP8266_IP_MAX_LEN];           // 子网掩码
    int8_t rssi;                                // 信号强度
    uint32_t lastHeartbeat;                     // 最后心跳时间
    uint32_t connectTime;                       // 连接时间
    uint16_t txCount;                           // 发送计数
    uint16_t rxCount;                           // 接收计数
    uint16_t errorCount;                        // 错误计数
} ESP8266_StatusInfo_t;

/**
 * @brief ESP8266统计信息结构体
 */
typedef struct {
    uint32_t totalTxBytes;                      // 总发送字节数
    uint32_t totalRxBytes;                      // 总接收字节数
    uint32_t totalTxPackets;                    // 总发送包数
    uint32_t totalRxPackets;                    // 总接收包数
    uint32_t totalErrors;                       // 总错误数
    uint32_t connectCount;                      // 连接次数
    uint32_t disconnectCount;                   // 断开次数
    uint32_t reconnectCount;                    // 重连次数
    uint32_t lastResetTime;                     // 最后复位时间
    uint32_t uptime;                            // 运行时间
} ESP8266_Statistics_t;

/**
 * @brief ESP8266回调函数类型定义
 */
typedef void (*ESP8266_StatusCallback_t)(ESP8266_Status_t status);
typedef void (*ESP8266_DataCallback_t)(const uint8_t* data, uint16_t len);
typedef void (*ESP8266_ErrorCallback_t)(uint8_t errorCode, const char* errorMsg);
typedef void (*MQTT_MessageCallback_t)(const MQTT_Message_t* message);
typedef void (*MQTT_StatusCallback_t)(MQTT_Status_t status);

/* 全局变量声明 */
extern ESP8266_Status_t g_esp8266Status;
extern ESP8266_Statistics_t g_esp8266Statistics;
extern WiFi_Config_t g_wifiConfig;
extern MQTT_Config_t g_mqttConfig;

/* 函数声明 */

/**
 * @brief 初始化ESP8266模块
 * @param None
 * @retval bool true-初始化成功，false-初始化失败
 */
bool BSP_ESP8266_Init(void);

/**
 * @brief 去初始化ESP8266模块
 * @param None
 * @retval None
 */
void BSP_ESP8266_DeInit(void);

/**
 * @brief 复位ESP8266模块
 * @param None
 * @retval bool true-复位成功，false-复位失败
 */
bool BSP_ESP8266_Reset(void);

/**
 * @brief 启用ESP8266模块
 * @param None
 * @retval None
 */
void BSP_ESP8266_Enable(void);

/**
 * @brief 禁用ESP8266模块
 * @param None
 * @retval None
 */
void BSP_ESP8266_Disable(void);

/**
 * @brief 检查ESP8266模块就绪状态
 * @param None
 * @retval bool true-就绪，false-未就绪
 */
bool BSP_ESP8266_IsReady(void);

/**
 * @brief 发送AT命令
 * @param command 命令类型
 * @param params 命令参数
 * @param response 响应缓冲区
 * @param responseSize 响应缓冲区大小
 * @param timeout 超时时间 (ms)
 * @retval bool true-发送成功，false-发送失败
 */
bool BSP_ESP8266_SendCommand(ESP8266_Command_t command, const char* params, 
                            char* response, uint16_t responseSize, uint32_t timeout);

/**
 * @brief 发送自定义AT命令
 * @param cmdStr 命令字符串
 * @param response 响应缓冲区
 * @param responseSize 响应缓冲区大小
 * @param timeout 超时时间 (ms)
 * @retval bool true-发送成功，false-发送失败
 */
bool BSP_ESP8266_SendCustomCommand(const char* cmdStr, char* response, 
                                  uint16_t responseSize, uint32_t timeout);

/**
 * @brief 配置WiFi参数
 * @param config WiFi配置
 * @retval bool true-配置成功，false-配置失败
 */
bool BSP_ESP8266_ConfigWiFi(const WiFi_Config_t* config);

/**
 * @brief 连接WiFi网络
 * @param ssid WiFi名称
 * @param password WiFi密码
 * @retval bool true-连接成功，false-连接失败
 */
bool BSP_ESP8266_ConnectWiFi(const char* ssid, const char* password);

/**
 * @brief 断开WiFi连接
 * @param None
 * @retval bool true-断开成功，false-断开失败
 */
bool BSP_ESP8266_DisconnectWiFi(void);

/**
 * @brief 获取WiFi连接状态
 * @param None
 * @retval ESP8266_Status_t WiFi连接状态
 */
ESP8266_Status_t BSP_ESP8266_GetWiFiStatus(void);

/**
 * @brief 获取IP地址信息
 * @param localIP 本地IP地址缓冲区
 * @param gateway 网关IP地址缓冲区
 * @param netmask 子网掩码缓冲区
 * @retval bool true-获取成功，false-获取失败
 */
bool BSP_ESP8266_GetIPInfo(char* localIP, char* gateway, char* netmask);

/**
 * @brief 获取信号强度
 * @param None
 * @retval int8_t 信号强度 (dBm)
 */
int8_t BSP_ESP8266_GetRSSI(void);

/**
 * @brief 配置MQTT参数
 * @param config MQTT配置
 * @retval bool true-配置成功，false-配置失败
 */
bool BSP_ESP8266_ConfigMQTT(const MQTT_Config_t* config);

/**
 * @brief 连接MQTT服务器
 * @param None
 * @retval bool true-连接成功，false-连接失败
 */
bool BSP_ESP8266_ConnectMQTT(void);

/**
 * @brief 断开MQTT连接
 * @param None
 * @retval bool true-断开成功，false-断开失败
 */
bool BSP_ESP8266_DisconnectMQTT(void);

/**
 * @brief 发布MQTT消息
 * @param topic 主题
 * @param payload 消息内容
 * @param payloadLen 消息长度
 * @param qos 服务质量等级
 * @param retain 是否保留消息
 * @retval bool true-发布成功，false-发布失败
 */
bool BSP_ESP8266_PublishMQTT(const char* topic, const uint8_t* payload, 
                            uint16_t payloadLen, uint8_t qos, bool retain);

/**
 * @brief 订阅MQTT主题
 * @param topic 主题
 * @param qos 服务质量等级
 * @retval bool true-订阅成功，false-订阅失败
 */
bool BSP_ESP8266_SubscribeMQTT(const char* topic, uint8_t qos);

/**
 * @brief 取消订阅MQTT主题
 * @param topic 主题
 * @retval bool true-取消成功，false-取消失败
 */
bool BSP_ESP8266_UnsubscribeMQTT(const char* topic);

/**
 * @brief 获取MQTT连接状态
 * @param None
 * @retval MQTT_Status_t MQTT连接状态
 */
MQTT_Status_t BSP_ESP8266_GetMQTTStatus(void);

/**
 * @brief 发送心跳包
 * @param None
 * @retval bool true-发送成功，false-发送失败
 */
bool BSP_ESP8266_SendHeartbeat(void);

/**
 * @brief ESP8266任务处理函数
 * @param None
 * @retval None
 * @note 需要在主循环或定时器中定期调用
 */
void BSP_ESP8266_Task(void);

/**
 * @brief 设置状态回调函数
 * @param callback 状态回调函数
 * @retval None
 */
void BSP_ESP8266_SetStatusCallback(ESP8266_StatusCallback_t callback);

/**
 * @brief 设置数据回调函数
 * @param callback 数据回调函数
 * @retval None
 */
void BSP_ESP8266_SetDataCallback(ESP8266_DataCallback_t callback);

/**
 * @brief 设置错误回调函数
 * @param callback 错误回调函数
 * @retval None
 */
void BSP_ESP8266_SetErrorCallback(ESP8266_ErrorCallback_t callback);

/**
 * @brief 设置MQTT消息回调函数
 * @param callback MQTT消息回调函数
 * @retval None
 */
void BSP_ESP8266_SetMQTTMessageCallback(MQTT_MessageCallback_t callback);

/**
 * @brief 设置MQTT状态回调函数
 * @param callback MQTT状态回调函数
 * @retval None
 */
void BSP_ESP8266_SetMQTTStatusCallback(MQTT_StatusCallback_t callback);

/**
 * @brief 获取ESP8266状态信息
 * @param None
 * @retval const ESP8266_StatusInfo_t* 状态信息指针
 */
const ESP8266_StatusInfo_t* BSP_ESP8266_GetStatus(void);

/**
 * @brief 获取ESP8266统计信息
 * @param None
 * @retval const ESP8266_Statistics_t* 统计信息指针
 */
const ESP8266_Statistics_t* BSP_ESP8266_GetStatistics(void);

/**
 * @brief 重置ESP8266统计信息
 * @param None
 * @retval None
 */
void BSP_ESP8266_ResetStatistics(void);

/**
 * @brief ESP8266自检
 * @param None
 * @retval bool true-自检通过，false-自检失败
 */
bool BSP_ESP8266_SelfTest(void);

/**
 * @brief 获取ESP8266版本信息
 * @param None
 * @retval const char* 版本字符串
 */
const char* BSP_ESP8266_GetVersion(void);

/**
 * @brief ESP8266诊断信息
 * @param None
 * @retval None
 * @note 输出诊断信息到调试接口
 */
void BSP_ESP8266_Diagnostics(void);

/**
 * @brief 导出ESP8266配置
 * @param buffer 输出缓冲区
 * @param bufferSize 缓冲区大小
 * @retval uint16_t 导出的数据长度
 */
uint16_t BSP_ESP8266_ExportConfig(char* buffer, uint16_t bufferSize);

/**
 * @brief 导入ESP8266配置
 * @param data 配置数据
 * @param dataSize 数据大小
 * @retval bool true-导入成功，false-导入失败
 */
bool BSP_ESP8266_ImportConfig(const char* data, uint16_t dataSize);

#ifdef __cplusplus
}
#endif

#endif /* __BSP_ESP8266_H */
