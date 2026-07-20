#!/usr/bin/env python3
"""STM32 HAL 字典构建脚本：校验 data/*.json，注入模板，生成单文件 hal-dict.html。

用法 / Usage:
    python3 tools/build.py            # 构建
    python3 tools/build.py --check    # 只校验数据，不生成
"""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA_DIR = ROOT / "data"
SRC_DIR = ROOT / "src"
OUT_FILE = ROOT / "hal-dict.html"

# 模块显示顺序（文件名 -> 期望的 module 名）
MODULE_ORDER = [
    ("core", "HAL"), ("rcc", "RCC"), ("cortex", "CORTEX"),
    ("gpio", "GPIO"), ("dma", "DMA"), ("uart", "UART"), ("spi", "SPI"),
    ("i2c", "I2C"), ("adc", "ADC"), ("tim", "TIM"), ("rtc", "RTC"),
    ("wdg", "WDG"), ("flash", "FLASH"), ("pwr", "PWR"),
]

REQUIRED_ENTRY_KEYS = ("name", "sig", "desc")
OPTIONAL_ENTRY_KEYS = ("cat", "params", "ret", "ex", "tip", "rel")


def load_and_validate():
    modules, errors, seen = [], [], {}
    for stem, expect_module in MODULE_ORDER:
        path = DATA_DIR / f"{stem}.json"
        if not path.exists():
            errors.append(f"缺失文件: {path}")
            continue
        try:
            data = json.loads(path.read_text(encoding="utf-8"))
        except json.JSONDecodeError as e:
            errors.append(f"{path.name}: JSON 语法错误: {e}")
            continue
        for key in ("module", "title", "entries"):
            if key not in data:
                errors.append(f"{path.name}: 缺少顶层字段 {key!r}")
        if data.get("module") != expect_module:
            errors.append(f"{path.name}: module 应为 {expect_module!r}，实际 {data.get('module')!r}")
        if not isinstance(data.get("entries"), list):
            errors.append(f"{path.name}: entries 必须是数组")
            continue
        for i, entry in enumerate(data["entries"]):
            where = f"{path.name} 第{i + 1}条({entry.get('name', '?')})"
            for key in REQUIRED_ENTRY_KEYS:
                if not entry.get(key):
                    errors.append(f"{where}: 缺少必填字段 {key!r}")
            for key in entry:
                if key not in REQUIRED_ENTRY_KEYS + OPTIONAL_ENTRY_KEYS:
                    print(f"  警告: {where}: 未知字段 {key!r}（将被忽略）")
            name = entry.get("name", "")
            if name in seen:
                errors.append(f"{where}: 词条名重复，已见于 {seen[name]}")
            seen[name] = path.name
            if "params" in entry and not all(isinstance(p, list) and len(p) == 2 for p in entry["params"]):
                errors.append(f"{where}: params 必须是 [名字, 说明] 二元组数组")
            if "rel" in entry and not all(isinstance(r, str) for r in entry["rel"]):
                errors.append(f"{where}: rel 必须是字符串数组")
        modules.append(data)
    return modules, errors


def build(modules):
    template = (SRC_DIR / "template.html").read_text(encoding="utf-8")
    css = (SRC_DIR / "style.css").read_text(encoding="utf-8")
    js = (SRC_DIR / "app.js").read_text(encoding="utf-8")
    data_json = json.dumps(modules, ensure_ascii=False, separators=(",", ":"))
    # 防止 JSON 中出现的 "</script>" 提前结束脚本块
    data_json = data_json.replace("</", "<\\/")

    html = template.replace("/*__STYLE_CSS__*/", css)
    html = html.replace("/*__APP_DATA__*/", data_json)
    html = html.replace("/*__APP_JS__*/", js)
    for placeholder in ("/*__STYLE_CSS__*/", "/*__APP_DATA__*/", "/*__APP_JS__*/"):
        assert placeholder not in html, f"占位符未替换: {placeholder}"
    OUT_FILE.write_text(html, encoding="utf-8")
    return OUT_FILE


def main():
    modules, errors = load_and_validate()
    total = 0
    print("== 词条统计 ==")
    for m in modules:
        n = len(m["entries"])
        total += n
        print(f"  {m['module']:8s} {m['title']:<16s} {n:3d} 条")
    print(f"  {'合计':8s} {'':16s} {total:3d} 条")

    if errors:
        print("\n== 校验失败 ==", file=sys.stderr)
        for e in errors:
            print(f"  ✗ {e}", file=sys.stderr)
        sys.exit(1)

    if "--check" in sys.argv:
        print("\n校验通过 ✓")
        return
    out = build(modules)
    size_kb = out.stat().st_size / 1024
    print(f"\n构建完成 ✓  {out}  ({size_kb:.0f} KB)")
    print("用浏览器打开即可使用：xdg-open hal-dict.html")


if __name__ == "__main__":
    main()
