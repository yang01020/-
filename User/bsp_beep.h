#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

#include "stm32f10x.h"

/*
 * 蜂鸣器硬件连接（野火指南者原理图 2020-05-06 第3页）：
 *   控制网络 BEEP -> PA8
 *   驱动管 Q4 = S8050（NPN），发射极接地，集电极接蜂鸣器到 3V3，
 *   基极经 1K 电阻接 PA8，IN4148 为续流保护二极管。
 *   所以：PA8 高电平 -> 三极管导通 -> 蜂鸣器响
 *         PA8 低电平 -> 三极管截止 -> 蜂鸣器关闭
 */

/* ---------- 引脚配置 ---------- */
#define BEEP_GPIO_PORT     GPIOA
#define BEEP_GPIO_CLK      RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN      GPIO_Pin_8

/* ---------- 电平控制（NPN：高电平响） ---------- */
#define BEEP_ON()          GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()         GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

/* ---------- 两短一长时序参数，单位 ms，可自行修改 ---------- */
#define BEEP_SHORT_MS      200    /* 短音响 200ms */
#define BEEP_GAP_MS        200    /* 每次响之间的间隔 200ms */
#define BEEP_LONG_MS       600    /* 长音响 600ms */
#define BEEP_LOOP_GAP_MS   1000   /* 一轮结束后的停顿 1000ms */

/* ---------- 函数声明 ---------- */
void BEEP_GPIO_Config(void);
void BEEP_Beep(uint32_t ms);
void BEEP_TwoShortOneLong(void);

#endif /* __BSP_BEEP_H */
