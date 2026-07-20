#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$(dirname "$SCRIPT_DIR")/build"
CONFIG_DIR="$(dirname "$SCRIPT_DIR")/config"
LOG_DIR="${BUILD_DIR}/logs"

GRUB_VERSION=$(cat "${CONFIG_DIR}/grub.version" 2>/dev/null || echo "2.12")
GRUB_SRC="${BUILD_DIR}/grub-${GRUB_VERSION}"
ROOTFS_DIR="${BUILD_DIR}/rootfs"

mkdir -p "$LOG_DIR"

log_info() { echo -e "\033[0;32m[GRUB]\033[0m $1"; }

if [[ ! -d "$GRUB_SRC" ]]; then
    log_info "GRUB source not found, attempting to use system GRUB..."
    if command -v grub-install &>/dev/null; then
        log_info "System GRUB found, skipping build."
        exit 0
    fi
    log_info "No GRUB available. Install with: sudo apt-get install grub2-common grub-pc-bin"
    exit 1
fi

log_info "Building GRUB for MagixOS..."
cd "$GRUB_SRC"

if [[ ! -f configure ]]; then
    log_info "Running autogen..."
    ./autogen.sh 2>&1 | tee "${LOG_DIR}/grub-autogen.log"
fi

mkdir -p "${BUILD_DIR}/grub-build"
cd "${BUILD_DIR}/grub-build"

log_info "Configuring GRUB..."
"${GRUB_SRC}/configure" \
    --prefix="${ROOTFS_DIR}/usr" \
    --target=x86_64 \
    --with-platform=pc \
    --disable-werror \
    --enable-grub-mkimage \
    2>&1 | tee "${LOG_DIR}/grub-config.log"

log_info "Compiling GRUB..."
NPROC=$(nproc 2>/dev/null || echo 4)
make -j"$NPROC" 2>&1 | tee "${LOG_DIR}/grub-build.log"

log_info "Installing GRUB to rootfs..."
make install 2>&1 | tee -a "${LOG_DIR}/grub-build.log"

log_info "Building GRUB bootloader image..."
grub-mkimage \
    -O i386-pc \
    -o "${BUILD_DIR}/grub-core.img" \
    -p '(hd0,msdos1)/boot/grub' \
    biosdisk part_msdos ext2 fat ntfs normal boot linux \
    2>&1 | tee -a "${LOG_DIR}/grub-build.log"

log_info "GRUB build complete!"
