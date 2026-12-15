/*
*********************************************************************************************************
*
*	模块名称 : FOC 坐标变换与 SVPWM 模块
*	文件名称 : utils.h
*	版    本 : V1.0
*	说    明 : FOC 坐标变换函数声明及数学常量 / 工具宏定义。
*	修改记录 :
*		版本号  日期         作者       说明
*		V1.0    2025-02-06  astronG   正式发布
*
*	Copyright (C), 2018-2030, astronG
*
*********************************************************************************************************
*/

#ifndef _UTILS_H_
#define _UTILS_H_

/* 坐标系结构体 — 必须放在 #include "myfoc.h" 之前
 * foc.h 通过 myfoc.h 间接包含此文件，在解析 foc.h 的 tFOC 结构体时需要
 * abc_t / qd_t / alphabeta_t 已就绪。这些结构体仅使用内建类型 float，
 * 无需任何头文件依赖。
 */
typedef struct
{
    float a;
    float b;
    float c;
} abc_t;

typedef struct
{
    float alpha;
    float beta;
} alphabeta_t;

typedef struct
{
    float q;
    float d;
} qd_t;

#include "myfoc.h"

/** @brief 圆周率 */
#define M_PI (3.14159265358f)
/** @brief 2*PI */
#define M_2PI (6.28318530716f)
/** @brief 1/sqrt(3) */
#define ONE_BY_SQRT3 (0.57735026919f)
/** @brief 2/sqrt(3) */
#define TWO_BY_SQRT3 (2.0f * 0.57735026919f)
/** @brief sqrt(3)/2 */
#define SQRT3_BY_2 (0.86602540378f)
/** @brief sqrt(3) */
#define SQRT3 (1.73205080756f)
/** @brief 3*PI/2 */
#define _3PI_BY_2 (4.71238898038f)
#define _PI_3 1.047197551196597f /*60° 弧度制*/

/** @brief 取两数最小值 */
#define FOC_MIN(a, b) (((a) < (b)) ? (a) : (b))
/** @brief 取两数最大值 */
#define FOC_MAX(a, b) (((a) > (b)) ? (a) : (b))
/** @brief 取绝对值 */
#define FOC_ABS(x) ((x) > 0 ? (x) : -(x))
/** @brief 限幅宏 */
#define FOC_CLAMP(x, lower, upper) (FOC_MIN(upper, FOC_MAX(x, lower)))
/** @brief 浮点数近似相等判断 (容差 1e-6) */
#define FOC_FLOAT_EQU(floatA, floatB) ((FOC_ABS((floatA) - (floatB))) < 0.000001f)

/*
*********************************************************************************************************
*	宏    名: UTILS_LP_FAST
*	功能描述: 实现低通滤波器的快速计算，用于平滑信号并滤除高频噪声。
*	参数说明: value:  当前滤波器的输出值
*	          sample: 当前采样值
*	          filter_constant: 滤波常数，范围 0.0 ~ 1.0，1.0 表示无滤波
*********************************************************************************************************
*/
#define UTILS_LP_FAST(value, sample, filter_constant) \
    (value -= (filter_constant) * ((value) - (sample)))

/*
*********************************************************************************************************
*	宏    名: UTILS_LP_MOVING_AVG_APPROX
*	功能描述: 实现移动平均滤波器的快速近似计算。
*	参数说明: value:  当前滤波器的输出值
*	          sample: 当前采样值
*	          N:      滤波器阶数 (平滑窗口大小)
*********************************************************************************************************
*/
#define UTILS_LP_MOVING_AVG_APPROX(value, sample, N) \
    UTILS_LP_FAST(value, sample, 2.0f / ((N) + 1.0f))

/* ---- 坐标变换函数 ---- */
void clarke_transform(abc_t *i_abc, alphabeta_t *i_alphabeta);
void park_transform(alphabeta_t *i_alphabeta, float Theta, qd_t *iqd);
void inv_clarke_transform(alphabeta_t *Ualphabeta, abc_t *Uabc);
void inv_park_transform(qd_t *Uqd, float Theta, alphabeta_t *Ualphabeta);

float Limit_Angle(float ElAngle);
float normalize_angle(float angle);

/* ---- 复合变换便捷函数 ---- */
void FOC_abc2dq(abc_t *iabc, float Theta, qd_t *Iqd);
void FOC_dq2abc(qd_t *Uqd, float Theta, abc_t *Uabc);
void svpwm_generate(float Ua, float Ub, float Uc, float *SVM_a, float *SVM_b, float *SVM_c);

#endif
