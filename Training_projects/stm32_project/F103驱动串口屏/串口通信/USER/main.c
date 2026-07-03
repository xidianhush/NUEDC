#include "delay.h"
#include "sys.h"
#include "usart.h"

// ALIENTEK Mini STM32开发板范例代码3
// 串口实验
// 技术支持：www.openedv.com
// 广州市星翼电子科技有限公司
int test_num = 0;
float test_float = 0;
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
int main(void)
{
    u8 t;
    u8 len;
    u16 times = 0;

    delay_init(); // 延时函数初始化
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2); // 设置中断优先级分组2
    uart_init(9600); // 串口初始化为9600
    while (1) {
        if (USART_RX_STA & 0x8000) {
            len = USART_RX_STA & 0x3fff; // 得到此次接收到的数据长度
            if (USART_RX_BUF[0] == '1') // 0x31
            {
                HMI_send_string("t0.txt", "test_num");
                // printf("t0.txt=\"%d\"\xff\xff\xff", test_num);
            }
            if (USART_RX_BUF[0] == '2') // 0x32
            {
                test_float = test_float + 0.3;
                HMI_send_float("x0.val", test_float);
                // printf("t0.txt=\"%d\"\xff\xff\xff", test_num);
            }
            if (USART_RX_BUF[0] == '3') // 0x33
            {
                test_num++;
                HMI_send_number("n0.val", test_num);
                // printf("t0.txt=\"%d\"\xff\xff\xff", test_num);
            }
            USART_RX_STA = 0;
        } else { /*
             times++;
             if (times % 10000 == 0)
                 printf("demo\r\n");*/
        }
    }
}
