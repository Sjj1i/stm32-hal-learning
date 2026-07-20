# 09 RTC / 实时时钟

**English:** Set the RTC calendar (date + time), print it every second over UART, and fire an alarm interrupt 20 s after start — watch the date roll over past midnight.

**中文：** 设置 RTC 日历（日期 + 时间），每秒通过串口打印一次，并在启动 20 秒后触发一次闹钟中断——观察跨过午夜时日期的翻转。

## Hardware / 硬件连接

| Signal 信号 | Pin 引脚 | Notes 说明 |
|---|---|---|
| USART1 | PA9/PA10 | printf output / printf 输出 |
| LSE crystal 晶振 | PC14/PC15 | 32.768 kHz, fitted on Blue Pill / Blue Pill 板载 |

## CubeMX setup / CubeMX 配置

1. **RCC → HSE = Crystal AND LSE = Crystal**. / HSE 与 LSE 都选晶振。
2. **USART1 = Asynchronous**; **RTC → Activate Clock Source + Alarm A**. / USART1 异步；RTC 使能时钟源与闹钟 A。
3. **NVIC tab → "RTC alarm interrupt"** so CubeIDE generates `RTC_Alarm_IRQHandler` (must call `HAL_RTC_AlarmIRQHandler(&hrtc)`). / NVIC 页勾选 RTC alarm 中断。
4. Replace `Core/Src/main.c` with this module's `main.c`. / 覆盖 main.c。

## Key HAL APIs / 关键 HAL API

| API | Purpose 作用 |
|---|---|
| `HAL_RTC_SetTime` / `HAL_RTC_GetTime` | Set / read time / 设置/读取时间 |
| `HAL_RTC_SetDate` / `HAL_RTC_GetDate` | Set / read date (software-maintained on F1) / 设置/读取日期（F1 上由软件维护） |
| `HAL_RTC_SetAlarm_IT` + `HAL_RTC_AlarmAEventCallback` | Alarm with interrupt / 闹钟中断 |
| `HAL_RTC_WaitForSynchro` | Wait for register sync after init / 初始化后等待寄存器同步 |

## Key concepts / 核心概念

- **English:** The F1 RTC is only a 32-bit second counter — no calendar registers. HAL keeps the date in software (`hrtc->DateToUpdate`) and rolls it over inside `HAL_RTC_GetTime`. **Always call `GetTime` before `GetDate`.**
- **中文：** F1 的 RTC 只是一个 32 位秒计数器——没有日历寄存器。HAL 用软件维护日期（`hrtc->DateToUpdate`），并在 `HAL_RTC_GetTime` 内完成跨天翻转。**务必先 GetTime 再 GetDate。**
- **English:** The RTC is in the backup domain: enable PWR+BKP clocks and `HAL_PWR_EnableBkUpAccess()` before configuring it. Backup domain survives reset (and VBAT keeps it running) — that's why real projects set the time only when a backup-register flag is absent.
- **中文：** RTC 位于备份域：配置前需开 PWR+BKP 时钟并调用 `HAL_PWR_EnableBkUpAccess()`。备份域在复位后保持（接 VBAT 电池时断电也走时）——所以实际项目会先用备份寄存器标志判断，避免每次复位都重设时间（本例为教学演示，每次启动都重设）。
- **English:** `RTC_AUTO_1_SECOND` lets HAL compute the prescaler (32768 → 1 Hz) automatically.
- **中文：** `RTC_AUTO_1_SECOND` 让 HAL 自动计算分频值（32768 → 1Hz）。

## Expected behavior / 预期现象

- **English:** Terminal prints `2024-01-01 23:59:50`, `...51`, ... rolls over to `2024-01-02 00:00:00`, and at `00:00:10` prints `>>> RTC ALARM fired!`.
- **中文：** 终端从 `2024-01-01 23:59:50` 开始每秒打印，跨午夜变为 `2024-01-02 00:00:00`，到 `00:00:10` 时打印 `>>> RTC ALARM fired!`。
