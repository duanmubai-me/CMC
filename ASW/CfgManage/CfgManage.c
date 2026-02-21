/************************* 头文件 *************************/
#include "CfgManage.h"
#include "MyUsart.h"
#include "gd32f4xx_gpio.h" 
#include "OLED.h"
#include "LED.h"
#include "MyFlash.h"
#include "User.h"
#include "MyRTC.h"
#include "ADC.h"
#include "MySDCard.h"
/************************* 本地变量 *************************/

/************************* 全局变量 *************************/

/************************* 宏 *************************/

/************************* 本地函数 *************************/

/************************* 函数接口 *************************/
void ADCPerioSampPage(void)//一个采样周期调用一次
{
	char buffer1[32];
	if(!HAS_STATE(STATE_OVER_LIMIT))//未超限就正常显示
	{
		LED2_OFF();//熄灭LED2
		if(HAS_STATE(STATE_HIDE))
		{
			UartShowHide();
		}
		else 
		{
			rtc_currentTimetoStr(buffer1);
			printf("    %s",buffer1);
			printf(" ch0=%.1fV\r\n",Vol_Value);
		}
		sprintf(buffer1,"%0.2x:%0.2x:%0.2x\r\n",rtc_initpara.hour, rtc_initpara.minute, rtc_initpara.second);
		OLED_Clear();
		OLED_ShowString(0,1,buffer1, 16);
		sprintf(buffer1,"%.2fV",Vol_Value);
		OLED_ShowString(0,16,buffer1, 16);
		OLED_Refresh();
	}
	else
	{
		OLED_Clear();//未做要求则不显示
		LED2_ON();//点亮LED2
		printf("输出===>");
		if(HAS_STATE(STATE_HIDE))
		{
			UartShowHide();
		}
		else
		{
			rtc_currentTimetoStr(buffer1);

			printf("%s ch0=%.1fV\r\n",buffer1,Vol_Value);
			printf("OverLimit(%.2f)!\r\n        ",SampleLimit);
		}
	}
}
//设置变比页面
void SetRatioPage(void)
{
	printf("输入<===ratio\r\n");
	printf("输出===>Ratio=%.2f\r\n",SampleRatio);
	printf("       Input value(0~100):\r\n");
	printf("输入<==="); 
	float NewRatio=parse_float_from_uart();//从串口接收浮点数
	if(Set_Ratio(NewRatio) == RETURN_OK)//对Ratio进行检验
	{
		printf("\r\n输出===>SampleRatio modifield success\r\n");
		printf("       Ratio = %.1f",NewRatio);

		char buf[35];
		sprintf(buf,"ratio config success to %.2f",NewRatio);
		Store_log(buf);
	}
	else
	{
	  printf("\r\n输出===>SampleRatio invalid\r\n");
	  printf("      Ratio = %.1f",SampleRatio);
	}
}
//设置阈值界面
void SetLimitPage(void)
{
	printf("输入<===limit\r\n");
	printf("输出===>limit=%.1f\r\n",SampleLimit);
	printf("       Input value(0~500):\r\n");
	printf("输入<===");  float NewLimit=parse_float_from_uart();
	if(Set_Limit(NewLimit) == RETURN_OK)
	{
		printf("输出===>limit modifield success\r\n");
		printf("      Limit= %.1f",NewLimit);

		char buf[35];
		sprintf(buf,"Limit config success to %.2f",NewLimit);
		Store_log(buf);
	}
	else
	{
	  printf("输出===>limit invalid\r\n");
	  printf("      Limit= %.1f",SampleLimit);
	}
}
// 鉴别新输入变比有效性，返回值为是否成功
bool Set_Ratio(float new_ratio) {
    if(new_ratio >= 0 && new_ratio <= 100U) 
	{
        SampleRatio = new_ratio;
        return RETURN_OK;
    } 
	else
	{
		return RETURN_ERROR;
	}
}
// 鉴别新输入阈值有效性，返回值为是否成功
bool Set_Limit(float new_limit) 
{
    if(new_limit >= 0 && new_limit <= 500U) 
	 {
        SampleLimit = new_limit;
        return RETURN_OK;
    } 
	else return RETURN_ERROR;
}
void CfgSavePage(void)
{
	OLED_Clear();//清屏
	printf("输入<===config save\r\n");
	printf("\r\n输出===>ratio: %.1f\r\n",SampleRatio);
	printf("\r\n       limit: %.2f\r\n",SampleLimit);
	printf("\r\n       save parameters to flash\r\n");
}
void CfgReadPage(void)
{
	OLED_Clear();//清屏
	printf("输入<===config read\r\n");
	printf("\r\n输出===>>read parameters from flash\r\n");
	printf("\r\n       ratio: %.1f\r\n",SampleRatio);
	printf("\r\n       limit: %.2f\r\n",SampleLimit);
}

void StartSampPage(void)
{
	OLED_Clear();//清屏
	printf("输入<===start\r\n");
	printf("\r\n输出===>Periodic Sampling\r\n");
	printf("\r\n       sample SampleCycle: %d\r\n",SampleCycle);
}

//3(1) 停止采样模式后应该出现的界面
void StopSampPage(void)
{
	OLED_Clear();//清屏
	LED1_OFF();
	OLED_ShowString(0,1,"system idle",16);//这可确保非采样模式下的系统空闲
	OLED_Refresh();
	printf("\r\n输入<===stop\r\n");
	printf("输出===>Periodic Sampling STOP\r\n");
}
void CycleAdjustPage(void)
{
	printf("输出===>sample cycle adjust:  %d\r\n",(uint8_t)SampleRatio);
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

//串口回显隐码
void UartShowHide(void)
{
	char buf[10];
	rtc_register_sync_wait();
	rtc_current_time_get(&rtc_initpara);
	generate_hide_data(rtc_initpara,Vol_Value,buf);
    if(!HAS_STATE(STATE_OVER_LIMIT))
    {
        printf("%s\r\n        ",buf);
    }
    else
    {
        printf("%s*\r\n        ",buf);
    }
}
