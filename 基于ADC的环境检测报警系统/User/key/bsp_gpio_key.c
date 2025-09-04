/**
 * @file    bsp_gpio_key.c
 * @brief   GPIO按键驱动模块 - 实现文件
 * @author  环境检测系统开发组
 * @date    2025-01-15
 * @version v1.0.0
 */

/* 包含文件 */
#include "bsp_gpio_key.h"

/* 私有宏定义 */
#define KEY_DEBOUNCE_TIME   20      // 消抖时间(ms)

/* 私有变量 */
static uint32_t s_key_debounce_time = 0;

/* 私有函数声明 */
static void Delay_ms(uint32_t ms);

/**
 * @brief   简单延时函数
 * @param   ms: 延时毫秒数
 * @retval  None
 * @note    简单的延时实现，用于按键消抖
 */
static void Delay_ms(uint32_t ms)
{
    uint32_t i, j;
    for(i = 0; i < ms; i++) {
        for(j = 0; j < 8000; j++) {
            __NOP();
        }
    }
}

/**
 * @brief   初始化按键GPIO
 * @param   None
 * @retval  None
 * @note    配置按键GPIO为浮空输入模式
 */
void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 使能按键GPIO时钟
    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK_PORT, ENABLE);
    RCC_APB2PeriphClockCmd(KEY2_GPIO_CLK_PORT, ENABLE);
    
    // 配置KEY1
    GPIO_InitStructure.GPIO_Pin = KEY1_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);
    
    // 配置KEY2
    GPIO_InitStructure.GPIO_Pin = KEY2_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);
}

/**
 * @brief   扫描按键状态
 * @param   GPIOx: GPIO端口
 * @param   GPIO_Pin: GPIO引脚
 * @param   key_presstatus: 按键触发电平
 * @retval  KEY_Status_t: 按键状态
 * @note    带消抖功能的按键扫描
 */
KEY_Status_t KEY_Scan(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin, KEY_TriggerLevel_t key_presstatus)
{
    static uint8_t key_state = 0;
    
    // 检测按键是否按下
    if(key_presstatus == KEY_LOW_TRIGGER) {
        // 低电平触发
        if(GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == Bit_RESET) {
            if(key_state == 0) {
                key_state = 1;
                Delay_ms(KEY_DEBOUNCE_TIME);  // 消抖延时
                if(GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == Bit_RESET) {
                    return KEY_DOWN;
                }
            }
        } else {
            key_state = 0;
        }
    } else {
        // 高电平触发
        if(GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == Bit_SET) {
            if(key_state == 0) {
                key_state = 1;
                Delay_ms(KEY_DEBOUNCE_TIME);  // 消抖延时
                if(GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == Bit_SET) {
                    return KEY_DOWN;
                }
            }
        } else {
            key_state = 0;
        }
    }
    
    return KEY_UP;
}

/**
 * @brief   初始化按键模块
 * @param   None
 * @retval  None
 * @note    完整的按键模块初始化
 */
void KEY_Init(void)
{
    // 初始化按键GPIO
    KEY_GPIO_Config();
    
    // 初始化私有变量
    s_key_debounce_time = 0;
}

/* 文件结束 */