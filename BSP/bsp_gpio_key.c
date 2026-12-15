/*
*********************************************************************************************************
*
*	模块名称 : GPIO 按键模块
*	文件名称 : bsp_gpio_key.c
*	版    本 : V1.0
*	说    明 : 四路按键 (SW1~SW4) 的状态机扫描，支持单击/双击/长按/连发。
*	         需每 1ms 调用 Key_Tick()，内部 20ms 去抖。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#include "bsp_gpio_key.h"

/** @brief 按键按下时的返回状态值 */
#define KEY_PRESSED   1
/** @brief 按键未按下时的返回状态值 */
#define KEY_UNPRESSED 0

/** @brief 双击时间窗口 (ms) */
#define KEY_TIME_DOUBLE 200
/** @brief 长按触发时间 (ms) */
#define KEY_TIME_LONG   1000
/** @brief 长按连发间隔 (ms) */
#define KEY_TIME_REPEAT 100

/** @brief 各按键的事件标志寄存器 */
uint8_t Key_Flag[KEY_COUNT];

/**
 * @brief         获取指定按键的当前物理状态
 *
 * @details       读取对应按键编号的 GPIO 引脚电平，按键按下为低电平。
 *                SW1~SW4 分别对应不同的 GPIO 引脚。
 *
 * @param[in]     n       按键编号 (SW1=0, SW2=1, SW3=2, SW4=3)
 *
 * @return        按键状态
 *                 - 1 (KEY_PRESSED):   按下
 *                 - 0 (KEY_UNPRESSED): 未按下
 */
uint8_t Key_GetState(uint8_t n)
{
	if (n == SW1)
	{
		if (HAL_GPIO_ReadPin(KEY1_GPIO_Port, KEY1_Pin) == GPIO_PIN_RESET)
			return KEY_PRESSED;
	}
	else if (n == SW2)
	{
		if (HAL_GPIO_ReadPin(KEY2_GPIO_Port, KEY2_Pin) == GPIO_PIN_RESET)
			return KEY_PRESSED;
	}
	else if (n == SW3)
	{
		if (HAL_GPIO_ReadPin(KEY3_GPIO_Port, KEY3_Pin) == GPIO_PIN_RESET)
			return KEY_PRESSED;
	}
	else if (n == SW4)
	{
		if (HAL_GPIO_ReadPin(KEY4_GPIO_Port, KEY4_Pin) == GPIO_PIN_RESET)
			return KEY_PRESSED;
	}
	return KEY_UNPRESSED;
}

/**
 * @brief         检查指定按键是否触发了指定的事件标志
 *
 * @details       查询 Key_Flag[n] 中对应的标志位。
 *                KEY_HOLD 标志保持不清除 (需持续监测)，其余标志检查后自动清除。
 *
 * @param[in]     n       按键编号 (SW1=0 ~ SW4=3)
 * @param[in]     Flag    要检查的事件标志:
 *                        KEY_HOLD(0x01) / KEY_DOWN(0x02) / KEY_UP(0x04) /
 *                        KEY_SINGLE(0x08) / KEY_DOUBLE(0x10) / KEY_LONG(0x20) / KEY_REPEAT(0x40)
 *
 * @return        1: 指定事件已触发 / 0: 未触发
 */
uint8_t Key_Check(uint8_t n, uint8_t Flag)
{
	if (Key_Flag[n] & Flag)
	{
		if (Flag != KEY_HOLD)
			Key_Flag[n] &= ~Flag;
		return 1;
	}
	return 0;
}

/**
 * @brief         按键状态机扫描处理函数，需每 1ms 定时调用
 *
 * @details       内部按 20ms 周期去抖后执行状态机，检测以下事件:
 *                - KEY_DOWN:   按下瞬间
 *                - KEY_UP:     释放瞬间
 *                - KEY_HOLD:   持续按下
 *                - KEY_SINGLE: 单击 (按下后释放, 200ms 内无再次按下)
 *                - KEY_DOUBLE: 双击 (释放后 200ms 内再次按下)
 *                - KEY_LONG:   长按 (按下超过 1000ms)
 *                - KEY_REPEAT: 连发 (长按后每 100ms 重复触发)
 *                事件标志存储在 Key_Flag[n] 中，供 Key_Check() 查询。
 *
 * @param[in]     无
 *
 * @return        无
 */
void Key_Tick(void)
{
	static uint8_t Count, i;
	static uint8_t CurrState[KEY_COUNT], PrevState[KEY_COUNT];
	static uint8_t S[KEY_COUNT];
	static uint16_t Time[KEY_COUNT];

	for (i = 0; i < KEY_COUNT; i++)
	{
		if (Time[i] > 0)
			Time[i]--;
	}

	Count++;
	if (Count >= 20)
	{
		Count = 0;

		for (i = 0; i < KEY_COUNT; i++)
		{
			PrevState[i] = CurrState[i];
			CurrState[i] = Key_GetState(i);

			if (CurrState[i] == KEY_PRESSED)
				Key_Flag[i] |= KEY_HOLD;
			else
				Key_Flag[i] &= ~KEY_HOLD;

			if (CurrState[i] == KEY_PRESSED && PrevState[i] == KEY_UNPRESSED)
				Key_Flag[i] |= KEY_DOWN;

			if (CurrState[i] == KEY_UNPRESSED && PrevState[i] == KEY_PRESSED)
				Key_Flag[i] |= KEY_UP;

			if (S[i] == 0)
			{
				if (CurrState[i] == KEY_PRESSED)
				{
					Time[i] = KEY_TIME_LONG;
					S[i] = 1;
				}
			}
			else if (S[i] == 1)
			{
				if (CurrState[i] == KEY_UNPRESSED)
				{
					Time[i] = KEY_TIME_DOUBLE;
					S[i] = 2;
				}
				else if (Time[i] == 0)
				{
					Time[i] = KEY_TIME_REPEAT;
					Key_Flag[i] |= KEY_LONG;
					S[i] = 4;
				}
			}
			else if (S[i] == 2)
			{
				if (CurrState[i] == KEY_PRESSED)
				{
					Key_Flag[i] |= KEY_DOUBLE;
					S[i] = 3;
				}
				else if (Time[i] == 0)
				{
					Key_Flag[i] |= KEY_SINGLE;
					S[i] = 0;
				}
			}
			else if (S[i] == 3)
			{
				if (CurrState[i] == KEY_UNPRESSED)
					S[i] = 0;
			}
			else if (S[i] == 4)
			{
				if (CurrState[i] == KEY_UNPRESSED)
					S[i] = 0;
				else if (Time[i] == 0)
				{
					Time[i] = KEY_TIME_REPEAT;
					Key_Flag[i] |= KEY_REPEAT;
					S[i] = 4;
				}
			}
		}
	}
}
