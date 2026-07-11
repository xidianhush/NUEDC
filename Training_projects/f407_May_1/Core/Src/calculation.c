#include "stm32f4xx_hal.h"  
#include <math.h>
#include <string.h>
#include "stdio.h"

#include "main.h"
#include "stm32f4xx_it.h"
#include "arm_math.h"
#include "arm_const_structs.h"
#include "adc.h"
#include "gpio.h"
#include "dma.h"
#include "tim.h"
#include "calculation.h"

/*ADC多通道采集相关参数*/
extern uint16_t adc_buff[4000];//存放ADC采集的数据
extern uint16_t adc_in0[800]; //存放IN0采集的800个数
extern uint16_t adc_in1[800]; //存放IN1采集的800个数
extern uint16_t adc_in2[800]; //存放IN2采集的800个数
extern uint16_t adc_in3[800]; //存放IN3采集的800个数
extern uint16_t adc_in4[800]; //存放IN4采集的800个数

/*FFT相关参数*/
#define FFT_SIZE 512
float_t sample_rate = 100000.0f;  // 采样率
float_t inputSignal[FFT_SIZE * 2];  // 复数输入（实部+虚部）
float_t fftOutput[FFT_SIZE];        // FFT幅度谱
float_t correctedFFTOutput[FFT_SIZE];

/*频基波和谐波率相关参数*/
#define HARMONICS_TO_ANALYZE 5  // 分析的谐波次数
#define WINDOW_SIZE 5
int16_t Spectrum_Index[HARMONICS_TO_ANALYZE] = {0};
float32_t correctedFreq[HARMONICS_TO_ANALYZE] = {0};
float32_t correctedMag[HARMONICS_TO_ANALYZE] = {0};
float32_t correctedBaseFreq = 0.0f;


/* 波形识别相关 */
float32_t correctedTHD = 0.0f;
float32_t var = 0.0f;
WaveType wave_type;
extern WaveType detectedWave;

extern float32_t freq_second;

// 计算相关参数
float_t voltage_buffer_period[500]; //存储10个周期的电压数据
float_t adc_buffer_five_period[500]; // 存储10个周期的ADC采样数据
float_t vpp;
uint16_t Vpp_after_voltage_lift = 0; //dds经过agc和电压升压后正弦信号的峰峰值
/*----------------------------------------------------------------------------*
 * FFT前准备：不加窗准备FFT的inputSignal
 *----------------------------------------------------------------------------*/
void Prepare_FFT_Input_Without_Window(){
    // 转换ADC数据为复数格式（虚部置0）
    for (int j = 0; j < FFT_SIZE; j++) {
        const float_t scale_factor = 3.3f / 4095.0f;  // ADC值转电压（假设3.3V参考）
        inputSignal[j * 2] = adc_in0[j] * scale_factor; //不应用窗
        inputSignal[j * 2 + 1] = 0;
    }
}

/*----------------------------------------------------------------------------*
 * FFT前准备：计算插值修正之后的index
 *----------------------------------------------------------------------------*/
float calculate_precise_index(float* fft_output, int maxIndex, float sample_rate, int fft_size) {
    // 边界保护
    if (maxIndex <= 0 || maxIndex >= FFT_SIZE - 1) return (float)maxIndex * sample_rate / FFT_SIZE;

    // 抛物线插值
    float y0 = fft_output[maxIndex - 1];
    float y1 = fft_output[maxIndex];
    float y2 = fft_output[maxIndex + 1];
    float delta = 0.5f * (y0 - y2) / (y0 - 2*y1 + y2);
    float32_t result_index = (maxIndex + delta) * (sample_rate / FFT_SIZE);
    // 计算修正频率
    return result_index;
}

/*----------------------------------------------------------------------------*
 * FFT处理函数
 *----------------------------------------------------------------------------*/
void FFT_Process(void) {

    Prepare_FFT_Input_Without_Window(); //准备FFT的inputSignal

    // 执行FFT和幅度计算
    arm_cfft_f32(&arm_cfft_sR_f32_len512, inputSignal, 0, 1);
    arm_cmplx_mag_f32(inputSignal, fftOutput, FFT_SIZE);
}

