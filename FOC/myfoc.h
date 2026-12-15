/*
*********************************************************************************************************
*
*	模块名称 : FOC 主控模块
*	文件名称 : myfoc.h
*	版    本 : V1.0
*	说    明 : FOC 电机控制系统的顶层头文件，统一包含所有子模块头文件。
*	         每个 FOC 子模块 .c 文件只需 #include "myfoc.h" 即可。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#ifndef __MYFOC_H
#define __MYFOC_H

#include "bsp.h"

#include "motor_config.h"
#include "pwm_curr.h"
#include "pid.h"
#include "utils.h"
#include "mc_fsm.h"
#include "foc.h"
#include "protect.h"
#include "encoder.h"
#include "calibration.h"

/**
 * @brief         FOC 电机控制系统初始化，加载默认配置并初始化各子模块
 * @param[in]     无
 * @return        无
 */
void MyFoc_init(void);

#endif
