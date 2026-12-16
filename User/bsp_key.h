#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/*
 * 野火指南者开发板按键（原理图第2页 按键区域）：
 *   KEY1 -> PA0  -> EXTI0
 *   KEY2 -> PC13 -> EXTI13
 *
 * 按键另一端接 3V3，GPIO 侧有 4.7K 下拉到 GND，
 * 所以：按键松开 = 低电平，按键按下 = 高电平（上升沿触发中断）。
 */

#define KEY1_GPIO_PORT       GPIOA
#define KEY1_GPIO_CLK        RCC_APB2Periph_GPIOA
#define KEY1_GPIO_PIN        GPIO_Pin_0
#define KEY1_GPIO_PORT_SRC   GPIO_PortSourceGPIOA
#define KEY1_GPIO_PIN_SRC    GPIO_PinSource0
#define KEY1_EXTI_LINE       EXTI_Line0
#define KEY1_EXTI_IRQn       EXTI0_IRQn

#define KEY2_GPIO_PORT       GPIOC
#define KEY2_GPIO_CLK        RCC_APB2Periph_GPIOC
#define KEY2_GPIO_PIN        GPIO_Pin_13
#define KEY2_GPIO_PORT_SRC   GPIO_PortSourceGPIOC
#define KEY2_GPIO_PIN_SRC    GPIO_PinSource13
#define KEY2_EXTI_LINE       EXTI_Line13
#define KEY2_EXTI_IRQn       EXTI15_10_IRQn

#define KEY1_PRESSED()       (GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == Bit_SET)
#define KEY2_PRESSED()       (GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == Bit_SET)

/* 外部中断方式：初始化 EXTI，按键按下后置位标志 */
void KEY_EXTI_Config(void);

/* 读取按键事件标志（1 = 有一次按下），主循环处理后调用 Clear 清除 */
uint8_t KEY1_GetFlag(void);
void    KEY1_ClearFlag(void);
uint8_t KEY2_GetFlag(void);
void    KEY2_ClearFlag(void);

/* 保留轮询扫描接口（软件消抖，不用定时器） */
uint8_t KEY1_Scan(void);
uint8_t KEY2_Scan(void);
void    KEY_GPIO_Config(void);

#endif /* __BSP_KEY_H */
