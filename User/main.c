#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_systick.h"

/**
  * @brief  主函数
  *         功能：驱动野火指南者开发板（STM32F103VET6）的 RGB 灯
  *               循环显示：红、绿、蓝、红绿、红蓝、绿蓝、白
  *
  * 硬件：LED_R -> PB5，LED_G -> PB0，LED_B -> PB1
  *       三个 LED 共阳极接 3V3，GPIO 低电平点亮
  */
int main(void)
{
    SysTick_Init();      /* 延时初始化 */
    LED_GPIO_Config();   /* RGB 灯 GPIO 初始化，默认全灭 */

    while (1)
    {
        LED_Color_Demo();
    }
}

/*********************************************END OF FILE**********************/
