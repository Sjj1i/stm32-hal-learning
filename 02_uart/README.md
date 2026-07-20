# 02 UART / 串口通信

**English:** Two classic skills: (1) retarget `printf` to USART1 so you can print debug messages; (2) interrupt-driven receive that echoes every typed character back — the main loop never blocks on RX.

**中文：** 两个经典技能：(1) 把 `printf` 重定向到 USART1，用于打印调试信息；(2) 中断方式接收，每收到一个字符就回显——主循环不会因接收而阻塞。

## Hardware / 硬件连接

| Signal 信号 | Pin 引脚 | Notes 说明 |
|---|---|---|
| USART1_TX | PA9 | → RX of USB-TTL adapter / 接 USB 转串口模块的 RX |
| USART1_RX | PA10 | → TX of USB-TTL adapter / 接模块的 TX |
| GND | — | Common ground with adapter / 与模块共地 |

Settings 参数: **115200 8N1**. Use any serial terminal (minicom, PuTTY, Arduino Serial Monitor). 使用任意串口终端。

## CubeMX setup / CubeMX 配置

1. **RCC → HSE = Crystal/Ceramic Resonator**. / HSE 选晶振。
2. **USART1 → Mode = Asynchronous** (this pulls `stm32f1xx_hal_uart.c` into the build). / USART1 设为异步模式（把 UART HAL 驱动加入编译）。
3. **NVIC tab → enable "USART1 global interrupt"** so CubeIDE generates `USART1_IRQHandler` in `stm32f1xx_it.c` (it must call `HAL_UART_IRQHandler(&huart1)`). / NVIC 页勾选 USART1 全局中断，CubeIDE 才会生成中断服务函数。
4. Replace `Core/Src/main.c` with this module's `main.c`. / 用本目录 `main.c` 覆盖。

## Key HAL APIs / 关键 HAL API

| API | Purpose 作用 |
|---|---|
| `HAL_UART_Transmit` | Blocking send / 阻塞发送 |
| `HAL_UART_Receive_IT` | Arm interrupt receive / 启动中断接收 |
| `HAL_UART_RxCpltCallback` | Called when RX completes — **remember to re-arm!** / 接收完成回调——**记得重新启动接收！** |

## Key concepts / 核心概念

- **English:** `printf` retarget on GCC/newlib = implement `_write()`; on Keil MDK = implement `fputc()`.
- **中文：** GCC/newlib 下重定向 `printf` 需实现 `_write()`；Keil MDK 下实现 `fputc()`。
- **English:** Interrupt RX is one-shot: after `HAL_UART_RxCpltCallback` fires you must call `HAL_UART_Receive_IT()` again.
- **中文：** 中断接收是单次触发的：回调执行后必须再次调用 `HAL_UART_Receive_IT()`。
- **English:** TX on PA9 must be alternate-function push-pull (`GPIO_MODE_AF_PP`), RX on PA10 is a floating input.
- **中文：** 发送脚 PA9 需配置为复用推挽输出（`GPIO_MODE_AF_PP`），接收脚 PA10 为浮空输入。

## Expected behavior / 预期现象

- **English:** Terminal shows a banner, then `tick 0`, `tick 1`, ... once per second; every character you type is echoed back immediately.
- **中文：** 终端先显示横幅，然后每秒打印 `tick 0`、`tick 1`……；输入的任何字符会立即被回显。
