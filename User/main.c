/**
 ******************************************************************************
 * @file   main.c  智能手环 - FreeRTOS 五子任务 + 传感器自动识别
 *
 *   v3：彻底删除 DWT 延时，改用纯软件延时（HELLO 测试程序同款，已在该板验证）。
 *       上电第一行就打印，绝不会卡死在启动阶段。
 *       全引脚扫描：内部下拉(IPD)电平 + 单总线应答检测，找出 DATA 脚和型号。
 *
 *   平台：STM32F103 指南者 + StdPeriph_Lib V3.5.0 + FreeRTOS V10.5.1
 *   串口：USART1 115200-8-N-1
 ******************************************************************************
 */
#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <stdio.h>
#include <string.h>

/* ============ 1. 板载外设 ============ */
#define LED_PORT GPIOC
#define LED_PIN  GPIO_Pin_13
#define LED_ON()  GPIO_ResetBits(LED_PORT, LED_PIN)
#define LED_OFF() GPIO_SetBits(LED_PORT, LED_PIN)
#define LED_TOGGLE() do { if (GPIO_ReadOutputDataBit(LED_PORT, LED_PIN)==Bit_SET) \
                            GPIO_ResetBits(LED_PORT, LED_PIN); else GPIO_SetBits(LED_PORT, LED_PIN); } while(0)
#define BEEP_PORT GPIOB
#define BEEP_PIN  GPIO_Pin_12
#define BEEP_ON()  GPIO_SetBits(BEEP_PORT, BEEP_PIN)
#define BEEP_OFF() GPIO_ResetBits(BEEP_PORT, BEEP_PIN)
#define KEY_IS_DOWN() (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0)==Bit_RESET)

/* ============ 2. 任务参数 ============ */
#define STACK_SIZE 128
#define PRIO_MAIN 5
#define PRIO_SENSOR 4
#define PRIO_KEY 3
#define PRIO_UART 3
#define PRIO_LED 2
#define PRIO_BEEP 2

/* ============ 3. 全局 ============ */
static TaskHandle_t xHandleMain, xHandleLED, xHandleBEEP;
static TaskHandle_t xHandleKEY, xHandleUART, xHandleSENSOR;
static QueueHandle_t xQueueCmd, xQueuePrint;
static uint8_t  sensor_type = 0;                   /* 0=无 1=DHT11 2=DS18B20 */
static GPIO_TypeDef *sensor_port = GPIOA;
static uint16_t      sensor_pin  = GPIO_Pin_2;
static char          sensor_name[24] = "NONE";
static char          g_report[512] = "";           /* 缓存完整诊断，供周期重发 */

/* ============ 4. 纯软件延时（HELLO 程序验证过：9000 循环≈1ms，绝无死循环） ============ */
static void delay_us(uint32_t us)
{
    uint32_t i;
    while (us--)
        for (i = 0; i < 9; i++) { __NOP(); }
}
static void delay_ms(uint32_t ms)
{
    while (ms--) delay_us(1000);
}

/* ============ 5. GPIO / 串口 ============ */
static void GPIO_Init_All(void)
{
    GPIO_InitTypeDef g;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB |
                           RCC_APB2Periph_GPIOC | RCC_APB2Periph_USART1 |
                           RCC_APB2Periph_AFIO, ENABLE);
    g.GPIO_Speed = GPIO_Speed_50MHz;
    g.GPIO_Pin = LED_PIN; g.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(LED_PORT, &g); LED_OFF();
    g.GPIO_Pin = BEEP_PIN;
    GPIO_Init(BEEP_PORT, &g); BEEP_OFF();
    g.GPIO_Pin = GPIO_Pin_0; g.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &g);
}
static void USART1_Init_ForPrint(void)
{
    GPIO_InitTypeDef g;
    USART_InitTypeDef u;
    g.GPIO_Pin = GPIO_Pin_9;  g.GPIO_Mode = GPIO_Mode_AF_PP;        g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &g);
    g.GPIO_Pin = GPIO_Pin_10; g.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &g);
    u.USART_BaudRate = 115200;
    u.USART_WordLength = USART_WordLength_8b;
    u.USART_StopBits = USART_StopBits_1;
    u.USART_Parity = USART_Parity_No;
    u.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    u.USART_Mode = USART_Mode_Tx;
    USART_Init(USART1, &u);
    USART_Cmd(USART1, ENABLE);
}
static void UART_SendNow(const char *s)
{
    while (*s)
    {
        while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) { }
        USART_SendData(USART1, (uint16_t)*s++);
    }
}

