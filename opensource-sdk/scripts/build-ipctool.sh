#!/usr/bin/env bash
set -euo pipefail
SRC="${1:-/home/thedayg0ne/work/ipctool}"
BUILD="${2:-/home/thedayg0ne/work/build-ipctool-rts3903}"
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
source "$ROOT/opensource-sdk/scripts/env-rsdk-4.8.5.sh"

cmake -S "$SRC" -B "$BUILD" \
  -DCMAKE_C_COMPILER="$CC" \
  -DCMAKE_C_FLAGS="-D_GNU_SOURCE -Os -march=5281" \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_SHARED_LIBS=OFF
cmake --build "$BUILD" --target ipctool ipcinfo -j"$(nproc)"
file "$BUILD/ipctool" || true
