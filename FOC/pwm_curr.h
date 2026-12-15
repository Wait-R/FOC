/*
*********************************************************************************************************
*
*	模块名称 : PWM 电流采样模块
*	文件名称 : pwm_curr.h
*	版    本 : V1.0
*	说    明 : 三相电流采样宏定义与接口函数声明。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#ifndef __PWM_CURR_H
#define __PWM_CURR_H

#include "myfoc.h"

extern volatile uint16_t phase_a_adc_offset; /* A 相 ADC 偏移校准值 */
extern volatile uint16_t phase_b_adc_offset; /* B 相 ADC 偏移校准值 */
extern volatile uint16_t phase_c_adc_offset; /* C 相 ADC 偏移校准值 */

#define HALF_PWM_PERIOD_CYCLES ((float)(htim1.Instance->ARR))

/* 母线电压 */
#define BUS_VOLTAGE (32.0f)
/* 电压到PWM占空比转换系数，计算公式：(HALF_PWM_PERIOD_CYCLES / 母线电压) */
#define VOLTAGE_FACTOR_TO_PWM_DUTY ((float)(HALF_PWM_PERIOD_CYCLES / BUS_VOLTAGE))
/*采样电阻阻值 (欧姆)，用于电流换算 */
#define SHUNT_RESISTENCE (0.002f)
/**
 * @brief ADC 原始值到实际电流 (A) 的转换系数
 * @note  计算公式: I_SCALE = (3.3V / 4095) / SHUNT_RESISTENCE / 运放增益
 *        运放增益 20 倍，3.3V 参考电压，12 位 ADC
 */
#define I_SCALE ((float)((3.3f / 4095.0f) / SHUNT_RESISTENCE / 20.0f))

/**
 * @brief         PWM 电流采样初始化
 * @param[in]     无
 * @return        无
 */
void PWM_Cur_Init(void);

/**
 * @brief         读取 A 相电流 (校准后，单位: A)
 * @param[in]     无
 * @return        A 相实际电流值
 */
inline float read_iphase_a(void)
{
    return (float)(((int32_t)hadc1.Instance->JDR1 - phase_a_adc_offset) * I_SCALE);
}

/**
 * @brief         读取 B 相电流 (校准后，单位: A)
 * @param[in]     无
 * @return        B 相实际电流值
 */
inline float read_iphase_b(void)
{
    return (float)(((int32_t)hadc1.Instance->JDR2 - phase_b_adc_offset) * I_SCALE);
}

/**
 * @brief         读取 C 相电流 (校准后，单位: A)
 * @param[in]     无
 * @return        C 相实际电流值
 */
inline float read_iphase_c(void)
{
    return (float)(((int32_t)hadc1.Instance->JDR3 - phase_c_adc_offset) * I_SCALE);
}

static inline void set_a_voltage(float voltage)
{
    htim1.Instance->CCR1 = (voltage * VOLTAGE_FACTOR_TO_PWM_DUTY) + (HALF_PWM_PERIOD_CYCLES / 2);
}

static inline void set_b_voltage(float voltage)
{
    htim1.Instance->CCR2 = (voltage * VOLTAGE_FACTOR_TO_PWM_DUTY) + (HALF_PWM_PERIOD_CYCLES / 2);
}

static inline void set_c_voltage(float voltage)
{
    htim1.Instance->CCR3 = (voltage * VOLTAGE_FACTOR_TO_PWM_DUTY) + (HALF_PWM_PERIOD_CYCLES / 2);
}

/**
 * @brief         开启六路 PWM 输出 (CH1/CH2/CH3 + N 通道)
 *
 * @details       先设置三相占空比为 50% 再开启输出，防止瞬间满占空比冲击。
 *                通常在进入 RUN 状态时由 enter_state() 调用。
 *
 * @param[in]     无
 *
 * @return        无
 */
void PWM_SwitchOnPWM(void);

/**
 * @brief         关闭六路 PWM 输出 (CH1/CH2/CH3 + N 通道)
 *
 * @details       关闭所有上下管 PWM，电机自由滑行。
 *                通常在进入 M_ERR 状态时由 enter_state() 调用。
 *
 * @param[in]     无
 *
 * @return        无
 */
void PWM_SwitchOffPWM(void);

/**
 * @brief         打开低侧三路 PWM，CCR 设为 0 实现下管全通制动
 *
 * @details       三相 CCR 设为 0 → 上管全断、下管全通，电机绕组短路制动。
 *                用于 FOC 校准阶段在 50% 占空比下不输出电压但需要下管导通采集电流。
 *
 * @param[in]     无
 *
 * @return        无
 */
void PWM_TurnOnLowSides(void);

#endif
