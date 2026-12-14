#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_delay.h"

/**
  * @brief  主函数
  *         功能：
  *         1. RGB 灯循环：红 -> 绿 -> 蓝 -> 红绿 -> 红蓝 -> 绿蓝
  *         2. K1：切换 RGB 灯循环显示 / 全部熄灭
  *         3. K2：切换蜂鸣器响 / 停
  *
  * 注意：本程序不使用 SysTick，也不使用 TIM 定时器。
  *       按键采用外部中断（EXTI），按下立即响应，不受灯延时阻塞。
  */

static uint8_t led_enable  = 1;
static uint8_t beep_enable = 0;

/* 处理按键中断置起的事件标志 */
static void KEY_Process(void)
{
    if (KEY1_GetFlag())
    {
        KEY1_ClearFlag();

        /* 主循环里消抖：中断已退出，延时不会卡住中断响应 */
        Soft_Delay_ms(20);

        led_enable = !led_enable;
        if (led_enable == 0)
        {
            LED_SetColor(LED_COLOR_OFF);
        }
    }

    if (KEY2_GetFlag())
    {
        KEY2_ClearFlag();

        /* 主循环里消抖 */
        Soft_Delay_ms(20);

        beep_enable = !beep_enable;
        if (beep_enable)
        {
            BEEP_ON();
        }
        else
        {
            BEEP_OFF();
        }
    }
}

int main(void)
{
    uint8_t color_index = 0;

    LED_GPIO_Config();
    BEEP_GPIO_Config();
    KEY_EXTI_Config();

    while (1)
    {
        /* 按键由中断捕捉，主循环只需检查标志，响应及时 */
        KEY_Process();

        if (led_enable)
        {
            LED_SetColor(LED_Color_Table[color_index]);
            Soft_Delay_ms(LED_STEP_MS);
            LED_SetColor(LED_COLOR_OFF);
            Soft_Delay_ms(100);

            color_index++;
            if (color_index >= 6)
            {
                color_index = 0;
            }
        }
        else
        {
            Soft_Delay_ms(10);
        }
    }
}

/*********************************************END OF FILE**********************/
