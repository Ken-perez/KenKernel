# KenKernel

[![KenKernel CI](https://github.com/Moto-E5-Play-GO-pettyl/KenKernel/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Moto-E5-Play-GO-pettyl/KenKernel/actions/workflows/ci.yml)

Kernel Linux **3.18.71-KenKernel** personalizado para el **Motorola Moto E5 Play Go** (`pettyl`, MSM8917/MSM8937), basado en el código público de Motorola para `oreo-8.1.0-release-pettyl`.

[Read in English](README.md)

## Imágenes `boot`

El contenido del antiguo repositorio `Moto-boot` está ahora en [`moto-boot/`](moto-boot/): `boot.img` stock, herramientas de reempaquetado y Magisk, documentación en español (TTL fix, Droidspaces y releases) y el workflow de compilación. Las releases `v1.0.0-ttl-rc1`, `v1.0.0-ttl-rc2` y `v1.0.0-ttl-rc3` siguen disponibles en el repositorio archivado [Moto-boot](https://github.com/Moto-E5-Play-GO-pettyl/Moto-boot/releases).

> **Estado / advertencia:** el kernel compila y las comprobaciones de build, configuración, símbolos de módulos, DTB, ZIP y reempaquetado de la imagen de arranque están completadas. **No** se ha probado el arranque en un teléfono físico en este entorno. Flashear un kernel personalizado puede impedir que el dispositivo arranque o romper componentes del fabricante. Haz una copia de seguridad de tu partición `boot` y conserva una imagen de firmware/recovery stock antes de flashear.
>
> **Corrección de empaquetado (2026-12-26):** el primer ZIP de AnyKernel3 falló en OrangeFox con `Splitting image failed. Aborting...` porque el `magiskboot` de Magisk v31.1 incluido rechaza el `zImage` stock de `pettyl` (`invalid gzip header`). Los assets de la release se reconstruyeron con el `magiskboot` de Magisk v30.7 de AnyKernel3 y ahora incluyen el `Image` crudo del kernel, que MagiskBoot recomprime dentro del envoltorio zImage stock. Vuelve a descargar el ZIP si lo obtuviste antes de esta corrección y verifícalo con `SHA256SUMS` (ver [Solución de problemas](#solución-de-problemas)).
>
> **Corrección de arranque (v1.0.3):** para corregir el bloqueo en el arranque observado en el teléfono, la configuración se alineó con el kernel stock (gobernador `performance` por defecto, sin `CONFIG_CPU_THERMAL`/emulación térmica ni `SECURITY_SELINUX_BOOTPARAM`, y descompresión de initramfs `gzip/bzip2/lzma`), se sincronizó F2FS con la variante legacy de Motorola/LineageOS (con `CONFIG_F2FS_RESERVED_SPACE=y` y el arreglo de concurrencia de `add_free_nid` en `node.c`) y se volvió a compilar con AOSP GCC 4.8 (`arm-eabi-`), el mismo compilador del kernel stock. Aún falta confirmación de arranque en el teléfono.

## Características

| Característica | Qué añade / habilita KenKernel |
| --- | --- |
| Kernel base | Linux 3.18.71, `3.18.71-KenKernel`, compilado con AOSP GCC 4.8 (`arm-eabi-`), el mismo compilador que el kernel stock |
| Configuración alineada con stock | `CONFIG_CPU_FREQ_DEFAULT_GOV_PERFORMANCE=y` (los seis gobernadores de CPU siguen integrados), sin `CONFIG_CPU_THERMAL` ni `CONFIG_THERMAL_EMULATION`, sin `CONFIG_SECURITY_SELINUX_BOOTPARAM` y descompresión de initramfs `gzip/bzip2/lzma` como el kernel stock |
| F2FS legacy | Sincronizado con la variante legacy de Motorola/LineageOS: `CONFIG_F2FS_RESERVED_SPACE=y` con guardas en el código y arreglo de concurrencia de `add_free_nid` en `fs/f2fs/node.c` |
| Perfiles Wi-Fi | Perfiles en caliente `balanced`, `powersave` y `performance` para interfaces cfg80211 station/P2P-client mediante `/sys/kernel/kenkernel/wifi_profile` |
| Cambio de SELinux en caliente | Control solo-root `/sys/kernel/kenkernel/selinux_mode` para alternar entre enforcing y permissive en tiempo de ejecución sin la comprobación de permiso `SETENFORCE` de la política; `/sys/fs/selinux/enforce` estándar se mantiene intacto |
| Compatibilidad con WLAN stock | Ruta de compatibilidad muy específica para discrepancias de CRC del módulo stock `pronto_wlan.ko` (ver advertencia abajo) |

## Artefactos de la Release

La release se publica en GitHub con el título **KenKernel** (etiqueta `vX.Y.Z-KenKernel`). Assets:

| Asset | Propósito |
| --- | --- |
| `KenKernel-vX.Y.Z-pettyl-AnyKernel3.zip` | ZIP AnyKernel3 flasheable para `pettyl` (OrangeFox/TWRP/recovery personalizado o Kernel Flasher); incluye `Image` crudo, `dt.img` y MagiskBoot v30.7 fijado |
| `KenKernel-vX.Y.Z-pettyl-zImage` | `zImage` ARM compilado (`out/arch/arm/boot/zImage`) para inspección/uso manual |
| `KenKernel-vX.Y.Z-pettyl-dt.img` | Imagen QCDT de device-tree (ver nota de DTB abajo) |
| `KenKernel-vX.Y.Z-pettyl_defconfig` | Configuración completa usada en la compilación |
| `SHA256SUMS` | Sumas SHA-256 de los archivos anteriores |
| Archivos fuente de GitHub | Código fuente completo en la etiqueta de release: kernel, scripts de compilación y documentación |

La página de las releases está en <https://github.com/Moto-E5-Play-GO-pettyl/KenKernel/releases>.

El ZIP flasheable **no** contiene `zImage`: incluye el `Image` ARM crudo (`out/arch/arm/boot/Image`) más `dt.img`, y su MagiskBoot v30.7 incluido (fijado desde el commit `dca9dc3` de AnyKernel3, SHA-256 `0b19472b291ce9033c29a83155ff4c1b18be9d1d17d901d63e50f57436378762`) recomprime `Image` dentro del envoltorio zImage stock de `pettyl` (stub original + carga gzip + cola de 60 bytes) durante la instalación. Pasar un `zImage` ya compilado a la ruta de repack zImage de MagiskBoot lo envolvería en una segunda capa gzip y produciría un kernel que no arranca.

## Instalación

1. **Haz una copia de seguridad** de tu partición `boot`/firmware actual. En el teléfono, con root, normalmente:
   ```sh
   su -c 'dd if=/dev/block/bootdevice/by-name/boot of=/sdcard/boot-backup.img'
   ```
   Conserva también el firmware stock o una imagen `boot` que funcione para restaurarla con fastboot/recovery.
2. Copia `KenKernel-vX.Y.Z-pettyl-AnyKernel3.zip` (por ejemplo, la última release `v1.0.3-KenKernel`) al dispositivo.
3. Arranca en un recovery personalizado (por ejemplo OrangeFox o TWRP) o usa una app de flasheo de kernels compatible con AnyKernel3, selecciona el ZIP y flashea. El ZIP comprueba el nombre de dispositivo (`pettyl`), está hecho para la partición `boot` A-only (`/dev/block/bootdevice/by-name/boot`) y solo reemplaza el kernel y `dt.img`; conserva el ramdisk, la línea de comandos y los módulos del fabricante existentes. Reconstruye la sección del kernel desde el `Image` crudo dentro del envoltorio zImage stock usando MagiskBoot v30.7 fijado.
4. Reinicia. Verifica el kernel y los controles en caliente:
   ```sh
   uname -r
   # 3.18.71-KenKernel
   su -c 'ls -l /sys/kernel/kenkernel'
   su -c 'cat /sys/kernel/kenkernel/version'
   # 1.0.0
   su -c 'dmesg | grep -i kenkernel'
   ```
5. Para desinstalar, flashea la imagen `boot` de tu copia de seguridad o restaura la imagen `boot` stock del firmware con fastboot/recovery.

## Solución de problemas

### `Splitting image failed. Aborting...` en recovery

El primer `KenKernel-v1.0.0-pettyl-AnyKernel3.zip` publicado incluía el `magiskboot` de Magisk v31.1, que falla al analizar la imagen de arranque stock de `pettyl`:

```text
ZIMAGE_KERNEL
KERNEL_FMT      [gzip]
invalid gzip header
```

AnyKernel3 aborta entonces con `Splitting image failed. Aborting...` antes de escribir nada en la partición `boot`, así que la imagen de arranque anterior queda intacta. El ZIP de la release se reconstruyó el 2026-12-26 con:

- `kenkernel/anykernel3/tools/magiskboot` del commit `dca9dc3` de AnyKernel3 (Magisk v30.7 ARM32, SHA-256 `0b19472b291ce9033c29a83155ff4c1b18be9d1d17d901d63e50f57436378762`), que desempaqueta y reempaqueta correctamente la imagen `boot` stock de `pettyl`.
- El `Image` crudo del kernel (`out/arch/arm/boot/Image`) en lugar de `zImage` dentro del ZIP, como requiere la ruta de repack `ZIMAGE_KERNEL` de MagiskBoot.

Si tu ZIP tiene un SHA-256 distinto al que aparece en `SHA256SUMS`, vuelve a descargarlo. Si el flasheo sigue fallando, comprueba que el nombre de dispositivo es `pettyl` y comparte el log del recovery.

## Controles en caliente: `/sys/kernel/kenkernel`

El kernel registra un pequeño directorio sysfs mediante `CONFIG_KENKERNEL_LIVE=y` (`late_initcall`):

| Archivo | Modo | Lectura | Escritura |
| --- | --- | --- | --- |
| `version` | `0444` | `1.0.0` | Solo lectura |
| `release` | `0444` | `3.18.71-KenKernel` (release UTS) | Solo lectura |
| `selinux_mode` | `0644` | `enforcing` o `permissive` | `1`/`enforcing`/`enforce`, `0`/`permissive`/`permit`, `toggle` |
| `wifi_profile` | `0644` | `balanced`, `powersave` o `performance` | Nombre/alias de perfil o `0`/`1`/`2` |

Todas las escrituras son **solo para root** (`0644`, propietario `root`). Los valores se recortan de espacios y se comparan sin distinguir mayúsculas/minúsculas. Los cambios se registran con el prefijo `kenkernel:` en el log del kernel.

### Cambio de SELinux en caliente

```sh
su -c 'cat /sys/kernel/kenkernel/selinux_mode'
su -c 'echo permissive > /sys/kernel/kenkernel/selinux_mode'
su -c 'echo enforcing  > /sys/kernel/kenkernel/selinux_mode'
su -c 'echo toggle     > /sys/kernel/kenkernel/selinux_mode'
```

- Implementado sobre el soporte existente `CONFIG_SECURITY_SELINUX_DEVELOP=y`. También están habilitados `CONFIG_SECURITY_SELINUX_BOOTPARAM=y` y `CONFIG_SECURITY_SELINUX_BOOTPARAM_VALUE=1`, por lo que los parámetros de arranque `selinux=0/1` están disponibles y SELinux arranca habilitado por defecto; el estado enforcing inicial sigue controlado por el parámetro `enforcing=` de arranque/init de Android.
- El helper actualiza `selinux_enforcing` y realiza los mismos efectos secundarios que la escritura estándar de enforce de SELinux: registro de auditoría (`AUDIT_MAC_STATUS`), reinicio de la caché AVC al entrar en enforcing, notificación netlink de SELinux y actualización del estado de selinuxfs.
- A diferencia de escribir en `/sys/fs/selinux/enforce`, este helper sysfs solo-root **no requiere el permiso `SETENFORCE` de la política SELinux**. Trátalo como un bypass administrativo explícito: úsalo solo en un dispositivo que controles y conociendo el impacto de seguridad de ejecutar en permissive.
- El control estándar `/sys/fs/selinux/enforce` sigue disponible y sin cambios.

### Perfiles de energía Wi-Fi

```sh
su -c 'cat /sys/kernel/kenkernel/wifi_profile'
su -c 'echo balanced    > /sys/kernel/kenkernel/wifi_profile'
su -c 'echo powersave   > /sys/kernel/kenkernel/wifi_profile'
su -c 'echo performance > /sys/kernel/kenkernel/wifi_profile'
```

| Perfil | Numérico / alias | `power_save` pasado al driver | `ps_timeout` |
| --- | --- | --- | --- |
| `balanced` (por defecto al arrancar) | `0`, `default` | activado (`true`) | `-1` (timeout del driver/por defecto) |
| `powersave` | `1`, `power-save`, `power_save`, `save` | activado (`true`) | `500` ms |
| `performance` | `2`, `perf` | desactivado (`false`) | `-1` |

- El perfil está implementado en cfg80211 (`net/wireless/core.c`). Escribir un perfil actualiza todas las interfaces cfg80211 `STATION` y `P2P_CLIENT` que tienen `net_device`; para las interfaces activas llama inmediatamente a la operación `set_power_mgmt` del driver (bajo `rtnl_lock`). Las interfaces desactivadas reciben el perfil en su siguiente `NETDEV_UP`.
- La selección se mantiene solo en memoria y vuelve a `balanced` tras reiniciar; no persiste entre reinicios.
- Solo afecta a drivers cfg80211 que implementan `set_power_mgmt` (el driver stock `pronto_wlan`/`wlan` es cfg80211). Si falla una llamada del driver, la escritura devuelve `-EIO` y se registra el error; algunos perfiles pueden no estar soportados por ciertas combinaciones driver/firmware.

## Compatibilidad con el módulo WLAN stock

El firmware stock del Moto E5 Play Go incluye un módulo propietario `pronto_wlan.ko` (nombre de módulo ELF `wlan`) compilado contra un kernel stock **privado**:

```text
Linux version 3.18.71-perf-g7e74af04b65b-04212-g247d1e567ef3
(hudsoncm@ilclbld156) (gcc version 4.8 (GCC)) #1 SMP PREEMPT Fri Jun 26 01:18:48 CDT 2020
```

El código público `oreo-8.1.0-release-pettyl` no reproduce los CRC de genksyms del kernel stock privado. En nuestra compilación:

- El módulo stock tiene 289 registros `__versions` (incluido `module_layout`).
- Los 289 símbolos existen en la tabla de exportaciones de KenKernel (`out/Module.symvers`: 9.085 exportaciones; no falta ningún símbolo).
- **174 CRC coinciden y 115 difieren** (por ejemplo `module_layout`: stock `0xe7a9cdfd` frente a KenKernel `0xb09bf70e`). Al comparar layouts de estructuras en el desensamblado se vio que la discrepancia proviene de cambios de tipos privados de Motorola anidados recursivamente, no de un símbolo ausente.

Para permitir que cargue el módulo Wi-Fi stock, `kernel/module.c` contiene una ruta de compatibilidad deliberadamente limitada:

- Solo los módulos cuyo nombre interno es `wlan` o `pronto_wlan` pueden ignorar discrepancias de CRC o versiones de símbolo ausentes.
- El resto de módulos sigue pasando por comprobaciones estrictas de `CONFIG_MODVERSIONS`.
- La primera discrepancia registra un aviso y marca el módulo/kernel con `TAINT_FORCED_MODULE`:
  ```text
  KenKernel: wlan: enabling stock WLAN module CRC compatibility (first mismatch: ...); kernel tainted
  ```
- **Advertencia:** saltarse los CRC no demuestra que la ABI sea segura. Si el módulo stock privado depende de un campo o layout de estructura distinto al del código público, Wi-Fi podría fallar o comportarse de forma impredecible. El código fuente no redistribuye `pronto_wlan.ko`; se usa el módulo de fabricante que ya tiene el teléfono. Si Wi-Fi es inestable, recoge el log de `dmesg` y restaura la imagen `boot` stock.

## Compilar desde el código fuente

### Requisitos

- Linux (probado en Ubuntu 24.04), GNU make, GCC del host, bc, bison, flex, Python 3 y herramientas estándar de compilación de kernel.
- AOSP GCC 4.8 para ARM (`arm-eabi-`), el compilador usado por el kernel stock y por CI. El archivo fijado es `android_prebuilts_gcc_linux-x86_arm_arm-eabi-4.8`, commit `26e93f6af47f7bd3a9beb5c102a5f45e19bfa38a` (SHA-256 del tarball `a59c61f9fff43a977397ad41effd9065bbf39db8dcf19c6364e2ee4e2baf4d2c`). Por ejemplo:
  ```sh
  export CROSS_COMPILE="$HOME/toolchains/arm-eabi-4.8/bin/arm-eabi-"
  export PATH="$(dirname "$CROSS_COMPILE"):$PATH"
  ```
  El árbol también compila con ARM GNU Toolchain 8.3-2019.03 (`arm-linux-gnueabi-`) gracias a los arreglos de compatibilidad para GCC 8/Python 3/GCC del host.
- El `dt.img` usado para empaquetar ya está en `kenkernel/prebuilt/dt.img`. Opcionalmente `make ... dtbs` genera `out/arch/arm/boot/dts/qcom/msm8917-pettyl-p0.dtb`.

### Compilar y empaquetar

```sh
# desde la raíz del repositorio
export CROSS_COMPILE="$HOME/toolchains/arm-eabi-4.8/bin/arm-eabi-"
export PATH="$(dirname "$CROSS_COMPILE"):$PATH"

./kenkernel/scripts/build-kenkernel.sh
./kenkernel/scripts/package-anykernel.sh
```

`build-kenkernel.sh` ejecuta `kenkernel_pettyl_defconfig` y compila `zImage` (y el `Image` crudo) en `out/` con `KBUILD_BUILD_USER=kenkernel`, `KBUILD_BUILD_HOST=github-actions`, `KBUILD_BUILD_TIMESTAMP="2026-12-26 12:00:00 UTC"` y `KBUILD_BUILD_VERSION=1` (todo se puede sobrescribir con variables de entorno). `package-anykernel.sh` incluye el `Image` crudo (`out/arch/arm/boot/Image`) y `dt.img` en el ZIP flasheable y crea los artefactos crudos de la release (`zImage`, `dt.img`, `defconfig`) y `SHA256SUMS` en `kenkernel/dist/`.

Comandos manuales útiles:

```sh
export ARCH=arm
export CROSS_COMPILE="$HOME/toolchains/arm-eabi-4.8/bin/arm-eabi-"
export PATH="$(dirname "$CROSS_COMPILE"):$PATH"
export LOCALVERSION=""
make O=out CC="${CROSS_COMPILE}gcc" kenkernel_pettyl_defconfig
make O=out CC="${CROSS_COMPILE}gcc" -j"$(nproc)" zImage
scripts/extract-ikconfig out/arch/arm/boot/zImage | grep -E 'KENKERNEL|F2FS_RESERVED|CPU_FREQ_DEFAULT_GOV|CPU_THERMAL'
```

### Integración continua (GitHub Actions)

Dos workflows automatizan la compilación y la publicación de releases:

| Workflow | Disparador | Qué hace |
| --- | --- | --- |
| [`.github/workflows/ci.yml`](.github/workflows/ci.yml) | Push a `main`, pull requests, ejecución manual | Revisa los scripts, descarga y cachea AOSP GCC 4.8 (`arm-eabi-`) verificando su SHA-256, comprueba que la imagen resultante use `gcc version 4.8 (GCC)` y la configuración alineada con stock, calcula la siguiente versión `vX.Y.Z-KenKernel`, compila `zImage`/`Image`, empaqueta el ZIP de AnyKernel3, ejecuta `kenkernel/scripts/check-dist.sh` y sube el artefacto `kenkernel-pettyl` durante 14 días. En pushes a `main` y ejecuciones manuales también publica una GitHub Release con la versión nueva y los assets verificados |
| [`.github/workflows/release.yml`](.github/workflows/release.yml) | Push de un tag `v*` | Reutiliza la compilación de CI y publica los assets verificados de `kenkernel/dist/*` en la GitHub Release de ese tag |

El script de verificación también se puede ejecutar en local después de empaquetar:

```sh
./kenkernel/scripts/check-dist.sh kenkernel/dist 1.0.0
```

Comprueba `SHA256SUMS`, la estructura del ZIP, que el ZIP incluya el `Image` crudo (nunca `zImage`), que `anykernel.sh` apunte a `pettyl`, que el `magiskboot` incluido coincida con el SHA-256 fijado de v30.7 y que el `Image` del ZIP coincida con `out/arch/arm/boot/Image`.

## Procedencia del código y cambios

- Repositorio base: [`elmendezz/android_kernel_motorola_pettyl`](https://github.com/elmendezz/android_kernel_motorola_pettyl), commit `c8ca6b01843be44bdbd15b2a7e5dbd1488c65675`.
- Código original de Motorola: [`MotorolaMobilityLLC/kernel-msm`](https://github.com/MotorolaMobilityLLC/kernel-msm), rama `oreo-8.1.0-release-pettyl`, commit `4966618947cb38a2802f1052aa234006d70ed355`. El árbol del espejo y el de upstream son efectivamente el mismo código de kernel (el espejo difiere principalmente en workflows/documentación/scripts).
- Reparación de F2FS: el espejo tenía enlaces simbólicos rotos para archivos F2FS. `fs/f2fs/`, `include/linux/f2fs_fs.h`, `include/trace/events/f2fs.h` y `Documentation/filesystems/f2fs.txt` se restauraron con archivos reales de [`motorola-kernel`](https://github.com/MotorolaMobilityLLC/motorola-kernel), rama `oreo-8.1.0-release-pettyl`, commit `dd8e437c38c5947f132bfb8f57214c79048550f3`.
- Sincronización de F2FS (v1.0.3): `fs/f2fs/Kconfig`, `f2fs.h`, `file.c`, `namei.c`, `node.c` y `super.c` se alinearon con `fs/f2fs_legacy` de LineageOS 16 (variante legacy de Motorola): opción `CONFIG_F2FS_RESERVED_SPACE` con guardas en el código, corrección de concurrencia de `add_free_nid` en `node.c` y `CONFIG_F2FS_RESERVED_SPACE=y` en la defconfig.
- Arreglos de compatibilidad de compilación: `arch/arm/Makefile` (`cc-option` para `CFLAGS_ABI`), `scripts/dtc/Makefile` (`-fcommon`), `scripts/gcc-wrapper.py` (Python 3), `arch/arm/include/asm/uaccess.h` (restricción de registro de `__put_user_check` con GCC 8).
- Código y configuración nuevos de KenKernel:
  - `arch/arm/configs/kenkernel_pettyl_defconfig` — configuración derivada del `.config` del kernel stock de `pettyl`; desde v1.0.3 solo difiere de stock en `CONFIG_LOCALVERSION="-KenKernel"`, `# CONFIG_LOCALVERSION_AUTO is not set`, `CONFIG_NETFILTER_XT_TARGET_HL=y` y `CONFIG_KENKERNEL_LIVE=y`.
  - `include/linux/kenkernel.h` y `drivers/misc/kenkernel_live.c` — cadena de versión y controles `/sys/kernel/kenkernel`; conectados en `drivers/misc/Kconfig`/`Makefile`.
  - `security/selinux/selinuxfs.c` — helper de modo SELinux en caliente.
  - `net/wireless/core.c` — implementación de perfiles Wi-Fi cfg80211 y puntos de enganche.
  - `kernel/module.c` — ruta de compatibilidad de CRC limitada a `wlan`/`pronto_wlan` stock.
  - `kenkernel/` — plantilla de empaquetado AnyKernel3 con MagiskBoot v30.7 ARM32 fijado, `dt.img` precompilado, scripts de compilación/empaquetado.
- Los workflows obsoletos de mantenimiento del espejo bajo `.github/workflows/` (helpers de clonado/movimiento del repositorio) no se incluyen en el árbol publicado de KenKernel.

### Nota sobre DTB / `dt.img`

`make ... dtbs` genera `out/arch/arm/boot/dts/qcom/msm8917-pettyl-p0.dtb` (217.020 bytes). Se comprobó que este DTB es **idéntico byte a byte** al FDT en el offset `0x800` de la imagen QCDT stock (`dt.img`, 219.136 bytes). Como `dtbTool` no está en el árbol fuente, `kenkernel/prebuilt/dt.img` reutiliza el contenedor QCDT stock con ese DTB verificado; el código fuente DTS en sí no está modificado respecto al código del dispositivo.

## Verificación realizada

- Las versiones v1.0.0, v1.0.1 y v1.0.2 compilaron correctamente con GCC 8.3.0 (`3.18.71-KenKernel`), generando `zImage` e `Image` ARM; el intento de arranque en el teléfono con un ZIP de KenKernel no llegó a completarse (pendiente de confirmar qué ZIP se probó exactamente).
- A partir de v1.0.3, CI compila con AOSP GCC 4.8 (`arm-eabi-`) y comprueba en `out/.config`, en la configuración embebida de `zImage` y en el `Image` crudo: `gcc version 4.8 (GCC)`, `CONFIG_NETFILTER_XT_TARGET_HL=y`, `CONFIG_F2FS_RESERVED_SPACE=y`, `CONFIG_CPU_FREQ_DEFAULT_GOV_PERFORMANCE=y`, `CONFIG_CPU_THERMAL` desactivado, `CONFIG_KENKERNEL_LIVE=y` y `CONFIG_LOCALVERSION="-KenKernel"`. La defconfig solo difiere del `.config` stock en las cuatro claves indicadas arriba.
- `vmlinux` contiene los símbolos `kenkernel_*` y las cadenas sysfs (`/sys/kernel/kenkernel`, `selinux_mode`, `wifi_profile`).
- Inventario de CRC del módulo stock: 289 registros, 174 coinciden, 115 difieren, 0 ausentes; la ruta de compatibilidad cubre solo el módulo `wlan`.
- El ZIP AnyKernel3 pasó `unzip -t` y contiene `META-INF/`, `anykernel.sh`, `tools/` (incluido el binario MagiskBoot v30.7 ARM32 fijado), `Image`, `dt.img`, `LICENSE` y la configuración de dispositivo (`device.name1=pettyl`); no contiene `zImage`.
- Prueba de reempaquetado de extremo a extremo contra la `boot.img` stock real de `pettyl` (16.777.216 bytes, SHA-256 `a776a545069435fe1564395d643e5a252e4d11c0f40ee2428869b12b39ea182a`) con MagiskBoot v30.7 (x86_64 y el binario ARM32 incluido bajo QEMU): produjo una `boot-new.img` de 16.777.216 bytes que pasa `magiskboot verify`; los campos de cabecera (direcciones de kernel/ramdisk, tags, tamaño de página, tamaño de extra, versión de OS, cmdline) no cambian; la sección del kernel conserva el stub y la cola de 60 bytes del zImage stock con un flujo gzip que descomprime al `Image` compilado (`sha256 5670f8e5c8becfaceac65728ceb9426e86597c1893d5590d690c491daf558f63`), relleno de ceros hasta el tamaño zImage original, el tamaño de 4 bytes del Image crudo y la cola stock; `extra` es idéntico byte a byte a `dt.img`; el árbol del ramdisk conserva entradas, modos y contenidos stock; y el ID SHA-1 de la cabecera de arranque es válido.
- Se reprodujo el fallo original con la `boot.img` stock y el `magiskboot` de Magisk v31.1 (`invalid gzip header`), confirmando que hacen falta tanto fijar MagiskBoot v30.7 como incluir el `Image` crudo.
- Las sumas SHA-256 se generan en `SHA256SUMS` durante el empaquetado.

## Limitaciones conocidas

- **Aún sin prueba en hardware físico:** la imagen `boot` reempaquetada se ha validado a nivel de archivo y con herramientas de host/QEMU, pero no se han verificado en un Moto E5 Play Go el arranque, pantalla, táctil, telefonía, Wi-Fi, comportamiento térmico ni la política SELinux.
- La carga de `pronto_wlan.ko` stock marca el kernel como tainted y depende de la ruta de compatibilidad de CRC; las diferencias de ABI privada siguen siendo un riesgo.
- El control SELinux en caliente requiere root y salta intencionalmente la comprobación `SETENFORCE` de la política; mantén el modo enforcing salvo que tengas una necesidad concreta.
- El perfil Wi-Fi no se guarda en almacenamiento persistente y vuelve a `balanced` al reiniciar.
- La configuración térmica y de CPU vuelve a ser la stock (sin `CONFIG_CPU_THERMAL`, sin emulación térmica y con gobernador `performance` por defecto) para reducir riesgos de arranque; los perfiles Wi-Fi siguen disponibles mediante `/sys/kernel/kenkernel/wifi_profile`.
- El ZIP flasheable modifica solo la imagen `boot` y no incluye módulos de kernel; los módulos del fabricante permanecen en `/vendor`/`/system`.

## Créditos y licencia

- El código del kernel Linux está licenciado bajo GNU General Public License v2; ver `COPYING` y las cabeceras de copyright originales.
- El código y la configuración de dispositivo de Motorola Mobility se atribuyen a sus repositorios y autores respectivos.
- El empaquetado AnyKernel3 es de osm0sis y colaboradores; su licencia está en `kenkernel/anykernel3/LICENSE`.
- Modificaciones y documentación de KenKernel: elmendezz / colaboradores de KenKernel.
