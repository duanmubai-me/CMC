#include "USART0.h"
#include <stdio.h>
/************************* 函数接口 *************************/
//将printf函数重定向到USART0
int fputc(int ch, FILE *f)
{
    usart_data_transmit(USART0, (uint8_t)ch);
    while(RESET == usart_flag_get(USART0, USART_FLAG_TBE));
    return ch;
}
void USART0_Config(void)
{
    rcu_periph_clock_enable(RCU_GPIOA);    // 使能GPIO时钟
    rcu_periph_clock_enable(RCU_USART0);   // 使能串口时钟
	
	gpio_af_set(GPIOA, GPIO_AF_7, GPIO_PIN_9 | GPIO_PIN_10);				//将A9、A10配置为其第7复用模式，即USART0
	
	gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_PULLUP, GPIO_PIN_9);  		//端口类型配置为复用
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);  

	gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_PULLUP, GPIO_PIN_10);  	//端口类型配置为复用	
	gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_10);  


    usart_deinit(USART0);    						// 串口复位
    usart_word_length_set(USART0, USART_WL_8BIT);   // 字长为8位
    usart_stop_bit_set(USART0, USART_STB_1BIT);     // 停止位1位
    usart_parity_config(USART0, USART_PM_NONE);		// 无校验
    usart_baudrate_set(USART0, 115200U);     		// 波特率115200
    usart_receive_config(USART0, USART_RECEIVE_ENABLE);     // 接收使能
	usart_transmit_config(USART0, USART_TRANSMIT_ENABLE);   // 发送使能
	//不使用数据流控
	usart_hardware_flow_rts_config(USART0, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(USART0, USART_CTS_DISABLE);
	 
    usart_enable(USART0);          							// 串口使能

	 
	 nvic_irq_enable(USART0_IRQn, 0, 0);//使能USART0中断，并配置优先级
	
	usart_interrupt_enable(USART0, USART_INT_RBNE);//接收中断打开
}
//发送数组数据
void USART0_SendData(uint16_t *buf,uint16_t len)
 {
     uint16_t t;
     for(t=0;t<len;t++)      
     {           
         while(usart_flag_get(USART0, USART_FLAG_TC) == RESET);  
         usart_data_transmit(USART0,buf[t]);
     }     
     while(usart_flag_get(USART0, USART_FLAG_TC) == RESET);          
}
//发送字符串数据
 void USART0_SendString(char *buf,uint16_t len)
 {
     uint16_t t;
     for(t=0;t<len;t++)      
     {           
         while(usart_flag_get(USART0, USART_FLAG_TC) == RESET);  
         usart_data_transmit(USART0,buf[t]);
     }     
     while(usart_flag_get(USART0, USART_FLAG_TC) == RESET);          
}


