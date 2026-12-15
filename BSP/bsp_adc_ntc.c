/*
*********************************************************************************************************
*
*	模块名称 : NTC 温度采集模块
*	文件名称 : bsp_adc_ntc.c
*	版    本 : V1.0
*	说    明 : 三路 NTC 热敏电阻温度采集与低通滤波。
*	         NTC1/NTC2 低侧分压 (NTC 对地)，NTC3 高侧分压 (NTC 接电源)。
*	         使用 NCP18XH103F03RB (R0=10k, B=3380K)。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#include "bsp_adc_ntc.h"
#include <math.h>

/** @brief 12 位 ADC 满量程值 */
#define ADC_MAX 4095.0f
/** @brief 固定分压电阻 10k (NTC1/NTC2/NTC3 均为 10k) */
#define R_FIXED 10000.0f

/** @brief NTC 参数 (NCP18XH103F03RB): 25°C 时电阻值 */
#define R0 10000.0f
/** @brief NTC 参数: 25°C 对应的开尔文温度 */
#define T0 298.15f
/** @brief NTC 参数: B 常数 (K) */
#define B_VALUE 3380.0f

/** @brief 一阶低通滤波系数 (0~1, 越小越平滑, 响应越慢) */
#define LPF_ALPHA 0.1f

NTC_Temperature_t g_ntc_temp;
static float g_ntc1_last = 25.0f;
static float g_ntc2_last = 25.0f;
static float g_ntc3_last = 25.0f;

/**
 * @brief         将 ADC 值转换为 NTC 电阻值 (低侧电路: NTC 对地)
 * @param[in]     adc_val   ADC 原始值 (0~4095)
 * @return        NTC 电阻值 (欧姆)，断路返回 INFINITY，短路返回 0
 */
float adc_to_ntc_resistance_lowside(uint16_t adc_val)
{
    if (adc_val == 0)
        return INFINITY;
    if (adc_val >= ADC_MAX)
        return 0.0f;

    float ratio = (float)adc_val / ADC_MAX;
    return R_FIXED * ratio / (1.0f - ratio);
}

/**
 * @brief         将 ADC 值转换为 NTC 电阻值 (高侧电路: NTC 接电源)
 * @param[in]     adc_val   ADC 原始值 (0~4095)
 * @return        NTC 电阻值 (欧姆)，断路返回 INFINITY，短路返回 0
 */
float adc_to_ntc_resistance_highside(uint16_t adc_val)
{
    if (adc_val == 0)
        return INFINITY;
    if (adc_val >= ADC_MAX)
        return 0.0f;

    float ratio = (float)adc_val / ADC_MAX;
    return R_FIXED * (1.0f - ratio) / ratio;
}

/**
 * @brief         根据 NTC 电阻值计算温度 (摄氏度)
 * @param[in]     r_ntc   NTC 电阻值 (欧姆)
 * @return        温度 (°C)，非法输入返回 NAN
 */
float ntc_get_temperature(float r_ntc)
{
    if (r_ntc <= 0.0f || !isfinite(r_ntc))
        return NAN;

    float inv_t = 1.0f / T0 + (1.0f / B_VALUE) * logf(r_ntc / R0);
    float t_kelvin = 1.0f / inv_t;
    return t_kelvin - 273.15f;
}

/**
 * @brief         便捷函数: ADC 值直接转温度 (低侧电路)
 * @param[in]     adc_val   ADC 原始值
 * @return        温度 (°C)
 */
float adc_to_temperature_lowside(uint16_t adc_val)
{
    float r_ntc = adc_to_ntc_resistance_lowside(adc_val);
    return ntc_get_temperature(r_ntc);
}

/**
 * @brief         便捷函数: ADC 值直接转温度 (高侧电路)
 * @param[in]     adc_val   ADC 原始值
 * @return        温度 (°C)
 */
float adc_to_temperature_highside(uint16_t adc_val)
{
    float r_ntc = adc_to_ntc_resistance_highside(adc_val);
    return ntc_get_temperature(r_ntc);
}

/**
 * @brief         周期处理函数，需在 100ms 循环中调用
 *
 * @details       读取三路 NTC 通道的 ADC 值，转换为温度后经一阶低通滤波，
 *                结果存入 g_ntc_temp 全局结构体。
 *                NTC3: 高侧电路 / NTC1: 低侧电路 / NTC2: 低侧电路
 *
 * @param[in]     无
 *
 * @return        无
 */
void BSP_ADC_NTC_Process(void)
{
    uint16_t adc_val;
    float raw_temp;

    bsp_adc_Regular_getNTC3(&adc_val);
    raw_temp = adc_to_temperature_highside(adc_val);
    g_ntc_temp.ntc3_temp = LPF_ALPHA * raw_temp + (1.0f - LPF_ALPHA) * g_ntc3_last;
    g_ntc3_last = g_ntc_temp.ntc3_temp;

    bsp_adc_Regular_getNTC1(&adc_val);
    raw_temp = adc_to_temperature_lowside(adc_val);
    g_ntc_temp.ntc1_temp = LPF_ALPHA * raw_temp + (1.0f - LPF_ALPHA) * g_ntc1_last;
    g_ntc1_last = g_ntc_temp.ntc1_temp;

    bsp_adc_Regular_getNTC2(&adc_val);
    raw_temp = adc_to_temperature_lowside(adc_val);
    g_ntc_temp.ntc2_temp = LPF_ALPHA * raw_temp + (1.0f - LPF_ALPHA) * g_ntc2_last;
    g_ntc2_last = g_ntc_temp.ntc2_temp;
}
