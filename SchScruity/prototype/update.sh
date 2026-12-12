#!/usr/bin/env bash
set -euo pipefail

APP_DIR="${APP_DIR:-/opt/campus-inspection}"
SERVICE="${SERVICE:-campus}"
URL="${1:-${UPDATE_URL:-}}"

if [ -z "$URL" ]; then
  echo "用法: sudo ./update.sh <新代码压缩包URL>"
  echo "例如: sudo ./update.sh https://temp.sh/xxxx/campus-inspection.zip"
  exit 1
fi

if [ ! -d "$APP_DIR" ]; then
  echo "目录不存在: $APP_DIR"
  exit 1
fi

TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

echo "[1/6] 下载新代码"
if echo "$URL" | grep -q "temp.sh"; then
  curl -fL -X POST -d inline=true "$URL" -o "$TMP_DIR/pkg.zip"
else
  curl -fL "$URL" -o "$TMP_DIR/pkg.zip"
fi
if ! python3 -m zipfile -l "$TMP_DIR/pkg.zip" >/dev/null 2>&1; then
  echo "下载的文件不是有效压缩包，已终止"
  exit 1
fi
mkdir -p "$TMP_DIR/new"
python3 -m zipfile -e "$TMP_DIR/pkg.zip" "$TMP_DIR/new"
test -f "$TMP_DIR/new/app.py" || { echo "压缩包里没有 app.py"; exit 1; }

echo "[2/6] 备份数据库"
mkdir -p "$APP_DIR/backups"
BACKUP="$APP_DIR/backups/prototype-$(date +%F-%H%M%S).db"
python3 - "$APP_DIR/prototype.db" "$BACKUP" <<'PY'
import os, sqlite3, sys
src, dst = sys.argv[1], sys.argv[2]
if os.path.exists(src):
    s = sqlite3.connect(src)
    d = sqlite3.connect(dst)
    try:
        s.backup(d)
    finally:
        d.close(); s.close()
    print("  ->", dst)
else:
    print("  数据库还不存在，跳过")
PY
ls -1t "$APP_DIR"/backups/prototype-*.db 2>/dev/null | tail -n +11 | xargs -r rm -f || true

echo "[3/6] 更新代码（保留数据库、上传照片和虚拟环境）"
tar -C "$TMP_DIR/new" -cf - \
  --exclude='./prototype.db' \
  --exclude='./static/uploads' \
  --exclude='./.venv' \
  --exclude='./.secret_key' \
  --exclude='./backups' \
  --exclude='./__pycache__' . | tar -C "$APP_DIR" -xf -

echo "[4/6] 安装/更新依赖"
if [ -x "$APP_DIR/.venv/bin/pip" ]; then
  "$APP_DIR/.venv/bin/pip" install -q -r "$APP_DIR/requirements.txt" \
    -i https://mirrors.aliyun.com/pypi/simple/ --trusted-host mirrors.aliyun.com
else
  echo "  未找到 $APP_DIR/.venv，跳过依赖安装"
fi

echo "[5/6] 重启服务"
if systemctl list-unit-files 2>/dev/null | grep -q "^$SERVICE.service"; then
  systemctl restart "$SERVICE"
  sleep 2
  systemctl is-active --quiet "$SERVICE"
  echo "[6/6] 更新成功，服务已重启"
else
  echo "[6/6] 未找到 systemd 服务 $SERVICE，代码已更新；请手动重启程序"
fi
