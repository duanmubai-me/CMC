#ifndef __MYRTC_H
#define __MYRTC_H
/************************* 头文件 *************************/
#include "gd32f4xx.h"                   // Device header
#include "RTC.h"
#include <stdio.h>
#include <stdbool.h>
/************************* 全局变量 *************************/
extern rtc_time_t current_time;// 全局变量:默认时间

/************************* 函数声明 *************************/
void rtc_set_time(rtc_time_t *time);				// RTC时钟设置
void rtc_show_time(void);								// 通过串口显示RTC时间
bool process_uart_cmd(char *cmd);					//处理命令
void UartShowHideTime(void);
#endif