/*----------------------------------------------------------------------------*
 * 基频检测函数
 *----------------------------------------------------------------------------*/
void Calculate_Corrected_Base_Freq(void) {
    float_t maxValue;
    uint32_t maxIndex;

    // 查找幅度谱中最大值（忽略直流分量fftOutput[0]）
    arm_max_f32(&fftOutput[1], FFT_SIZE / 2 - 1, &maxValue, &maxIndex);
    maxIndex += 1;  // 补偿忽略的直流分量偏移

    // 存储基波信息
    Spectrum_Index[0] = maxIndex;
    correctedFreq[0] = calculate_precise_index(&fftOutput[0], maxIndex,  sample_rate, FFT_SIZE);  //用插值的方法算基频频率
    // correctedFreq[0] = (float_t)maxIndex * (float_t)sample_rate / (float_t)FFT_SIZE;  //用传统粗糙的方法算基频频率
    if(correctedMag[0] < 0){
        correctedFreq[0] = (float_t)maxIndex * (float_t)sample_rate / (float_t)FFT_SIZE;  //用传统粗糙的方法算基频频率
    }
    correctedMag[0] = maxValue;
    //printf("Base Freq: %f Hz, Index: %d\n", correctedFreq[0], maxIndex);

}

/*----------------------------------------------------------------------------*
* 第二高的幅值频率检测函数
 *----------------------------------------------------------------------------*/
void Calculate_Second_Largest_Freq(void) {
    float_t max1Value = -1.0f, max2Value = -1.0f;
    uint32_t max1Index = 0, max2Index = 0;

    // 遍历幅度谱（忽略直流分量）
    for (uint32_t i = 1; i < FFT_SIZE / 2; i++) {
        float_t value = fftOutput[i];
        if (value > max1Value) {
            // 当前值比最大值还大 → 把当前最大值挤下去
            max2Value = max1Value;
            max2Index = max1Index;

            max1Value = value;
            max1Index = i;
        } else if (value > max2Value && i != max1Index) {
            // 当前值比第二大还大，且不是最大值的位置
            max2Value = value;
            max2Index = i;
        }
    }

    // 存储第二大频率的索引和频率
    Spectrum_Index[1] = max2Index;
    freq_second = calculate_precise_index(&fftOutput[0], max2Index, sample_rate, FFT_SIZE);
    if (freq_second < 0) {
        freq_second = (float_t)max2Index * (float_t)sample_rate / (float_t)FFT_SIZE;
    }
    freq_second = max2Value;

    //printf("Second Largest Freq: %f Hz, Index: %d\n", freq_second, max2Index);
}


/*----------------------------------------------------------------------------*
 * 谐波幅值提取函数（需在Calculate_Corrected_Base_Freq之后调用）
 *----------------------------------------------------------------------------*/
void Extract_Corrected_Mag(void) {
    for (int i = 0; i < HARMONICS_TO_ANALYZE; i++) {
        float32_t harmonicIndex = Spectrum_Index[0] * (i + 1);
        if (harmonicIndex >= FFT_SIZE / 2) {
            correctedFreq[i] = 0;
            correctedMag[i] = 0;
            continue;
        }

        // 在谐波附近开窗搜索峰值
        int start = (int)(harmonicIndex - WINDOW_SIZE / 2);
        int end = (int)(harmonicIndex + WINDOW_SIZE / 2);
        start = (start < 1) ? 1 : start;
        end = (end >= FFT_SIZE / 2) ? (FFT_SIZE / 2 - 1) : end;

        float32_t windowMaxValue = fftOutput[start];
        int windowMaxIndex = start;

        for (int j = start + 1; j <= end; j++) {
            if (fftOutput[j] > windowMaxValue) {
                windowMaxValue = fftOutput[j];
                windowMaxIndex = j;
            }
        }

        correctedFreq[i] = (float32_t)windowMaxIndex * (float32_t)sample_rate / (float32_t)FFT_SIZE;
        correctedMag[i] = windowMaxValue;
    }
}

