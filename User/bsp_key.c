#include "bsp_key.h"
#include "bsp_delay.h"

/* 按键事件标志：中断里置 1，主循环读取后清零 */
static volatile uint8_t s_key1_flag = 0;
static volatile uint8_t s_key2_flag = 0;

uint8_t KEY1_GetFlag(void)  { return s_key1_flag; }
void    KEY1_ClearFlag(void) { s_key1_flag = 0; }
uint8_t KEY2_GetFlag(void)  { return s_key2_flag; }
void    KEY2_ClearFlag(void) { s_key2_flag = 0; }

/*
 * 外部中断初始化：按键按下（上升沿）触发中断。
 * 不使用任何定时器。
 */
void KEY_EXTI_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 打开 GPIO 与 AFIO 时钟 */
    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK | RCC_APB2Periph_AFIO, ENABLE);

    /* GPIO 浮空输入（外部已有 4.7K 下拉） */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_InitStructure.GPIO_Pin = KEY1_GPIO_PIN;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_GPIO_PIN;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);

    /* 优先级分组：2 位抢占 + 2 位响应 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    /* KEY1: PA0 -> EXTI0，上升沿触发 */
    GPIO_EXTILineConfig(KEY1_GPIO_PORT_SRC, KEY1_GPIO_PIN_SRC);
    EXTI_InitStructure.EXTI_Line    = KEY1_EXTI_LINE;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel                   = KEY1_EXTI_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* KEY2: PC13 -> EXTI13，上升沿触发 */
    GPIO_EXTILineConfig(KEY2_GPIO_PORT_SRC, KEY2_GPIO_PIN_SRC);
    EXTI_InitStructure.EXTI_Line    = KEY2_EXTI_LINE;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel                   = KEY2_EXTI_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

/*
 * 中断服务函数：只记录"按下了"这个事件，立刻退出。
 * 不在中断里做延时、不读电平，这样即使很短的点击也不会被丢掉，
 * 也不会把主循环卡住。消抖放到主循环里做。
 */
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY1_EXTI_LINE) != RESET)
    {
        s_key1_flag = 1;                         /* 只记事件 */
        EXTI_ClearITPendingBit(KEY1_EXTI_LINE);  /* 清中断标志 */
    }
}

/* KEY2 中断服务函数（EXTI10~15 共用） */
void EXTI15_10_IRQHandler(void)
{
    if (EXTI_GetITStatus(KEY2_EXTI_LINE) != RESET)
    {
        s_key2_flag = 1;                         /* 只记事件 */
        EXTI_ClearITPendingBit(KEY2_EXTI_LINE);  /* 清中断标志 */
    }
}

/*
 * 以下保留原来的轮询扫描接口（软件消抖，不用定时器），
 * 主循环已改用中断方式，这两个函数仅备用。
 */
static uint8_t KEY_WaitRelease(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    uint16_t i;

    Soft_Delay_ms(20);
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
            break;
        }
    }

    Soft_Delay_ms(20);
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

    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;

    GPIO_InitStructure.GPIO_Pin = KEY1_GPIO_PIN;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_GPIO_PIN;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);
}
