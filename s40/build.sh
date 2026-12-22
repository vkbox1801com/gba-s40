#!/usr/bin/env bash
set -euo pipefail
P=$(CDPATH="" cd -- "$(dirname -- "$0")" && pwd)
export S40_SDK_ROOT="${S40_SDK_ROOT:-$HOME/s40}"
source "$S40_SDK_ROOT/tools/env.sh"
export S40_APP_DIR="$P"
export S40_BUILD_DIR="$P/build"
export S40_DIST_DIR="$P/dist"
exec bash "$S40_SDK_ROOT/homebrew/build.sh" gba
