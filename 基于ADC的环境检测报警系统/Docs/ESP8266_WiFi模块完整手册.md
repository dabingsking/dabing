# ESP8266 WiFi模块 完整模块手册

## 迭代记录

| 版本 | 日期 | 修改内容 | 修改人 |
|------|------|----------|--------|
| v1.0.0 | 2025-01-15 | 初始版本，实现ESP8266 SPI通信和MQTT协议支持 | 环境检测报警系统开发团队 |

## 1. 模块摘要

### 1.1 功能概述

ESP8266 WiFi模块为环境检测报警系统提供无线网络连接和MQTT数据上传功能。该模块基于SPI接口与STM32F103主控芯片通信，支持WiFi网络连接、MQTT协议通信、数据上传队列管理和网络状态监控等功能。

### 1.2 主要特性

- **SPI通信接口**：基于SPI2接口实现高速数据传输
- **WiFi连接管理**：支持Station模式、AP模式和混合模式
- **MQTT协议支持**：完整的MQTT客户端实现，支持发布/订阅
- **数据上传队列**：优先级队列管理，支持传感器、报警、状态等多种数据类型
- **自动重连机制**：网络断线自动重连，提高系统可靠性
- **配置文件管理**：支持多配置文件切换，便于不同环境部署
- **网络状态监控**：实时监控网络连接状态和通信质量
- **FreeRTOS集成**：基于FreeRTOS任务调度，支持多任务并发

### 1.3 技术规格

| 参数 | 规格 |
|------|------|
| 通信接口 | SPI2 (PB12-PB15) |
| 控制引脚 | RST(PA8), EN(PA9), READY(PA10) |
| SPI速度 | 4.5MHz (72MHz/16) |
| 数据缓冲区 | TX:512字节, RX:1024字节 |
| 上传队列 | 32个数据项 |
| 支持协议 | TCP/UDP, MQTT v3.1.1 |
| WiFi标准 | 802.11 b/g/n |
| 工作电压 | 3.3V |
| 工作温度 | -40°C ~ +85°C |

## 2. 快速入门

### 2.1 Keil工程配置

#### 2.1.1 添加源文件

在Keil工程中添加以下文件：

```
User/esp8266/
├── bsp_esp8266.c          # ESP8266底层驱动
├── bsp_esp8266.h          # ESP8266底层驱动头文件
├── app_esp8266.c          # ESP8266应用层实现
└── app_esp8266.h          # ESP8266应用层头文件
```

#### 2.1.2 包含路径设置

在Keil的C/C++选项中添加包含路径：

```
User/esp8266
User/freertos
Libraries/STM32F10x_StdPeriph_Driver/inc
Libraries/CMSIS/CM3/CoreSupport
Libraries/CMSIS/CM3/DeviceSupport/ST/STM32F10x
```

#### 2.1.3 预处理器定义

确保定义以下宏：

```c
USE_STDPERIPH_DRIVER
STM32F10X_HD
```

### 2.2 文件添加步骤

1. **复制源文件**：将ESP8266模块文件复制到工程目录
2. **添加到工程**：在Keil中添加.c文件到相应的组
3. **配置包含路径**：设置头文件搜索路径
4. **检查依赖**：确保FreeRTOS和STM32标准库已正确配置

### 2.3 基本使用示例

```c
#include "esp8266/app_esp8266.h"

int main(void)
{
    // 系统初始化
    SystemInit();
    
    // 初始化FreeRTOS
    FreeRTOS_Init();
    
    // 初始化ESP8266模块
    if (APP_ESP8266_Init()) {
        printf("ESP8266 initialized successfully\n");
        
        // 启动ESP8266任务
        if (APP_ESP8266_Start()) {
            printf("ESP8266 started successfully\n");
        }
    }
    
    // 启动FreeRTOS调度器
    vTaskStartScheduler();
    
    while (1) {
        // 主循环
    }
}

// WiFi连接示例
void ConnectWiFiExample(void)
{
    // 连接WiFi网络
    if (APP_ESP8266_ConnectWiFi("YourSSID", "YourPassword", ESP8266_CONNECT_STRATEGY_AUTO)) {
        printf("WiFi connected successfully\n");
        
        // 连接MQTT服务器
        if (APP_ESP8266_ConnectMQTT()) {
            printf("MQTT connected successfully\n");
            
            // 上传传感器数据
            uint8_t sensorData[] = {0x01, 0x02, 0x03, 0x04};
            APP_ESP8266_UploadSensorData(sensorData, sizeof(sensorData), ESP8266_PRIORITY_NORMAL);
        }
    }
}
```