/*----------------------------------------------------------------------------*
 * THD计算函数（需在Extract_Corrected_Mag之后调用）
 *----------------------------------------------------------------------------*/
float32_t Calculate_THD(void) {
    float32_t sumHarmonics = 0.0f;
    for (int i = 1; i < HARMONICS_TO_ANALYZE; i++) {
        sumHarmonics += correctedMag[i] * correctedMag[i];  // 谐波能量累加
    }
    correctedTHD = sqrtf(sumHarmonics) / correctedMag[0];   // THD = sqrt(Σ谐波能量)/基波幅度
    return correctedTHD;
}


/*----------------------------------------------------------------------------*
 * 区分方波和三角波法一：傅里叶级数分析
 *----------------------------------------------------------------------------*/
WaveType Check_Harmonic_Decay(void) {
    float32_t ratio_square = correctedMag[0] / (3 * correctedMag[2]);  // 方波理论值≈1
    float32_t ratio_triangle = correctedMag[0] / (9 * correctedMag[2]); // 三角波理论值≈1
    
    if (fabs(ratio_triangle - 1.0f) < 0.3f) return WAVE_TRIANGLE;
    if (fabs(ratio_square - 1.0f) < 0.3f) return WAVE_SQUARE;
    return WAVE_UNKNOWN;
}

/*----------------------------------------------------------------------------*
 * 波形识别主函数
 *----------------------------------------------------------------------------*/
WaveType Identify_Waveform(void) {
    correctedTHD = Calculate_THD();
 
    //var = Calculate_Slope_Variance();
    //riseTime = Get_Rise_Time();
    //float32_t symmetry = Get_Symmetry();

    // 阈值判断（需根据实际校准调整）
    if (correctedTHD < 0.05f) {
        return WAVE_SINE;      // 正弦波THD低
    } 
    else{
        wave_type = Check_Harmonic_Decay();
        return wave_type;
    } 
    
    // else if (var > 100000.0f) {
    //     return WAVE_SQUARE;    // 方波上升沿陡峭
    // } else {
    //     return WAVE_TRIANGLE; //不然就是三角波
    // }

}


 
/**
 * @brief 直接从ADC数据计算信号的峰峰值(Vpp)
 * @param adc_buffer ADC采集的原始数据缓冲区
 * @param num_cycles 要分析的周期数
 * @param points_per_cycle 每个周期的采样点数
 * @return 计算得到的信号峰峰值(Vpp)
 */
float_t Calculate_Vpp_From_ADC(uint16_t* adc_buffer, 
                             uint32_t num_cycles,
                             uint32_t points_per_cycle
                             ) {
    // 1. 参数校验
    if (adc_buffer == NULL || num_cycles == 0 || points_per_cycle == 0) {
        return 0.0f;
    }

    // 2. 计算总点数并提取整数周期数据(同时转换为电压值)
    uint32_t total_points = points_per_cycle * num_cycles;
    for (uint32_t i = 0; i < total_points; i++) {
        voltage_buffer_period[i] = adc_buffer[i + 50] * 3.3f / 4095.0f;
    }

    // 3. 计算信号的最大值和最小值
    float_t max = voltage_buffer_period[0];
    float_t min = voltage_buffer_period[0];
    for (uint32_t i = 1; i < total_points; i++) {
        if (voltage_buffer_period[i] > max) {
            max = voltage_buffer_period[i];
        }
        if (voltage_buffer_period[i] < min) {
            min = voltage_buffer_period[i];
        }
    }

    // 4. 计算直流分量并去除
    float_t dc_offset = (max + min) * 0.5f;
    float_t sum_of_squares = 0.0f;
    for (uint32_t i = 0; i < total_points; i++) {
        float_t ac_component = voltage_buffer_period[i] - dc_offset;
        sum_of_squares += ac_component * ac_component;
    }

    // 5. 计算平均功率(均方值)
    float_t power = sum_of_squares / (float_t)total_points;

    // 6. 计算并返回峰峰值(Vpp)
    float_t vpp = 2.0f * sqrtf(2.0f * power);

    return vpp;
}













