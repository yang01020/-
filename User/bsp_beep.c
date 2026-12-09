#include "bsp_beep.h"
#include "bsp_systick.h"

/**
 * @brief  蜂鸣器 GPIO 初始化
 *         PA8 推挽输出，上电默认关闭
 */
void BEEP_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 使能 GPIOA 时钟 */
    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;   /* 推挽输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    BEEP_OFF();   /* 默认关闭蜂鸣器 */
}

/**
 * @brief  蜂鸣器响指定时长
 * @param  ms 响的时长，单位 ms
 */
void BEEP_Beep(uint32_t ms)
{
    BEEP_ON();
    SysTick_Delay_Ms(ms);
    BEEP_OFF();
}

/**
 * @brief  标准 SOS 求救信号：三短三长三短（共 9 声）
 *         滴-滴-滴  嘟——嘟——嘟——  滴-滴-滴
 *         时序参数在 bsp_beep.h 中用宏定义，可按需修改
 */
void BEEP_SOS(void)
{
    /* 三短：S */
    BEEP_Beep(BEEP_SHORT_MS);
    SysTick_Delay_Ms(BEEP_GAP_MS);

    BEEP_Beep(BEEP_SHORT_MS);
    SysTick_Delay_Ms(BEEP_GAP_MS);

    BEEP_Beep(BEEP_SHORT_MS);
    SysTick_Delay_Ms(BEEP_GAP_MS);

    /* 三长：O */
    BEEP_Beep(BEEP_LONG_MS);
    SysTick_Delay_Ms(BEEP_GAP_MS);

    BEEP_Beep(BEEP_LONG_MS);
    SysTick_Delay_Ms(BEEP_GAP_MS);

    BEEP_Beep(BEEP_LONG_MS);
    SysTick_Delay_Ms(BEEP_GAP_MS);

    /* 三短：S */
    BEEP_Beep(BEEP_SHORT_MS);
    SysTick_Delay_Ms(BEEP_GAP_MS);

    BEEP_Beep(BEEP_SHORT_MS);
    SysTick_Delay_Ms(BEEP_GAP_MS);

    BEEP_Beep(BEEP_SHORT_MS);
    SysTick_Delay_Ms(BEEP_LOOP_GAP_MS);
}
