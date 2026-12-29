#!/bin/bash
set -eu
cd "$(dirname "$0")"
size=$(Tools/display.sh drawable)
run="$(date +%Y%m%d-%H%M%S)-$size"
maps=(HarbourWater)
queries="getall WaterBodyInfoMeshComponent StaticMesh"
case "${1:-}" in
  --boston)
    maps=(BostonWharf)
    queries="r.Lumen.ScreenProbeGather.DownsampleFactor,r.Lumen.ScreenProbeGather.TracingOctahedronResolution,r.Lumen.TranslucencyVolume.Enable,r.Water.SingleLayer.Reflection,r.Water.SingleLayer.Reflection.DownsampleFactor"
    ;;
  --compare-water) maps+=(HarbourPlugin) ;;
  --plugin) maps=(HarbourPlugin) ;;
  "") ;;
  *) echo "Usage: $0 [--boston|--compare-water|--plugin]" >&2; exit 2 ;;
esac
mkdir -p Saved/Agent
for mode in hardware software; do
  for map in "${maps[@]}"; do
    name="$run-$map-$mode"
    set --
    verify=("$size" "$mode" "Saved/Agent/$name" "$map")
    if [[ "$map" == BostonWharf ]]; then
      set -- --boston
      verify+=(--performance)
    fi
    if [[ "$map" == HarbourPlugin ]]; then set -- --plugin; fi
    if [[ "$mode" == software ]]; then set -- "$@" --software; fi
    ./Play.command "$@" "-AgentCapture=$name" -AgentCaptureFrames=120 -AgentPerf=10 -AgentCaptureExit -unattended \
      -ExecCmds="r.RayTracing,r.Lumen.HardwareRayTracing,r.ScreenPercentage,r.SecondaryScreenPercentage.GameViewport,r.DynamicRes.OperationMode,r.FullScreenMode,$queries" \
      "-abslog=$PWD/Saved/Agent/$name.log"
    python3 Tools/check_benchmark.py "${verify[@]}"
  done
done
echo "Verified results in Saved/Agent/$run-*"
if [[ "${#maps[@]}" -eq 2 ]]; then
  python3 Tools/compare_water.py "$run"
fi
