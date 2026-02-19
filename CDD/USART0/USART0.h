#ifndef __USART0_H
#define __USART0_H
/************************* 头文件 *************************/
#include "gd32f4xx.h"                   // Device header

/************************* 函数接口 *************************/
void USART0_Config(void);  							// 串口功能配置
void USART0_SendData(uint16_t *buf,uint16_t len);   // 发送数据
void USART0_SendString(char *buf,uint16_t len);

		 				    
#endif


