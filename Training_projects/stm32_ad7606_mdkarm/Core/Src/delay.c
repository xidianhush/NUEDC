
#include "stm32f4xx.h"
#include "delay.h"

void delay_us(uint32_t nus)
{
 uint32_t temp;
 SysTick->LOAD = 18*nus;
 SysTick->VAL=0X00;//��ռĴ���
 SysTick->CTRL=0X01;//
 do
 {
  temp=SysTick->CTRL;//
 }while((temp&0x01)&&(!(temp&(1<<16))));//
     SysTick->CTRL=0x00; //�رռĴ���
    SysTick->VAL =0X00; //��ռĴ���
}
void delay_ms(uint16_t nms)
{
 uint32_t temp;
 SysTick->LOAD = 500*nms;
 SysTick->VAL=0X00;//��ռĴ���
 SysTick->CTRL=0X01;//
 do
 {
  temp=SysTick->CTRL;//
 }while((temp&0x01)&&(!(temp&(1<<16))));//
    SysTick->CTRL=0x00; //
    SysTick->VAL =0X00; //��ռĴ���
}
//void delay_84ns(uint16_t ns)
//{	
//	do{
//	}while(--ns);
//}
void delay_100ns(void)
{	
	
}

void delay_ns(uint16_t ns)
{
    uint32_t count = (72000000 / 1000000) * ns; // 计算所需循环次数，72MHz下每us约72次
    while(count--)
    {
        __NOP(); // 占位空操作，每次__NOP()约为1个时钟周期（13.89ns）
    }
}