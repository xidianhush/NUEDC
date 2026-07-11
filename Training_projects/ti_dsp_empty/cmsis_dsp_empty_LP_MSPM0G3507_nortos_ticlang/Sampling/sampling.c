#include "arm_const_structs.h"
#include "arm_math.h"
#include "ti_msp_dl_config.h"
#include <math.h>
#include <string.h>

#include "sampling.h"
#include "calculation.h"


#define CLOCK_FREQ_HZ   32000000U   // 定时器时钟频率：32MHz
#define DEFAULT_PERIOD_NS 2U       // 默认采样周期：2μs


uint32_t ClockFreqHz = 32000000;
uint32_t ticks = 320 - 1;
extern uint32_t DefaultPeriodNs; //20000ns
extern float32_t EquivalentPeriodNs; //40ns
extern volatile uint32_t sample_rate;
static bool isEquivalentMode = false;

extern int16_t Spectrum_Index[5]; // 存放 FFT 输出中所有频率成分波的索引
extern float32_t correctedFreq[5];
extern float32_t correctedMag[5];

void Sampling_Init(void) {
    Sampling_SetPeriod_ns(DefaultPeriodNs);
    DL_TimerA_startCounter(TIMER_0_INST);
}

void Sampling_SetPeriod_ns(float32_t ns) {
    ticks = ((float32_t)ClockFreqHz * ns) / 1000000000 - 1;
    //DL_TimerA_stopCounter(TIMER_0_INST);
    DL_TimerA_setLoadValue(TIMER_0_INST, ticks);
    //DL_TimerA_startCounter(TIMER_0_INST);
}

void Sampling_EnableEquivalentMode(void) {
    if (!isEquivalentMode) {
        
        //重新设置一下采样周期，4月5日要改这个代码 取n=5, k=10
        // EquivalentPeriodNs = (1 / correctedFreq[0] + (0.01) * (1 / correctedFreq[0]))*  1000000000;
        EquivalentPeriodNs = ((0.04) * (1 / correctedFreq[0]) ) * 1000000000;
        sample_rate = 1 * (1000000000 / EquivalentPeriodNs); //等效采样五个周期
        
        //重新配置一下定时器参数
        Sampling_SetPeriod_ns(EquivalentPeriodNs);
        sample_rate = 32000000 / (ticks + 1); //等效采样五个周期
        
        isEquivalentMode = true;
    }
}

void Sampling_DisableEquivalentMode(void) {
    if (isEquivalentMode) {
        //Sampling_SetPeriod_ns(DefaultPeriodNs);
        //uint32_t arr = 32000000 / DefaultPeriodNs;
        DL_TimerA_setLoadValue(TIMER_0_INST, 128-1);
        memset(Spectrum_Index, 0, sizeof(Spectrum_Index)); // 把Sepctrum数组给重新置零
        memset(correctedFreq, 0, sizeof(correctedFreq)); // 把correctedFreq数组给重新置零
        memset(correctedMag, 0, sizeof(correctedMag)); //把correctedMag数组置零
        EquivalentPeriodNs = 40; //等效采样周期恢复为40ns
        //sample_rate = 1000000000 / DefaultPeriodNs;
        sample_rate = 250000;
        isEquivalentMode = false;
    }
}

bool Sampling_IsEquivalentMode(void) {
    return isEquivalentMode;
}