## 3. API 详解

### 3.1 初始化函数

#### 3.1.1 APP_ESP8266_Init

```c
bool APP_ESP8266_Init(void);
```

**功能**：初始化ESP8266应用层模块

**参数**：无

**返回值**：
- `true`：初始化成功
- `false`：初始化失败

**说明**：
- 初始化底层SPI通信接口
- 创建FreeRTOS任务和队列
- 配置默认参数
- 必须在使用其他API前调用

**使用示例**：
```c
if (APP_ESP8266_Init()) {
    printf("ESP8266 module initialized\n");
} else {
    printf("ESP8266 initialization failed\n");
}
```

#### 3.1.2 APP_ESP8266_DeInit

```c
void APP_ESP8266_DeInit(void);
```

**功能**：去初始化ESP8266模块

**参数**：无

**返回值**：无

**说明**：
- 断开所有网络连接
- 销毁FreeRTOS任务和队列
- 释放分配的资源
- 恢复GPIO为默认状态

### 3.2 控制函数

#### 3.2.1 APP_ESP8266_Start

```c
bool APP_ESP8266_Start(void);
```

**功能**：启动ESP8266应用层任务

**参数**：无

**返回值**：
- `true`：启动成功
- `false`：启动失败

**说明**：
- 启动主任务循环
- 开始网络状态监控
- 启用自动重连机制

#### 3.2.2 APP_ESP8266_Stop

```c
void APP_ESP8266_Stop(void);
```

**功能**：停止ESP8266应用层任务

**参数**：无

**返回值**：无

**说明**：
- 停止主任务循环
- 断开网络连接
- 暂停数据上传

#### 3.2.3 APP_ESP8266_ConnectWiFi

```c
bool APP_ESP8266_ConnectWiFi(const char* ssid, const char* password, ESP8266_ConnectStrategy_t strategy);
```

**功能**：连接WiFi网络

**参数**：
- `ssid`：WiFi网络名称
- `password`：WiFi密码
- `strategy`：连接策略

**返回值**：
- `true`：连接成功
- `false`：连接失败

**连接策略**：
- `ESP8266_CONNECT_STRATEGY_AUTO`：自动连接
- `ESP8266_CONNECT_STRATEGY_MANUAL`：手动连接
- `ESP8266_CONNECT_STRATEGY_SMART`：智能连接

#### 3.2.4 APP_ESP8266_ConnectMQTT

```c
bool APP_ESP8266_ConnectMQTT(void);
```

**功能**：连接MQTT服务器

**参数**：无

**返回值**：
- `true`：连接成功
- `false`：连接失败

**说明**：
- 使用当前激活的配置文件连接
- 自动处理MQTT握手协议
- 支持用户名密码认证

### 3.3 数据上传函数

#### 3.3.1 APP_ESP8266_UploadSensorData

```c
bool APP_ESP8266_UploadSensorData(const uint8_t* sensorData, uint16_t dataLen, ESP8266_Priority_t priority);
```

**功能**：上传传感器数据

**参数**：
- `sensorData`：传感器数据指针
- `dataLen`：数据长度
- `priority`：上传优先级

**返回值**：
- `true`：添加到上传队列成功
- `false`：添加失败

**优先级**：
- `ESP8266_PRIORITY_LOW`：低优先级
- `ESP8266_PRIORITY_NORMAL`：普通优先级
- `ESP8266_PRIORITY_HIGH`：高优先级
- `ESP8266_PRIORITY_URGENT`：紧急优先级

