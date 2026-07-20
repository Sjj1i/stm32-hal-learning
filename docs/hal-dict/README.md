# STM32 HAL 字典（F1 学习版）

一个**完全离线的单文件** STM32F1 HAL 库电子字典：200+ 个 HAL API 词条，每条含函数签名、中文解释、参数表、返回值、示例代码、易错点和相关函数跳转。

## 快速开始

直接用浏览器打开最终产物：

```bash
xdg-open hal-dict.html        # Linux
# 或者在文件管理器里双击 hal-dict.html
```

- 左侧栏按模块浏览（HAL / RCC / GPIO / UART / SPI / I2C / TIM / ADC / DMA / RTC / WDG / FLASH / PWR / CORTEX）
- 顶部搜索框支持函数名、签名、中文说明的模糊匹配
- 词条里的「相关函数」芯片可以直接跳转
- ⭐ 收藏会保存在浏览器 localStorage
- 快捷键：`/` 聚焦搜索框，`Esc` 清空搜索，`Enter` 打开第一个结果

## 目录结构

```
├── hal-dict.html      # ★ 最终单文件产物（由 build.py 生成，可直接分发）
├── data/              # 词条数据源（JSON，按模块分文件）
├── src/               # 页面模板 / 样式 / 应用逻辑
│   ├── template.html
│   ├── style.css
│   └── app.js
└── tools/
    └── build.py       # 校验 + 构建脚本（纯标准库，无第三方依赖）
```

## 重新构建 / 扩充词条

```bash
python3 tools/build.py --check   # 只校验 data/*.json
python3 tools/build.py           # 校验并生成 hal-dict.html
```

**扩充词条**：编辑 `data/` 下对应模块的 JSON，按现有词条格式追加即可（`name`/`sig`/`desc` 必填，`cat`/`params`/`ret`/`ex`/`tip`/`rel` 可选），然后重新运行 `build.py`。函数签名请以 ST 官方头文件 [`stm32f1xx-hal-driver`](https://github.com/STMicroelectronics/stm32f1xx-hal-driver) 为准。

## 词条格式说明

| 字段 | 必填 | 说明 |
|---|---|---|
| `name` | ✓ | 函数/宏名（全字典唯一） |
| `sig` | ✓ | 函数签名（与官方头文件一致）或宏调用形式 |
| `desc` | ✓ | 中文解释（做什么 + 什么时候用） |
| `cat` | | 模块内分组名（如「阻塞式收发」「回调函数」） |
| `params` | | `[[参数名, 说明], ...]` |
| `ret` | | 返回值说明 |
| `ex` | | 示例 C 代码（简短、中文注释） |
| `tip` | | 易错点 / 使用技巧 |
| `rel` | | 相关函数名数组（页面内可跳转） |

目标芯片约定：STM32F103C8T6（Blue Pill）@ 72MHz（HSE 8MHz → PLL ×9）。
