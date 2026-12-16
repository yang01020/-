#ifndef __BSP_DHT11_H
#define __BSP_DHT11_H

#include "stm32f10x.h"

/*
 * DHT11 温湿度传感器驱动
 * 数据脚：PE6（开发板 DHT11/DS18B20 接口，外部 4.7K 上拉到 3V3）
 * 返回值：0=成功，1=无响应/读失败，2=校验失败
 */
uint8_t DHT11_Init(void);
uint8_t DHT11_Read(uint8_t *humi_int, uint8_t *humi_dec,
                   uint8_t *temp_int, uint8_t *temp_dec);

#endif /* __BSP_DHT11_H */
