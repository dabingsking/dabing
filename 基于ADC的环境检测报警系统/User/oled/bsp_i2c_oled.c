/**
 * @file    bsp_i2c_oled.c
 * @brief   OLED显示驱动实现文件 - 基于I2C通信的SSD1306控制器
 * @author  Trae AI Assistant
 * @date    2025-01-17
 * @version v1.0.0
 * @note    适配环境检测系统，基于桌面小摆件项目代码修改
 *          I2C接口：I2C2(PC10/PC11)，避免与原项目按键引脚冲突
 *          移除debug和usart模块依赖，增加环境检测专用显示函数
 */

/* 包含文件 */
#include "oled/bsp_i2c_oled.h"
#include "i2c/bsp_i2c.h"
#include "fonts/bsp_fonts.h"
#include "delay/bsp_delay.h"

/* 私有变量 */
static uint8_t s_oledInitialized = 0;    // OLED初始化状态
static uint8_t s_oledDisplayOn = 1;      // OLED显示状态
static uint8_t s_currentPage = 0;        // 当前页
static uint8_t s_currentColumn = 0;      // 当前列

/* 私有函数声明 */
static uint8_t OLED_WriteCommand(uint8_t command);
static uint8_t OLED_WriteData(uint8_t data);
static void OLED_SetPosition(uint8_t page, uint8_t column);
static void OLED_WriteChar_6x8(uint8_t page, uint8_t column, uint8_t ch);
static void OLED_WriteChar_8x16(uint8_t page, uint8_t column, uint8_t ch);
static void OLED_WriteChinese_16x16(uint8_t page, uint8_t column, uint8_t index);

/**
 * @brief   检测OLED从设备
 * @param   None
 * @retval  OLED_OK: 检测成功
 *          OLED_ERROR: 检测失败
 * @note    通过I2C地址扫描检测OLED设备是否存在
 */
OLED_StatusTypeDef OLED_CheckDevice(void)
{
    uint8_t result;
    
    /* 检查I2C总线状态 */
    if (IIC_GetBusStatus() != IIC_BUS_IDLE) {
        IIC_BusReset();
        Delay_ms(10);
    }
    
    /* 检测OLED设备 */
    result = IIC_CheckDevice(OLED_ADDRESS);
    
    if (result == IIC_SUCCESS) {
        return OLED_OK;
    } else {
        return OLED_ERROR;
    }
}

/**
 * @brief   向OLED写入单个字节（命令或数据）
 * @param   data: 要写入的数据
 * @param   cmd: 命令/数据标志 (OLED_CMD/OLED_DATA)
 * @retval  OLED_OK: 写入成功
 *          OLED_ERROR: 写入失败
 * @note    通过I2C接口向OLED发送单字节数据
 */
OLED_StatusTypeDef OLED_WriteByte(uint8_t data, uint8_t cmd)
{
    uint8_t control_byte;
    uint8_t result;
    
    /* 设置控制字节 */
    if (cmd == OLED_CMD) {
        control_byte = 0x00;  // 命令模式
    } else {
        control_byte = 0x40;  // 数据模式
    }
    
    /* 发送起始信号 */
    IIC_Start();
    
    /* 发送设备地址（写模式） */
    result = IIC_AddressMatching(OLED_ADDRESS, IIC_WRITE);
    if (result != IIC_SUCCESS) {
        IIC_Stop();
        return OLED_ERROR;
    }
    
    /* 发送控制字节 */
    result = IIC_SendData(control_byte);
    if (result != IIC_SUCCESS) {
        IIC_Stop();
        return OLED_ERROR;
    }
    
    /* 发送数据字节 */
    result = IIC_SendData(data);
    if (result != IIC_SUCCESS) {
        IIC_Stop();
        return OLED_ERROR;
    }
    
    /* 发送停止信号 */
    IIC_Stop();
    
    return OLED_OK;
}

