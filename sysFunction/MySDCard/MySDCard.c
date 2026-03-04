/************************* 头文件 *************************/
#include "MySDCard.h"
#include "UserConfig.h"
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
#include "User.h"
/************************* 本地变量 *************************/
static char sample_file_path[100];         // 采样文件路径
static char sample_file_time[15];          // 采样文件创建时间戳

/************************* 宏 *************************/
#define FILE_ONELINE_MAX                   50

/************************* 全局变量 *************************/
FATFS FileSystem; 											//挂载文件系统
uint8_t SDSystemInit = FLAG_FLASE;

FIL SampleFile_normal;
FIL SampleFile_overLimit;
FIL SampleFile_hide;  

uint8_t FileDataCnt_normal = 0;     // 采样文件内记录数据数
uint8_t FileDataCnt_overLimit = 0;     // 采样文件内记录数据数
uint8_t FileDataCnt_hide= 0;     // 采样文件内记录数据数

/************************* 本地函数 *************************/
// 获取当前时间字符串 (YYYYMMDDhhmmss格式)
static void get_current_time_str(char *time_str) {
	rtc_parameter_struct rtc;
    rtc_current_time_get(&rtc);
    
    // 年: 2000 + BCD值
    uint16_t year;
    if(CurrentYear == YEAR_OVER_2000)
    {
        year = 2000 + BCD2DEC(rtc.year);
    }
    else
    {
        year=CurrentYear;
    }
    snprintf(time_str, 15, "%04d%02d%02d%02d%02d%02d", 
             year, BCD2DEC(rtc.month), BCD2DEC(rtc.date), 
             BCD2DEC(rtc.hour), BCD2DEC(rtc.minute), BCD2DEC(rtc.second));
}
/************************* 函数接口 *************************/
FRESULT init_filesystem(void) 
{//初始化系统
	uint16_t k = 5;//尝试次数
	DSTATUS state = 0;//记录初始状态
	
    FRESULT res = FR_OK;
	FRESULT mkdir_res = FR_OK;
	//首先判断是否插卡，否则先初始化 sdio 中断
   nvic_irq_enable(SDIO_IRQn, 1, 1);					// 使能 SDIO 中断，优先级为 0 1	SDIO_IRQHandler
	do
	{
		state = disk_initialize(0); 			//初始化 SD 卡设备 0，如果是多卡，可初始化多个，每个卡有唯一的编号，通常为 0，1，2，3...
	}while((state != 0) && (--k));			//如果初始化失败，则重试 k 次，成功则 state 为 0
	if(state!=RES_OK) return FR_NOT_READY;//初始化失败
    
    res = f_mount(0,&FileSystem);// 挂载文件系统
    if (res != FR_OK) {
#if (IN_TEST == TRUE)
        printf("挂载文件系统失败：%d\n", res);
#endif
        return res;
    }
    
    // 分别创建每个目录，并检查结果
    const char *dir_paths[] = {
        "0:/sample",
        "0:/overLimit", 
        "0:/log",
        "0:/hideData",
        "0:/Cycle"
    };
    
    uint8_t dir_count = sizeof(dir_paths) / sizeof(dir_paths[0]);
    
#if (IN_TEST == TRUE)
    printf("\n开始创建目录...\n");
#endif
    
    for (uint8_t i = 0; i < dir_count; i++) {
        mkdir_res = f_mkdir(dir_paths[i]);
        
#if (IN_TEST == TRUE)
        if (mkdir_res == FR_OK) {
            printf("? 目录创建成功：%s\n", dir_paths[i]);
        } else if (mkdir_res == FR_EXIST) {
            printf("○ 目录已存在：%s\n", dir_paths[i]);
        } else {
            printf("? 目录创建失败：%s, 错误码：%d\n", dir_paths[i], mkdir_res);
        }
#endif
        
        // 如果是致命错误，直接返回
        if (mkdir_res == FR_DENIED || mkdir_res == FR_INVALID_DRIVE) {
            return mkdir_res;
        }
    }
    
#if (IN_TEST == TRUE)
    printf("目录创建完成\n\n");
    
    // 验证 Cycle目录是否可以访问
    FILINFO fno;
    res = f_stat("0:/Cycle", &fno);
    if (res == FR_OK) {
        printf("? 验证通过：0:/Cycle目录存在且可访问\n");
    } else {
        printf("? 验证失败：0:/Cycle目录无法访问，错误码：%d\n", res);
    }
#endif
    
    return FR_OK;
}  
FRESULT OpenNewFile(uint8_t StoreType)
{
    FRESULT res = FR_OK;
    get_current_time_str(sample_file_time);// 获取当前时间 (YYYYMMDDhhmmss)
    if(StoreType == FILE_OPEN_NORMAL)
    {
        sprintf(sample_file_path, "0:/sample/sampleData%s.txt", sample_file_time);// 构建文件路径
        res |= f_open(&SampleFile_normal,sample_file_path,FA_CREATE_ALWAYS | FA_WRITE);// 创建并打开新文件
        if(res == FR_OK)
        {
            FileDataCnt_normal=0;
        }
    }
    else if(StoreType == FILE_OPEN_OVER_LIMIT)
    {
        sprintf(sample_file_path, "0:/overLimit/overLimit%s.txt", sample_file_time);// 构建文件路径
        res|=f_open(&SampleFile_overLimit,sample_file_path,FA_CREATE_ALWAYS | FA_WRITE);// 创建并打开新文件
        if(res == FR_OK)
        {
            FileDataCnt_overLimit=0;
        }
    }
    else if(StoreType == FILE_OPEN_HIDE)
    {
        sprintf(sample_file_path, "0:/hideData/hideData%s.txt", sample_file_time);// 构建文件路径
        res|=f_open(&SampleFile_hide,sample_file_path,FA_CREATE_ALWAYS | FA_WRITE);// 创建并打开新文件
        if(res == FR_OK)
        {
            FileDataCnt_hide=0;
        }
    }
    return res;
}
// 提取公共写入逻辑
static FRESULT write_sample_data(FIL *file, uint8_t *counter, const char *line, UINT line_len) 
{
    FRESULT res = FR_OK;
    UINT bytes_written;

    // 检查文件是否已打开
    if (!IS_FILE_OPEN(file)) 
    {
        return FR_INVALID_OBJECT;
    }
    // 写入数据
    res = f_write(file, line, line_len, &bytes_written);
    if (res != FR_OK || bytes_written != line_len) {
        printf("Failed to write data to file.\n");
        return res;
    }

    // 更新计数器
    (*counter)++;
    f_sync(file); // 立即同步确保数据写入物理介质
    return FR_OK;
}
FRESULT Store_sampleData(float voltage) 
{
    FRESULT res = FR_OK;
    char line[64];
    
    if (HAS_STATE(STATE_HIDE)) // 加密状态
    {
        if (FileDataCnt_hide >= 10) 
        { // 如果超过十条
            FileDataCnt_hide = 0;
            res |= OpenNewFile(FILE_OPEN_HIDE);
        }

        char buf1[10];generate_hide_data(rtc_initpara, voltage, buf1); 
        char buf2[30];rtc_currentTimetoStr(buf2);
        snprintf(line, sizeof(line), "%s ch0=%.1fV\n hide:%s",buf2, voltage, buf1);

        res |= write_sample_data(&SampleFile_hide, &FileDataCnt_hide, line, strlen(line));
    }
    else if (HAS_STATE(STATE_SAMPLE) && (!HAS_STATE(STATE_OVER_LIMIT))) // 正常采样状态
    {
        if (FileDataCnt_normal >= 10) // 如果超过十条
        { 
            FileDataCnt_normal = 0;
            res |= OpenNewFile(FILE_OPEN_NORMAL);
        }

        char buf[30];
        rtc_currentTimetoStr(buf);
        snprintf(line, sizeof(line), "%s %.1f\n",buf,voltage);
        res |= write_sample_data(&SampleFile_normal, &FileDataCnt_normal, line, strlen(line));
    }
    if (HAS_STATE(STATE_SAMPLE) && HAS_STATE(STATE_OVER_LIMIT)) // 超限采样状态
    {
        if (FileDataCnt_overLimit >= 10) // 如果超过十条
        { 
            FileDataCnt_overLimit = 0;
            res |= OpenNewFile(FILE_OPEN_OVER_LIMIT);
        }
        
        char buf[30];
        rtc_currentTimetoStr(buf);
        snprintf(line, sizeof(line), "%s %dV limit %dV\n",buf,
                (uint16_t)voltage, (uint16_t)SampleLimit);
        res |= write_sample_data(&SampleFile_overLimit, &FileDataCnt_overLimit, line, strlen(line));
    }
    return res;
}
FRESULT Store_log(const char *log_str)
{
    FRESULT res = FR_OK;

    /*打开文件*/
    FIL SampleFile_log;
    sprintf(sample_file_path, "0:/log/log%d.txt", power_on_count);// 构建文件路径
    res = f_open(&SampleFile_log,sample_file_path, FA_OPEN_ALWAYS | FA_WRITE);// 打开文件，若不存在则创建，指针位于末尾
    if(res != FR_OK)
    {
#if (IN_TEST==TRUE)
        printf("打开日志文件失败:%d",res);
#endif
        f_close(&SampleFile_log); // 确保即使打开失败，也能安全清理
        return res;
    }
    char line[128];
    char buf[30];
    rtc_currentTimetoStr(buf);
    snprintf(line, sizeof(line), "%s %s\n", buf, log_str); // 使用snprintf防止溢出
    // 写入数据到文件
    UINT bytesWritten;

    res = f_write(&SampleFile_log,line, strlen(line), &bytesWritten); // 直接写入，无需重复检查
    f_sync(&SampleFile_log); // 立即同步确保数据写入物理介质
    f_close(&SampleFile_log);

    return res;
}
//读取 周期 变量（带默认值）
void SDToCycle(uint8_t *DeCycle) {
    FIL fsrc;
    char buffer[32] = {0}; // 确保初始化为全0
    UINT br = 0;
    FRESULT result;
    
    //  尝试打开文件
    result = f_open(&fsrc, "0:/cycle.txt", FA_OPEN_EXISTING|FA_READ);
    
    if (result != FR_OK) {
        
        if (result == FR_NO_FILE) // 文件不存在或打开失败
        {
#if (IN_TEST == TRUE)
            printf("cycle配置文件不存在，使用默认值\n");
#endif
			CycleToSD(*DeCycle);//将默认值写入sd卡
            return;
        }
        printf("无法打开文件: %d\n", result);//cycle
        return;
    }
    
    //  读取文件内容
	f_lseek(&fsrc,0);//指针移到开头
    result = f_read(&fsrc, buffer, sizeof(buffer) - 1, &br);
    f_close(&fsrc);
 
    if (result != FR_OK) {
        printf("文件读取失败: %d\n", result);
    }
    
    if (br == 0) {
        printf("空文件\n");
    }
    
    buffer[br] = '\0'; // 确保字符串正确终止
    // 解析周期值
    char *endptr;
    long value = strtol(buffer, &endptr, 10);
    
    // 验证转换结果
    if (endptr == buffer) {
        printf("无效的数字格式: %s\n", buffer);
    }
    
    if (value < 1 || value > 60) {
        printf("周期值超出范围: %ld\n", value);
    }
    *DeCycle=(uint8_t)value;
}
// 将周期值保存到SD卡
void CycleToSD(uint8_t cycle) 
{
    FIL fdst;
    char buffer[12];
    UINT bw = 0;
    FRESULT result;
    FILINFO fno;
    
    // 格式化数据，使用 Windows 兼容的换行符\r\n
    snprintf(buffer, sizeof(buffer), "%d\r\n", cycle);
    
    // 关键修复：先验证目录是否存在
    result = f_stat("0:/Cycle", &fno);
    
#if (IN_TEST == TRUE)
    if (result != FR_OK) {
        printf("? 警告：0:/Cycle目录不存在，错误码：%d\n", result);
        printf("尝试重新创建目录...\n");
        
        // 尝试重新创建目录
        result = f_mkdir("0:/Cycle");
        if (result == FR_OK) {
            printf("? 目录创建成功\n");
        } else if (result == FR_EXIST) {
            printf("○ 目录已存在\n");
        } else {
            printf("? 目录创建失败，错误码：%d\n", result);
            
            // 如果目录创建失败，降级到根目录
            printf("降级到根目录创建文件\n");
            result = f_open(&fdst, "0:/cycle.txt", FA_CREATE_ALWAYS | FA_WRITE);
            if (result != FR_OK) {
                printf("? 根目录文件创建也失败：%d\n", result);
                return;
            }
            
            result = f_write(&fdst, buffer, strlen(buffer), &bw);
            if (result == FR_OK && bw == strlen(buffer)) {
                printf("? 文件已写入根目录\n");
            }
            f_sync(&fdst);
            f_close(&fdst);
            return;
        }
    } else {
        printf("? 目录验证通过\n");
    }
#endif
    
    // 尝试在 Cycle目录下创建文件
    result = f_open(&fdst, "0:/Cycle/cycle.txt", FA_CREATE_ALWAYS | FA_WRITE);
    
#if (IN_TEST == TRUE)
    if (result != FR_OK) {
        printf("? 在 Cycle目录下创建文件失败：%d\n", result);
        printf("可能的原因:\n");
        printf("  1. 目录路径有问题\n");
        printf("  2. FAT 表损坏\n");
        printf("  3. 文件名冲突\n");
        
        // 尝试使用短路径
        printf("尝试使用替代方案...\n");
    }
#endif
    
    if (result != FR_OK) 
    {
        // 备用方案：直接在根目录创建
        result = f_open(&fdst, "0:/cycle.txt", FA_CREATE_ALWAYS | FA_WRITE);
        
#if (IN_TEST == TRUE)
        if (result != FR_OK) {
            printf("? 根目录创建也失败：%d\n", result);
            return;
        } else {
            printf("? 降级方案：文件创建在根目录\n");
        }
#endif
    }
    
    // 写入数据
    result = f_write(&fdst, buffer, strlen(buffer), &bw);
    
#if (IN_TEST == TRUE)   
    // 检查写入结果
    if (result != FR_OK) {
        printf("*********\n");
        printf("写入失败：%d\n", result);
        printf("*********\n");
    } else if (bw != strlen(buffer)) {
        printf("写入不完整：%u/%zu\n", bw, strlen(buffer));
    } else {
        printf("? 文件写入成功，字节数：%u\n", bw);
    }
#endif 
    
    // 强制同步确保数据写入物理介质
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
                sscanf(buffer, "Ch0 =%f", &SampleLimit);//更新全局变量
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



