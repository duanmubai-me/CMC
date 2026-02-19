/************************* 头文件 *************************/
#include "User.h"
#include "ADC.h"
#include "Key.h"
#include "OLED.h"
#include "LED.h"
#include "CfgManage.h"
#include "MySDCard.h"
#include <stdio.h>
#include "systick.h"
#include "SPI_FLASH.h"
#include "MyFlash.h"
#include <string.h>
#include "USART0.h"
#include "MyUsart.h"
#include "MyRTC.h"
/************************* 本地变量 *************************/
static uint8_t TimerTaskCnt=0;
static uint16_t PerioSampCount=0;	 //周期采样在服务定时器中的计时次数fs	 sample_file

static uint8_t Flag_NextCmdIsTimeSet=FLAG_FLASE;
/************************* 宏 *************************/
/************************* 全局变量 *************************/
uint8_t _10msTaskFlag;

uint8_t PeriodSampState = 0; // 采样状态标志
uint8_t SampleCycle = 5;          // 采样周期(秒)，此处设置默认5s
float SampleRatio = 1.0;					//采样结果变比
float SampleLimit = 100;
uint8_t over_limit = FLAG_FLASE;     // 超限标志,超过计1

uint8_t hide_mode = 0;      // 加密模式标志

uint32_t power_on_count = 0;// 上电次数
/************************* 本地函数 *************************/
//系统自检，sd卡初始化,挂载操作系统在此处
static void system_selftest(void)
{
    printf("\r\n======system selftest======\r\n");
    if(flash_id==MYFLASH_ID) printf("\r\nfalsh............ok\r\n");
    else printf("\r\nfalsh............error\r\n");
    if(FR_OK==init_filesystem())//sd卡及系统初始化
    {
        SampleCycle=SDToCycle(5);//从sd卡获取初始变比以持久化，若此前未存过则使用默认的5
        printf("\r\nTF card............ok\r\n");
        printf("\r\nfalsh ID:0x%X\r\n",flash_id);
        printf("\r\nTF card memory:33554432KB\r\n");//本卡大小为32GB
    }
    else
    {
        printf("\r\nTF card............error\r\n");
        printf("\r\nfalsh ID:0x%X\r\n",flash_id);
        printf("\r\ncan not find TF card\r\n");
    }
    printf("\r\nRTC: ");rtc_show_time();
    printf("\r\n======system selftest======\r\n");
	  
}
/************************* 函数接口 *************************/
//服务定时器初始化,1ms
void Timer5Init(void)
{
	// 时钟配置
	rcu_periph_clock_enable(RCU_TIMER5);
	// 复位定时器
	timer_deinit(TIMER5);
	rcu_timer_clock_prescaler_config(RCU_TIMER_PSC_MUL2);//倍频设置，将定时器所接的apb1总线频率倍频至120MHZ,不倍频会出问题
	timer_parameter_struct tps;
	timer_struct_para_init(&tps);//初始化一个结构体
	tps.alignedmode=TIMER_COUNTER_CENTER_UP;
	tps.clockdivision=TIMER_CKDIV_DIV1;//若未使用输入捕获或死区功能，通常无需修改此参数。

	tps.repetitioncounter=0;
	tps.prescaler = 10  - 1; // 分频系数  
	tps.period = 12000 - 1; // ARR
	timer_init(TIMER5, &tps);

	nvic_priority_group_set(NVIC_PRIGROUP_PRE2_SUB2);	// 设置中断优先级分组
	nvic_irq_enable(TIMER5_DAC_IRQn,2, 1);//time5的中断和dac是同一个，必须高于sdio中断
	timer_interrupt_enable(TIMER5, TIMER_INT_UP);//使能更新中断
	timer_enable(TIMER5);
}
void UartCmdToAction(void)//执行串口命令对应动作
{
	char cmd[UART_RX_CMD_MAX];//命令缓存区
    if(uart_rx_ready())//检测命令有效性
    {
        uart_get_command(cmd, sizeof(cmd));//将实际命令至于cmd中
        if(Flag_NextCmdIsTimeSet==FLAG_TRUE)
        {
            Flag_NextCmdIsTimeSet=FLAG_FLASE;
            if((ProcessUartTimeSetCmd(cmd))) return;//首先检测是否为时钟命令
        }
        else if(strcmp(cmd, "start") == 0)
        {
            PeriodSampState=FLAG_TRUE;//置周期采样模式标志
            StartSampPage();//回显采样开始界面
            create_new_sample_file();	
            return;
        }
        else if(strcmp(cmd, "stop") == 0)
        {
            PeriodSampState=FLAG_FLASE;//清除周期采样模式标志
            if (Sample_FileOpen == FLAG_TRUE) 
            {
                f_close(&sample_file);
                Sample_FileOpen= FLAG_FLASE;
            }
            StopSampPage();
            return;
        }
        else if(strcmp(cmd, "RTC Config") == 0)
        {
            printf("Input Datetime\r\n");
            Flag_NextCmdIsTimeSet=FLAG_TRUE;
			return;
        }
        else if(strcmp(cmd, "RTC now") == 0)
        {
            printf("Current Time:");
            rtc_show_time();
            return;
        }
        else if(strcmp(cmd, "test") == 0)//此处含sd卡初始化 需先调用此命令	
        {
            system_selftest();
			return;
        }				
        else if(strcmp(cmd, "ratio") == 0)//显示设置变比界面
        {
            SetRatioPage();
            return;
        }
        else if(strcmp(cmd, "limit") == 0)//显示设置阈值界面
        { 
            SetLimitPage();
            return;
        }						
        else if(strcmp(cmd, "config save") == 0)
        {
            CfgSavePage();
            write_ratio_to_flash(SampleRatio);//将设定变比值输入值flash
            return;
        }
        else if(strcmp(cmd, "config read") == 0)
        {
            CfgReadPage();
            SampleRatio=read_ratio_from_flash();//从flash中读
            return;
        }
        else if(strcmp(cmd, "hide") == 0)
        {
            if((hide_mode)==0&&(PeriodSampState>0))
            {
                hide_mode=1;//置加密标志
                HidePage();	//页面
                return;
            }
        }
        else if(strcmp(cmd, "unhide") == 0)
        {
            if((hide_mode== FLAG_TRUE)&&(PeriodSampState == FLAG_TRUE))
            {
                hide_mode=0;//置标志
                UnUidePage();	//页面
                return;
            }
        }
        else if(strcmp(cmd, "conf") == 0)
        {
            read_config_file();//从sd读取参数到flash并显示对应界面
            return;
        }
    }
}
void KeyToAction(void)//执行按键所对应动作,需在while反复调用
{
	if(key[1].short_press_flag)
	{
		key[1].short_press_flag=0;
		(PeriodSampState == FLAG_TRUE)?(PeriodSampState=FLAG_FLASE):(PeriodSampState= FLAG_TRUE);
		if(PeriodSampState==FLAG_TRUE)
		{
			StartSampPage();//回显采样开始界面
            create_new_sample_file();	
		}
		else
		{
			if (Sample_FileOpen == FLAG_TRUE) 
			{
                f_close(&sample_file);
                Sample_FileOpen= FLAG_FLASE;
			}
			StopSampPage();
		}
	}
//	if(key[1].long_press_flag) {//};可选的长按，暂不用,其他按钮同
	//更改变比保存至sd卡以达到上电不丢失;
	if(key[2].short_press_flag) 
	{
		key[2].short_press_flag=0;
        SampleCycle=5;
        CycleAdjustPage();
        CycleToSD(SampleCycle);
	}
	if(key[3].short_press_flag) 
    {
        key[3].short_press_flag=0;
        SampleCycle=10;
        CycleAdjustPage();
        CycleToSD(SampleCycle);
    }
	if(key[4].short_press_flag) 
    {
        key[4].short_press_flag=0;
        SampleCycle=15;
        CycleAdjustPage();
        CycleToSD(SampleCycle);
    }
	
}
//定时服务函数,1ms中断一次
void TimerIRQCallBackForTask(void) 
{
  	if(SET == timer_interrupt_flag_get(TIMER5, TIMER_INT_UP))
	{
		TimerTaskCnt++;
		if(TimerTaskCnt%10==0)
		{
			_10msTaskFlag=TASK_FLAG_ON;
		}
		if(TimerTaskCnt>=100) TimerTaskCnt=0;
	}		 
	timer_interrupt_flag_clear(TIMER5,TIMER_INT_FLAG_UP);//清除中断标志位
}

