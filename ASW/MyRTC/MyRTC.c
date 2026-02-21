/************************* 头文件 *************************/
#include "MyRTC.h" 
#include "RTC.h"
#include <ctype.h>
#include <time.h>
#include <stdint.h>
#include <string.h>
#include "ADC.h"
#include "MySDCard.h"
#include "User.h"
/************************* 函数宏 *************************/

/************************* 全局变量 *************************/
rtc_time_t current_time = {2025, 1, 1, 0, 0, 0}; // 全局变量:默认时间
uint16_t CurrentYear = YEAR_OVER_2000;
/************************* 本地函数 *************************/
// 解析时间字符串
static bool parse_time_command(const char *cmd, rtc_time_t *time) {
    int values[6] = {0}; // 年,月,日,时,分,秒
    int count = 0;
    int temp = 0;
    int digit_count = 0;
    
    // 遍历字符串解析数字
    for(int i = 0; cmd[i] != '\0' && count < 6; i++) 
    {
        if(isdigit((unsigned char)cmd[i])) 
        {
            temp = temp * 10 + (cmd[i] - '0');
            digit_count++;
        } 
        else if(cmd[i] == ' ') {
            if(digit_count > 0) 
            {
                values[count++] = temp;
                temp = 0;
                digit_count = 0;
            }
        }
    }
    
    // 处理最后一个数字
    if(digit_count > 0 && count < 6) {
        values[count++] = temp;
    }
    
    // 检查是否解析了6个值
    if(count != 6) {
        return 0; // 解析失败
    }
    
    // 赋值给时间结构体
    time->year   = values[0];
    time->month  = values[1];
    time->day    = values[2];
    time->hour   = values[3];
    time->minute = values[4];
    time->second = values[5];
    
    return RETURN_OK; // 解析成功
}
// 检查是否是纯数字命令
static bool is_time_command(const char *cmd) 
{
    bool res = RETURN_ERROR;
    int digit_count = 0;
    int space_count = 0;
    
    for(int i = 0; cmd[i] != '\0'; i++) {
        if(isdigit((unsigned char)cmd[i])) 
        {
            digit_count++;
        } else if(cmd[i] == ' ') 
        {
            space_count++;
        } else {
            // 发现非数字非空格字符
            return false;
        }
    }
    
    if(digit_count >= 12 && space_count >= 5) res = RETURN_OK;
    // 时间命令应该有6个数字段和5个空格
    return res;
}
// 获取当前 RTC 时间并转换为 Unix 时间戳
static uint32_t rtc_to_unixtime(rtc_parameter_struct rtc) 
{
    uint8_t this_year=0U;
    if(CurrentYear==YEAR_OVER_2000)
    {
        this_year = BCD2DEC(rtc.year) + 2000-1900; 
    }
    else
    {
        this_year=CurrentYear-1900U;
    }
    struct tm timeinfo = {
        .tm_sec  = BCD2DEC(rtc.second),
        .tm_min  = BCD2DEC(rtc.minute),
        .tm_hour = BCD2DEC(rtc.hour),
        .tm_mday = BCD2DEC(rtc.date),
        .tm_mon  = BCD2DEC(rtc.month) - 1, // tm_mon范围0-11
        .tm_year = this_year,               // 2000年=100  2025=125
        .tm_isdst = -1                        // 不处理夏令时
    }; 
    // 转换UTC时间
    return (uint32_t)mktime(&timeinfo);
}
// 电压编码函数（按小数点后两位精度处理）
static void voltage_to_hex(float voltage, uint8_t *hex) 
{
    // 1. 分离整数部分
    uint16_t integer_part = (uint16_t)voltage;

    // 2. 提取小数点后两位
    uint8_t fractional_two_digits = (uint8_t)((voltage * 100.0f + 0.5f) - (integer_part * 100)); // 四舍五入

    // 3. 将两位小数部分映射到 0~65535 范围
    uint16_t fractional_mapped = (uint16_t)((fractional_two_digits * 65536.0f / 100.0f) + 0.5f); // 四舍五入

    // 4. 高位在前存储（Big-Endian）
    hex[0] = (integer_part >> 8) & 0xFF;         // 整数高字节
    hex[1] = integer_part & 0xFF;                // 整数低字节
    hex[2] = (fractional_mapped >> 8) & 0xFF;    // 小数高字节
    hex[3] = fractional_mapped & 0xFF;           // 小数低字节
}
/************************* 函数接口 *************************/
// 设置RTC时间
bool rtc_set_time(rtc_time_t *time) 
{
    bool res = RETURN_OK;
    pmu_backup_write_enable();  // 解锁RTC寄存器
    current_time = *time;//更新结构体变量的时间
    rtc_initpara.year = DEC2BCD(time->year % 100);
    rtc_initpara.month= DEC2BCD(time->month);// 月份转换为 BCD 码在写入到RTC,下同
    rtc_initpara.date = DEC2BCD(time->day);
    rtc_initpara.hour = DEC2BCD(time->hour);
    rtc_initpara.minute = DEC2BCD(time->minute);
    rtc_initpara.second = DEC2BCD(time->second);
	
    if(SUCCESS == rtc_init(&rtc_initpara))//如果成功更新RTC时间
    {
        printf("RTC Config success\r\n\r\n");
        if(time->year>=2000U)
        {
            CurrentYear=YEAR_OVER_2000;
            printf("Time: 20%0.2x-%0.2x-%0.2x %0.2x:%0.2x:%0.2x\r\n", 
            rtc_initpara.year, rtc_initpara.month, rtc_initpara.date,
            rtc_initpara.hour, rtc_initpara.minute, rtc_initpara.second);
        }
        else
        {
            CurrentYear=time->year;
            printf("Time: %d-%0.2x-%0.2x %0.2x:%0.2x:%0.2x\r\n", 
            CurrentYear, rtc_initpara.month, rtc_initpara.date,
            rtc_initpara.hour, rtc_initpara.minute, rtc_initpara.second);
        }
	}
    else
    {
        res = RETURN_ERROR;
        printf("\n\r** RTC time configuration failed! **\n\r");
    } 
    return res;
}

