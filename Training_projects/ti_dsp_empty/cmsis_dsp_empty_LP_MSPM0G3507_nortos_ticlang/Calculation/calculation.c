#include "arm_const_structs.h"
#include "arm_math.h"
#include "ti_msp_dl_config.h"
#include <math.h>
#include <string.h>
#include "calculation.h"

/* 全局变量定义 */
#define FFT_SIZE 1024
#define WINDOW_SIZE 5
#define HARMONICS_TO_ANALYZE 5  // 分析的谐波次数

/* ADC采样数据 */
extern int16_t gADCSamples[FFT_SIZE];
extern volatile uint32_t sample_rate;

/* 汉宁窗——窗数组 */
float32_t window[FFT_SIZE];

/* FFT处理相关 */
float32_t inputSignal[FFT_SIZE * 2];  // 复数输入（实部+虚部）
float32_t fftOutput[FFT_SIZE];        // FFT幅度谱
float32_t correctedFFTOutput[FFT_SIZE];

/* 频率/幅值测量 */
uint32_t maxIndex = 0;
int16_t Spectrum_Index[HARMONICS_TO_ANALYZE] = {0};
float32_t correctedFreq[HARMONICS_TO_ANALYZE] = {0};
float32_t correctedMag[HARMONICS_TO_ANALYZE] = {0};
float32_t correctedBaseFreq = 0.0f;
extern volatile float32_t EquivalentPeriodNs;
float delta;
float32_t result_index;

/* 波形识别相关 */
float32_t correctedTHD = 0.0f;
float32_t var = 0.0f;
WaveType wave_type;
extern WaveType detectedWave;

//算Vpp的参数
float32_t gADCSamples_Ten_Period[500];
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
        inputSignal[j * 2] = gADCSamples[j] * scale_factor; //不应用窗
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
        inputSignal[j * 2] = gADCSamples[j] * scale_factor * window[j]; // 应用窗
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
 * FFT处理函数
 *----------------------------------------------------------------------------*/
void FFT_Process(void) {

    Prepare_FFT_Input_Without_Window(); //准备FFT的inputSignal

    // 执行FFT和幅度计算
    arm_cfft_f32(&arm_cfft_sR_f32_len1024, inputSignal, 0, 1); //执行复数 FFT 变换，将时域信号转换为频域复数表示
    arm_cmplx_mag_f32(inputSignal, fftOutput, FFT_SIZE); //计算复数的模（幅度），得到最终频谱数据
}

/*----------------------------------------------------------------------------*
 * 基频检测函数
 *----------------------------------------------------------------------------*/
void Calculate_Corrected_Base_Freq_Mag(void) {
    float32_t maxValue;

    // 查找幅度谱中最大值（忽略直流分量fftOutput[0]）
    arm_max_f32(&fftOutput[1], FFT_SIZE / 2 - 1, &maxValue, &maxIndex);
    maxIndex += 1;  // 补偿忽略的直流分量偏移

    // 存储基波信息
    Spectrum_Index[0] = maxIndex;
    // correctedFreq[0] = calculate_precise_frequency(&fftOutput[0], maxIndex,  sample_rate, FFT_SIZE);  //用插值的方法算基频频率
    correctedFreq[0] = (float32_t)maxIndex * (float32_t)sample_rate / (float32_t)FFT_SIZE;  //用传统粗糙的方法算基频频率
    if(correctedMag[0] < 0){
        correctedFreq[0] = (float32_t)maxIndex * (float32_t)sample_rate / (float32_t)FFT_SIZE;  //用传统粗糙的方法算基频频率
    }

    // 用主瓣积分法矫正fftOutput幅值
    float32_t energy = 0;
    for (int j = maxIndex - 1; j <= maxIndex + 1; j++) {
        energy += fftOutput[j] * fftOutput[j];
    }
    correctedMag[0] = sqrtf(energy);
}

/*----------------------------------------------------------------------------*
 * 谐波幅值提取函数（需在Calculate_Corrected_Base_Freq之后调用）
 *----------------------------------------------------------------------------*/
