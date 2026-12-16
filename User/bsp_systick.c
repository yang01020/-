#include "bsp_systick.h"

/*
 * SysTick 精准时基：
 *   SystemCoreClock = 72MHz，SysTick_Config(72000) => 1ms 中断一次。
 *   中断里只累加计数器，主循环用 SysTick_GetMs() 算时间差，
 *   不阻塞、不占用软件空转，实现精准 500ms 定时。
 *
 * 注意：SysTick_Handler 放在本文件（工程的 stm32f10x_it.c 未参与编译）。
 */
static volatile uint32_t s_ms = 0;

void SysTick_Init(void)
{
    /* 配置 1ms 中断；返回非 0 表示失败（ticks 超出 24 位） */
    if (SysTick_Config(SystemCoreClock / 1000) != 0)
    {
        while (1);
    }

    /* SysTick 中断优先级设为最高，保证定时精准 */
    NVIC_SetPriority(SysTick_IRQn, 0);
}

/* SysTick 1ms 中断服务函数 */
void SysTick_Handler(void)
{
    s_ms++;
}

/* 读取自启动以来的毫秒数 */
uint32_t SysTick_GetMs(void)
{
    return s_ms;
}

/*********************************************END OF FILE**********************/
