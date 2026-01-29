#!/usr/bin/env bash
set -euo pipefail


BASE="${1:-http://127.0.0.1:8080}"


req() {
local method="$1"
local path="$2"
echo "==> $method $path"
# -m 2: 最多等 2 秒；--max-time 在网络抖动时防挂死
curl -is -m 2 -X "$method" "$BASE$path" | sed -n '1,30p'
echo
}


req PUT /user/login
req PUT /mix
req OPTIONS /mix
