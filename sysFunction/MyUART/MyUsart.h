#ifndef __MYUSART_H
#define __MYUSART_H
/************************* 头文件 *************************/
#include "gd32f4xx.h"                   // Device header

/************************* 结构体 *************************/

/************************* 宏 *************************/
#define UART_RX_BUF_SIZE 256// 环形缓冲区配置
#define UART_RX_CMD_MAX  64
/************************* 全局变量 *************************/

/************************* 函数接口 *************************/
void MyUsartInit(void);
int uart_get_command(char* out_buf, uint16_t max_len);// 获取完整命令
uint8_t uart_rx_ready(void);
float parse_float_from_uart(void);   //从串口获取浮点数
void USART0_IRQCallBack(void);
#endif

