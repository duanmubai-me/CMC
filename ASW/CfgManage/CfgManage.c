#include "CfgManage.h"
#include "MyUsart.h"
#include "gd32f4xx_gpio.h" 
/************************* 头文件 *************************/
#include "OLED.h"
#include "MyFlash.h"
#include "User.h"
#include "MyRTC.h"
#include "ADC.h"
/************************* 本地变量 *************************/

/************************* 宏 *************************/

/************************* 全局变量 *************************/


/************************* 本地函数 *************************/

/************************* 函数接口 *************************/
void ADCPerioSampPage(void)//一个周期调用一次
{
	char buffer1[32];char buffer2[32];
	if(over_limit==FLAG_FLASE)//未超限就正常显示
	{
		gpio_bit_reset(GPIOA,GPIO_PIN_5);//点亮LED2//file_system
		if(hide_mode>0) UartShowHideTime();
		else {
			printf("    ");rtc_show_time();
			printf(" ch0=%.1fV\r\n",Vol_Value);
		}
		sprintf(buffer1,"%0.2x:%0.2x:%0.2x\r\n",rtc_initpara.hour, rtc_initpara.minute, rtc_initpara.second);
		OLED_ShowString(0,1,buffer1, 16);
		sprintf(buffer2,"%.2fV",Vol_Value);
		OLED_ShowString(0,16,buffer2, 16);
		OLED_Refresh();
		
		
	}else{
		OLED_Clear();//未做要求则不显示
		gpio_bit_reset(GPIOA,GPIO_PIN_5);//熄灭LED2
		printf("输入===>");rtc_show_time();printf("OverLimit(%.2f)!\r\n        ",SampleLimit);
		while(over_limit>0){
			
		}
	}
}
//设置变比页面
void SetRatioPage(uint16_t inputvalue)
{
	printf("输入<===SampleRatio\r\n");
	printf("输出===>SampleRatio=%.2f\r\n",LastRatio);
	printf("       Input value(0~%d):\r\n",inputvalue);
	printf("输入<==="); float NewRatio=parse_float_from_uart();//从串口接收浮点数
	if(Set_Ratio(NewRatio,inputvalue))//对SampleRatio进行检验
	{
	  printf("\r\n输出===>SampleRatio modifield success\r\n");
	  printf("       %.1f",NewRatio);
	}
	else
	{
	  printf("\r\n输出===>SampleRatio invalid\r\n");
	  printf("       %.1f",LastRatio);//上一个值
	}
}
//设置阈值界面 2（3）
void SetLimitPage(uint16_t inputvalue)
{
	printf("输入<===limit\r\n");
	printf("输出===>limit=%.1f\r\n",LastLimit);
	printf("       Input value(0~%d):\r\n",inputvalue);
	printf("输入<===");  float NewLimit=parse_float_from_uart();
	if(Set_Limit(NewLimit,inputvalue))
	{
	  printf("输出===>limit modifield success\r\n");
	  printf("       %.1f",NewLimit);
	}
	else
	{
	  printf("输出===>limit invalid\r\n");
	  printf("       %.1f",LastLimit);//上一个值
	}
}
// 鉴别新输入变比有效性，返回值为是否成功
bool Set_Ratio(float new_ratio,uint16_t InputLimit) {
    if(new_ratio >= 0 && new_ratio <= InputLimit) 
	 {
		  LastRatio=SampleRatio;
        SampleRatio = new_ratio;
        return 1;
    } else{
		 LastRatio=SampleRatio;
		 return 0;
	 }
}
// 鉴别新输入阈值有效性，返回值为是否成功
bool Set_Limit(float new_limit,uint16_t InputLimit) {
	 LastLimit=SampleLimit;
    if(new_limit >= 0 && new_limit <= InputLimit) 
	 {
        SampleLimit = new_limit;
        return 1;
    } else return 0;
}
void SetSampPage(void)
{
	OLED_Clear();//清屏
   printf("输入<===start\r\n");
   printf("\r\n输出===>Periodic Sampling\r\n");
   printf("\r\n       sample SampleCycle: %d\r\n",SampleCycle);
}

//3(1) 停止采样模式后应该出现的界面
void ResetSampPage(void)
{
	gpio_bit_reset(GPIOA,GPIO_PIN_4);//LED1灭
	OLED_Clear();//清屏
	OLED_ShowString(0,1,"system idle",16);//这可确保非采样模式下的系统空闲
	OLED_Refresh();
	printf("\r\n输入<===stop\r\n");
	printf("输出===>Periodic Sampling STOP\r\n");
}
//加密界面
void HidePage(void)
{
	printf("\r\n输入<===hide\r\n");
	printf("\r\n输出===>");
}

void UnUidePage(void)
{
	printf("\r\n输入<===unhide\r\n");
	printf("\r\n输出===>");
}
