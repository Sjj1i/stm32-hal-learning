# 06 ADC / 模数转换

**English:** Read a potentiometer on ADC1_IN0 (PA0) two ways: **polling** (start → wait → read, active by default) and **continuous + interrupt** (free-running conversions, results delivered by callback — flip one `#define` to try it).

**中文：** 用两种方式读取接在 ADC1_IN0（PA0）上的电位器：**轮询**（启动 → 等待 → 读取，默认方式）和**连续 + 中断**（自由运行转换，结果通过回调送达——改一个 `#define` 即可切换）。

## Hardware / 硬件连接

| Signal 信号 | Pin 引脚 | Notes 说明 |
|---|---|---|
| ADC1_IN0 | PA0 | Potentiometer wiper; other ends → 3.3V / GND / 电位器抽头，两端接 3.3V 与 GND |
| USART1 | PA9/PA10 | printf output / printf 输出 |

## CubeMX setup / CubeMX 配置

1. **RCC → HSE = Crystal**; **USART1 = Asynchronous**; **ADC1 → enable IN0**. / HSE 选晶振；USART1 异步；ADC1 勾选 IN0。
2. Interrupt mode only: **NVIC tab → "ADC1 and ADC2 global interrupt"**. / 仅中断模式需要：NVIC 页勾选 ADC 全局中断。
3. Replace `Core/Src/main.c` with this module's `main.c`. / 覆盖 main.c。
4. Switch modes with `#define USE_INTERRUPT_MODE 0/1` at the top of `main.c`. / 用文件顶部的宏切换模式。

## Key HAL APIs / 关键 HAL API

| API | Purpose 作用 |
|---|---|
| `HAL_ADCEx_Calibration_Start` | F1-specific: calibrate after power-on / F1 特有：上电后校准 |
| `HAL_ADC_Start` + `HAL_ADC_PollForConversion` + `HAL_ADC_GetValue` | Polling trio / 轮询三步曲 |
| `HAL_ADC_Start_IT` + `HAL_ADC_ConvCpltCallback` | Interrupt pair / 中断组合 |

## Key concepts / 核心概念

- **English:** ADC clock must be ≤ 14 MHz → we use PCLK2/6 = 12 MHz (`HAL_RCCEx_PeriphCLKConfig`).
- **中文：** ADC 时钟不得超过 14MHz → 使用 PCLK2/6 = 12MHz（`HAL_RCCEx_PeriphCLKConfig`）。
- **English:** Resolution is 12-bit (0–4095); voltage = raw × 3.3 V / 4095.
- **中文：** 分辨率为 12 位（0~4095）；电压 = 原始值 × 3.3V / 4095。
- **English:** Don't `printf` inside the ISR — store the value, set a flag, print in the main loop.
- **中文：** 不要在中断里 `printf`——存值、置标志，到主循环里再打印。

## Expected behavior / 预期现象

- **English:** Terminal prints `raw=` and `voltage=` twice per second; turning the potentiometer sweeps values between 0 V and 3.3 V.
- **中文：** 终端每秒打印两次 `raw=` 与 `voltage=`；旋转电位器，数值在 0V~3.3V 之间变化。
