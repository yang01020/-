#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"

/*
 * USART1 串口驱动：PA9 = TX，PA10 = RX，115200-8-N-1。
 * 使用接收中断回显字符，并识别控制命令：
 *   '1' -> RGB 灯亮（固定白色）
 *   '2' -> RGB 灯灭
 *   '3' -> 蜂鸣器响
 *   '4' -> 蜂鸣器灭
 */
void USART1_Init(void);
void USART1_SendByte(uint8_t byte);
void USART1_SendString(const char *str);

/* 取走最近收到的命令字符（'1'~'4'），没有则返回 0 */
uint8_t USART1_GetCmd(void);

#endif /* __BSP_USART_H */
