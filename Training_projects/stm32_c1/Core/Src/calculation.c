#include "stm32f4xx_hal.h"  
#include <math.h>
#include <string.h>
#include "stdio.h"

#include "calculation.h"
#include "pwmgeneration.h"

#define SAMPLE_COUNT 2048
#define START_FREQ 10
#define END_FREQ   1000
#define STEP_FREQ  10
#define MAX_FREQ_POINTS ((END_FREQ - START_FREQ)/STEP_FREQ + 1)

#define PLOT_POINTS 300

extern uint16_t adc_buffer[SAMPLE_COUNT]; // DMA目标地址
float freq_list[MAX_FREQ_POINTS];  // 扫频频率表
float amp_list[MAX_FREQ_POINTS];   // 存储每个频率下的幅值
__IO uint32_t freq_index = 0;
uint32_t current_freq = START_FREQ;

uint16_t countinuous_mode = 1; //先设置成1
uint16_t flag = 0;

uint16_t max_pixel_num = 300; //最大像素点数
uint16_t baud_y[PLOT_POINTS]; //串口屏波特图显示纵坐标
uint16_t baud_x[PLOT_POINTS]; //串口屏波特图显示横坐标

uint16_t wave_y[PLOT_POINTS]; //串口屏波特图显示纵坐标
uint16_t wave_x[PLOT_POINTS]; //串口屏波特图显示横坐标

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
 * @brief 返回amp_list数组中最大值的索引
 */
uint32_t getMaxAmplitudeIndex(void)
{
    float max_value = 0.0f;
    uint32_t max_index = 0;
    for (uint32_t i = 0; i < freq_index; i++) {
        if (amp_list[i] > max_value) {
            max_value = amp_list[i];
            max_index = i;
        }
    }
    return max_index;
}

/**
 * @brief 归一化
 */
uint8_t map_adc_to_8bit(uint16_t value)
{
  // 将ADC值从0-4095映射到0-max_pixel
  return (uint8_t)((value * 200) / 4095);
}

/**
 * @brief 画波特图
 */
void baudPlot(void)
{
    for(int i = 0; i < MAX_FREQ_POINTS; i++)
    {
        uint16_t display_x = log10(freq_list[i]) * 100; //对数坐标
        baud_y[display_x] = amp_list[i]; //存储波形数据
    }

    
    baud_y[0] = 0; //第一个数据为0，防止出现负数
    for(int j = 1; j < max_pixel_num; j++)
    {
        if(baud_y[j] == 0)
        {
            baud_y[j] = baud_y[j-1]; //如果没有数据，就用前一个数据
        }
        else if(baud_y[j] > 0)
        {
            baud_y[j] = baud_y[j]; //如果有数据，就用这个数据
        }
        else
        {
            baud_y[j] = 0; //如果小于0，就置为0
        }
    }

    //向曲线s0的通道0透传400个数据,addt指令不支持跨页面
    printf("addt s0.id,0,300\xff\xff\xff");

    //等待适量时间
    HAL_Delay(20);

    for(int i =0;i<300;i++)
    {

      uint8_t mapped_value = map_adc_to_8bit(baud_y[i]); //映射到0-200
      printf("%c", mapped_value);
    }

    //确保透传结束，以免影响下一条指令
    printf("\x01\xff\xff\xff");

}

/**
 * @brief 提取一个周期
 */
void extractSubArray(const uint16_t* adc_buffer, int adc_buffer_size, int length, uint16_t* wave_y) 
{
    if (adc_buffer == NULL || adc_buffer_size <= 0 || length <= 0 || wave_y == NULL) {
        return; // 参数无效，直接返回
    }

    // 找到最大元素的索引
    uint16_t max_index = 0;
    uint16_t max_value = adc_buffer[0];
    for (int i = 1; i < adc_buffer_size; ++i) {
        if (adc_buffer[i] > max_value) {
            max_value = adc_buffer[i];
            max_index = i;
        }
    }

    // 清空wave_y数组（假设wave_y已经分配了足够的空间）
    for (int i = 0; i < length; ++i) {
        wave_y[i] = 0;
    }

    if (max_index + length <= adc_buffer_size) {
        // 如果最大值索引后的元素数量足够
        for (int i = 0; i < length; ++i) {
            wave_y[i] = adc_buffer[max_index + i];
        }
    } else {
        // 如果最大值索引后的元素数量不足
        int start_index = (max_index - length + 1) > 0 ? (max_index - length + 1) : 0;
        for (int i = 0; i < length; ++i) {
            wave_y[i] = adc_buffer[start_index + i];
        }
    }
}

/**
 * @brief 画波形图
 */
void wavePlot(void)
{
    
    extractSubArray(adc_buffer, SAMPLE_COUNT, PLOT_POINTS, wave_y); //提取一个周期
    
    for(int i =0;i<PLOT_POINTS;i++)
    {
        uint8_t mapped_value = map_adc_to_8bit(wave_y[i]); //映射到0-200
        printf("add s0.id,0,%d\xff\xff\xff", mapped_value);  //向曲线s0的通道0传输1个数据,add指令不支持跨页面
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
        //DL_TimerA_stopCounter(TIMER_1_INST);   //关闭采样定时器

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







