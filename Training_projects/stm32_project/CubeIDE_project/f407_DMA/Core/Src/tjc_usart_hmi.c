/**
 * 使用说明:
 * 1.将tjc_usart_hmi.c和tjc_usart_hmi.h分别添加到工程中
 * 2.在需要使用的文件中包含 #include "tjc_usart_hmi.h"
 * 3.使用前请将 HAL_UART_Transmit_IT() 函数替换为适合单片机的字节发送函数
 */

#include "main.h"
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_uart.h"
#include <stdio.h>
#include "tjc_usart_hmi.h"

typedef struct
{
    uint16_t Head;
    uint16_t Tail;
    uint16_t Length;
    uint8_t  Ring_data[RINGBUFFER_LEN];
} RingBuffer_t;

RingBuffer_t ringBuffer;  // 定义一个ringBuffer的缓冲区
uint8_t RxBuffer[1];

/********************************************************
函数名称: intToStr
日期: 2024.09.18
功能: 将整数转换为字符串
输入参数: 要转换的整数num，存储结果的字符串str
返回值: 无
修改记录:
**********************************************************/
void intToStr(int num, char* str) {
    int i = 0;
    int isNegative = 0;

    // 处理负数
    if (num < 0) {
        isNegative = 1;
        num = -num;
    }

    // 获取每一位数字
    do {
        str[i++] = (num % 10) + '0';
        num /= 10;
    } while (num);

    // 如果是负数，添加负号
    if (isNegative) {
        str[i++] = '-';
    }

    // 添加字符串终止符
    str[i] = '\0';

    // 反转字符串
    int start = 0;
    int end = i - 1;
    while (start < end) {
        char temp = str[start];
        str[start] = str[end];
        str[end] = temp;
        start++;
        end--;
    }
    return;
}

/********************************************************
函数名称: uart_send_char
日期: 2024.09.18
功能: 发送单个字符
输入参数: 要发送的字符ch
返回值: 无
修改记录:
**********************************************************/
void uart_send_char(char ch)
{
    uint8_t ch2 = (uint8_t)ch;
    // 当发送寄存器为空时等待，直到发送完成
    while(__HAL_UART_GET_FLAG(&TJC_UART, UART_FLAG_TC) == RESET);
    // 发送字符
    HAL_UART_Transmit_IT(&TJC_UART, &ch2, 1);
    return;
}

/********************************************************
函数名称: uart_send_string
日期: 2024.09.18
功能: 发送字符串
输入参数: 要发送的字符串str
返回值: 无
修改记录:
**********************************************************/
void uart_send_string(char* str)
{
    // 当前字符不为空且字符串不为空
    while(*str != 0 && str != 0)
    {
        // 发送字符串中的每个字符
        uart_send_char(*str++);
    }
    return;
}

/********************************************************
函数名称: tjc_send_string
日期: 2024.09.18
功能: 发送字符串并添加结束符
输入参数: 要发送的字符串str
返回值: 无
示例: tjc_send_val("n0", "val", 100); 发送数据为 n0.val=100
修改记录:
**********************************************************/
void tjc_send_string(char* str)
{
    // 当前字符不为空且字符串不为空
    while(*str != 0 && str != 0)
    {
        // 发送字符串中的每个字符
        uart_send_char(*str++);
    }
    uart_send_char(0xff);
    uart_send_char(0xff);
    uart_send_char(0xff);
    return;
}

/********************************************************
函数名称: tjc_send_txt
日期: 2024.09.18
功能: 发送字符串并添加结束符
输入参数: 要发送的字符串str
返回值: 无
示例: tjc_send_txt("t0", "txt", "ABC"); 发送数据为 t0.txt="ABC"
修改记录:
**********************************************************/
void tjc_send_txt(char* objname, char* attribute, char* txt)
{
    uart_send_string(objname);
    uart_send_char('.');
    uart_send_string(attribute);
    uart_send_string("=\"");
    uart_send_string(txt);
    uart_send_char('\"');
    uart_send_char(0xff);
    uart_send_char(0xff);
    uart_send_char(0xff);
    return;
}

