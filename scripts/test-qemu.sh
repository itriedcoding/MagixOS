#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$(dirname "$SCRIPT_DIR")/build"
OUTPUT_DIR="$(dirname "$SCRIPT_DIR")/output"

MAGIXOS_VERSION="1.0.0"
DISK_IMAGE="${OUTPUT_DIR}/magixos-${MAGIXOS_VERSION}.img"
INITRAMFS="${BUILD_DIR}/initramfs.img"
KERNEL="${BUILD_DIR}/bzImage"

log_info() { echo -e "\033[0;32m[TEST]\033[0m $1"; }
log_warn() { echo -e "\033[1;33m[TEST]\033[0m $1"; }

if ! command -v qemu-system-x86_64 &>/dev/null; then
    echo "QEMU is not installed."
    echo "Install with: sudo apt-get install qemu-system-x86"
    echo ""
    echo "Alternative: You can also test with VirtualBox or VMware."
    exit 1
fi

show_menu() {
    echo ""
    echo "======================================="
    echo "  MagixOS v${MAGIXOS_VERSION} Test Menu"
    echo "======================================="
    echo ""
    echo "  1) Boot from disk image (recommended)"
    echo "  2) Boot kernel + initramfs directly"
    echo "  3) Boot with serial console (for debugging)"
    echo "  4) Boot with 2GB RAM"
    echo "  5) Boot with UEFI (OVMF)"
    echo "  6) Exit"
    echo ""
}

boot_disk() {
    log_info "Booting from disk image: ${DISK_IMAGE}"
    if [[ -f "$DISK_IMAGE" ]]; then
        qemu-system-x86_64 \
            -hda "$DISK_IMAGE" \
            -m 512M \
            -smp 2 \
            -enable-kvm 2>/dev/null || \
        qemu-system-x86_64 \
            -hda "$DISK_IMAGE" \
            -m 512M \
            -smp 2
    else
        log_warn "Disk image not found. Build it first with: ./build.sh disk"
    fi
}

boot_kernel_initrd() {
    log_info "Booting kernel + initramfs..."
    if [[ -f "$KERNEL" ]] && [[ -f "$INITRAMFS" ]]; then
        qemu-system-x86_64 \
            -kernel "$KERNEL" \
            -initrd "$INITRAMFS" \
            -append "root=/dev/sda2 console=tty0 console=ttyS0,115200" \
            -m 512M \
            -smp 2 \
            -hda "$DISK_IMAGE" 2>/dev/null || \
        qemu-system-x86_64 \
            -kernel "$KERNEL" \
            -initrd "$INITRAMFS" \
            -append "root=/dev/sda2 console=tty0" \
            -m 512M \
            -smp 2
    else
        log_warn "Kernel or initramfs not found. Build first."
    fi
}

boot_serial() {
    log_info "Booting with serial console..."
    if [[ -f "$KERNEL" ]]; then
        qemu-system-x86_64 \
            -kernel "$KERNEL" \
            -initrd "$INITRAMFS" \
            -append "root=/dev/sda2 console=ttyS0,115200n8" \
            -m 512M \
            -serial stdio \
            -nographic \
            -no-reboot 2>/dev/null || true
    fi
}

boot_ram() {
    log_info "Booting with 2GB RAM..."
    if [[ -f "$DISK_IMAGE" ]]; then
        qemu-system-x86_64 \
            -hda "$DISK_IMAGE" \
            -m 2G \
            -smp 4 \
            -enable-kvm 2>/dev/null || \
        qemu-system-x86_64 \
            -hda "$DISK_IMAGE" \
            -m 2G \
            -smp 4
    fi
}

boot_uefi() {
    log_info "Booting with UEFI..."
    OVMF_PATH="/usr/share/OVMF/OVMF_CODE.fd"
    OVMF_VARS="/usr/share/OVMF/OVMF_VARS.fd"
    if [[ ! -f "$OVMF_PATH" ]]; then
        OVMF_PATH="/usr/share/edk2/x64/OVMF_CODE.4m.fd"
        OVMF_VARS="/usr/share/edk2/x64/OVMF_VARS.4m.fd"
    fi
    if [[ -f "$OVMF_PATH" ]] && [[ -f "$DISK_IMAGE" ]]; then
        cp "$OVMF_VARS" "/tmp/OVMF_VARS_TEST.fd"
        qemu-system-x86_64 \
            -bios "$OVMF_PATH" \
            -drive if=pflash,format=raw,readonly=on,file="$OVMF_PATH" \
            -drive if=pflash,format=raw,file="/tmp/OVMF_VARS_TEST.fd" \
            -hda "$DISK_IMAGE" \
            -m 512M \
            -smp 2
    else
        log_warn "OVMF firmware not found. Install with: sudo apt-get install qemu-efi"
        log_warn "Falling back to legacy BIOS boot..."
        boot_disk
    fi
}

if [[ "$1" == "--auto" ]]; then
    boot_disk
    exit 0
fi

while true; do
    show_menu
    read -p "Select option [1-6]: " choice
    case $choice in
        1) boot_disk ;;
        2) boot_kernel_initrd ;;
        3) boot_serial ;;
        4) boot_ram ;;
        5) boot_uefi ;;
        6) exit 0 ;;
        *) echo "Invalid option" ;;
    esac
done
