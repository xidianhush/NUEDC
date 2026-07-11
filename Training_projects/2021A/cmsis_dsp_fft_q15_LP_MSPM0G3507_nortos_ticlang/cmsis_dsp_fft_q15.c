/*
 * Copyright (c) 2021, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "arm_const_structs.h"
#include "arm_math.h"
#include "ti_msp_dl_config.h"
#include "stdio.h"
#include "string.h"

#include "calculation.h"
#include "sampling.h"

//adc采集相关参数
#define FFT_SIZE 1024
volatile uint32_t sample_rate = 102400;
int16_t gADCSamples[FFT_SIZE];

//fft相关参数
float32_t inputSignal[FFT_SIZE*2];// FFT 输入信号数组
float32_t fftOutput[FFT_SIZE];// FFT 输出数组

//等效采样相关参数
volatile uint32_t DefaultPeriodNs = 2000; //2000ns
volatile float32_t EquivalentPeriodNs = 40; //40ns

//计算  THD相关参数
extern float32_t correctedTHD;




/*
 * This sample array contains a reference signal with two frequency components:
 *   sine wave of amplitude of 0.5 and 2kHz frequency, and
 *   sine wave of amplitude of 0.25 and 4kHz frequency
 * The sample frequency of the signal is 100kHz.
 */

/* Expected Maximum amplitude and frequency index of FFT */
#define GOLDEN_FFT_MAX_FREQ_INDEX (5)

/* Array with FFT results */
//volatile uint32_t gFFTOutput[NUM_SAMPLES * 2];
/* Maximum amplitude of FFT */
volatile uint32_t gFFTmaxValue;
/* Index of maximum frequency */
volatile uint32_t gFFTmaxFreqIndex;

int main(void) {
  SYSCFG_DL_init();

  

  /* Configure DMA source, destination and size */
  DL_DMA_setSrcAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)0x40556280);
  DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)&gADCSamples[0]);
  DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);

  /* Setup interrupts on device */
  NVIC_EnableIRQ(ADC12_0_INST_INT_IRQN);

  
    

  while (1) {
    

    /*
     * The following results are expected:
     * gFFTOutput = FFT output of the signal
     * gFFTmaxFreqIndex = 5
     *  Note that bin 5 corresponds to ~1,953Hz +- ~195Hz, which represents
     *  the 2kHz major component.
     *  The next higher component in the FFT is bin 10 which corresponds to
     *  the ~3,906Hz +- ~195Hz, representing the 4kHz component.
     */

    // if (gFFTmaxFreqIndex != GOLDEN_FFT_MAX_FREQ_INDEX) {
    //     __BKPT(0);
    // }

    
    

}
}

/* This function results in approximately ms ms of delay assuming CPUCLK_FREQHz CPU_CLK */
void delay_ms(uint32_t ms)
{
    while(ms--)
        delay_cycles(32000000 / 1000);
}

uint8_t map_adc_to_8bit(uint16_t adc_value)
{
  // 将ADC值从0-4095映射到0-max_pixel
  return (uint8_t)((adc_value * 264) / 4095);
}
void ADC12_0_INST_IRQHandler(void) {
  

  switch (DL_ADC12_getPendingInterrupt(ADC12_0_INST)) {
    case DL_ADC12_IIDX_DMA_DONE:{
        DL_TimerA_stopCounter(TIMER_0_INST);
        // process
    
        // 如果启动了等效采样，就用等效采样的数据进行计算
        if(Sampling_IsEquivalentMode()){
            //如果已经启动等效采样，就按照等效采样的计算。下面的代码和Calculate()是一样的，可以用calculate()替换
            FFT_Process(); // 执行 FFT 计算
            Calculate_Corrected_Base_Freq(); // 计算校正后的基频
            Extract_Corrected_Mag(); // 计算校正后的幅值
            Calculate_Corrected_THD(); // 计算校正后的 THD

            // //延时100ms
            delay_ms(100);



            
            //现在计算完了，就关掉等效采样，恢复默认平均采样
            Sampling_DisableEquivalentMode();
                       
            
        }
        else{
            //如果没有启动等效采样，就先算基频,为计算等效采样的周期做准备
            FFT_Process(); // 执行 FFT 计算
            Calculate_Corrected_Base_Freq(); // 计算校正后的基频
            
            //好了，现在可以根据计算的基频启动
            Sampling_EnableEquivalentMode();
                
        }
        //__BKPT();
       
        //发送数据给串口屏
        char messageTHD[300];
        sprintf(messageTHD, "page0.t1.txt=\"THD:%.4f\"\xff\xff\xff", correctedTHD); //发THD
        uart_SendStr(messageTHD);

        //重新启动定时器采样
        DL_TimerA_startCounter(TIMER_0_INST); 
        break;
    }
    default:
        break;
  }
}
