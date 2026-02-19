/************************* 头文件 *************************/
#include "key.h"
#include "gd32f4xx_rcu.h"                   // Device header
#include "gd32f4xx_exti.h"
#include "gd32f4xx_gpio.h"
#include "gd32f4xx_syscfg.h"
#include "gd32f4xx_misc.h"
#include "gd32f4xx_timer.h"
#include "User.h"
#include "CfgManage.h"
/************************* 本地变量 *************************/
static uint16_t KeyPressTimeCnt;//用以鉴别长短按
/************************* 宏 *************************/
/************************* 全局变量 *************************/
KeyData key[5]={0};//0号位存在异常不放按键
/************************* 本地函数 *************************/
/************************* 函数接口 *************************/
void KEY_Init(void)//用D11-D14分别做KEY1到KEY4的按键检测
{
	rcu_periph_clock_enable(RCU_GPIOD);
	
	gpio_mode_set(GPIOD, GPIO_MODE_INPUT,GPIO_PUPD_PULLUP, GPIO_PIN_11|GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14);//用作按键输入
}
void KeyScanTask(void)//按键扫描
{     
	//获取按键当前状态
   key[1].key_current_state=gpio_input_bit_get(GPIOD,GPIO_PIN_11);
	key[2].key_current_state=gpio_input_bit_get(GPIOD,GPIO_PIN_12);
	key[3].key_current_state=gpio_input_bit_get(GPIOD,GPIO_PIN_13);
	key[4].key_current_state=gpio_input_bit_get(GPIOD,GPIO_PIN_14);

	for (int i=1;i<5;i++)//处理四个按键
	{
		// 按键按下（下降沿）
		 if( key[i].key_last_state == 1 && key[i].key_current_state == 0){
			  key[i].state = KEY_STATE_PRESSED;
			  key[i].short_press_flag = 0;
			  key[i].long_press_flag = 0;
		 }
    // 按键释放（上升沿）
		 else if( key[i].key_last_state == 0 && key[i].key_current_state == 1) {
			 key[i].state = KEY_STATE_RELEASED; 
			  if((5<KeyPressTimeCnt)&&(KeyPressTimeCnt<200)){
				  key[i].short_press_flag = 1;
			  }
//			  else if(KeyPressTimeCnt>=200){     A行，效果是在松手后才会执行长按对应操作
//				  
//				  key[i].long_press_flag = 1;
//				  key[i].short_press_flag = 0;
//			  }
			  KeyPressTimeCnt=0;
		 }
    // 按键持续按下
		 else if((key[i].key_last_state == 0) && (key[i].key_last_state == 0) && (key[i].long_press_flag == 0)) {
			KeyPressTimeCnt++;
			if(KeyPressTimeCnt>=200){
				key[i].state = KEY_STATE_LONG_PRESSED;
				key[i].long_press_flag = 1;  //与A行相对应，直接在此处置长按标志位，效果是在松手前就会执行长按对应操作
				key[i].short_press_flag = 0;
			}
        }
		key[i].key_last_state = key[i].key_current_state;
	 }	
}



//外部中断配置
void EXTI_PIN_Init(void)
{
	/*普通外部中断配置 */
//	rcu_periph_clock_enable(RCU_SYSCFG);								//使能SYSCFG时钟
//	
//	syscfg_exti_line_config(EXTI_SOURCE_GPIOE, EXTI_SOURCE_PIN3);		//连接PE3端口到中断线
//	
//	exti_init(EXTI_3, EXTI_INTERRUPT, EXTI_TRIG_FALLING);				//配置中断为下降沿触发
//	
//	nvic_irq_enable(EXTI3_IRQn,2,2);									//使能外部中断线 EXTI3； 设置优先级
//	
//	exti_interrupt_flag_clear(EXTI_3);									// 清除中断标志位
	/*外部中断的事件触发adc转换配置*/
//	rcu_periph_clock_enable(RCU_GPIOB);    									// 初始化GPIO_B总线时钟  
//	gpio_mode_set(GPIOB, GPIO_MODE_INPUT, GPIO_PUPD_PULLUP, GPIO_PIN_11);	// 配置PB11为上拉输入
//	
//	rcu_periph_clock_enable(RCU_SYSCFG);								//使能SYSCFG时钟
//	syscfg_exti_line_config(EXTI_SOURCE_GPIOB, EXTI_SOURCE_PIN11);		//连接PB11端口到中断线
//	exti_init(EXTI_11, EXTI_EVENT, EXTI_TRIG_FALLING);				//配置事件为下降沿触发
//	exti_event_enable(EXTI_11);                  					//使能事件
}



