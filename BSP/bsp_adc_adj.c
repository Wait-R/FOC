/*
*********************************************************************************************************
*
*	模块名称 : 可调电位器模块
*	文件名称 : bsp_adc_adj.c
*	版    本 : V1.0
*	说    明 : ADJ 电位器值映射，将 ADC 读数线性变换到目标范围。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#include "bsp_adc_adj.h"

/**
 * @brief         将输入值从输入范围线性映射到输出范围
 *
 * @details       线性映射公式: output = out_min + (out_max - out_min) * (input - in_min) / (in_max - in_min)
 *                若 in_max == in_min 则直接返回 out_min 防止除零。
 *                输出值会被限制在 [out_min, out_max] 范围内。
 *
 * @param[in]     input   输入值指针 (指向待映射的数据)
 * @param[out]    output  输出值指针 (存储映射结果)
 * @param[in]     in_min  输入范围下界
 * @param[in]     in_max  输入范围上界
 * @param[in]     out_min 输出范围下界
 * @param[in]     out_max 输出范围上界
 *
 * @return        无 (结果直接写入 output 指向的变量)
 */
void map_value(const float *input, float *output,
               float in_min, float in_max,
               float out_min, float out_max)
{
    if (in_max == in_min)
    {
        *output = out_min;
        return;
    }

    *output = out_min + (out_max - out_min) * (*input - in_min) / (in_max - in_min);

    if (*output < out_min)
        *output = out_min;
    if (*output > out_max)
        *output = out_max;
}

/**
 * @brief         获取可调电位器 ADC 值并转换为占空比/控制量输出
 *
 * @details       读取 ADJ 电位器 ADC 值 (0~4095)，映射到 [-1600, 1600] 范围。
 *                正值 = 正向旋转，负值 = 反向旋转。
 *                映射使用 map_value() 实现线性变换和限幅。
 *
 * @param[out]    duty    指向存储转换后控制量的浮点数指针，范围 [-1600, 1600]
 *
 * @return        返回未转换前的原始 ADC 值 (0~4095)
 *                 - 0:    最小输入
 *                 - 4095: 最大输入
 */
uint16_t bsp_adc_adj_getvalue(float *duty,float OutMin,float OutMax)
{
    uint16_t value = 0;
    bsp_adc_Regular_getADJ(&value);
    float temp = value;
    map_value(&temp, duty, 0, 4095, OutMin, OutMax);
    return value;
}
