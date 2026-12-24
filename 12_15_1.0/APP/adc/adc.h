/*
 * adc.h
 *
 *  Created on: Dec 24, 2026
 *      Author: wzw
 */

#ifndef ADC_ADC_H_
#define ADC_ADC_H_

#include "main.h"

void ADC_Init(void);//ADC初始化
uint16_t ADC1_ReadCh(uint32_t ch);//读取ADC通道采样值
uint16_t ADC_ReadVerfInt(void);//读取参考电压的ADC采样值
uint16_t ADC_ReadTrig(void);//读取触发电平的AC采样值
void ADC_CalVdda(void);//计算真实VDDA

#endif /* ADC_ADC_H_ */
