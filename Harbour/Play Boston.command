#!/bin/bash
set -eu
cd "$(dirname "$0")"
exec ./Play.command --boston --software "$@"
