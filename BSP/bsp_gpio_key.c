/*
*********************************************************************************************************
*
*	模块名称 : GPIO 按键模块
*	文件名称 : bsp_gpio_key.c
*	版    本 : V1.1
*	说    明 : 四路按键 (SW1~SW4) 的状态机扫描，支持单击/双击/长按/连发。
*	           Key_Tick() 由 bsp_RunPer10ms() 每 10ms 调用一次，周期见 KEY_TICK_MS。
*	           所有时间参数以 ms 书写，由 KEY_MS_TO_TICKS() 在编译期换算成节拍数；
*	           以后若扫描周期再变，只改 KEY_TICK_MS 即可，不必逐个换算常数。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布（按 1ms 节拍设计）
*		V1.1    2026-12-08  --        去掉 1ms 任务改用 10ms 节拍；时间常数改为 ms 换算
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

/** @brief Key_Tick() 的调用周期 (ms)，必须与 bsp_RunPer10ms() 的周期一致 */
#define KEY_TICK_MS 10

/** @brief 把 ms 换算成节拍数；向上取整，避免小于一个节拍的参数被算成 0 */
#define KEY_MS_TO_TICKS(ms) (((ms) + (KEY_TICK_MS) - 1) / (KEY_TICK_MS))

/** @brief 双击窗口: 释放后 200ms 内再次按下判为双击 (10ms 节拍 -> 20 tick) */
#define KEY_TIME_DOUBLE KEY_MS_TO_TICKS(200)
/** @brief 长按门限: 持续按下满 1000ms 触发 KEY_LONG (10ms 节拍 -> 100 tick) */
#define KEY_TIME_LONG   KEY_MS_TO_TICKS(1000)
/** @brief 连发间隔: 长按成立后每 100ms 触发一次 KEY_REPEAT (10ms 节拍 -> 10 tick) */
#define KEY_TIME_REPEAT KEY_MS_TO_TICKS(100)

/** @brief 引脚采样周期 (ms): 状态机每隔这么久才判决一次电平 */
#define KEY_SAMPLE_MS    20
/** @brief 引脚采样分频值 (节拍数)，10ms 节拍下等于 2 */
#define KEY_SAMPLE_TICKS KEY_MS_TO_TICKS(KEY_SAMPLE_MS)

/** @brief 各按键的事件标志寄存器 */
uint8_t Key_Flag[KEY_COUNT];

/**
 * @brief         获取指定按键的当前物理状态
 *
 * @details       直接读取对应按键的 GPIO 引脚电平，按键按下为低电平，本函数不做任何滤波。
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
 *                KEY_HOLD 标志保持不清除 (需持续监测)，其余标志读到后自动清除。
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
 * @brief         按键状态机扫描处理函数，需每 10ms 定时调用
 *
 * @details       时间基准 (10ms 节拍下的实际行为):
 *                - Time[] 每个节拍减 1，一个节拍 = KEY_TICK_MS = 10ms。
 *                  KEY_TIME_* 由 ms 换算而来，所以它们代表的仍是 200/1000/100ms。
 *                - 引脚电平并非每个节拍都读，而是每 KEY_SAMPLE_TICKS 个节拍
 *                  (即 20ms) 才读一次并推进状态机。机械按键的抖动尖峰大多短于
 *                  20ms，落在两次采样之间的抖动不会造成误判。
 *                - Time[] 减到 0 后保持为 0，不会变负。因此即使状态机每 2 个节拍
 *                  才判决一次，也不会漏掉 Time[] 归零的时刻，最大附加延迟 10ms。
 *                - 由于 KEY_TIME_DOUBLE / LONG / REPEAT 换算后都是偶数 tick
 *                  (20 / 100 / 10)，与 2 tick 的采样分频整除，不会累积漂移。
 *
 *                检测的事件:
 *                - KEY_DOWN:   按下瞬间（采样点上由松开变按下）
 *                - KEY_UP:     释放瞬间（采样点上由按下变松开）
 *                - KEY_HOLD:   持续按下（每个采样点实时刷新，不清除）
 *                - KEY_SINGLE: 单击（释放后 200ms 内没有再次按下）
 *                - KEY_DOUBLE: 双击（释放后 200ms 内再次按下）
 *                - KEY_LONG:   长按（持续按下满 1000ms）
 *                - KEY_REPEAT: 连发（长按成立后每 100ms 触发一次）
 *                事件标志存放在 Key_Flag[n] 中，由 Key_Check() 读取并清除。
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

	/* 每个节拍 (10ms) 把各按键的剩余时间减 1；减到 0 后保持为 0 */
	for (i = 0; i < KEY_COUNT; i++)
	{
		if (Time[i] > 0)
			Time[i]--;
	}

	/* 采样分频: 累计满 KEY_SAMPLE_TICKS 个节拍 (20ms) 才做一次电平判决 */
	Count++;
	if (Count >= KEY_SAMPLE_TICKS)
	{
		Count = 0;

		for (i = 0; i < KEY_COUNT; i++)
		{
			PrevState[i] = CurrState[i];
			CurrState[i] = Key_GetState(i);

			/* KEY_HOLD 跟随采样点实时置位/清零 */
			if (CurrState[i] == KEY_PRESSED)
				Key_Flag[i] |= KEY_HOLD;
			else
				Key_Flag[i] &= ~KEY_HOLD;

			/* 边沿检测 */
			if (CurrState[i] == KEY_PRESSED && PrevState[i] == KEY_UNPRESSED)
				Key_Flag[i] |= KEY_DOWN;

			if (CurrState[i] == KEY_UNPRESSED && PrevState[i] == KEY_PRESSED)
				Key_Flag[i] |= KEY_UP;

			/* 状态机: 0=空闲 1=按下计时 2=等第二次按下 3=双击已成立 4=长按/连发中 */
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
