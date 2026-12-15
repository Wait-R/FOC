/*
*********************************************************************************************************
*
*	模块名称 : VOFA+ 调试数据发送模块
*	文件名称 : vofa_puls.c
*	版    本 : V1.0
*	说    明 : 通过 USB CDC 发送调试数据至 VOFA+ 上位机，支持 FireWater 协议。
*	         20 通道浮点数据 + 4 字节尾帧 (0x00 0x00 0x80 0x7F)。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#include "vofa_puls.h"

/** @brief VOFA+ 发送句柄实例，尾帧固定为 FireWater 协议尾帧 */
VOFA_Send_Handle_t VOFA_Handle = {
    .tail = {0x00, 0x00, 0x80, 0x7f},
};

/**
 * @brief         调试数据发送任务，通过 USB CDC 将数据发送至 VOFA+ 上位机
 *
 * @details       将 VOFA_Handle 结构体 (20 通道浮点数据 + 4 字节尾帧)
 *                通过 USB CDC 发送至上位机，用于 VOFA+ 软件实时波形显示。
 *                用户需在调用前将待观测变量赋值到 VOFA_Handle.fdata[] 对应通道。
 *
 * @param[in]     无
 *
 * @return        无
 */
void Debug_Task(void)
{
	CDC_Transmit_FS((uint8_t *)&VOFA_Handle, sizeof(VOFA_Handle));
}
