#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"

/*
 * USART1 串口驱动：PA9 = TX，PA10 = RX，115200-8-N-1。
 * 使用接收中断实现"打一个字符回显一个字符"。
 * 不使用任何定时器。
 */
void USART1_Init(void);
void USART1_SendByte(uint8_t byte);
void USART1_SendString(const char *str);

#endif /* __BSP_USART_H */
