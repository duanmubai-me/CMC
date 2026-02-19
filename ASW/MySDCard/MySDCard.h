#ifndef __MYSDCARD_H
#define __MYSDCARD_H
/************************* 头文件 *************************/
#include "integer.h"
#include "ff.h"
#include "diskio.h"
#include "sdcard.h"
/************************* 结构体 *************************/

/************************* 宏 *************************/


/************************* 全局变量 *************************/
extern FATFS fs;//若不是全局变量会有问题
extern FIL sample_file; 
extern uint8_t Sample_FileOpen;
extern uint8_t file_system_mounted; // 文件系统挂载状态
/************************* 函数接口 *************************/
FRESULT init_filesystem(void);//初始化
FRESULT create_new_sample_file(void);
FRESULT store_sample_data(float voltage);
void storage_deinit(void);

void CycleToSD(uint8_t cycle);
uint8_t SDToCycle(uint8_t DeCycle);

UINT my_f_gets(char *buf, UINT len, FIL *fp);
void read_config_file(void);

#endif
