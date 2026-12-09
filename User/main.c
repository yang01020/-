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
  *       延时期间每 5ms 扫描一次按键，短按即可响应。
  */

static uint8_t led_enable  = 1;
static uint8_t beep_enable = 0;

/* 处理一次按键：检测到完整按下后切换对应状态 */
static void KEY_Process(void)
{
    if (KEY1_Scan())
    {
        led_enable = !led_enable;
        if (led_enable == 0)
        {
            LED_SetColor(LED_COLOR_OFF);
        }
    }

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
}

/*
 * 边等边扫键：把 ms 毫秒拆成 5ms 的小段，
 * 每小段扫一次按键，保证短按也能被检测到。
 */
static void Delay_With_KeyScan(uint16_t ms)
{
    while (ms >= 5)
    {
        KEY_Process();
        Soft_Delay_ms(5);
        ms -= 5;
    }
    if (ms > 0)
    {
        Soft_Delay_ms(ms);
    }
}

int main(void)
{
    uint8_t color_index = 0;

    LED_GPIO_Config();
    BEEP_GPIO_Config();
    KEY_GPIO_Config();

    while (1)
    {
        KEY_Process();

        if (led_enable)
        {
            LED_SetColor(LED_Color_Table[color_index]);
            Delay_With_KeyScan(LED_STEP_MS);
            LED_SetColor(LED_COLOR_OFF);
            Delay_With_KeyScan(100);

            color_index++;
            if (color_index >= 6)
            {
                color_index = 0;
            }
        }
        else
        {
            Delay_With_KeyScan(10);
        }
    }
}

/*********************************************END OF FILE**********************/
