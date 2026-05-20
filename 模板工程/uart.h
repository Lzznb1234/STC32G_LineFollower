#ifndef __UART_H__
#define __UART_H__

#include "config.h"

void Uart_Init(void);
void Uart_SendByte(char dat);
void Uart_SendStr(char *p);
void Uart_Putc(char c);
char putchar(char c);
bit Uart_RecvAvailable(void);
char Uart_RecvByte(void);

#endif
