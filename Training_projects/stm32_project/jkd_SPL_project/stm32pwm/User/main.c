#include "stm32f10x.h"          // Device headerint 
#include "Delay.h"
#include "OLED.h"
#include "Motor.h"

int main(void)
{
	OLED_Init();
	Motor_Init();
	
	int speed = 0;
	Motor_SetSpeed(speed);
	
	
	
	OLED_ShowString(2,3,"");
	OLED_ShowNum(3,1,speed,6);
	while (1)
	{
		
	}
}