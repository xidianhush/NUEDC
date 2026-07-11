#ifndef __CALCULATION_H__
#define __CALCULATION_H__


#include <math.h>
#include <string.h>



/**
 * @brief 计算采集到的信号的峰峰值
 */
float calculateAmplitude(uint16_t* buffer, uint32_t size);


/**
 * @brief 返回amp_list数组中最大值的索引
 */
uint32_t getMaxAmplitudeIndex(void);

/**
 * @brief 归一化
 */
uint8_t map_adc_to_8bit(uint16_t value);

/**
 * @brief 画波特图
 */
void baudPlot(void);

/**
 * @brief 提取波形
 */
void extractSubArray(const uint16_t* adc_buffer, int adc_buffer_size, int length, uint16_t* wave_y);

/**
 * @brief 画波形图
 */
void wavePlot(void);

/**
 * @brief 处理一个频点：分析、存储、更新频率、重设 PWM 周期
 */
void processOneFrequencyPoint(void);

#endif // __CALCULATION_H__