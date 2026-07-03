#include "fuckyou.h"

#define OLED_ADDRESS 0x7A

void OLED_SendCmd(uin8_t cmd){
	uin8_t sendBuffer[2];
	sendBuffer[0] = 0x00;
	sendBuffer[1] = cmd;
	HAL_I2C_Master_Transmit(&hi2c1, OLED_ADDRESS, sendBuffer, 2, HAL_MAX_DELAY);
}

void OLED_Init(){
	OLED_SendCmd(0xAE); //display off
	OLED_SendCmd(0x20);	//Set Memory Addressing Mode
	OLED_SendCmd(0x10);	//00,Horizontal Addressing Mode;01,Vertical Addressing Mode;10,Page Addressing Mode (RESET);11,Invalid
	OLED_SendCmd(0xb0);	//Set Page Start Address for Page Addressing Mode,0-7
	OLED_SendCmd(0xc8);	//Set COM Output Scan Direction
	OLED_SendCmd(0x00); //---set low column address
	OLED_SendCmd(0x10); //---set high column address
	OLED_SendCmd(0x40); //--set start line address
	OLED_SendCmd(0x81); //--set contrast control register
	OLED_SendCmd(0xff); //áá?èμ÷?ú 0x00~0xff
	OLED_SendCmd(0xa1); //--set segment re-map 0 to 127
	OLED_SendCmd(0xa6); //--set normal display
	OLED_SendCmd(0xa8); //--set multiplex ratio(1 to 64)
	OLED_SendCmd(0x3F); //
	OLED_SendCmd(0xa4); //0xa4,Output follows RAM content;0xa5,Output ignores RAM content
	OLED_SendCmd(0xd3); //-set display offset
	OLED_SendCmd(0x00); //-not offset
	OLED_SendCmd(0xd5); //--set display clock divide ratio/oscillator frequency
	OLED_SendCmd(0xf0); //--set divide ratio
	OLED_SendCmd(0xd9); //--set pre-charge period
	OLED_SendCmd(0x22); //
	OLED_SendCmd(0xda); //--set com pins hardware configuration
	OLED_SendCmd(0x12);
	OLED_SendCmd(0xdb); //--set vcomh
	OLED_SendCmd(0x20); //0x20,0.77xVcc
	OLED_SendCmd(0x8d); //--set DC-DC enable
	OLED_SendCmd(0x14); //
	OLED_SendCmd(0xaf); //--turn on oled panel

}

void OLED_Test(){
	OLED_SendCmd(0xB0);
	OLED_SendCmd(0x02);
	OLED_SendCmd(0x10);

	uint8_t sendBuffer[] = {0x40, 0xAA};
	HAL_I2C_Master_Transmit(&hi2c1, OLED_ADDRESS, sendBuffer, sizeof(sendBuffer), HAL_MAX_DELAY);
}
