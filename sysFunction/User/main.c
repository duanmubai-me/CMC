/************************* 头文件 *************************/
#include "systick.h"
#include "RTC.h"
#include "LED.h"
#include "USART0.h"
#include "OLED.h"
#include "Key.h"
#include "ADC.h"
#include "SPI_FLASH.h"

#include "MyUsart.h"
#include "User.h"
#include "MyRTC.h"
/************************* local decalation *************************/
static void CDD_Init(void);
static void ASW_Init(void);
static void UsrFunction(void);

int main(void)
{
	CDD_Init();   // 驱动层初始化
	ASW_Init();		// 应用层初始化
	UsrFunction();   // 执行用户函数
}

static void CDD_Init(void)
{
	systick_config();    // 时钟配置
	RTC_Init();		       // RTC初始化,内含时间设置函数 
	LED_Init();
	OLED_Init();			   //OLED初始化
	KEY_Init();				   //按键初始化
	ADC_Init();				   //ADC初始化
	spi_flash_init();		 //外部flash初始化
	USART0_Config();		 //串口初始化
	Timer5Init();				 //服务定时器初始化
}
static void ASW_Init(void)
{
	MyUsartInit();
	MySystem_Init();//上电初始化
}

static void UsrFunction(void)
{
	while(1)
	{
		if(_10msTaskFlag == FLAG_TRUE)
		{
			_10msTaskFlag=FLAG_FLASE;
			KeyScanTask();
			SampTask();
		}
		UartCmdToAction();
		KeyToAction();//按键扫描执行动作部分，
	}
}

/****************************End*****************************/
