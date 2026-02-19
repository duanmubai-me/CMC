#ifndef __LED_H
#define __LED_H
/************************* 头文件 *************************/
#include "gd32f4xx.h"                   // Device header
/************************* 结构体 *************************/

/************************* 宏 *************************/
//定义第一颗LED状态函数
#define    LED1_OFF()      gpio_bit_reset(GPIOA, GPIO_PIN_4) 	 // 低电平   关灯 
#define    LED1_ON()       gpio_bit_set(GPIOA, GPIO_PIN_4)       // 高电平   开灯
#define    LED1_TURN()     gpio_bit_toggle(GPIOA, GPIO_PIN_4)       // 高电平   开灯

//定义第二颗LED状态函数
#define    LED2_OFF()      gpio_bit_reset(GPIOA, GPIO_PIN_5) 	 // 低电平   关灯 
#define    LED2_ON()       gpio_bit_set(GPIOA, GPIO_PIN_5)       // 高电平   开灯

//定义第三颗LED状态函数
#define    LED3_OFF()      gpio_bit_reset(GPIOA, GPIO_PIN_6) 	 // 低电平   关灯 
#define    LED3_ON()       gpio_bit_set(GPIOA, GPIO_PIN_6)       // 高电平   开灯 

//定义第四颗LED状态函数
#define    LED4_OFF()      gpio_bit_reset(GPIOA, GPIO_PIN_7) 	 // 低电平   关灯 
#define    LED4_ON()       gpio_bit_set(GPIOA, GPIO_PIN_7)       // 高电平   开灯

/************************* 全局变量 *************************/

/************************* 函数接口 *************************/
void LED_Init(void);     // LED 初始化
#endif


