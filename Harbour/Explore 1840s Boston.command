#!/bin/bash
set -eu
cd "$(dirname "$0")"
plugin=Plugins/CartyxPartner
binary=$plugin/Binaries/Mac/libUnrealEditor-CartyxPartner.dylib
if [[ ! -f "$binary" || -n "$(find "$plugin/Source" "$plugin/CartyxPartner.uplugin" -newer "$binary" -print -quit)" ]]; then
  Tools/build_partner.sh
fi
if [[ "${1:-}" == --laptop ]]; then shift; set -- -CartyxLaptop "$@"; fi
exec ./Play.command --boston1840 -EnablePlugins=CartyxPartner "$@"
