#ifndef __BSP_SYSTICK_H
#define __BSP_SYSTICK_H

#include "stm32f10x.h"

void SysTick_Init(void);
void SysTick_Delay_us(uint32_t us);
void SysTick_Delay_Ms(uint32_t ms);

#endif /* __BSP_SYSTICK_H */
