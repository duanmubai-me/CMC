/************************* 头文件 *************************/
#include "MySDCard.h"
#include "gd32f4xx_timer.h"
#include "gd32f4xx_misc.h"
#include "gd32f4xx_usart.h"
#include "gd32f4xx_sdio.h"
#include "gd32f4xx_rtc.h"
#include <string.h>
#include <stdio.h>
#include "sdcard.h"
#include "MyFlash.h"
#include "integer.h"
#include "User.h"
#include "RTC.h"
#include "MyRTC.h"
#include "ff.h"
#include "diskio.h"
/************************* 本地变量 *************************/
static char sample_file_path[256];         // 采样文件路径
static char sample_file_time[15];          // 采样文件创建时间戳
static uint32_t sample_data_count = 0;     // 当前采样文件数据计数
/************************* 宏 *************************/
#define FILE_ONELINE_MAX                   50
/************************* 全局变量 *************************/
FATFS fs; 											//挂载文件系统
FIL sample_file;                    // 采样数据文件对象
uint8_t Sample_FileOpen=0;				//是否在打开文件
uint8_t file_system_mounted=0;		//挂载状态

/************************* 本地函数 *************************/

/************************* 函数接口 *************************/
FRESULT init_filesystem(void) 
{//初始化系统
	uint16_t k = 5;//重试次数
	DSTATUS state = 0;//记录初始化结果
	
    FRESULT res;
	//配置中断控制器，先开启sdio中断
   nvic_irq_enable(SDIO_IRQn, 1, 1);					// 使能SDIO中断，优先级为0 1	SDIO_IRQHandler
	do
	{
		state = disk_initialize(0); 			//初始化SD卡（设备号0）,物理驱动器编号,每个物理驱动器（如硬盘、U 盘等）通常都被分配一个唯一的编号。
	}while((state != 0) && (--k));			//如果初始化失败，重试最多k次，成功后state为0
	if(state!=RES_OK) return FR_NOT_READY;//初始化失败
    
    // 挂载文件系统
    res = f_mount(0,&fs);
    if (res != FR_OK) {
        return res;
    }
	 // 创建sample文件夹
    res = f_mkdir("0:/sample");
    if (res != FR_OK && res != FR_EXIST) {
        return res;
    }
    return FR_OK;
}
// 获取当前时间字符串 (YYYYMMDDhhmmss格式)
void get_current_time_str(char *time_str) {
	 rtc_parameter_struct rtc;
    rtc_current_time_get(&rtc);
    
    // 年: 2000 + BCD值
    uint16_t year = 2000 + ((rtc.year >> 4) * 10) + (rtc.year & 0x0F);
    uint8_t month = ((rtc.month >> 4) * 10) + (rtc.month & 0x0F);
    uint8_t day = ((rtc.date >> 4) * 10) + (rtc.date & 0x0F);
    uint8_t hour = ((rtc.hour >> 4) * 10) + (rtc.hour & 0x0F);
    uint8_t min = ((rtc.minute >> 4) * 10) + (rtc.minute & 0x0F);
    uint8_t sec = ((rtc.second >> 4) * 10) + (rtc.second & 0x0F);
    snprintf(time_str, 15, "%04d%02d%02d%02d%02d%02d", 
             year, month, day, hour, min, sec);
}

FRESULT create_new_sample_file(void)
{
    FRESULT res;
    // 关闭当前文件（如果打开）
    if (Sample_FileOpen == FLAG_TRUE)
	{
		 f_close(&sample_file);
		 Sample_FileOpen=FLAG_FLASE;
	}		 
    // 获取当前时间戳 (YYYYMMDDhhmmss)
    get_current_time_str(sample_file_time);
    // 构建文件路径
    sprintf(sample_file_path, "0:/sample/sampleData%s.txt", sample_file_time);
    
    // 创建并打开新文件
    res=f_open(&sample_file,sample_file_path,FA_CREATE_ALWAYS | FA_WRITE);
    if (res != FR_OK) {return res;}
    Sample_FileOpen=FLAG_TRUE;//置打开文件标志位
    sample_data_count = 0;// 重置数据计数器
    return FR_OK;
}

