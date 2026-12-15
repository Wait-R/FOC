/*
*********************************************************************************************************
*
*	模块名称 : UART 串口打印模块
*	文件名称 : bsp_uart_printf.c
*	版    本 : V1.0
*	说    明 : 重定向 printf 到 UART3，禁用半主机模式。
*	修改记录 :
*		版本号  日期         作者      说明
*		V1.0    2026-07-17  Rain      正式发布
*
*	Copyright (C), 2018-2030, Rain
*
*********************************************************************************************************
*/
#include "bsp_uart_printf.h"
#include "stdio.h"
#include "usart.h"

#if 1
#if (__ARMCC_VERSION >= 6010050)
__asm(".global __use_no_semihosting\n\t");
__asm(".global __ARM_use_no_argv \n\t");

#else
#pragma import(__use_no_semihosting)

struct __FILE
{
    int handle;
};

#endif

/**
 * @brief         半主机模式下的字符输出函数
 *
 * @details       在半主机模式被禁用时，重定义 _ttywrch 以避免链接错误。
 *                仅在 AC5/AC6 编译器下生效，配合 __use_no_semihosting 使用。
 *
 * @param[in]     ch      要输出的字符
 *
 * @return        返回输入的字符
 */
int _ttywrch(int ch)
{
    ch = ch;
    return ch;
}

/**
 * @brief         半主机模式下的退出函数
 *
 * @details       在半主机模式被禁用时，重定义 _sys_exit 以避免链接错误。
 *                仅用于防止链接时出现未定义符号的错误，内部不做实际操作。
 *
 * @param[in]     x       退出状态码
 *
 * @return        无
 */
void _sys_exit(int x)
{
    x = x;
}

/**
 * @brief         半主机模式下的命令字符串获取函数
 *
 * @details       在半主机模式被禁用时，重定义 _sys_command_string 以避免链接错误。
 *
 * @param[in]     cmd     命令字符串指针
 * @param[in]     len     命令字符串长度
 *
 * @return        始终返回 NULL
 */
char *_sys_command_string(char *cmd, int len)
{
    return NULL;
}

FILE __stdout;
#endif

/**
 * @brief         重定向 printf 输出的 fputc 函数
 *
 * @details       将标准输出重定向到 UART3，使 printf 能够通过串口发送数据。
 *                通过 HAL_UART_Transmit 阻塞方式发送。
 *
 * @param[in]     ch      要发送的字符
 * @param[in]     f       文件指针 (未使用，保留以匹配标准库原型)
 *
 * @return        返回已发送的字符值
 */
int fputc(int ch, FILE *f)
{
    HAL_UART_Transmit(&huart3, (uint8_t *)&ch, 1, 0x1FF);
    return ch;
}

/**
 * @brief         打印字节数组的内容
 *
 * @details       将数组中每个元素以字符形式通过 printf 发送，末尾追加 "\r\n"。
 *                适用于打印 ASCII 字符数组或调试信息。
 *
 * @param[in]     arr     要打印的字节数组
 * @param[in]     size    数组长度 (元素个数)
 *
 * @return        无
 */
void print_Array(uint8_t arr[], uint8_t size)
{
    for (int i = 0; i < size; i++)
    {
        printf("%c", arr[i]);
    }
    printf("\r\n");
}
