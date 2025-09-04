/**
 * @file    bsp_i2c.c
 * @brief   I2C底层驱动模块实现 - 适配环境检测系统OLED显示
 * @author  Trae AI Assistant
 * @date    2025-01-17
 * @version v1.0.0
 * @note    基于桌面小摆件项目适配，I2C接口从I2C1(PB6/PB7)改为I2C2(PC10/PC11)
 */

/* 包含文件 */
#include "bsp_i2c.h"

/* 私有变量 */
static uint32_t s_transferCount = 0;        // 传输计数器
static IIC_Status_t s_lastError = IIC_OK;   // 最后一次错误状态

/**
 * @brief   配置I2C相关的GPIO
 * @param   None
 * @retval  None
 * @note    配置PC10(SCL)和PC11(SDA)为复用开漏输出
 */
void IIC_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    /* 开启GPIO时钟 */
    RCC_APB2PeriphClockCmd(IIC_I2CX_SCL_GPIO_CLK | IIC_I2CX_SDA_GPIO_CLK, ENABLE);
    
    /* 配置SCL引脚 */
    GPIO_InitStructure.GPIO_Pin = IIC_I2CX_SCL_GPIO_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD;     // 复用开漏输出
    GPIO_Init(IIC_I2CX_SCL_GPIO_PORT, &GPIO_InitStructure);
    
    /* 配置SDA引脚 */
    GPIO_InitStructure.GPIO_Pin = IIC_I2CX_SDA_GPIO_PIN;
    GPIO_Init(IIC_I2CX_SDA_GPIO_PORT, &GPIO_InitStructure);
}

/**
 * @brief   配置I2C工作模式
 * @param   None
 * @retval  None
 * @note    配置I2C为主机模式，400kHz通信速度
 */
void IIC_Mode_Config(void)
{
    I2C_InitTypeDef I2C_InitStructure;
    
    /* 开启I2C时钟 */
    RCC_APB1PeriphClockCmd(IIC_I2CX_CLK, ENABLE);
    
    /* I2C配置 */
    I2C_InitStructure.I2C_Mode = I2C_Mode_I2C;                      // I2C模式
    I2C_InitStructure.I2C_DutyCycle = I2C_DutyCycle_2;              // 占空比2:1
    I2C_InitStructure.I2C_OwnAddress1 = IIC_I2CX_OWN_ADDRESS7;     // 主机地址
    I2C_InitStructure.I2C_Ack = I2C_Ack_Enable;                    // 使能应答
    I2C_InitStructure.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit; // 7位地址模式
    I2C_InitStructure.I2C_ClockSpeed = IIC_SPEED;                  // 通信速度
    
    I2C_Init(IIC_I2CX, &I2C_InitStructure);
    
    /* 使能I2C */
    I2C_Cmd(IIC_I2CX, ENABLE);
}

/**
 * @brief   I2C初始化
 * @param   None
 * @retval  None
 * @note    初始化I2C的GPIO和工作模式
 */
void IIC_Init(void)
{
    IIC_GPIO_Config();
    IIC_Mode_Config();
    
    /* 重置统计信息 */
    s_transferCount = 0;
    s_lastError = IIC_OK;
}

/**
 * @brief   I2C延时函数
 * @param   None
 * @retval  None
 * @note    简单的延时，用于时序控制
 */
void IIC_Delay(void)
{
    volatile uint16_t i = 10;
    while(i--);
}

/**
 * @brief   产生I2C起始信号
 * @param   None
 * @retval  None
 * @note    等待总线空闲后发送起始信号
 */
void IIC_Start(void)
{
    /* 等待总线空闲 */
    while(I2C_GetFlagStatus(IIC_I2CX, I2C_FLAG_BUSY));
    
    /* 产生起始信号 */
    I2C_GenerateSTART(IIC_I2CX, ENABLE);
    
    /* 等待起始信号产生完成 */
    while(!I2C_CheckEvent(IIC_I2CX, I2C_EVENT_MASTER_MODE_SELECT));
}

/**
 * @brief   产生I2C停止信号
 * @param   None
 * @retval  None
 * @note    发送停止信号并等待完成
 */
void IIC_Stop(void)
{
    /* 产生停止信号 */
    I2C_GenerateSTOP(IIC_I2CX, ENABLE);
    
    /* 等待停止信号产生完成 */
    while(I2C_GetFlagStatus(IIC_I2CX, I2C_FLAG_STOPF));
}

/**
 * @brief   发送一个数据字节
 * @param   data 要发送的数据
 * @retval  0-成功, 1-失败
 * @note    发送数据并等待应答
 */
uint8_t IIC_SendData(uint8_t data)
{
    uint32_t timeout = 0xFFFF;
    
    /* 发送数据 */
    I2C_SendData(IIC_I2CX, data);
    
    /* 等待数据发送完成 */
    while(!I2C_CheckEvent(IIC_I2CX, I2C_EVENT_MASTER_BYTE_TRANSMITTED))
    {
        if(--timeout == 0)
        {
            s_lastError = IIC_TIMEOUT;
            return 1;  // 超时失败
        }
    }
    
    s_transferCount++;
    return 0;  // 成功
}

/**
 * @brief   发送设备地址进行地址匹配
 * @param   address 设备地址
 * @param   direction 数据方向 (IIC_WRITE/IIC_READ)
 * @retval  0-成功, 1-失败
 * @note    发送7位设备地址和读写位
 */
