#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$(dirname "$SCRIPT_DIR")/build"

ROOTFS_DIR="${BUILD_DIR}/rootfs"
INITRAMFS_DIR="${BUILD_DIR}/initramfs"

log_info() { echo -e "\033[0;32m[INITRD]\033[0m $1"; }

log_info "Creating initramfs..."

rm -rf "$INITRAMFS_DIR"
mkdir -p "${INITRAMFS_DIR}"/{bin,sbin,etc,proc,sys,dev,tmp,usr/bin,usr/sbin,lib}

log_info "Copying BusyBox to initramfs..."
if [[ -f "${ROOTFS_DIR}/bin/busybox" ]]; then
    cp "${ROOTFS_DIR}/bin/busybox" "${INITRAMFS_DIR}/bin/busybox"
    cd "${INITRAMFS_DIR}"
    for cmd in $(./bin/busybox --list); do
        if [[ ! -e "bin/$cmd" ]] && [[ ! -e "sbin/$cmd" ]] && [[ ! -e "usr/bin/$cmd" ]] && [[ ! -e "usr/sbin/$cmd" ]]; then
            ln -s /bin/busybox "bin/$cmd" 2>/dev/null || true
        fi
    done
    cd "$SCRIPT_DIR"
fi

log_info "Creating init script..."
cat > "${INITRAMFS_DIR}/init" << 'INITEOF'
#!/bin/sh

export PATH=/bin:/sbin:/usr/bin:/usr/sbin

echo ""
echo "  __  __ _    _ __  __ _____ __  __  ____"
echo " |  \/  | |  | \ \/ /|_   _|  \/  |/ ___|"
echo " | |\/| | |  | |\  /   | | | |\/| | |"
echo " | |  | | |__| |/  \   | | | |  | | |___"
echo " |_|  |_|\____/_/\_\  |_| |_|  |_|\____|"
echo ""
echo " MagixOS v1.0.0 - Early Boot"
echo ""

mount -t proc proc /proc
mount -t sysfs sysfs /sys
mount -t devtmpfs devtmpfs /dev
mount -t tmpfs tmpfs /tmp

echo "[init] Probing for root device..."

ROOT_DEV=""
for dev in /dev/sda2 /dev/sdb2 /dev/vda2 /dev/sda1 /dev/sdb1 /dev/vda1; do
    if [ -b "$dev" ]; then
        ROOT_DEV="$dev"
        echo "[init] Found root device: $dev"
        break
    fi
done

if [ -z "$ROOT_DEV" ]; then
    echo "[init] No root device found. Dropping to shell."
    exec /bin/sh
fi

echo "[init] Mounting root filesystem..."
mkdir -p /newroot
mount -t ext4 "$ROOT_DEV" /newroot 2>/dev/null || \
mount -t auto "$ROOT_DEV" /newroot

if [ ! -d "/newroot/bin" ]; then
    echo "[init] Failed to mount root. Dropping to shell."
    exec /bin/sh
fi

echo "[init] Switching to root filesystem..."

umount /proc
umount /sys
umount /dev

exec switch_root /newroot /sbin/init
INITEOF
chmod +x "${INITRAMFS_DIR}/init"

log_info "Packaging initramfs..."
cd "$INITRAMFS_DIR"
find . -print0 | cpio --null -ov --format=newc 2>/dev/null | \
    gzip -9 > "${BUILD_DIR}/initramfs.img"
cd "$SCRIPT_DIR"

log_info "Initramfs created: ${BUILD_DIR}/initramfs.img"
INITRAMFS_SIZE=$(du -h "${BUILD_DIR}/initramfs.img" | cut -f1)
log_info "  Size: ${INITRAMFS_SIZE}"
