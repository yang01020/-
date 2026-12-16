#ifndef __BSP_SYSTICK_H
#define __BSP_SYSTICK_H

#include "stm32f10x.h"

/*
 * SysTick 精准时基：SystemCoreClock=72MHz，1ms 中断一次。
 * 供主循环读取毫秒数，实现精准 500ms 定时（非阻塞）。
 */
void SysTick_Init(void);
uint32_t SysTick_GetMs(void);

#endif /* __BSP_SYSTICK_H */