/**
 * @brief   向OLED写入多个字节
 * @param   pData: 数据缓冲区指针
 * @param   size: 数据长度
 * @param   cmd: 命令/数据标志 (OLED_CMD/OLED_DATA)
 * @retval  OLED_OK: 写入成功
 *          OLED_ERROR: 写入失败
 * @note    批量写入数据，提高传输效率
 */
OLED_StatusTypeDef OLED_WriteBuffer(uint8_t *pData, uint16_t size, uint8_t cmd)
{
    uint8_t control_byte;
    uint8_t result;
    uint16_t i;
    
    if (pData == NULL || size == 0) {
        return OLED_ERROR;
    }
    
    /* 设置控制字节 */
    if (cmd == OLED_CMD) {
        control_byte = 0x00;  // 命令模式
    } else {
        control_byte = 0x40;  // 数据模式
    }
    
    /* 发送起始信号 */
    IIC_Start();
    
    /* 发送设备地址（写模式） */
    result = IIC_AddressMatching(OLED_ADDRESS, IIC_WRITE);
    if (result != IIC_SUCCESS) {
        IIC_Stop();
        return OLED_ERROR;
    }
    
    /* 发送控制字节 */
    result = IIC_SendData(control_byte);
    if (result != IIC_SUCCESS) {
        IIC_Stop();
        return OLED_ERROR;
    }
    
    /* 批量发送数据 */
    for (i = 0; i < size; i++) {
        result = IIC_SendData(pData[i]);
        if (result != IIC_SUCCESS) {
            IIC_Stop();
            return OLED_ERROR;
        }
    }
    
    /* 发送停止信号 */
    IIC_Stop();
    
    return OLED_OK;
}

/**
 * @brief   设置OLED光标位置
 * @param   page: 页地址 (0-7)
 * @param   column: 列地址 (0-127)
 * @retval  None
 * @note    设置OLED显示的起始位置
 */
void OLED_SetPos(uint8_t page, uint8_t column)
{
    /* 设置页地址 */
    OLED_WriteByte(0xB0 + page, OLED_CMD);
    
    /* 设置列地址低4位 */
    OLED_WriteByte(column & 0x0F, OLED_CMD);
    
    /* 设置列地址高4位 */
    OLED_WriteByte(((column & 0xF0) >> 4) | 0x10, OLED_CMD);
    
    /* 更新当前位置 */
    s_currentPage = page;
    s_currentColumn = column;
}

/**
 * @brief   清空OLED屏幕
 * @param   None
 * @retval  None
 * @note    将整个屏幕填充为0（黑色）
 */
void OLED_Clear(void)
{
    uint8_t page, column;
    
    for (page = 0; page < OLED_PAGE_SIZE; page++) {
        OLED_SetPos(page, 0);
        for (column = 0; column < OLED_COLUMN_SIZE; column++) {
            OLED_WriteByte(0x00, OLED_DATA);
        }
    }
    
    /* 重置光标位置 */
    OLED_SetPos(0, 0);
}

/**
 * @brief   填充OLED屏幕
 * @param   data: 填充数据
 * @retval  None
 * @note    将整个屏幕填充为指定数据
 */
void OLED_Fill(uint8_t data)
{
    uint8_t page, column;
    
    for (page = 0; page < OLED_PAGE_SIZE; page++) {
        OLED_SetPos(page, 0);
        for (column = 0; column < OLED_COLUMN_SIZE; column++) {
            OLED_WriteByte(data, OLED_DATA);
        }
    }
    
    /* 重置光标位置 */
    OLED_SetPos(0, 0);
}

/**
 * @brief   初始化OLED显示屏
 * @param   None
 * @retval  OLED_OK: 初始化成功
 *          OLED_ERROR: 初始化失败
 * @note    配置OLED控制器的各项参数
 */
