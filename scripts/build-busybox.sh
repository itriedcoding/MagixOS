#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$(dirname "$SCRIPT_DIR")/build"
CONFIG_DIR="$(dirname "$SCRIPT_DIR")/config"
LOG_DIR="${BUILD_DIR}/logs"

BUSYBOX_VERSION=$(cat "${CONFIG_DIR}/busybox.version" 2>/dev/null || echo "1.36.1")
BUSYBOX_SRC="${BUILD_DIR}/busybox-${BUSYBOX_VERSION}"
BUSYBOX_BUILD="${BUILD_DIR}/busybox-build"
ROOTFS_DIR="${BUILD_DIR}/rootfs"

mkdir -p "$LOG_DIR"

log_info() { echo -e "\033[0;32m[BUSYBOX]\033[0m $1"; }

if [[ ! -d "$BUSYBOX_SRC" ]]; then
    echo "BusyBox source not found at $BUSYBOX_SRC"
    exit 1
fi

log_info "Configuring BusyBox..."
mkdir -p "$BUSYBOX_BUILD" "$ROOTFS_DIR"

cp "${CONFIG_DIR}/busybox.config" "${BUSYBOX_SRC}/.config" 2>/dev/null || \
    make -C "$BUSYBOX_SRC" O="$BUSYBOX_BUILD" defconfig

if [[ -f "${CONFIG_DIR}/busybox.config" ]]; then
    cp "${CONFIG_DIR}/busybox.config" "${BUSYBOX_BUILD}/.config"
fi

sed -i 's/# CONFIG_STATIC is not set/CONFIG_STATIC=y/' "${BUSYBOX_BUILD}/.config"

make -C "$BUSYBOX_SRC" O="$BUSYBOX_BUILD" olddefconfig 2>&1 | tee "${LOG_DIR}/busybox-config.log"

log_info "Compiling BusyBox..."
NPROC=$(nproc 2>/dev/null || echo 4)
make -C "$BUSYBOX_SRC" O="$BUSYBOX_BUILD" -j"$NPROC" 2>&1 | tee "${LOG_DIR}/busybox-build.log"

log_info "Installing BusyBox to rootfs..."
make -C "$BUSYBOX_SRC" O="$BUSYBOX_BUILD" CONFIG_PREFIX="${ROOTFS_DIR}" install 2>&1 | tee -a "${LOG_DIR}/busybox-build.log"

log_info "BusyBox build complete!"
log_info "  Installed to: ${ROOTFS_DIR}"
