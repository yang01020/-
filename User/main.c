#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_usart.h"
#include "bsp_systick.h"
#include "bsp_dht11.h"
#include <stdio.h>

/**
  * @brief  主函数
  *         功能：
  *         1. RGB 灯循环：红 -> 绿 -> 蓝 -> 红绿 -> 红蓝 -> 绿蓝
  *            （用 SysTick 精准 500ms 定时切换，非阻塞）
  *         2. 串口命令：1=灯亮(固定白)  2=灯灭  3=蜂鸣器响  4=蜂鸣器灭
  *         3. 按键保留：K1 切换 灯循环/熄灭；K2 切换 蜂鸣器响/停
  *         4. USART1：115200-8-N-1，打字回显，上电每 2 秒重复打印提示
  *         5. DHT11 温湿度：PE6，每 2 秒通过串口打印温湿度到调试助手
  *
  * 注意：定时使用 SysTick（1ms 精准时基），不使用 TIM 定时器。
  */

/* LED 工作模式 */
#define LED_MODE_CYCLE   0u   /* 500ms 循环变色 */
#define LED_MODE_FIXED   1u   /* 固定亮一个颜色（白） */
#define LED_MODE_OFF     2u   /* 熄灭 */

static uint8_t led_mode = LED_MODE_CYCLE;
static uint8_t beep_enable = 0;

/* 打印提示信息 */
static void USART1_PrintInfo(void)
{
    USART1_SendString("\r\n==== Talk00E USART1 RXNE interrupt echo ====\r\n");
    USART1_SendString("Build 115200-8-N-1, Type a char, MCU echoes it back.\r\n");
    USART1_SendString("CMD: 1=LED on  2=LED off  3=BEEP on  4=BEEP off\r\n");
    USART1_SendString("DHT11: Temp/Humi prints every 2s.\r\n");
    USART1_SendString("#2021\r\n");
}

/* 处理按键（外部中断置起的标志） */
static void KEY_Process(void)
{
    if (KEY1_GetFlag())
    {
        KEY1_ClearFlag();
        if (led_mode == LED_MODE_OFF)
        {
            led_mode = LED_MODE_CYCLE;      /* 灭 -> 恢复循环 */
        }
        else
        {
            led_mode = LED_MODE_OFF;        /* 亮 -> 熄灭 */
            LED_SetColor(LED_COLOR_OFF);
        }
    }

    if (KEY2_GetFlag())
    {
        KEY2_ClearFlag();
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

/* 处理串口命令 1/2/3/4 */
static void CMD_Process(void)
{
    uint8_t cmd = USART1_GetCmd();
    if (cmd == 0)
    {
        return;
    }

    switch (cmd)
    {
        case '1':                            /* 灯亮：固定白色 */
            led_mode = LED_MODE_FIXED;
            LED_SetColor(LED_COLOR_WHITE);
            break;

        case '2':                            /* 灯灭 */
            led_mode = LED_MODE_OFF;
            LED_SetColor(LED_COLOR_OFF);
            break;

        case '3':                            /* 蜂鸣器响 */
            beep_enable = 1;
            BEEP_ON();
            break;

        case '4':                            /* 蜂鸣器灭 */
            beep_enable = 0;
            BEEP_OFF();
            break;

        default:
            break;
    }
}

/* 每 2 秒读取一次 DHT11，并通过 USART1 打印到串口调试助手 */
static void SENSOR_Process(void)
{
    uint8_t humi_int, humi_dec, temp_int, temp_dec;
    char buf[80];

    if (DHT11_Read(&humi_int, &humi_dec, &temp_int, &temp_dec) == 0)
    {
        sprintf(buf, "DHT11: Temp=%d.%d C, Humi=%d.%d %%RH\r\n",
                (int)temp_int, (int)temp_dec, (int)humi_int, (int)humi_dec);
    }
    else
    {
        sprintf(buf, "DHT11: read error, check PE6 wiring\r\n");
    }

    USART1_SendString(buf);
}

int main(void)
{
    uint8_t  color_index = 0;
    uint32_t led_tick = 0;      /* 上次换色时刻 */
    uint32_t print_tick = 0;    /* 上次打印时刻 */
    uint32_t sensor_tick = 0;   /* 上次读取温湿度时刻 */

    LED_GPIO_Config();
    BEEP_GPIO_Config();
    KEY_EXTI_Config();
    USART1_Init();
    SysTick_Init();
    DHT11_Init();

    /* 上电先显示第一个颜色 */
    LED_SetColor(LED_Color_Table[0]);
    led_tick = SysTick_GetMs();

    /* 上电打印提示 */
    USART1_PrintInfo();
    print_tick = SysTick_GetMs();
    sensor_tick = SysTick_GetMs();

    while (1)
    {
        KEY_Process();
        CMD_Process();

        /* SysTick 精准 500ms 切换颜色（只在循环模式下） */
        if (led_mode == LED_MODE_CYCLE)
        {
            if (SysTick_GetMs() - led_tick >= 500)
            {
                led_tick = SysTick_GetMs();
                color_index++;
                if (color_index >= 6)
                {
                    color_index = 0;
                }
                LED_SetColor(LED_Color_Table[color_index]);
            }
        }

        /* 每 2 秒重复打印一次提示 */
        if (SysTick_GetMs() - print_tick >= 2000)
        {
            print_tick = SysTick_GetMs();
            USART1_PrintInfo();
        }

        /* 每 2 秒读取一次 DHT11 温湿度并打印 */
        if (SysTick_GetMs() - sensor_tick >= 2000)
        {
            sensor_tick = SysTick_GetMs();
            SENSOR_Process();
        }
    }
}

/*********************************************END OF FILE**********************/
