#!/usr/bin/env bash
# Source this file: source opensource-sdk/scripts/env-rsdk-4.8.5.sh
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
TOOLCHAIN="$ROOT/toolchains/rsdk-4.8.5-5281-EL-3.10-u0.9.33-m32fut-161202"
export PATH="$TOOLCHAIN/bin:$PATH"
export CROSS_COMPILE=mips-linux-uclibc-
export CC=mips-linux-uclibc-gcc
export CXX=mips-linux-uclibc-g++
export AR=mips-linux-uclibc-ar
export RANLIB=mips-linux-uclibc-ranlib
export STRIP=mips-linux-uclibc-strip
export STAGING_DIR="$TOOLCHAIN/mips-linux-uclibc"
export CFLAGS="-march=5281 -mips32 -EL -msoft-float -Os -D_GNU_SOURCE"
export LDFLAGS=""
echo "CC=$CC"
echo "TOOLCHAIN=$TOOLCHAIN"
