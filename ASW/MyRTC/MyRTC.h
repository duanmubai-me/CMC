#ifndef __MYRTC_H
#define __MYRTC_H
/************************* 头文件 *************************/
#include "gd32f4xx.h"                   // Device header
#include "RTC.h"
#include <stdio.h>
#include <stdbool.h>
/************************* 全局变量 *************************/
extern rtc_time_t current_time;// 全局变量:默认时间
extern uint16_t CurrentYear;//当前年份单独存储
/************************* 函数声明 *************************/
void rtc_set_time(rtc_time_t *time);				// RTC时钟设置
void rtc_show_time(void);								// 通过串口显示RTC时间
bool ProcessUartTimeSetCmd(char *cmd);	
void UartShowHideTime(void);
#endif

