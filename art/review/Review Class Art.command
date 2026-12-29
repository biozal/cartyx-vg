#!/bin/bash
set -eu
cd "$(dirname "$0")"
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
url=http://127.0.0.1:4381/
if ! curl -fsS "${url}api/review" >/dev/null 2>&1; then
  if [[ ! -d node_modules/pngjs ]]; then npm ci --ignore-scripts --no-audit --no-fund; fi
  nohup node server.mjs > "${TMPDIR:-/tmp}/cartyx-review.log" 2>&1 </dev/null &
  for i in {1..30}; do
    if curl -fsS "${url}api/review" >/dev/null 2>&1; then break; fi
    sleep .2
  done
fi
curl -fsS "${url}api/review" >/dev/null
open "$url"
