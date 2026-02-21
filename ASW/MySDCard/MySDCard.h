#ifndef __MYSDCARD_H
#define __MYSDCARD_H
/************************* 头文件 *************************/
#include "integer.h"
#include "ff.h"
#include "diskio.h"
#include "sdcard.h"
/************************* 结构体 *************************/

/************************* 宏 *************************/
#define FILE_OPEN_NORMAL        1U
#define FILE_OPEN_OVER_LIMIT    2U
#define FILE_OPEN_LOG           4U
#define FILE_OPEN_HIDE          8U

#define IS_FILE_OPEN(fp) ((fp != NULL && (fp)->fs != NULL) ? 1 : 0)
/************************* 全局变量 *************************/
extern FATFS FileSystem; //挂载文件系统

extern FIL SampleFile_normal;
extern FIL SampleFile_overLimit;  
extern FIL SampleFile_hide;  

extern uint8_t FileDataCnt_normal ;     // 采样文件内记录数据数
extern uint8_t FileDataCnt_overLimit ;     // 采样文件内记录数据数
extern uint8_t FileDataCnt_hide;     // 采样文件内记录数据数

/************************* 函数接口 *************************/
FRESULT init_filesystem(void);//初始化
FRESULT OpenNewFile(uint8_t StoreType);
FRESULT Store_sampleData(float voltage);
FRESULT Store_log(const char *log_str);

void CycleToSD(uint8_t cycle);
uint8_t SDToCycle(uint8_t DeCycle);

UINT my_f_gets(char *buf, UINT len, FIL *fp);
void read_config_file(void);

#endif
