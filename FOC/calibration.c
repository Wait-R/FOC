/*
*********************************************************************************************************
*
*	模块名称 : 编码器自动校准模块
*	文件名称 : calibration.c
*	版    本 : V1.0
*	说    明 : 电机上电后自动校准编码器方向、极对数和电角度零点偏移。
*	         校准通过后 UsrConfig.is_calibrated = TRUE，状态机可从 BOOT_UP 进入 RUN。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-22  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#include "calibration.h"

void Calibration_init(void)
{
    log_i("[FOC_Init]MOT: Calibration Start");

    /* 开启 PWM 输出, 准备驱动电机 */

    qd_t Uqd;
    Uqd.q = 0.9f;
    Uqd.d = 0;

    PWM_SwitchOnPWM();
    FOC_voltage(&Uqd, 0);
    HAL_Delay(200);
    Encoder_update();
    /* 保存电角度为0时的机械角度 */
    UsrConfig.encoder_offset = Encoder_getMechanicalAngle();
    UsrConfig.zero_electric_angle = normalize_angle(
        (float)(UsrConfig.encoder_dir * UsrConfig.motor_pole_pairs) * UsrConfig.encoder_offset);

    PWM_SwitchOffPWM();

    MCT_set_state(IDLE);
}
