#include "stm32f4xx_hal.h"  
#include <math.h>
#include <string.h>
#include "stdio.h"

#include "calculation.h"
#include "swap.h"
#include "adc.h"
#include "tim.h"
#include "ad9850.h"

// 画波特图相关参数
float_t A[299] = {0}; // 存储A_u数据
extern float_t A_u; // 电路增益

//扫频输出
void linear_Swap (void)
{
	uint32_t freq_min = 1000;
	uint32_t freq_max = 300000;
	uint32_t step = 1000;
	uint32_t target = (freq_max - freq_min) / step ;
	uint16_t arr = 0;
	
	
	//改变输出频率和ADC采样率
	for (int i=0;i<=target;i++)
	{
		uint16_t sample_rate = 100 * (freq_min + i * step);
		arr = 1680 / (i + 1); // 计算ADC采样率
		if(arr < 2){
			arr = 2; // arr的最小值
		}
		__HAL_TIM_SET_AUTORELOAD(&htim3, arr);
		AD9850_WriteCmd(0, freq_min + i * step);
		Calculate_R_i(); // 计算R_i
		Calculate_A_u(); // 计算A_u
		A[i] = A_u; // 存储A_u数据
	}

}


	