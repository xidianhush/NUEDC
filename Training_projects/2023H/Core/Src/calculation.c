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




/* 采样FFT相关参数 */
uint32_t sample_rate = 100000; // 默认采样率100kHz
#define ADC_SIZE 1024  // ADC的采样点数
#define FFT_SIZE ADC_SIZE  // FFT的分析点数就是ADC的采样点数
extern int16_t adc_buff[ADC_SIZE]; // ADC采集原始数据
float32_t inputSignal[FFT_SIZE * 2];  // FFT 输入信号数组
float32_t fftOutput[FFT_SIZE];  // FFT 输出数组

/* 汉宁窗——窗数组 */
float32_t window[FFT_SIZE];

/* 频率/幅值测量 */
#define WINDOW_SIZE 5
#define HARMONICS_TO_ANALYZE 5  // 分析的谐波次数
uint32_t maxIndex_A = 0;
uint32_t maxIndex_B = 0;

int16_t Spectrum_Index_A[HARMONICS_TO_ANALYZE] = {0};
float32_t correctedFreq_A[HARMONICS_TO_ANALYZE] = {0};
float32_t correctedMag_A[HARMONICS_TO_ANALYZE] = {0};

int16_t Spectrum_Index_B[HARMONICS_TO_ANALYZE] = {0};
float32_t correctedFreq_B[HARMONICS_TO_ANALYZE] = {0};
float32_t correctedMag_B[HARMONICS_TO_ANALYZE] = {0};

uint32_t maxIndex = 0; //先保留
int16_t Spectrum_Index[HARMONICS_TO_ANALYZE] = {0}; //先保留
float32_t correctedFreq[HARMONICS_TO_ANALYZE] = {0};//先保留
float32_t correctedMag[HARMONICS_TO_ANALYZE] = {0}; //先保留
float32_t correctedBaseFreq = 0.0f;

extern volatile float32_t EquivalentPeriodNs;
float delta;
float32_t result_index;

/* 波形识别相关 */
float32_t correctedTHD = 0.0f;
float32_t var = 0.0f;
WaveType wave_type;
WaveType detectedWave;

//算Vpp的参数
float32_t adc_buff_Ten_Period[500];
float32_t vpp = 0;

//算平均值的参数
extern float32_t avg;

//测试调试用的参数 
float32_t average_test = 0;

/*----------------------------------------------------------------------------*
 * 初始化窗函数（在系统初始化时调用）
 *----------------------------------------------------------------------------*/
void Init_Window(void) {
    for (int i = 0; i < FFT_SIZE; i++) {
        window[i] = 0.5f * (1.0f - cosf(2 * PI * i / FFT_SIZE)); // 汉宁窗公式
    }
}

/*----------------------------------------------------------------------------*
 * FFT前准备：不加窗准备FFT的inputSignal
 *----------------------------------------------------------------------------*/
void Prepare_FFT_Input_Without_Window(){
    // 转换ADC数据为复数格式（虚部置0）
    for (int j = 0; j < FFT_SIZE; j++) {
        const float32_t scale_factor = 3.3f / 4095.0f;  // ADC值转电压（假设3.3V参考）
        inputSignal[j * 2] = adc_buff[j] * scale_factor; //不应用窗
        inputSignal[j * 2 + 1] = 0;
    }
}

/*----------------------------------------------------------------------------*
 * FFT前准备：加窗准备FFT的inputSignal
 *----------------------------------------------------------------------------*/
void Prepare_FFT_Input_With_Window(){
    const float32_t scale_factor = 3.3f / 4095.0f;  // ADC值转电压（假设3.3V参考）
    const float32_t window_gain_correction = 2.0f; // 汉宁窗幅度补偿因子（1/0.5）

    // 转换ADC数据为复数格式（虚部置0）
    for (int j = 0; j < FFT_SIZE; j++) {
        inputSignal[j * 2] = adc_buff[j] * scale_factor * window[j]; // 应用窗
        inputSignal[j * 2 + 1] = 0;
    }
}

/*----------------------------------------------------------------------------*
 * FFT前准备：插值函数增加频率分辨率
 *----------------------------------------------------------------------------*/
