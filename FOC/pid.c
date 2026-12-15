/*
*********************************************************************************************************
*
*	模块名称 : PID 控制器模块
*	文件名称 : pid.c
*	版    本 : V1.1
*	说    明 : PID 控制器的初始化、重置和计算实现。
*	         梯形积分法提高积分精度，微分项使用后向差分。
*	         新增独立积分限幅，抗积分饱和，输出经限幅 (±limit) 和斜率限制后返回。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain       正式发布
*		V1.1    2026-08-19  Rain       增加积分限幅，优化输出限幅顺序，添加抗积分饱和
*
*	Copyright (C), 2020-2030, Rain
*
*********************************************************************************************************
*/

#include "pid.h"

/* 若 myfoc.h 未定义 FOC_CLAMP，则使用本地实现 */
#ifndef FOC_CLAMP
#define FOC_CLAMP(val, min, max) ((val) < (min) ? (min) : ((val) > (max) ? (max) : (val)))
#endif

/**
 * @brief         初始化 PID 控制器结构体
 *
 * @details       设置比例、积分、微分系数，以及输出限幅、积分限幅和输出变化率限制。
 *                内部状态变量 (积分、上次误差、上次输出) 被清零。
 *                斜率限制 (ramp) 用于平滑输出变化，防止执行机构突变。
 *
 * @param[in,out] pid            指向 PID 控制器结构体的指针
 * @param[in]     p              比例系数
 * @param[in]     i              积分系数
 * @param[in]     d              微分系数
 * @param[in]     ramp           输出变化率限制 (单位: 输出值/秒)，设为 0 时禁用该功能
 * @param[in]     limit          输出限幅绝对值 (正负对称)，输出被限制在 [-limit, +limit]
 * @param[in]     integral_limit 积分项限幅绝对值 (正负对称)，积分被限制在 [-integral_limit, +integral_limit]
 *
 * @return        无
 */
void pid_init(pid_t *pid, float p, float i, float d, float ramp, float limit, float integral_limit)
{
  pid->p = p;
  pid->i = i;
  pid->d = d;

  pid->output_ramp = ramp;
  pid->limit = limit;
  pid->integral_limit = integral_limit;

  pid->error_prev = 0.0f;
  pid->output_prev = 0.0f;
  pid->integral_prev = 0.0f;
  pid->timestamp_prev = 0u;
}

/**
 * @brief         重置 PID 控制器的内部状态
 *
 * @details       将积分、上次输出、上次误差和上次时间戳全部清零。
 *                用于需要重新开始控制时 (如模式切换、错误恢复)，
 *                避免累积误差造成不必要的超调。
 *
 * @param[in,out] pid    指向 PID 控制器结构体的指针
 *
 * @return        无
 */
void pid_reset(pid_t *pid)
{
  pid->integral_prev = 0.0f;
  pid->output_prev = 0.0f;
  pid->error_prev = 0.0f;
  pid->timestamp_prev = 0u;
}

/**
 * @brief         根据当前误差和时间间隔计算 PID 控制器的输出
 *
 * @details       采用梯形积分法提高积分精度，微分项使用后向差分。
 *                积分项独立限幅在 [-integral_limit, +integral_limit]。
 *                输出值经限幅 (±limit) 和斜率限制 (若 ramp>0) 后输出。
 *                斜率限制后会再次限幅，确保输出不超出范围。
 *                包含抗积分饱和逻辑：当未限幅输出超过输出限幅且误差方向仍推动输出
 *                朝饱和方向变化时，冻结积分项，防止积分持续累积。
 *                更新内部状态以供下次计算。
 *                时间间隔由调用者提供，便于灵活控制采样周期，调用前应确保 ts > 0。
 *
 * @param[in,out] pid    指向 PID 控制器结构体的指针
 * @param[in]     error  当前误差值 (期望值 - 实际值)
 * @param[in]     ts     两次调用之间的时间间隔，单位为秒 (必须为正数)
 *
 * @return        计算得到的 PID 输出值 (已限幅和斜率限制)
 *                 - 返回值范围: [-limit, +limit]
 */
float pid_calc(pid_t *pid, float error, float ts)
{
  /* 保护：时间间隔非法时，返回上次输出，避免除零 */
  if (ts <= 0.0f)
  {
    return pid->output_prev;
  }

  /* 1. 比例项 */
  float proportional = pid->p * error;

  /* 2. 积分项（梯形积分），先计算后独立限幅 */
  float integral =
      pid->integral_prev + pid->i * ts * 0.5f * (error + pid->error_prev);
  integral = FOC_CLAMP(integral, -pid->integral_limit, pid->integral_limit);

  /* 3. 微分项（后向差分） */
  float derivative = pid->d * (error - pid->error_prev) / ts;

  /* 4. 合成未限幅输出 */
  float output_unsat = proportional + integral + derivative;

  /* 5. 输出限幅 */
  float output = FOC_CLAMP(output_unsat, -pid->limit, pid->limit);

  /* 6. 斜率限制 */
  if (pid->output_ramp > 0.0f)
  {
    float max_step = pid->output_ramp * ts;  /* 本次允许的最大变化量 */
    float delta = output - pid->output_prev; /* 期望变化量 */

    if (delta > max_step)
    {
      output = pid->output_prev + max_step;
    }
    else if (delta < -max_step)
    {
      output = pid->output_prev - max_step;
    }

    /* 斜率限制后再次限幅，确保输出不会因为斜坡而超出限幅范围 */
    output = FOC_CLAMP(output, -pid->limit, pid->limit);
  }

  /* 7. 更新误差和输出状态（无论积分是否冻结，输出都需要更新） */
  pid->error_prev = error;
  pid->output_prev = output;

  /* 8. 抗积分饱和（条件积分） */
  /* 判断未限幅输出是否超过输出限幅，以及误差方向是否继续推动输出饱和 */
  int output_sat_high = (output_unsat > pid->limit);
  int output_sat_low = (output_unsat < -pid->limit);

  int freeze_integral = (output_sat_high && error > 0.0f) ||
                        (output_sat_low && error < 0.0f);

  if (!freeze_integral)
  {
    /* 未饱和或误差方向有利于退出饱和，正常更新积分项 */
    pid->integral_prev = integral;
  }
  /* 若冻结，则保持上次积分值，避免进一步累积 */

  return output;
}