OLED_StatusTypeDef OLED_Init(void)
{
    /* 初始化I2C接口 */
    IIC_Init();
    
    /* 延时等待OLED上电稳定 */
    Delay_ms(100);
    
    /* 检测OLED设备 */
    if (OLED_CheckDevice() != OLED_OK) {
        return OLED_ERROR;
    }
    
    /* OLED初始化序列 */
    OLED_WriteByte(0xAE, OLED_CMD);  // 关闭显示
    OLED_WriteByte(0x20, OLED_CMD);  // 设置内存寻址模式
    OLED_WriteByte(0x10, OLED_CMD);  // 00,水平寻址模式;01,垂直寻址模式;10,页寻址模式(RESET);11,无效
    OLED_WriteByte(0xB0, OLED_CMD);  // 设置页起始地址为0
    OLED_WriteByte(0xC8, OLED_CMD);  // 设置COM扫描方向
    OLED_WriteByte(0x00, OLED_CMD);  // 设置低列地址
    OLED_WriteByte(0x10, OLED_CMD);  // 设置高列地址
    OLED_WriteByte(0x40, OLED_CMD);  // 设置起始行地址
    OLED_WriteByte(0x81, OLED_CMD);  // 设置对比度控制寄存器
    OLED_WriteByte(0xFF, OLED_CMD);  // 设置对比度值(0x00-0xFF)
    OLED_WriteByte(0xA1, OLED_CMD);  // 设置段重定向
    OLED_WriteByte(0xA6, OLED_CMD);  // 设置正常显示
    OLED_WriteByte(0xA8, OLED_CMD);  // 设置多路复用率
    OLED_WriteByte(0x3F, OLED_CMD);  // 1/64 duty
    OLED_WriteByte(0xA4, OLED_CMD);  // 0xa4,输出遵循RAM内容;0xa5,输出忽略RAM内容
    OLED_WriteByte(0xD3, OLED_CMD);  // 设置显示偏移
    OLED_WriteByte(0x00, OLED_CMD);  // 无偏移
    OLED_WriteByte(0xD5, OLED_CMD);  // 设置时钟分频因子,震荡频率
    OLED_WriteByte(0xF0, OLED_CMD);  // 设置分频因子,高4bit是震荡频率，低4bit是分频因子
    OLED_WriteByte(0xD9, OLED_CMD);  // 设置预充电周期
    OLED_WriteByte(0x22, OLED_CMD);  // [3:0],PHASE 1;[7:4],PHASE 2;
    OLED_WriteByte(0xDA, OLED_CMD);  // 设置COM硬件引脚配置
    OLED_WriteByte(0x12, OLED_CMD);  // [5:4]配置
    OLED_WriteByte(0xDB, OLED_CMD);  // 设置VCOMH 电压倍率
    OLED_WriteByte(0x20, OLED_CMD);  // [6:4] 000,0.65*vcc;001,0.77*vcc;011,0.83*vcc;
    OLED_WriteByte(0x8D, OLED_CMD);  // 电荷泵设置
    OLED_WriteByte(0x14, OLED_CMD);  // bit2，开启/关闭
    OLED_WriteByte(0xAF, OLED_CMD);  // 开启显示
    
    /* 清屏 */
    OLED_Clear();
    
    /* 设置初始化标志 */
    s_oledInitialized = 1;
    s_oledDisplayOn = 1;
    
    return OLED_OK;
}

/**
 * @brief   OLED休眠
 * @param   None
 * @retval  None
 * @note    关闭OLED显示，降低功耗
 */
void OLED_Sleep(void)
{
    OLED_WriteByte(0xAE, OLED_CMD);  // 关闭显示
    OLED_WriteByte(0x8D, OLED_CMD);  // 电荷泵设置
    OLED_WriteByte(0x10, OLED_CMD);  // 关闭电荷泵
    
    s_oledDisplayOn = 0;
}

/**
 * @brief   OLED唤醒
 * @param   None
 * @retval  None
 * @note    重新开启OLED显示
 */
