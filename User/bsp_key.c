#include "bsp_key.h"
#include "bsp_delay.h"

/*
 * 按键扫描：软件消抖，不使用任何定时器。
 * 检测到按下后等待松开，返回 1 表示一次有效按键。
 */
static uint8_t KEY_WaitRelease(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    uint16_t i;

    Soft_Delay_ms(20);                 /* 按下消抖 */
    if (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) != Bit_SET)
    {
        return 0;
    }

    i = 0;
    while (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == Bit_SET)
    {
        Soft_Delay_ms(5);
        i++;
        if (i > 1000)
        {
            break;                     /* 防止长按卡死 */
        }
    }

    Soft_Delay_ms(20);                 /* 松开消抖 */
    return 1;
}

uint8_t KEY1_Scan(void)
{
    if (KEY1_PRESSED())
    {
        return KEY_WaitRelease(KEY1_GPIO_PORT, KEY1_GPIO_PIN);
    }
    return 0;
}

uint8_t KEY2_Scan(void)
{
    if (KEY2_PRESSED())
    {
        return KEY_WaitRelease(KEY2_GPIO_PORT, KEY2_GPIO_PIN);
    }
    return 0;
}

void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK, ENABLE);

    /* KEY1/KEY2 外部已有 4.7K 下拉，这里配置浮空输入即可 */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_InitStructure.GPIO_Pin = KEY1_GPIO_PIN;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_GPIO_PIN;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);
}
