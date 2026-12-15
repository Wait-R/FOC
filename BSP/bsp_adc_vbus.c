/*
*********************************************************************************************************
*
*	模块名称 : 母线电压采样模块
*	文件名称 : bsp_adc_vbus.c
*	版    本 : V1.0
*	说    明 : 母线电压 VBUS ADC 采样与电压换算。
*	         分压比 16:1，3.3V 参考电压，12 位 ADC。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#include "bsp_adc_vbus.h"

/**
 * @brief         初始化获取母线电压 (VBUS)
 *
 * @details       上电稳定后对 VBUS 进行 1000 次 ADC 采样取平均，转换为实际电压值。
 *                采样间隔 1ms，总计耗时约 1 秒。
 *                换算公式: vbus = avg_adc / 4095 * 16 * 3.3
 *
 * @param[out]    vbus    指向存储母线电压值 (V) 的浮点数指针
 *
 * @return        返回 1000 次 ADC 采样的原始平均值，范围 [0, 4095]
 */
uint16_t bsp_adc_getVBUS_init(float *vbus)
{
	HAL_Delay(1000);

	uint16_t adc_value = 0;
	uint64_t sum = 0;

	for (uint16_t i = 0; i < 1000; i++)
	{
		bsp_adc_Regular_getVBUS(&adc_value);
		sum += adc_value;
		HAL_Delay(1);
	}

	*vbus = sum / 1000.0f / 4095.0f * 16 * 3.3f;
	return sum / 1000.0f;
}

/**
 * @brief         获取母线电压 (VBUS) — 实时快速版本
 *
 * @details       单次读取 VBUS ADC 通道值，使用标定公式转换为实际电压。
 *                标定公式: vbus = adc_value / 4095 * 52.8179 - 0.2370
 *                适用于 10ms 周期的欠/过压保护检测。
 *
 * @param[out]    vbus    指向存储母线电压值 (V) 的浮点数指针
 *
 * @return        返回当前 ADC 原始采样值，范围 [0, 4095]
 */
uint16_t bsp_adc_getVBUS(float *vbus)
{
	uint16_t adc_value = 0;
	bsp_adc_Regular_getVBUS(&adc_value);
	*vbus = adc_value / 4095.0f * 52.8179f - 0.2370f;
	return adc_value;
}
