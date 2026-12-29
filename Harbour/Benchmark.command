#!/bin/bash
set -eu
cd "$(dirname "$0")"
size=$(Tools/display.sh drawable)
run="$(date +%Y%m%d-%H%M%S)-$size"
maps=(HarbourWater)
case "${1:-}" in
  --compare-water) maps+=(HarbourPlugin) ;;
  --plugin) maps=(HarbourPlugin) ;;
  "") ;;
  *) echo "Usage: $0 [--compare-water|--plugin]" >&2; exit 2 ;;
esac
mkdir -p Saved/Agent
for mode in hardware software; do
  for map in "${maps[@]}"; do
    name="$run-$map-$mode"
    set --
    if [[ "$map" == HarbourPlugin ]]; then set -- --plugin; fi
    if [[ "$mode" == software ]]; then set -- "$@" --software; fi
    ./Play.command "$@" "-AgentCapture=$name" -AgentCaptureFrames=120 -AgentPerf=10 -AgentCaptureExit -unattended \
      -ExecCmds="r.RayTracing,r.Lumen.HardwareRayTracing,r.ScreenPercentage,r.SecondaryScreenPercentage.GameViewport,r.DynamicRes.OperationMode,r.FullScreenMode,getall WaterBodyInfoMeshComponent StaticMesh" \
      "-abslog=$PWD/Saved/Agent/$name.log"
    python3 Tools/check_benchmark.py "$size" "$mode" "Saved/Agent/$name" "$map"
  done
done
echo "Verified results in Saved/Agent/$run-*"
if [[ "${#maps[@]}" -eq 2 ]]; then
  python3 Tools/compare_water.py "$run"
fi
