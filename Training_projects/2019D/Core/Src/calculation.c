#include "stm32f4xx_hal.h"  
#include <math.h>
#include <string.h>
#include "stdio.h"

#include "main.h"
#include "stm32f4xx_it.h"
#include "adc.h"
#include "gpio.h"
#include "dma.h"
#include "tim.h"
#include "calculation.h"
#include "pwmgeneration.h"



/*求R_i,R_o,A的部分*/ 
// ADC采集相关参数
extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc2;
extern ADC_HandleTypeDef hadc3;
#define SAMPLE_COUNT 2048
uint16_t adc1_buffer[SAMPLE_COUNT];
uint16_t adc2_buffer[SAMPLE_COUNT];
uint16_t adc3_buffer[SAMPLE_COUNT];
__IO uint8_t AdcConvEnd1 = 0; // ADC0采集完成标志位
__IO uint8_t AdcConvEnd2 = 0; // ADC1采集完成标志位
__IO uint8_t AdcConvEnd3 = 0; // ADC3采集完成标志位


// 计算相关参数
float_t adc_buffer_five_period[500]; // 存储10个周期的ADC采样数据
float_t vpp;
uint16_t Vpp_after_voltage_lift = 0; //dds经过agc和电压升压后正弦信号的峰峰值
uint16_t Vpp_R_standard = 0; //R标两端正弦信号的峰峰值

// 计算R_i相关参数
float_t voltage_buffer_period[500]; //存储10个周期的电压数据
float_t R_i = 0.0f; // 输入电阻
float_t R_standard = 5100.0; //R标电阻值
float_t vpp_Udds = 0.0f; //dds峰峰值
float_t vpp_U_standard = 0.0f; //R标峰峰值
uint16_t multiple_Udds = 28; 
uint16_t multiple_U_standard = 21; 

// 计算R_o相关参数
float_t U_o = 0.0f; // 继电器开路是的输出电压
float_t U_L = 0.0f; // 继电器闭合是的输出电压
float_t R_L = 2000.0f; // 负载电阻值
float_t R_o = 0.0f; // 输出电阻

// 计算A_u相关参数
float_t A_u = 0.0f; // 电路增益






/*画波特图的部分*/ 
// 频率扫描相关参数
#define START_FREQ 10
#define END_FREQ   1000
#define STEP_FREQ  10
#define MAX_FREQ_POINTS ((END_FREQ - START_FREQ)/STEP_FREQ + 1)
#define PLOT_POINTS 300


float freq_list[MAX_FREQ_POINTS];  // 扫频频率表
float amp_list[MAX_FREQ_POINTS];   // 存储每个频率下的幅值
__IO uint32_t freq_index = 0;
uint32_t current_freq = START_FREQ;

uint16_t countinuous_mode = 1; //先设置成1


uint16_t max_pixel_num = 300; //最大像素点数
uint16_t baud_y[PLOT_POINTS]; //串口屏波特图显示纵坐标
uint16_t baud_x[PLOT_POINTS]; //串口屏波特图显示横坐标

uint16_t wave_y[PLOT_POINTS]; //串口屏波特图显示纵坐标
uint16_t wave_x[PLOT_POINTS]; //串口屏波特图显示横坐标




/**
 * @brief 直接从ADC数据计算信号的峰峰值(Vpp)
 * @param adc_buffer ADC采集的原始数据缓冲区
 * @param num_cycles 要分析的周期数
 * @param points_per_cycle 每个周期的采样点数
 * @return 计算得到的信号峰峰值(Vpp)
 */
float_t Calculate_Vpp_From_ADC(uint16_t* adc_buffer, 
                             uint32_t num_cycles,
                             uint32_t points_per_cycle
                             ) {
    // 1. 参数校验
    if (adc_buffer == NULL || num_cycles == 0 || points_per_cycle == 0) {
        return 0.0f;
    }

    // 2. 计算总点数并提取整数周期数据(同时转换为电压值)
    uint32_t total_points = points_per_cycle * num_cycles;
    for (uint32_t i = 0; i < total_points; i++) {
        voltage_buffer_period[i] = adc_buffer[i + 50] * 3.3f / 4095.0f;
    }

    // 3. 计算信号的最大值和最小值
    float_t max = voltage_buffer_period[0];
    float_t min = voltage_buffer_period[0];
    for (uint32_t i = 1; i < total_points; i++) {
        if (voltage_buffer_period[i] > max) {
            max = voltage_buffer_period[i];
        }
        if (voltage_buffer_period[i] < min) {
            min = voltage_buffer_period[i];
        }
    }

    // 4. 计算直流分量并去除
    float_t dc_offset = (max + min) * 0.5f;
    float_t sum_of_squares = 0.0f;
    for (uint32_t i = 0; i < total_points; i++) {
        float_t ac_component = voltage_buffer_period[i] - dc_offset;
        sum_of_squares += ac_component * ac_component;
    }

    // 5. 计算平均功率(均方值)
    float_t power = sum_of_squares / (float_t)total_points;

    // 6. 计算并返回峰峰值(Vpp)
    float_t vpp = 2.0f * sqrtf(2.0f * power);

    return vpp;
}

