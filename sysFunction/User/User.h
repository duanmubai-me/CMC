#ifndef  __USER_H
#define  __USER_H
/************************* 头文件 *************************/
#include "gd32f4xx.h"                   // Device header

/************************* 结构体 *************************/
/************************* 全局变量 *************************/
extern uint8_t _10msTaskFlag;

extern uint16_t SampleCycle;          // 采样周期(秒)，此处设置默认5s
extern float SampleRatio;					//采样结果变比
extern float SampleLimit;

extern uint8_t SystemState;//系统状态

extern uint16_t power_on_count ;// 上电次数
/************************* 宏 *************************/
#define FLAG_TRUE           1U
#define FLAG_FLASE          0U

#define RETURN_OK           0U
#define RETURN_ERROR        1U

#define STATE_IDLE          0x0U
#define STATE_SAMPLE        0x1U
#define STATE_OVER_LIMIT    0x2U
#define STATE_HIDE          0x4U

#define SET_STATE(flag)   (SystemState |= (flag))// 添加某种状态（置位）
#define CLR_STATE(flag)   (SystemState &= ~(flag))// 清除某种状态（清零）
#define HAS_STATE(flag)   ((SystemState & (flag)) == (flag))// 判断是否具有某种状态（检查是否包含所有指定的位）

/************************* 函数接口 *************************/
void Timer5Init(void);//扫描按键的定时器用
void UartCmdToAction(void);//执行串口命令对应动作
void KeyToAction(void);//执行按键所对应动作,需在while反复调用
void TimerIRQCallBackForTask(void);
void SampTask(void);
void MySystem_Init(void);
#endif