/********************************************************
函数名称: tjc_send_val
日期: 2024.09.18
功能: 发送字符串并添加结束符
输入参数: 要发送的字符串str
返回值: 无
修改记录:
**********************************************************/
void tjc_send_val(char* objname, char* attribute, int val)
{
    // 拼接字符串，例如 n0.val=123
    uart_send_string(objname);
    uart_send_char('.');
    uart_send_string(attribute);
    uart_send_char('=');
    // C语言中整数的取值范围是：[-2147483648, 2147483647]，最长为-2147483648，加上\0共12个字符
    char txt[12] = "";
    intToStr(val, txt);
    uart_send_string(txt);
    uart_send_char(0xff);
    uart_send_char(0xff);
    uart_send_char(0xff);
    return;
}

/********************************************************
函数名称: tjc_send_nstring
日期: 2024.09.18
功能: 发送字符串并添加结束符
输入参数: 要发送的字符串str，字符串长度str_length
返回值: 无
修改记录:
**********************************************************/
void tjc_send_nstring(char* str, unsigned char str_length)
{
    // 当前字符不为空且字符串不为空
    for (int var = 0; var < str_length; ++var)
    {
        // 发送字符串中的每个字符
        uart_send_char(*str++);
    }
    uart_send_char(0xff);
    uart_send_char(0xff);
    uart_send_char(0xff);
    return;
}

/********************************************************
函数名称: HAL_UART_RxCpltCallback
日期: 2022.10.08
功能: UART接收中断回调函数，将接收到的数据写入环形缓冲区
输入参数: UART句柄
返回值: void
修改记录:
**********************************************************/
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == TJC_UART_INS)  // 判断是否为指定UART的中断
    {
        write1ByteToRingBuffer(RxBuffer[0]);
        HAL_UART_Receive_IT(&TJC_UART, RxBuffer, 1);  // 重新使能接收中断
    }
    return;
}

/********************************************************
函数名称: initRingBuffer
日期: 2022.10.08
功能: 初始化环形缓冲区
输入参数: 无
返回值: void
修改记录:
**********************************************************/
void initRingBuffer(void)
{
    // 初始化缓冲区信息
    ringBuffer.Head = 0;
    ringBuffer.Tail = 0;
    ringBuffer.Length = 0;
    return;
}

/********************************************************
函数名称: write1ByteToRingBuffer
日期: 2022.10.08
功能: 向环形缓冲区写入数据
输入参数: 要写入的1字节数据
返回值: void
修改记录:
**********************************************************/
void write1ByteToRingBuffer(uint8_t data)
{
    if (ringBuffer.Length >= RINGBUFFER_LEN) // 判断缓冲区是否已满
    {
        return;
    }
    ringBuffer.Ring_data[ringBuffer.Tail] = data;
    ringBuffer.Tail = (ringBuffer.Tail + 1) % RINGBUFFER_LEN;  // 防止越界
    ringBuffer.Length++;
    return;
}

/********************************************************
函数名称: deleteRingBuffer
日期: 2022.10.08
功能: 删除环形缓冲区中的数据
输入参数: 要删除的长度
返回值: void
修改记录:
**********************************************************/
void deleteRingBuffer(uint16_t size)
{
    if (size >= ringBuffer.Length)
    {
        initRingBuffer();
        return;
    }
    for (int i = 0; i < size; i++)
    {
        ringBuffer.Head = (ringBuffer.Head + 1) % RINGBUFFER_LEN;  // 防止越界
        ringBuffer.Length--;
    }
    return;
}

/********************************************************
函数名称: read1ByteFromRingBuffer
日期: 2022.10.08
功能: 从环形缓冲区读取1字节数据
输入参数: position: 读取的位置
返回值: 指定位置的数据(1字节)
修改记录:
**********************************************************/
uint8_t read1ByteFromRingBuffer(uint16_t position)
{
    uint16_t realPosition = (ringBuffer.Head + position) % RINGBUFFER_LEN;
    return ringBuffer.Ring_data[realPosition];
}

/********************************************************
函数名称: getRingBufferLength
日期: 2022.10.08
功能: 获取环形缓冲区中的数据长度
输入参数: 无
返回值: 环形缓冲区中的数据长度
修改记录:
**********************************************************/
uint16_t getRingBufferLength()
{
    return ringBuffer.Length;
}

/********************************************************
函数名称: isRingBufferOverflow
日期: 2022.10.08
功能: 判断环形缓冲区是否溢出
输入参数: 无
返回值: 0: 环形缓冲区未溢出, 1: 环形缓冲区已溢出
修改记录:
**********************************************************/
uint8_t isRingBufferOverflow()
{
    return ringBuffer.Length < RINGBUFFER_LEN;
}
