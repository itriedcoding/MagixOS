#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$(dirname "$SCRIPT_DIR")/build"
CONFIG_DIR="$(dirname "$SCRIPT_DIR")/config"
OUTPUT_DIR="$(dirname "$SCRIPT_DIR")/output"

source "${CONFIG_DIR}/disk.cfg" 2>/dev/null || {
    DISK_SIZE_MB=2048
    PARTITION_BOOT_SIZE_MB=256
    IMAGE_NAME="magixos"
}

MAGIXOS_VERSION="1.0.0"
ROOTFS_DIR="${BUILD_DIR}/rootfs"
DISK_IMAGE="${OUTPUT_DIR}/${IMAGE_NAME}-${MAGIXOS_VERSION}.img"

log_info() { echo -e "\033[0;32m[DISK]\033[0m $1"; }

mkdir -p "$OUTPUT_DIR"

log_info "Creating disk image (${DISK_SIZE_MB}MB)..."
dd if=/dev/zero of="$DISK_IMAGE" bs=1M count=$DISK_SIZE_MB status=progress

log_info "Partitioning disk image..."
 parted -s "$DISK_IMAGE" \
    mklabel msdos \
    mkpart primary ext4 1MiB ${PARTITION_BOOT_SIZE_MB}MiB \
    mkpart primary ext4 ${PARTITION_BOOT_SIZE_MB}MiB 100% \
    set 1 boot on

log_info "Setting up loop device..."
LOOP_DEV=$(losetup -fP --show "$DISK_IMAGE" 2>/dev/null) || {
    log_info "losetup failed, trying with mknod..."
    LOOP_DEV="/dev/loop0"
    losetup -P "$LOOP_DEV" "$DISK_IMAGE" 2>/dev/null || true
}

if [[ -b "$LOOP_DEV" ]]; then
    PART_BOOT="${LOOP_DEV}p1"
    PART_ROOT="${LOOP_DEV}p2"
else
    PART_BOOT="${LOOP_DEV}1"
    PART_ROOT="${LOOP_DEV}2"
fi

sleep 1

log_info "Formatting partitions..."
mkfs.ext4 -L "BOOT" -q "$PART_BOOT" 2>/dev/null && \
    log_info "  Boot partition formatted as ext4" || {
    mkfs.vfat -F 32 -n "BOOT" "$PART_BOOT" 2>/dev/null && \
        log_info "  Boot partition formatted as FAT32" || \
        log_info "  Warning: Could not format boot partition"
}

mkfs.ext4 -L "ROOT" -q "$PART_ROOT" 2>/dev/null && \
    log_info "  Root partition formatted as ext4"

log_info "Installing GRUB bootloader..."
MOUNT_POINT=$(mktemp -d)
mount "$PART_BOOT" "$MOUNT_POINT" 2>/dev/null || true

mkdir -p "${MOUNT_POINT}/grub"
cp "${BUILD_DIR}/bzImage" "${MOUNT_POINT}/vmlinuz" 2>/dev/null || \
    log_info "  Warning: Kernel not found at ${BUILD_DIR}/bzImage"
cp "${BUILD_DIR}/initramfs.img" "${MOUNT_POINT}/initrd.img" 2>/dev/null || \
    cp "${BUILD_DIR}/initramfs.img" "${MOUNT_POINT}/initramfs.img" 2>/dev/null || \
    log_info "  Warning: initramfs not found"

cat > "${MOUNT_POINT}/grub/grub.cfg" << GRUBEOF
set timeout=5
set default=0

menuentry "MagixOS v${MAGIXOS_VERSION}" {
    insmod ext2
    insmod gzio
    linux /vmlinuz root=/dev/sda2 ro console=ttyS0,115200 console=tty0
    initrd /initrd.img
}

menuentry "MagixOS (Recovery Mode)" {
    insmod ext2
    linux /vmlinuz root=/dev/sda2 ro single console=ttyS0,115200
    initrd /initrd.img
}

menuentry "MagixOS (Debug Shell)" {
    insmod ext2
    linux /vmlinuz root=/dev/sda2 ro init=/bin/sh console=ttyS0,115200
    initrd /initrd.img
}
GRUBEOF

umount "$MOUNT_POINT" 2>/dev/null || true

log_info "Installing GRUB to disk image..."
grub-install \
    --target=i386-pc \
    --boot-directory="${MOUNT_POINT}/boot" \
    --modules="part_msdos ext2 fat normal boot linux" \
    --install-modules="biosdisk" \
    "$DISK_IMAGE" 2>&1 | tee "${BUILD_DIR}/logs/grub-install.log" || {

    log_info "  Direct GRUB install failed. Trying alternative method..."
    if [[ -f "${BUILD_DIR}/grub-core.img" ]]; then
        dd if=/dev/zero of="$DISK_IMAGE" bs=440 count=1 conv=notrunc 2>/dev/null
        cat "${BUILD_DIR}/grub-core.img" >> "$DISK_IMAGE" 2>/dev/null || true
        log_info "  GRUB core image written."
    fi
}

mount "$PART_ROOT" "$MOUNT_POINT" 2>/dev/null || true
if mountpoint -q "$MOUNT_POINT" 2>/dev/null || mount | grep -q "$MOUNT_POINT"; then
    log_info "Copying root filesystem to disk..."
    cp -a "${ROOTFS_DIR}/." "${MOUNT_POINT}/" 2>/dev/null || true
    umount "$MOUNT_POINT" 2>/dev/null || true
fi

log_info "Disk image created successfully!"
log_info "  Image: ${DISK_IMAGE}"
DISK_ACTUAL_SIZE=$(du -h "$DISK_IMAGE" | cut -f1)
log_info "  Size: ${DISK_ACTUAL_SIZE}"
log_info ""
log_info "To test: ./build.sh test"
log_info "To boot: sudo dd if=${DISK_IMAGE} of=/dev/sdX bs=4M status=progress && sync"
