# SPDX-FileCopyrightText: 2026 Musab and the GlassTube contributors
# SPDX-License-Identifier: MIT
#
# Sourced by the packaging scripts (POSIX sh, so also by deb/build.sh): everything that differs between
# x86_64 and aarch64 (Asahi Linux, Raspberry Pi OS, ARM servers), chosen by the machine the script runs on.
# Set GLASSTUBE_ARCH=x86_64|aarch64 to override; the build itself is always native, never emulated.
#
# Variables: arch (the name AppImage and the release files use), deb_arch, multiarch (Debian's library folder),
# base_image/glibc_max (the container the AppImage is built in, and the oldest glibc it runs on), loader (the dynamic linker), ld_tag (how ldconfig -p tags the architecture), qtver/qt_host/qt_aqt_arch/qt_dir
# (aqtinstall's names for the Qt build), python_url, jdk_url, deno_zip and their sums, nvidia (yes|no).
case "${GLASSTUBE_ARCH:-$(uname -m)}" in
x86_64 | amd64)
    arch=x86_64 deb_arch=amd64 multiarch=x86_64-linux-gnu loader=ld-linux-x86-64.so.2 ld_tag=x86-64
    qtver=6.10.2 qt_host=linux qt_aqt_arch=linux_gcc_64 qt_dir=gcc_64
    python_arch=x86_64
    python_sha=6774c7f49ee21c1723f7ac91961a5bf9f3ee3ae6e4d82ff58bd358958b546461
    jdk_arch=x64 jdk_sha=bb8a93f9ae6e7a693b2b721e85dbeff26ae1a77447985a8d7afcdd9c7cf6222e
    deno_sha=e890975bc2549807bbcc0b584ffafda72cc7c93349dd99c80483dd784f6c4609
    breeze_ver=6.6.5
    wayland_plugins=libqwayland.so extra_modules='waylandcompositor;svg' # Qt 6.10 has one Wayland platform plugin
    nvidia=yes
    base_image=ubuntu:22.04 glibc_max=2.35
    ;;
aarch64 | arm64)
    # Qt's own arm64 binaries stop at 6.9.3 (GlassTube needs 6.8 or newer) and need glibc 2.38, so the aarch64
    # AppImage is built on Ubuntu 24.04 (glibc 2.39): Fedora Asahi, Debian 13 and Ubuntu 24.04 or newer run it.
    arch=aarch64 deb_arch=arm64 multiarch=aarch64-linux-gnu loader=ld-linux-aarch64.so.1 ld_tag=AArch64
    qtver=6.9.3 qt_host=linux_arm64 qt_aqt_arch=linux_gcc_arm64 qt_dir=gcc_arm64
    python_arch=aarch64
    python_sha=2e6b3576f96d5b8861e4c265ea6db3d19eb24027bbd6c22f044544989444b20b
    jdk_arch=aarch64 jdk_sha=8c72816a6b308842d5ed1f13e5826b69c567da4784f7238d7e800efa71fe54b1
    deno_sha=d49596c20b9788cf8f5d8ddf644103d4bde56ed239753f0bdb92ba9361d51905
    breeze_ver=6.5.5 # Breeze 6.6 needs Qt 6.10; 6.5 builds with Qt 6.8 and newer
    wayland_plugins='libqwayland-egl.so;libqwayland-generic.so' extra_modules=svg # Qt 6.9's two (no Compositor addon installed)
    nvidia=no
    base_image=ubuntu:24.04 glibc_max=2.39
    ;;
*)
    echo "unsupported architecture: ${GLASSTUBE_ARCH:-$(uname -m)}" >&2
    exit 1
    ;;
esac
deno_version=2.9.8
python_url=https://github.com/astral-sh/python-build-standalone/releases/download/20261124/cpython-3.12.16+20261124-$python_arch-unknown-linux-gnu-install_only.tar.gz
jdk_url=https://github.com/adoptium/temurin21-binaries/releases/download/jdk-21.0.13.1%2B2/OpenJDK21U-jdk_${jdk_arch}_linux_hotspot_21.0.13.1_2.tar.gz
deno_zip=deno-$arch-unknown-linux-gnu.zip
deno_url=https://github.com/denoland/deno/releases/download/v$deno_version/$deno_zip
