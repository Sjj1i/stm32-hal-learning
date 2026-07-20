# 08 Interrupt / 中断系统（NVIC / EXTI）

**English:** Turn the button on PA0 into an interrupt source: pressing it fires EXTI0, the ISR toggles the LED and sets a flag, the main loop just prints. Also shows NVIC priority grouping — the difference between "polling a pin" (module 01) and "reacting to an event".

**中文：** 把 PA0 上的按键变成中断源：按下触发 EXTI0，中断服务函数翻转 LED 并置标志，主循环只负责打印。同时演示 NVIC 优先级分组——体会模块 01"轮询引脚"与"事件驱动"的区别。

## Hardware / 硬件连接

| Signal 信号 | Pin 引脚 | Notes 说明 |
|---|---|---|
| Button 按键 | PA0 | To 3.3V, internal pull-down, rising edge / 接 3.3V，内部下拉，上升沿触发 |
| LED | PC13 | Onboard, active LOW / 板载，低电平点亮 |
| USART1 | PA9/PA10 | printf output / printf 输出 |

## CubeMX setup / CubeMX 配置

1. **RCC → HSE = Crystal**; **USART1 = Asynchronous**. / HSE 选晶振；USART1 异步。
2. Click **PA0 → GPIO_EXTI0**. / 将 PA0 设为 GPIO_EXTI0。
3. **NVIC tab → enable "EXTI line0 interrupt"** so CubeIDE generates `EXTI0_IRQHandler` in `stm32f1xx_it.c` (must call `HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_0)`). / NVIC 页勾选 EXTI line0 中断。
4. Replace `Core/Src/main.c` with this module's `main.c`. / 覆盖 main.c。

## Key HAL APIs / 关键 HAL API

| API | Purpose 作用 |
|---|---|
| `GPIO_MODE_IT_RISING` / `IT_FALLING` / `IT_RISING_FALLING` | Pin interrupt modes / 引脚中断模式 |
| `HAL_GPIO_EXTI_IRQHandler` | Clears the pending bit, calls the callback / 清挂起位并调用回调 |
| `HAL_GPIO_EXTI_Callback` | **Your** ISR code goes here / **你的**中断代码写在这里 |
| `HAL_NVIC_SetPriorityGrouping` / `HAL_NVIC_SetPriority` / `HAL_NVIC_EnableIRQ` | NVIC setup / NVIC 配置 |

## Key concepts / 核心概念

- **English:** On STM32F1, EXTI needs the **AFIO** clock (`__HAL_RCC_AFIO_CLK_ENABLE`) — easy to forget.
- **中文：** STM32F1 上使用 EXTI 必须开 **AFIO** 时钟（`__HAL_RCC_AFIO_CLK_ENABLE`）——很容易忘。
- **English:** Preemption priority decides which ISR can interrupt another; subpriority decides who goes first when both are pending.
- **中文：** 抢占优先级决定谁能打断别人；子优先级决定同时挂起时谁先执行。
- **English:** Every EXTI line has a pending bit; `HAL_GPIO_EXTI_IRQHandler` clears it — forget it and the ISR re-fires forever.
- **中文：** 每条 EXTI 线都有挂起位；`HAL_GPIO_EXTI_IRQHandler` 负责清除——不清除就会无限重复进中断。
- **English:** Mechanical buttons bounce → simple 50 ms timestamp debounce in the ISR.
- **中文：** 机械按键会抖动 → 在中断里用 50ms 时间戳做软件消抖。

## Expected behavior / 预期现象

- **English:** Each button press instantly toggles the LED and prints `Button pressed (N times)`; the main loop never blocks waiting for the pin.
- **中文：** 每次按下按键，LED 立即翻转并打印 `按键按下（第 N 次）`；主循环从不为等待引脚而阻塞。