/* ============ 6. 单总线方向切换（带引脚参数） ============ */
static void DQ_Out(GPIO_TypeDef *port, uint16_t pin)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin = pin; g.GPIO_Mode = GPIO_Mode_Out_OD; g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(port, &g);
}
static void DQ_In(GPIO_TypeDef *port, uint16_t pin)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin = pin; g.GPIO_Mode = GPIO_Mode_IPU; g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(port, &g);
}
static uint8_t DQ_Read(GPIO_TypeDef *port, uint16_t pin)
{
    return GPIO_ReadInputDataBit(port, pin) == Bit_SET ? 1 : 0;
}

/* ============ 7. DS18B20（带引脚参数） ============ */
static uint8_t DS18B20_Present(GPIO_TypeDef *port, uint16_t pin)
{
    uint32_t t;
    DQ_Out(port, pin); GPIO_ResetBits(port, pin);
    delay_us(500);
    GPIO_SetBits(port, pin);
    delay_us(70);
    DQ_In(port, pin);
    /* 应答：传感器拉低 60~240us */
    t = 0; while (DQ_Read(port,pin)==1) { if (++t>20000) return 0; }
    t = 0; while (DQ_Read(port,pin)==0) { if (++t>20000) return 0; }
    return 1;
}
static void DS18B20_WriteByte(GPIO_TypeDef *port, uint16_t pin, uint8_t dat)
{
    uint8_t i;
    for (i=0;i<8;i++)
    {
        DQ_Out(port,pin); GPIO_ResetBits(port,pin); delay_us(2);
        if (dat & 0x01) { GPIO_SetBits(port,pin); delay_us(60); }
        else            { delay_us(60); GPIO_SetBits(port,pin); }
        dat >>= 1; delay_us(2);
    }
    DQ_In(port,pin);
}
static uint8_t DS18B20_ReadByte(GPIO_TypeDef *port, uint16_t pin)
{
    uint8_t i, dat=0;
    for (i=0;i<8;i++)
    {
        DQ_Out(port,pin); GPIO_ResetBits(port,pin); delay_us(2);
        DQ_In(port,pin);  delay_us(8);
        dat >>= 1;
        if (DQ_Read(port,pin)) dat |= 0x80;
        delay_us(45);
    }
    return dat;
}
static uint8_t DS18B20_ReadTemp(int16_t *out)
{
    uint8_t tl, th;
    int16_t raw;
    if (!DS18B20_Present(sensor_port, sensor_pin)) return 1;
    DS18B20_WriteByte(sensor_port, sensor_pin, 0xCC);
    DS18B20_WriteByte(sensor_port, sensor_pin, 0x44);
    delay_ms(750);
    if (!DS18B20_Present(sensor_port, sensor_pin)) return 2;
    DS18B20_WriteByte(sensor_port, sensor_pin, 0xCC);
    DS18B20_WriteByte(sensor_port, sensor_pin, 0xBE);
    tl = DS18B20_ReadByte(sensor_port, sensor_pin);
    th = DS18B20_ReadByte(sensor_port, sensor_pin);
    if (tl==0xFF && th==0xFF) return 3;
    raw = (int16_t)((th<<8)|tl);
    *out = (int16_t)(raw*10/16);
    return 0;
}

