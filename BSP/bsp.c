/*
*********************************************************************************************************
*
*	模块名称 : BSP 系统模块
*	文件名称 : bsp.c
*	版    本 : V1.0
*	说    明 : 板级系统调度，提供 bsp_Init() 及各周期任务入口。
*			   10ms 循环: shell 处理 + 母线电压读取 + 电压保护检查
*			   100ms 循环: LED 状态指示 + NTC 温度采集 + 过温保护
*			   1ms 循环: 按键扫描
*			   2000ms 循环: 传感器数据上报
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-06-30   Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#include "bsp.h"

volatile float target_pos_fil = 0;

static uint8_t led_tick = 0;

/**
 * @brief         三路 LED 状态更新函数，每个 100ms 周期调用一次
 *
 * @details       根据 FSM 当前状态自动切换 LED:
 *
 *  +----------+-------------+-------------+-------------+-------------------+
 *  | 状态     | LED1 (蓝)   | LED2 (黄)   | LED3 (红)   | 含义              |
 *  +----------+-------------+-------------+-------------+-------------------+
 *  | BOOT_UP  | 200ms 快闪  | 灭          | 灭          | 上电自检 / 校准中 |
 *  | IDLE     | 常亮        | 灭          | 灭          | 空闲, 等待指令    |
 *  | RUN      | 常亮        | 1s 慢闪     | 灭          | 正常运行          |
 *  | M_ERR    | 灭          | 灭          | 1s 慢闪     | 故障停机          |
 *  +----------+-------------+-------------+-------------+-------------------+
 *
 *  闪烁基于 led_tick (100ms 步进) % 10 = 1s 周期。
 *
 * @param[in]     无
 * @return        无
 */
static void LED_Update(void)
{
	led_tick++;
	uint8_t phase = led_tick % 10;

	tFSMState state = MCT_get_state();

	switch (state)
	{
	case BOOT_UP:
		HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, (phase % 2) ? GPIO_PIN_SET : GPIO_PIN_RESET);
		HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_RESET);
		break;

	case IDLE:
		HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_RESET);
		break;

	case RUN:
		HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, (phase < 5) ? GPIO_PIN_SET : GPIO_PIN_RESET);
		HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_RESET);
		break;

	case M_ERR:
	default:
		HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, (phase < 5) ? GPIO_PIN_SET : GPIO_PIN_RESET);
		break;
	}
}

/**
 * @brief         硬件初始化，包含 CPU 寄存器设置和外设初始化
 * @note          该函数仅在系统启动时调用一次
 * @param[in]     无
 * @return        无
 */
void bsp_Init(void)
{
	HAL_Delay(1500);

	bsp_adc_Regular_Init();
	User_Shell_Init();

	MyFoc_init();

	hiwdg.Instance = IWDG;
	hiwdg.Init.Prescaler = IWDG_PRESCALER_16;
	hiwdg.Init.Window = 160;
	hiwdg.Init.Reload = 160;
	if (HAL_IWDG_Init(&hiwdg) != HAL_OK)
	{
		Error_Handler();
	}
}

/**
 * @brief         每 1000ms 执行一次的系统任务
 * @param[in]     无
 * @return        无
 */
void bsp_RunPer1000ms(void)
{
	if (sensor_updata_flag == 0)
		return;

	static uint16_t tick = 0;
	tick++;

	if (tick >= sensor_updata_interval)
	{
		tick = 0;
		log_i("NTC1:%.2f C NTC2:%.2f C NTC3:%.2f C VBUS:%.2f",
			  g_ntc_temp.ntc1_temp, g_ntc_temp.ntc2_temp,
			  g_ntc_temp.ntc3_temp, Foc.v_bus);
	}
}

/**
 * @brief         每 100ms 执行一次的系统任务
 * @param[in]     无
 * @return        无
 */
void bsp_RunPer100ms(void)
{
	LED_Update();

	BSP_ADC_NTC_Process();
	Protect_CheckTemp(&g_ntc_temp);

	if (Key_Check(SW2, KEY_LONG))
	{
		if (MCT_get_state() == IDLE)
		{
			MCT_set_state(RUN);
			log_d("MCT set state -> RUN !");
		}
		else if (MCT_get_state() == RUN)
		{
			MCT_set_state(IDLE);
			log_d("MCT set state -> IDLE !");
		}
	}
}

/**
 * @brief         每 10ms 执行一次的系统任务
 * @param[in]     无
 * @return        无
 */
void bsp_RunPer10ms(void)
{
	shellTask(&shell);

	HAL_IWDG_Refresh(&hiwdg);

	bsp_adc_getVBUS((float *)&Foc.v_bus);
	Protect_Check(Foc.v_bus);
//	switch (UsrConfig.control_mode)
//	{
//	case CONTROL_MODE_POSITION:
//		bsp_adc_adj_getvalue((float *)&Foc.target_position, 0.0f, M_2PI);
//		break;
//	case CONTROL_MODE_VELOCITY:
//		bsp_adc_adj_getvalue((float *)&Foc.target_velocity, 0.0f, 200.0f);
//		break;
//	case CONTROL_MODE_TORQUE_RAMP:
//		bsp_adc_adj_getvalue((float *)&Foc.target_i_qd.d, 0.0f, 5.0f);
//		break;
//	default:
//		break;
//	}
}

/**
 * @brief         每 1ms 执行一次的系统任务
 * @param[in]     无
 * @return        无
 */
void bsp_RunPer1ms(void)
{
	Key_Tick();
}

/**
 * @brief         主循环空闲时执行的函数
 * @param[in]     无
 * @return        无
 */
void bsp_Idle(void)
{
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
}
