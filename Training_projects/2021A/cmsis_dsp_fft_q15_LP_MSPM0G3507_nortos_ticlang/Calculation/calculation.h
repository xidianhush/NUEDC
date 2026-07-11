#ifndef __CALCULATION_H__
#define __CALCULATION_H__

#include "arm_const_structs.h"
#include "arm_math.h"
#include "ti_msp_dl_config.h"

/**
 * @brief 执行 FFT 计算函数
 * 
 * 将 ADC 采样数据转换为浮点数并执行 FFT 计算，然后计算 FFT 输出的幅度。
 */
void FFT_Process();

void Energy_Center_Correction(void);

/**
 * @brief 计算校正后的基频函数
 * 
 * 根据校正后的 FFT 输出计算信号的基频。
 */
void Calculate_Corrected_Base_Freq();


uint16_t Judge_Base_Freq_Bigger_Than_100();
/**
 * @brief 提取校正后的幅值函数
 * 
 * 提取校正后的 FFT 输出中基波和各次谐波的幅度。
 */
void Extract_Corrected_Mag();

/**
 * @brief 计算校正后的 THD 函数
 * 
 * 根据校正后的幅度计算总谐波失真 (THD)。
 */
void Calculate_Corrected_THD();

/**
 * @brief 主计算函数
 * 
 * 依次调用 FFT 计算、能量中心校正、基频计算、幅值提取和 THD 计算。
 */
void Calculate();

#endif // __CALCULATION_H__