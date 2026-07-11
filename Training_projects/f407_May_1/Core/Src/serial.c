#include "serial.h"
#include "gpio.h"
#include "usart.h"
#include "main.h"

extern uint8_t receiveData[30];
extern uint16_t mode;

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    
  if (huart == &huart1)
  {
    HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_6);
	  //HAL_UART_Transmit_DMA(&huart1, (uint8_t*)"receiveData:1", 30); //发送接收到的数据
    if(receiveData[0] == '1'){
        // 基础1
        mode = 1;
    }
    else if(receiveData[0] == '2'){
        // 提升2不开启抑制
        mode = 2;
    }
    else if(receiveData[0] == '3'){
        // 提升2开启抑制
        mode = 3;
    }
    else if(receiveData[0] == '4'){
        //HAL_UART_Transmit_DMA(&huart1, (uint8_t*)"mode=3", 30);
        mode = 4;
    }

    HAL_UARTEx_ReceiveToIdle_DMA(&huart1, receiveData, sizeof(receiveData)); //用这个扩展函数开启USART2的接收，第一个参数是串口指针，第二哥参数是要接受的变量数组的指针，第三个变量是一次能接收的最大数据长度
  }
    
}

void HMI_send_string(char* name, char* showdata)
{
    // printf("t0.txt=\"%d\"\xff\xff\xff", num);
    printf("%s=\"%s\"\xff\xff\xff", name, showdata);
}
void HMI_send_number(char* name, int num)
{
    // printf("t0.txt=\"%d\"\xff\xff\xff", num);
    printf("%s=%d\xff\xff\xff", name, num);
}
void HMI_send_float(char* name, float num)
{
    // printf("t0.txt=\"%d\"\xff\xff\xff", num);
    printf("%s=%d\xff\xff\xff", name, (int)(num * 100));
}
void HMI_Wave(char* name, int ch, int val)
{
    printf("add %s,%d,%d\xff\xff\xff", name, ch, val);
}
void HMI_Wave_Fast(char* name, int ch, int count, int* show_data)
{
    int i;
    printf("addt %s,%d,%d\xff\xff\xff", name, ch, count);
    HAL_Delay(100);
    for (i = 0; i < count; i++)
        printf("%c", show_data[i]);
    printf("\xff\xff\xff");
}
void HMI_Wave_Clear(char* name, int ch)
{
    printf("cle %s,%d\xff\xff\xff", name, ch);
}