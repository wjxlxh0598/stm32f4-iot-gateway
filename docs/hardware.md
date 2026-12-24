# 硬件与 CubeMX 移植清单

本仓库不包含 ST 的 HAL/CMSIS、FreeRTOS kernel 或 STM32CubeIDE 生成工程。请先用 STM32CubeMX/CubeIDE 建立 STM32F407ZGT6 工程，再把 `Core/Inc`、`Core/Src` 中核心文件加入目标工程，并实现 `board_port.h` 中的平台函数。

## 参考外设分配（按板卡调整）

| 功能 | 参考连接/外设 | 备注 |
| --- | --- | --- |
| RS-485 Modbus-RTU | USART2 + DMA RX，IDLE/Receive-to-IDLE，DE GPIO | 增加隔离收发器、终端电阻和偏置；确认总线共地/隔离方案 |
| ESP8266 / 4G AT 模块 | USART1 + DMA RX/TX | 供电峰值电流按模块规格设计；网络驱动需实现 AT 状态机 |
| SHT30 + BH1750 | I2C1 | HAL 地址参数使用 7-bit 地址左移一位（如 SHT30 常见 0x44<<1）；核对模块地址脚 |
| 多路模拟量 | ADC1 + DMA circular | 先做分压/限流/钳位和模拟地设计，再配置 ADC 校准与工程量换算 |
| 风扇 PWM | TIM3/TIM4 PWM 通道 | 加功率 MOSFET/驱动和续流保护；不要由 MCU IO 直接带电机 |
| 继电器 | GPIO + 晶体管/MOSFET 驱动 | 线圈反灌保护、隔离间距与负载安全按应用评估 |
| SPI Flash | SPI1/SPI2 + W25Q 类器件 | 需移植 FatFs `diskio` 层；本项目仅留日志接口，未附芯片级驱动 |
| 独立看门狗 | IWDG | 仅在任务健康条件确认后喂狗，不能无条件在空闲循环喂狗 |

## UART DMA 空闲中断接入建议

在 HAL `HAL_UARTEx_RxEventCallback()` 中计算本次新增 DMA 字节数、复制到 `gateway_uart_idle_isr_bytes()`，随后重启/重设 Receive-to-IDLE DMA。若用 circular DMA，HAL 回调通常报告 DMA buffer 中的位置而非本段长度，必须正确计算 position 与上次位置之差，并处理环绕；若用 normal DMA，回调处理完本段后再重启 DMA。不要直接把 circular 的 position 当作长度。

需要用 CubeMX 检查 NVIC 优先级：调用 FreeRTOS `FromISR` API 的中断优先级必须符合 `configMAX_SYSCALL_INTERRUPT_PRIORITY` 约束。具体宏与 UART 实例由生成工程决定。