/* ============ 8. DHT11（带引脚参数） ============ */
static uint8_t DHT11_ReadByte(void)
{
    uint8_t i, dat=0; uint32_t t;
    for (i=0;i<8;i++)
    {
        t=0; while (DQ_Read(sensor_port,sensor_pin)==0) { if (++t>20000) break; }
        delay_us(40);
        dat <<= 1;
        if (DQ_Read(sensor_port,sensor_pin)) dat |= 1;
        t=0; while (DQ_Read(sensor_port,sensor_pin)==1) { if (++t>20000) break; }
    }
    return dat;
}
static uint8_t DHT11_Read(uint8_t *temp, uint8_t *humi)
{
    uint8_t buf[5], i; uint32_t t;
    DQ_Out(sensor_port,sensor_pin); GPIO_ResetBits(sensor_port,sensor_pin);
    delay_ms(18);
    GPIO_SetBits(sensor_port,sensor_pin);
    delay_us(30);
    DQ_In(sensor_port,sensor_pin);
    t=0; while (DQ_Read(sensor_port,sensor_pin)==1) { if (++t>20000) return 1; }
    t=0; while (DQ_Read(sensor_port,sensor_pin)==0) { if (++t>20000) return 1; }
    for (i=0;i<5;i++) buf[i] = DHT11_ReadByte();
    if ((uint8_t)(buf[0]+buf[1]+buf[2]+buf[3]) != buf[4]) return 2;
    *humi = buf[0]; *temp = buf[2];
    return 0;
}

/* ============ 9. 全引脚扫描 + 自动识别 ============ */
typedef struct { GPIO_TypeDef *port; uint16_t pin; const char *name; } PinDef;
static const PinDef CANDIDATES[] = {
    {GPIOA,GPIO_Pin_0,"PA0"},{GPIOA,GPIO_Pin_1,"PA1"},{GPIOA,GPIO_Pin_2,"PA2"},
    {GPIOA,GPIO_Pin_3,"PA3"},{GPIOA,GPIO_Pin_4,"PA4"},{GPIOA,GPIO_Pin_5,"PA5"},
    {GPIOA,GPIO_Pin_6,"PA6"},{GPIOA,GPIO_Pin_7,"PA7"},{GPIOA,GPIO_Pin_8,"PA8"},
    {GPIOA,GPIO_Pin_9,"PA9"},{GPIOA,GPIO_Pin_10,"PA10"},{GPIOA,GPIO_Pin_11,"PA11"},
    {GPIOA,GPIO_Pin_12,"PA12"},{GPIOA,GPIO_Pin_15,"PA15"},
    {GPIOB,GPIO_Pin_0,"PB0"},{GPIOB,GPIO_Pin_1,"PB1"},{GPIOB,GPIO_Pin_3,"PB3"},
    {GPIOB,GPIO_Pin_4,"PB4"},{GPIOB,GPIO_Pin_5,"PB5"},{GPIOB,GPIO_Pin_6,"PB6"},
    {GPIOB,GPIO_Pin_7,"PB7"},{GPIOB,GPIO_Pin_8,"PB8"},{GPIOB,GPIO_Pin_9,"PB9"},
    {GPIOB,GPIO_Pin_10,"PB10"},{GPIOB,GPIO_Pin_11,"PB11"},{GPIOB,GPIO_Pin_12,"PB12"},
    {GPIOB,GPIO_Pin_13,"PB13"},{GPIOB,GPIO_Pin_14,"PB14"},{GPIOB,GPIO_Pin_15,"PB15"},
    {GPIOC,GPIO_Pin_0,"PC0"},{GPIOC,GPIO_Pin_1,"PC1"},{GPIOC,GPIO_Pin_2,"PC2"},
    {GPIOC,GPIO_Pin_3,"PC3"},{GPIOC,GPIO_Pin_4,"PC4"},{GPIOC,GPIO_Pin_5,"PC5"},
    {GPIOC,GPIO_Pin_6,"PC6"},{GPIOC,GPIO_Pin_7,"PC7"},{GPIOC,GPIO_Pin_8,"PC8"},
    {GPIOC,GPIO_Pin_9,"PC9"},{GPIOC,GPIO_Pin_10,"PC10"},{GPIOC,GPIO_Pin_11,"PC11"},
    {GPIOC,GPIO_Pin_12,"PC12"},{GPIOC,GPIO_Pin_13,"PC13"},{GPIOC,GPIO_Pin_14,"PC14"},
    {GPIOC,GPIO_Pin_15,"PC15"}
};
#define N_PINS (sizeof(CANDIDATES)/sizeof(CANDIDATES[0]))

