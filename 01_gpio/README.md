# 01 GPIO / GPIO 通用输入输出

**English:** The "Hello World" of embedded: blink the Blue Pill onboard LED (PC13) and read a push button (PA0) by polling. Button pressed → LED blinks fast; released → slow.

**中文：** 嵌入式版的 "Hello World"：让 Blue Pill 板载 LED（PC13）闪烁，并用轮询方式读取按键（PA0）。按下按键 → LED 快闪；松开 → 慢闪。

## Hardware / 硬件连接

| Signal 信号 | Pin 引脚 | Notes 说明 |
|---|---|---|
| LED | PC13 | Onboard, active LOW / 板载，低电平点亮 |
| Button 按键 | PA0 | Other side to 3.3V, internal pull-down / 另一端接 3.3V，使用内部下拉 |

## CubeMX setup / CubeMX 配置

1. New project for **STM32F103C8Tx**, set **RCC → HSE = Crystal/Ceramic Resonator**.
   新建 **STM32F103C8Tx** 工程，**RCC → HSE** 选晶振。
2. No peripheral config needed — GPIO is fully configured in code.
   无需外设配置，GPIO 全部在代码中初始化。
3. Replace `Core/Src/main.c` with this module's `main.c`, build, flash.
   用本目录的 `main.c` 覆盖 `Core/Src/main.c`，编译烧录。

## Key HAL APIs / 关键 HAL API

| API | Purpose 作用 |
|---|---|
| `HAL_GPIO_Init` | Configure pin mode/speed/pull / 配置引脚模式、速度、上下拉 |
| `HAL_GPIO_WritePin` | Drive pin high/low / 输出高低电平 |
| `HAL_GPIO_TogglePin` | Flip pin state / 翻转引脚电平 |
| `HAL_GPIO_ReadPin` | Read pin state / 读取引脚电平 |
| `HAL_Delay` | Blocking delay in ms (SysTick) / 毫秒级阻塞延时 |

## Key concepts / 核心概念

- **English:** Always enable the GPIO port clock (`__HAL_RCC_GPIOx_CLK_ENABLE`) **before** configuring pins.
- **中文：** 配置引脚**之前**必须先使能 GPIO 端口时钟（`__HAL_RCC_GPIOx_CLK_ENABLE`）。
- **English:** Output modes: push-pull (`GPIO_MODE_OUTPUT_PP`) vs open-drain (`GPIO_MODE_OUTPUT_OD`). Input modes: floating, pull-up, pull-down, analog.
- **中文：** 输出模式：推挽（`GPIO_MODE_OUTPUT_PP`）与开漏（`GPIO_MODE_OUTPUT_OD`）；输入模式：浮空、上拉、下拉、模拟。

## Expected behavior / 预期现象

- **English:** LED blinks every 500 ms; while holding the button it blinks every 100 ms.
- **中文：** LED 每 500ms 闪烁一次；按住按键时变为每 100ms 闪烁一次。
