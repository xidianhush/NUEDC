#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.H"
#include "Timer.h"



int main(void)
{
	OLED_Init();
	Timer_Init();
	
	OLED_ShowString(2,3,"FUCK");
	
	
	while (1)
	{
		
	}
}