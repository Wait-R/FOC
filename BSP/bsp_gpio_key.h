/*
*********************************************************************************************************
*
*	模块名称 : GPIO 按键模块
*	文件名称 : bsp_gpio_key.h
*	版    本 : V1.0
*	说    明 : 四路按键接口及事件标志定义。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#ifndef _BSP_GPIO_KEY_H_
#define _BSP_GPIO_KEY_H_

#include "main.h"

/** @brief 按键数量 */
#define KEY_COUNT 4

/** @brief 按键编号 */
#define SW1 0
#define SW2 1
#define SW3 2
#define SW4 3

/** @brief 按键事件标志位定义 */
#define KEY_HOLD   0x01 /**< 持续按下 */
#define KEY_DOWN   0x02 /**< 按下瞬间 */
#define KEY_UP     0x04 /**< 释放瞬间 */
#define KEY_SINGLE 0x08 /**< 单击 */
#define KEY_DOUBLE 0x10 /**< 双击 */
#define KEY_LONG   0x20 /**< 长按 (1000ms) */
#define KEY_REPEAT 0x40 /**< 连发 (长按后每 100ms) */

/**
 * @brief         检查指定按键是否触发了指定的事件标志
 * @param[in]     n       按键编号 (SW1=0 ~ SW4=3)
 * @param[in]     Flag    事件标志位
 * @return        1: 已触发 / 0: 未触发
 */
uint8_t Key_Check(uint8_t n, uint8_t Flag);

/**
 * @brief         按键状态机扫描函数，需每 1ms 定时调用
 * @param[in]     无
 * @return        无
 */
void Key_Tick(void);

#endif
