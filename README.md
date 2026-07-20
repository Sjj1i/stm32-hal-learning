# STM32 HAL Library Learning Project / STM32 HAL 库学习项目

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

---

**English:** This project is dedicated to learning and mastering the STM32 HAL (Hardware Abstraction Layer) library. It covers fundamental peripherals — GPIO, UART, SPI, I2C, TIM, ADC, DMA, and more — with clear, well-commented example code for each module. Designed for beginners and intermediate developers who want to understand STM32 development from the ground up.

**中文：** 本项目致力于学习和掌握 STM32 HAL（硬件抽象层）库。涵盖 GPIO、UART、SPI、I2C、TIM、ADC、DMA 等基础外设，每个模块提供清晰、带详细注释的示例代码。适合从零开始理解 STM32 开发的初学者和中级开发者。

---

## Table of Contents / 目录

- [Environment Setup / 环境搭建](#environment-setup--环境搭建)
- [Project Structure / 项目结构](#project-structure--项目结构)
- [Peripheral Examples / 外设示例](#peripheral-examples--外设示例)
- [How to Use / 使用方法](#how-to-use--使用方法)
- [License / 许可证](#license--许可证)

## Environment Setup / 环境搭建

**English:**
- IDE: STM32CubeIDE (free, cross-platform)
- HAL Library: STM32CubeFW (auto-managed by CubeIDE)
- Debugger: ST-Link / J-Link
- Target MCUs: STM32F103 (Blue Pill), STM32F407 (Discovery), more to follow

**中文：**
- 开发环境：STM32CubeIDE（免费，跨平台）
- HAL 库：STM32CubeFW（CubeIDE 自动管理）
- 调试器：ST-Link / J-Link
- 目标芯片：STM32F103（Blue Pill）、STM32F407（Discovery），后续增加更多型号

## Project Structure / 项目结构

```
stm32-hal-learning/
├── 00_template/          # Project template / 工程模板
├── 01_gpio/              # GPIO examples / GPIO 示例
├── 02_uart/              # UART communication / 串口通信
├── 03_spi/               # SPI bus / SPI 总线
├── 04_i2c/               # I2C bus / I2C 总线
├── 05_tim/               # Timer / PWM / 定时器与 PWM
├── 06_adc/               # ADC conversion / 模数转换
├── 07_dma/               # DMA transfer / DMA 传输
├── 08_interrupt/         # NVIC / EXTI / 中断系统
├── 09_rtc/               # RTC / Real-Time Clock / 实时时钟
├── 10_wdg/               # Watchdog (IWDG / WWDG) / 看门狗
├── docs/                 # Documentation / 文档
└── LICENSE
```

## Peripheral Examples / 外设示例

| # | Module / 模块 | Topic / 主题 | Status / 状态 |
|---|---------------|-------------|--------------|
| 1 | GPIO | LED blinking, button input / LED 闪烁、按键输入 | 🟢 Planned |
| 2 | UART | Printf redirect, interrupt RX / 重定向 Printf、中断接收 | 🟢 Planned |
| 3 | SPI | Flash read/write, LCD display / Flash 读写、LCD 显示 | 🟢 Planned |
| 4 | I2C | EEPROM, temperature sensor / EEPROM、温度传感器 | 🟢 Planned |
| 5 | TIM | PWM, input capture, output compare / PWM、输入捕获、输出比较 | 🟢 Planned |
| 6 | ADC | Single conversion, continuous mode / 单次转换、连续转换 | 🟢 Planned |
| 7 | DMA | Memory-to-memory, peripheral transfer / 内存到内存、外设传输 | 🟢 Planned |
| 8 | NVIC/EXTI | External interrupt, priority management / 外部中断、优先级管理 | 🟢 Planned |
| 9 | RTC | Calendar, alarm / 日历、闹钟 | 🟢 Planned |
| 10 | IWDG/WWDG | System recovery on hang / 系统死机恢复 | 🟢 Planned |

## How to Use / 使用方法

**English:**
1. Install [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html)
2. Clone this repo: `git clone https://github.com/Sjj1i/stm32-hal-learning.git`
3. Open any sub-project (e.g. `01_gpio`) in CubeIDE
4. Build and flash to your STM32 board
5. Follow the comments in the code to understand each concept

**中文：**
1. 安装 [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html)
2. 克隆本仓库：`git clone https://github.com/Sjj1i/stm32-hal-learning.git`
3. 在 CubeIDE 中打开任意子项目（如 `01_gpio`）
4. 编译并烧录到你的 STM32 开发板
5. 跟随代码注释理解每个概念

## License / 许可证

**English:** This project is licensed under the MIT License — see the [LICENSE](LICENSE) file for details.

**中文：** 本项目采用 MIT 许可证授权 — 详见 [LICENSE](LICENSE) 文件。
