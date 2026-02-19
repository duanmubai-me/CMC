#ifndef __KEY_H
#define __KEY_H
/************************* 头文件 *************************/
#include "gd32f4xx.h"                   // Device header
/************************* 结构体 *************************/
typedef enum {
    KEY_STATE_RELEASED = 0,  // 释放状态
    KEY_STATE_PRESSED,       // 按下状态
    KEY_STATE_LONG_PRESSED   // 长按状态
} KeyState;

typedef struct {
	KeyState state;
	uint8_t long_press_flag;// 长按标志
	uint8_t short_press_flag;// 短按标志
	uint8_t key_current_state;//当前状态
	uint8_t key_last_state ;	//初次状态
} KeyData;
/************************* 宏 *************************/

/************************* 全局变量 *************************/
extern KeyData key[5];//0号位存在异常不放按键
/************************* 函数接口 *************************/
void KEY_Init(void);     // KEY 初始化
void EXTI_PIN_Init(void);    // 中断初始化

void KeyScanTask(void);
				    
#endif
