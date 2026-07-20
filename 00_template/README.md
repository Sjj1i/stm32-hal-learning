# 00 Template / 工程模板

**English:** Minimal STM32 HAL project skeleton. Every module in this repo is built on top of this file: `HAL_Init()` → `SystemClock_Config()` (HSE 8 MHz → PLL ×9 → 72 MHz) → peripheral init → `while(1)` loop, plus an `Error_Handler()`.

**中文：** 最小 STM32 HAL 工程模板。本仓库所有模块都在此文件基础上编写：`HAL_Init()` → `SystemClock_Config()`（HSE 8MHz → PLL 9 倍频 → 72MHz）→ 外设初始化 → `while(1)` 主循环，外加 `Error_Handler()`。

## How to use / 使用方法

**English:**
1. In STM32CubeIDE create a new project for **STM32F103C8Tx**; set **RCC → HSE = Crystal/Ceramic Resonator** (Blue Pill has an 8 MHz crystal).
2. Replace the generated `Core/Src/main.c` with this `main.c`.
3. Build and flash with your ST-Link.

**中文：**
1. 在 STM32CubeIDE 中新建 **STM32F103C8Tx** 工程；将 **RCC → HSE** 设为 **Crystal/Ceramic Resonator**（Blue Pill 板载 8MHz 晶振）。
2. 用本目录的 `main.c` 覆盖生成的 `Core/Src/main.c`。
3. 使用 ST-Link 编译烧录。

## Clock tree summary / 时钟树概览

| Clock 时钟 | Value 频率 | Source 来源 |
|---|---|---|
| SYSCLK | 72 MHz | HSE 8 MHz × PLL 9 |
| HCLK (AHB) | 72 MHz | SYSCLK / 1 |
| PCLK1 (APB1) | 36 MHz | HCLK / 2 (max allowed / 最大允许值) |
| PCLK2 (APB2) | 72 MHz | HCLK / 1 |
| Flash latency | 2 wait states / 2 等待周期 | required at 72 MHz / 72MHz 必需 |

## Notes / 说明

- **English:** `SystemClock_Config()` and `Error_Handler()` are identical in every module — learn them once here.
- **中文：** `SystemClock_Config()` 与 `Error_Handler()` 在所有模块中完全相同，在这里一次学懂即可。
- **English:** CubeIDE normally splits clock/GPIO setup into `stm32f1xx_hal_msp.c` (`HAL_XXX_MspInit`). For readability, our examples keep everything inside `main.c`.
- **中文：** CubeIDE 通常把时钟/GPIO 配置拆分到 `stm32f1xx_hal_msp.c`（`HAL_XXX_MspInit`）。为了便于阅读，本仓库示例把全部代码集中在 `main.c` 中。