/**
 * @brief 计算R_i
 */
void Calculate_R_i(void)
{
    //开启ADC1和ADC2的DMA采集
    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc1_buffer, SAMPLE_COUNT); //让ADC1去采集SAMPLE_COUNT个数，存放到adc0_buffer数组里
    HAL_ADC_Start_DMA(&hadc2, (uint32_t *)adc2_buffer, SAMPLE_COUNT); //让ADC2去采集SAMPLE_COUNT个数，存放到adc1_buffer数组里
    
    //等待ADC转换完毕
    while (!AdcConvEnd1 ||!AdcConvEnd2)    //等待两个ADC转换完毕
	;

    //计算Udds(ADC1),U标(ADC2)峰峰值
    vpp_Udds = Calculate_Vpp_From_ADC(adc1_buffer,5,100)/(float)multiple_Udds;
    vpp_U_standard = Calculate_Vpp_From_ADC(adc2_buffer,5,100)/(float)multiple_U_standard;

    R_i = vpp_U_standard / (vpp_Udds - vpp_U_standard) * R_standard;
    
    for(int j = 0; j < 20; j++){
        printf("page1.t0.txt=\"R_i%.1f\"\xff\xff\xff", R_i); //把R_i传到串口屏上
        HAL_Delay(10);
    }
   
    //printf("R_i = %f\n", R_i);

    //复位标志位
    AdcConvEnd1 = 0;
    AdcConvEnd2 = 0;
	  
}

/**
 * @brief 计算A_u
 */
void Calculate_A_u(void)
{
    //开启ADC3的采集并计算U_1
    HAL_ADC_Start_DMA(&hadc3, (uint32_t *)adc3_buffer, SAMPLE_COUNT); //让ADC1去采集SAMPLE_COUNT个数，存放到adc0_buffer数组里
    while (!AdcConvEnd3)
    ;
    U_o = Calculate_Vpp_From_ADC(adc3_buffer,5,100);
    AdcConvEnd3 = 0;

    //计算A_u并打印
    A_u = U_o / vpp_U_standard;
    //printf("U_o = %f\n", U_o);
    //printf("A_u = %f\n", A_u);
    
    printf("page1.t1.txt=\"A_u:%.1f\"\xff\xff\xff", A_u); //把A_u传到串口屏上
    HAL_Delay(30);
}

/**
 * @brief 计算R_o
 */
void Calculate_R_o(void){
    // 第一次采集，计算U_o
    HAL_ADC_Start_DMA(&hadc3, (uint32_t *)adc3_buffer, SAMPLE_COUNT); //让ADC1去采集SAMPLE_COUNT个数，存放到adc0_buffer数组里
    while (!AdcConvEnd3)    //等待3个ADC转换完毕
	;
    if(AdcConvEnd3 == 1){
      //printf("AdcConvEnd3 = 1\n");
      

      U_o = Calculate_Vpp_From_ADC(adc3_buffer,5,100);
      //printf("U_o = %f\n", U_o);
    }

    // 第二次采集，计算U_L
    HAL_GPIO_WritePin(Key_GPIO_Port, Key_Pin, GPIO_PIN_SET); // 继电器闭合
    HAL_Delay(50);
    HAL_Delay(100);
    HAL_ADC_Start_DMA(&hadc3, (uint32_t *)adc3_buffer, SAMPLE_COUNT); //让ADC1去采集SAMPLE_COUNT个数，存放到adc0_buffer数组里
    while (!AdcConvEnd3)    //等待3个ADC转换完毕
	;
    if(AdcConvEnd3 == 1){
      //printf("AdcConvEnd3 = 1\n");
      
      U_L = Calculate_Vpp_From_ADC(adc3_buffer,5,100);
      //printf("U_L = %f\n", U_L);
    }

    // 计算R_o并打印
    R_o = -1.4 * ((U_o - 1.7) / (1.7)) * R_L;
    //printf("R_o = %f\n", R_o);
    
    printf("page1.t2.txt=\"R_o:%.1f\"\xff\xff\xff", R_o); //把R_o传到串口屏上
    HAL_Delay(30);

    HAL_GPIO_WritePin(Key_GPIO_Port, Key_Pin, GPIO_PIN_RESET); // 继电器开路
    HAL_Delay(50);
    AdcConvEnd3 = 0; // 复位标志位
    
}



 














