/*
*********************************************************************************************************
*
*	模块名称 : ADC 规则组 DMA 采样模块
*	文件名称 : bsp_adc.h
*	版    本 : V1.0
*	说    明 : 双 ADC 规则组采样接口声明。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#ifndef __BSP_ADC_H
#define __BSP_ADC_H

#include "bsp.h"

/**
 * @brief         ADC 校准 + DMA 初始化
 *
 * @details       对 ADC1 和 ADC2 执行自校准，启动双 ADC 的 DMA 连续采样。
 *                ADC1 扫描: NTC3(Rank1), NTC1(Rank2)
 *                ADC2 扫描: ADJ_POT(Rank1), VBUS(Rank2), NTC2(Rank3)
 *                每路采样 50 次后取平均值输出。
 *
 * @param[in]     无
 * @return        无
 */
void bsp_adc_Regular_Init(void);

/**
 * @brief         获取 NTC1 的 ADC 采样平均值 (ADC1 Rank2, 50 次平均)
 * @param[out]    Value   指向存储平均值的指针，范围 [0, 4095]
 * @return        无
 */
void bsp_adc_Regular_getNTC1(uint16_t* Value);

/**
 * @brief         获取 NTC3 的 ADC 采样平均值 (ADC1 Rank1, 50 次平均)
 * @param[out]    Value   指向存储平均值的指针，范围 [0, 4095]
 * @return        无
 */
void bsp_adc_Regular_getNTC3(uint16_t* Value);

/**
 * @brief         获取 ADJ 电位器的 ADC 采样平均值 (ADC2 Rank1, 50 次平均)
 * @param[out]    Value   指向存储平均值的指针，范围 [0, 4095]
 * @return        无
 */
void bsp_adc_Regular_getADJ(uint16_t* Value);

/**
 * @brief         获取 VBUS 母线电压的 ADC 采样平均值 (ADC2 Rank2, 50 次平均)
 * @param[out]    Value   指向存储平均值的指针，范围 [0, 4095]
 * @return        无
 */
void bsp_adc_Regular_getVBUS(uint16_t* Value);

/**
 * @brief         获取 NTC2 的 ADC 采样平均值 (ADC2 Rank3, 50 次平均)
 * @param[out]    Value   指向存储平均值的指针，范围 [0, 4095]
 * @return        无
 */
void bsp_adc_Regular_getNTC2(uint16_t* Value);

#endif
