#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
editor="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
# The Water plugin skips building its water info meshes under -NullRHI.
render=(-NullRHI)
if [[ ( "${1:-build}" == gate || "${1:-build}" == fleet ) && "${2:-}" == --plugin ]]; then
  export CARTYX_GATE_PLUGIN=1
fi
if [[ "${1:-build}" == plugin_water || "${1:-build}" == glazing || "${CARTYX_GATE_PLUGIN:-}" == 1 ]]; then
  render=(-AllowCommandletRendering -RenderOffscreen -sm6)
fi
exec "$editor" "$PWD/CartyxHarbour.uproject" -run=pythonscript -EnablePlugins=GeometryScripting -script="$PWD/Tools/${1:-build}.py" "${render[@]}" -nosound -unattended -nop4 -nosplash -stdout -FullStdOutLogOutput
