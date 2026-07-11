#ifndef PWMGENERATION_H
#define PWMGENERATION_H

#include "ti_msp_dl_config.h"
#include <math.h>
#include <ti/devices/msp/msp.h>


#define LUT_SIZE 100
#define TIMER_CLOCK_HZ 32000000         // 定时器时钟频率
#define PWM_PERIOD_COUNT 64             // PWM周期计数值
#define PWM_INST PWM_0_INST             // PWM定时器实例
#define PWM_CC_INDEX DL_TIMER_CC_0_INDEX // 使用的PWM通道

/**
 * @brief 设置PWM占空比
 * @param duty 占空比值 (0.0 到 1.0)
 */
void setDuty(float duty);

/**
 * @brief 初始化查找表，将正弦波从[minVal, maxVal]映射到0~100%的占空比
 * @param minVal 正弦波的最小值
 * @param maxVal 正弦波的最大值
 */
void initSineTableFromValue(float minVal, float maxVal);


/**
 * @brief 设置SPWM模拟正弦波频率的函数
 */
void setSineFreq(uint32_t current_freq);

#endif // PWMGENERATION_H