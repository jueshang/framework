#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
set -a
[ -f .env ] && source .env
set +a

PORT="${1:-8080}"
exec ./build/gomoku_server "$PORT"
