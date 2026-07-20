# 03 SPI / SPI 总线

**English:** Talk to a W25Qxx SPI NOR flash chip: read its JEDEC ID, erase a 4 KB sector, program a page with a message, read it back and verify — the exact sequence used in every real flash driver.

**中文：** 与 W25Qxx SPI NOR Flash 芯片通信：读取 JEDEC ID、擦除 4KB 扇区、向页中写入一段消息、读回并校验——这正是所有真实 Flash 驱动使用的标准流程。

## Hardware / 硬件连接

| SPI1 | Pin 引脚 | W25Qxx pin | Notes 说明 |
|---|---|---|---|
| CS | PA4 | CS# | Software controlled / 软件控制 |
| SCK | PA5 | CLK | |
| MISO | PA6 | DO | |
| MOSI | PA7 | DI | |
| 3.3V / GND | — | VCC / GND | WP# and HOLD# also to 3.3V / WP#、HOLD# 同样接 3.3V |

USART1 (PA9/PA10, 115200) is used for `printf` output. / USART1 用于 printf 输出。

## CubeMX setup / CubeMX 配置

1. **RCC → HSE = Crystal**; **USART1 = Asynchronous**; **SPI1 = Full-Duplex Master**. / HSE 选晶振；USART1 异步；SPI1 全双工主机。
2. No NVIC needed — this example uses blocking transfers. / 本例使用阻塞式传输，无需开中断。
3. Replace `Core/Src/main.c` with this module's `main.c`. / 覆盖 main.c。

## Key HAL APIs / 关键 HAL API

| API | Purpose 作用 |
|---|---|
| `HAL_SPI_Transmit` | Send bytes / 发送字节 |
| `HAL_SPI_Receive` | Receive bytes (clock out dummy 0xFF) / 接收字节 |
| `HAL_SPI_TransmitReceive` | Full-duplex exchange / 全双工交换 |

## W25Qxx command flow / W25Qxx 指令流程

| Step 步骤 | Command 指令 | Notes 说明 |
|---|---|---|
| Read ID 读 ID | `0x9F` | Returns 3 bytes; `EF 40 16` = Winbond W25Q32 / 返回 3 字节 |
| Write enable 写使能 | `0x06` | Required before erase/program / 擦除/写入前必须 |
| Sector erase 扇区擦除 | `0x20` + 24-bit addr | 4 KB, sets bits to 1 / 擦除后全为 0xFF |
| Page program 页编程 | `0x02` + addr + data | ≤ 256 B, can only flip 1→0 / 最多 256 字节 |
| Read data 读数据 | `0x03` + addr | | 
| Wait ready 等待就绪 | `0x05` poll BUSY bit | Erase takes tens of ms / 擦除需几十毫秒 |

## Expected behavior / 预期现象

- **English:** Terminal prints `JEDEC ID: EF 40 16 (Winbond detected)`, then `Written`/`Read back` lines with `Hello SPI Flash!` and `Verify: OK`.
- **中文：** 终端打印 `JEDEC ID: EF 40 16（检测到华邦芯片）`，随后显示写入与读回的 `Hello SPI Flash!`，校验结果为 `OK`。
- **English:** If ID reads `00 00 00` or `FF FF FF` → check wiring, CS, and power.
- **中文：** 若 ID 读出 `00 00 00` 或 `FF FF FF` → 请检查接线、片选与供电。
