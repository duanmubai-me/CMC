#ifndef __MYFLASH_H
#define __MYFLASH_H
/************************* 头文件 *************************/
#include <stdbool.h>
#include "gd32f4xx.h"                   // Device header
/************************* 结构体 *************************/

/************************* 宏 *************************/

#define  FLASH_WRITE_ADDRESS           0x000000
#define  FLASH_READ_ADDRESS            FLASH_WRITE_ADDRESS

#define  MYFLASH_ID                     0xC84013
#define RATIO_ADDRESS 0x00001000     // 从0x1000开始，避免与设备ID冲突
#define LIMIT_ADDRESS 0x00002000
#define powercount_ADDRESS 0x00003000
/************************* 全局变量 *************************/
extern uint32_t flash_id;		 //记录读取到的外部flash id
/************************* 函数接口 *************************/
float read_ratio_from_flash(void);
void write_ratio_to_flash(float value);
float read_limit_from_flash(void);
void write_limit_to_flash(float value);
void ReadWritePowerCnt(void);

#endif