FRESULT store_sample_data(float voltage)
{
    FRESULT res;
    char line[64];
    
    // 每10条数据创建新文件
    if (sample_data_count >= 10 || (Sample_FileOpen==FLAG_FLASE))//如果超过了十条，或是还没开始创建过文件
    {
        res = create_new_sample_file();//内部会打开文件并置标志位并将sample_data_count置零
		  printf("成功再次打开文件\r\n");
        if (res != FR_OK) return res;
    }
    rtc_register_sync_wait();
	rtc_current_time_get(&rtc_initpara);//将RTC时间更新到结构体中
	sprintf(line,"%d-%0.2x-%0.2x %0.2x:%0.2x:%0.2x ch0=%.1fV\n", 
           CurrentYear, rtc_initpara.month, rtc_initpara.date,
           rtc_initpara.hour, rtc_initpara.minute, rtc_initpara.second,voltage);
    
    // 写入数据到文件
    UINT bytesWritten;
    res = f_write(&sample_file, line, strlen(line), &bytesWritten);
    
    // 写入成功则更新计数
    if (res == FR_OK )
    {
        sample_data_count++;
        // 立即同步确保数据写入物理介质
        f_sync(&sample_file);
    } 
	 printf("sample:%d",res);
    return res;
}
/**
  * @brief 反初始化存储系统
  */
void storage_deinit(void)
{
    // 关闭当前文件
    if (sample_file.fs != 0) {
        f_close(&sample_file);
        sample_file.fs = 0;
    }
	  f_mount(0, NULL); // 卸载文件系统
}

//读取 周期 变量（带默认值）
uint8_t SDToCycle(uint8_t DeCycle) {
    FIL fsrc;
    char buffer[32] = {0}; // 确保初始化为全0
    UINT br = 0;
    FRESULT result;
    
    //  尝试打开文件
    result = f_open(&fsrc, "0:/cycle.txt", FA_OPEN_EXISTING|FA_READ);
    
    if (result != FR_OK) {
        // 文件不存在或打开失败
        if (result == FR_NO_FILE) {
            printf("配置文件不存在，使用默认值\n");
			   CycleToSD(DeCycle);//将默认值写入sd卡
            return DeCycle; // 返回默认周期值
        }
        printf("无法打开文件: %d\n", result);//cycle
        return DeCycle;
    }
    
    //  读取文件内容
	 f_lseek(&fsrc,0);//指针移到开头
    result = f_read(&fsrc, buffer, sizeof(buffer) - 1, &br);
    f_close(&fsrc);
	 
    if (result != FR_OK) {
        printf("文件读取失败: %d\n", result);
        return DeCycle;
    }
    
    if (br == 0) {
        printf("空文件\n");
        return DeCycle;
    }
    
    buffer[br] = '\0'; // 确保字符串正确终止
    // 解析周期值
    char *endptr;
    long value = strtol(buffer, &endptr, 10);
    
    // 验证转换结果
    if (endptr == buffer) {
        printf("无效的数字格式: %s\n", buffer);
        return DeCycle;
    }
    
    if (value < 1 || value > 60) {
        printf("周期值超出范围: %ld\n", value);
        return DeCycle;
    }
    return (uint8_t)value;
}
// 将周期值保存到SD卡
void CycleToSD(uint8_t cycle) 
{
    FIL fdst;
    char buffer[32];
    UINT bw = 0;
    FRESULT result;
    // 格式化数据
    snprintf(buffer, sizeof(buffer), "%d", cycle);
    
    // 打开文件
    result = f_open(&fdst, "0:/cycle.txt", FA_CREATE_ALWAYS | FA_WRITE);
    if (result != FR_OK) {
        printf("创建文件失败: %d\n", result);
        return;
    }
    
    // 写入数据
    result = f_write(&fdst, buffer, strlen(buffer), &bw);
    
    // 检查写入结果
    if (result != FR_OK) {
        printf("写入失败: %d\n", result);
    } else if (bw != strlen(buffer)) {
        printf("写入不完整: %u/%zu\n", bw, strlen(buffer));
    }
    
    // 强制同步到物理介质
    f_sync(&fdst);
    f_close(&fdst);
}

