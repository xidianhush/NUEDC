#include <math.h>
#include <ti/devices/msp/msp.h>
#include "ti/driverlib/dl_timerg.h"
#include "ti_msp_dl_config.h"

#define LUT_SIZE 64
#define TIMER_CLOCK_HZ 32000000         // 定时器时钟频率
#define PWM_PERIOD_COUNT 64          // PWM周期计数值
#define PWM_INST PWM_0_INST           // PWM定时器实例
#define PWM_CC_INDEX DL_TIMER_CC_0_INDEX // 使用的PWM通道
#define PWM_CMP_REG ((volatile uint32_t*)(TIMG0_BASE + 0x28))
static uint16_t sine_table[LUT_SIZE];
static uint16_t sine_index = 0;




/**
 * @brief 改变占空比
 */
 void setDuty(float duty)
 {
    uint32_t CompareValue;  //比较寄存器的值
    CompareValue = 64 * duty / 100;  //算比较寄存器的值,注意这里的读题不是百分比
    //停—改—启”成本过高，直接调用
    //DL_TimerG_stopCounter(PWM_0_INST);
    DL_TimerG_setCaptureCompareValue(PWM_0_INST, CompareValue, DL_TIMER_CC_0_INDEX);
    //停—改—启”成本过高，直接调用
    //DL_TimerG_startCounter(PWM_0_INST);
 }


/**
 * @brief 初始化查找表，将正弦波从[minVal, maxVal]映射到0~100%的占空比
 */
void initSineTableFromValue(float minVal, float maxVal)
 {
    float amplitude = (maxVal - minVal) / 2.0f;
    float offset = (maxVal + minVal) / 2.0f;

    for (int i = 0; i < LUT_SIZE; i++) {
        float radians = 2.0f * M_PI * i / LUT_SIZE;
        float value = amplitude * sinf(radians) + offset;

        // 映射到 [0, 100] 占空比
        float duty = (value / (2 * amplitude)) * 100.0f; //这里算的是占空比的数值，不包括%
        if (duty > 100.0f) duty = 100.0f;
        if (duty < 0.0f) duty = 0.0f;

        sine_table[i] = duty; //这里算的是占空比的数值，不包括%
        //sine_table[i] = (uint16_t)((duty * PWM_PERIOD_COUNT) / 100.0f);
    }
}

/**
 * @brief 设置SPWM模拟正弦波频率的函数
 */
void setSineFreq(uint32_t current_freq)
{

    // if(current_freq >= 250){
    //         __BKPT();
    // }
    //uint32_t tima0_freq = 100 * current_freq; // 这行代码写错了，我已经把LUT_SIZE改成64了
    uint32_t tima0_freq = LUT_SIZE * current_freq;
    //uint32_t tima0_load_value = 1000000 / tima0_freq; // TIMA032分频，是1MHz，现在算
    uint32_t tima0_load_value = 32000000 / tima0_freq; // TIMA0没分频，是32MHz，现在算arr的值
    DL_TimerA_setLoadValue(TIMER_0_INST, tima0_load_value);
}

/**
 * @brief 中断回调函数，其实是改变duty用的
 */
void TIMER_0_INST_IRQHandler(void)
{
    switch (DL_TimerA_getPendingInterrupt(TIMER_0_INST)) {
        case DL_TIMER_IIDX_ZERO:{
            //停—改—启”成本过高，直接调用
            //DL_TimerA_stopCounter(TIMER_0_INST);
            setDuty(sine_table[sine_index]);  // 输出当前点对应的占空比
            //停—改—启”成本过高，直接调用函数修改寄存器
            //DL_TimerA_startCounter(TIMER_0_INST);
            sine_index++;
            if (sine_index >= LUT_SIZE)
                sine_index = 0;  // 循环
            break;
        }
            
            
        default:
            break;
    }
}
