/************************* 头文件 *************************/
#include "ADC.h"
#include "gd32f4xx_rcu.h"
#include "gd32f4xx_gpio.h"
#include "gd32f4xx_adc.h"
#include "systick.h"
#include "User.h"
/************************* 本地变量 *************************/

/************************* 宏 *************************/

/************************* 全局变量 *************************/
float Vol_Value=0.0f;//设置一个全局变量记录电压
float Last_Vol_Value=0.0f;
/************************* 本地函数 *************************/
static void ADC_port_init(void)//C0,C2
{
	rcu_periph_clock_enable(RCU_GPIOC);   // GPIOC时钟使能
	gpio_mode_set(GPIOC, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, GPIO_PIN_0);   // 配置PC0（通道对应in10) 配置
	
	adc_clock_config(ADC_ADCCK_PCLK2_DIV8);   // 配置ADC逐步逼近时钟
	
}
/************************* 函数接口 *************************/
void ADC_Init(void)
{
	 adc_deinit();    // 复位ADC
	 ADC_port_init();//初始化接口
	 rcu_periph_clock_enable(RCU_ADC0);    // 使能ADC时钟
	 adc_resolution_config(ADC0, ADC_RESOLUTION_8B); // 分辨率
	
	 adc_special_function_config(ADC0, ADC_CONTINUOUS_MODE, ENABLE);    	// 使能连续转换模式
    adc_data_alignment_config(ADC0, ADC_DATAALIGN_RIGHT);   			// 数据右对齐 
    adc_channel_length_config(ADC0, ADC_ROUTINE_CHANNEL, 1);  			// 通道配置，规则组

    adc_routine_channel_config(ADC0, 0, ADC_CHANNEL_10, ADC_SAMPLETIME_56);   // 对规则组进行配置

    adc_external_trigger_source_config(ADC0, ADC_ROUTINE_CHANNEL, ADC_EXTTRIG_INSERTED_T0_CH3);   // ADC 触发配置，利用定时器触发
    adc_external_trigger_config(ADC0, ADC_ROUTINE_CHANNEL, ENABLE);   							  // 启用触发
	
    adc_enable(ADC0);   		// 使能ADC接口
	
    delay_1ms(1);  				// 等待1ms

    adc_calibration_enable(ADC0);    // ADC校准和复位ADC校准
	 
	 adc_software_trigger_enable(ADC0, ADC_ROUTINE_CHANNEL);//软件触发adc转换
}
float ReadADCValue(void)//一个周期调用一次
{
	adc_flag_clear(ADC0,ADC_FLAG_EOC);  				//  清除结束标志
	while(SET != adc_flag_get(ADC0,ADC_FLAG_EOC)){}  	//  获取转换结束标志

	float value = (float)ADC_RDATA(ADC0) * SampleRatio * 3.3f / 4095.0f;
	if(value > SampleLimit) 
	{
		SET_STATE(STATE_OVER_LIMIT);//置超限标志位
	}
	else CLR_STATE(STATE_OVER_LIMIT);//恢复正常标志
	return value;    		// 读取ADC数据并转为电压
}

