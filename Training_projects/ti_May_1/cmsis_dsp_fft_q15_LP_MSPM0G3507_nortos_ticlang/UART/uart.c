#include "ti_msp_dl_config.h"
#include <string.h>

#include "uart.h"


void uart_SendStr(char *str)
{
    while(*str != 0)
    {
        DL_UART_Main_transmitDataBlocking(UART_0_INST, *str);
        str++;
    }
}

void send_int_as_string(int number) {
    char buffer[12]; // 足够大，能装下int最大值（含负号和\0）
    sprintf(buffer, "%d", number);  // 把int转为字符串
    char *p = buffer;
    while (*p) {
        DL_UART_Main_transmitDataBlocking(UART_0_INST, *p++);
    }
}