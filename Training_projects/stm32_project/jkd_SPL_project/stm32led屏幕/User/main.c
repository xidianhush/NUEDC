#include "stm32f10x.h"          // Device headerint 
#include "Delay.h"
#include "OLED.H"
int main(void)
{
	OLED_Init();
	
	OLED_ShowChar(1,1,'E');
	OLED_ShowString(2,3,"FUCK");
	OLED_ShowNum(3,1,12345,6);
	
	while (1)
	{
		
	}
}