/*
*********************************************************************************************************
*
*	模块名称 : VOFA+ 调试数据发送模块
*	文件名称 : vofa_puls.h
*	版    本 : V1.0
*	说    明 : VOFA+ FireWater 协议接口定义。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#ifndef __VOFA_PULS_H
#define __VOFA_PULS_H

#include "bsp.h"

/** @brief VOFA+ 发送通道数量 */
#define VOFA_CH_COUNT 20

/** @brief VOFA+ 接收通道数量 */
#define VOFA_RECV_CH_COUNT 4

/**
 * @brief         VOFA+ FireWater 协议发送结构体
 * @note          20 通道 float + 4 字节尾帧 0x00 0x00 0x80 0x7F
 */
typedef struct
{
    __IO float fdata[VOFA_CH_COUNT];
    __IO const unsigned char tail[4];
} VOFA_Send_Handle_t;

/**
 * @brief         VOFA+ 接收数据结构体
 */
typedef struct
{
    float fdata[VOFA_RECV_CH_COUNT];
} VOFA_Recv_Handle_t;

/** @brief 发送句柄全局实例 */
extern VOFA_Send_Handle_t VOFA_Handle;

/**
 * @brief         调试数据发送任务
 * @param[in]     无
 * @return        无
 */
void Debug_Task(void);

#endif
