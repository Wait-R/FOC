/*
*********************************************************************************************************
*
*	模块名称 : 电机控制状态机模块
*	文件名称 : mc_fsm.h
*	版    本 : V1.0
*	说    明 : 定义电机控制有限状态机的状态枚举和对外接口函数。
*	         状态流转: BOOT_UP → IDLE → RUN, 故障时 → M_ERR。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#ifndef __MC_FSM_H
#define __MC_FSM_H

#include "myfoc.h"

/**
 * @brief         电机控制状态枚举
 *
 * @details       状态机按以下顺序切换:
 *                BOOT_UP → (校准完成) → RUN
 *                BOOT_UP → (校准失败) → M_ERR
 *                RUN    → (故障触发) → M_ERR
 *                M_ERR  → (故障清除) → IDLE
 */
typedef enum eFSMState
{
    BOOT_UP = 0, /**< 上电自检 / 校准，上电默认状态 */
    IDLE = 1,    /**< 空闲，等待指令 */
    RUN = 2,     /**< 正常运行，FOC 闭环控制 */
    M_ERR = 3    /**< 错误 / 停机保护 */
} tFSMState;

/**
 * @brief         状态机初始化，设置初始状态为 BOOT_UP
 * @param[in]     无
 * @return        无
 */
void MCT_init(void);

/**
 * @brief         获取状态机当前状态
 * @param[in]     无
 * @return        当前状态枚举值
 */
tFSMState MCT_get_state(void);

/**
 * @brief         设置状态机目标状态 (请求状态切换)
 * @param[in]     state   目标状态枚举值
 * @return        0: 成功 / -1: 失败
 */
int MCT_set_state(tFSMState state);

/**
 * @brief         状态机高频任务，需在电流环循环中周期性调用
 * @param[in]     无
 * @return        无
 */
void MCT_high_frequency_task(void);

#endif
