#include "bsp_dht11.h"

/*
 * DHT11 单总线驱动
 *   DATA = PE6，外部 4.7K 上拉到 3V3
 *   不占用 TIM 定时器，微秒延时用 Cortex-M3 DWT 周期计数器实现
 *   SystemCoreClock = 72MHz 时 1us = 72 个时钟周期
 */

#define DHT11_GPIO_PORT   GPIOE
#define DHT11_GPIO_PIN    GPIO_Pin_6
#define DHT11_GPIO_CLK    RCC_APB2Periph_GPIOE

#define DHT11_LOW()       GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)
#define DHT11_HIGH()      GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)
#define DHT11_READ()      GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN)

/* Cortex-M3 DWT 寄存器（本工程 CMSIS 版本未定义 DWT 结构体，直接按地址访问） */
#define DWT_CTRL_REG     (*(volatile uint32_t *)0xE0001000UL)
#define DWT_CYCCNT_REG   (*(volatile uint32_t *)0xE0001004UL)
#define DEMCR_REG        (*(volatile uint32_t *)0xE000EDFCUL)
#define DEMCR_TRCENA     (1UL << 24)
#define DWT_CYCCNTENA    (1UL << 0)

static volatile uint8_t s_read_ok = 1;

/* 使能 DWT 周期计数器，用于精确微秒延时 */
static void DHT11_Delay_Init(void)
{
    DEMCR_REG |= DEMCR_TRCENA;
    DWT_CYCCNT_REG = 0;
    DWT_CTRL_REG |= DWT_CYCCNTENA;
}

/* 微秒延时（基于 DWT CYCCNT，不受 SysTick 中断影响） */
static void DHT11_Delay_us(uint32_t us)
{
    uint32_t start = DWT_CYCCNT_REG;
    uint32_t ticks = us * (SystemCoreClock / 1000000UL);

    while ((DWT_CYCCNT_REG - start) < ticks)
    {
    }
}

/* 数据脚切换为推挽输出（主机拉低启动信号） */
static void DHT11_GPIO_Output(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    GPIO_InitStructure.GPIO_Pin   = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

/* 数据脚切换为输入（释放总线，由上拉电阻拉高） */
static void DHT11_GPIO_Input(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    GPIO_InitStructure.GPIO_Pin   = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

uint8_t DHT11_Init(void)
{
    RCC_APB2PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);

    DHT11_Delay_Init();

    DHT11_GPIO_Output();
    DHT11_HIGH();

    return 0;
}

/* 等待电平变为 level（0 或 1），超时返回 0 */
static uint8_t DHT11_WaitLevel(uint8_t level, uint32_t timeout_us)
{
    uint32_t t = 0;

    while ((DHT11_READ() ? 1u : 0u) != level)
    {
        DHT11_Delay_us(1);
        if (++t >= timeout_us)
        {
            return 0;
        }
    }

    return 1;
}

/* 读一个字节：每个位先 50us 低电平，再 26~28us(0) 或 70us(1) 高电平 */
static uint8_t DHT11_ReadByte(void)
{
    uint8_t i;
    uint8_t byte = 0;

    for (i = 0; i < 8; i++)
    {
        /* 等待本位的 50us 低电平开始 */
        if (!DHT11_WaitLevel(0, 100))
        {
            s_read_ok = 0;
            return 0;
        }

        /* 等待低电平结束，进入高电平 */
        if (!DHT11_WaitLevel(1, 100))
        {
            s_read_ok = 0;
            return 0;
        }

        /* 40us 后采样：仍是高则为 1，已变低则为 0 */
        DHT11_Delay_us(40);
        byte <<= 1;
        if (DHT11_READ() != 0)
        {
            byte |= 1;
        }
        /* 不在这里等高位结束，下一轮 WaitLevel(0) 会处理 */
    }

    return byte;
}

/*
 * 读取温湿度
 * humi_int/humi_dec：湿度整数/小数
 * temp_int/temp_dec：温度整数/小数
 */
uint8_t DHT11_Read(uint8_t *humi_int, uint8_t *humi_dec,
                   uint8_t *temp_int, uint8_t *temp_dec)
{
    uint8_t data[5];
    uint8_t i;

    if ((humi_int == 0) || (humi_dec == 0) ||
        (temp_int == 0) || (temp_dec == 0))
    {
        return 1;
    }

    /* 主机拉低至少 18ms，再拉高 20~40us */
    DHT11_GPIO_Output();
    DHT11_LOW();
    DHT11_Delay_us(20000);
    DHT11_HIGH();
    DHT11_Delay_us(30);

    /* 释放总线，等待传感器响应 */
    DHT11_GPIO_Input();

    /* 响应：80us 低 + 80us 高 */
    if (!DHT11_WaitLevel(0, 100))
    {
        return 1;
    }
    if (!DHT11_WaitLevel(1, 100))
    {
        return 1;
    }
    if (!DHT11_WaitLevel(0, 100))
    {
        return 1;
    }

    /* 连续读 5 字节：湿度整数、湿度小数、温度整数、温度小数、校验和 */
    s_read_ok = 1;
    for (i = 0; i < 5; i++)
    {
        data[i] = DHT11_ReadByte();
        if (!s_read_ok)
        {
            return 1;
        }
    }

    /* 恢复输出高电平空闲 */
    DHT11_GPIO_Output();
    DHT11_HIGH();

    if ((uint8_t)(data[0] + data[1] + data[2] + data[3]) != data[4])
    {
        return 2;
    }

    *humi_int = data[0];
    *humi_dec = data[1];
    *temp_int = data[2];
    *temp_dec = data[3];

    return 0;
}

/*********************************************END OF FILE**********************/
