/*
*********************************************************************************************************
*
*	模块名称 : 电机配置模块
*	文件名称 : motor_config.h
*	版    本 : V1.0
*	说    明 : 电机控制器配置结构体及控制模式枚举定义。
*	         所有可调参数集中在此，支持运行时通过 shell 命令动态修改。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#ifndef __MOTOR_CONFIG_H
#define __MOTOR_CONFIG_H

#include "myfoc.h"

/**
 * @brief         电机控制模式枚举
 */
typedef enum
{
    CONTROL_MODE_TORQUE_RAMP = 1,      /* 电流模式 */
    CONTROL_MODE_VELOCITY_RAMP = 2,    /* 速度-电流模式 */
    CONTROL_MODE_POSITION_RAMP = 3,    /* 角度-电流模式 */
    CONTROL_MODE_POSITION_PROFILE = 4, /* 角度-速度-电流模式 */
    CONTROL_MODE_POSITION = 5,         /* 位置闭环 */
    CONTROL_MODE_VELOCITY = 6          /* 速度闭环 */

} tControlMode;

/**
 * @brief         电机控制器全局配置结构体
 *
 * @details       所有可调参数集中存储于此结构体。
 *                Motor:   电机本体参数 (极对数, 额定电压)
 *                Calibration: 编码器校准参数
 *                Controller: 控制模式选择
 *                Protect: 保护阈值 (电压/温度), 设为 0 则关闭对应保护
 *                Encoder: 编码器方向与偏移
 */
typedef struct
{
    float Bus_Voltage;         /**< 母线额定电压 (V) */
    uint8_t motor_pole_pairs;  /**< 电机极对数 */
    tControlMode control_mode; /**< 控制模式 */

    // Calibration
    uint8_t is_calibrated;     /**< 是否已完成校准 */
    float zero_electric_angle; /**< 零电角度 (rad) */

    // Protect
    float protect_under_voltage;    /**< 欠压保护阈值 (V), 0=关闭 */
    float protect_over_voltage;     /**< 过压保护阈值 (V), 0=关闭 */
    float protect_over_temperature; /**< 过温保护阈值 (°C), 0=关闭 */

    // Encoder
    int32_t encoder_dir;  /**< 编码器方向 (CW/CCW) */
    float encoder_offset; /**< 编码器偏移量 */
} bldcConfig_t;

/** @brief 全局配置实例，定义在 motor_config.c */
extern bldcConfig_t UsrConfig;

/**
 * @brief         设置电机控制器的用户默认配置
 * @param[in]     无
 * @return        无
 */
void USR_CONFIG_set_default_config(void);

#endif /* __MOTOR_CONFIG_H */
