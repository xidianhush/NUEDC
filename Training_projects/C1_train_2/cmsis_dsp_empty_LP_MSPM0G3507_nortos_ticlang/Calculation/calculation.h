#ifndef __CALCULATION_H__
#define __CALCULATION_H__

#include "ti_msp_dl_config.h"
#include "arm_const_structs.h"
#include "arm_math.h"
#include <math.h>
#include <string.h>



/**
 * @brief 计算采集到的信号的峰峰值
 */
float calculateAmplitude(uint16_t* buffer, uint32_t size);

/**
 * @brief 插值并生成画图所需的横纵坐标对
 */
void interpolateWithCMSIS(void);

/**
 * @brief 处理一个频点：分析、存储、更新频率、重设 PWM 周期
 */
void processOneFrequencyPoint(void);

#endif // __CALCULATION_H__