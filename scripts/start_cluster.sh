#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build"
PID_FILE="${ROOT_DIR}/.cache_cluster.pids"

if [[ ! -x "${BUILD_DIR}/cache_node" ]]; then
  echo "cache_node binary not found. Build first with: cmake -S . -B build && cmake --build build"
  exit 1
fi

if [[ -f "${PID_FILE}" ]]; then
  echo "Cluster PID file already exists at ${PID_FILE}. Run scripts/stop_cluster.sh first."
  exit 1
fi

: > "${PID_FILE}"
for port in 5001 5002 5003; do
  nohup "${BUILD_DIR}/cache_node" localhost "${port}" > "${ROOT_DIR}/node-${port}.log" 2>&1 &
  echo "$!" >> "${PID_FILE}"
  echo "started localhost:${port} pid=$!"
done

sleep 1

echo "cluster started"
echo "try: ${BUILD_DIR}/cache_client localhost:5001 localhost:5002 localhost:5003"
