#!/bin/bash
set -eu
cd "$(dirname "$0")"
plugin=Plugins/CartyxPartner
binary=$plugin/Binaries/Mac/libUnrealEditor-CartyxPartner.dylib
if [[ ! -f "$binary" || -n "$(find "$plugin/Source" "$plugin/CartyxPartner.uplugin" -newer "$binary" -print -quit)" ]]; then
  Tools/build_partner.sh
fi
play_flags=()
game_flags=()
while [[ $# -gt 0 ]]; do
  case "$1" in
    --laptop) game_flags+=(-CartyxLaptop); shift ;;
    --half|--windowed) play_flags+=(--half); shift ;;
    *) break ;;
  esac
done
exec ./Play.command --boston1840-chunk4 ${play_flags[@]+"${play_flags[@]}"} -EnablePlugins=CartyxPartner ${game_flags[@]+"${game_flags[@]}"} "$@"
