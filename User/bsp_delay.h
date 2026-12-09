#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H

#include "stm32f10x.h"

/*
 * 软件延时，不使用 SysTick、不使用 TIM 定时器。
 * 仅用于按键消抖和灯光演示节奏，不用于精确定时。
 */
void Soft_Delay_ms(uint16_t ms);

#endif /* __BSP_DELAY_H */
