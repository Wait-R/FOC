/*
*********************************************************************************************************
*
*	模块名称 : 系统保护模块
*	文件名称 : protect.h
*	版    本 : V1.0
*	说    明 : 电机驱动器系统级保护接口定义。
*	         保护逻辑与硬件无关，阈值通过 UsrConfig 配置即可跨平台移植。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-20  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#ifndef __PROTECT_H
#define __PROTECT_H

#include "myfoc.h"

/**
 * @brief         执行系统级电压保护检查，需在 10ms 周期任务中调用
 *
 * @details       检查项目:
 *                - 母线欠压保护: 母线电压 < UsrConfig.protect_under_voltage
 *                - 母线过压保护: 母线电压 > UsrConfig.protect_over_voltage
 *                任一保护触发时，通过 MCT_set_state(M_ERR) 切换到错误状态。
 *                该函数不直接访问任何硬件寄存器，电压值由调用者传入，
 *                可在不同 MCU 平台间直接移植。
 *
 * @param[in]     bus_voltage   当前母线电压值 (V)，由外部 ADC 或其他传感器提供
 *
 * @return        无
 */
void Protect_Check(float bus_voltage);

/**
 * @brief         执行过温保护检查，需在 100ms 周期任务中调用
 *
 * @details       取三路 NTC 温度的最大值，与 UsrConfig.protect_over_temperature 比较。
 *                若最高温度超过阈值，通过 MCT_set_state(M_ERR) 切换到错误状态。
 *                若阈值设为 0 则跳过检查，不依赖任何硬件寄存器，可直接跨平台移植。
 *
 * @param[in]     temps   指向 NTC 温度结构体的指针 (包含 ntc1/ntc2/ntc3 三路温度)
 *
 * @return        无
 */
void Protect_CheckTemp(const NTC_Temperature_t *temps);

/**
 * @brief         获取最后一次保护触发的描述信息
 *
 * @details       在保护触发后，可通过此函数查询具体原因，用于日志输出或故障诊断。
 *
 * @param[in]     无
 *
 * @return        保护原因的字符串描述，若未触发保护则返回 "No Fault"
 */
const char * Protect_GetLastFault(void);

#endif
