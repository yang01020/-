#include "bsp_delay.h"

/*
 * 72MHz 下的粗略软件延时。
 * 使用 volatile 防止编译器把空循环优化掉。
 */
void Soft_Delay_ms(uint16_t ms)
{
    volatile uint32_t i;
    volatile uint32_t j;

    for (i = 0; i < ms; i++)
    {
        for (j = 0; j < 9000; j++)
        {
            /* 空循环 */
        }
    }
}