#### 3.3.2 APP_ESP8266_UploadAlarmData

```c
bool APP_ESP8266_UploadAlarmData(const uint8_t* alarmData, uint16_t dataLen, ESP8266_Priority_t priority);
```

**功能**：上传报警数据

**参数**：
- `alarmData`：报警数据指针
- `dataLen`：数据长度
- `priority`：上传优先级

**返回值**：
- `true`：添加到上传队列成功
- `false`：添加失败

**说明**：
- 报警数据具有高优先级
- 自动设置QoS=1确保送达
- 支持保留消息标志

#### 3.3.3 APP_ESP8266_UploadCustomData

```c
bool APP_ESP8266_UploadCustomData(const char* topic, const uint8_t* data, uint16_t dataLen, 
                                  ESP8266_UploadType_t type, ESP8266_Priority_t priority, 
                                  uint8_t qos, bool retain);
```

**功能**：上传自定义数据

**参数**：
- `topic`：MQTT主题
- `data`：数据指针
- `dataLen`：数据长度
- `type`：数据类型
- `priority`：优先级
- `qos`：服务质量等级
- `retain`：保留消息标志

**返回值**：
- `true`：添加成功
- `false`：添加失败

### 3.4 状态查询函数

#### 3.4.1 APP_ESP8266_GetConnectionStatus

```c
ESP8266_AppState_t APP_ESP8266_GetConnectionStatus(void);
```

**功能**：获取连接状态

**参数**：无

**返回值**：当前连接状态

**状态枚举**：
- `ESP8266_APP_STATE_IDLE`：空闲状态
- `ESP8266_APP_STATE_WIFI_CONNECTING`：WiFi连接中
- `ESP8266_APP_STATE_WIFI_CONNECTED`：WiFi已连接
- `ESP8266_APP_STATE_MQTT_CONNECTING`：MQTT连接中
- `ESP8266_APP_STATE_MQTT_CONNECTED`：MQTT已连接
- `ESP8266_APP_STATE_ERROR`：错误状态

#### 3.4.2 APP_ESP8266_GetStatistics

```c
const ESP8266_AppStatistics_t* APP_ESP8266_GetStatistics(void);
```

**功能**：获取统计信息

**参数**：无

**返回值**：统计信息结构体指针

**统计信息包含**：
- 数据传输统计
- 连接次数统计
- 错误计数
- 网络质量指标

### 3.5 配置管理函数

#### 3.5.1 APP_ESP8266_CreateConfigProfile

```c
bool APP_ESP8266_CreateConfigProfile(const char* name, const char* description,
                                     const WiFi_Config_t* wifiConfig, 
                                     const MQTT_Config_t* mqttConfig,
                                     ESP8266_ConnectStrategy_t strategy);
```

**功能**：创建配置文件

**参数**：
- `name`：配置文件名称
- `description`：配置文件描述
- `wifiConfig`：WiFi配置
- `mqttConfig`：MQTT配置
- `strategy`：连接策略

**返回值**：
- `true`：创建成功
- `false`：创建失败

#### 3.5.2 APP_ESP8266_ActivateConfigProfile

```c
bool APP_ESP8266_ActivateConfigProfile(const char* name);
```

**功能**：激活配置文件

**参数**：
- `name`：配置文件名称

**返回值**：
- `true`：激活成功
- `false`：激活失败

## 4. 设计与实现说明

### 4.1 架构设计

```
┌─────────────────────────────────────────────────────────────┐
│                    应用层 (app_esp8266.c)                    │
├─────────────────────────────────────────────────────────────┤
│  任务管理  │  队列管理  │  配置管理  │  状态监控  │  回调处理  │
├─────────────────────────────────────────────────────────────┤
│                    驱动层 (bsp_esp8266.c)                    │
├─────────────────────────────────────────────────────────────┤
│  SPI通信   │  AT命令    │  MQTT协议  │  WiFi管理  │  错误处理  │
├─────────────────────────────────────────────────────────────┤
│                      硬件抽象层                              │
├─────────────────────────────────────────────────────────────┤
│    GPIO控制    │    SPI接口    │    定时器    │    中断处理    │
└─────────────────────────────────────────────────────────────┘
```

