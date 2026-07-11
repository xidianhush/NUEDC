#include "stm32f4xx.h"
#include "AD7606.h"
#include "delay.h"
//-----------------------------------------------------------------
// ��ʼ��������
//-----------------------------------------------------------------
//-----------------------------------------------------------------
// void GPIO_AD7606_Configuration(void)
//-----------------------------------------------------------------
//
// ��������: AD7606�������ú���
// ��ڲ���?: ��
// ���ز���: ��
// ȫ�ֱ���: ��
// ����ģ��: __HAL_RCC_GPIOA_CLK_ENABLE(); HAL_GPIO_DeInit();
// ע������: ��GPIO������ʽ��FSMC������ʽ�µ��������ò�һ��
//			
//-----------------------------------------------------------------
void GPIO_AD7606_Configuration(void)
{ 
	GPIO_InitTypeDef GPIO_InitStructure;

	// ʹ��IO��ʱ��
	    __HAL_RCC_GPIOA_CLK_ENABLE();
			__HAL_RCC_GPIOB_CLK_ENABLE();
		  __HAL_RCC_GPIOE_CLK_ENABLE();
					
	HAL_GPIO_DeInit(GPIOA,GPIO_PIN_5 );//��GPIOx����Ĵ�����ʼ���?Ĭ�ϸ�λֵ
	HAL_GPIO_DeInit(GPIOB, GPIO_PIN_3 |GPIO_PIN_11 |GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9);
	HAL_GPIO_DeInit(GPIOE,GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 |GPIO_PIN_5);
//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	// AD7606 
	//++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//���������� 
	//            CS_N       RD/SCLK      
			GPIO_InitStructure.Pin = GPIO_PIN_4 | GPIO_PIN_5;
			GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_LOW;
			GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_PP;
			GPIO_InitStructure.Pull = GPIO_NOPULL;
			HAL_GPIO_Init(GPIOE, &GPIO_InitStructure);
	
	//                  FRSTDATA     BUSY  
			GPIO_InitStructure.Pin = GPIO_PIN_2 | GPIO_PIN_3;
			GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
			GPIO_InitStructure.Mode = GPIO_MODE_EVT_RISING_FALLING;
			GPIO_InitStructure.Mode = GPIO_MODE_INPUT;
			GPIO_InitStructure.Pull = GPIO_NOPULL;
			HAL_GPIO_Init(GPIOE, &GPIO_InitStructure);

	//    rst convstB convstA STby OS12 OS11 OS10
      GPIO_InitStructure.Pin = GPIO_PIN_3 | GPIO_PIN_11 | 
			                         GPIO_PIN_5 | GPIO_PIN_6 |
															 GPIO_PIN_7 | GPIO_PIN_8 | 
			                         GPIO_PIN_9 ;
			GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
			GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_PP;
			GPIO_InitStructure.Pull = GPIO_NOPULL;
			HAL_GPIO_Init(GPIOB, &GPIO_InitStructure);
  //������(1)
	// DoutA
	    GPIO_InitStructure.Pin = GPIO_PIN_5 ;
			GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
			GPIO_InitStructure.Mode = GPIO_MODE_INPUT;
			GPIO_InitStructure.Pull = GPIO_NOPULL;
			HAL_GPIO_Init(GPIOA, &GPIO_InitStructure);
}
//-----------------------------------------------------------------
// void AD7606_Init(void)
//-----------------------------------------------------------------
//
// ��������: AD7606��ʼ������
// ��ڲ���?: ��
// ���ز���: ��
// ȫ�ֱ���: ��
// ����ģ��:    
// ע������: ��
//-----------------------------------------------------------------
void AD7606_Init(void)
{
	convstA_Set;
	convstB_Set;
	STby_Set;
	clk_Set;
	cs_Set;	
  OS10_Reset;
	OS11_Reset;
	OS12_Reset;
	AD7606_reset();  
	AD7606_startconvst();	
}
/*   * ���ƣ�AD7606_startconvst()  * ���ܣ�����ת��  */  
void AD7606_startconvst(void)
{  
	convstA_Reset;	
	convstB_Reset;	
	delay_us(1);
	convstA_Set;
	convstB_Set;
}
  
/*   * ���ƣ�AD7606_reset()  * ���ܣ���λģ��  */
void AD7606_reset(void) 
{ 
	rst_Reset;
	delay_100ns();
	rst_Set; 
	delay_us(1);
	rst_Reset; 
}  
/* 
* ���ƣ�AD7606_read_data() 
* ���ܣ���ȡ���� 
* ����ֵ������һ���ṹ��ָ�룬��ָ��Ϊָ��ṹ��������׵�ַ  
*/ 
void AD7606_read_data(int16_t * DB_data) 
{  
	uint8_t i,j; 	
	for(i=0;i<4;i++)  
	{
		uint16_t DB_data1 = 0;
		cs_Reset; 
	  	cs_Reset; 
		cs_Reset; 
		cs_Reset; 
		cs_Reset; 
		cs_Reset; 
		cs_Reset; 
	  	cs_Reset; 
		cs_Reset; 
		cs_Reset; 
		cs_Reset; 
		cs_Reset; 
		for(j=0;j<16;j++)
		{		
			clk_Reset;
			clk_Reset;
			clk_Reset;
			clk_Reset;	
			clk_Reset;	
			clk_Reset;		
			clk_Reset;
			clk_Reset;
			clk_Reset;
			clk_Reset;	
			clk_Reset;	
			clk_Reset;	
			DB_data1 = ((uint16_t)(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_5))<< (15-j)) + DB_data1;
			clk_Set;
			clk_Set;
			clk_Set;
			clk_Set;	
			clk_Set;
			clk_Set;	
			clk_Set;
			clk_Set;
			clk_Set;
			clk_Set;	
			clk_Set;
			clk_Set;		
		}		
		cs_Set;	
		DB_data[i] = (uint16_t)DB_data1;
	}	
	
} 
