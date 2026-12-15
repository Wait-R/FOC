/*
*********************************************************************************************************
*
*	模块名称 : PWM 电流采样模块
*	文件名称 : pwm_curr.c
*	版    本 : V1.0
*	说    明 : TIM1 中心对齐模式输出 PWM，通过 ADC1 注入组同步采集三相电流。
*	         上电后自动进行 128 次 ADC 偏移校准（50% 占空比下采样），
*	         校准完成后实时计算三相电流并通过 VOFA+ 发送至调试上位机。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#include "pwm_curr.h"

/**
 * @brief         三相电流 ADC 偏移校准值
 * @note          在 50% 占空比（零电流）条件下采集 128 次取平均得到。
 *                FOC 运行时 real_current = (JDRx - offset) * I_SCALE
 */
volatile uint16_t phase_a_adc_offset = 0; /* A 相 ADC 偏移校准值 */
volatile uint16_t phase_b_adc_offset = 0; /* B 相 ADC 偏移校准值 */
volatile uint16_t phase_c_adc_offset = 0; /* C 相 ADC 偏移校准值 */

/**
 * @brief         PWM 电流采样初始化
 *
 * @details       启动 ADC1 注入组中断，设置 TIM1 三路 PWM 占空比为 50%，
 *                停止六路输出（CH1/CH2/CH3 + N 通道），使用 CH4 触发 ADC 采样。
 *                上电后相电流为零，此阶段采集的 ADC 值即为偏移量。
 *                校准在 HAL_ADCEx_InjectedConvCpltCallback 回调中自动完成。
 *
 * @param[in]     无
 *
 * @return        无
 */
void PWM_Cur_Init(void)
{
    /* ADC1 注入组中断启动，开始校准采样 */
    // HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);
    HAL_ADCEx_InjectedStart_IT(&hadc1);

    /* 三相占空比设为 50%，此时相电流为零 */
    htim1.Instance->CCR1 = ((uint32_t)htim1.Instance->ARR / (uint32_t)2);
    htim1.Instance->CCR2 = ((uint32_t)htim1.Instance->ARR / (uint32_t)2);
    htim1.Instance->CCR3 = ((uint32_t)htim1.Instance->ARR / (uint32_t)2);
    /* 停止六路输出，仅保留 CH4 作为 ADC 触发源 */
    HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
    HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_2);
    HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_3);
    HAL_TIMEx_PWMN_Stop(&htim1, TIM_CHANNEL_1);
    HAL_TIMEx_PWMN_Stop(&htim1, TIM_CHANNEL_2);
    HAL_TIMEx_PWMN_Stop(&htim1, TIM_CHANNEL_3);

    /* CH4 仅用作 ADC 触发，不输出到 GPIO */
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4);
}

/**
 * @brief         ADC1 注入组转换完成回调
 *
 * @details       每次注入组转换完成后触发，执行两阶段逻辑：
 *                - 校准阶段（前 128 次）: 累加 JDR1~JDR3 原始值，
 *                  采样次数达到 128 后计算三相偏移平均值并置位校准完成标志。
 *                - 运行阶段（校准完成后）: 调用 FOC 状态机高频任务，
 *                  读取电流值后通过 VOFA+ 发送至上位机。
 *                使用 De1 引脚标记 ISR 执行时间，便于示波器测量 CPU 负载。
 *
 * @param[in]    hadc    指向 ADC 句柄的指针，用于判断触发源（仅处理 ADC1）
 *
 * @return       无
 */
