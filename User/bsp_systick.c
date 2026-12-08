#include "bsp_systick.h"

/*
 * 基于 SysTick 的延时，时钟源 HCLK/8。
 * 系统时钟 SystemCoreClock 由 system_stm32f10x.c 配置为 72MHz，
 * 此时 HCLK/8 = 9MHz，1us 对应 9 个计数。
 */
static uint32_t fac_us = 0;

/**
 * @brief  SysTick 初始化，须在系统时钟配置完成后调用
 */
void SysTick_Init(void)
{
    SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK_Div8);
    fac_us = SystemCoreClock / 8000000;   /* 72MHz -> 9 */
}

/**
 * @brief  微秒延时
 */
void SysTick_Delay_us(uint32_t us)
{
    uint32_t temp;

    SysTick->LOAD = (uint32_t)us * fac_us;
    SysTick->VAL  = 0x00;
    SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;          /* 启动 */

    do {
        temp = SysTick->CTRL;
    } while ((temp & 0x01) && !(temp & (1 << 16)));     /* 等待计数到 0 */

    SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;         /* 关闭 */
    SysTick->VAL  = 0x00;
}

/**
 * @brief  毫秒延时
 *         按 1ms 分段，避免 24 位重载寄存器溢出
 */
void SysTick_Delay_Ms(uint32_t ms)
{
    while (ms--)
    {
        SysTick_Delay_us(1000);
    }
}