uint8_t IIC_AddressMatching(uint8_t address, uint8_t direction)
{
    uint32_t timeout = 0xFFFF;
    
    if(direction == IIC_WRITE)
    {
        /* 发送设备地址+写位 */
        I2C_Send7bitAddress(IIC_I2CX, address, I2C_Direction_Transmitter);
        
        /* 等待地址发送完成 */
        while(!I2C_CheckEvent(IIC_I2CX, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED))
        {
            if(--timeout == 0)
            {
                s_lastError = IIC_TIMEOUT;
                return 1;  // 超时失败
            }
        }
    }
    else
    {
        /* 发送设备地址+读位 */
        I2C_Send7bitAddress(IIC_I2CX, address, I2C_Direction_Receiver);
        
        /* 等待地址发送完成 */
        while(!I2C_CheckEvent(IIC_I2CX, I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED))
        {
            if(--timeout == 0)
            {
                s_lastError = IIC_TIMEOUT;
                return 1;  // 超时失败
            }
        }
    }
    
    return 0;  // 成功
}

/**
 * @brief   检测I2C设备是否存在
 * @param   address 设备地址
 * @retval  IIC_Status_t 检测结果
 * @note    通过发送设备地址来检测设备是否响应
 */
IIC_Status_t IIC_CheckDevice(uint8_t address)
{
    uint8_t i;
    
    for(i = 0; i < CHECK_TIMES; i++)
    {
        IIC_Start();
        
        if(IIC_AddressMatching(address, IIC_WRITE) == 0)
        {
            IIC_Stop();
            s_lastError = IIC_OK;
            return IIC_OK;  // 设备响应
        }
        
        IIC_Stop();
        IIC_Delay();
    }
    
    s_lastError = IIC_DEVICE_NOT_FOUND;
    return IIC_DEVICE_NOT_FOUND;  // 设备未响应
}

/**
 * @brief   接收一个数据字节
 * @param   None
 * @retval  接收到的数据
 * @note    接收数据并发送应答信号
 */
uint8_t IIC_ReceiveData(void)
{
    uint32_t timeout = 0xFFFF;
    
    /* 等待数据接收完成 */
    while(!I2C_CheckEvent(IIC_I2CX, I2C_EVENT_MASTER_BYTE_RECEIVED))
    {
        if(--timeout == 0)
        {
            s_lastError = IIC_TIMEOUT;
            return 0xFF;  // 超时返回
        }
    }
    
    s_transferCount++;
    return I2C_ReceiveData(IIC_I2CX);
}

/**
 * @brief   发送应答信号
 * @param   None
 * @retval  None
 */
void IIC_SendAck(void)
{
    I2C_AcknowledgeConfig(IIC_I2CX, ENABLE);
}

/**
 * @brief   发送非应答信号
 * @param   None
 * @retval  None
 */
void IIC_SendNack(void)
{
    I2C_AcknowledgeConfig(IIC_I2CX, DISABLE);
}

/**
 * @brief   等待应答信号
 * @param   None
 * @retval  0-收到应答, 1-未收到应答
 */
uint8_t IIC_WaitAck(void)
{
    uint32_t timeout = 0xFFFF;
    
    while(I2C_GetFlagStatus(IIC_I2CX, I2C_FLAG_AF))
    {
        if(--timeout == 0)
        {
            s_lastError = IIC_TIMEOUT;
            return 1;  // 超时
        }
    }
    
    return 0;  // 收到应答
}

/**
 * @brief   检查I2C总线是否忙碌
 * @param   None
 * @retval  true-忙碌, false-空闲
 */
bool IIC_IsBusy(void)
{
    return I2C_GetFlagStatus(IIC_I2CX, I2C_FLAG_BUSY) ? true : false;
}

/**
 * @brief   复位I2C总线
 * @param   None
 * @retval  None
 * @note    软件复位I2C外设
 */
void IIC_BusReset(void)
{
    /* 禁用I2C */
    I2C_Cmd(IIC_I2CX, DISABLE);
    
    /* 软件复位 */
    I2C_SoftwareResetCmd(IIC_I2CX, ENABLE);
    I2C_SoftwareResetCmd(IIC_I2CX, DISABLE);
    
    /* 重新初始化 */
    IIC_Mode_Config();
    
    /* 重置错误状态 */
    s_lastError = IIC_OK;
}

/**
 * @brief   获取最后一次错误状态
 * @param   None
 * @retval  IIC_Status_t 错误状态
 */
IIC_Status_t IIC_GetLastError(void)
{
    return s_lastError;
}

/**
 * @brief   扫描I2C总线上的设备
 * @param   None
 * @retval  None
 * @note    扫描地址0x08-0x77范围内的设备（调试用）
 */
void IIC_ScanDevices(void)
{
    uint8_t address;
    
    for(address = 0x08; address < 0x78; address++)
    {
        if(IIC_CheckDevice(address << 1) == IIC_OK)
        {
            /* 找到设备，可以在这里添加调试输出 */
            // printf("Found device at address: 0x%02X\n", address);
        }
    }
}

/**
 * @brief   获取传输计数
 * @param   None
 * @retval  传输次数
 */
uint32_t IIC_GetTransferCount(void)
{
    return s_transferCount;
}

/**
 * @brief   重置传输计数
 * @param   None
 * @retval  None
 */
void IIC_ResetTransferCount(void)
{
    s_transferCount = 0;
}

