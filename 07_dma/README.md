# 07 DMA / DMA 传输

**English:** Two DMA demos: (1) memory-to-memory copy verified with `memcmp`; (2) UART TX via DMA — while the DMA controller pushes bytes out, the CPU is provably free (it counts numbers in the meantime).

**中文：** 两个 DMA 实验：(1) 内存到内存搬运并用 `memcmp` 校验；(2) 串口 DMA 发送——DMA 控制器搬数据的同时，CPU 确实空闲（用计数来证明）。

## Hardware / 硬件连接

| Signal 信号 | Pin 引脚 | Notes 说明 |
|---|---|---|
| USART1 | PA9/PA10 | printf / DMA TX output to USB-TTL / 接 USB 转串口观察输出 |

## CubeMX setup / CubeMX 配置

1. **RCC → HSE = Crystal**; **USART1 = Asynchronous**. / HSE 选晶振；USART1 异步。
2. **USART1 → DMA Settings → Add: USART1_TX** (DMA1 Channel4, memory-to-peripheral). / DMA 设置页添加 USART1_TX。
3. **NVIC tab → "DMA1 channel4 global interrupt"** so CubeIDE generates `DMA1_Channel4_IRQHandler` (must call `HAL_DMA_IRQHandler(&hdma_usart1_tx)`). / NVIC 页勾选 DMA1 通道 4 中断。
4. Replace `Core/Src/main.c` with this module's `main.c`. / 覆盖 main.c。

## Key HAL APIs / 关键 HAL API

| API / Macro | Purpose 作用 |
|---|---|
| `HAL_DMA_Init` / `HAL_DMA_Start` | Configure and launch a transfer / 配置并启动传输 |
| `HAL_DMA_PollForTransfer` | Wait for completion by polling / 轮询等待完成 |
| `__HAL_LINKDMA` | Attach a DMA channel to a peripheral handle / 把 DMA 通道挂到外设句柄 |
| `HAL_UART_Transmit_DMA` + `HAL_UART_TxCpltCallback` | Non-blocking UART TX / 非阻塞串口发送 |

## F1 DMA channel map (excerpt) / F1 DMA 通道映射（节选）

| Peripheral 外设 | DMA1 channel 通道 |
|---|---|
| USART1_TX | Channel 4 |
| USART1_RX | Channel 5 |
| SPI1_RX / TX | Channel 2 / 3 |
| ADC1 | Channel 1 |

## Key concepts / 核心概念

- **English:** M2M mode needs no peripheral request line — any free channel works; peripheral transfers must use the fixed channel from the map above.
- **中文：** 内存到内存模式不占用外设请求线，任意空闲通道都行；外设传输则必须使用上表中固定的通道。
- **English:** Peripheral address is fixed (`PINC_DISABLE`), memory address increments (`MINC_ENABLE`).
- **中文：** 外设侧地址固定（`PINC_DISABLE`），内存侧地址递增（`MINC_ENABLE`）。

## Expected behavior / 预期现象

- **English:** Terminal shows the M2M copy with `verify: OK`, then once per second the DMA-sent line followed by `CPU counted to N meanwhile` (N is large — proof the CPU was idle).
- **中文：** 终端先显示内存搬运结果 `verify: OK`，随后每秒打印一行 DMA 发送的消息，并显示 `CPU counted to N`（N 很大——证明 CPU 当时是空闲的）。
