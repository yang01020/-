# 智能手环 · FreeRTOS 五子任务温湿度监测

基于野火指南者 STM32F103 开发板的课程作业工程。

## 功能

- **FreeRTOS 五子任务**：核心管理任务 `Main_Task` 创建并管理 5 个子任务
  - `LED_Task` — LED 闪烁（500 ms）
  - `BEEP_Task` — 蜂鸣器（1 s 周期，响 100 ms）
  - `KEY_Task` — 按键扫描（10 ms 周期）
  - `UART_Task` — 串口输出（USART1，115200-8-N-1）
  - `SENSOR_Task` — 温湿度采集
- 每个任务单次执行时间很短，循环末尾主动让出 CPU，互不耽误。
- 按键可挂起 / 恢复 LED 任务，演示核心任务对子任务的管理。
- 传感器自动识别：上电扫描全部 GPIO，自动判断 DS18B20 或 DHT11 及其数据引脚，结果打印到串口。

## 平台与依赖

- MCU：STM32F103（野火指南者）
- 库：标准外设库 StdPeriph_Lib V3.5.0
- RTOS：FreeRTOS V10.5.1（源码已内置于 `FreeRTOS/`）
- IDE：Keil MDK（工程文件 `Project/RVMDK（uv4）/iSO-STM32.uvprojx`）

## 目录

- `User/` — 应用代码（`main.c`、`stm32f10x_it.c` 等）
- `FreeRTOS/` — RTOS 内核源码与配置
- `Libraries/` — CMSIS + 标准外设库
- `Project/` — Keil 工程
- `Output/` — 编译输出，含可直接烧录的 `Hex_ZH.hex`

## 接线

按 `User/main.c` 中的宏定义修改引脚。串口为 USART1（PA9/PA10），115200。
上电后打开串口调试助手即可看到 `BOOT` 行、IPD 引脚扫描表和传感器识别结果。
