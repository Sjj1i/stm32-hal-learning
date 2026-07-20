# 05 TIM / 定时器与 PWM

**English:** Two timer output tricks on TIM3: CH1 generates a 1 kHz PWM whose duty cycle ramps up/down for a breathing-LED effect; CH2 runs in output-compare toggle mode blinking a second LED with **zero CPU involvement**.

**中文：** 在 TIM3 上演示两种定时器输出：CH1 产生 1kHz PWM，占空比来回变化形成呼吸灯效果；CH2 使用输出比较翻转模式让第二个 LED 闪烁，全程**不占用 CPU**。

## Hardware / 硬件连接

| TIM3 | Pin 引脚 | Notes 说明 |
|---|---|---|
| CH1 (PWM) | PA6 | LED + 330Ω → GND (breathing / 呼吸灯) |
| CH2 (OC toggle) | PA7 | LED + 330Ω → GND (steady blink / 稳定闪烁) |

## CubeMX setup / CubeMX 配置

1. **RCC → HSE = Crystal**; **TIM3 → Clock Source = Internal Clock**, CH1 = PWM Generation CH1, CH2 = Output Compare CH2. / HSE 选晶振；TIM3 内部时钟，CH1 PWM 输出，CH2 输出比较。
2. No NVIC needed. / 无需开中断。
3. Replace `Core/Src/main.c` with this module's `main.c`. / 覆盖 main.c。

## Timing math / 定时计算

| Parameter 参数 | Value 值 | Result 结果 |
|---|---|---|
| TIM3 clock | 72 MHz | APB1 (36 MHz) ×2 for timers / APB1 定时器时钟倍频 |
| PSC | 72 − 1 | Counter = 1 MHz (1 µs tick) / 计数频率 1MHz |
| ARR | 1000 − 1 | PWM frequency = 1 kHz / PWM 频率 1kHz |
| CCR1 | 0…1000 | Duty cycle 0…100 % / 占空比 0~100% |

Formula 公式: `PWM freq = 72 MHz / ((PSC+1) × (ARR+1))`, `duty = CCR / (ARR+1)`.

## Key HAL APIs / 关键 HAL API

| API / Macro | Purpose 作用 |
|---|---|
| `HAL_TIM_PWM_Init` / `HAL_TIM_PWM_ConfigChannel` | Configure PWM / 配置 PWM |
| `HAL_TIM_PWM_Start` | Start PWM output / 启动 PWM 输出 |
| `__HAL_TIM_SET_COMPARE` | Change duty at runtime / 运行时修改占空比 |
| `HAL_TIM_OC_Start` | Start output-compare / 启动输出比较 |

## Key concepts / 核心概念

- **English:** APB1 runs at 36 MHz, but its timers get a ×2 multiplier → 72 MHz. Classic STM32F1 gotcha.
- **中文：** APB1 只有 36MHz，但挂载其上的定时器时钟会 ×2 → 72MHz。这是 STM32F1 的经典易错点。
- **English:** PWM mode 1: output is active while CNT < CCR; OC toggle: output flips every time CNT == CCR.
- **中文：** PWM 模式 1：CNT < CCR 时输出有效电平；输出比较翻转：每当 CNT == CCR 输出翻转一次。

## Expected behavior / 预期现象

- **English:** LED on PA6 smoothly fades in and out (breathing); LED on PA7 blinks at a steady rate — even if you halt the CPU in the debugger, PA7 keeps toggling (hardware does it).
- **中文：** PA6 上的 LED 平滑地明暗变化（呼吸效果）；PA7 上的 LED 稳定闪烁——即使调试器暂停 CPU，PA7 仍会继续翻转（由硬件完成）。