void OLED_WakeUp(void)
{
    OLED_WriteByte(0x8D, OLED_CMD);  // 电荷泵设置
    OLED_WriteByte(0x14, OLED_CMD);  // 开启电荷泵
    OLED_WriteByte(0xAF, OLED_CMD);  // 开启显示
    
    s_oledDisplayOn = 1;
}

/**
 * @brief   显示6x8字符
 * @param   page: 页地址 (0-7)
 * @param   column: 列地址 (0-127)
 * @param   ch: 要显示的字符
 * @retval  None
 * @note    在指定位置显示6x8大小的ASCII字符
 */
void OLED_ShowChar_6x8(uint8_t page, uint8_t column, uint8_t ch)
{
    uint8_t i;
    
    if (!s_oledInitialized || !s_oledDisplayOn) {
        return;
    }
    
    if (page >= OLED_PAGE_SIZE || column >= OLED_COLUMN_SIZE) {
        return;
    }
    
    /* 设置显示位置 */
    OLED_SetPos(page, column);
    
    /* 显示字符点阵 */
    for (i = 0; i < 6; i++) {
        if (ch >= 32 && ch <= 126) {
            OLED_WriteByte(ascll_code_6x8[ch - 32][i], OLED_DATA);
        } else {
            OLED_WriteByte(0x00, OLED_DATA);  // 不支持的字符显示空白
        }
    }
}

/**
 * @brief   显示8x16字符
 * @param   page: 页地址 (0-7)
 * @param   column: 列地址 (0-127)
 * @param   ch: 要显示的字符
 * @retval  None
 * @note    在指定位置显示8x16大小的ASCII字符，占用2页
 */
void OLED_ShowChar_8x16(uint8_t page, uint8_t column, uint8_t ch)
{
    uint8_t i;
    
    if (!s_oledInitialized || !s_oledDisplayOn) {
        return;
    }
    
    if (page >= (OLED_PAGE_SIZE - 1) || column >= OLED_COLUMN_SIZE) {
        return;
    }
    
    /* 显示字符上半部分 */
    OLED_SetPos(page, column);
    for (i = 0; i < 8; i++) {
        if (ch >= 32 && ch <= 126) {
            OLED_WriteByte(ascll_code_8x16[ch - 32][i], OLED_DATA);
        } else {
            OLED_WriteByte(0x00, OLED_DATA);
        }
    }
    
    /* 显示字符下半部分 */
    OLED_SetPos(page + 1, column);
    for (i = 0; i < 8; i++) {
        if (ch >= 32 && ch <= 126) {
            OLED_WriteByte(ascll_code_8x16[ch - 32][i + 8], OLED_DATA);
        } else {
            OLED_WriteByte(0x00, OLED_DATA);
        }
    }
}

/**
 * @brief   显示16x16中文字符
 * @param   page: 页地址 (0-7)
 * @param   column: 列地址 (0-127)
 * @param   index: 中文字符索引
 * @retval  None
 * @note    在指定位置显示16x16大小的中文字符，占用2页
 */
void OLED_ShowChinese_16x16(uint8_t page, uint8_t column, uint8_t index)
{
    uint8_t i;
    
    if (!s_oledInitialized || !s_oledDisplayOn) {
        return;
    }
    
    if (page >= (OLED_PAGE_SIZE - 1) || column >= OLED_COLUMN_SIZE) {
        return;
    }
    
    /* 显示中文字符上半部分 */
    OLED_SetPos(page, column);
    for (i = 0; i < 16; i++) {
        OLED_WriteByte(chinese_library_16x16[index][i], OLED_DATA);
    }
    
    /* 显示中文字符下半部分 */
    OLED_SetPos(page + 1, column);
    for (i = 0; i < 16; i++) {
        OLED_WriteByte(chinese_library_16x16[index][i + 16], OLED_DATA);
    }
}

