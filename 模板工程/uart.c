#include "uart.h"

#define RX_BUF_SIZE 64

static bit  tx_busy;
static char xdata rx_buf[RX_BUF_SIZE];
static char rx_wptr;
static char rx_rptr;

void Uart_Init(void)
{
    // P3.0 (TX) 推挽输出, P3.1 (RX) 准双向
    P3M0 |= 0x01; P3M1 &= ~0x01;
    P3M0 &= ~0x02; P3M1 &= ~0x02;

    // T2 作波特率发生器, 1T 模式, 115200bps
    S1BRT = 1;
    T2x12 = 1;
    // BRT = 65536 - (MAIN_Fosc / 4) / Baud
    T2L = (u8)(65536 - MAIN_Fosc / 4 / 115200);
    T2H = (u8)((65536 - MAIN_Fosc / 4 / 115200) >> 8);
    T2R = 1;

    SCON = 0x50;        // 模式1, 8位UART, 允许接收

    tx_busy = 0;
    rx_wptr = 0;
    rx_rptr = 0;

    ES = 1;             // 使能 UART1 中断
    TI = 1;             // 就绪
}

// 中断驱动发送（非阻塞）
void Uart_SendByte(char dat)
{
    while (tx_busy);
    tx_busy = 1;
    SBUF = dat;
}

// 发送字符串（非阻塞）
void Uart_SendStr(char *p)
{
    while (*p) {
        Uart_SendByte(*p++);
    }
}

// 阻塞式发送（printf 用），关闭 UART 中断避免与 ISR 抢 TI
void Uart_Putc(char c)
{
    ES = 0;
    SBUF = c;
    while (!TI);
    TI = 0;
    ES = 1;
}

// putchar: printf 底层依赖
char putchar(char c)
{
    Uart_Putc(c);
    return c;
}

// 检查接收缓冲区是否有数据
bit Uart_RecvAvailable(void)
{
    return (rx_wptr != rx_rptr);
}

// 从接收缓冲区取一个字节
char Uart_RecvByte(void)
{
    char c;
    while (rx_wptr == rx_rptr);     // 无数据则等待
    c = rx_buf[rx_rptr++];
    rx_rptr &= (RX_BUF_SIZE - 1);
    return c;
}

// UART1 中断服务
void Uart1_ISR(void) interrupt 4
{
    if (TI) {
        TI = 0;
        tx_busy = 0;
    }
    if (RI) {
        RI = 0;
        rx_buf[rx_wptr++] = SBUF;
        rx_wptr &= (RX_BUF_SIZE - 1);
    }
}
