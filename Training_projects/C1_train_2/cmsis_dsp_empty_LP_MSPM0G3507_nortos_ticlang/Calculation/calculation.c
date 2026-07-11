#include "ti_msp_dl_config.h"
#include "arm_const_structs.h"
#include "arm_math.h"
#include <math.h>
#include <string.h>

#include "calculation.h"
#include "pwmgeneration.h"

#define SAMPLE_COUNT 2048
#define START_FREQ 10
#define END_FREQ   1000
#define STEP_FREQ  10
#define MAX_FREQ_POINTS ((END_FREQ - START_FREQ)/STEP_FREQ + 1)

#define BODE_PLOT_POINTS 300

extern uint16_t adc_buffer[SAMPLE_COUNT]; // DMA目标地址
float freq_list[MAX_FREQ_POINTS];  // 扫频频率表
float amp_list[MAX_FREQ_POINTS];   // 存储每个频率下的幅值
uint32_t freq_index = 0;
uint32_t current_freq = START_FREQ;

uint16_t countinuous_mode = 1; //先设置成1
uint16_t flag = 0;

float db_display[BODE_PLOT_POINTS]; //串口屏波形显示纵坐标
uint16_t x_display[BODE_PLOT_POINTS]; //串口屏波形显示横坐标

/**
 * @brief 计算采集到的信号的峰峰值
 */
float calculateAmplitude(uint16_t* buffer, uint32_t size)
{
    uint16_t min = 0xFFFF, max = 0;
    for (uint32_t i = 0; i < size; i++) {
        if (buffer[i] < min) min = buffer[i];
        if (buffer[i] > max) max = buffer[i];
    }
    //调试
    // if(current_freq >= 990){
    //     __BKPT();
    // }
    return (float)(max - min); //返回峰峰值
}

/**
 * @brief 插值并生成画图所需的横纵坐标对
 */
void interpolateWithCMSIS(void)
{
    arm_linear_interp_instance_f32 interp;

    // 初始化插值对象
    interp.nValues   = freq_index;       // 实际扫频点数
    interp.pYData    = amp_list;         // 原始幅值列表
    interp.x1        = START_FREQ;       // 最小频率
    interp.xSpacing  = (float32_t)STEP_FREQ; // 频率间隔（均匀）

    for (uint32_t i = 0; i < BODE_PLOT_POINTS; i++) {
        // 显示横坐标直接用 1~300
        x_display[i] = i + 1;

        // 映射为真实频率（线性映射）
        float interp_freq = START_FREQ + ((END_FREQ - START_FREQ) * i) / (float)(BODE_PLOT_POINTS - 1);

        // CMSIS 插值计算
        float amp = arm_linear_interp_f32(&interp, interp_freq);

        // 防止 log(0)
        if (amp < 1e-6f) amp = 1e-6f;
        db_display[i] = 20.0f * log10f(amp);
    }
}


/**
 * @brief 处理一个频点：分析、存储、更新频率、重设 PWM 周期
 */
void processOneFrequencyPoint(void)
{
    // 1. 计算当前幅值
    float amplitude = calculateAmplitude(adc_buffer, SAMPLE_COUNT);
    amp_list[freq_index] = amplitude;
    freq_list[freq_index] = current_freq;

    freq_index++;

    // 2. 判断是否完成扫频
    if (freq_index < MAX_FREQ_POINTS) {
        current_freq = START_FREQ + freq_index * STEP_FREQ;
        setSineFreq(current_freq); //设置SPWM模拟苏好处正弦波频率current_freq
    }
    else {
        // 扫频完成
        // 可以封装成一个初始化函数
        countinuous_mode = 0; 
        flag = 1;
        DL_TimerA_stopCounter(TIMER_1_INST);   //关闭采样定时器

        //调试
        // if(flag == 1){
        //     __BKPT();
        // }

        //interpolateWithCMSIS();  // 计算插值数据以显示波特图

    }
}



/**
 * @brief 在中断回调函数里面分析计算
 */

void ADC12_0_INST_IRQHandler(void) {
    switch (DL_ADC12_getPendingInterrupt(ADC12_0_INST)) {
    case DL_ADC12_IIDX_DMA_DONE: {
        // 停—改—启”成本过高，直接调用 DriverLib 的 setLoadValue/setCompareValue，效果上就是“本周期按旧配置跑，下一周期用新配置跑
        // 1. 停止所有定时器
        DL_TimerA_stopCounter(TIMER_1_INST);   //关闭采样定时器
        //DL_TimerA_stopCounter(TIMER_0_INST);
        //DL_TimerG_stopCounter(PWM_0_INST);

        //调试
        if(current_freq >= 990){
            __BKPT();
        }

        // 2. 单次计算频率-幅值对 并 改变SPWM正弦波的频率
        processOneFrequencyPoint();  

        // 3.如果计算完成，就把结果发送到串口
        // 这里写串口发送函数

        // 停—改—启”成本过高，直接调用 DriverLib 的 setLoadValue/setCompareValue，效果上就是“本周期按旧配置跑，下一周期用新配置跑
        // 4. 如果是连续采集模式并且没采集完成，就重启所有定时器
        if((countinuous_mode !=0) && (flag == 0)){
            //DL_TimerG_startCounter(PWM_0_INST);  //启动TIMG0输出PWM波
            //DL_TimerA_startCounter(TIMER_0_INST);  //重启控制PWM的定时器
            DL_TimerA_startCounter(TIMER_1_INST);  //重启采样定时器
        }
        break;
    }
    default:
        break;
    }
}






