#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PID_FILE="${ROOT_DIR}/.cache_cluster.pids"

if [[ ! -f "${PID_FILE}" ]]; then
  echo "No cluster PID file found."
  exit 0
fi

while read -r pid; do
  if [[ -n "${pid}" ]] && kill -0 "${pid}" 2>/dev/null; then
    kill "${pid}" 2>/dev/null || true
    echo "stopped pid=${pid}"
  fi
done < "${PID_FILE}"

rm -f "${PID_FILE}"
echo "cluster stopped"
