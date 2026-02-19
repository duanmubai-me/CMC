/************************* 头文件 *************************/
#include "RTC.h"
#include "LED.h"
#include "gd32f4xx_rtc.h"
#include "gd32f4xx_rcu.h" 
#include "gd32f4xx_pmu.h" 
#include "MyRTC.h"
/************************* 全局变量 *************************/
rtc_parameter_struct   rtc_initpara;//全局获取时间的变量
/************************* 本地变量及宏 *************************/
__IO uint32_t prescaler_a = 0, prescaler_s = 0;
uint32_t RTCSRC_FLAG = 0;
/*通过串口设置日历 */
#define RTC_CLOCK_SOURCE_LXTAL		// 配置RTC时钟源
#define BKP_VALUE    0x32F0
void RTC_Init(void)
{	
    /* 启用 PMU 时钟 */
    rcu_periph_clock_enable(RCU_PMU); // 类似 PWR
    /* 启用 RTC 寄存器的访问权限 */
    pmu_backup_write_enable();

    rtc_pre_config();
    //初始化时间及分频
    prescaler_s = 0xFF;//RTC分频系数
    prescaler_a = 0x7F;
    rtc_initpara.factor_asyn = prescaler_a;
    rtc_initpara.factor_syn = prescaler_s;
    rtc_initpara.year = 0x16;//随意
    rtc_initpara.day_of_week = RTC_SATURDAY;
    rtc_initpara.month = RTC_APR;//对应april月份
    rtc_initpara.date = 0x30;
    rtc_initpara.display_format = RTC_24HOUR;
    rtc_initpara.am_pm = RTC_AM;
    rtc_init(&rtc_initpara); 
    rtc_register_sync_wait();//等待时钟同步

    rcu_all_reset_flag_clear();
    rtc_set_time(&current_time);//设置默认时间
    rtc_register_sync_wait();//等待时钟同步
}

//晶振启动及RTC时钟选择
void rtc_pre_config(void)
{
   //直接使用外部晶振
    rcu_osci_on(RCU_LXTAL);
    rcu_osci_stab_wait(RCU_LXTAL);
    rcu_rtc_clock_config(RCU_RTCSRC_LXTAL);

    rcu_periph_clock_enable(RCU_RTC);//使能RTC时钟
    rtc_register_sync_wait();//等待时钟同步
}

