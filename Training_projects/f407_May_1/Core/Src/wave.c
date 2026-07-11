#include "main.h"
#include "adc.h"
#include "dac.h"
#include "dma.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "arm_math.h"
#include "arm_const_structs.h"
#include "serial.h"
#include "calculation.h"

#define LUT_SIZE 100

uint16_t sine_table[LUT_SIZE];
uint16_t triangle_table[LUT_SIZE];
uint16_t square_table[LUT_SIZE];

/**
 * @brief 初始化查找表，将正弦波从[minVal, maxVal]映射到0~100%的占空比
 */
void initSineTableFromValue(float minVal, float maxVal)
{
    float amplitude = (maxVal - minVal) / 2.0f;
    float offset = (maxVal + minVal) / 2.0f;

    for (int i = 0; i < LUT_SIZE; i++) {
        float radians = 2.0f * 3.14159f * i / LUT_SIZE;
        float value = amplitude * sinf(radians) + offset;

        // 映射到 [0, 100] 占空比
        float duty = (value / (3.3f)) * 4095.0f; //这里算的是占空比的数值，不包括%
        if (duty > 4095.0f) duty = 4095.0f;
        if (duty < 0.0f) duty = 0.0f;

        sine_table[i] = duty; //这里算的是占空比的数值，不包括%
        //sine_table[i] = (uint16_t)((duty * PWM_PERIOD_COUNT) / 100.0f);
    }
}

/**
 * @brief 初始化三角波表，将三角波从[minVal, maxVal]映射到0~100%的占空比
 */
void initTriangleTableFromValue(float minVal, float maxVal)
{
    float amplitude = (maxVal - minVal) / 2.0f;
    float offset = (maxVal + minVal) / 2.0f;

    for (int i = 0; i < LUT_SIZE; i++) {
        // 计算三角波的值（线性上升和下降）
        float value;
        if (i < LUT_SIZE / 2) {
            value = offset + amplitude * (2.0f * i / LUT_SIZE);
        } else {
            value = offset + amplitude * (2.0f * (LUT_SIZE - i) / LUT_SIZE);
        }

        // 映射到 [0, 100] 占空比
        float duty = (value / 3.3f) * 4095.0f; // 映射到占空比的数值
        if (duty > 4095.0f) duty = 4095.0f;
        if (duty < 0.0f) duty = 0.0f;

        triangle_table[i] = duty; // 存储占空比的数值
    }
}

/**
 * @brief 初始化方波表，将方波从[minVal, maxVal]映射到0~100%的占空比
 */
void initSquareTableFromValue(float minVal, float maxVal)
{
    float minDuty = (minVal / 3.3f) * 4095.0f; // 最小占空比（低电平）
    float maxDuty = (maxVal / 3.3f) * 4095.0f; // 最大占空比（高电平）

    // 确保占空比在合理范围内
    if (minDuty < 0.0f) minDuty = 0.0f;
    if (maxDuty > 4095.0f) maxDuty = 4095.0f;

    for (int i = 0; i < LUT_SIZE; i++) {
        // 方波在半个周期内保持高电平，另半个周期保持低电平
        if (i < LUT_SIZE / 2) {
            square_table[i] = maxDuty;
        } else {
            square_table[i] = minDuty;
        }
    }
}

