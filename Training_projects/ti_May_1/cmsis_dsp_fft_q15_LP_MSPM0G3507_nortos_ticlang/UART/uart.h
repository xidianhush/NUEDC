
#ifndef uart_H_
#define uart_H_


#include "ti_msp_dl_config.h"
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief 发送字符串到串口屏
 */
void uart_SendStr(char *str);

/**
 * @brief 发送数字到串口
 */
void send_int_as_string(int number);

#endif

