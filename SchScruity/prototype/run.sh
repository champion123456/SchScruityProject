#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"
APP_DIR="$(pwd)"
SERVICE_NAME="${SERVICE_NAME:-campus}"
PYTHON="${PYTHON:-python3}"
MODE="${1:-auto}"

# systemd 调用时即使旧 unit 没带参数，也强制前台运行，避免递归安装服务
if [ -n "${INVOCATION_ID:-}" ] || [ -n "${JOURNAL_STREAM:-}" ]; then
  MODE="foreground"
fi
if [ "${RUN_FOREGROUND:-0}" = "1" ]; then
  MODE="foreground"
fi
case "$MODE" in
  auto|install|start|service) MODE="service" ;;
  foreground|serve|run) MODE="foreground" ;;
  stop|restart|status) ;;
  -h|--help|help)
    cat <<'EOF'
用法：
  sudo ./run.sh              安装/更新 systemd 服务并启动（SSH 断开也常驻）
  ./run.sh --foreground      前台运行，适合本地调试
  sudo ./run.sh stop         停止常驻服务
  sudo ./run.sh restart      重启常驻服务
  ./run.sh status            查看常驻服务状态

可选环境变量：HOST、PORT、THREADS、SKIP_PIP、SERVICE_NAME
EOF
    exit 0
    ;;
  *)
    echo "[run] 未知参数：$MODE" >&2
    echo "可用：./run.sh | ./run.sh --foreground | ./run.sh stop|restart|status" >&2
    exit 2
    ;;
esac

if [ "$MODE" = "stop" ] || [ "$MODE" = "restart" ] || [ "$MODE" = "status" ]; then
  if ! command -v systemctl >/dev/null 2>&1; then
    echo "[run] 当前系统没有 systemctl，无法管理常驻服务。" >&2
    exit 1
  fi
  if [ "$(id -u)" -eq 0 ]; then SUDO=""; else SUDO="sudo"; fi
  case "$MODE" in
    stop) $SUDO systemctl stop "$SERVICE_NAME" ;;
    restart) $SUDO systemctl restart "$SERVICE_NAME" ;;
    status) systemctl status "$SERVICE_NAME" --no-pager || true ;;
  esac
  exit 0
fi

# 1. 没有虚拟环境就创建
if [ ! -d ".venv" ]; then
  echo "[run] 创建虚拟环境 .venv ..."
  "$PYTHON" -m venv .venv
fi

# 2. 安装/更新依赖；SKIP_PIP=1 时仅在依赖缺失时安装
NEED_PIP=0
if [ "${SKIP_PIP:-0}" != "1" ]; then NEED_PIP=1; fi
if ! .venv/bin/python -c "import flask, waitress, openai" >/dev/null 2>&1; then NEED_PIP=1; fi
if [ "$NEED_PIP" = "1" ]; then
  echo "[run] 安装/更新依赖 ..."
  .venv/bin/python -m pip install --upgrade pip -q
  .venv/bin/pip install -q -r requirements.txt \
    -i https://mirrors.aliyun.com/pypi/simple/ --trusted-host mirrors.aliyun.com
fi

export HOST="${HOST:-0.0.0.0}"
export PORT="${PORT:-5000}"
export THREADS="${THREADS:-8}"

start_foreground() {
  echo "[run] 前台启动 http://${HOST}:${PORT}，线程 ${THREADS}"
  exec .venv/bin/python app.py
}

if [ "$MODE" = "foreground" ]; then
  start_foreground
fi

# 3. 默认：写入 systemd 服务并启动，保证 SSH 断开后仍常驻
if ! command -v systemctl >/dev/null 2>&1 || [ ! -d /run/systemd/system ]; then
  echo "[run] 未检测到 systemd，改为前台运行（本机调试）。"
  start_foreground
fi

if [ "$(id -u)" -eq 0 ]; then
  SUDO=""
else
  SUDO="sudo"
fi

UNIT_FILE="/etc/systemd/system/${SERVICE_NAME}.service"
UNIT_CONTENT="[Unit]
Description=Campus Inspection (Flask + Waitress)
After=network.target

[Service]
Type=simple
User=root
WorkingDirectory=${APP_DIR}
Environment=HOST=${HOST}
Environment=PORT=${PORT}
Environment=THREADS=${THREADS}
Environment=SKIP_PIP=1
Environment=PYTHONUNBUFFERED=1
ExecStart=${APP_DIR}/run.sh --foreground
Restart=always
RestartSec=3

[Install]
WantedBy=multi-user.target
"

echo "[run] 写入常驻服务 ${UNIT_FILE} ..."
printf '%s' "$UNIT_CONTENT" | $SUDO tee "$UNIT_FILE" >/dev/null
$SUDO systemctl daemon-reload
$SUDO systemctl enable "$SERVICE_NAME" >/dev/null
$SUDO systemctl restart "$SERVICE_NAME"

echo "[run] 已启动常驻服务 ${SERVICE_NAME}"
echo "[run] 访问 http://<服务器IP>:${PORT}"
echo "[run] 查看状态：./run.sh status"
echo "[run] 查看日志：sudo journalctl -u ${SERVICE_NAME} -f"
