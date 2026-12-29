#!/bin/bash
cd "$(dirname "$0")"
exec ./Play.command --plugin "$@"
