/*
*********************************************************************************************************
*
*	模块名称 : 电机配置模块
*	文件名称 : motor_config.c
*	版    本 : V1.0
*	说    明 : 电机控制器的用户配置结构体定义与默认值初始化。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#include "motor_config.h"

/** @brief 用户全局配置实例，供所有模块读取 */
bldcConfig_t UsrConfig;

/**
 * @brief         设置电机控制器的用户默认配置
 *
 * @details       初始化全局配置结构体 UsrConfig 的各项默认值:
 *                - 电机极对数: 7
 *                - 母线额定电压: 32.0V
 *                - 控制模式: 速度-电流模式
 *                - 编码器方向: 1 (CW)
 *                - 欠压保护阈值: 28.8V (额定 × 90%)
 *                - 过压保护阈值: 35.2V (额定 × 110%)
 *                - 过温保护阈值: 80°C
 *                - 未校准状态
 *                该函数在 MyFoc_init() 中被调用。
 *
 * @param[in]     无
 *
 * @return        无
 */
void USR_CONFIG_set_default_config(void)
{
    // Motor
    UsrConfig.motor_pole_pairs = 7;
    UsrConfig.Bus_Voltage = BUS_VOLTAGE;

    // Calibration
    UsrConfig.is_calibrated = FALSE;
    UsrConfig.zero_electric_angle = 0.0f;

    // Controller
    UsrConfig.control_mode = CONTROL_MODE_TORQUE_RAMP;

    // Protect
    UsrConfig.protect_under_voltage = 0.95f * BUS_VOLTAGE;
    UsrConfig.protect_over_voltage = 1.1f * BUS_VOLTAGE;
    UsrConfig.protect_over_temperature = 80.0f;

    // Encoder
    UsrConfig.encoder_dir = 1;
    UsrConfig.encoder_offset = 0.0f;
}
