#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/*
 * 野火指南者开发板按键（原理图第2页 按键区域）：
 *   KEY1 -> PA0
 *   KEY2 -> PC13
 *
 * 按键另一端接 3V3，GPIO 侧有 4.7K 下拉到 GND，
 * 所以：按键松开 = 低电平，按键按下 = 高电平。
 */

#define KEY1_GPIO_PORT       GPIOA
#define KEY1_GPIO_CLK        RCC_APB2Periph_GPIOA
#define KEY1_GPIO_PIN        GPIO_Pin_0

#define KEY2_GPIO_PORT       GPIOC
#define KEY2_GPIO_CLK        RCC_APB2Periph_GPIOC
#define KEY2_GPIO_PIN        GPIO_Pin_13

#define KEY1_PRESSED()       (GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == Bit_SET)
#define KEY2_PRESSED()       (GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == Bit_SET)

/* 返回 1 表示检测到一次完整按下并松开 */
uint8_t KEY1_Scan(void);
uint8_t KEY2_Scan(void);

void KEY_GPIO_Config(void);

#endif /* __BSP_KEY_H */