void rtc_currentTimetoStr(char *str)
{
	rtc_register_sync_wait();
	rtc_current_time_get(&rtc_initpara);//将RTC时间更新到结构体中
    if(strlen(str)<25) return;
    if(CurrentYear==YEAR_OVER_2000)
    { 
        sprintf(str,"20%0.2x-%0.2x-%0.2x %0.2x:%0.2x:%0.2x\r\n", 
                    rtc_initpara.year, rtc_initpara.month, rtc_initpara.date,
                    rtc_initpara.hour, rtc_initpara.minute, rtc_initpara.second);
    }
    else//设置了小于2000年的年份
    {
        sprintf(str,"%d-%0.2x-%0.2x %0.2x:%0.2x:%0.2x\r\n", 
            CurrentYear, rtc_initpara.month, rtc_initpara.date,
            rtc_initpara.hour, rtc_initpara.minute, rtc_initpara.second);
    }
}
bool ProcessUartTimeSetCmd(char *cmd) // 处理串口的时间设置命令，期望格式：2025 01 01 01 30 10
{
    bool res = RETURN_ERROR;
    if(is_time_command(cmd) == RETURN_OK)//  检查是否是时间设置命令 
    {
        rtc_time_t new_time;
        if(parse_time_command(cmd, &new_time) == RETURN_OK) 
        {
            if(rtc_set_time(&new_time)==RETURN_OK)
            {
                char buf[45];
                sprintf(buf,"rtc config success to %d-%d-%d %d:%d:%d",
                    new_time.year,new_time.month,new_time.day,
                    new_time.hour,new_time.minute,new_time.second);
                Store_log(buf);
                res = RETURN_OK;  
            }
        } 
        else 
        {
            printf("Invalid time format!\r\n");
            printf("Example: 2025 01 01 12 00 30\r\n");
        }
    }
    return res;
}
// 完整数据编码函数
void generate_hide_data(rtc_parameter_struct rtc, float voltage, char* output) 
{
    // 1. 获取Unix时间戳
    uint32_t unix_time = rtc_to_unixtime(rtc);
    
    // 2. 电压值编码
    uint8_t volt_hex[4];
    voltage_to_hex(voltage, volt_hex);
    
    // 3. 组合成16字节HEX字符串
    snprintf(output, 17, "%08X%02X%02X%02X%02X",
             unix_time,
             volt_hex[0], volt_hex[1],
             volt_hex[2], volt_hex[3]);
}

