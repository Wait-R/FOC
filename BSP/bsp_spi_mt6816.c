/*
*********************************************************************************************************
*
*	模块名称 : MT6816 磁编码器模块
*	文件名称 : bsp_spi_mt6816.c
*	版    本 : V1.0
*	说    明 : 通过 SPI 读取 MT6816 原始角度数据，转换为角度值后输出。
*	         内置奇偶校验 (popcount)，最多重试 3 次。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2024-11-25  astronG   正式发布
*
*	Copyright (C), 2020-2030, astronG
*
*********************************************************************************************************
*/
#include "bsp_spi_mt6816.h"

/** @brief 拉低 MT6816 片选 */
#define MT6816_CS_0() HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
/** @brief 拉高 MT6816 片选 */
#define MT6816_CS_1() HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);

/**
 * @brief         通过 SPI 从 MT6816 磁编码器获取角度数据并转换为角度值 (度)
 *
 * @details       读取 MT6816 原始角度数据 (14 位)，转换为 [0, 360°) 角度值。
 *                内置奇偶校验 (popcount 检查)，最多尝试 3 次读取。
 *                校验失败或通信异常时返回上一次有效角度值。
 *
 * @param[out]    _angle  指向存储角度值 (度) 的浮点数指针，范围 [0, 360)
 *
 * @return        操作状态码
 *                 - 0: 成功读取并校验通过
 *                 - 1: SPI 通信失败或未检测到磁信号
 */
uint8_t bsp_spi_mt6816_get_angle(float *_angle)
{
	uint16_t sample_data;
	float angle = 0.0f;
	static float angle_last = 0;
	uint8_t pc_flag = 0;
	uint8_t no_mag_flag = 0;
	UNUSED(no_mag_flag);
	uint16_t data_t[2] = {0x8300, 0x8400};
	uint16_t data_r[2];
	HAL_StatusTypeDef state = HAL_OK;

	for (uint8_t i = 0; i < 3; i++)
	{
		MT6816_CS_0();
		__NOP();
		state |= HAL_SPI_TransmitReceive(&hspi1, (uint8_t *)&data_t[0], (uint8_t *)&data_r[0], 1, 100);
		MT6816_CS_1();
		__NOP();
		MT6816_CS_0();
		__NOP();
		state |= HAL_SPI_TransmitReceive(&hspi1, (uint8_t *)&data_t[1], (uint8_t *)&data_r[1], 1, 100);
		MT6816_CS_1();
		__NOP();

		if (state != HAL_OK)
		{
			*_angle = angle_last;
			return 1;
		}

		sample_data = ((data_r[0] & 0x00FF) << 8) | (data_r[1] & 0x00FF);

		if (sample_data == 0x0000)
		{
			*_angle = angle_last;
			return 1;
		}

		if (!(__builtin_popcount(sample_data) & 0x01))
		{
			pc_flag = 1;
			break;
		}
	}

	if (pc_flag)
	{
		angle = (float)(sample_data >> 2) * 360.0f / 16384.0f;
		no_mag_flag = (uint8_t)(sample_data & (0x0001 << 1));
		*_angle = angle;
		angle_last = angle;
		return 0;
	}
	else
	{
		*_angle = angle_last;
		return 1;
	}
}
