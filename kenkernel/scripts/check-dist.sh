#!/bin/bash
# Validate the KenKernel release artifacts produced by package-anykernel.sh.
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
DIST="${1:-$ROOT/kenkernel/dist}"
VERSION="${2:-1.0.0}"

MAGISKBOOT_SHA256="0b19472b291ce9033c29a83155ff4c1b18be9d1d17d901d63e50f57436378762"

fail() {
	echo "check-dist: $*" >&2
	exit 1
}

ZIP="$DIST/KenKernel-v${VERSION}-pettyl-AnyKernel3.zip"

for f in \
	"$ZIP" \
	"$DIST/KenKernel-v${VERSION}-pettyl-zImage" \
	"$DIST/KenKernel-v${VERSION}-pettyl-dt.img" \
	"$DIST/KenKernel-v${VERSION}-pettyl_defconfig" \
	"$DIST/SHA256SUMS"; do
	[ -s "$f" ] || fail "missing or empty file: $f"
done

echo "== Verifying SHA256SUMS"
( cd "$DIST" && sha256sum -c SHA256SUMS )

command -v unzip >/dev/null 2>&1 || fail "unzip is required"
command -v python3 >/dev/null 2>&1 || fail "python3 is required"

echo "== Checking AnyKernel3 ZIP structure"
unzip -tq "$ZIP" >/dev/null || fail "corrupt ZIP: $ZIP"

entries=$(unzip -Z1 "$ZIP")
for required in \
	META-INF/com/google/android/update-binary \
	META-INF/com/google/android/updater-script \
	anykernel.sh \
	tools/ak3-core.sh \
	tools/magiskboot \
	Image \
	dt.img; do
	grep -Fxq "$required" <<< "$entries" || fail "ZIP is missing $required"
done

if grep -Eq '(^|/)zImage$' <<< "$entries"; then
	fail "ZIP must ship the raw Image, not zImage"
fi

ak3_script=$(unzip -p "$ZIP" anykernel.sh)
grep -Fxq 'device.name1=pettyl' <<< "$ak3_script" || fail "AnyKernel device check is not pettyl"
grep -Fxq 'BLOCK=/dev/block/bootdevice/by-name/boot;' <<< "$ak3_script" || fail "unexpected boot block"

echo "== Checking pinned MagiskBoot v30.7"
magiskboot_sha=$(unzip -p "$ZIP" tools/magiskboot | sha256sum | awk '{print $1}')
[ "$magiskboot_sha" = "$MAGISKBOOT_SHA256" ] || fail "ZIP tools/magiskboot does not match pinned v30.7 build"

if [ -f "$ROOT/out/arch/arm/boot/Image" ]; then
	echo "== Checking ZIP Image matches out/arch/arm/boot/Image"
	zip_image_sha=$(unzip -p "$ZIP" Image | sha256sum | awk '{print $1}')
	raw_image_sha=$(sha256sum "$ROOT/out/arch/arm/boot/Image" | awk '{print $1}')
	[ "$zip_image_sha" = "$raw_image_sha" ] || fail "ZIP Image does not match out/arch/arm/boot/Image"
fi

echo "check-dist: OK ($ZIP)"
