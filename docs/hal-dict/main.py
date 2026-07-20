#!/usr/bin/env python3
"""
STM32 HAL 字典 — 原生窗口启动器
双击运行 / python3 main.py

依赖（Linux）: sudo apt install python3-gi python3-gi-cairo gir1.2-webkit2-4.0
依赖（Windows）: pip install pywebview
无依赖时自动用浏览器打开。
"""
import os, sys, json, webbrowser
from pathlib import Path

HERE = Path(__file__).resolve().parent
HTML = HERE / "hal-dict.html"

if not HTML.exists():
    print(f"错误：找不到 {HTML}", file=sys.stderr)
    sys.exit(1)


def open_browser():
    """fallback: 用浏览器打开"""
    webbrowser.open(HTML.as_uri())
    print(f"已用浏览器打开: {HTML.as_uri()}")


def open_webview():
    """pywebview 方式：原生窗口"""
    try:
        import webview
    except ImportError:
        open_browser()
        return
    webview.create_window("STM32 HAL 字典", HTML.as_uri(), width=1100, height=700)
    webview.start()


if __name__ == "__main__":
    if "--browser" in sys.argv:
        open_browser()
    else:
        open_webview()
