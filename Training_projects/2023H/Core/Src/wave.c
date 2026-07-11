#include "main.h"
#include "stm32f4xx_it.h"
#include "arm_math.h"
#include "arm_const_structs.h"
#include "wave.h"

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