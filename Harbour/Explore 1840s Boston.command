#!/bin/bash
set -eu
cd "$(dirname "$0")"
plugin=Plugins/CartyxPartner
binary=$plugin/Binaries/Mac/libUnrealEditor-CartyxPartner.dylib
if [[ ! -f "$binary" || -n "$(find "$plugin/Source" "$plugin/CartyxPartner.uplugin" -newer "$binary" -print -quit)" ]]; then
  Tools/build_partner.sh
fi
extra=()
while [[ $# -gt 0 ]]; do
  case "$1" in
    --laptop) extra+=(-CartyxLaptop); shift ;;
    --half|--windowed) extra=(--half "${extra[@]}"); shift ;;
    *) break ;;
  esac
done
exec ./Play.command --boston1840 ${extra[@]+"${extra[@]}"} -EnablePlugins=CartyxPartner "$@"
