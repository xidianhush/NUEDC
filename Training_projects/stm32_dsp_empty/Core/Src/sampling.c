#include "stm32f4xx_it.h"
#include <math.h>
#include <string.h>
#include "arm_math.h"
#include "arm_const_structs.h"
#include "tim.h"
#include "sampling.h"
#include "calculation.h"


#define CLOCK_FREQ_HZ   72000000U   // 定时器时钟频率：72MHz
#define DEFAULT_PERIOD_NS 2U       // 默认采样周期：2μs


uint32_t ClockFreqHz = 72000000;
uint32_t ticks = 720 - 1;
uint32_t DefaultPeriodNs; //20000ns
float32_t EquivalentPeriodNs; //40ns
extern volatile uint32_t sample_rate;
static uint32_t isEquivalentMode = 0;

extern int16_t Spectrum_Index[5]; // 存放 FFT 输出中所有频率成分波的索引
extern float32_t correctedFreq[5];
extern float32_t correctedMag[5];

void Sampling_Init(void) {
    Sampling_SetPeriod_ns(DefaultPeriodNs);
    //DL_TimerA_startCounter(TIMER_0_INST);
}

void Sampling_SetPeriod_ns(float32_t ns) {
    ticks = ((float32_t)ClockFreqHz * ns) / 1000000000 - 1;
    __HAL_TIM_SET_AUTORELOAD(&htim3, ticks); // 重新设置tima2的自动重装载值
    
}

void Sampling_EnableEquivalentMode(void) {
    if (!isEquivalentMode) {
        
        // EquivalentPeriodNs = (1 / correctedFreq[0] + (0.01) * (1 / correctedFreq[0]))*  1000000000;
        EquivalentPeriodNs = ((0.04) * (1 / correctedFreq[0]) ) * 1000000000;
        sample_rate = 1 * (1000000000 / EquivalentPeriodNs); //等效采样五个周期
        
        //重新配置一下定时器参数
        Sampling_SetPeriod_ns(EquivalentPeriodNs);
        sample_rate = 72000000 / (ticks + 1); //等效采样五个周期
        
        isEquivalentMode = 1;
    }
}

void Sampling_DisableEquivalentMode(void) {
    if (isEquivalentMode) {
        //Sampling_SetPeriod_ns(DefaultPeriodNs);
        //uint32_t arr = 32000000 / DefaultPeriodNs;
        Sampling_SetPeriod_ns(DefaultPeriodNs);
        EquivalentPeriodNs = 40; //等效采样周期恢复为40ns
        //sample_rate = 1000000000 / DefaultPeriodNs;
        sample_rate = 100000;
        isEquivalentMode = 0;
    }
}

uint32_t Sampling_IsEquivalentMode(void) {
    return isEquivalentMode;
}
