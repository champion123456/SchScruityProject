#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

PYTHON="${PYTHON:-python3}"

# 1. 没有虚拟环境就创建
if [ ! -d ".venv" ]; then
  echo "[run] 创建虚拟环境 .venv ..."
  "$PYTHON" -m venv .venv
fi

# 2. 安装/更新依赖；SKIP_PIP=1 时仅在依赖缺失时安装
NEED_PIP=0
if [ "${SKIP_PIP:-0}" != "1" ]; then NEED_PIP=1; fi
if ! .venv/bin/python -c "import flask, waitress" >/dev/null 2>&1; then NEED_PIP=1; fi
if [ "$NEED_PIP" = "1" ]; then
  echo "[run] 安装/更新依赖 ..."
  .venv/bin/python -m pip install --upgrade pip -q
  .venv/bin/pip install -q -r requirements.txt \
    -i https://mirrors.aliyun.com/pypi/simple/ --trusted-host mirrors.aliyun.com
fi

# 3. 启动服务
export HOST="${HOST:-0.0.0.0}"
export PORT="${PORT:-5000}"
export THREADS="${THREADS:-8}"
echo "[run] 启动 http://${HOST}:${PORT}，线程 ${THREADS}"
exec .venv/bin/python app.py
