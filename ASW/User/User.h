#ifndef  __USER_H
#define  __USER_H
/************************* 头文件 *************************/
#include "gd32f4xx.h"                   // Device header

/************************* 结构体 *************************/
/************************* 宏 *************************/
#define TASK_FLAG_ON 1U
#define TASK_FLAG_OFF 0U

#define FLAG_TRUE 1U
#define FLAG_FLASE 0U
/************************* 全局变量 *************************/
extern uint8_t _10msTaskFlag;

extern uint8_t PeriodSampState; // 采样状态标志
extern uint8_t SampleCycle;          // 采样周期(秒)，此处设置默认5s
extern float SampleRatio;					//采样结果变比
extern float LastRatio;
extern float SampleLimit;
extern float LastLimit;
extern uint8_t over_limit;     // 超限标志,超过计1
extern uint8_t hide_mode;      // 加密模式标志
extern uint32_t power_on_count ;// 上电次数
/************************* 函数接口 *************************/
void Timer5Init(void);//扫描按键的定时器用
void UartCmdToAction(void);//执行串口命令对应动作
void TimerIRQCallBackForTask(void);
void SampTask(void);
void MySystem_Init(void);
#endif
