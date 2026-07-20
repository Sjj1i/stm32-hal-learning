#!/bin/bash
# 构建发布包：打包 hal-dict 为跨平台可直接运行的 zip
# 用法: ./build-release.sh

DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$DIR/.."
HERE="hal-dict"
OUT="hal-dict-release"

set -e

# 1. 重新构建 hal-dict.html
echo "==> 构建 hal-dict.html ..."
python3 "$HERE/tools/build.py" 2>&1 || python3 "$HERE/tools/build.py"

# 2. 创建发布目录
rm -rf "/tmp/$OUT"
mkdir -p "/tmp/$OUT"

# 3. 复制必要文件
cp "$HERE/hal-dict.html"     "/tmp/$OUT/"
cp "$HERE/main.py"           "/tmp/$OUT/"
cp "$HERE/run.sh"            "/tmp/$OUT/"
cp "$HERE/run.bat"           "/tmp/$OUT/"
chmod +x "/tmp/$OUT/run.sh" "/tmp/$OUT/main.py"

# 4. 打包
cd /tmp
rm -f "$OUT.zip" "$OUT.tar.gz"
zip -r "$OUT.zip" "$OUT/" >/dev/null 2>&1
tar czf "$OUT.tar.gz" "$OUT/"

SIZE_ZIP=$(du -h "$OUT.zip"    | cut -f1)
SIZE_TGZ=$(du -h "$OUT.tar.gz" | cut -f1)

echo ""
echo "========================================"
echo "  发布包已生成"
echo "========================================"
echo "  hal-dict-release.zip     ${SIZE_ZIP}"
echo "  hal-dict-release.tar.gz  ${SIZE_TGZ}"
echo ""
echo "  解压后直接:"
echo "    Linux:   ./run.sh"
echo "    Windows: 双击 run.bat 或 hal-dict.html"
echo "========================================"

# 复制回项目目录
cp "$OUT.zip" "$DIR/$OUT.zip" 2>/dev/null || true
cp "$OUT.tar.gz" "$DIR/$OUT.tar.gz" 2>/dev/null || true
