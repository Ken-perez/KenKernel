#!/bin/bash
# Build KenKernel for Motorola Moto E5 Play Go (pettyl).
# CI builds with AOSP GCC 4.8 (arm-eabi-), matching the stock kernel toolchain.
# Also compatible with ARM GNU Toolchain 8.3-2019.03 (arm-linux-gnueabi-).
set -e

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"

: "${CROSS_COMPILE:=arm-eabi-}"
: "${CC:=${CROSS_COMPILE}gcc}"
: "${OUT:=out}"
: "${JOBS:=$(nproc 2>/dev/null || echo 4)}"

export ARCH=arm
export CROSS_COMPILE
export LOCALVERSION=""
export KBUILD_BUILD_USER="${KBUILD_BUILD_USER:-kenkernel}"
export KBUILD_BUILD_HOST="${KBUILD_BUILD_HOST:-github-actions}"
export KBUILD_BUILD_TIMESTAMP="${KBUILD_BUILD_TIMESTAMP:-2026-12-26 12:00:00 UTC}"
export KBUILD_BUILD_VERSION="${KBUILD_BUILD_VERSION:-1}"

make O="$OUT" CC="$CC" kenkernel_pettyl_defconfig
make O="$OUT" CC="$CC" -j"$JOBS" zImage

echo "Built: $ROOT/$OUT/arch/arm/boot/zImage"
