/*
*********************************************************************************************************
*
*	模块名称 : PID 控制器模块
*	文件名称 : pid.h
*	版    本 : V1.1
*	说    明 : PID 控制器结构体定义及接口函数声明。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2024-11-28  astronG   正式发布
*		V1.1    2026-08-19  Rain      增加积分限幅，优化输出限幅顺序，添加抗积分饱和
*
*	Copyright (C), 2020-2030, astronG
*
*********************************************************************************************************
*/

#ifndef _PID_H_
#define _PID_H_

#include <stdint.h>

/**
 * @brief         PID 控制器结构体
 * @note          定义在 #include "myfoc.h" 之前，确保 foc.h 通过 myfoc.h 间接包含
 *                此文件时 pid_t 已就绪。
 */
typedef struct
{
  float p;              /**< 比例增益 */
  float i;              /**< 积分增益 */
  float d;              /**< 微分增益 */
  float output_ramp;    /**< 输出值的最大变化速度 (斜率限制)，0 禁用 */
  float limit;          /**< 输出限幅绝对值 (正负对称) */
  float integral_limit; /**< 积分项限幅绝对值 (正负对称) */

  float error_prev;        /**< 上一次误差值 */
  float output_prev;       /**< 上一次输出值 */
  float integral_prev;     /**< 上一次积分值 */
  uint32_t timestamp_prev; /**< 上一次时间戳 (暂未使用) */
} pid_t;

#include "myfoc.h"

/**
 * @brief         初始化 PID 控制器结构体
 * @param[in,out] pid            指向 PID 控制器结构体的指针
 * @param[in]     p              比例系数
 * @param[in]     i              积分系数
 * @param[in]     d              微分系数
 * @param[in]     ramp           输出变化率限制 (单位: 输出值/秒), 0 禁用
 * @param[in]     limit          输出限幅绝对值 (正负对称)
 * @param[in]     integral_limit 积分项限幅绝对值 (正负对称)
 * @return        无
 */
void pid_init(pid_t *pid, float p, float i, float d, float ramp, float limit, float integral_limit);

/**
 * @brief         重置 PID 控制器的内部状态 (积分/误差/输出清零)
 * @param[in,out] pid    指向 PID 控制器结构体的指针
 * @return        无
 */
void pid_reset(pid_t *pid);

/**
 * @brief         根据当前误差和时间间隔计算 PID 控制器输出
 * @param[in,out] pid    指向 PID 控制器结构体的指针
 * @param[in]     error  当前误差值 (期望值 - 实际值)
 * @param[in]     ts     时间间隔 (秒)，必须为正数
 * @return        计算得到的 PID 输出值 (已限幅和斜率限制)
 */
float pid_calc(pid_t *pid, float error, float ts);

#endif

