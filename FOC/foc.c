/*
*********************************************************************************************************
*
*	模块名称 : FOC 核心数据结构模块
*	文件名称 : foc.c
*	版    本 : V1.0
*	说    明 : 定义并维护 FOC 算法运行时的全局状态结构体 Foc。
*	         包含母线电压、三相电流、dq 轴电流、速度/位置等实时变量，
*	         以及各控制环 (电流环/速度环/位置环) 的目标值。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#include "foc.h"

volatile tFOC Foc;

/**
 * @brief         FOC 算法初始化
 *
 * @details       将 Foc 结构体中所有实时变量清零，并将目标值设为 0。
 *                初始化 is_armed 为 FALSE，确保上电后默认不输出 PWM。
 *                PID 控制器的初始化当前被注释，待调试通过后启用。
 *
 * @param[in]     无
 *
 * @return        无
 */
void FOC_init(void)
{
    memset((tFOC *)&Foc, 0, sizeof(Foc));
    Foc.is_armed = FALSE;

    // 电机相电感 53.0333uH/2 相电阻 0.115 Ω/2
    pid_init((pid_t *)&Foc.pid_i_d, 0.25f, 150.0f, 0.0f, 100000.0f, 4.5f,10);
    pid_init((pid_t *)&Foc.pid_i_q, 0.25f, 150.0f, 0.0f, 100000.0f, 4.5f,10);
    pid_init((pid_t *)&Foc.pid_velocity, 0.05f, 0.01, 0.0f, 0.5f, 2.0f,1000000);
}

void MyFoc_init(void)
{
    USR_CONFIG_set_default_config();
    log_i("[FOC_Init]:Usr_Config set to default");
    MCT_init();
    FOC_init();
    Encoder_init();
    Calibration_init();

    PWM_Cur_Init();
}

void FOC_voltage(qd_t *Uqd_set, float phase)
{
    /* 限幅 */
    Uqd_set->d = FOC_CLAMP(Uqd_set->d, -BUS_VOLTAGE / 2.0f, BUS_VOLTAGE / 2.0f);
    Uqd_set->q = FOC_CLAMP(Uqd_set->q, -BUS_VOLTAGE / 2.0f, BUS_VOLTAGE / 2.0f);
    float Uq_max = sqrt((BUS_VOLTAGE * BUS_VOLTAGE) - (Uqd_set->d * Uqd_set->d));
    if (Uqd_set->q > Uq_max)
    {
        Uqd_set->q = Uq_max;
    }
    else if (Uqd_set->q < -Uq_max)
    {
        Uqd_set->q = -Uq_max;
    }

    abc_t Uabc;
    alphabeta_t Ualphabeta;
    inv_park_transform(Uqd_set, phase, &Ualphabeta);
    inv_clarke_transform(&Ualphabeta, &Uabc);
    float SVM_a, SVM_b, SVM_c;
    svpwm_generate(Uabc.a, Uabc.b, Uabc.c, &SVM_a, &SVM_b, &SVM_c);
    /* 计算输出电压对应的CCR值 */
    Foc.u_abc.a = SVM_a;
    Foc.u_abc.b = SVM_b;
    Foc.u_abc.c = SVM_c;
    /* 输出电压 */
    set_a_voltage(Foc.u_abc.a);
    set_b_voltage(Foc.u_abc.b);
    set_c_voltage(Foc.u_abc.c);
}
