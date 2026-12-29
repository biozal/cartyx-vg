#!/bin/bash
set -eu
cd "$(dirname "$0")"
(
  cd ../art/review
  export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
  if [[ ! -d node_modules/pngjs ]]; then npm ci --ignore-scripts --no-audit --no-fund; fi
  node export-dock.mjs
)
exec ./"Play Name We Carry.command" --laptop -DockFit -noraytracing "$@"
