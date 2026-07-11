#include "arm_const_structs.h"
#include "arm_math.h"
#include "ti_msp_dl_config.h"
#include <math.h>
#include <string.h>

#include "calculation.h"



/* FFT 相关参数 */
#define FFT_SIZE 1024  // Number of samples
extern int16_t adc_buff[FFT_SIZE]; // ADC采集原始数据
extern float32_t inputSignal[FFT_SIZE * 2];  // FFT 输入信号数组
extern float32_t fftOutput[FFT_SIZE];  // FFT 输出数组

/* 能量中心矫正相关数据 */
float32_t correctedFFTOutput[FFT_SIZE];  // 校正后的 FFT 输出数组


/* 计算基频相关参数 */
extern volatile uint32_t sample_rate;
int16_t Spectrum_Index[5] = {0}; // 存放 FFT 输出中所有频率成分波的索引
float32_t correctedFreq[5] = {0};
float32_t correctedMag[5] = {0};
float32_t correctedBaseFreq = 0.0f;
extern volatile float32_t EquivalentPeriodNs; 

/* 计算THD相关参数 */
float32_t correctedTHD = 0.0f;

/* 定义窗口大小为常量 */
#define WINDOW_SIZE 5

/* 执行 FFT 计算函数 */
void FFT_Process(void)
{
    const float32_t scale_factor = 3.3f / 4095.0f; // 提前计算比例因子

    for (int j = 0; j < FFT_SIZE; j++) // 采样数据转换
    {
        inputSignal[j * 2] = gADCSamples[j] * scale_factor; // 转换为浮点数
        inputSignal[j * 2 + 1] = 0; // 设置虚部为 0
    }

    arm_cfft_f32(&arm_cfft_sR_f32_len1024, inputSignal, 0, 1); // 执行 FFT
    arm_cmplx_mag_f32(inputSignal, fftOutput, FFT_SIZE); // 计算幅度
}

/* 能量中心校正FFT频谱函数 */
void Energy_Center_Correction(void)
{
    float32_t energy[FFT_SIZE]; // 使用栈分配
    float32_t smoothedOutput[FFT_SIZE]; // 使用栈分配
    float32_t totalEnergy = 0.0f;
    float32_t weightedEnergy = 0.0f;

    // 步骤1：计算每个频率点的能量
    for (uint32_t k = 0; k < FFT_SIZE; k++)
    {
        energy[k] = fftOutput[k] * fftOutput[k]; // 计算能量
        totalEnergy += energy[k]; // 累加总能量
    }

    if (totalEnergy == 0.0f) {
        // 防止除零错误
        return;
    }

    // 步骤2：确定能量中心
    for (uint32_t k = 0; k < FFT_SIZE; k++)
    {
        weightedEnergy += k * energy[k]; // 计算加权和
    }
    weightedEnergy /= totalEnergy; // 计算能量中心频率位置

    // 步骤3：计算校正因子并应用
    for (uint32_t k = 0; k < FFT_SIZE; k++)
    {
        float32_t correctionFactor = expf(-2.0f * M_PI * weightedEnergy * k / FFT_SIZE);
        correctedFFTOutput[k] = fftOutput[k] * correctionFactor;
    }

    // 步骤4：平滑校正后的频谱
    for (uint32_t k = 0; k < FFT_SIZE; k++)
    {
        float32_t sum = 0.0f;
        uint32_t count = 0;
        for (int32_t i = -WINDOW_SIZE / 2; i <= WINDOW_SIZE / 2; i++)
        {
            int32_t index = k + i;
            if (index >= 0 && index < FFT_SIZE)
            {
                sum += correctedFFTOutput[index];
                count++;
            }
        }
        smoothedOutput[k] = sum / count; // 计算平均值
    }

    memcpy(correctedFFTOutput, smoothedOutput, FFT_SIZE * sizeof(float32_t)); // 复制平滑后的频谱
}

/* 计算校正后的基频和基频的幅值函数 */
void Calculate_Corrected_Base_Freq(void)
{
    float32_t maxValue = fftOutput[1];
    uint32_t maxIndex = 1;

    arm_max_f32(&fftOutput[1], FFT_SIZE / 2, &maxValue, &maxIndex); // 查找最大值及其索引

    // 存储基波的索引 
    Spectrum_Index[0] = maxIndex + 1;

    // 根据最大值的索引计算信号的频率
    correctedFreq[0] = (float32_t)Spectrum_Index[0] * (float32_t)sample_rate / (float32_t)FFT_SIZE;
    correctedMag[0] = maxValue;
}


uint16_t Judge_Base_Freq_Bigger_Than_100() {
    if (correctedFreq[0] > 100.0f) {
        
        //sample_rate = 1000000 / EquivalentPeriodNs
        return 1;
    } else {
        //sample_rate = 100000;
        return 0;
    }
}


/* 计算校正后的幅值函数 */
void Extract_Corrected_Mag(void)
{

    // 定义一个窗口大小
    uint16_t windows_size = 5; // 可以根据需要调整这个值

    for (int i = 0; i <= 4; i++) // 提取前5次谐波
    {
        float32_t harmonicIndex = Spectrum_Index[0] * (i + 1);
        if (harmonicIndex < FFT_SIZE / 2)
        {
            int start = (int)(harmonicIndex - windows_size / 2);
            int end = (int)(harmonicIndex + windows_size / 2);

            // 确保窗口在有效范围内
            if (start <= 0) start = 1;
            if (end >= FFT_SIZE / 2) end = FFT_SIZE / 2 - 1;

            float32_t maxValue = fftOutput[start];
            int maxIndex = start;

            // 在窗口内查找最大值
            for (int j = start + 1; j <= end; j++)
            {
                if (fftOutput[j] > maxValue)
                {
                    maxValue = fftOutput[j];
                    maxIndex = j;
                }
            }

            correctedFreq[i] = (float32_t)maxIndex * (float32_t)sample_rate / (float32_t)FFT_SIZE;
            correctedMag[i] = maxValue;
        }
        else
        {
            correctedFreq[i] = 0;
            correctedMag[i] = 0;
        }
    }
}

/* 计算校正后的THD函数 */
void Calculate_Corrected_THD(void)
{
    float32_t fundamentalPower = correctedMag[0] * correctedMag[0];
    float32_t harmonicPower = 0;

    for (int i = 1; i < 5; i++) // 计算前4次谐波的功率
    {
        harmonicPower += correctedMag[i] * correctedMag[i];
    }

    correctedTHD = sqrt(harmonicPower) / sqrt(fundamentalPower); // 计算 THD
}

/* 主计算函数 */
void Calculate(void)
{
    FFT_Process(); // 执行 FFT 计算
    //Energy_Center_Correction(); // 执行能量中心校正
    Calculate_Corrected_Base_Freq(); // 计算校正后的基频
    Extract_Corrected_Mag(); // 计算校正后的幅值
    Calculate_Corrected_THD(); // 计算校正后的 THD
}

