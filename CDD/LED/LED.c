/************************* 头文件 *************************/
#include "LED.h"
#include "gd32f4xx_gpio.h"
#include "gd32f4xx_rcu.h"
/************************* 本地变量 *************************/

/************************* 宏 *************************/

/************************* 全局变量 *************************/


/************************* 本地函数 *************************/

/************************* 函数接口 *************************/
void LED_Init(void)//LED1-4对应PA4-7
{
	
	rcu_periph_clock_enable(RCU_GPIOA);    // 初始化GPIO_A总线时钟
	
	//初始化LED1端口
	gpio_mode_set(GPIOA, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, GPIO_PIN_4);   				// GPIO模式设置为输出
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_4);   // 输出参数设置
	gpio_bit_reset(GPIOA, GPIO_PIN_4);  															// 引脚初始电平为低电平
	
	//初始化LED2~4端口（批量初始化端口）
	gpio_mode_set(GPIOA, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7);   			// GPIO模式设置为输出
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7);     // 输出参数设置
	gpio_bit_reset(GPIOA, GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7);  										     	// 引脚初始电平为低电平
	
	
}


