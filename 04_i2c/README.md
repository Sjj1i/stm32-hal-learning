# 04 I2C / I2C 总线

**English:** Read and write an AT24C02 EEPROM over I2C1: device detection, single-byte and multi-byte transfers with `HAL_I2C_Mem_Read/Write` — the same two functions used for most I2C sensors (MPU6050, SHT30, OLED...).

**中文：** 通过 I2C1 读写 AT24C02 EEPROM：设备检测、单字节与多字节读写，使用 `HAL_I2C_Mem_Read/Write`——大多数 I2C 传感器（MPU6050、SHT30、OLED 等）用的也是这两个函数。

## Hardware / 硬件连接

| I2C1 | Pin 引脚 | Notes 说明 |
|---|---|---|
| SCL | PB6 | Open-drain, needs pull-up (module has it) / 开漏，需要上拉（模块自带） |
| SDA | PB7 | Same as above / 同上 |
| — | — | AT24C02: 3.3V, GND; A0/A1/A2 → GND gives address 0x50 / 地址引脚接地时地址为 0x50 |

USART1 (PA9/PA10, 115200) is used for `printf` output. / USART1 用于 printf 输出。

## CubeMX setup / CubeMX 配置

1. **RCC → HSE = Crystal**; **USART1 = Asynchronous**; **I2C1 = I2C** (100 kHz standard). / HSE 选晶振；USART1 异步；I2C1 标准模式。
2. No NVIC needed — blocking transfers. / 阻塞式传输，无需开中断。
3. Replace `Core/Src/main.c` with this module's `main.c`. / 覆盖 main.c。

## Key HAL APIs / 关键 HAL API

| API | Purpose 作用 |
|---|---|
| `HAL_I2C_IsDeviceReady` | Ping a device address / 探测设备是否应答 |
| `HAL_I2C_Mem_Write` | Write to a register/memory address / 向寄存器/存储地址写入 |
| `HAL_I2C_Mem_Read` | Read from a register/memory address / 从寄存器/存储地址读取 |

## Key concepts / 核心概念

- **English:** HAL expects the **8-bit shifted** address: 7-bit `0x50` → pass `0x50 << 1` (`0xA0`).
- **中文：** HAL 需要**左移后的 8 位地址**：7 位地址 `0x50` → 传入 `0x50 << 1`（即 `0xA0`）。
- **English:** I2C pins must be alternate-function **open-drain** (`GPIO_MODE_AF_OD`) with pull-ups.
- **中文：** I2C 引脚必须配置为复用**开漏**（`GPIO_MODE_AF_OD`）并加上拉电阻。
- **English:** After every EEPROM write, wait ~5 ms (tWR) before the next access.
- **中文：** EEPROM 每次写入后需等待约 5ms（写周期 tWR）才能进行下一次访问。
- **English:** `HAL_I2C_Mem_*` functions handle the "write register address, then restart and read" sequence automatically.
- **中文：** `HAL_I2C_Mem_*` 系列函数自动完成"先写寄存器地址，再重复起始条件读数据"的时序。

## Expected behavior / 预期现象

- **English:** Terminal prints `AT24C02 found at 0xA0`, then byte verify `OK` and string verify `OK`.
- **中文：** 终端打印 `检测到 AT24C02`，随后单字节与字符串校验均为 `OK`。
- **English:** `NOT found` → check SCL/SDA wiring, pull-ups and that the address pins are grounded.
- **中文：** 若提示未检测到 → 检查 SCL/SDA 接线、上拉电阻以及地址引脚是否接地。
