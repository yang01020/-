#include "stm32f10x.h"
#include "bsp_beep.h"
#include "bsp_systick.h"

/**
  * @brief  主函数
  *         功能：驱动野火指南者开发板（STM32F103VET6）的蜂鸣器
  *               循环播放"两短一长"提示音
  *
  * 硬件：蜂鸣器 BEEP -> PA8，NPN(S8050) 驱动，高电平响
  */
int main(void)
{
    SysTick_Init();        /* 延时初始化 */
    BEEP_GPIO_Config();    /* 蜂鸣器 GPIO 初始化 */

    while (1)
    {
        BEEP_TwoShortOneLong();   /* 循环播放：短短长 */
    }
}

/*********************************************END OF FILE**********************/
