#include "serial.h"
#include "gpio.h"
#include "usart.h"
#include "main.h"
#include "calculation.h"
// 模式相关参数
extern uint16_t mode;

// 串口屏参数
extern uint8_t usart1_data[30];

// 与fpga的串口通信参数
#define RX_BUFFER_SIZE 16
extern uint8_t usart2_data[16];
extern uint8_t usart2_data_test[16] = {0x91, 0x20, 0xDB, 0x03, 0x00, 0x00, 0x00, 0x00};
uint8_t data_buff[6] = {0};
extern uint8_t send_data[8];
char fpganumber[32];


int i = 0;
int j = 0;
uint64_t value = 0;

void serial_delay_us(volatile uint32_t us)
{
    // 以72MHz主频为例，1us 大约需要执行9个空指令周期（粗略）
    while(us--)
    {
        // 大概9个NOP指令组成1us延时（视具体主频调）
        __asm("nop");
        __asm("nop");
        __asm("nop");
        __asm("nop");
        __asm("nop");
        __asm("nop");
        __asm("nop");
        __asm("nop");
        __asm("nop");
    }
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    
  if (huart == &huart1)
  {
    HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_0); // 切换LED状态，指示接收数据
    //HAL_UART_Transmit_DMA(&huart1, (uint8_t*)"usart1_data:1", 30); //发送接收到的数据
    if(usart1_data[0] == 1){
        //HAL_UART_Transmit_DMA(&huart1, (uint8_t*)"mode=1", 30); //发送接收到的数据
        printf("page0.t0.txt=\"double-ended detection\"\xff\xff\xff");
        mode = 1;
    }
    else if(usart1_data[0] == 2){
        printf("page0.t0.txt=\"single-ended detection\"\xff\xff\xff");
        //HAL_UART_Transmit_DMA(&huart1, (uint8_t*)"mode=2", 30);
        mode = 2;
    }

    else{
            HAL_UARTEx_ReceiveToIdle_DMA(&huart1, usart1_data, sizeof(usart1_data)); //用这个扩展函数开启USART1的接收，第一个参数是串口指针，第二哥参数是要接受的变量数组的指针，第三个变量是一次能接收的最大数据长度
  }


        
    }

  if (huart == &huart2)
  {
    

    // 遍历查找帧头 0xAA
    for (i = 0; i <= RX_BUFFER_SIZE - 8; i++) // 确保帧头后还有 7 字节，只在RX_BUFFER_SIZE - 8处便利，后面不用找了
    {
      if ((usart2_data[i] == 0x91) && (usart2_data[i + 1] == 0x20))
      {
        memcpy(data_buff, &usart2_data[i + 2], 6); // 复制帧头后面的7字节数据到data_buff，后面分析databuff就行了
        //HAL_UART_Transmit_DMA(&huart2, (uint8_t*)usart2_data, 16); 
        HAL_UART_Transmit_DMA(&huart2, (uint8_t*)data_buff, 6); 
        value = 0;
        for (j = 0; j < 6; j++) 
        {
          value |= ((uint64_t)data_buff[j]) << (8 * j); // 按位或运算，把databuff的每一位左移8位，然后加到value上
        }
        j = 0; // 重置j，防止下次循环时继续累加
        
        break;  // 只处理一帧，找到就退出
      }
    }
    // sprintf(fpganumber, "fpganumber:%llu", value); 
    
    //memset(usart2_data, 0, sizeof(usart2_data)); // 清空缓冲区以防旧数据残留
    //memset(data_buff, 0, sizeof(data_buff)); // 清空data_buff以防旧数据残留
    //value = 0; // 清空value以防旧数据残留
    serial_delay_us(20000); // 延时120ms，等待fpga发送下一帧数据
    printf("page0.t2.txt=\"fpga:%.llu\"\xff\xff\xff", value);
    //value = 0;
    HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_0); 
    
    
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
    HAL_Delay(200);
    for (i = 0; i < count; i++)
        printf("%c", show_data[i]);
    printf("\xff\xff\xff");
}
void HMI_Wave_Clear(char* name, int ch)
{
    printf("cle %s,%d\xff\xff\xff", name, ch);
}