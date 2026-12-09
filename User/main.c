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
  */
int main(void)
{
    uint8_t color_index = 0;
    uint8_t led_enable  = 1;
    uint8_t beep_enable = 0;

    LED_GPIO_Config();
    BEEP_GPIO_Config();
    KEY_GPIO_Config();

    while (1)
    {
        /* K1：切换灯的显示状态 */
        if (KEY1_Scan())
        {
            led_enable = !led_enable;
            if (led_enable == 0)
            {
                LED_SetColor(LED_COLOR_OFF);
            }
        }

        /* K2：切换蜂鸣器状态 */
        if (KEY2_Scan())
        {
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

        /* 灯允许显示时，按软件节拍切换颜色 */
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
