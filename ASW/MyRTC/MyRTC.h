#ifndef __MYRTC_H
#define __MYRTC_H
/************************* 头文件 *************************/
#include "gd32f4xx.h"                   // Device header
#include "RTC.h"
#include <stdio.h>
#include <stdbool.h>
/************************* 结构体 *************************/

/************************* 宏 *************************/
//在对RTC和其闹钟进行设置时，应使用BCD数
#define DEC2BCD(val)     ((val / 10) << 4) + (val % 10)// 十位取出左移4位 + 个位 (得到BCD数)
#define BCD2DEC(val)     (val >> 4) * 10 + (val & 0x0F) // 将高4位乘以10 + 低四位 (得到10进制数)

#define YEAR_OVER_2000 0U
/************************* 全局变量 *************************/
extern rtc_time_t current_time;// 全局变量:默认时间
extern uint16_t CurrentYear ;
/************************* 函数接口 *************************/
bool rtc_set_time(rtc_time_t *time);				// RTC时钟设置
void rtc_currentTimetoStr(char *str);				
bool ProcessUartTimeSetCmd(char *cmd);	
void generate_hide_data(rtc_parameter_struct rtc, float voltage, char* output);


#endif
