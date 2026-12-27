#!/bin/bash
# Assemble the KenKernel AnyKernel3 flashable ZIP for pettyl and release assets.
set -e

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
: "${OUT:=$ROOT/out}"
: "${VERSION:=1.0.0}"
: "${DIST:=$ROOT/kenkernel/dist}"
ZIMAGE="$OUT/arch/arm/boot/zImage"
IMAGE="$OUT/arch/arm/boot/Image"
DTIMG="$ROOT/kenkernel/prebuilt/dt.img"
DEFCONFIG="$ROOT/arch/arm/configs/kenkernel_pettyl_defconfig"
AK3="$ROOT/kenkernel/anykernel3"

if [ ! -f "$ZIMAGE" ]; then
	echo "Missing $ZIMAGE; build the kernel first." >&2
	exit 1
fi
if [ ! -f "$IMAGE" ]; then
	echo "Missing $IMAGE; build the kernel first." >&2
	exit 1
fi
if [ ! -f "$DTIMG" ]; then
	echo "Missing $DTIMG." >&2
	exit 1
fi
if [ ! -f "$DEFCONFIG" ]; then
	echo "Missing $DEFCONFIG." >&2
	exit 1
fi

mkdir -p "$DIST"
STAGE=$(mktemp -d)
trap 'rm -rf "$STAGE"' EXIT

cp -a "$AK3/." "$STAGE/"
sed -i "s/^kernel\\.string=KenKernel [^ ]* /kernel.string=KenKernel ${VERSION} /" "$STAGE/anykernel.sh"
# Ship the raw ARM Image, not zImage: MagiskBoot repacks Image into the stock
# pettyl zImage wrapper (stub + gzip + tail), whereas passing zImage would
# wrap it in a second gzip layer and produce an unbootable kernel.
cp -f "$IMAGE" "$STAGE/Image"
cp -f "$DTIMG" "$STAGE/dt.img"

ZIP="$DIST/KenKernel-v${VERSION}-pettyl-AnyKernel3.zip"
rm -f "$ZIP"
(
	cd "$STAGE"
	zip -r9 "$ZIP" META-INF anykernel.sh banner CREDITS.txt tools modules ramdisk patch Image dt.img LICENSE >/dev/null
)

# Raw artifacts for manual boot image building and inspection.
cp -f "$ZIMAGE" "$DIST/KenKernel-v${VERSION}-pettyl-zImage"
cp -f "$DTIMG" "$DIST/KenKernel-v${VERSION}-pettyl-dt.img"
cp -f "$DEFCONFIG" "$DIST/KenKernel-v${VERSION}-pettyl_defconfig"

(
	cd "$DIST"
	sha256sum \
		"KenKernel-v${VERSION}-pettyl-AnyKernel3.zip" \
		"KenKernel-v${VERSION}-pettyl-zImage" \
		"KenKernel-v${VERSION}-pettyl-dt.img" \
		"KenKernel-v${VERSION}-pettyl_defconfig" > SHA256SUMS
)

echo "Created $ZIP"
ls -la "$DIST"
cat "$DIST/SHA256SUMS"
