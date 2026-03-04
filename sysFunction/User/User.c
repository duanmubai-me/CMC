/************************* 头文件 *************************/
#include "User.h"
#include "UserConfig.h"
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
static uint16_t PerioSampCount=0;

static uint8_t Flag_NextCmdIsTimeSet=FLAG_FLASE;
 
/************************* 全局变量 *************************/
uint8_t _10msTaskFlag;

uint8_t SystemState = STATE_IDLE;

uint8_t SampleCycle = 5;          // 采样周期(秒)，此处设置默认5s
float SampleRatio = 1.0;					//采样结果变比
float SampleLimit = 100;

uint16_t power_on_count = 0;// 上电次数
/************************* 宏 *************************/

/************************* 本地函数 *************************/
//系统自检，sd卡初始化,挂载操作系统在此处
static void system_selftest(void)
{
    printf("\r\n======system selftest======\r\n");
    if(flash_id==MYFLASH_ID) printf("\r\nfalsh............ok\r\n");
    else printf("\r\nfalsh............error\r\n");
    if(SDSystemInit==FLAG_TRUE)//sd卡及系统初始化
    {
        SDToCycle(&SampleCycle);//从sd卡获取初始变比以持久化，若此前未存过则使用默认的5
        printf("\r\nTF card............ok\r\n");
        printf("\r\nfalsh ID:0x%X\r\n",flash_id);
        printf("\r\nTF card memory:33554432KB\r\n");//本卡大小为32GB
        Store_log("test ok");
    }
    else
    {
        printf("\r\nTF card............error\r\n");
        printf("\r\nfalsh ID:0x%X\r\n",flash_id);
        printf("\r\ncan not find TF card\r\n");
        Store_log("test error: tf card not found");
    }
    printf("\r\nRTC: ");
    char buf[30];
    rtc_currentTimetoStr(buf);printf("%s\r\n",buf);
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
//定时服务函数,1ms中断一次
void TimerIRQCallBackForTask(void) 
{
  	if(SET == timer_interrupt_flag_get(TIMER5, TIMER_INT_UP))
	{
		TimerTaskCnt++;
		if(TimerTaskCnt%10==0)
		{
			_10msTaskFlag=FLAG_TRUE;
		}
		if(TimerTaskCnt>=100) TimerTaskCnt=0;
	}		 
	timer_interrupt_flag_clear(TIMER5,TIMER_INT_FLAG_UP);//清除中断标志位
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
            ProcessUartTimeSetCmd(cmd);
        }
        else if(strcmp(cmd, "start") == 0)
        {
            SET_STATE(STATE_SAMPLE);//置周期采样模式标志
					
			StartSampPage();//回显采样开始界面

            if(HAS_STATE(STATE_SAMPLE) && 
            (!IS_FILE_OPEN(&SampleFile_normal))&&(FileDataCnt_normal == 0))
            {
                FRESULT res = OpenNewFile(FILE_OPEN_NORMAL);
#if (IN_TEST == TRUE)
                if(res != FR_OK)
                {
                    printf("\r\n 初始打开正常采样文件失败:%d\r\n",res);
                    return;
                }
#endif
            }
            char buf[60];
            sprintf(buf,"sample start - cycle %ds (command)",SampleCycle);
            Store_log(buf);

            
            return;
        }
        else if(strcmp(cmd, "stop") == 0)
        {
            CLR_STATE(STATE_SAMPLE);//清除周期采样模式标志
					
						StopSampPage();

            Store_log("sample stop (command)");

            f_close(&SampleFile_normal);
            f_close(&SampleFile_overLimit);
            f_close(&SampleFile_hide);

            
            return;
        }
        else if(strcmp(cmd, "RTC Config") == 0)
        {
            Store_log("RTC Config");
            printf("\r\nInput Datetime\r\n");
            Flag_NextCmdIsTimeSet=FLAG_TRUE;
			return;
        }
        else if(strcmp(cmd, "RTC now") == 0)
        {
            Store_log("RTC now");
            printf("\r\nCurrent Time:");
            char buf[30];
            rtc_currentTimetoStr(buf);
            printf("%s",buf);
            return;
        }
        else if(strcmp(cmd, "test") == 0)//此处含sd卡初始化 需先调用此命令	
        {
            // Store_log("system hardware test");
            system_selftest();
			return;
        }				
        else if(strcmp(cmd, "ratio") == 0)//显示设置变比界面
        {
            Store_log("ratio config");

            float NewRatio;
            SetRatioPage(&NewRatio);

            char buf[35];
            sprintf(buf,"ratio config success to %.2f",NewRatio);
            Store_log(buf);
            return;
        }
        else if(strcmp(cmd, "limit") == 0)//显示设置阈值界面
        { 
            Store_log("limit config");

            float NewLimit;
            SetLimitPage(&NewLimit);

            char buf[35];
            sprintf(buf,"Limit config success to %.2f",NewLimit);
            Store_log(buf);
            return;
        }						
        else if(strcmp(cmd, "config save") == 0)
        {
            write_ratio_to_flash(SampleRatio);//将设定变比值输入值flash
            CfgSavePage();
            return;
        }
        else if(strcmp(cmd, "config read") == 0)
        {
            SampleRatio=read_ratio_from_flash();//从flash中读
            CfgReadPage();
            return;
        }
        else if(strcmp(cmd, "hide") == 0)
        {
            Store_log("hide data");

            SET_STATE(STATE_HIDE);//置加密标志
            HidePage();	//页面
            OpenNewFile(FILE_OPEN_HIDE);
            return;
        }
        else if(strcmp(cmd, "unhide") == 0)
        {
            Store_log("unhide data");

            CLR_STATE(STATE_HIDE);//置加密标志
            UnUidePage();	//页面

            f_close(&SampleFile_hide);
            return;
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
		(HAS_STATE(STATE_SAMPLE))?CLR_STATE(STATE_SAMPLE):SET_STATE(STATE_SAMPLE);
		if(HAS_STATE(STATE_SAMPLE))
		{
            SET_STATE(STATE_SAMPLE);//置周期采样模式标志

            StartSampPage();//回显采样开始界面
            if(HAS_STATE(STATE_SAMPLE) && 
            (!IS_FILE_OPEN(&SampleFile_normal))&&(FileDataCnt_normal == 0))
            {
                OpenNewFile(FILE_OPEN_NORMAL);	
            }
						
						char buf[60];
            sprintf(buf,"sample start - cycle %ds (key press)",SampleCycle);
            Store_log(buf);
		}
		else
		{
			CLR_STATE(STATE_SAMPLE);//清除周期采样模式标志

						f_close(&SampleFile_normal);
            f_close(&SampleFile_overLimit);
            f_close(&SampleFile_hide);

            StopSampPage();
			
            Store_log("sample stop (key press)");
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

        char buf[45];
        sprintf(buf,"cycle switch to %ds (key press)",SampleCycle);
        Store_log(buf);
	}
	if(key[3].short_press_flag) 
    {
        key[3].short_press_flag=0;
        SampleCycle=10;
        CycleAdjustPage();
        CycleToSD(SampleCycle);

        char buf[45];
        sprintf(buf,"cycle switch to %ds (key press)",SampleCycle);
        Store_log(buf);
    }
	if(key[4].short_press_flag) 
    {
        key[4].short_press_flag=0;
        SampleCycle=15;
        CycleAdjustPage();
        CycleToSD(SampleCycle);

        char buf[45];
        sprintf(buf,"cycle switch to %ds (key press)",SampleCycle);
        Store_log(buf);
    }
	
}
void SampTask(void)//采样任务：10ms调用一次
{
	if(HAS_STATE(STATE_SAMPLE))//若启用了周期采样模式,
	{
		PerioSampCount++;
		if(PerioSampCount>=SampleCycle*100)//计数为SampleCycle*100，如5s计数500次
		{
			PerioSampCount=0; 
            Last_Vol_Value = Vol_Value;//更新历史
			Vol_Value = ReadADCValue();//读取电压,更新全局变量
            ADCPerioSampPage();//每个周期显示一次

            if(HAS_STATE(STATE_OVER_LIMIT) && (!IS_FILE_OPEN(&SampleFile_overLimit))&&(FileDataCnt_overLimit == 0))
            {
                OpenNewFile(FILE_OPEN_OVER_LIMIT);
            }
            Store_sampleData(Vol_Value);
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
    if(FR_OK==init_filesystem())//sd卡及系统初始化
    {
        SDSystemInit=FLAG_TRUE;//置初始化成功标志位
    }
    Store_log("system init");

	printf("====system init====\r\n");
	flash_id=spi_flash_read_id();//读取flashID 要从flash读到
	printf("Device_%d:2025-CIMC-2025658844\r\n",flash_id);
	printf("====system ready====\r\n");
    OLED_Clear();
	OLED_ShowString(0,1,"system idle",16);
	OLED_Refresh();

    ReadWritePowerCnt();//读取上电次数并写回flash
    
}

