#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

/*
 * 野火指南者开发板 RGB 灯硬件连接（原理图第2页 LED 区域）：
 *   LED_R -> PB5    低电平点亮
 *   LED_G -> PB0    低电平点亮
 *   LED_B -> PB1    低电平点亮
 *
 * 公共端接 3V3：GPIO 输出低电平亮，高电平灭。
 */

#define LED_GPIO_PORT        GPIOB
#define LED_GPIO_CLK         RCC_APB2Periph_GPIOB

#define LED_R_GPIO_PIN       GPIO_Pin_5
#define LED_G_GPIO_PIN       GPIO_Pin_0
#define LED_B_GPIO_PIN       GPIO_Pin_1
#define LED_ALL_GPIO_PIN     (LED_R_GPIO_PIN | LED_G_GPIO_PIN | LED_B_GPIO_PIN)

#define LED_R_ON()           GPIO_ResetBits(LED_GPIO_PORT, LED_R_GPIO_PIN)
#define LED_R_OFF()          GPIO_SetBits(LED_GPIO_PORT, LED_R_GPIO_PIN)
#define LED_G_ON()           GPIO_ResetBits(LED_GPIO_PORT, LED_G_GPIO_PIN)
#define LED_G_OFF()          GPIO_SetBits(LED_GPIO_PORT, LED_G_GPIO_PIN)
#define LED_B_ON()           GPIO_ResetBits(LED_GPIO_PORT, LED_B_GPIO_PIN)
#define LED_B_OFF()          GPIO_SetBits(LED_GPIO_PORT, LED_B_GPIO_PIN)

#define LED_COLOR_OFF        0x00u
#define LED_COLOR_RED        0x01u
#define LED_COLOR_GREEN      0x02u
#define LED_COLOR_BLUE       0x04u
#define LED_COLOR_YELLOW     (LED_COLOR_RED | LED_COLOR_GREEN)
#define LED_COLOR_MAGENTA    (LED_COLOR_RED | LED_COLOR_BLUE)
#define LED_COLOR_CYAN       (LED_COLOR_GREEN | LED_COLOR_BLUE)
#define LED_COLOR_WHITE      (LED_COLOR_RED | LED_COLOR_GREEN | LED_COLOR_BLUE)

/* 每一步保持时间，软件延时使用，不依赖计时器 */
#define LED_STEP_MS          500u

extern const uint8_t LED_Color_Table[6];

void LED_GPIO_Config(void);
void LED_SetColor(uint8_t color);

#endif /* __BSP_LED_H */
