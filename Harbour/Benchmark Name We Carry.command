#!/bin/bash
set -eu
cd "$(dirname "$0")"
size=$(Tools/display.sh drawable)
name="$(date +%Y%m%d-%H%M%S)-$size-BostonWalk"
mkdir -p Saved/Agent
queries="r.Lumen.ScreenProbeGather.DownsampleFactor,r.Lumen.ScreenProbeGather.TracingOctahedronResolution,r.Lumen.TranslucencyVolume.Enable,r.Water.SingleLayer.Reflection,r.Water.SingleLayer.Reflection.DownsampleFactor"
./"Play Name We Carry.command" -PartnerTest -ChapterWalk -unattended "-AgentCapture=$name" -AgentCaptureFrames=220 -AgentPerf=55 -AgentCaptureExit \
  -ExecCmds="r.RayTracing,r.Lumen.HardwareRayTracing,r.ScreenPercentage,r.SecondaryScreenPercentage.GameViewport,r.DynamicRes.OperationMode,r.FullScreenMode,$queries" \
  "-abslog=$PWD/Saved/Agent/$name.log"
grep 'CHAPTER traversed' "Saved/Agent/$name.log" || { echo 'Traversal did not finish.'; exit 1; }
python3 Tools/check_benchmark.py "$size" hardware "Saved/Agent/$name" BostonChapter --performance
