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

#include "arm_math.h"
#include "ti_msp_dl_config.h"

#include "calculation.h"
#include "sampling.h"
#include "bmp.h"
#include "oled.h"
#include "ad9910.h"

//adc采集相关参数
#define FFT_SIZE 1024
volatile uint32_t sample_rate = 102400;
int16_t gADCSamples[FFT_SIZE];
extern float32_t gADCSamples_Ten_Period[500];  

//fft相关参数
float32_t inputSignal[FFT_SIZE*2]; // FFT 输入信号数组
float32_t fftOutput[FFT_SIZE]; // FFT 输出数组
extern float32_t correctedFreq[5]; //存储基频和谐波频率的数组，从calculation.c extern来的

//ad9850参数
uint8_t phase = 0;

//算幅值的参数
float32_t avg = 0;
float32_t v = 0;

char avg_char[32];
char v_char[32];    
int main(void)
{
    SYSCFG_DL_init();

    OLED_Init(); //初始化OLED
    OLED_Clear(); //清屏


    // 初始化AD9910
    AD9910_Init();
    //AD9910_PhaseWrite(0);
    AD9910_FreWrite(1000);
    AD9910_AmpWrite(16383);
    
    DL_DMA_setSrcAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)0x40556280);
    DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)&gADCSamples[0]);
    DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);  // 配置DMA

    NVIC_EnableIRQ(ADC12_0_INST_INT_IRQN); //注册adc中断

    DL_TimerA_startCounter(TIMER_0_INST); //启动定时器开始ADC采集
  

    while (1) {
        
    }
}

void ADC12_0_INST_IRQHandler(void) {
  switch (DL_ADC12_getPendingInterrupt(ADC12_0_INST)) {
    case DL_ADC12_IIDX_DMA_DONE:{
        //停止定时器采样
        DL_TimerA_stopCounter(TIMER_0_INST);

        //处理
        FFT_Process();
        Calculate_Corrected_Base_Freq_Mag();
        Extract_Corrected_Harmonic_Freq_Mag();


        // 测试发串口数据  
        char messageTHD[300];  
        sprintf(messageTHD, "page0.t1.txt=\"THD:%.4f\"\xff\xff\xff", 0.02); 
        uart_SendStr(messageTHD); 
        
        //延迟100ms
        delay_ms(100);
        //重新启动定时器采样
        DL_TimerA_startCounter(TIMER_0_INST); 
        break;
    }
    default:
        break;
  }
}