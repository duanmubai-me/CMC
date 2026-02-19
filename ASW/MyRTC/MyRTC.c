/************************* 头文件 *************************/
#include "MyRTC.h" 
#include "RTC.h"
#include <ctype.h>
#include <time.h>
#include <stdint.h>
#include "ADC.h"
/************************* 函数宏 *************************/
//在对RTC和其闹钟进行设置时，应使用BCD数
#define DEC2BCD(val)     ((val / 10) << 4) + (val % 10)// 十位取出左移4位 + 个位 (得到BCD数)
#define BCD2DEC(val)     (val >> 4) * 10 + (val & 0x0F) // 将高4位乘以10 + 低四位 (得到10进制数)
/************************* 全局变量 *************************/
rtc_time_t current_time = {2025, 1, 1, 0, 0, 0}; // 全局变量:默认时间
uint16_t CurrentYear=0;//当前年份单独存储
/************************* 本地函数 *************************/
// 解析时间字符串
static int parse_time_command(const char *cmd, rtc_time_t *time) {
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
    
    return 1; // 解析成功
}
// 检查是否是纯数字命令
static bool is_time_command(const char *cmd) {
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
    
    // 时间命令应该有6个数字段和5个空格
    return (digit_count >= 12 && space_count >= 5);
}
// 电压编码函数
static void voltage_to_hex(float voltage, uint8_t hex[4]) {
    // 分离整数和小数部分
    uint16_t integer_part = (uint16_t)voltage;
    float fractional = voltage - integer_part;
    
    // 计算小数部分（0.5 * 65536 = 32768）
    uint16_t fractional_part = (uint16_t)(fractional * 65536.0f + 0.5f); // 四舍五入
    
    // 高位在前存储（Big-Endian）
    hex[0] = (integer_part >> 8) & 0xFF; // 整数高字节
    hex[1] = integer_part & 0xFF;        // 整数低字节
    hex[2] = (fractional_part >> 8) & 0xFF; // 小数高字节
    hex[3] = fractional_part & 0xFF;       // 小数低字节
}
// 获取当前 RTC 时间并转换为 Unix 时间戳
uint32_t rtc_to_unixtime(rtc_parameter_struct rtc) {
    
    uint8_t actual_year = BCD2DEC(rtc.year) + 100; // 2000年基准
    
    struct tm timeinfo = {
        .tm_sec  = BCD2DEC(rtc.second),
        .tm_min  = BCD2DEC(rtc.minute),
        .tm_hour = BCD2DEC(rtc.hour),
        .tm_mday = BCD2DEC(rtc.date),
        .tm_mon  = BCD2DEC(rtc.month) - 1, // tm_mon范围0-11
        .tm_year = actual_year,               // 2000年=100
        .tm_isdst = -1                        // 不处理夏令时
    }; 
    // 转换UTC时间
    return (uint32_t)mktime(&timeinfo);
}
// 完整数据编码函数
static void generate_hide_data(rtc_parameter_struct rtc, float voltage, char output[17]) {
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
/************************* 函数接口 *************************/
// 设置RTC时间
void rtc_set_time(rtc_time_t *time) {
    pmu_backup_write_enable();  // 解锁RTC寄存器
    current_time = *time;//更新结构体变量的时间

    CurrentYear = time->year;
    rtc_initpara.month= DEC2BCD(time->month);// 月份转换为 BCD 码在写入到RTC,下同
    rtc_initpara.date = DEC2BCD(time->day);
    rtc_initpara.hour = DEC2BCD(time->hour);
    rtc_initpara.minute = DEC2BCD(time->minute);
    rtc_initpara.second = DEC2BCD(time->second);
	
    if(SUCCESS == rtc_init(&rtc_initpara))//如果成功更新RTC时间
    {
        printf("RTC Config success\r\n\r\n");
        printf("Time: %d-%0.2x-%0.2x %0.2x:%0.2x:%0.2x\r\n", 
        CurrentYear, rtc_initpara.month, rtc_initpara.date,
        rtc_initpara.hour, rtc_initpara.minute, rtc_initpara.second);
	 }
	 else printf("\n\r** RTC time configuration failed! **\n\r");
}
//显示当前时间
void rtc_show_time(void)
{
	rtc_register_sync_wait();
	rtc_current_time_get(&rtc_initpara);//将RTC时间更新到结构体中
	printf("%d-%0.2x-%0.2x %0.2x:%0.2x:%0.2x ", 
           CurrentYear, rtc_initpara.month, rtc_initpara.date,
           rtc_initpara.hour, rtc_initpara.minute, rtc_initpara.second);
}
bool ProcessUartTimeSetCmd(char *cmd) // 处理串口的时间设置命令，期望格式：2025 01 01 01 30 10
{
    if(is_time_command(cmd))//  检查是否是时间设置命令 
    {
        rtc_time_t new_time;
        if(parse_time_command(cmd, &new_time)) 
        {
            rtc_set_time(&new_time);
			return 1;
        } 
        else 
        {
            printf("Invalid time format!\r\n");
            printf("Example: 2025 01 01 12 00 30\r\n");
        }
    }
	return 0;
}

//串口回显隐码
void UartShowHideTime(void)
{
	char buf[32];
	rtc_register_sync_wait();
	rtc_current_time_get(&rtc_initpara);
	generate_hide_data(rtc_initpara,Vol_Value,buf);
	printf("%s\r\n        ",buf);
}
