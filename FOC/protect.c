/*
*********************************************************************************************************
*
*	模块名称 : 系统保护模块
*	文件名称 : protect.c
*	版    本 : V1.0
*	说    明 : 实现电机驱动器系统级保护逻辑。
*	         完全不依赖底层硬件，仅通过 UsrConfig 获取阈值、
*	         MCT_set_state 触发停机即可在任意平台运行。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-20  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#include "protect.h"

/** @brief 最后一次保护触发的原因描述，用于故障诊断 */
static const char *s_last_fault = "No Fault";

/**
 * @brief         执行系统级保护检查
 *
 * @details       依次检查欠压和过压条件：
 *                - 欠压: bus_voltage < UsrConfig.protect_under_voltage
 *                - 过压: bus_voltage > UsrConfig.protect_over_voltage
 *                任一条件满足时记录故障原因、输出错误日志、触发停机。
 *                若阈值设为 0 则跳过对应检查（例如 protect_over_voltage=0 时关断过压保护）。
 *
 * @param[in]     bus_voltage   当前母线电压值（V）
 *
 * @return        无
 */
void Protect_Check(float bus_voltage)
{
    /* 已在错误状态则静默跳过，避免日志洪泛 */
    if (MCT_get_state() == M_ERR)
        return;

    /* 欠压保护：电压低于设定阈值 */
    if (UsrConfig.protect_under_voltage > 0.0f &&
        bus_voltage < UsrConfig.protect_under_voltage)
    {
        s_last_fault = "Undervoltage";
        log_e("Protect: Undervoltage! VBUS=%.2fV < %.2fV",
              bus_voltage, UsrConfig.protect_under_voltage);
        MCT_set_state(M_ERR);
        return;
    }

    /* 过压保护：电压高于设定阈值 */
    if (UsrConfig.protect_over_voltage > 0.0f &&
        bus_voltage > UsrConfig.protect_over_voltage)
    {
        s_last_fault = "Overvoltage";
        log_e("Protect: Overvoltage! VBUS=%.2fV > %.2fV",
              bus_voltage, UsrConfig.protect_over_voltage);
        MCT_set_state(M_ERR);
        return;
    }

    /* 无故障 */
    s_last_fault = "No Fault";
}

/**
 * @brief         执行过温保护检查
 *
 * @details       取三路 NTC 温度的最大值，与阈值比较：
 *                - 最高温度 > UsrConfig.protect_over_temperature 时触发停机
 *                若阈值设为 0 则跳过检查。
 *
 * @param[in]     temps   指向 NTC 温度结构体的指针
 *
 * @return        无
 */
void Protect_CheckTemp(const NTC_Temperature_t *temps)
{
    if (UsrConfig.protect_over_temperature <= 0.0f)
        return;

    /* 已在错误状态则静默跳过，避免日志洪泛 */
    if (MCT_get_state() == M_ERR)
        return;

    float max_temp = temps->ntc1_temp;
    max_temp = FOC_MAX(max_temp, temps->ntc2_temp);
    max_temp = FOC_MAX(max_temp, temps->ntc3_temp);

    if (max_temp > UsrConfig.protect_over_temperature)
    {
        s_last_fault = "Overtemperature";
        log_e("Protect: Overtemperature! Max=%.1fC > %.1fC (NTC1=%.1f NTC2=%.1f NTC3=%.1f)",
              max_temp, UsrConfig.protect_over_temperature,
              temps->ntc1_temp, temps->ntc2_temp, temps->ntc3_temp);
        MCT_set_state(M_ERR);
    }
}

/**
 * @brief         获取最后一次保护触发的描述信息
 *
 * @param[in]     无
 *
 * @return        故障描述字符串
 */
const char * Protect_GetLastFault(void)
{
    return s_last_fault;
}
