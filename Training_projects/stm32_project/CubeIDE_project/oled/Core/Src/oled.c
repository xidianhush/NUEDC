/*
 * oled.c
 *
 *  Created on: Feb 17, 2025
 *      Author: 29144
 */


#include "oled.h"


#define OLED_ADDRESS 0X78

void OLED_SendCmd(uint8_t cmd){
    uint8_t sendBuffer[2];
    sendBuffer[0] = 0x00;
    sendBuffer[1] = cmd;
    HAL_I2C_Master_Transmit(&hi2c1, OLED_ADDRESS, sendBuffer, 2, HAL_MAX_DELAY);
}

void OLED_Init(){

    OLED_SendCmd(0xAE);
	OLED_SendCmd(0x20);
	OLED_SendCmd(0x00);
    OLED_SendCmd(0x21);
    OLED_SendCmd(0x00);
    OLED_SendCmd(0xff);
    OLED_SendCmd(0x22);
    OLED_SendCmd(0x00);
    OLED_SendCmd(0x07);
	OLED_SendCmd(0xc8);
	OLED_SendCmd(0x40);
	OLED_SendCmd(0x81);
	OLED_SendCmd(0xff);
	OLED_SendCmd(0xa1);
	OLED_SendCmd(0xa6);
	OLED_SendCmd(0xa8);
	OLED_SendCmd(0x3F);
	OLED_SendCmd(0xa4);
	OLED_SendCmd(0xd3);
	OLED_SendCmd(0x00);
	OLED_SendCmd(0xd5);
	OLED_SendCmd(0xf0);
	OLED_SendCmd(0xd9);
	OLED_SendCmd(0x22);
	OLED_SendCmd(0xda);
	OLED_SendCmd(0x12);
	OLED_SendCmd(0xdb);
	OLED_SendCmd(0x20);
	OLED_SendCmd(0x8d);
	OLED_SendCmd(0x14);
	OLED_SendCmd(0xaf);

}

void OLED_Test(){
    OLED_SendCmd(0xB0);
    OLED_SendCmd(0x02);
    OLED_SendCmd(0x10);

    uint8_t sendBuffer = {0x40, 0xAA};
    HAL_I2C_Master_Transmit(&hi2c1, OLED_ADDRESS, &sendBuffer, 2, HAL_MAX_DELAY);
}
