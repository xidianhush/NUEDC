#ifndef __WAVE_H__
#define __WAVE_H__

#include "stm32f4xx_hal.h"
#include <math.h>
#include <string.h>
#include <stdio.h>


/**
 * @brief 初始化查找表，将正弦波从[minVal, maxVal]映射到0~100%的占空比
 */
void initSineTableFromValue(float minVal, float maxVal);
/**
 * @brief 初始化三角波表，将三角波从[minVal, maxVal]映射到0~100%的占空比
 */
void initTriangleTableFromValue(float minVal, float maxVal);
/**
 * @brief 初始化方波表，将方波从[minVal, maxVal]映射到0~100%的占空比
 */
void initSquareTableFromValue(float minVal, float maxVal);
	


#endif // __WAVE_H__
