#include "ti_msp_dl_config.h"
#include <string.h>

#include "key.h"

// 定义一个宏来简化延时函数
#define DELAY_20MS() delay_cycles(20 * (32000000 / 1000))

// 函数：获取按键返回值
uint16_t Key_GetNum(void)
{
    static uint16_t currentKey = 0; // 静态变量保存当前按键状态
    uint32_t val;

    // 检测按键引脚的电平
    if (!DL_GPIO_readPins(GPIO_KEY_PORT, GPIO_KEY_PIN_KEY_S2_PIN)) // 检测 S2 按键
    {
        DELAY_20MS(); // 延时去抖
        if (!DL_GPIO_readPins(GPIO_KEY_PORT, GPIO_KEY_PIN_KEY_S2_PIN)) // 再次确认按键按下
        {
            while (!DL_GPIO_readPins(GPIO_KEY_PORT, GPIO_KEY_PIN_KEY_S2_PIN)); // 等待按键释放
            currentKey = 0; // 设置 currentKey 为 0
            DL_GPIO_setPins(GPIO_LED_PORT, GPIO_LED_PIN_LED_1_PIN); // 设置 LED 引脚为高电平
        }
    }

    else if (!DL_GPIO_readPins(GPIO_KEY_PORT, GPIO_KEY_PIN_KEY_1_PIN)) // 检测 KEY_1
    {
        DELAY_20MS(); // 延时去抖
        if (!DL_GPIO_readPins(GPIO_KEY_PORT, GPIO_KEY_PIN_KEY_1_PIN)) // 再次确认按键按下
        {
            while (!DL_GPIO_readPins(GPIO_KEY_PORT, GPIO_KEY_PIN_KEY_1_PIN)); // 等待按键释放
            currentKey = 1; // 设置 currentKey 为 1
        }
    }
    else if (!DL_GPIO_readPins(GPIO_KEY_PORT, GPIO_KEY_PIN_KEY_2_PIN)) // 检测 KEY_2
    {
        DELAY_20MS(); // 延时去抖
        if (!DL_GPIO_readPins(GPIO_KEY_PORT, GPIO_KEY_PIN_KEY_2_PIN)) // 再次确认按键按下
        {
            while (!DL_GPIO_readPins(GPIO_KEY_PORT, GPIO_KEY_PIN_KEY_2_PIN)); // 等待按键释放
            currentKey = 2; // 设置 currentKey 为 2
        }
    }
    else if (!DL_GPIO_readPins(GPIO_KEY_PORT, GPIO_KEY_PIN_KEY_3_PIN)) // 检测 KEY_3
    {
        DELAY_20MS(); // 延时去抖
        if (!DL_GPIO_readPins(GPIO_KEY_PORT, GPIO_KEY_PIN_KEY_3_PIN)) // 再次确认按键按下
        {
            while (!DL_GPIO_readPins(GPIO_KEY_PORT, GPIO_KEY_PIN_KEY_3_PIN)); // 等待按键释放
            currentKey = 3; // 设置 currentKey 为 3
        }
    }

    return currentKey; // 返回当前按键状态
}
