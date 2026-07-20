@echo off
REM STM32 HAL 字典 — Windows 启动器
REM 双击运行 / 命令行执行
REM 装 pywebview 可获得原生窗口: pip install pywebview

python main.py
if %errorlevel% neq 0 (
    echo Python 未安装或未在 PATH 中。
    echo 双击 hal-dict.html 用浏览器打开。
    pause
)