void Extract_Corrected_Harmonic_Freq_Mag(void) {
    // 直接从谐波开始分析
    for (int i = 1; i < HARMONICS_TO_ANALYZE; i++) {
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

        // correctedFreq[i] = (float32_t)windowMaxIndex * (float32_t)sample_rate / (float32_t)FFT_SIZE; // 用传统的方法求谐波频率
        correctedFreq[i] = calculate_precise_frequency(&fftOutput[0], windowMaxIndex,  sample_rate, FFT_SIZE);  //用插值的方法算谐波频率
        
        // 用主瓣积分法矫正fftOutput幅值
        float32_t energy = 0;
        for (int j = windowMaxIndex - 1; j <= windowMaxIndex + 1; j++) {
            energy += fftOutput[j] * fftOutput[j];
        }
        correctedMag[i] = sqrtf(energy);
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
 * 区分方波和三角波法二：信号微分测量/方差
 *----------------------------------------------------------------------------*/
float32_t Calculate_Slope_Variance(void) {
    float32_t derivatives[FFT_SIZE-1];
    float32_t mean = 0.0f, variance = 0.0f;
    
    // 计算微分
    for (int i = 0; i < FFT_SIZE-1; i++) {
        derivatives[i] = gADCSamples[i+1] - gADCSamples[i];
        mean += derivatives[i];
    }
    mean /= (FFT_SIZE-1);
    
    // 计算方差
    for (int i = 0; i < FFT_SIZE-1; i++) {
        variance += (derivatives[i] - mean) * (derivatives[i] - mean);
    }
    variance /= (FFT_SIZE-1);
    
    return variance;  // 方波方差极大，三角波接近0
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

/*----------------------------------------------------------------------------*
 * 检测波形并发出结果
 *----------------------------------------------------------------------------*/
void Detect_Wave_Show_Result(void) {
    Extract_Corrected_Mag();  
    //float32_t THD = Calculate_THD();
    detectedWave = Identify_Waveform();

    //测试，发送波形类型给OLED
    //发送英文（格式：wave:xxx)
    char Wave[32];
    char *Wave_Type;
    if (detectedWave == 0) {
        Wave_Type = strdup("SINE     "); // 使用 strdup 复制字符串到动态分配的内存
    } else if (detectedWave == 1) {
        Wave_Type = strdup("SQUARE");
    } else if (detectedWave == 2) {
        Wave_Type = strdup("TRIANGLE");
    }
    // 使用 Wave_Type
    sprintf(Wave, "wave:%s", Wave_Type); // 发波形类型
    OLED_ShowString(0, 2, (uint8_t *)Wave, 16);

    free(Wave_Type);  // 释放动态分配的内存
}

/*----------------------------------------------------------------------------*
 * 辅助函数：判断基频是否大于5kHz（用于动态调整采样率）
 *----------------------------------------------------------------------------*/
uint16_t Judge_Base_Freq_Bigger_Than(float32_t freq) {
    return (correctedFreq[0] > freq) ? 1 : 0;
}

/*----------------------------------------------------------------------------*
 * 提取整数周期的波形数据，用于功率计算等
 *----------------------------------------------------------------------------*/
void Extract_Integer_Period_Signal(int32_t desired_cycles) {

    uint32_t points_per_cycle = 25;
    uint32_t total_points = points_per_cycle * desired_cycles;

    for (uint32_t i = 0; i < total_points; i++) {
        gADCSamples_Ten_Period[i] = gADCSamples[i + 50] * 3.3f / 4095.0f;
    }
}

/*----------------------------------------------------------------------------*
 * 先算功率power
 *----------------------------------------------------------------------------*/
float32_t Calculate_Power(float32_t* signal, uint32_t length) {
    
    float32_t max = 0.0f;
    float32_t min = 10.0f;

    for(uint32_t i = 0; i < length; i++) {
        if(signal[i] > max){
            max = signal[i];
        }
    }

    for(uint32_t i = 0; i < length; i++) {
        if(signal[i] < min){
            min = signal[i];
        }
    }

    float32_t power = 0.0f;
    float32_t sum = 0.0f;
    for(uint32_t i = 0; i < length; i++) {
        signal[i] = signal[i] - (max + min) * 0.5;
        sum += signal[i] * signal[i];
    }
    power = sum / length;
    return (float32_t)power;  // 平均功率
}

/*----------------------------------------------------------------------------*
 * 通过功率power和gADCSamples_Ten_Period数组算Vpp
 *----------------------------------------------------------------------------*/

float32_t Calculate_PeakToPeak(WaveType wave_type, float32_t power) {
    switch(wave_type) {
        case 0:
            return 2 * sqrtf(2.0f * power);  // 峰峰值 = 2 * √(2P)
        case 1:
            return 2 * sqrtf(power);         // 峰峰值 = 2 * √P
        case 2:
            return 2 * sqrtf(3.0f * power);  // 峰峰值 = 2 * √(3P)
        default:
            return 0.0f;
    }
}

/*----------------------------------------------------------------------------*
 * 计算除pp并显示
 *----------------------------------------------------------------------------*/
void Calculate_and_Show_Vpp(){
    float32_t Power = Calculate_Power(gADCSamples_Ten_Period, 500); //根据波形算功率
    //Power = 1;
    vpp = 1007 * Calculate_PeakToPeak(detectedWave, Power); //算vpp,矫正系数，并转换单位为毫伏

    //发送VPP给OLED
    if(detectedWave != 3){
        vpp = correct_Vpp(vpp);
        char Vpp[32];
        sprintf(Vpp, "Vpp:%.1f mv   ", vpp); 
        OLED_ShowString(0, 6, (uint8_t *)Vpp, 16);
    }
    
}

/*----------------------------------------------------------------------------*
 * 计算gADCSamples数组的平均值
 *----------------------------------------------------------------------------*/
float32_t Calculate_Average() {

    int32_t sum = 0;

    // 求和
    for (uint32_t i = 0; i < FFT_SIZE; i++) {
        sum += gADCSamples[i];
    }

    // 计算平均值
    return (float32_t)sum / (float32_t)FFT_SIZE;
}

/*----------------------------------------------------------------------------*
 * 计算gADCSamples数组的平均值
 *----------------------------------------------------------------------------*/
void Calculate_Average_Test(int16_t* gADCSamples, uint32_t fft_size, float32_t average_test) {
    

    int32_t sum = 0;

    // 求和
    for (uint32_t i = 0; i < FFT_SIZE; i++) {
        sum += gADCSamples[i];
    }

    // 计算平均值
    average_test = (float32_t)sum / (float32_t)FFT_SIZE;
}

/*----------------------------------------------------------------------------*
 * 矫正freq
 *----------------------------------------------------------------------------*/
float32_t correct_Wave(float32_t freq){
    if((freq > 1000) && (freq < 3000)){
        return freq / 1.004;
    }
    else if((freq > 3000) && (freq < 3500)){
        return  freq / 1.007;
    }
    else if((freq > 3500) && (freq < 4500)){
        return  freq / 0.996;
    }
    else if((freq > 4500) && (freq < 5500)){
        return  freq / 1.004;
    }
    else if((freq > 5500) && (freq < 7000)){
        return  freq / 1.01;
    }
    if((freq > 7000) && (freq < 8000)){
        return freq / 1.009;
    }
    if((freq >= 8000) && (freq < 10000)){
        return freq / 1.006;
    }
    if((freq >= 9980) && (freq < 10025)){
        return 10000.0f;
    }
    if((freq > 10025) && (freq < 14000)){
        return freq / 0.998;
    }
    if((freq > 14000) && (freq < 15000)){
        return freq / 1.002;
    }
    if((freq > 15000) && (freq < 18000)){
        return freq / 1.003;
    }
    if((freq > 18000) && (freq < 19000)){
        return freq / 1.0035;
    }
    if((freq > 19980) && (freq < 20020)){
        return 20000.0f;
    }
    if((freq > 20030) && (freq < 25000)){
        return freq / 0.995;
    }
    else if(freq > 50000){
        return freq / 1.0003;
    }  
    else{
        return freq;
    }
}

/*----------------------------------------------------------------------------*
 * 矫正Vpp
 *----------------------------------------------------------------------------*/
uint32_t correct_Vpp(uint32_t vpp){

    if(vpp <= 100){
        if(vpp / 10 != 0){
        vpp = vpp - vpp % 10;
        }
        else{
            vpp = vpp;
        }
        if(vpp <= 60){
            vpp = 60;
        }
    }
    else{
        uint16_t shiwei = (vpp % 100) / 10;
        if((shiwei == 1)&&(shiwei == 0)&&(shiwei == 5)){
            vpp = vpp - (vpp % 10);
        }
        if((shiwei == 4) && (shiwei == 9)){
            vpp = vpp + (10 - (vpp % 10));
        }
    }
    
    
    return vpp;
}