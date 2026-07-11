#ifndef __CALCULATION_H__
#define __CALCULATION_H__

#include "stm32f4xx_hal.h"
#include <math.h>
#include <string.h>
#include <stdio.h>




/**
 * @brief 直接从ADC数据计算信号的峰峰值(Vpp)
 */
float_t Calculate_Vpp_From_ADC(uint16_t* adc_buffer, 
                             uint32_t num_cycles,
                             uint32_t points_per_cycle
                             ) ;

/**
 * @brief 计算R_i
 */
void Calculate_R_i(void);   

/**
 * @brief 计算A_u
 */
void Calculate_A_u(void);

/**
 * @brief 计算R_o
 */
void Calculate_R_o(void);


#endif // __CALCULATION_H__