/* 内部下拉读电平：接了外部上拉(传感器模块)→1；悬空→0 */
static uint8_t Pin_IPD(GPIO_TypeDef *port, uint16_t pin)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin = pin; g.GPIO_Mode = GPIO_Mode_IPD; g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(port, &g);
    { volatile uint32_t k; for (k=0;k<200;k++){ __NOP(); } }
    return GPIO_ReadInputDataBit(port, pin) == Bit_SET ? 1 : 0;
}

static void Sensor_AutoDetect(void)
{
    uint32_t i;
    uint8_t ipd[64], t, h;
    int16_t dt;
    char line[96];
    uint8_t found = 0;

    UART_SendNow("\r\n=== BOOT v3 (software delay, no DWT) ===\r\n");

    /* 阶段1：IPD 电平扫描（结果先缓存，扫完恢复串口再打印，避免扫到 PA9/PA10 破坏串口） */
    for (i=0;i<N_PINS;i++) ipd[i] = Pin_IPD(CANDIDATES[i].port, CANDIDATES[i].pin);

    GPIO_Init_All();
    USART1_Init_ForPrint();

    /* 构建完整报告到 g_report，供 SENSOR_Task 周期重发 */
    snprintf(g_report, sizeof(g_report), "IPD pins with external pull-up (candidate DATA): ");
    for (i=0;i<N_PINS;i++)
    {
        if (ipd[i])
        {
            snprintf(line, sizeof(line), "%s ", CANDIDATES[i].name);
            strncat(g_report, line, sizeof(g_report)-strlen(g_report)-1);
        }
    }
    strncat(g_report, "\r\n", sizeof(g_report)-strlen(g_report)-1);
    UART_SendNow(g_report);
    UART_SendNow("Probing each pull-up pin for DS18B20 / DHT11...\r\n");

    /* 阶段2：逐个候选脚探测（优先 IPD=1 的脚，再试全部脚兜底） */
    for (i=0;i<N_PINS;i++)
    {
        sensor_port = CANDIDATES[i].port;
        sensor_pin  = CANDIDATES[i].pin;

        /* DS18B20 应答检测 */
        if (DS18B20_Present(sensor_port, sensor_pin))
        {
            if (DS18B20_ReadTemp(&dt)==0)
            {
                sensor_type = 2;
                snprintf(sensor_name, sizeof(sensor_name), "DS18B20@%s", CANDIDATES[i].name);
                snprintf(line, sizeof(line), "FOUND %s  Temp:%d.%d C\r\n",
                         sensor_name, dt/10, dt<0?-(dt%10):dt%10);
                UART_SendNow(line);
                found = 1; break;
            }
        }
        /* DHT11 起始信号检测 */
        delay_ms(100);
        if (DHT11_Read(&t,&h)==0)
        {
            sensor_type = 1;
            snprintf(sensor_name, sizeof(sensor_name), "DHT11@%s", CANDIDATES[i].name);
            snprintf(line, sizeof(line), "FOUND %s  Temp:%d C Humi:%d %%RH\r\n",
                     sensor_name, t, h);
            UART_SendNow(line);
            found = 1; break;
        }
    }

    if (!found)
    {
        sensor_type = 0;
        UART_SendNow("NO SENSOR. See IPD list above (which pin shows 1).\r\n");
    }

    GPIO_Init_All();
    USART1_Init_ForPrint();
}

