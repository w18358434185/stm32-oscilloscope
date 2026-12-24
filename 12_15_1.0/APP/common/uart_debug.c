/*
 * uart_debug.c
 *
 *  Created on: Dec 24, 2026
 *      Author: wzw
 */

#include "uart_debug.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "main.h"


#define DEBUG_UART_HANDLE	&huart1
#define	UART_TX_TIMEOUT		100
#define	UART_BUF_SIZE		64

extern UART_HandleTypeDef huart1;

void Uart_Printf(const char*fmt,...)
{
	char buf[UART_BUF_SIZE];
	va_list ap;
	va_start(ap,fmt);
	vsnprintf(buf,UART_BUF_SIZE,fmt,ap);
	va_end(ap);
	uint16_t len=strlen(buf);
	HAL_UART_Transmit(DEBUG_UART_HANDLE,(uint8_t*)buf,len,UART_TX_TIMEOUT);
}