### 4.2 状态机图

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> WIFI_CONNECTING : ConnectWiFi()
    WIFI_CONNECTING --> WIFI_CONNECTED : WiFi连接成功
    WIFI_CONNECTING --> ERROR : WiFi连接失败
    WIFI_CONNECTED --> MQTT_CONNECTING : ConnectMQTT()
    MQTT_CONNECTING --> MQTT_CONNECTED : MQTT连接成功
    MQTT_CONNECTING --> WIFI_CONNECTED : MQTT连接失败
    MQTT_CONNECTED --> UPLOADING : 有数据上传
    UPLOADING --> MQTT_CONNECTED : 上传完成
    ERROR --> IDLE : Reset()
    WIFI_CONNECTED --> IDLE : Disconnect()
    MQTT_CONNECTED --> WIFI_CONNECTED : MQTT断开
```

### 4.3 资源占用分析

#### 4.3.1 内存占用

| 资源类型 | 大小 | 说明 |
|----------|------|------|
| 代码空间 | ~15KB | 包含应用层和驱动层 |
| RAM占用 | ~3KB | 缓冲区和控制结构 |
| 任务栈 | 512字节 | ESP8266主任务栈 |
| 队列内存 | ~2KB | 上传队列和消息队列 |
| 配置存储 | ~1KB | 配置文件存储 |

#### 4.3.2 GPIO占用

| 引脚 | 功能 | 配置 |
|------|------|------|
| PB12 | SPI2_CS | 推挽输出 |
| PB13 | SPI2_SCK | 复用推挽输出 |
| PB14 | SPI2_MISO | 浮空输入 |
| PB15 | SPI2_MOSI | 复用推挽输出 |
| PA8 | ESP_RST | 推挽输出 |
| PA9 | ESP_EN | 推挽输出 |
| PA10 | ESP_READY | 浮空输入 |

#### 4.3.3 外设占用

- **SPI2**：ESP8266通信接口
- **定时器**：超时检测和心跳维护
- **DMA**：可选，用于SPI数据传输加速

## 5. 配置与移植指南

### 5.1 硬件配置

#### 5.1.1 电路连接

```
STM32F103          ESP8266模块
─────────          ──────────
PB12 (CS)    ───── CS
PB13 (SCK)   ───── SCK
PB14 (MISO)  ───── MISO
PB15 (MOSI)  ───── MOSI
PA8  (RST)   ───── RST
PA9  (EN)    ───── EN
PA10 (READY) ───── READY
3.3V         ───── VCC
GND          ───── GND
```

#### 5.1.2 电源要求

- **工作电压**：3.3V ±5%
- **工作电流**：平均80mA，峰值300mA
- **建议电源**：使用LDO稳压器，输出电流≥500mA

### 5.2 软件配置

#### 5.2.1 时钟配置

确保系统时钟配置正确：

```c
// 系统时钟：72MHz
// APB1时钟：36MHz (SPI2时钟源)
// SPI2时钟：36MHz/16 = 2.25MHz
```

#### 5.2.2 FreeRTOS配置

在`FreeRTOSConfig.h`中确保以下配置：

```c
#define configUSE_PREEMPTION                1
#define configUSE_IDLE_HOOK                 0
#define configUSE_TICK_HOOK                 0
#define configCPU_CLOCK_HZ                  72000000
#define configTICK_RATE_HZ                  1000
#define configMAX_PRIORITIES                5
#define configMINIMAL_STACK_SIZE            128
#define configTOTAL_HEAP_SIZE               8192
#define configUSE_QUEUE                     1
#define configUSE_TIMERS                    1
```

### 5.3 移植说明

#### 5.3.1 移植到其他STM32芯片

1. **修改引脚定义**：根据目标芯片调整GPIO和SPI引脚
2. **调整时钟配置**：根据目标芯片的时钟树调整SPI时钟
3. **检查外设可用性**：确保目标芯片有足够的SPI、GPIO和定时器资源

#### 5.3.2 移植到其他RTOS

1. **任务管理**：替换FreeRTOS任务API为目标RTOS的API
2. **队列管理**：替换队列和信号量API
3. **内存管理**：调整内存分配策略
4. **时间管理**：替换延时和时间戳函数

#### 5.3.3 移植到裸机系统

1. **移除RTOS依赖**：将任务改为状态机实现
2. **实现调度器**：使用定时器中断实现简单调度
3. **内存管理**：使用静态内存分配
4. **同步机制**：使用标志位替代队列和信号量

## 6. 依赖与约束

### 6.1 芯片型号要求

#### 6.1.1 支持的STM32芯片

- **STM32F103系列**：推荐STM32F103RCT6或更高配置
- **最小配置要求**：
  - Flash：≥256KB
  - RAM：≥48KB
  - SPI接口：≥1个
  - GPIO：≥7个

#### 6.1.2 ESP8266模块要求

- **支持的模块**：ESP8266-01S, ESP8266-12E, ESP8266-12F
- **固件版本**：AT固件v1.6.2或更高
- **SPI接口**：支持SPI Slave模式

### 6.2 库版本依赖

#### 6.2.1 STM32标准库

- **版本要求**：STM32F10x_StdPeriph_Lib_V3.5.0或更高
- **必需模块**：
  - RCC (复位和时钟控制)
  - GPIO (通用输入输出)
  - SPI (串行外设接口)
  - NVIC (嵌套向量中断控制器)

#### 6.2.2 FreeRTOS

- **版本要求**：FreeRTOS v10.0.0或更高
- **必需功能**：
  - 任务管理
  - 队列管理
  - 定时器管理
  - 内存管理

### 6.3 资源约束

#### 6.3.1 硬件资源约束

| 资源 | 需求 | 说明 |
|------|------|------|
| SPI接口 | 1个 | 用于ESP8266通信 |
| GPIO | 7个 | SPI信号线和控制信号 |
| 定时器 | 1个 | 超时检测和心跳 |
| 中断 | 2个 | SPI中断和定时器中断 |
| DMA通道 | 2个 | 可选，用于SPI传输加速 |

#### 6.3.2 软件资源约束

| 资源 | 需求 | 说明 |
|------|------|------|
| 任务优先级 | 1个 | ESP8266主任务 |
| 队列 | 2个 | 上传队列和命令队列 |
| 信号量 | 3个 | SPI互斥、状态同步 |
| 定时器 | 2个 | 超时检测、心跳维护 |
| 堆内存 | 4KB | 动态内存分配 |

#### 6.3.3 性能约束

- **SPI速度**：最大4.5MHz，推荐2.25MHz
- **数据吞吐量**：最大1KB/s持续传输
- **响应时间**：AT命令响应<1秒
- **重连时间**：网络断线重连<30秒
- **内存使用**：总内存占用<8KB

### 6.4 使用限制

#### 6.4.1 网络环境限制

- **WiFi标准**：仅支持802.11 b/g/n
- **加密方式**：支持WPA/WPA2，不支持WEP
- **频段**：仅支持2.4GHz频段
- **信道**：支持1-13信道

#### 6.4.2 MQTT协议限制

- **协议版本**：MQTT v3.1.1
- **QoS等级**：支持0、1、2级
- **消息大小**：单条消息最大1KB
- **主题长度**：最大64字符
- **连接数**：单个MQTT连接

#### 6.4.3 并发限制

- **同时连接**：仅支持单个WiFi连接
- **并发上传**：队列最大32个数据项
- **任务数量**：建议不超过1个ESP8266相关任务
- **中断嵌套**：SPI中断优先级应低于系统关键中断

---

**文档版本**：v1.0.0  
**最后更新**：2025-01-15  
**维护团队**：环境检测报警系统开发团队  
**技术支持**：请联系项目维护团队获取技术支持