/*
*********************************************************************************************************
*
*	模块名称 : letter-shell 移植
*	文件名称 : shell_port.c
*	版    本 : V1.0
*	说    明 : 将 letter-shell 移植到 STM32G474 UART3 DMA + 中断。
*	         冷启动时 UART RX 引脚可能产生噪声导致错误标志置位，
*	         初始化时调用 __HAL_UART_CLEAR_OREFLAG 清除后启动 RX IT。
*	修改记录 :
*		版本号  日期         作者       说明
*		V1.0    2025-02-06  astronG   正式发布
*
*	Copyright (C), 2018-2030, astronG
*
*********************************************************************************************************
*/

#include "usart.h"
#include "shell.h"
#include "shell_port.h"
#include "chry_ringbuffer.h"
#include "elog.h"

extern void PrintfLogo(void);

Shell shell;
char shell_tx_buffer[512];
char shell_rx_ch = 0;
uint8_t shell_rx_mempool[512];
__IO uint8_t shell_uart_tx_flag = 0;
chry_ringbuffer_t shell_rx_rb;

/**
 * @brief         shell 写函数实现 (UART3 DMA 发送)
 * @param[in]     data    待发送数据指针
 * @param[in]     len     数据长度
 * @return        实际发送长度
 */
signed short User_Shell_Write(char *data, unsigned short len)
{
	while (shell_uart_tx_flag == 1)
		;
	HAL_UART_Transmit_DMA(&huart3, (uint8_t *)data, len);
	shell_uart_tx_flag = 1;
	return len;
}

/**
 * @brief         shell 读函数实现 (从环形缓冲区读取)
 * @param[out]    data    接收数据缓冲区
 * @param[in]     len     期望读取长度
 * @return        实际读取长度
 */
signed short User_Shell_Read(char *data, unsigned short len)
{
	return chry_ringbuffer_read(&shell_rx_rb, data, len);
}

/**
 * @brief         UART3 接收完成回调，将接收字节写入环形缓冲区
 * @param[in]     huart   UART 句柄
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if (huart->Instance == USART3)
	{
		chry_ringbuffer_write(&shell_rx_rb, &shell_rx_ch, 1);
		HAL_UART_Receive_IT(&huart3, (uint8_t *)&shell_rx_ch, 1);
	}
}

/**
 * @brief         UART3 DMA 发送完成回调
 * @param[in]     huart   UART 句柄
 */
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
	if (huart->Instance == USART3)
	{
		if (huart3.hdmatx != NULL)
		{
			shell_uart_tx_flag = 0;
		}
	}
}

/**
 * @brief         Shell 初始化函数
 *
 * @details       初始化环形缓冲区、注册读写函数、启动 eLog 日志系统、
 *                打印 Logo，并在启动 UART RX 中断前清除上电噪声产生的错误标志。
 *                若跳过清除步骤，冷启动时 UART 可能因 ORE/FE 标志锁死导致
 *                后续 RX IT 无法触发，表现为终端只显示初始化信息但无法输入命令。
 */
void User_Shell_Init(void)
{
	chry_ringbuffer_init(&shell_rx_rb, shell_rx_mempool, 512);

	shell.write = User_Shell_Write;
	shell.read = User_Shell_Read;

	shellInit(&shell, shell_tx_buffer, 512);

	__HAL_UART_CLEAR_OREFLAG(&huart3);
	HAL_UART_Receive_IT(&huart3, (uint8_t *)&shell_rx_ch, 1);

	elog_init();
	elog_set_text_color_enabled(true);

	elog_set_fmt(ELOG_LVL_ASSERT, ELOG_FMT_ALL);
	elog_set_fmt(ELOG_LVL_ERROR, ELOG_FMT_ALL & ~(ELOG_FMT_P_INFO | ELOG_FMT_T_INFO));
	elog_set_fmt(ELOG_LVL_WARN, ELOG_FMT_TIME);
	elog_set_fmt(ELOG_LVL_INFO, ELOG_FMT_TIME);
	elog_set_fmt(ELOG_LVL_DEBUG, ELOG_FMT_ALL & ~(ELOG_FMT_P_INFO | ELOG_FMT_T_INFO));
	elog_set_fmt(ELOG_LVL_VERBOSE, ELOG_FMT_ALL);

	elog_start();

	PrintfLogo();
}
