#include "bsp_led.h"

/*
 * 红 -> 绿 -> 蓝 -> 红绿(黄) -> 红蓝(品红) -> 绿蓝(青)
 * 按本次要求，不加入白灯循环。
 */
const uint8_t LED_Color_Table[6] =
{
    LED_COLOR_RED,
    LED_COLOR_GREEN,
    LED_COLOR_BLUE,
    LED_COLOR_YELLOW,
    LED_COLOR_MAGENTA,
    LED_COLOR_CYAN
};

void LED_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(LED_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = LED_ALL_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_GPIO_PORT, &GPIO_InitStructure);

    LED_SetColor(LED_COLOR_OFF);
}

void LED_SetColor(uint8_t color)
{
    if (color & LED_COLOR_RED)
    {
        LED_R_ON();
    }
    else
    {
        LED_R_OFF();
    }

    if (color & LED_COLOR_GREEN)
    {
        LED_G_ON();
    }
    else
    {
        LED_G_OFF();
    }

    if (color & LED_COLOR_BLUE)
    {
        LED_B_ON();
    }
    else
    {
        LED_B_OFF();
    }
}
