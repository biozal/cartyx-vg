#!/bin/bash
set -eu
cd "$(dirname "$0")"
editor="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
if ! test -x "$editor"; then echo "Waiting for Unreal Engine 5.9 to finish installing is required before launching."; exit 1; fi
if ! test -f Content/Study/Harbour.umap; then
  echo "Generating the harbour..."
  Tools/generate.sh
fi

if ! test -f Content/Study/HarbourWater.umap; then
  Tools/generate.sh water
fi

map=/Game/Study/HarbourWater
edit=false
software=false
original=false
window_mode=-fullscreen
half_screen=false
while [[ $# -gt 0 ]]; do
  case "$1" in
    --title) map=/Game/Study/TitleScreen ;;
    --boston) map=/Game/Study/BostonWharf ;;
    --boston1840) map=/Game/Study/Boston1840_Chunk1 ;;
    --boston1840-chunk2) map=/Game/Study/Boston1840_Chunk2 ;;
    --boston1840-chunk3) map=/Game/Study/Boston1840_Chunk3 ;;
    --boston1840-chunk4) map=/Game/Study/Boston1840_Chunk4 ;;
    --chapter) map=/Game/Study/BostonChapter ;;
    --plugin) map=/Game/Study/HarbourPlugin ;;
    --editor) edit=true ;;
    --software) software=true ;;
    --original) original=true ;;
    --half|--windowed) half_screen=true; window_mode=-windowed ;;
    *) break ;;
  esac
  shift
done
if [[ "$map" == /Game/Study/TitleScreen && ! -f Content/Study/TitleScreen.umap ]]; then
  Tools/generate.sh title_screen
fi
if [[ "$map" == /Game/Study/HarbourPlugin && ! -f Content/Study/HarbourPlugin.umap ]]; then
  Tools/generate.sh plugin_water
fi
if [[ "$map" == /Game/Study/BostonWharf && ! -f Content/Study/BostonWharf.umap ]]; then
  Tools/generate.sh boston
fi
if [[ "$map" == /Game/Study/BostonChapter && ! -f Content/Study/BostonChapter.umap ]]; then
  Tools/generate.sh chapter
fi
if [[ "$map" == /Game/Study/Boston1840_Chunk1 && ! -f Content/Study/Boston1840_Chunk1.umap ]]; then
  Tools/generate.sh build_boston_1840_chunk1
fi
if [[ "$map" == /Game/Study/Boston1840_Chunk2 && ! -f Content/Study/Boston1840_Chunk2.umap ]]; then
  Tools/generate.sh build_boston_1840_chunk2
fi
if [[ "$map" == /Game/Study/Boston1840_Chunk3 && ! -f Content/Study/Boston1840_Chunk3.umap ]]; then
  Tools/generate.sh build_boston_1840_chunk3
fi
if [[ "$map" == /Game/Study/Boston1840_Chunk4 && ! -f Content/Study/Boston1840_Chunk4.umap ]]; then
  Tools/generate.sh build_boston_1840_chunk4
fi
if [[ "$map" == /Game/Study/Boston1840* ]]; then
  if [[ " $* " != *" -EnablePlugins=CartyxPartner "* ]]; then
    set -- -EnablePlugins=CartyxPartner "$@"
  fi
fi
if [[ ( "$map" == /Game/Study/Boston* || "$map" == /Game/Study/TitleScreen ) && "$original" == false ]]; then
  echo "Using Boston Performance lighting"
  set -- -SystemSettings=Performance "$@"
fi
if "$software"; then set -- -noraytracing "$@"; fi
if "$edit"; then exec "$editor" "$PWD/CartyxHarbour.uproject" "$map" -sm6 "$@"; fi
size=$(Tools/display.sh)
# A headless render has no macOS title or notch inset. Match the game drawable.
if [[ " $* " == *" -RenderOffscreen "* ]]; then size=$(Tools/display.sh drawable); fi
if "$half_screen"; then
  read -r size left top <<< "$(Tools/display.sh half)"
  set -- "-WinX=$left" "-WinY=$top" -ForceRes "$@"
elif [[ " $* " == *" -CartyxLaptop "* ]]; then
  read -r size left top <<< "$(Tools/display.sh laptop)"
  set -- "-WinX=$left" "-WinY=$top" -ForceRes "$@"
fi
[[ "$size" =~ ^[1-9][0-9]*x[1-9][0-9]*$ ]] || { echo "Cannot determine display resolution." >&2; exit 1; }
echo "Launching $map ${window_mode#-} at $size"
if [[ " $* " == *" -DockFit "* ]]; then
  echo "Long Wharf character study. F cycles faces, T cycles dyes, N compares original residents."
  echo "P toggles detail, H compares head sizes, B changes build, Z changes view."
elif [[ "$map" == /Game/Study/BostonChapter || "$map" == /Game/Study/TitleScreen ]]; then
  echo "Cartyx — Episode 1: Âmes Perdues."
  echo "Use the Title Screen to start a New Game, Continue or Load a saved journey, adjust Settings, or view Credits."
elif [[ "$map" != /Game/Study/HarbourPlugin ]]; then echo "Press R to switch between calm and rough water."; fi
sound_flag=()
if [[ " $* " == *" -unattended "* || " $* " == *" -RenderOffscreen "* ]]; then sound_flag=(-NoSound); fi
exec "$editor" "$PWD/CartyxHarbour.uproject" "$map" -game "$window_mode" -ResX="${size%x*}" -ResY="${size#*x}" -enablehighdpi -sm6 -NoSplash ${sound_flag[@]+"${sound_flag[@]}"} -NoP4 "-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False" "$@"
