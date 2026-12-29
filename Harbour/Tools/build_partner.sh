#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
ue="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine"
"$ue/Build/BatchFiles/Mac/Build.sh" UnrealEditor Mac Development \
  -Project="$PWD/CartyxHarbour.uproject" -Plugin="$PWD/Plugins/CartyxPartner/CartyxPartner.uplugin" \
  -architecture=arm64 -NoHotReloadFromIDE -WaitMutex
