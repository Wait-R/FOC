/*
*********************************************************************************************************
*
*	模块名称 : BSP 系统模块
*	文件名称 : bsp.c
*	版    本 : V1.0
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-06-30   Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#include "bsp.h"


/**
 * @brief         硬件初始化，包含 CPU 寄存器设置和外设初始化
 * @note          该函数仅在系统启动时调用一次
 * @param[in]     无
 * @return        无
 */
void bsp_Init(void)
{

}

/**
 * @brief         每 1000ms 执行一次的系统任务
 * @param[in]     无
 * @return        无
 */
void bsp_RunPer1000ms(void)
{

}

/**
 * @brief         每 100ms 执行一次的系统任务
 * @param[in]     无
 * @return        无
 */
void bsp_RunPer100ms(void)
{

}

/**
 * @brief         每 10ms 执行一次的系统任务
 * @note          按键扫描 Key_Tick() 挂在这里，调用周期必须与
 *                bsp_gpio_key.c 中的 KEY_TICK_MS 保持一致。
 *                若要改周期，两处必须同时改，否则按键的所有时间参数会整体偏移。
 * @param[in]     无
 * @return        无
 */
void bsp_RunPer10ms(void)
{
	Key_Tick();
}

/**
 * @brief         主循环空闲时执行的函数 不可执行耗时函数
 * @param[in]     无
 * @return        无
 */
void bsp_Idle(void)
{
}


