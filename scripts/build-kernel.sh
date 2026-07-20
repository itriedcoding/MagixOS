#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$(dirname "$SCRIPT_DIR")/build"
CONFIG_DIR="$(dirname "$SCRIPT_DIR")/config"
LOG_DIR="${BUILD_DIR}/logs"

KERNEL_VERSION=$(cat "${CONFIG_DIR}/kernel.version" 2>/dev/null || echo "6.6.74")
KERNEL_SRC="${BUILD_DIR}/linux-${KERNEL_VERSION}"
KERNEL_BUILD="${BUILD_DIR}/kernel-build"
CROSS_COMPILE=""
ARCH="x86_64"

mkdir -p "$LOG_DIR"

log_info() { echo -e "\033[0;32m[KERNEL]\033[0m $1"; }

if [[ ! -d "$KERNEL_SRC" ]]; then
    echo "Kernel source not found at $KERNEL_SRC"
    exit 1
fi

log_info "Configuring kernel..."
mkdir -p "$KERNEL_BUILD"

cp "${CONFIG_DIR}/kernel.config" "${KERNEL_SRC}/.config" 2>/dev/null || \
    make -C "$KERNEL_SRC" O="$KERNEL_BUILD" defconfig

if [[ -f "${CONFIG_DIR}/kernel.config" ]]; then
    cp "${CONFIG_DIR}/kernel.config" "${KERNEL_BUILD}/.config"
fi

make -C "$KERNEL_SRC" O="$KERNEL_BUILD" olddefconfig 2>&1 | tee "${LOG_DIR}/kernel-config.log"

log_info "Patching kernel config for MagixOS..."
scripts/config --file "${KERNEL_BUILD}/.config" \
    --enable CONFIG_BLK_DEV_INITRD \
    --enable CONFIG_EXT2_FS \
    --enable CONFIG_EXT3_FS \
    --enable CONFIG_EXT4_FS \
    --enable CONFIG_VFAT_FS \
    --enable CONFIG_FAT_FS \
    --enable CONFIG_NTFS_FS \
    --enable CONFIG_PROC_FS \
    --enable CONFIG_SYSFS \
    --enable CONFIG_TMPFS \
    --enable CONFIG_DEVTMPFS \
    --enable CONFIG_DEVTMPFS_MOUNT \
    --enable CONFIG_TMPFS_POSIX_ACL \
    --enable CONFIG_BLK_DEV_LOOP \
    --enable CONFIG_INPUT_EVDEV \
    --enable CONFIG_SERIAL_8250 \
    --enable CONFIG_SERIAL_8250_CONSOLE \
    --enable CONFIG_VT \
    --enable CONFIG_VT_CONSOLE \
    --enable CONFIG_VT_HW_CONSOLE_BINDING \
    --enable CONFIGFramebuffer_CONSOLE \
    --enable CONFIG_DRM_BOCHS \
    --enable CONFIG_DRM_VBOXVIDEO \
    --enable CONFIG_E1000 \
    --enable CONFIG_E1000E \
    --enable CONFIG_PCNET32 \
    --enable CONFIG_NETDEVICES \
    --enable CONFIG_NET_CORE \
    --enable CONFIG_INET \
    --enable CONFIG_PACKET \
    --enable CONFIG_UNIX \
    --enable CONFIG_INET_TCP_DIAG \
    --enable CONFIG_USB \
    --enable CONFIG_USB_XHCI_HCD \
    --enable CONFIG_USB_EHCI_HCD \
    --enable CONFIG_USB_OHCI_HCD \
    --enable CONFIG_USB_STORAGE \
    --enable CONFIG_USB HID \
    --enable CONFIG_HID_GENERIC \
    --enable CONFIG_NLS_CODEPAGE_437 \
    --enable CONFIG_NLS_ISO8859_1 \
    --disable CONFIG_SECURITY_SELINUX \
    --disable CONFIG_SECURITY_APPARMOR \
    --disable CONFIG_DEBUG_INFO \
    --disable CONFIG_KERNEL_GDB

make -C "$KERNEL_SRC" O="$KERNEL_BUILD" olddefconfig 2>&1 | tee -a "${LOG_DIR}/kernel-config.log"

log_info "Compiling kernel (this may take a while)..."
NPROC=$(nproc 2>/dev/null || echo 4)
make -C "$KERNEL_SRC" O="$KERNEL_BUILD" -j"$NPROC" bzImage modules 2>&1 | tee "${LOG_DIR}/kernel-build.log"

cp "${KERNEL_BUILD}/arch/x86/boot/bzImage" "${BUILD_DIR}/bzImage"
cp "${KERNEL_BUILD}/System.map" "${BUILD_DIR}/System.map"

log_info "Installing kernel modules to rootfs..."
ROOTFS_DIR="${BUILD_DIR}/rootfs"
mkdir -p "${ROOTFS_DIR}/lib/modules"
make -C "$KERNEL_SRC" O="$KERNEL_BUILD" modules_install INSTALL_MOD_PATH="${ROOTFS_DIR}" 2>&1 | tee -a "${LOG_DIR}/kernel-build.log"

log_info "Kernel build complete!"
log_info "  bzImage: ${BUILD_DIR}/bzImage"
log_info "  System.map: ${BUILD_DIR}/System.map"
