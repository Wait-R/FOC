/*
*********************************************************************************************************
*
*	模块名称 : DWT 精确延时模块
*	文件名称 : dwt.h
*	版    本 : V1.0
*	说    明 : DWT 精确延时与计时接口定义。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#ifndef __DWT_H
#define __DWT_H

#include "main.h"

/** @brief 内核时钟频率 (MHz) */
#define SYS_CLOCK_MHZ 170

void DWT_Init(void);
uint32_t DWT_Get_Cycle(void);
uint32_t DWT_Get_Us(void);
void DWT_Delay_Us(uint32_t us);
uint32_t DWT_Get_Time_Us(uint32_t start_cycle);

#endif
