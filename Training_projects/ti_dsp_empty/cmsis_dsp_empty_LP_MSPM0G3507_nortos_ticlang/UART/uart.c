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