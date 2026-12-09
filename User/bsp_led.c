#include "bsp_led.h"
#include "bsp_systick.h"

/**
  * @brief  RGB 灯 GPIO 初始化
  *         PB5/PB0/PB1 推挽输出，默认输出高电平，三盏灯全灭
  */
void LED_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 使能 GPIOB 时钟 */
    RCC_APB2PeriphClockCmd(LED_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = LED_ALL_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_GPIO_PORT, &GPIO_InitStructure);

    /* 共阳极 LED：高电平熄灭 */
    LED_SetColor(LED_COLOR_OFF);
}

/**
  * @brief  设置 RGB 灯颜色
  * @param  color 颜色组合宏，例如 LED_COLOR_RED、LED_COLOR_YELLOW、LED_COLOR_WHITE
  */
void LED_SetColor(uint8_t color)
{
    /* 低电平点亮，高电平熄灭 */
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

/**
  * @brief  颜色循环演示
  *         红 -> 绿 -> 蓝 -> 红绿 -> 红蓝 -> 绿蓝 -> 红绿蓝(白)
  */
void LED_Color_Demo(void)
{
    LED_SetColor(LED_COLOR_RED);
    SysTick_Delay_Ms(LED_ON_MS);
    LED_SetColor(LED_COLOR_OFF);
    SysTick_Delay_Ms(LED_GAP_MS);

    LED_SetColor(LED_COLOR_GREEN);
    SysTick_Delay_Ms(LED_ON_MS);
    LED_SetColor(LED_COLOR_OFF);
    SysTick_Delay_Ms(LED_GAP_MS);

    LED_SetColor(LED_COLOR_BLUE);
    SysTick_Delay_Ms(LED_ON_MS);
    LED_SetColor(LED_COLOR_OFF);
    SysTick_Delay_Ms(LED_GAP_MS);

    LED_SetColor(LED_COLOR_YELLOW);       /* 红 + 绿 = 黄 */
    SysTick_Delay_Ms(LED_ON_MS);
    LED_SetColor(LED_COLOR_OFF);
    SysTick_Delay_Ms(LED_GAP_MS);

    LED_SetColor(LED_COLOR_MAGENTA);      /* 红 + 蓝 = 品红/紫 */
    SysTick_Delay_Ms(LED_ON_MS);
    LED_SetColor(LED_COLOR_OFF);
    SysTick_Delay_Ms(LED_GAP_MS);

    LED_SetColor(LED_COLOR_CYAN);         /* 绿 + 蓝 = 青 */
    SysTick_Delay_Ms(LED_ON_MS);
    LED_SetColor(LED_COLOR_OFF);
    SysTick_Delay_Ms(LED_GAP_MS);

    LED_SetColor(LED_COLOR_WHITE);        /* 红 + 绿 + 蓝 = 白 */
    SysTick_Delay_Ms(LED_ON_MS);
    LED_SetColor(LED_COLOR_OFF);
    SysTick_Delay_Ms(LED_GAP_MS);
}
