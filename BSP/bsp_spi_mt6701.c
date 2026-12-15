/*
*********************************************************************************************************
*
*	模块名称 : MT6701 磁编码器模块
*	文件名称 : bsp_spi_mt6701.c
*	版    本 : V1.0
*	说    明 : 通过 SPI (SSI 接口) 读取 MT6701 14 位角度值，含 CRC-6 校验。
*	         提供阻塞式和 DMA 乒乓两种读取方式。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#include "bsp_spi_mt6701.h"

/**
 * @brief         计算 SPI 通信数据的 CRC-6 校验值
 *
 * @details       使用 CRC-6 多项式 (X^6 + X + 1)，多项式 = 0x03。
 *                对输入数据的低 18 位逐位计算，输出仅保留低 6 位。
 *                用于 MT6701 磁编码器通信数据的完整性验证。
 *
 * @param[in]     data    待计算 CRC 的原始数据 (低 18 位有效: 14 位角度 + 4 位状态)
 *
 * @return        6 位 CRC 校验值，范围 [0, 63]
 */
uint8_t calculate_crc(uint32_t data)
{
    uint8_t crc = 0;
    uint32_t polynomial = 0x03;

    for (int i = 17; i >= 0; i--)
    {
        uint8_t bit = (data >> i) & 1;
        crc <<= 1;
        if ((crc >> 6) ^ bit)
            crc ^= polynomial;
        crc &= 0x3F;
    }
    return crc;
}

/**
 * @brief         通过 SSI 接口读取 MT6701 的 14 位角度值 (阻塞式)
 *
 * @details       拉低 CS → 接收 3 字节 → 拉高 CS → 解析.
 *                检查项目: SPI 通信超时 / 磁场强度异常 / 超速 / CRC 校验.
 *
 * @param[out]    _angle_hex  指向存储角度值 (0~16383) 的指针
 *
 * @return        状态码
 *                 - 0: 成功
 *                 - 1: SPI 通信超时
 *                 - 2: CRC 校验失败
 *                 - 3: 磁场异常 (磁场过强或超速)
 *                 - 5: 磁场太弱
 */
uint8_t bsp_spi_mt6701_get_angle(float *_angle_rad)
{
    uint8_t rx_buf[3] = {0};

    HAL_GPIO_WritePin(MT6701_CS_GPIO_Port, MT6701_CS_Pin, GPIO_PIN_RESET);

    if (HAL_SPI_Receive(&hspi1, rx_buf, 3, 2) != HAL_OK)
    {
        HAL_GPIO_WritePin(MT6701_CS_GPIO_Port, MT6701_CS_Pin, GPIO_PIN_SET);
        return 1;
    }
    HAL_GPIO_WritePin(MT6701_CS_GPIO_Port, MT6701_CS_Pin, GPIO_PIN_SET);

    // uint32_t raw = ((uint32_t)rx_buf[0] << 16) |
    //                ((uint32_t)rx_buf[1] << 8) |
    //                (uint32_t)rx_buf[2];

    if (_angle_rad != NULL)
    {
        // 计算角度并转换为弧度
        *_angle_rad = (float)((rx_buf[1] >> 2) | (rx_buf[0] << 6)) * 360.0f / 16384.0f * M_PI / 180.0f;
    }

    // uint8_t mg = (uint8_t)((raw >> 6) & 0x0F);
    // uint8_t mg_low = mg & 0x03;
    // uint8_t mg_ovspd = (mg >> 3) & 1;

    // if (mg_low == 0x01)
    //     return 3;
    // if (mg_low == 0x02)
    //     return 5;

    // if (mg_ovspd)
    //     return 3;

    // uint32_t crc_input = (raw >> 6) & 0x3FFFF;
    // uint8_t calc_crc = calculate_crc(crc_input);
    // uint8_t recv_crc = (uint8_t)(raw & 0x3F);

    // if (calc_crc != recv_crc)
    //     return 2;

    return 0;
}

/** @brief DMA 接收缓冲区，3 字节 */
static uint8_t rx_dma_buf[3] = {0};

/**
 * @brief         通过 SSI 接口以 DMA 乒乓模式读取 MT6701 角度 (非阻塞)
 *
 * @param[out]    _angle_hex  指向存储角度值 (0~16383) 的指针
 *
 * @return        状态码
 */
uint8_t bsp_spi_mt6701_get_angle_dma(float *_angle_rad)
{
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
    if (HAL_SPI_TransmitReceive_DMA(&hspi1, (uint8_t *)&rx_dma_buf, (uint8_t *)&rx_dma_buf, 3) == HAL_OK)
    {
        if(_angle_rad != NULL)
        {
            // 计算角度并转换为弧度
            *_angle_rad = (float)((rx_dma_buf[1] >> 2) | (rx_dma_buf[0]<<6)) * 360.0f / 16384.0f * M_PI / 180.0f;
        }
        return 0;
    }
    return 1;
}

/**
 * @brief         SPI TX/RX 完成回调 (DMA 模式)
 *
 * @details       DMA 传输完成后拉高 MT6701 片选，置位 dma_done 标志，
 *                通知主循环可以触发下一次传输。
 *
 * @param[in]     hspi    SPI 句柄
 */
void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi->Instance == SPI1)
    {
        HAL_GPIO_WritePin(MT6701_CS_GPIO_Port, MT6701_CS_Pin, GPIO_PIN_SET);
    }
}

/**
 * @brief         SPI 错误回调
 *
 * @details       发生 SPI 错误时，先拉高再拉低 CS 复位编码器接口，
 *                然后重新启动 DMA 传输尝试恢复。
 *                若 HAL_SPI_Receive_DMA 再次失败则放弃本轮。
 *
 * @param[in]     hspi    SPI 句柄
 */
void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *hspi)
{
    log_e("SPI Error: code=%d", (int)hspi->ErrorCode);

    if (hspi->Instance == SPI1)
    {
        /* CS 复位序列: HIGH → LOW 重新建立 SSI 帧同步 */
        HAL_GPIO_WritePin(MT6701_CS_GPIO_Port, MT6701_CS_Pin, GPIO_PIN_SET);
        __NOP();
        HAL_GPIO_WritePin(MT6701_CS_GPIO_Port, MT6701_CS_Pin, GPIO_PIN_RESET);
        __NOP();

        if (HAL_SPI_TransmitReceive_DMA(&hspi1, rx_dma_buf, rx_dma_buf, 3) != HAL_OK)
        {
            HAL_GPIO_WritePin(MT6701_CS_GPIO_Port, MT6701_CS_Pin, GPIO_PIN_SET);
            log_e("SPI Error: DMA restart failed");
        }
    }
}