void SampTask(void)//采样任务：10ms调用一次
{
	if(PeriodSampState>0)//若启用了周期采样模式,
	{
		PerioSampCount++;
		if(PerioSampCount>=SampleCycle*100)//计数为SampleCycle*100，如5s计数500次
		{
			PerioSampCount=0; 
			Vol_Value = ReadADCValue();//读取电压,更新全局变量
			OLED_Clear();
			
			if(Sample_FileOpen==FLAG_TRUE) 
			{
				store_sample_data(Vol_Value);
			} //
			ADCPerioSampPage();//每个周期显示一次
			
		}
		if(PerioSampCount%50 == 0)
		{
            LED1_TURN();
		}
	}
}
//上电初始化
void MySystem_Init(void)
{
	delay_1ms(100);
	printf("====system init====\r\n");
	flash_id=spi_flash_read_id();//读取flashID 要从flash读到
	printf("Device_ID:2025-CIMC-2025658844\r\n");
	printf("====system ready====\r\n");
	OLED_ShowString(0,1,"system idle",16);
	OLED_Refresh();
}
void savePowerOnCount() {
	  spi_flash_sector_erase(powercount_ADDRESS & ~0xFFF);
    spi_flash_buffer_write((uint8_t*)&power_on_count, powercount_ADDRESS, 4);
    // 验证写入是否成功（仅用于调试）
    uint32_t verify;
    spi_flash_buffer_read((uint8_t*)&verify, powercount_ADDRESS, 4);
    if (verify != power_on_count) {
        USART0_SendString("Flash write failed!\r\n", strlen("Flash write failed!\r\n"));
    }
}
