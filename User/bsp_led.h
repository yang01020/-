#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

/*
 * 野火指南者开发板 RGB 灯硬件连接（原理图第2页 LED 区域）：
 *   LED_R -> PB5    低电平点亮
 *   LED_G -> PB0    低电平点亮
 *   LED_B -> PB1    低电平点亮
 *
 * 三个 LED 的公共端接 3V3，属于共阳极接法：
 *   GPIO 输出低电平 -> LED 导通点亮
 *   GPIO 输出高电平 -> LED 截止熄灭
 */

/* ---------- 引脚配置 ---------- */
#define LED_GPIO_PORT        GPIOB
#define LED_GPIO_CLK         RCC_APB2Periph_GPIOB

#define LED_R_GPIO_PIN       GPIO_Pin_5
#define LED_G_GPIO_PIN       GPIO_Pin_0
#define LED_B_GPIO_PIN       GPIO_Pin_1
#define LED_ALL_GPIO_PIN     (LED_R_GPIO_PIN | LED_G_GPIO_PIN | LED_B_GPIO_PIN)

/* ---------- 单灯控制：低电平亮 ---------- */
#define LED_R_ON()           GPIO_ResetBits(LED_GPIO_PORT, LED_R_GPIO_PIN)
#define LED_R_OFF()          GPIO_SetBits(LED_GPIO_PORT, LED_R_GPIO_PIN)

#define LED_G_ON()           GPIO_ResetBits(LED_GPIO_PORT, LED_G_GPIO_PIN)
#define LED_G_OFF()          GPIO_SetBits(LED_GPIO_PORT, LED_G_GPIO_PIN)

#define LED_B_ON()           GPIO_ResetBits(LED_GPIO_PORT, LED_B_GPIO_PIN)
#define LED_B_OFF()          GPIO_SetBits(LED_GPIO_PORT, LED_B_GPIO_PIN)

/* ---------- 颜色组合 ---------- */
#define LED_COLOR_OFF        0x00u
#define LED_COLOR_RED        0x01u
#define LED_COLOR_GREEN      0x02u
#define LED_COLOR_BLUE       0x04u
#define LED_COLOR_YELLOW     (LED_COLOR_RED | LED_COLOR_GREEN)
#define LED_COLOR_MAGENTA    (LED_COLOR_RED | LED_COLOR_BLUE)
#define LED_COLOR_CYAN       (LED_COLOR_GREEN | LED_COLOR_BLUE)
#define LED_COLOR_WHITE      (LED_COLOR_RED | LED_COLOR_GREEN | LED_COLOR_BLUE)

/* ---------- 演示时间参数 ---------- */
#define LED_ON_MS            1000u    /* 每种颜色保持 1000ms */
#define LED_GAP_MS           200u     /* 每次切换之间熄灭 200ms */

/* ---------- 函数声明 ---------- */
void LED_GPIO_Config(void);
void LED_SetColor(uint8_t color);
void LED_Color_Demo(void);

#endif /* __BSP_LED_H */
