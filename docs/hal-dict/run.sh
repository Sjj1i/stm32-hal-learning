#!/bin/bash
# STM32 HAL 字典 — Linux 启动器
# 用法: ./run.sh          (webview 原生窗口，需 python3-gi + webkit2gtk)
#       ./run.sh --browser (浏览器打开)

DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$DIR"

if ! python3 -c "import gi; gi.require_version('WebKit2','4.0'); from gi.repository import WebKit2" 2>/dev/null; then
    echo "WebKit2GTK 未安装，用浏览器打开。"
    echo "安装: sudo apt install python3-gi python3-gi-cairo gir1.2-webkit2-4.0"
    python3 main.py --browser
else
    python3 main.py "$@"
fi
