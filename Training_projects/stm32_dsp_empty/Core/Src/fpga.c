#include "fpga.h"
#include "gpio.h"

void fpga_reset(void){
    
}

void fpga_mux_send_0(void){
    HAL_GPIO_WritePin(mux0_GPIO_Port, mux0_Pin, GPIO_PIN_RESET); // 
    HAL_GPIO_WritePin(mux1_GPIO_Port, mux1_Pin, GPIO_PIN_RESET); // 
    HAL_GPIO_WritePin(mux2_GPIO_Port, mux2_Pin, GPIO_PIN_RESET); // 
}

void fpga_mux_send_1(void){
    HAL_GPIO_WritePin(mux0_GPIO_Port, mux0_Pin, GPIO_PIN_SET); // 
    HAL_GPIO_WritePin(mux1_GPIO_Port, mux1_Pin, GPIO_PIN_RESET); // 
    HAL_GPIO_WritePin(mux2_GPIO_Port, mux2_Pin, GPIO_PIN_RESET); // 
}

void fpga_mux_send_2(void){
    HAL_GPIO_WritePin(mux0_GPIO_Port, mux0_Pin, GPIO_PIN_RESET); // 
    HAL_GPIO_WritePin(mux1_GPIO_Port, mux1_Pin, GPIO_PIN_SET); // 
    HAL_GPIO_WritePin(mux2_GPIO_Port, mux2_Pin, GPIO_PIN_RESET); // 
}

void fpga_mux_send_3(void){
    HAL_GPIO_WritePin(mux0_GPIO_Port, mux0_Pin, GPIO_PIN_SET); // 
    HAL_GPIO_WritePin(mux1_GPIO_Port, mux1_Pin, GPIO_PIN_SET); // 
    HAL_GPIO_WritePin(mux2_GPIO_Port, mux2_Pin, GPIO_PIN_RESET); // 
}

void fpga_mux_send_4(void){
    HAL_GPIO_WritePin(mux0_GPIO_Port, mux0_Pin, GPIO_PIN_RESET); // 
    HAL_GPIO_WritePin(mux1_GPIO_Port, mux1_Pin, GPIO_PIN_RESET); // 
    HAL_GPIO_WritePin(mux2_GPIO_Port, mux2_Pin, GPIO_PIN_SET); // 
}

void fpga_mux_send_7(void){
    HAL_GPIO_WritePin(mux0_GPIO_Port, mux0_Pin, GPIO_PIN_SET); // 
    HAL_GPIO_WritePin(mux1_GPIO_Port, mux1_Pin, GPIO_PIN_SET); // 
    HAL_GPIO_WritePin(mux2_GPIO_Port, mux2_Pin, GPIO_PIN_SET); // 
}

