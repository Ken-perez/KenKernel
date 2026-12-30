# KenKernel

[![KenKernel CI](https://github.com/Moto-E5-Play-GO-pettyl/KenKernel/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Moto-E5-Play-GO-pettyl/KenKernel/actions/workflows/ci.yml)

Custom Linux **3.18.71-KenKernel** kernel for the **Motorola Moto E5 Play Go** (`pettyl`, MSM8917/MSM8937), based on Motorola's public `oreo-8.1.0-release-pettyl` source.

[Leer en español](README.es.md)

## Boot images

The former `Moto-boot` repository now lives in [`moto-boot/`](moto-boot/): stock `boot.img`, repack and Magisk tooling, Spanish documentation (TTL fix, Droidspaces and releases) and the build workflow. Releases `v1.0.0-ttl-rc1`, `v1.0.0-ttl-rc2` and `v1.0.0-ttl-rc3` remain available in the archived [Moto-boot](https://github.com/Moto-E5-Play-GO-pettyl/Moto-boot/releases) repository.

> **Aviso (v1.0.3):** este README en inglés describe la versión 1.0.0 (GCC 8.3 y configuración anterior). Para la corrección de arranque de v1.0.3 —configuración alineada con stock, F2FS legacy con `CONFIG_F2FS_RESERVED_SPACE=y` y compilación con AOSP GCC 4.8— consulta [README.es.md](README.es.md).

> **Status / warning:** The kernel compiles and the build, configuration, module-symbol, DTB, ZIP and boot-image repack checks are complete. It has **not** been boot-tested on a physical phone in this environment. Flashing a custom kernel can prevent the device from booting or break vendor components. Back up your `boot` partition and keep a stock firmware/recovery image before flashing.
>
> **Packaging fix (2026-12-26):** the first upload of the AnyKernel3 ZIP failed in OrangeFox with `Splitting image failed. Aborting...` because the bundled Magisk v31.1 `magiskboot` rejects the stock `pettyl` zImage (`invalid gzip header`). The release assets were rebuilt with AnyKernel3's Magisk v30.7 `magiskboot` and now ship the raw kernel `Image`, which MagiskBoot recompresses into the stock zImage wrapper. Re-download the ZIP if you got it before this fix and verify it against `SHA256SUMS` (see [Troubleshooting](#troubleshooting)).

## Features

| Feature | What KenKernel adds / enables |
| --- | --- |
| Base kernel | Linux 3.18.71, `3.18.71-KenKernel`, built with ARM GNU Toolchain 8.3-2019.03 (`arm-linux-gnueabi-`) |
| Ramdisk compression | Kernel initramfs/initrd decompression for **gzip, bzip2, lzma, xz, lzo and lz4** (`CONFIG_RD_GZIP/BZIP2/LZMA/XZ/LZO/LZ4=y`, plus `CONFIG_DECOMPRESS_*`) |
| Thermal support | Keeps `CONFIG_THERMAL`/`CONFIG_THERMAL_OF` and `step_wise`, adds `fair_share`, `bang_bang`, `user_space`, `power_allocator`, `CONFIG_CPU_THERMAL=y` and `CONFIG_THERMAL_EMULATION=y` |
| CPU governors | All six built in: `performance`, `powersave`, `userspace`, `ondemand`, `interactive`, `conservative`; default governor changed from `performance` to **`interactive`** |
| Wi-Fi power profiles | Live `balanced`, `powersave` and `performance` profiles for cfg80211 station/P2P-client interfaces through `/sys/kernel/kenkernel/wifi_profile` |
| Live SELinux switch | Root-only `/sys/kernel/kenkernel/selinux_mode` to switch between enforcing and permissive at runtime without the policy `SETENFORCE` permission check; standard `/sys/fs/selinux/enforce` is kept intact |
| Stock WLAN compatibility | Targeted CRC-mismatch compatibility shim for the stock `pronto_wlan.ko` module only (see caveat below) |

## Release artifacts

The release is published on GitHub with the title **KenKernel** (tag `v1.0.0-KenKernel`). Assets:

| Asset | Purpose |
| --- | --- |
| `KenKernel-v1.0.0-pettyl-AnyKernel3.zip` | Flashable AnyKernel3 ZIP for `pettyl` (OrangeFox/TWRP/custom recovery or Kernel Flasher); ships raw `Image`, `dt.img` and pinned MagiskBoot v30.7 |
| `KenKernel-v1.0.0-pettyl-zImage` | Built ARM kernel `zImage` (`out/arch/arm/boot/zImage`) for inspection/manual use |
| `KenKernel-v1.0.0-pettyl-dt.img` | QCDT device-tree image (see DTB note below) |
| `KenKernel-v1.0.0-pettyl_defconfig` | Full kernel configuration used for the build |
| `SHA256SUMS` | SHA-256 checksums for the files above |
| GitHub source archives | Complete source at the release tag, including kernel, build scripts and docs |

The release page is at <https://github.com/elmendezz/KenKernel/releases>.

The flashable ZIP does **not** contain `zImage`: it ships the raw ARM kernel `Image` (`out/arch/arm/boot/Image`) plus `dt.img`, and its bundled MagiskBoot v30.7 (pinned from AnyKernel3 commit `dca9dc3`, SHA-256 `0b19472b291ce9033c29a83155ff4c1b18be9d1d17d901d63e50f57436378762`) recompresses `Image` into the stock `pettyl` zImage wrapper (original stub + gzip payload + 60-byte tail) during installation. Passing a pre-built `zImage` to MagiskBoot's zImage repack path would wrap it in a second gzip layer and produce an unbootable kernel.

## Installation

1. **Back up** your current `boot` partition/firmware. On the phone, with root, this is typically:
   ```sh
   su -c 'dd if=/dev/block/bootdevice/by-name/boot of=/sdcard/boot-backup.img'
   ```
   Also keep the stock firmware or a known-good boot image so you can restore it with fastboot/recovery.
2. Copy `KenKernel-v1.0.0-pettyl-AnyKernel3.zip` to the device.
3. Boot into a custom recovery (for example OrangeFox or TWRP) or use a kernel flashing app that supports AnyKernel3, choose the ZIP and flash it. The ZIP checks the device codename (`pettyl`), is made for the A-only `boot` partition (`/dev/block/bootdevice/by-name/boot`), and only replaces the kernel and `dt.img`; it keeps the existing ramdisk, command line and vendor modules. It rebuilds the kernel section from the raw `Image` inside the stock zImage wrapper using the pinned MagiskBoot v30.7.
4. Reboot. Verify the kernel and live controls:
   ```sh
   uname -r
   # 3.18.71-KenKernel
   su -c 'ls -l /sys/kernel/kenkernel'
   su -c 'cat /sys/kernel/kenkernel/version'
   # 1.0.0
   su -c 'dmesg | grep -i kenkernel'
   ```
5. To uninstall, flash your backed-up `boot` image or restore the stock boot image from firmware with fastboot/recovery.

## Troubleshooting

### `Splitting image failed. Aborting...` in recovery

The initial `KenKernel-v1.0.0-pettyl-AnyKernel3.zip` upload bundled Magisk v31.1's `magiskboot`, which fails to parse the stock `pettyl` boot image:

```text
ZIMAGE_KERNEL
KERNEL_FMT      [gzip]
invalid gzip header
```

AnyKernel3 then aborts with `Splitting image failed. Aborting...` before writing anything to the `boot` partition, so the previous boot image stays intact. The release ZIP was rebuilt on 2026-12-26 with:

- `kenkernel/anykernel3/tools/magiskboot` from AnyKernel3 commit `dca9dc3` (Magisk v30.7 ARM32, SHA-256 `0b19472b291ce9033c29a83155ff4c1b18be9d1d17d901d63e50f57436378762`), which unpacks and repacks the stock `pettyl` boot image correctly.
- The raw kernel `Image` (`out/arch/arm/boot/Image`) instead of `zImage` in the ZIP, as required by MagiskBoot's `ZIMAGE_KERNEL` repack path.

If your ZIP has a different SHA-256 than the one listed in `SHA256SUMS`, download it again. If flashing still fails, check that the device codename is `pettyl` and share the recovery log.

## Live controls: `/sys/kernel/kenkernel`

The kernel registers a small sysfs directory through `CONFIG_KENKERNEL_LIVE=y` (`late_initcall`):

| File | Mode | Read | Write |
| --- | --- | --- | --- |
| `version` | `0444` | `1.0.0` | Read-only |
| `release` | `0444` | `3.18.71-KenKernel` (UTS release) | Read-only |
| `selinux_mode` | `0644` | `enforcing` or `permissive` | `1`/`enforcing`/`enforce`, `0`/`permissive`/`permit`, `toggle` |
| `wifi_profile` | `0644` | `balanced`, `powersave` or `performance` | Profile name/alias or `0`/`1`/`2` |

All writes are **root-only** (`0644`, owner `root`). Values are trimmed of whitespace and compared case-insensitively. Changes are logged with the `kenkernel:` prefix in the kernel log.

### SELinux live switching

```sh
su -c 'cat /sys/kernel/kenkernel/selinux_mode'
su -c 'echo permissive > /sys/kernel/kenkernel/selinux_mode'
su -c 'echo enforcing  > /sys/kernel/kenkernel/selinux_mode'
su -c 'echo toggle     > /sys/kernel/kenkernel/selinux_mode'
```

- Implemented on top of the existing `CONFIG_SECURITY_SELINUX_DEVELOP=y` support. `CONFIG_SECURITY_SELINUX_BOOTPARAM=y` and `CONFIG_SECURITY_SELINUX_BOOTPARAM_VALUE=1` are enabled as well, so the `selinux=0/1` boot parameters are available and SELinux starts enabled by default; the initial enforcing state is still controlled by the boot `enforcing=` parameter/Android init.
- The helper updates `selinux_enforcing` and performs the same side effects as the standard SELinux enforce write: audit record (`AUDIT_MAC_STATUS`), AVC cache reset when entering enforcing, SELinux netlink notification and selinuxfs status update.
- Unlike writing `/sys/fs/selinux/enforce`, this root-only sysfs helper **does not require the SELinux policy's `SETENFORCE` permission**. Treat it as an explicit administrative bypass: use it only on a device you control and understand the security impact of running permissive.
- The standard `/sys/fs/selinux/enforce` control remains available and unchanged.

### Wi-Fi power profiles

```sh
su -c 'cat /sys/kernel/kenkernel/wifi_profile'
su -c 'echo balanced    > /sys/kernel/kenkernel/wifi_profile'
su -c 'echo powersave   > /sys/kernel/kenkernel/wifi_profile'
su -c 'echo performance > /sys/kernel/kenkernel/wifi_profile'
```

| Profile | Numeric / aliases | `power_save` passed to driver | `ps_timeout` |
| --- | --- | --- | --- |
| `balanced` (boot default) | `0`, `default` | on (`true`) | `-1` (driver/default timeout) |
| `powersave` | `1`, `power-save`, `power_save`, `save` | on (`true`) | `500` ms |
| `performance` | `2`, `perf` | off (`false`) | `-1` |

- The profile is implemented in cfg80211 (`net/wireless/core.c`). Writing a profile updates all cfg80211 `STATION` and `P2P_CLIENT` interfaces that have a `net_device`; for interfaces that are up it calls the driver's `set_power_mgmt` operation immediately (under `rtnl_lock`). Down interfaces get the profile applied on their next `NETDEV_UP`.
- The selection is kept in memory only and resets to `balanced` after a reboot. It does not persist across reboots.
- It only affects cfg80211 drivers that implement `set_power_mgmt` (the stock `pronto_wlan`/`wlan` driver is a cfg80211 driver). If a driver call fails, the write returns `-EIO` and the error is logged; some profiles may not be supported by every driver/firmware combination.

## Stock WLAN module compatibility

The Moto E5 Play Go stock firmware ships a proprietary `pronto_wlan.ko` module (ELF module name `wlan`) built against a **private** stock kernel:

```text
Linux version 3.18.71-perf-g7e74af04b65b-04212-g247d1e567ef3
(hudsoncm@ilclbld156) (gcc version 4.8 (GCC)) #1 SMP PREEMPT Fri Jun 26 01:18:48 CDT 2020
```

The public `oreo-8.1.0-release-pettyl` source does not reproduce the private stock kernel's genksyms CRCs. In our build:

- The stock module has 289 `__versions` records (including `module_layout`).
- All 289 symbols exist in the KenKernel export table (`out/Module.symvers`: 9,085 exports; no missing symbols).
- **174 CRCs match and 115 differ** (for example `module_layout`: stock `0xe7a9cdfd` vs KenKernel `0xb09bf70e`). Comparing struct layouts in the disassembly showed that the mismatch comes from recursively nested Motorola-private type changes, not from a missing symbol.

To let the stock Wi-Fi module load, `kernel/module.c` contains a deliberately narrow compatibility path:

- Only modules whose internal name is `wlan` or `pronto_wlan` are allowed to ignore CRC mismatches/missing symbol versions.
- Every other module still goes through strict `CONFIG_MODVERSIONS` checks.
- The first mismatch logs a warning and the module/kernel is tainted with `TAINT_FORCED_MODULE`:
  ```text
  KenKernel: wlan: enabling stock WLAN module CRC compatibility (first mismatch: ...); kernel tainted
  ```
- **Caveat:** bypassing CRCs is not a proof of ABI safety. If the private stock module relies on a struct field or layout that differs from the public source, Wi-Fi could fail or behave unpredictably. The source tree does not redistribute `pronto_wlan.ko`; the phone's existing vendor module is used. If Wi-Fi is unstable, collect `dmesg` output and restore the stock boot image.

## Build from source

### Requirements

- Linux (tested in Ubuntu 24.04 under WSL2), GNU make, host GCC, bc, bison, flex, Python 3 and standard kernel build tools.
- ARM GNU Toolchain **8.3-2019.03**, `arm-linux-gnueabi-` (32-bit ARM little-endian). For example:
  ```sh
  export CROSS_COMPILE="$HOME/toolchains/gcc-arm-8.3-2019.03-x86_64-arm-linux-gnueabi/bin/arm-linux-gnueabi-"
  export PATH="$(dirname "$CROSS_COMPILE"):$PATH"
  ```
  The tree includes small compatibility fixes for building this 3.18 source with GCC 8/Python 3/host GCC.
- The `dt.img` used for packaging is already in `kenkernel/prebuilt/dt.img`. Optional `make ... dtbs` builds `out/arch/arm/boot/dts/qcom/msm8917-pettyl-p0.dtb`.

### Build and package

```sh
# from the repository root
export CROSS_COMPILE="$HOME/toolchains/gcc-arm-8.3-2019.03-x86_64-arm-linux-gnueabi/bin/arm-linux-gnueabi-"
export PATH="$(dirname "$CROSS_COMPILE"):$PATH"

./kenkernel/scripts/build-kenkernel.sh
./kenkernel/scripts/package-anykernel.sh
```

`build-kenkernel.sh` runs `kenkernel_pettyl_defconfig` and builds `zImage` (and the raw `Image`) into `out/` with `KBUILD_BUILD_USER=kenkernel`, `KBUILD_BUILD_HOST=github-actions`, `KBUILD_BUILD_TIMESTAMP="2026-12-26 12:00:00 UTC"` and `KBUILD_BUILD_VERSION=1` (all overridable by environment variables). `package-anykernel.sh` stages the raw `Image` (`out/arch/arm/boot/Image`) and `dt.img` into the flashable ZIP and creates the raw release artifacts (`zImage`, `dt.img`, `defconfig`) and `SHA256SUMS` under `kenkernel/dist/`.

Useful manual commands:

```sh
export ARCH=arm
export CROSS_COMPILE="$HOME/toolchains/gcc-arm-8.3-2019.03-x86_64-arm-linux-gnueabi/bin/arm-linux-gnueabi-"
export PATH="$(dirname "$CROSS_COMPILE"):$PATH"
export LOCALVERSION=""
make O=out CC="${CROSS_COMPILE}gcc" kenkernel_pettyl_defconfig
make O=out CC="${CROSS_COMPILE}gcc" -j"$(nproc)" zImage
scripts/extract-ikconfig out/arch/arm/boot/zImage | grep -E 'KENKERNEL|RD_XZ|CPU_FREQ_DEFAULT_GOV'
```

### Continuous integration (GitHub Actions)

Two workflows automate the build and release process:

| Workflow | Trigger | What it does |
| --- | --- | --- |
| [`.github/workflows/ci.yml`](.github/workflows/ci.yml) | Push to `main`, pull requests, manual dispatch | Lints the helper scripts, downloads and caches ARM GNU Toolchain 8.3-2019.03, resolves the next `vX.Y.Z-KenKernel` version, builds `zImage`/`Image`, packages the AnyKernel3 ZIP, runs `kenkernel/scripts/check-dist.sh`, and uploads the `kenkernel-pettyl` artifact for 14 days. On pushes to `main` and manual runs it also publishes a GitHub Release for the new version with the verified assets |
| [`.github/workflows/release.yml`](.github/workflows/release.yml) | Push of a `v*` tag | Reuses the CI build and publishes the verified `kenkernel/dist/*` assets to the GitHub Release for that tag |

The verification script can also be run locally after packaging:

```sh
./kenkernel/scripts/check-dist.sh kenkernel/dist 1.0.0
```

It checks `SHA256SUMS`, the ZIP structure, that the ZIP ships the raw `Image` (never `zImage`), that `anykernel.sh` targets `pettyl`, that the bundled `magiskboot` matches the pinned v30.7 SHA-256, and that the ZIP `Image` matches `out/arch/arm/boot/Image`.

## Source provenance and changes

- Base repository: [`elmendezz/android_kernel_motorola_pettyl`](https://github.com/elmendezz/android_kernel_motorola_pettyl), commit `c8ca6b01843be44bdbd15b2a7e5dbd1488c65675`.
- Upstream Motorola source: [`MotorolaMobilityLLC/kernel-msm`](https://github.com/MotorolaMobilityLLC/kernel-msm), branch `oreo-8.1.0-release-pettyl`, commit `4966618947cb38a2802f1052aa234006d70ed355`. The mirror tree and upstream tree are effectively the same kernel source (the mirror differs mainly in workflow/documentation/script files).
- F2FS repair: the mirror contained broken symlinks for F2FS files. `fs/f2fs/`, `include/linux/f2fs_fs.h`, `include/trace/events/f2fs.h` and `Documentation/filesystems/f2fs.txt` were restored with real files from Motorola's [`motorola-kernel`](https://github.com/MotorolaMobilityLLC/motorola-kernel) branch `oreo-8.1.0-release-pettyl`, commit `dd8e437c38c5947f132bfb8f57214c79048550f3`.
- Build compatibility fixes: `arch/arm/Makefile` (`cc-option` for `CFLAGS_ABI`), `scripts/dtc/Makefile` (`-fcommon`), `scripts/gcc-wrapper.py` (Python 3), `arch/arm/include/asm/uaccess.h` (GCC 8 `__put_user_check` register constraint).
- New KenKernel code and configuration:
  - `arch/arm/configs/kenkernel_pettyl_defconfig` — full stock-derived `pettyl` configuration with KenKernel features.
  - `include/linux/kenkernel.h` and `drivers/misc/kenkernel_live.c` — version string and `/sys/kernel/kenkernel` controls; wired in `drivers/misc/Kconfig`/`Makefile`.
  - `security/selinux/selinuxfs.c` — live SELinux mode helper.
  - `net/wireless/core.c` — cfg80211 Wi-Fi profile implementation and hook points.
  - `kernel/module.c` — targeted stock `wlan`/`pronto_wlan` CRC compatibility shim.
  - `kenkernel/` — AnyKernel3 packaging template with pinned MagiskBoot v30.7 ARM32, prebuilt `dt.img`, build/package scripts.
- The obsolete mirror-maintenance workflows under `.github/workflows/` (repository cloning/moving helpers) are not included in the published KenKernel tree.

### DTB / `dt.img` note

`make ... dtbs` builds `out/arch/arm/boot/dts/qcom/msm8917-pettyl-p0.dtb` (217,020 bytes). This built DTB has been verified **byte-for-byte identical** to the FDT at offset `0x800` in the stock QCDT image (`dt.img`, 219,136 bytes). Because `dtbTool` is not present in the source tree, `kenkernel/prebuilt/dt.img` reuses the stock QCDT container with that verified DTB; the DTS source itself is unmodified from the device kernel source.

## Verification performed

- Kernel build succeeded with GCC 8.3.0 (`3.18.71-KenKernel`), producing ARM `zImage` and `Image`.
- Embedded config in `zImage` (`scripts/extract-ikconfig`) confirms all requested features: `RD_GZIP/BZIP2/LZMA/XZ/LZO/LZ4=y`, thermal governors, `CPU_THERMAL=y`, `THERMAL_EMULATION=y`, default `interactive`, all six governors, `SECURITY_SELINUX_BOOTPARAM=y`, `SECURITY_SELINUX_DEVELOP=y`, `KENKERNEL_LIVE=y`, `CONFIG_LOCALVERSION="-KenKernel"`.
- `vmlinux` contains the `kenkernel_*` symbols and sysfs strings (`/sys/kernel/kenkernel`, `selinux_mode`, `wifi_profile`).
- Stock module CRC inventory: 289 records, 174 matching, 115 mismatching, 0 missing; the compatibility shim covers only the `wlan` module.
- AnyKernel3 ZIP passed `unzip -t` and contains `META-INF/`, `anykernel.sh`, `tools/` (including the pinned MagiskBoot v30.7 ARM32 binary), `Image`, `dt.img`, `LICENSE` and the device configuration (`device.name1=pettyl`); it does not contain `zImage`.
- End-to-end repack test against the real stock `pettyl` `boot.img` (16,777,216 bytes, SHA-256 `a776a545069435fe1564395d643e5a252e4d11c0f40ee2428869b12b39ea182a`) with MagiskBoot v30.7 (x86_64 and the shipped ARM32 binary under QEMU) produced a 16,777,216-byte `boot-new.img` that passes `magiskboot verify`: header fields (kernel/ramdisk addresses, tags, page size, extra size, OS version, cmdline) are unchanged; the kernel section keeps the stock zImage stub and 60-byte tail with a gzip stream that decompresses to the built `Image` (`sha256 5670f8e5c8becfaceac65728ceb9426e86597c1893d5590d690c491daf558f63`), zero padding to the original zImage size, the 4-byte raw Image size and the stock tail; `extra` is byte-identical to `dt.img`; the repacked ramdisk keeps the stock entries, modes and contents; and the boot header SHA-1 ID is valid.
- Reproduced the original failure with the stock `boot.img` and Magisk v31.1 `magiskboot` (`invalid gzip header`), confirming that both pinning MagiskBoot v30.7 and shipping raw `Image` are required.
- SHA-256 checksums are generated in `SHA256SUMS` during packaging.

## Known limitations

- **No physical hardware test yet:** the repacked boot image has been validated at file level and with host/QEMU tools, but booting, display, touch, cellular, Wi-Fi, thermal behavior and SELinux policy behavior have not been verified on a Moto E5 Play Go.
- Stock `pronto_wlan.ko` loading taints the kernel and depends on the CRC compatibility shim; private ABI differences remain a risk.
- The live SELinux control requires root and intentionally bypasses the policy `SETENFORCE` check; keep enforcing mode unless you have a specific need.
- The Wi-Fi profile is not stored in persistent storage and resets to `balanced` on reboot.
- Additional thermal governors/CPU thermal support depend on the thermal zones and cpufreq drivers present in this device's stock kernel/DTB.
- The flashable ZIP modifies only the `boot` image and does not include kernel modules; vendor modules stay in `/vendor`/`/system`.

## Credits and license

- Linux kernel source is licensed under the GNU General Public License v2; see `COPYING` and the original copyright headers.
- Motorola Mobility source and device configuration are credited to their respective repositories and authors.
- AnyKernel3 packaging is by osm0sis and contributors; its license is included at `kenkernel/anykernel3/LICENSE`.
- KenKernel modifications and documentation: elmendezz / KenKernel contributors.