void HAL_ADCEx_InjectedConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    volatile static int32_t adc_sum_a = 0;
    volatile static int32_t adc_sum_b = 0;
    volatile static int32_t adc_sum_c = 0;
    volatile static uint8_t isCalcAdcOffsetOvered = 0; /* 0: 校准中, 1: 运行 */
    volatile static uint16_t measCnt = 0;

    if (hadc->Instance == ADC1)
    {
        HAL_GPIO_WritePin(De1_GPIO_Port, De1_Pin, GPIO_PIN_SET);

        if (isCalcAdcOffsetOvered == 0)
        {
            /* 累加时转为有符号数，为计算平均偏移做准备 */
            adc_sum_a += (int32_t)hadc->Instance->JDR1;
            adc_sum_b += (int32_t)hadc->Instance->JDR2;
            adc_sum_c += (int32_t)hadc->Instance->JDR3;

            if (measCnt++ >= 127) /* 采样 0~127 共 128 次 */
            {
                phase_a_adc_offset = adc_sum_a / 128;
                phase_b_adc_offset = adc_sum_b / 128;
                phase_c_adc_offset = adc_sum_c / 128;
                isCalcAdcOffsetOvered = 1;
            }
        }
        else
        {
            MCT_high_frequency_task();

            VOFA_Handle.fdata[0] = Foc.i_abc.a;
            VOFA_Handle.fdata[1] = Foc.i_abc.b;
            VOFA_Handle.fdata[2] = Foc.i_abc.c;
            VOFA_Handle.fdata[3] = Foc.i_qd_filt.d;
            VOFA_Handle.fdata[4] = Foc.i_qd_filt.q;

            VOFA_Handle.fdata[5] = Foc.position;
            VOFA_Handle.fdata[6] = Foc.velocity_filt;

            VOFA_Handle.fdata[7] = Foc.target_i_qd.d;
            VOFA_Handle.fdata[8] = Foc.target_i_qd.q;
            VOFA_Handle.fdata[9] = 0;
            Debug_Task();
        }

        HAL_GPIO_WritePin(De1_GPIO_Port, De1_Pin, GPIO_PIN_RESET);
    }
}

/**
 * @brief         开启六路 PWM 输出 (CH1/CH2/CH3 + N 通道)
 *
 * @details       先设置三相占空比为 50% 再开启输出，防止瞬间满占空比冲击。
 *                通常在进入 RUN 状态时由 enter_state() 调用。
 *
 * @param[in]     无
 *
 * @return        无
 */
void PWM_SwitchOnPWM(void)
{
    /* Set all duty to 50% */
    htim1.Instance->CCR1 = ((uint32_t)htim1.Instance->ARR / (uint32_t)2);
    htim1.Instance->CCR2 = ((uint32_t)htim1.Instance->ARR / (uint32_t)2);
    htim1.Instance->CCR3 = ((uint32_t)htim1.Instance->ARR / (uint32_t)2);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3);
    HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_1);
    HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_2);
    HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_3);
}

/**
 * @brief         关闭六路 PWM 输出 (CH1/CH2/CH3 + N 通道)
 *
 * @details       关闭所有上下管 PWM，电机自由滑行。
 *                通常在进入 M_ERR 状态时由 enter_state() 调用。
 *
 * @param[in]     无
 *
 * @return        无
 */
void PWM_SwitchOffPWM(void)
{
    HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
    HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_2);
    HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_3);
    HAL_TIMEx_PWMN_Stop(&htim1, TIM_CHANNEL_1);
    HAL_TIMEx_PWMN_Stop(&htim1, TIM_CHANNEL_2);
    HAL_TIMEx_PWMN_Stop(&htim1, TIM_CHANNEL_3);
}

/**
 * @brief         打开低侧三路 PWM，CCR 设为 0 实现下管全通制动
 *
 * @details       三相 CCR 设为 0 → 上管全断、下管全通，电机绕组短路制动。
 *                用于 FOC 校准阶段在 50% 占空比下不输出电压但需要下管导通采集电流。
 *
 * @param[in]     无
 *
 * @return        无
 */
void PWM_TurnOnLowSides(void)
{
    htim1.Instance->CCR1 = 0;
    htim1.Instance->CCR2 = 0;
    htim1.Instance->CCR3 = 0;
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3);
    HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_1);
    HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_2);
    HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_3);
}
