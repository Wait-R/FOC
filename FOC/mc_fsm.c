/*
*********************************************************************************************************
*
*	模块名称 : 电机控制状态机模块
*	文件名称 : mc_fsm.c
*	版    本 : V1.0
*	说    明 : 实现电机控制的有限状态机 (Finite State Machine)，
*	         管理 BOOT_UP → IDLE → RUN → M_ERR 四种状态的切换逻辑。
*	         每个状态有 enter/exit 回调，高频任务中根据当前状态执行对应控制策略。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#include "mc_fsm.h"

/**
 * @brief         状态机内部管理结构体
 * @note          仅在 mc_fsm.c 内部使用，外部通过 MCT_get_state / MCT_set_state 访问
 */
typedef struct sFSM
{
    tFSMState state;          /**< 当前状态 */
    tFSMState state_next;     /**< 目标状态 (请求切换到的状态) */
    uint8_t state_next_ready; /**< 状态切换就绪标志，exit 回调完成后置 1 */
} tFSM;

/**
 * @brief         状态机全局实例
 * @note          上电默认为 BOOT_UP 状态，在 MCT_init 中初始化
 */
volatile tFSM mFSM;

/**
 * @brief         状态机初始化
 *
 * @details       将当前状态和目标状态均设为 BOOT_UP，state_next_ready 清零。
 *                确保上电后状态机处于已知的初始状态。
 *
 * @param[in]     无
 *
 * @return        无
 */
void MCT_init(void)
{
    mFSM.state = BOOT_UP;
    mFSM.state_next = BOOT_UP;
    mFSM.state_next_ready = 0;
}

/**
 * @brief         获取状态机当前状态
 *
 * @param[in]     无
 *
 * @return        当前状态枚举值
 *                 - BOOT_UP: 上电自检
 *                 - IDLE:    空闲
 *                 - RUN:     正常运行
 *                 - M_ERR:   错误/停机
 */
tFSMState MCT_get_state(void)
{
    return mFSM.state;
}

/**
 * @brief         设置状态机的目标状态 (请求状态切换)
 *
 * @details       将目标状态写入 state_next，并清除 state_next_ready 标志。
 *                下一次 MCT_high_frequency_task 调用时，状态机将执行
 *                exit_state → switch → enter_state 完成切换。
 *
 * @param[in]     state   要切换到的目标状态
 *
 * @return        状态码
 *                 - 0:  成功
 *                 - -1: 失败 (当前未实现错误处理)
 */
int MCT_set_state(tFSMState state)
{
    int ret = 0;
    switch (state)
    {
    case BOOT_UP:
        mFSM.state_next = BOOT_UP;
        break;
    case IDLE:
        mFSM.state_next = IDLE;
        break;
    case RUN:
        mFSM.state_next = RUN;
        break;
    case M_ERR:
        mFSM.state_next = M_ERR;
        break;
    default:
        break;
    }

    mFSM.state_next_ready = 0;
    return ret;
}

/**
 * @brief         退出当前状态 (内部函数)
 *
 * @details       根据当前状态执行退出前的清理操作。
 *                每个状态的 exit 回调中设置 state_next_ready = 1，
 *                表示安全退出完成，允许状态切换。
 *
 * @param[in]     无
 *
 * @return        无
 */
static void exit_state(void)
{
    switch (mFSM.state)
    {
    case BOOT_UP:
        mFSM.state_next_ready = 1;
        break;
    case IDLE:
        mFSM.state_next_ready = 1;
        break;
    case RUN:
        mFSM.state_next_ready = 1;
        break;
    case M_ERR:
        mFSM.state_next_ready = 1;
        break;
    default:
        break;
    }
}

/**
 * @brief         进入新状态 (内部函数)
 *
 * @details       状态切换完成后调用，执行新状态的初始化操作。
 *                - RUN:   启用 PWM 输出，置位 is_armed
 *                - M_ERR: 关闭 PWM 输出，清除 is_armed
 *
 * @param[in]     无
 *
 * @return        无
 */
static void enter_state(void)
{
    switch (mFSM.state)
    {
    case BOOT_UP:
        break;
    case IDLE:
        PWM_TurnOnLowSides();
        break;
    case RUN:
        PWM_SwitchOnPWM();
        Foc.is_armed = TRUE;
        break;
    case M_ERR:
        PWM_SwitchOffPWM();
        Foc.is_armed = FALSE;
        break;
    default:
        break;
    }
}

void FOC_Current(qd_t *Uqd_target, float Thase, float ts)
{
    // FOC电流环
    alphabeta_t Ualphabeta;
    clarke_transform((abc_t *)&Foc.i_abc, &Ualphabeta);
    park_transform(&Ualphabeta, Thase, (qd_t *)&Foc.i_qd);

    UTILS_LP_FAST(Foc.i_qd_filt.d, Foc.i_qd.d, 0.01f);
    UTILS_LP_FAST(Foc.i_qd_filt.q, Foc.i_qd.q, 0.01f);

    Foc.Uqd_set.d = pid_calc((pid_t *)&Foc.pid_i_d, Uqd_target->d - Foc.i_qd_filt.d, ts);
    Foc.Uqd_set.q = pid_calc((pid_t *)&Foc.pid_i_q, Uqd_target->q - Foc.i_qd_filt.q, ts);

    FOC_voltage((qd_t *)&Foc.Uqd_set, Foc.elec_position);
}