float calculate_precise_frequency(float* fft_output, int maxIndex, float sample_rate, int fft_size) {
    // 边界保护
    if (maxIndex <= 0 || maxIndex >= FFT_SIZE - 1) return (float)maxIndex * sample_rate / FFT_SIZE;

    // 抛物线插值
    float y0 = fft_output[maxIndex - 1];
    float y1 = fft_output[maxIndex];
    float y2 = fft_output[maxIndex + 1];
    delta = 0.5f * (y0 - y2) / (y0 - 2*y1 + y2);
    result_index = (maxIndex + delta) * (sample_rate / FFT_SIZE);
    // 计算修正频率
    return result_index;
}

/*----------------------------------------------------------------------------*
 * FFT前准备：求近似正频率的函数
 *----------------------------------------------------------------------------*/
uint16_t calculate_approximate_frequency(float32_t freq) {
    return (uint16_t)(roundf(freq / 5000.0f) * 5000.0f);
}

/*----------------------------------------------------------------------------*
 * FFT处理函数
 *----------------------------------------------------------------------------*/
void FFT_Process(void) {

    Prepare_FFT_Input_Without_Window(); //准备FFT的inputSignal

    // 执行FFT和幅度计算
    arm_cfft_f32(&arm_cfft_sR_f32_len1024, inputSignal, 0, 1); //执行复数 FFT 变换，将时域信号转换为频域复数表示
    arm_cmplx_mag_f32(inputSignal, fftOutput, FFT_SIZE); //计算复数的模（幅度），得到最终频谱数据
}


/*----------------------------------------------------------------------------*
 * AB 信号基频检测函数
 *----------------------------------------------------------------------------*/
void Calculate_Base_Freq(void) {
    float32_t max1 = 0.0f, max2 = 0.0f;
    uint32_t index1 = 0, index2 = 0;

    // 遍历频谱，寻找两个最大值（跳过直流分量 fftOutput[0]）
    for (uint32_t i = 1; i < FFT_SIZE / 2; i++) {
        float val = fftOutput[i];
        if (val > max1) {
            max2 = max1;
            index2 = index1;

            max1 = val;
            index1 = i;
        } else if (val > max2) {
            max2 = val;
            index2 = i;
        }
    }

    // 计算两个频率对应的值（不做插值）
    float32_t freq1 = (float32_t)index1 * (float32_t)sample_rate / (float32_t)FFT_SIZE;
    float32_t freq2 = (float32_t)index2 * (float32_t)sample_rate / (float32_t)FFT_SIZE;

    // 将较小的频率赋给 A，较大的赋给 B
    if (freq1 < freq2) {
        correctedFreq_A[0] = calculate_approximate_frequency(freq1);
        correctedMag_A[0] = max1;
        Spectrum_Index_A[0] = index1;
        correctedFreq_B[0] = calculate_approximate_frequency(freq2);
        correctedFreq_B[0] = freq2;
        correctedMag_B[0] = max2;
        Spectrum_Index_B[0] = index2;
    } else {
        correctedFreq_A[0] = calculate_approximate_frequency(freq2);
        correctedMag_A[0] = max2;
        Spectrum_Index_A[0] = index2;

        correctedFreq_B[0] = calculate_approximate_frequency(freq1);
        correctedMag_B[0] = max1;
        Spectrum_Index_B[0] = index1;
    }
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

// /*----------------------------------------------------------------------------*
//  * 检测波形并发出结果
//  *----------------------------------------------------------------------------*/
// void Detect_Wave_Show_Result(void) {
//     Extract_Corrected_Mag();  
//     //float32_t THD = Calculate_THD();
//     detectedWave = Identify_Waveform();

//     // //测试，发送波形类型给OLED
//     // //发送英文（格式：wave:xxx)
//     // char Wave[32];
//     // char *Wave_Type;
//     // if (detectedWave == 0) {
//     //     Wave_Type = strdup("SINE     "); // 使用 strdup 复制字符串到动态分配的内存
//     // } else if (detectedWave == 1) {
//     //     Wave_Type = strdup("SQUARE");
//     // } else if (detectedWave == 2) {
//     //     Wave_Type = strdup("TRIANGLE");
//     // }
//     // // 使用 Wave_Type
//     // sprintf(Wave, "wave:%s", Wave_Type); // 发波形类型
//     // //OLED_ShowString(0, 2, (uint8_t *)Wave, 16);

//     // free(Wave_Type);  // 释放动态分配的内存
// }









 














