#!/bin/bash
set -eu
cd "$(dirname "$0")"
plugin=Plugins/CartyxPartner
binary=$plugin/Binaries/Mac/libUnrealEditor-CartyxPartner.dylib
if [[ ! -f "$binary" || -n "$(find "$plugin/Source" "$plugin/CartyxPartner.uplugin" -newer "$binary" -print -quit)" ]]; then
  Tools/build_partner.sh
fi
exec ./Play.command --chapter -EnablePlugins=CartyxPartner "$@"
