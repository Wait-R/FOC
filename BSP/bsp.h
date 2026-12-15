/*
*********************************************************************************************************
*
*	模块名称 : BSP 模块 (For STM32G474)
*	文件名称 : bsp.h
*	版    本 : V1.0
*	说    明 : 汇集底层硬件头文件，每个 .c 文件只需 #include "bsp.h" 即可包含所有功能模块。
*			   bsp = Board Support Package 板级支持包
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-06-30   Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/

#ifndef _BSP_H_
#define _BSP_H_

/** @brief 硬件版本号 */
#define HARDWARE_VERSION "V1.0.0"
/** @brief 软件版本号 */
#define SOFTWARE_VERSION "V1.0.0"

/** @brief 是否使用 FreeRTOS (0: 裸机, 1: FreeRTOS) */
#define USE_FreeRTOS 0

#if USE_FreeRTOS == 1
#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h"
#include "queue.h"
#include "semphr.h"
#include "cmsis_os.h"
#define DISABLE_INT() taskENTER_CRITICAL()
#define ENABLE_INT()  taskEXIT_CRITICAL()
#else
#define DISABLE_INT() __set_PRIMASK(1)
#define ENABLE_INT()  __set_PRIMASK(0)
#endif

#include "main.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

//#include "adc.h"
//#include "tim.h"
//#include "spi.h"
//#include "usart.h"
//#include "iwdg.h"

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif

/* ---- BSP 子模块 ---- */
#include "bsp_gpio_key.h"
//#include "bsp_adc.h"
//#include "bsp_adc_ntc.h"
//#include "bsp_adc_vbus.h"
//#include "bsp_adc_adj.h"
//#include "bsp_spi_mt6701.h"

/* ---- 外部组件 ---- */
//#include "usb_device.h"
//#include "usbd_cdc_if.h"
//#include "shell_port.h"
//#include "shell.h"
//#include "uartShell.h"
//#include "vofa_puls.h"
//#include "dwt.h"
//#include "arm_math.h"
//#include "elog.h"
//#include "myfoc.h"

void bsp_Init(void);
void bsp_Idle(void);
void bsp_RunPer10ms(void);
void bsp_RunPer100ms(void);
void bsp_RunPer1000ms(void);

#endif

/************************************ END OF FILE ************************************/