//在sd卡读取一行内容
UINT my_f_gets(char *buf, UINT len, FIL *fp) {
    if (buf == NULL || fp == NULL || len == 0) {
        return 0;
    }
    
    UINT bytes_read = 0;
    UINT total_read = 0;
    char c;
    
    // 确保缓冲区以空字符结尾
    buf[0] = '\0';
    
    while (total_read < len - 1) {  // 预留空间给终止符'\0'
        // 调用f_read读取单个字节
        FRESULT res = f_read(fp, &c, 1, &bytes_read);
        if (res != FR_OK || bytes_read != 1) {
            break;  // 读取错误或到达文件末尾
        }
        
        buf[total_read++] = c;
        
        // 遇到换行符时结束读取
        if (c == '\n') {
            break;
        }
        // 处理Windows风格的换行符\r\n
        if (c == '\r') {
            // 尝试读取下一个字符确认是否为\n
            res = f_read(fp, &c, 1, &bytes_read);
            if (res == FR_OK && bytes_read == 1 && c == '\n') {
                buf[total_read++] = c;
            } else {
                // 未找到\n，将文件指针回退一个位置
                f_lseek(fp, fp->fptr - 1);
            }
            break;
        }
    }
    
    buf[total_read] = '\0';  // 添加字符串终止符
    return total_read;
}
//读取sd卡“config.ini”到flash
void read_config_file(void) 
{
    FIL file;
    FRESULT res;
    char buffer[FILE_ONELINE_MAX];
    bool in_ratio_section = false;
    bool in_limit_section = false;
    static uint8_t Flag_NextIsData=FLAG_FLASE;
    res = f_open(&file, "/config.ini", FA_READ);
    if (res != FR_OK)
    {
        f_close(&file);
        printf("输入<===conf\r\n");
        printf("\r\n输出===>config.ini file not found.\r\n");
        return;//打不开文件则直接回显
	}
    
    while (my_f_gets(buffer, sizeof(buffer), &file) > 0) // 解析文件内容，更新变比和阈值
    {
        // 检查是否进入新的节
        if (strstr(buffer, "[Ratio]") != NULL) 
        {
            in_ratio_section = true;
            in_limit_section = false;
            Flag_NextIsData = FLAG_TRUE;
            continue;
        } 
        else if (strstr(buffer, "[Limit]") != NULL) 
        {
            in_ratio_section = false;
            in_limit_section = true;
            Flag_NextIsData = FLAG_TRUE;
            continue;
        }
        else if(Flag_NextIsData==FLAG_TRUE)
        {
            Flag_NextIsData = FLAG_FLASE;
            // 解析当前节中的参数
            if (in_ratio_section && strstr(buffer, "Ch0 =") != NULL) 
            {
                sscanf(buffer, "Ch0 =%f", &SampleRatio);//更新全局变量
                write_ratio_to_flash(SampleRatio);
                printf("SampleRatio updated to %.1f\n", SampleRatio);
            } 
            else if (in_limit_section && strstr(buffer, "Ch0 =") != NULL) 
            {
                sscanf(buffer, "Ch0 =%.1f", &SampleLimit);//更新全局变量
                write_limit_to_flash(SampleLimit);
                printf("SampleLimit updated to %.1f\n", SampleLimit);
            }
        }
    }
    f_close(&file);
    printf("输入<===conf\r\n");
    printf("输出===>SampleRatio=%.1f\r\n", SampleRatio);
    printf("        SampleLimit=%.1f\r\n",SampleLimit);
    printf("        config read success\r\n");
}



