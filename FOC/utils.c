/*
*********************************************************************************************************
*
*	模块名称 : FOC 坐标变换与 SVPWM 模块
*	文件名称 : utils.c
*	版    本 : V1.0
*	说    明 : 实现 FOC 核心坐标变换 (Clarke/Park 正逆变换) 和 SVPWM 调制。
*	         所有变换采用等幅值变换。
*	修改记录 :
*		版本号  日期         作者       说明
*		V1.0    2026-07-17  Rain       正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/

#include "utils.h"
#include "arm_math.h"

/**
 * @brief 限制角度在0-2PI之间
 *
 * @param ElAngle 输入角度
 * @return float 返回角度
 */
float Limit_Angle(float ElAngle)
{
	while (ElAngle > M_2PI || ElAngle < 0)
	{
		if (ElAngle > M_2PI)
		{
			ElAngle -= M_2PI;
		}
		else if (ElAngle < 0)
		{
			ElAngle += M_2PI;
		}
	}

	return ElAngle;
}

/**
 * @brief         Clarke 变换: 三相电流 (abc) → 静止两相电流 (alpha-beta)
 *
 * @details       等幅值变换公式:
 *                I_alpha = I_a
 *                I_beta  = (I_b - I_c) / sqrt(3)
 *
 * @param[in]     i_abc         指向三相电流结构体的指针
 * @param[out]    i_alphabeta   指向 alpha-beta 电流结构体的指针
 *
 * @return        无
 */
inline void clarke_transform(abc_t *i_abc, alphabeta_t *i_alphabeta)
{
	i_alphabeta->alpha = i_abc->a;
	i_alphabeta->beta = (i_abc->b - i_abc->c) * ONE_BY_SQRT3;
}

/**
 * @brief         Park 变换: 静止两相电流 (alpha-beta) → 旋转两相电流 (dq)
 *
 * @details       基于转子电角度 theta 将定子电流分解为:
 *                I_d = I_alpha * cos(theta) + I_beta  * sin(theta)
 *                I_q = -I_alpha * sin(theta) + I_beta * cos(theta)
 *                使用 CMSIS-DSP arm_sin_cos_f32 同时计算 sin/cos, 减少开销。
 *
 * @param[in]     i_alphabeta   指向 alpha-beta 电流结构体的指针
 * @param[in]     Theta         转子电角度 (rad)
 * @param[out]    iqd           指向 dq 电流结构体的指针
 *
 * @return        无
 */
inline void park_transform(alphabeta_t *i_alphabeta, float Theta, qd_t *iqd)
{
	float sin_value = 0, cos_value = 0;
	sin_value = arm_sin_f32(Theta);
	cos_value = arm_cos_f32(Theta);
	iqd->d = i_alphabeta->alpha * cos_value + i_alphabeta->beta * sin_value;
	iqd->q = -i_alphabeta->alpha * sin_value + i_alphabeta->beta * cos_value;
}

/**
 * @brief         逆 Clarke 变换: 静止两相电压 (alpha-beta) → 三相电压 (abc)
 *
 * @details       公式:
 *                U_a = U_alpha
 *                U_b = -0.5 * U_alpha + (sqrt(3)/2) * U_beta
 *                U_c = -0.5 * U_alpha - (sqrt(3)/2) * U_beta
 *
 * @param[in]     Ualphabeta    指向 alpha-beta 电压结构体的指针
 * @param[out]    Uabc          指向三相电压结构体的指针
 *
 * @return        无
 */
inline void inv_clarke_transform(alphabeta_t *Ualphabeta, abc_t *Uabc)
{
	Uabc->a = Ualphabeta->alpha;
	Uabc->b = -0.5f * Ualphabeta->alpha + SQRT3_BY_2 * Ualphabeta->beta;
	Uabc->c = -0.5f * Ualphabeta->alpha - SQRT3_BY_2 * Ualphabeta->beta;
}

inline void inv_park_transform(qd_t *Uqd, float Theta, alphabeta_t *Ualphabeta)
{
	float sin_value = 0, cos_value = 0;
	sin_value = arm_sin_f32(Theta);
	cos_value = arm_cos_f32(Theta);
	Ualphabeta->alpha = Uqd->d * cos_value - Uqd->q * sin_value;
	Ualphabeta->beta = Uqd->d * sin_value + Uqd->q * cos_value;
}

void FOC_abc2dq(abc_t *iabc, float Theta, qd_t *Iqd)
{
	alphabeta_t i_alphabeta;
	clarke_transform(iabc, &i_alphabeta);
	park_transform(&i_alphabeta, Theta, Iqd);
}

void FOC_dq2abc(qd_t *Uqd, float Theta, abc_t *Uabc)
{
	alphabeta_t u_alphabeta;
	inv_park_transform(Uqd, Theta, &u_alphabeta);
	inv_clarke_transform(&u_alphabeta, Uabc);
}

float normalize_angle(float angle)
{
	float a = fmod(angle, 2 * M_PI); // 取余运算可以用于归一化，列出特殊值例子算便知
	return a >= 0 ? a : (a + 2 * M_PI);
}

void svpwm_generate(float Ua, float Ub, float Uc, float *SVM_a, float *SVM_b, float *SVM_c)
{
	float Umax, Umin, Ucom;
	if (Ua > Ub)
	{
		Umax = Ua;
		Umin = Ub;
	}
	else
	{
		Umax = Ub;
		Umin = Ua;
	}
	if (Uc > Umax)
	{
		Umax = Uc;
	}
	else if (Uc < Umin)
	{
		Umin = Uc;
	} 
	Ucom = 0.5f * (Umax + Umin);
	*SVM_a = Ua - Ucom;
	*SVM_b = Ub - Ucom;
	*SVM_c = Uc - Ucom;
}
