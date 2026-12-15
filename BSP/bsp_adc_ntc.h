/*
*********************************************************************************************************
*
*	模块名称 : NTC 温度采集模块
*	文件名称 : bsp_adc_ntc.h
*	版    本 : V1.0
*	说    明 : 三路 NTC 热敏电阻温度采集接口。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#ifndef __BSP_ADC_NTC_H
#define __BSP_ADC_NTC_H

/**
 * @brief         三路 NTC 温度数据结构体
 * @note          定义在 #include "bsp.h" 之前，确保 protect.h 等通过 bsp.h 间接包含
 *                此头文件时，该类型已可见。
 */
typedef struct
{
    float ntc1_temp; /**< ADC1 Rank2 温度 (°C), 低侧电路 */
    float ntc2_temp; /**< ADC2 Rank3 温度 (°C), 低侧电路 */
    float ntc3_temp; /**< ADC1 Rank1 温度 (°C), 高侧电路 */
} NTC_Temperature_t;

#include "bsp.h"

/**
 * @brief         周期温度处理函数，需在 100ms 循环中调用
 * @param[in]     无
 * @return        无
 */
void BSP_ADC_NTC_Process(void);

/** @brief 全局温度数据，供外部模块 (保护/日志) 读取 */
extern NTC_Temperature_t g_ntc_temp;

#endif
