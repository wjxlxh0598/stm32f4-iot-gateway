# STM32F4 Industrial IoT Multi-Node Gateway

基于 STM32F407ZGT6 的 FreeRTOS 工业监测网关作品集项目。仓库包含可移植 C 核心、STM32 HAL 传感器驱动示例、FreeRTOS 五任务应用骨架、Modbus-RTU、PID 和 MQTT 重连逻辑。

> **范围说明：** 这是课程设计/作品集级 firmware scaffold，不是可直接烧录的完整 CubeIDE 工程。仓库未捆绑 ST HAL、CMSIS、FreeRTOS Kernel、ESP8266/4G AT 驱动、SPI Flash FatFs `diskio` 驱动或 IAP Bootloader。硬件上的采集周期、云端延迟、长期稳定性和负载能力尚未实测；请勿将其写成已验证结果。

## 功能与代码位置

- `Core/Src/gateway_app.c`：采集、协议、云端、显示、监控五个 FreeRTOS 任务；队列同步；温控执行；日志/看门狗平台接口。
- `Core/Src/gateway_ring.c`：UART ISR 单生产者/任务单消费者环形缓冲，统计溢出字节。
- `Core/Src/modbus_rtu.c`：Modbus CRC16、03/04 读寄存器请求、响应长度/地址/功能码/CRC 检查和寄存器解析。
- `Core/Src/sensor_drivers.c`：SHT30 CRC8 与温湿度换算、BH1750 lux 读取（STM32 HAL I2C）。
- `Core/Src/pid_incremental.c`：带上下限的增量式 PID。
- `Core/Src/mqtt_backoff.c`：非阻塞指数退避状态机。
- `Core/Inc/board_port.h`：底层 UART/ADC/PWM、AT 调制解调器、FatFs、IWDG 和显示适配接口。
- `tests/core_tests.c`：Modbus、环形缓冲、PID 和 MQTT 退避的主机侧测试。
- `docs/architecture.md`：任务设计、轮询耗时和状态流。
- `docs/hardware.md`：CubeMX 配置及接线/移植清单。
- `PROJECT_SUMMARY.md`：项目介绍稿及真实实测记录模板。

## 目标设计

- MCU：STM32F407ZGT6
- RTOS：FreeRTOS，任务按数据采集、协议解析、云端通信、本地显示、异常监控拆分
- 外设：USART + DMA/IDLE、RS-485、I2C、ADC DMA、PWM、SPI Flash、IWDG
- 协议：Modbus-RTU（默认轮询地址 1–24）、MQTT JSON 遥测
- 存储：预留 FatFs 行日志接口；SPI Flash `diskio` 需按具体芯片补齐

默认参数把 **100ms 作为单个从站轮询槽位**。按 24 个节点顺序轮询，理想情况下完整扫描约 2.4 秒；实际必须纳入波特率、从站处理延迟和超时重试。它不代表 24 个节点都能每 100ms 更新。

## 运行与验证

### 主机侧核心测试

需要 CMake 3.20+ 和 C11 编译器：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

GitHub Actions 会在 Ubuntu 上构建并运行主机侧测试。这些测试验证协议/控制核心，不等于 STM32 实板联调。

### 接入 STM32CubeIDE/CubeMX

1. 新建 STM32F407ZGT6 工程，启用 HAL、FreeRTOS、I2C、UART DMA、ADC DMA、PWM、SPI 和 IWDG。
2. 将本仓库 `Core/Inc` 与 `Core/Src` 文件加入工程；确保 HAL/CMSIS/FreeRTOS 头文件已由 Cube 工程提供。
3. 实现 `board_port.h` 函数，包括 RS-485 DE 时序、UART Receive-to-IDLE 数据段处理、ADC DMA 缩放、ESP/4G AT 状态机、显示、FatFs 和看门狗。
4. 在 `main()` 完成 HAL/CubeMX 外设初始化后调用 `gateway_app_init()`，再启动调度器。
5. 按 `docs/hardware.md` 检查 RTOS 中断优先级、DMA 环绕处理和电气安全。

传感器 HAL 驱动已在 `sensor_drivers.c` 给出示例。SHT30/BH1750 地址、采样模式、ADC 电压换算、PWM 极性均需按手头模块和板卡核实。

## 未实现/未验证边界

- 需要由 CubeMX 生成并提供完整工程文件、启动文件、时钟树、HAL/FreeRTOS 配置。
- `board_port.h` 的板级函数尚无统一板卡实现；MQTT AT 命令收发、云端证书、4G 模块差异仍需实现。
- SPI Flash 芯片级驱动和 FatFs `diskio` 未包含；IAP Bootloader 未实现。
- 示例队列/任务栈深度和 PID 参数是起点，须通过 map、栈高水位、压力测试和热控实物测试调整。
- README 不声称已经测得 `<200ms` 上报延迟或实现连续运行稳定；测试结果以 Actions 状态和真实硬件记录为准。

## License

MIT，见 [LICENSE](LICENSE)。
