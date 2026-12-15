/*
*********************************************************************************************************
*
*	模块名称 : ADC 规则组 DMA 采样模块
*	文件名称 : bsp_adc.c
*	版    本 : V1.0
*	说    明 : 双 ADC (ADC1 + ADC2) 规则组 DMA 连续采样。
*	         ADC1 扫描 NTC3(Rank1) + NTC1(Rank2)，每路 50 次平均。
*	         ADC2 扫描 ADJ_POT(Rank1) + VBUS(Rank2) + NTC2(Rank3)，每路 50 次平均。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#include "bsp_adc.h"

/**********************************************
 * PC5  - ADC2IN11 - 分压电阻 - Rank2 - VBUS
 * PB1  - ADC1IN12 - 分压电阻 - Rank2 - NTC1
 * PB2  - ADC2IN12 - 分压电阻 - Rank3 - NTC2
 * PB12 - ADC1IN11 - 分压电阻 - Rank1 - NTC3
 * PA6  - ADC2IN3  - 分压电阻 - Rank1 - ADJ_POT
 ***********************************************/

/** @brief ADC1 通道数 (2 路 x 50 次过采样) */
#define ADC1_CHANNEL_NUM (2 * 50)
/** @brief ADC2 通道数 (3 路 x 50 次过采样) */
#define ADC2_CHANNEL_NUM (3 * 50)
#define ADC1_BUFFER_SIZE ADC1_CHANNEL_NUM
#define ADC2_BUFFER_SIZE ADC2_CHANNEL_NUM

/** @brief HAL 使用 32 位存储 ADC 数据 (12 位 ADC 分辨率) */
uint32_t g_adc1_dma_buf[ADC1_BUFFER_SIZE];
uint32_t g_adc2_dma_buf[ADC2_BUFFER_SIZE];

/**
 * @brief         ADC 校准 + DMA 初始化
 *
 * @details       对 ADC1 和 ADC2 执行自校准后启动双 ADC 的 DMA 连续采样。
 *                ADC1 扫描: NTC3(Rank1, IN11), NTC1(Rank2, IN12)
 *                ADC2 扫描: ADJ_POT(Rank1, IN3), VBUS(Rank2, IN11), NTC2(Rank3, IN12)
 *                每路采样 50 次后取平均值输出。
 *
 * @param[in]     无
 *
 * @return        无
 */
void bsp_adc_Regular_Init(void)
{
	HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);
	HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED);

	HAL_ADC_Start_DMA(&hadc1, (uint32_t *)g_adc1_dma_buf, ADC1_CHANNEL_NUM);
	HAL_ADC_Start_DMA(&hadc2, (uint32_t *)g_adc2_dma_buf, ADC2_CHANNEL_NUM);
}

/**
 * @brief         获取 NTC1 的 ADC 采样平均值 (ADC1 Rank2, 50 次平均)
 *
 * @details       从 DMA 缓冲区奇数索引位 (Rank2) 提取 50 次采样，计算平均值。
 *                NTC1 位于低侧分压电路 (NTC 对地)。
 *
 * @param[out]    Value   指向存储平均值的指针，范围 [0, 4095]
 *
 * @return        无
 */
void bsp_adc_Regular_getNTC1(uint16_t *Value)
{
	uint32_t sum = 0;
	for (uint8_t i = 1; i < ADC1_BUFFER_SIZE; i += 2)
	{
		sum += g_adc1_dma_buf[i];
	}
	*Value = sum / (float)(ADC1_BUFFER_SIZE / 2.0f);
}

/**
 * @brief         获取 NTC3 的 ADC 采样平均值 (ADC1 Rank1, 50 次平均)
 *
 * @details       从 DMA 缓冲区偶数索引位 (Rank1) 提取 50 次采样，计算平均值。
 *                NTC3 位于高侧分压电路 (NTC 接电源)。
 *
 * @param[out]    Value   指向存储平均值的指针，范围 [0, 4095]
 *
 * @return        无
 */
void bsp_adc_Regular_getNTC3(uint16_t *Value)
{
	uint32_t sum = 0;
	for (uint8_t i = 0; i < ADC1_BUFFER_SIZE; i += 2)
	{
		sum += g_adc1_dma_buf[i];
	}
	*Value = sum / (float)(ADC1_BUFFER_SIZE / 2.0f);
}

/**
 * @brief         获取 ADJ 电位器的 ADC 采样平均值 (ADC2 Rank1, 50 次平均)
 *
 * @details       从 DMA 缓冲区第 0 个索引 (Rank1, 3 通道轮转) 提取 50 次采样。
 *                用于可调电位器输入。
 *
 * @param[out]    Value   指向存储平均值的指针，范围 [0, 4095]
 *
 * @return        无
 */
void bsp_adc_Regular_getADJ(uint16_t *Value)
{
	uint32_t sum = 0;
	for (uint8_t i = 0; i < ADC2_BUFFER_SIZE; i += 3)
	{
		sum += g_adc2_dma_buf[i];
	}
	*Value = sum / (float)(ADC2_BUFFER_SIZE / 3.0f);
}

/**
 * @brief         获取 VBUS 母线电压的 ADC 采样平均值 (ADC2 Rank2, 50 次平均)
 *
 * @details       从 DMA 缓冲区第 1 个索引 (Rank2, 3 通道轮转) 提取 50 次采样。
 *                用于母线电压监测和过/欠压保护。
 *
 * @param[out]    Value   指向存储平均值的指针，范围 [0, 4095]
 *
 * @return        无
 */
void bsp_adc_Regular_getVBUS(uint16_t *Value)
{
	uint32_t sum = 0;
	for (uint8_t i = 1; i < ADC2_BUFFER_SIZE; i += 3)
	{
		sum += g_adc2_dma_buf[i];
	}
	*Value = sum / (float)(ADC2_BUFFER_SIZE / 3.0f);
}

/**
 * @brief         获取 NTC2 的 ADC 采样平均值 (ADC2 Rank3, 50 次平均)
 *
 * @details       从 DMA 缓冲区第 2 个索引 (Rank3, 3 通道轮转) 提取 50 次采样。
 *                NTC2 位于低侧分压电路 (NTC 对地)。
 *
 * @param[out]    Value   指向存储平均值的指针，范围 [0, 4095]
 *
 * @return        无
 */
void bsp_adc_Regular_getNTC2(uint16_t *Value)
{
	uint32_t sum = 0;
	for (uint8_t i = 2; i < ADC2_BUFFER_SIZE; i += 3)
	{
		sum += g_adc2_dma_buf[i];
	}
	*Value = sum / (float)(ADC2_BUFFER_SIZE / 3.0f);
}
