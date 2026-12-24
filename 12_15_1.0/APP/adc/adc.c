/*
 * adc.c
 *
 *  Created on: Dec 24, 2026
 *      Author: wzw
 */

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "adc.h"
#include "uart_debug.h"

//电压值分三类， 一种xxx_raw（ADC读的原始采样值），一种xxx_volt_adc（ADC采样原始值对应的电压）,
//				一种xxx_volt_real(换算移位放大后的真实原始电压)
volatile float vdda_volt_real=3.3f;//全局变量，VDDA实际模拟电源电压值，读写加临界区

#define VREFINT_NOMINAL_V  1.2f

static uint16_t s_vrefint_raw = 0;//参考电压采样值

extern ADC_HandleTypeDef hadc1;

/*
 * @brief	ADC初始化
 *
 *
 */
void ADC_Init(void)
{
	//#1.先更新模拟电源的真实值vdda
	ADC_CalVdda();

	//#1.1测试
	Uart_Printf("VDDA=%.3fV RAW=%u\r\n",
	            vdda_volt_real, (unsigned)s_vrefint_raw);
	uint16_t trig=ADC_ReadTrig();
	Uart_Printf("TRIG=%.3fV RAW=%u\r\n",
		            trig*vdda_volt_real/4095, (unsigned)trig);




}

/*
 * @brief	计算VDDA实际值
 * @detail	根据参考电压反推ADC电源电压实际值
 * @return	无返回值，直接加临界区更新全局变量vdda_volt_real
 */
void ADC_CalVdda(void)
{
	(void)ADC_ReadVerfInt();              /* 丢弃首次采样，等 VREFINT 稳定 */
	uint16_t verf_raw=ADC_ReadVerfInt();
	s_vrefint_raw=verf_raw;
	if(verf_raw!=0xFFFF && verf_raw!=0)
	{
		taskENTER_CRITICAL();
		vdda_volt_real=4095.0f*VREFINT_NOMINAL_V/verf_raw;
		taskEXIT_CRITICAL();
	}
}



/*
 * @brief	编写ADC1的读通道原始值函数接口
 * @param	通道序号:
 *			ADC_CHANNEL_0	(PA0，把模拟触发电平转换为原始采样值)
 * 			ADC_CHANNEL_17	(ADC内部采样基准，1.2V，依次反推实际模拟电源电压VDDA)
 * @return	转换失败，返回0xFFFF,成功返回16位原始采样值
 */
uint16_t ADC1_ReadCh(uint32_t ch)
{
	ADC_ChannelConfTypeDef sConfig={0};
	sConfig.Channel=ch;
	sConfig.Rank=ADC_REGULAR_RANK_1;
	sConfig.SamplingTime=ADC_SAMPLETIME_239CYCLES_5;
	if(HAL_ADC_ConfigChannel(&hadc1, &sConfig)!=HAL_OK)//若配置失败，返回0xFFFF
	{
		return 0xFFFF;
	}
	HAL_ADC_Start(&hadc1);
	if(HAL_ADC_PollForConversion(&hadc1, 10)!=HAL_OK)//若超时转换失败，返回0xFFFF
	{
		HAL_ADC_Stop(&hadc1);
		return 0xFFFF;
	}
	uint16_t val=HAL_ADC_GetValue(&hadc1);
	HAL_ADC_Stop(&hadc1);
	return val;
}

/*
 * @brief	读ADC内部基准电压verfint的原始采样值
 * @channel	ADC_CHANNEL_17
 * @return 	读取失败，返回0xFFFF,成功，返回ADC内部基准原始采样值
 */
uint16_t ADC_ReadVerfInt(void)
{
	uint16_t val_verf=ADC1_ReadCh(ADC_CHANNEL_17);
	if(val_verf==0xFFFF)
	{
		return 0xFFFF;//读取失败
	}
	return val_verf;
}

/*
 * @brief	读PA0引脚的触发电平模拟电压的原始采样值
 * @channel	ADC_CHANNEL_0
 * @return 	读取失败，返回0xFFFF,成功，返回触发电平原始采样值
 */
uint16_t ADC_ReadTrig(void)
{
	uint16_t val_trig=ADC1_ReadCh(ADC_CHANNEL_0);
	if(val_trig==0xFFFF)
	{
		return 0xFFFF;//读取失败
	}
	return val_trig;
}











