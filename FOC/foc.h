/*
*********************************************************************************************************
*
*	模块名称 : FOC 核心数据结构模块
*	文件名称 : foc.h
*	版    本 : V1.0
*	说    明 : 定义 FOC 算法全局状态结构体 tFOC，包含所有实时变量和目标值。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#ifndef __FOC_H
#define __FOC_H

#include "myfoc.h"
#include "pid.h"

/**
 * @brief         FOC 算法全局状态结构体
 *
 * @details       存储 FOC 控制算法运行时的所有实时参数和状态信息:
 *                - 母线电压及滤波值
 *                - 三相电流 / dq 轴电流及滤波值
 *                - 母线电流 / 功率及滤波值
 *                - 目标 dq 轴电流 / 目标速度 / 目标位置
 *                - 实际速度及滤波值 / 实际位置
 *                - is_armed: PWM 输出使能标志
 */
typedef struct sFOC
{
    /** @brief PWM 输出使能标志，TRUE 时允许输出 PWM */
    uint8_t is_armed;

    /** @brief 直流母线电压原始值 + 低通滤波值 */
    float v_bus, v_bus_filt;

    /** @brief 三相电流原始采样值 (A) */
    abc_t i_abc;

    /** @brief dq 轴电流及其滤波值*/
    qd_t i_qd, i_qd_filt;

    /** @brief 三相输出电压参考值 (SVPWM 输入) */
    abc_t u_abc;

    /** @brief d 轴 / q 轴目标电流 (A)  实际设置的d 轴 / q 轴电流 (A)*/
    qd_t target_i_qd, Uqd_set;

    /** @brief 目标速度 和 实际速度 / 速度滤波值 */
    float target_velocity, velocity, velocity_filt;

    /** @brief 目标位置  实际位置 电角度 */
    float target_position, position, elec_position;

    // PID controllers
    pid_t pid_i_d, pid_i_q;
    pid_t pid_velocity;
    pid_t pid_position;
} tFOC;

/** @brief FOC 全局状态结构体实例，定义在 foc.c */
extern volatile tFOC Foc;

void FOC_init(void);

void FOC_voltage(qd_t *Uqd_set, float phase);

#endif
