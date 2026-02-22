//本文件用以封装显示界面的函数
#ifndef __CFGMANAGE_H
#define __CFGMANAGE_H
/************************* 头文件 *************************/
#include "gd32f4xx.h"                   // Device header
#include <stdbool.h>
/************************* 结构体 *************************/

/************************* 宏 *************************/


/************************* 全局变量 *************************/

/************************* 函数接口 *************************/
void ADCPerioSampPage(void);//一个周期调用一次
void SetRatioPage(uint8_t IsSetSuccess,float NewRatio);
void SetLimitPage(uint8_t IsSetSuccess,float NewLimit);
bool Set_Ratio(float new_ratio);
bool Set_Limit(float new_limit);

void CfgSavePage(void);
void CfgReadPage(void);
void StartSampPage(void);//3(1 2)
void StopSampPage(void);//3(1 2)
void CycleAdjustPage(void);

void HidePage(void);
void UnUidePage(void);
void UartShowHide(void);
#endif



