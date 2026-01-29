#!/usr/bin/env bash
set -euo pipefail
BASE="${1:-http://127.0.0.1:8080}"

show() {
  local title="$1"; shift
  echo "==== $title ===="
  "$@" | sed -n '1,40p'
  echo
}

# 基础：200
show "GET /mix => 200"   curl -is -m 2 "$BASE/mix"
show "POST /mix => 200"  curl -is -m 2 -X POST "$BASE/mix"

# Allow 聚合：405
show "PUT /mix => 405 + Allow"     curl -is -m 2 -X PUT "$BASE/mix"
show "DELETE /mix => 405 + Allow"  curl -is -m 2 -X DELETE "$BASE/mix"
show "PUT /user/login => 405 + Allow" curl -is -m 2 -X PUT "$BASE/user/login"

# CORS 预检：204 + headers（带 Origin）
show "OPTIONS /mix (CORS) => 204" curl -is -m 2 -X OPTIONS "$BASE/mix" \
  -H 'Origin: http://localhost:5173' \
  -H 'Access-Control-Request-Method: POST' \
  -H 'Access-Control-Request-Headers: Content-Type'

echo "[OK] smoke_phase1 done"
