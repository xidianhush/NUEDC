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
#include "ti/driverlib/dl_gpio.h"
#include "ti_msp_dl_config.h"
#include "stdio.h"
#include "string.h"

#include "calculation.h"
#include "sampling.h"
#include "oled.h"




//adc采集相关参数
#define FFT_SIZE 1024
volatile uint32_t sample_rate = 250000;
int16_t gADCSamples[FFT_SIZE];
extern float32_t gADCSamples_Ten_Period[500];  

//fft相关参数
float32_t inputSignal[FFT_SIZE*2]; // FFT 输入信号数组
float32_t fftOutput[FFT_SIZE]; // FFT 输出数组
extern float32_t correctedFreq[5]; //存储基频和谐波频率的数组，从calculation.c extern来的

//变采样相关参数
volatile uint32_t DefaultPeriodNs = 4000; //4000ns
volatile float32_t EquivalentPeriodNs = 40; //40ns

//判断波形相关参数
extern float32_t correctedTHD;

__IO WaveType detectedWave = 0;
float32_t THD;

float32_t real_Period = 0.0f;
float32_t real_Freq = 0.0f;

/* 全局变量定义 */
volatile uint32_t gCaptureCnt;      // 存储捕获到的定时器计数值（用于计算周期）
volatile bool gSynced;              // 同步标志，用于标识是否成功捕获到第一个边沿
volatile bool gCheckCaptures;       // 捕获完成标志，通知主循环处理新数据
uint32_t gLoadValue;                // 定时器重载值（取决于定时器配置的周期）


//蓝牙传输相关
#define USART_TX_LEN 11	//数据包大小
uint8_t USART_TX_BUF[USART_TX_LEN];	//数据包缓存区

//gADCSamples_Ten_Period[i];前50个数据
float V_first[50];
float V_second[50];

void Int_to_Byte(int i,uint8_t *byte)
{

	unsigned long longdata = 0;
	longdata = *(unsigned long*)&i;          
	byte[3] = (longdata & 0xFF000000) >> 24;
	byte[2] = (longdata & 0x00FF0000) >> 16;
	byte[1] = (longdata & 0x0000FF00) >> 8;
	byte[0] = (longdata & 0x000000FF);

}
void Float_to_Byte(float f,uint8_t *byte)
{

	unsigned long longdata = 0;
	longdata = *(unsigned long*)&f;          
	byte[3] = (longdata & 0xFF000000) >> 24;
	byte[2] = (longdata & 0x00FF0000) >> 16;
	byte[1] = (longdata & 0x0000FF00) >> 8;
	byte[0] = (longdata & 0x000000FF);

}


int ble_send(uint8_t *data, int len)
{
    // for(int j=0;j<len;j++)
    // {
    //     char final_data[j]=str(data[j]);
    // }
    uart_SendStr(data);
}

int main(void) {
  SYSCFG_DL_init();

  
  Init_Window(); // 初始化窗
  OLED_Init(); //初始化OLED
  OLED_Clear(); //清屏

  DL_GPIO_setPins(GPIO_Sign_PORT, GPIO_Sign_PIN_Sign_PIN);
  DL_GPIO_togglePins(GPIO_Sign_PORT, GPIO_Sign_PIN_Sign_PIN);
  
  DL_DMA_setSrcAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)0x40556280);
  DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t)&gADCSamples[0]);
  DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);  // 配置DMA

  NVIC_EnableIRQ(CAPTURE_0_INST_INT_IRQN); //开启定时器捕获中断,

  NVIC_EnableIRQ(ADC12_0_INST_INT_IRQN); //注册adc中断

  DL_TimerA_startCounter(TIMER_0_INST); //启动定时器开始ADC采集
  

  
  /*
     * This value is used to reload timer manually. Due to timer capture
     * limitation
     */
    gLoadValue = DL_TimerG_getLoadValue(CAPTURE_0_INST);

    /* Initialize capture global states */
   /* 初始化捕获相关状态标志 */
    gSynced        = false;     // 初始未同步
    gCheckCaptures = false;     // 初始无新捕获数据

    /*
     * Forcing timers to halt immediately to prevent timers getting out of sync
     * when code is halted
     */
    //DL_TimerG_setCoreHaltBehavior(CAPTURE_0_INST, DL_TIMER_CORE_HALT_IMMEDIATE); //开启定时器捕获功能

    NVIC_EnableIRQ(CAPTURE_0_INST_INT_IRQN); //开启定时器捕获中断
    
   

  while (1) {



  }
}