void CONTROLLER_loop(void)
{
    /* 初始控制状态为 速度-电流 */
    static int32_t control_mode_last = 0;
    if (control_mode_last == 0)
        control_mode_last = UsrConfig.control_mode; /* 设置初始状态 */

    const int8_t velocity_ctl_div = 2;         /* 速度-电流环 分频 */
    const int8_t position_ctl_div = 2;         /* 位置-电流环 分频 */
    const int8_t position_profile_ctl_div = 4; /* 位置-速度-电流环 分频 */
    const int8_t velocity_div = 4;             /* 速度 分频 */
    static int32_t DivCntCopy = 0;
    /* 控制状态切换，清除积分并设置分频数 */
    if (UsrConfig.control_mode != control_mode_last)
    {
        Foc.pid_i_d.integral_prev = 0.0f;
        Foc.pid_i_q.integral_prev = 0.0f;
        Foc.pid_position.integral_prev = 0.0f;
        Foc.pid_velocity.integral_prev = 0.0f;
        Foc.target_i_qd.d = 0;
        Foc.target_i_qd.q = 0;
        Foc.target_velocity = 0.0f;
        Foc.target_position = Foc.position;

        control_mode_last = UsrConfig.control_mode;
    }

    /* 根据控制模式执行控制 */
    switch (control_mode_last)
    {
    case CONTROL_MODE_VELOCITY_RAMP:
    {
    }
    break;
    case CONTROL_MODE_POSITION_RAMP:
    {
    }
    break;
    case CONTROL_MODE_POSITION_PROFILE:
    {
    }
    break;
    case CONTROL_MODE_POSITION:
    {
        /* 位置闭环模式 */
        // 此时电位器控制目标位置
        float pos_e = Foc.target_position - Foc.position;
        qd_t Uqd_out;
        Uqd_out.d = 0;
        Uqd_out.q = pos_e * 0.36f;
        FOC_voltage(&Uqd_out, Foc.elec_position);
    }
    break;
    case CONTROL_MODE_VELOCITY:
    {
        /* 速度闭环模式 */
        // 此时电位器控制目标速度
        if (--DivCntCopy < 0)
        {
            float ts = 1.0f / 10000 * (velocity_div + 1);
            Foc.velocity = Encoder_getVelocity(ts);
            UTILS_LP_FAST(Foc.velocity_filt, Foc.velocity, 0.01f);
            qd_t Uqd_out;
            Uqd_out.d = 0;
            Uqd_out.q = pid_calc((pid_t *)&Foc.pid_velocity, Foc.target_velocity - Foc.velocity_filt, ts);
            FOC_voltage(&Uqd_out, Foc.elec_position);
            DivCntCopy = velocity_div;
        }
    }
    break;
    case CONTROL_MODE_TORQUE_RAMP:
    {
        // 单电流控制模式
        float ts = 1.0f / 10000;
        Foc.target_i_qd.d = 0;
        FOC_Current((qd_t *)&Foc.target_i_qd, Foc.elec_position, ts);
    }
    break;
    default:
        break;
    }
}

/**
 * @brief         状态机高频任务，需在电流环 ISR 中周期性调用
 *
 * @details       执行流程:
 *                1. 检测状态切换请求 (state_next != state)，如有则先 exit 再 enter
 *                2. 读取三相电流和编码器角度/速度
 *                3. 根据当前状态执行对应控制策略:
 *                   - BOOT_UP: 检查校准状态，校准完成→RUN, 未校准→M_ERR
 *                   - IDLE:    空转等待
 *                   - RUN:     执行 FOC 控制循环
 *                   - M_ERR:   故障停机
 *
 * @param[in]     无
 *
 * @return        无
 */
void MCT_high_frequency_task(void)
{
    if (mFSM.state_next != mFSM.state)
    {
        exit_state();
        if (mFSM.state_next_ready)
        {
            mFSM.state = mFSM.state_next;
            enter_state();
        }
    }

    Foc.i_abc.a = -read_iphase_a();
    Foc.i_abc.b = -read_iphase_b();
    Foc.i_abc.c = -read_iphase_c();

    Encoder_update();
    Foc.position = Encoder_getAngle();
    Foc.elec_position = Encoder_electrical_angle();

    switch (mFSM.state)
    {
    case BOOT_UP:
        break;

    case IDLE:
        __NOP();
        PWM_SwitchOnPWM();
        break;

    case RUN:
    {
        CONTROLLER_loop();
    }
    break;

    case M_ERR:
        break;
    default:
        break;
    }
}