/**
 * @brief   显示字符串
 * @param   page: 页地址 (0-7)
 * @param   column: 列地址 (0-127)
 * @param   str: 要显示的字符串
 * @param   font: 字体大小 (OLED_FONT_6x8/OLED_FONT_8x16)
 * @retval  None
 * @note    在指定位置显示ASCII字符串
 */
void OLED_ShowString(uint8_t page, uint8_t column, const char *str, OLED_FontSize_t font)
{
    uint8_t pos = column;
    
    if (!s_oledInitialized || !s_oledDisplayOn || str == NULL) {
        return;
    }
    
    while (*str != '\0') {
        if (font == OLED_FONT_6x8) {
            if (pos > (OLED_COLUMN_SIZE - 6)) {
                break;  // 超出显示范围
            }
            OLED_ShowChar_6x8(page, pos, *str);
            pos += 6;
        } else if (font == OLED_FONT_8x16) {
            if (pos > (OLED_COLUMN_SIZE - 8)) {
                break;  // 超出显示范围
            }
            OLED_ShowChar_8x16(page, pos, *str);
            pos += 8;
        }
        str++;
    }
}

/**
 * @brief   显示数字
 * @param   page: 页地址 (0-7)
 * @param   column: 列地址 (0-127)
 * @param   num: 要显示的数字
 * @param   len: 显示长度
 * @param   font: 字体大小 (OLED_FONT_6x8/OLED_FONT_8x16)
 * @retval  None
 * @note    在指定位置显示数字，支持指定显示长度
 */
void OLED_ShowNumber(uint8_t page, uint8_t column, uint32_t num, uint8_t len, OLED_FontSize_t font)
{
    uint8_t i;
    uint8_t temp;
    uint8_t pos = column;
    uint8_t char_width = (font == OLED_FONT_6x8) ? 6 : 8;
    
    if (!s_oledInitialized || !s_oledDisplayOn) {
        return;
    }
    
    for (i = 0; i < len; i++) {
        temp = (num / (uint32_t)pow(10, len - 1 - i)) % 10;
        
        if (font == OLED_FONT_6x8) {
            OLED_ShowChar_6x8(page, pos, temp + '0');
        } else {
            OLED_ShowChar_8x16(page, pos, temp + '0');
        }
        
        pos += char_width;
        
        if (pos >= OLED_COLUMN_SIZE) {
            break;
        }
    }
}

/**
 * @brief   显示位图
 * @param   page: 页地址 (0-7)
 * @param   column: 列地址 (0-127)
 * @param   pBitmap: 位图数据指针
 * @param   width: 位图宽度
 * @param   height: 位图高度
 * @retval  None
 * @note    在指定位置显示位图数据
 */
void OLED_ShowBitmap(uint8_t page, uint8_t column, const uint8_t *pBitmap, uint8_t width, uint8_t height)
{
    uint8_t i, j;
    uint8_t pages = (height + 7) / 8;  // 计算需要的页数
    
    if (!s_oledInitialized || !s_oledDisplayOn || pBitmap == NULL) {
        return;
    }
    
    if (page + pages > OLED_PAGE_SIZE || column + width > OLED_COLUMN_SIZE) {
        return;
    }
    
    for (i = 0; i < pages; i++) {
        OLED_SetPos(page + i, column);
        for (j = 0; j < width; j++) {
            OLED_WriteByte(pBitmap[i * width + j], OLED_DATA);
        }
    }
}

/* 环境检测系统专用显示函数 */

/**
 * @brief   显示系统标题
 * @param   None
 * @retval  None
 * @note    在屏幕顶部显示"环境检测系统"标题
 */
void OLED_ShowTitle(void)
{
    OLED_Clear();
    
    /* 显示"环境检测系统" */
    OLED_ShowString(0, 16, "Environment Monitor", OLED_FONT_6x8);
    OLED_ShowString(2, 32, "System", OLED_FONT_8x16);
}

