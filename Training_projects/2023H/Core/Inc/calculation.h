#ifndef __CALCULATION_H__
#define __CALCULATION_H__

#include "stm32f4xx_hal.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include "arm_math.h"
#include "arm_const_structs.h"




/* 波形类型枚举 */
typedef enum {
    WAVE_SINE = 0,    // 正弦波
    WAVE_SQUARE,      // 方波
    WAVE_TRIANGLE,    // 三角波
    WAVE_UNKNOWN      // 未知波形
} WaveType;



/*----------------------------------------------------------------------------*
 * 函数声明
 *----------------------------------------------------------------------------*/

// 初始化窗函数（在系统初始化时调用）
void Init_Window(void);

// FFT前准备：插值函数增加频率分辨率的函数
float calculate_precise_frequency(float* fft_output, int maxIndex, float sample_rate, int fft_size);

// FFT前准备：求近似正频率的函数
uint16_t calculate_approximate_frequency(float32_t freq);
  

// FFT处理函数
void FFT_Process(void);

// AB信号基频检测函数
void Calculate_Base_Freq(void);

// 谐波幅值提取函数（需在Calculate_Corrected_Base_Freq之后调用）
void Extract_Corrected_Mag(void);

// THD计算函数（需在Extract_Corrected_Mag之后调用）
float32_t Calculate_THD(void);

// 区分方波和三角波法一：傅里叶级数分析
WaveType Check_Harmonic_Decay(void);



// 波形识别主函数
WaveType Identify_Waveform(void);

// // 检测波形主函数并发出结果
// void Detect_Wave_Show_Result(void);








#endif // __CALCULATION_H__