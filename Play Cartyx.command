#!/bin/bash
set -eu
cd "$(dirname "$0")/Harbour"
exec ./"Play Cartyx.command" "$@"
