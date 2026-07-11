/*
 * Copyright (c) 2020, Texas Instruments Incorporated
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

#include "ti_msp_dl_config.h"
#include "arm_const_structs.h"
#include "arm_math.h"
#include "pwmgeneration.h"

//adc采集相关参数
#define SAMPLE_COUNT 2048
int16_t adc_buffer[SAMPLE_COUNT];
int main(void)
{
    SYSCFG_DL_init();

    /*初始化SPWM输出*/
    initSineTableFromValue(0, 3);  //初始化SineTable
    DL_TimerG_startCounter(PWM_0_INST);  //启动TIMG0输出PWM波
    NVIC_EnableIRQ(TIMER_0_INST_INT_IRQN);  //给TIMA0这个产生中断的定时器注册中断
    DL_TimerA_startCounter(TIMER_0_INST);  //启动TIMA0改变duty控制PWM波输出SPWM


    /*初始化adc采集*/
    DL_DMA_setSrcAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)0x40556280); //初始化DMA通道和地址
    DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)&adc_buffer[0]);  //初始化DMA通道和地址
    DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);  //初始化DMA通道和地址

    NVIC_EnableIRQ(ADC12_0_INST_INT_IRQN);  //注册DMA的中断

    DL_TimerA_startCounter(TIMER_1_INST);  //启动定时器TIMA1触发DMA采集
    

    

  

    while (1) {
        
    }
}



