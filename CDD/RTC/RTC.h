#ifndef __RTC_H
#define __RTC_H
/************************* 头文件 *************************/
#include "gd32f4xx_rtc.h"                   // Device header
/************************* 全局变量 *************************/
extern rtc_parameter_struct   rtc_initpara;
// RTC时间结构体
typedef struct {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
} rtc_time_t;
/************************* 函数接口 *************************/
void RTC_Init(void);										// RTC初始化
void rtc_pre_config(void);								//晶振启动及RTC时钟选择

#endif
