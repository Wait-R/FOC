/*
*********************************************************************************************************
*
*	模块名称 : DWT 精确延时模块
*	文件名称 : dwt.c
*	版    本 : V1.0
*	说    明 : 基于 Cortex-M4 DWT (Data Watchpoint and Trace) 单元的精确延时和计时。
*	         170MHz 主频下约 25.26 秒溢出，函数已自动处理 32 位计数器回绕。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#include "dwt.h"

/**
 * @brief         DWT 初始化，使能 32 位周期计数器
 * @note          需在系统初始化阶段调用一次 (main 函数头部)
 * @param[in]     无
 * @return        无
 */
void DWT_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

/**
 * @brief         获取当前 DWT 计数器的周期计数值
 * @note          32 位计数器，170MHz 下约 25.26 秒溢出一次
 * @param[in]     无
 * @return        当前周期计数值 (单位: 内核时钟周期)
 */
uint32_t DWT_Get_Cycle(void)
{
    return DWT->CYCCNT;
}

/**
 * @brief         获取从 DWT 初始化到当前的累计时间 (微秒 us)
 * @note          无溢出处理，适合 < 25s @170MHz 的场景
 * @param[in]     无
 * @return        累计微秒数
 */
uint32_t DWT_Get_Us(void)
{
    return DWT->CYCCNT / SYS_CLOCK_MHZ;
}

/**
 * @brief         DWT 精确延时 (微秒级)
 * @note          忙等延时 (不关中断)，适合短延时 (<10ms)
 * @param[in]     us   要延时的微秒数
 * @return        无
 */
void DWT_Delay_Us(uint32_t us)
{
    uint32_t start_cycle = DWT->CYCCNT;
    uint32_t delay_cycle = (uint32_t)us * SYS_CLOCK_MHZ;

    while ((DWT->CYCCNT - start_cycle) < delay_cycle);
}

/**
 * @brief         计算从 start_cycle 时刻到当前的时间差 (微秒)，自动处理 32 位回绕
 * @note          适合测量函数执行时间，起始时刻通过 DWT_Get_Cycle() 获取
 * @param[in]     start_cycle   起始时刻的计数值
 * @return        时间差 (微秒 us)
 */
uint32_t DWT_Get_Time_Us(uint32_t start_cycle)
{
    uint32_t current_cycle = DWT->CYCCNT;
    uint32_t cycle_diff;

    if (current_cycle >= start_cycle)
        cycle_diff = current_cycle - start_cycle;
    else
        cycle_diff = (0xFFFFFFFF - start_cycle) + current_cycle + 1;

    return cycle_diff / SYS_CLOCK_MHZ;
}
