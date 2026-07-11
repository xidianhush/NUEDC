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

// 插值函数增加频率分辨率的函数
float calculate_precise_frequency(float* fft_output, int maxIndex, float sample_rate, int fft_size);

// FFT处理函数
void FFT_Process(void);

// 基频检测函数
void Calculate_Corrected_Base_Freq(void);

// 谐波幅值提取函数（需在Calculate_Corrected_Base_Freq之后调用）
void Extract_Corrected_Mag(void);

// THD计算函数（需在Extract_Corrected_Mag之后调用）
float32_t Calculate_THD(void);

// 区分方波和三角波法一：傅里叶级数分析
WaveType Check_Harmonic_Decay(void);

// 区分方波和三角波法二：信号微分测量/方差
float32_t Calculate_Slope_Variance(void);

// 波形识别主函数
WaveType Identify_Waveform(void);

// 检测波形主函数并发出结果
void Detect_Wave_Show_Result(void);

// 辅助函数：判断基频是否大于100Hz（用于动态调整采样率）
uint16_t Judge_Base_Freq_Bigger_Than(float32_t freq); 

// 提取整数倍周期
void Extract_Integer_Period_Signal(int32_t desired_cycles);

// 先算功率power
float32_t Calculate_Power(float32_t* signal, uint32_t length);

// 再算VPP
float32_t Calculate_PeakToPeak(WaveType wave_type, float32_t power);

// 计算Vpp并显示
void Calculate_and_Show_Vpp();

// 计算平均值
float32_t Calculate_Average();

// 计算平均值测试

void Calculate_Average_Test(uint16_t* gADCSamples, uint32_t fft_size, float32_t average_test);

// 判断类型
void Test_UTP_or_SFTP();

// 判断交叉关系
void CableType();

// 用积分器间接测量电容
void Measure_Length();

//计算交流衰减
void Calculate_Loss(void);


#endif // __CALCULATION_H__ 