# 10 WDG / 看门狗（IWDG / WWDG）

**English:** The independent watchdog (IWDG) as a safety net: feed it regularly and nothing happens; stop feeding (software hang) and it resets the MCU after ~6.5 s. The demo deliberately hangs so you can watch the reset happen and read back the reset-cause flag on the next boot.

**中文：** 独立看门狗（IWDG）作为安全兜底：按时喂狗则一切正常；停止喂狗（软件跑飞）约 6.5 秒后强制复位。本实验故意"死机"，让你观察复位过程，并在下次启动时读回复位原因标志。

## Hardware / 硬件连接

| Signal 信号 | Pin 引脚 | Notes 说明 |
|---|---|---|
| USART1 | PA9/PA10 | printf output / printf 输出 |
| LED | PC13 | Onboard / 板载 |

## CubeMX setup / CubeMX 配置

1. **RCC → HSE = Crystal**; **USART1 = Asynchronous**; **IWDG → Activated**. / HSE 选晶振；USART1 异步；激活 IWDG。
2. Replace `Core/Src/main.c` with this module's `main.c`. / 覆盖 main.c。

## Key HAL APIs / 关键 HAL API

| API / Macro | Purpose 作用 |
|---|---|
| `HAL_IWDG_Init` | Start the IWDG (cannot be stopped afterwards!) / 启动 IWDG（之后无法停止！） |
| `HAL_IWDG_Refresh` | Feed the dog (reload counter) / 喂狗（重装载计数器） |
| `__HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST)` | Was the last reset caused by IWDG? / 上次复位是否 IWDG 引起 |
| `__HAL_RCC_CLEAR_RESET_FLAGS` | Clear reset flags / 清除复位标志 |

## Timeout math / 超时计算

`timeout = Reload / (LSI / Prescaler)` — LSI ≈ 40 kHz (RC, not precise! / RC 振荡，不精确)

| Prescaler 分频 | Reload 重装载 | Timeout 超时 |
|---|---|---|
| 64 | 4095 | 40000/64 = 625 Hz → **≈ 6.55 s** |
| 256 | 4095 | ≈ 26.2 s (max / 最大) |

## IWDG vs WWDG / 独立看门狗与窗口看门狗对比

| | IWDG 独立看门狗 | WWDG 窗口看门狗 |
|---|---|---|
| Clock 时钟 | LSI (independent / 独立) | APB1 (system / 系统) |
| Refresh 刷新 | Any time before timeout / 超时前任意时刻 | Only inside a time **window** / 必须在时间**窗口**内 |
| Catches 能发现 | Software hang / 软件跑飞 | Hang **and** too-early refresh (runaway code) / 跑飞**以及**过早刷新（程序乱序） |
| Early warning 预警 | — | EWI interrupt before reset / 复位前可产生提前唤醒中断 |

**WWDG minimal snippet / WWDG 最小示例:**

```c
WWDG_HandleTypeDef hwwdg;
hwwdg.Instance = WWDG;
hwwdg.Init.Prescaler = WWDG_PRESCALER_8;
hwwdg.Init.Window    = 0x50;   /* refresh allowed only when counter < window / 计数器低于窗口值才允许刷新 */
hwwdg.Init.Counter   = 0x7F;
hwwdg.Init.EWIMode   = WWDG_EWI_ENABLE;
HAL_WWDG_Init(&hwwdg);
/* in main loop / 主循环中: HAL_WWDG_Refresh(&hwwdg);  (not too early, not too late / 不早不晚) */
```

## Expected behavior / 预期现象

- **English:** First boot prints `Last reset: power-on`, then 10 feeding rounds; then `Simulating hang` with fast LED blink; ~6.5 s later the board resets and the new boot prints `Last reset: caused by IWDG`.
- **中文：** 首次启动打印"上电或复位引脚"，随后 10 轮喂狗；然后进入"模拟死机"LED 快闪；约 6.5 秒后开发板复位，再次启动时打印"IWDG 看门狗复位"。