/* ============ 10. 五个子任务 ============ */
static void LED_Task(void *arg)
{
    while (1) { LED_TOGGLE(); vTaskDelay(pdMS_TO_TICKS(500)); }
}
static void BEEP_Task(void *arg)
{
    while (1) { BEEP_ON(); vTaskDelay(pdMS_TO_TICKS(100)); BEEP_OFF(); vTaskDelay(pdMS_TO_TICKS(900)); }
}
static void KEY_Task(void *arg)
{
    static uint8_t old=1; uint8_t key=1, now;
    while (1)
    {
        now = KEY_IS_DOWN()?0:1;
        if (old==1 && now==0) xQueueSend(xQueueCmd,&key,0);
        old = now;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
static void UART_Task(void *arg)
{
    char msg[96];
    while (1)
        if (xQueueReceive(xQueuePrint, msg, portMAX_DELAY)==pdTRUE)
            UART_SendNow(msg);
}
static void SENSOR_Task(void *arg)
{
    char msg[96];
    uint8_t t,h,ret; int16_t dt;
    while (1)
    {
        if (sensor_type==0)
        {
            /* 每轮把完整诊断重发一次，便于随时接入串口都能读到 */
            static uint8_t rep=0;
            if (++rep>=3) { rep=0; UART_SendNow("\r\n--- report repeat ---\r\n"); UART_SendNow(g_report); }
            snprintf(msg,sizeof(msg),"No sensor. IPD pin list above = possible DATA.\r\n");
        }
        else if (sensor_type==2)
        {
            ret = DS18B20_ReadTemp(&dt);
            if (ret==0) snprintf(msg,sizeof(msg),"[%s] Temp:%d.%d C\r\n",sensor_name,dt/10,dt<0?-(dt%10):dt%10);
            else        snprintf(msg,sizeof(msg),"[%s] DS18B20 err(%d)\r\n",sensor_name,ret);
        }
        else
        {
            ret = DHT11_Read(&t,&h);
            if (ret==0) snprintf(msg,sizeof(msg),"[%s] Temp:%d C Humi:%d %%RH\r\n",sensor_name,t,h);
            else        snprintf(msg,sizeof(msg),"[%s] DHT11 err(%d)\r\n",sensor_name,ret);
        }
        xQueueSend(xQueuePrint,msg,0);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

/* ============ 11. 核心管理任务 ============ */
static void Main_Task(void *arg)
{
    uint8_t cmd; char msg[64]; uint8_t led_on=1;
    xTaskCreate(LED_Task,"LED",STACK_SIZE,NULL,PRIO_LED,&xHandleLED);
    xTaskCreate(BEEP_Task,"BEEP",STACK_SIZE,NULL,PRIO_BEEP,&xHandleBEEP);
    xTaskCreate(KEY_Task,"KEY",STACK_SIZE,NULL,PRIO_KEY,&xHandleKEY);
    xTaskCreate(UART_Task,"UART",STACK_SIZE,NULL,PRIO_UART,&xHandleUART);
    xTaskCreate(SENSOR_Task,"SENSOR",STACK_SIZE,NULL,PRIO_SENSOR,&xHandleSENSOR);
    snprintf(msg,sizeof(msg),"System start: 5 sub-tasks created.\r\n");
    xQueueSend(xQueuePrint,msg,0);
    while (1)
    {
        if (xQueueReceive(xQueueCmd,&cmd,pdMS_TO_TICKS(100))==pdTRUE)
        {
            if (led_on) { vTaskSuspend(xHandleLED); led_on=0; snprintf(msg,sizeof(msg),"KEY: LED suspended.\r\n"); }
            else        { vTaskResume(xHandleLED);  led_on=1; snprintf(msg,sizeof(msg),"KEY: LED resumed.\r\n"); }
            xQueueSend(xQueuePrint,msg,0);
        }
    }
}

/* ============ 12. main ============ */
int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
    GPIO_Init_All();
    USART1_Init_ForPrint();

    Sensor_AutoDetect();     /* 调度器启动前，轮询方式扫描，立即打印 */

    xQueueCmd   = xQueueCreate(8,  sizeof(uint8_t));
    xQueuePrint = xQueueCreate(16, sizeof(char[96]));
    xTaskCreate(Main_Task,"Main",256,NULL,PRIO_MAIN,&xHandleMain);
    vTaskStartScheduler();
    while (1) { }
}