/**
 * @brief   显示气体浓度
 * @param   gasType: 气体类型字符串
 * @param   concentration: 浓度值
 * @param   unit: 单位字符串
 * @param   line: 显示行 (0-3)
 * @retval  None
 * @note    显示气体传感器检测到的浓度值
 */
void OLED_ShowGasConcentration(const char *gasType, float concentration, const char *unit, uint8_t line)
{
    char buffer[32];
    uint8_t page = line * 2;
    
    if (page >= OLED_PAGE_SIZE - 1) {
        return;
    }
    
    /* 格式化显示字符串 */
    snprintf(buffer, sizeof(buffer), "%.2f%s", concentration, unit);
    
    /* 显示气体类型 */
    OLED_ShowString(page, 0, gasType, OLED_FONT_6x8);
    
    /* 显示浓度值 */
    OLED_ShowString(page, 48, buffer, OLED_FONT_6x8);
}

/**
 * @brief   显示报警状态
 * @param   alarmStatus: 报警状态 (0:正常, 1:报警)
 * @param   alarmLevel: 报警级别 (1-3)
 * @retval  None
 * @note    在屏幕右上角显示报警状态
 */
void OLED_ShowAlarmStatus(uint8_t alarmStatus, uint8_t alarmLevel)
{
    if (alarmStatus) {
        /* 显示报警图标 */
        OLED_ShowBitmap(0, 112, alarm_icon, 16, 16);
        
        /* 显示报警级别 */
        OLED_ShowChar_6x8(1, 120, '0' + alarmLevel);
    } else {
        /* 清除报警显示区域 */
        OLED_SetPos(0, 112);
        for (uint8_t i = 0; i < 16; i++) {
            OLED_WriteByte(0x00, OLED_DATA);
        }
        OLED_SetPos(1, 112);
        for (uint8_t i = 0; i < 16; i++) {
            OLED_WriteByte(0x00, OLED_DATA);
        }
    }
}

/**
 * @brief   显示WiFi连接状态
 * @param   connected: 连接状态 (0:未连接, 1:已连接)
 * @param   signalStrength: 信号强度 (0-4)
 * @retval  None
 * @note    在屏幕左上角显示WiFi状态
 */
void OLED_ShowWiFiStatus(uint8_t connected, uint8_t signalStrength)
{
    if (connected) {
        /* 显示WiFi图标 */
        OLED_ShowBitmap(0, 0, wifi_icon, 16, 16);
        
        /* 显示信号强度 */
        OLED_ShowChar_6x8(1, 8, '0' + signalStrength);
    } else {
        /* 显示断开状态 */
        OLED_ShowString(0, 0, "WiFi:OFF", OLED_FONT_6x8);
    }
}

/**
 * @brief   显示系统时间
 * @param   hour: 小时 (0-23)
 * @param   minute: 分钟 (0-59)
 * @param   second: 秒 (0-59)
 * @retval  None
 * @note    在屏幕底部显示当前时间
 */
void OLED_ShowSystemTime(uint8_t hour, uint8_t minute, uint8_t second)
{
    char timeStr[16];
    
    /* 格式化时间字符串 */
    snprintf(timeStr, sizeof(timeStr), "%02d:%02d:%02d", hour, minute, second);
    
    /* 在底部显示时间 */
    OLED_ShowString(7, 64, timeStr, OLED_FONT_6x8);
}

/**
 * @brief   显示温湿度
 * @param   temperature: 温度值
 * @param   humidity: 湿度值
 * @retval  None
 * @note    显示温度和湿度信息
 */
void OLED_ShowTemperatureHumidity(float temperature, float humidity)
{
    char buffer[16];
    
    /* 显示温度 */
    OLED_ShowBitmap(4, 0, temperature_icon, 16, 16);
    snprintf(buffer, sizeof(buffer), "%.1f", temperature);
    OLED_ShowString(4, 20, buffer, OLED_FONT_6x8);
    OLED_ShowChinese_16x16(4, 50, 14);  // 显示"℃"
    
    /* 显示湿度 */
    OLED_ShowBitmap(6, 0, humidity_icon, 16, 16);
    snprintf(buffer, sizeof(buffer), "%.1f%%", humidity);
    OLED_ShowString(6, 20, buffer, OLED_FONT_6x8);
}