void ADC12_0_INST_IRQHandler(void) {
  switch (DL_ADC12_getPendingInterrupt(ADC12_0_INST)) {
    case DL_ADC12_IIDX_DMA_DONE:{
        DL_TimerA_stopCounter(TIMER_0_INST);

        /* 变采样之后的计算 */   
        // 如果启动了变采样，就用变的数据进行计算
        if(Sampling_IsEquivalentMode()){

            Extract_Integer_Period_Signal(20);  //提取10个整数周期波形
            FFT_Process(); // 执行 FFT 计算
            Calculate_Corrected_Base_Freq(); // 计算校正后的基频

            //如果基频小于5k，就直到开启变采样后再输出基频结果
            if(!Judge_Base_Freq_Bigger_Than(5000)){
                correctedFreq[0] = correct_Wave(correctedFreq[0]);
                //发送基频
                char Freq[32];
                sprintf(Freq, "Freq:%.2f", correctedFreq[0]);
                OLED_ShowString(0,4,(uint8_t *)Freq, 16); 
            }
            
            Detect_Wave_Show_Result(); //执行判断波形
            Calculate_and_Show_Vpp(); //算vpp并发出来
            
            Sampling_DisableEquivalentMode(); //现在计算完了，就关掉等效采样，恢复默认平均采样          

        }

        /* 粗测 */
        //如果没有启动等效采样，就先算基频,一是为计算等效采样的周期做准备，二是为直接计算大于5k的信号做准备
        else
        {   
            FFT_Process(); // 执行 FFT 计算
            Calculate_Corrected_Base_Freq(); // 计算校正后的基频
            
            //如果基频大于5k，就直接输出基频结果
            if(Judge_Base_Freq_Bigger_Than(5000)){
                correctedFreq[0] = correct_Wave(correctedFreq[0]);
                
                char Freq[32];
                sprintf(Freq, "Freq:%.2f", correctedFreq[0]); //发直测基波
                OLED_ShowString(0,4,(uint8_t *)Freq, 16);  //发送基频到OLED
                
            }

            //如果基频不比1k大，用输入捕获方法测低频
            else if(!Judge_Base_Freq_Bigger_Than(800)){
                DL_GPIO_setPins(GPIO_Sign_PORT, GPIO_Sign_PIN_Sign_PIN);
                delay_ms(50);

                gLoadValue = DL_TimerG_getLoadValue(CAPTURE_0_INST);
   
                gSynced        = false;     // 初始未同步
                gCheckCaptures = false;     // 初始无新捕获数据

                /*
                * Forcing timers to halt immediately to prevent timers getting out of sync
                * when code is halted
                */
                //DL_TimerG_setCoreHaltBehavior(CAPTURE_0_INDL_TIMER_CORE_HALT_IMMEDIATE); //开启定时器捕获功能

                
                DL_TimerG_startCounter(CAPTURE_0_INST); //使能定时器计数
                break;
            }
            
            Sampling_EnableEquivalentMode(); //现在可以根据计算的基频启动
                    
        }
        //先延时100ms再开启采样，防止波形切换卡死
        
        for(int i =0;i<10;i++)
        {
            V_first[i]=gADCSamples[50+i];
            //V_first[i]= i+1;
            V_second[i] = gADCSamples_Ten_Period[i];
        }

        for (int j =0;j<50;j++)
        {
            USART_TX_BUF[0] = 0xA5;	

            Int_to_Byte(V_first[j],&USART_TX_BUF[4]);

            Float_to_Byte(V_second[j],&USART_TX_BUF[8]);

            USART_TX_BUF[9] =(uint8_t) ((USART_TX_BUF[1]+USART_TX_BUF[2]+USART_TX_BUF[3]+USART_TX_BUF[4]+USART_TX_BUF[5]+USART_TX_BUF[6]+USART_TX_BUF[7]+USART_TX_BUF[8])&0xff);
            
            USART_TX_BUF[10] = 0x5A;

            //ble_send(USART_TX_BUF,11);

            for (int i =0;i<11;i++)
            {
                DL_UART_Main_transmitDataBlocking(UART_0_INST, USART_TX_BUF[i]);
            }
        }
        delay_ms(100);
        //重新启动定时器采样
        DL_TimerA_startCounter(TIMER_0_INST); 
        break;
    }
    default:
        break;
  }
}

void CAPTURE_0_INST_IRQHandler(void)
{
    switch (DL_TimerG_getPendingInterrupt(CAPTURE_0_INST)) {        
        case DL_TIMERG_IIDX_CC1_DN:
            if (gSynced == true) {
                gCaptureCnt = DL_TimerG_getCaptureCompareValue(
                    CAPTURE_0_INST, DL_TIMER_CC_1_INDEX);
                uint32_t Period = gLoadValue - gCaptureCnt;
                // 计算周期（确保pwmPeriod已正确定义）
                real_Period = (float)Period * 8e-6f;  // 8μs转秒：8e-6
                real_Freq = 1.0f / real_Period;  // 使用浮点除法

                //将结果发送到OLED
                char Freq[32];
                sprintf(Freq, "Freq:%.2f", real_Freq); //发直测基波
                OLED_ShowString(0,4,(uint8_t *)Freq, 16); 

                

                

                // 拉低电平
                //DL_GPIO_togglePins(GPIO_Sign_PORT, GPIO_Sign_PIN_Sign_PIN);
                DL_GPIO_clearPins(GPIO_Sign_PORT, GPIO_Sign_PIN_Sign_PIN);
                gCheckCaptures = true;
                DL_TimerG_stopCounter(CAPTURE_0_INST); //使能定时器计数
                //DL_TimerG_setCoreHaltBehavior(CAPTURE_0_INST, DL_TIMER_CORE_HALT_FREE_RUN);
                DL_TimerA_startCounter(TIMER_0_INST);  //重新启动定时器采样
            } else {
                gSynced = true;
            }
            /* Manual reload is needed to workaround timer capture limitation */
            DL_TimerG_setTimerCount(CAPTURE_0_INST, gLoadValue);
            break;
        case DL_TIMERG_IIDX_ZERO:
            /* If Timer reaches zero then no PWM signal is detected and it
             * requires re-synchronization
             */
            
            // 拉低电平
            DL_GPIO_clearPins(GPIO_Sign_PORT, GPIO_Sign_PIN_Sign_PIN);
            DL_TimerA_startCounter(TIMER_0_INST);  //重新启动定时器采样
            gSynced = false;
            break;
        default:
            // 拉低电平
            DL_GPIO_clearPins(GPIO_Sign_PORT, GPIO_Sign_PIN_Sign_PIN);
            break;
    }
}