/**
 * @brief   获取OLED初始化状态
 * @param   None
 * @retval  1: 已初始化, 0: 未初始化
 * @note    用于检查OLED是否已正确初始化
 */
uint8_t OLED_GetInitStatus(void)
{
    return s_oledInitialized;
}

/**
 * @brief   获取OLED显示状态
 * @param   None
 * @retval  1: 显示开启, 0: 显示关闭
 * @note    用于检查OLED显示是否开启
 */
uint8_t OLED_GetDisplayStatus(void)
{
    return s_oledDisplayOn;
}

/**
 * @brief   设置OLED对比度
 * @param   contrast: 对比度值 (0x00-0xFF)
 * @retval  None
 * @note    调整OLED显示对比度
 */
void OLED_SetContrast(uint8_t contrast)
{
    OLED_WriteByte(0x81, OLED_CMD);      // 设置对比度控制寄存器
    OLED_WriteByte(contrast, OLED_CMD);  // 设置对比度值
}

/**
 * @brief   OLED显示开关控制
 * @param   on: 1-开启显示, 0-关闭显示
 * @retval  None
 * @note    控制OLED显示的开启和关闭
 */
void OLED_DisplayControl(uint8_t on)
{
    if (on) {
        OLED_WriteByte(0xAF, OLED_CMD);  // 开启显示
        s_oledDisplayOn = 1;
    } else {
        OLED_WriteByte(0xAE, OLED_CMD);  // 关闭显示
        s_oledDisplayOn = 0;
    }
}

/* 私有函数实现 */

/**
 * @brief   向OLED写入命令
 * @param   command: 命令字节
 * @retval  OLED_OK: 成功, OLED_ERROR: 失败
 * @note    私有函数，用于发送命令
 */
static uint8_t OLED_WriteCommand(uint8_t command)
{
    return OLED_WriteByte(command, OLED_CMD);
}

/**
 * @brief   向OLED写入数据
 * @param   data: 数据字节
 * @retval  OLED_OK: 成功, OLED_ERROR: 失败
 * @note    私有函数，用于发送数据
 */
static uint8_t OLED_WriteData(uint8_t data)
{
    return OLED_WriteByte(data, OLED_DATA);
}

/**
 * @brief   设置OLED位置
 * @param   page: 页地址
 * @param   column: 列地址
 * @retval  None
 * @note    私有函数，设置显示位置
 */
static void OLED_SetPosition(uint8_t page, uint8_t column)
{
    OLED_SetPos(page, column);
}

/**
 * @brief   写入6x8字符
 * @param   page: 页地址
 * @param   column: 列地址
 * @param   ch: 字符
 * @retval  None
 * @note    私有函数，写入6x8字符
 */
static void OLED_WriteChar_6x8(uint8_t page, uint8_t column, uint8_t ch)
{
    OLED_ShowChar_6x8(page, column, ch);
}

/**
 * @brief   写入8x16字符
 * @param   page: 页地址
 * @param   column: 列地址
 * @param   ch: 字符
 * @retval  None
 * @note    私有函数，写入8x16字符
 */
static void OLED_WriteChar_8x16(uint8_t page, uint8_t column, uint8_t ch)
{
    OLED_ShowChar_8x16(page, column, ch);
}

/**
 * @brief   写入16x16中文字符
 * @param   page: 页地址
 * @param   column: 列地址
 * @param   index: 字符索引
 * @retval  None
 * @note    私有函数，写入16x16中文字符
 */
static void OLED_WriteChinese_16x16(uint8_t page, uint8_t column, uint8_t index)
{
    OLED_ShowChinese_16x16(page, column, index);
}