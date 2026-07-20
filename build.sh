#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"
OUTPUT_DIR="${SCRIPT_DIR}/output"
LOG_DIR="${BUILD_DIR}/logs"
ROOTFS_DIR="${BUILD_DIR}/rootfs"
INITRAMFS_DIR="${BUILD_DIR}/initramfs"

MAGIXOS_VERSION="1.0.0"
MAGIXOS_NAME="MagixOS"

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

log_info()    { echo -e "${GREEN}[INFO]${NC} $1"; }
log_warn()    { echo -e "${YELLOW}[WARN]${NC} $1"; }
log_error()   { echo -e "${RED}[ERROR]${NC} $1"; }
log_step()    { echo -e "${BLUE}[STEP]${NC} $1"; }

check_root() {
    if [[ $EUID -ne 0 ]]; then
        log_error "This script must be run as root"
        exit 1
    fi
}

check_prerequisites() {
    log_step "Checking build prerequisites..."
    local missing=0
    for cmd in gcc make flex bison bc libelf-dev libssl-dev \
               genext2fs mke2fs dosfstools syslinux xorriso \
               qemu-system-x86_64 curl wget cpio gzip tar; do
        if ! command -v "$cmd" &>/dev/null; then
            log_warn "Missing: $cmd"
            missing=1
        fi
    done
    if [[ $missing -eq 1 ]]; then
        log_warn "Some tools are missing. Install them with:"
        log_warn "  sudo apt-get install -y build-essential flex bison bc libelf-dev libssl-dev \\"
        log_warn "    genext2fs dosfstools syslinux xorriso qemu-system-x86 cpio gzip"
    fi
}

setup_build_dirs() {
    log_step "Setting up build directories..."
    mkdir -p "$BUILD_DIR" "$OUTPUT_DIR" "$LOG_DIR" "$ROOTFS_DIR" "$INITRAMFS_DIR"
}

download_sources() {
    log_step "Downloading source packages..."
    cd "$BUILD_DIR"

    KERNEL_VERSION=$(cat "${SCRIPT_DIR}/config/kernel.version" 2>/dev/null || echo "6.6.74")
    BUSYBOX_VERSION=$(cat "${SCRIPT_DIR}/config/busybox.version" 2>/dev/null || echo "1.36.1")
    GRUB_VERSION=$(cat "${SCRIPT_DIR}/config/grub.version" 2>/dev/null || echo "2.12")

    export KERNEL_VERSION BUSYBOX_VERSION GRUB_VERSION

    if [[ ! -f "linux-${KERNEL_VERSION}.tar.xz" ]]; then
        log_info "Downloading Linux kernel ${KERNEL_VERSION}..."
        wget -q --show-progress "https://cdn.kernel.org/pub/linux/kernel/v6.x/linux-${KERNEL_VERSION}.tar.xz" \
            -O "linux-${KERNEL_VERSION}.tar.xz" 2>&1 || \
        wget -q --show-progress "https://www.kernel.org/pub/linux/kernel/v6.x/linux-${KERNEL_VERSION}.tar.xz" \
            -O "linux-${KERNEL_VERSION}.tar.xz"
    fi

    if [[ ! -f "busybox-${BUSYBOX_VERSION}.tar.bz2" ]]; then
        log_info "Downloading BusyBox ${BUSYBOX_VERSION}..."
        wget -q --show-progress "https://busybox.net/downloads/busybox-${BUSYBOX_VERSION}.tar.bz2"
    fi

    if [[ ! -f "grub-${GRUB_VERSION}.tar.xz" ]]; then
        log_info "Downloading GRUB ${GRUB_VERSION}..."
        wget -q --show-progress "https://ftp.gnu.org/gnu/grub/grub-${GRUB_VERSION}.tar.xz"
    fi

    log_info "All sources downloaded."
}

extract_sources() {
    log_step "Extracting sources..."
    cd "$BUILD_DIR"

    KERNEL_VERSION=$(cat "${SCRIPT_DIR}/config/kernel.version" 2>/dev/null || echo "6.6.74")
    BUSYBOX_VERSION=$(cat "${SCRIPT_DIR}/config/busybox.version" 2>/dev/null || echo "1.36.1")

    if [[ ! -d "linux-${KERNEL_VERSION}" ]]; then
        log_info "Extracting Linux kernel..."
        tar xf "linux-${KERNEL_VERSION}.tar.xz"
    fi

    if [[ ! -d "busybox-${BUSYBOX_VERSION}" ]]; then
        log_info "Extracting BusyBox..."
        tar xf "busybox-${BUSYBOX_VERSION}.tar.bz2"
    fi
}

build_kernel() {
    log_step "Building Linux kernel..."
    source "${SCRIPT_DIR}/scripts/build-kernel.sh"
}

build_busybox() {
    log_step "Building BusyBox..."
    source "${SCRIPT_DIR}/scripts/build-busybox.sh"
}

build_grub() {
    log_step "Building GRUB bootloader..."
    source "${SCRIPT_DIR}/scripts/build-grub.sh"
}

setup_rootfs() {
    log_step "Setting up root filesystem..."
    source "${SCRIPT_DIR}/scripts/setup-rootfs.sh"
}

create_initramfs() {
    log_step "Creating initramfs..."
    source "${SCRIPT_DIR}/scripts/create-initramfs.sh"
}

create_disk_image() {
    log_step "Creating bootable disk image..."
    source "${SCRIPT_DIR}/scripts/create-disk-image.sh"
}

test_image() {
    log_step "Testing image in QEMU..."
    source "${SCRIPT_DIR}/scripts/test-qemu.sh"
}

show_help() {
    echo "${MAGIXOS_NAME} Build System v${MAGIXOS_VERSION}"
    echo ""
    echo "Usage: $0 [command]"
    echo ""
    echo "Commands:"
    echo "  all         Build everything (default)"
    echo "  kernel      Build only the kernel"
    echo "  busybox     Build only BusyBox"
    echo "  grub        Build only GRUB"
    echo "  rootfs      Set up root filesystem"
    echo "  initramfs   Create initramfs"
    echo "  disk        Create bootable disk image"
    echo "  test        Test in QEMU"
    echo "  clean       Remove build artifacts"
    echo "  download    Download source packages only"
    echo "  help        Show this help message"
    echo ""
}

clean_build() {
    log_step "Cleaning build directory..."
    rm -rf "${BUILD_DIR}"
    log_info "Build directory cleaned."
}

main() {
    local cmd="${1:-all}"

    echo -e "${BLUE}╔══════════════════════════════════════════╗${NC}"
    echo -e "${BLUE}║         ${MAGIXOS_NAME} Build System v${MAGIXOS_VERSION}         ║${NC}"
    echo -e "${BLUE}╚══════════════════════════════════════════╝${NC}"
    echo ""

    case "$cmd" in
        all)
            check_root
            check_prerequisites
            setup_build_dirs
            download_sources
            extract_sources
            build_kernel
            build_busybox
            build_grub
            setup_rootfs
            create_initramfs
            create_disk_image
            log_info "Build complete! Disk image at: ${OUTPUT_DIR}/magixos-${MAGIXOS_VERSION}.img"
            ;;
        kernel)
            check_root
            setup_build_dirs
            download_sources
            extract_sources
            build_kernel
            ;;
        busybox)
            check_root
            setup_build_dirs
            download_sources
            extract_sources
            build_busybox
            ;;
        grub)
            check_root
            setup_build_dirs
            download_sources
            build_grub
            ;;
        rootfs)
            check_root
            setup_build_dirs
            build_busybox
            setup_rootfs
            ;;
        initramfs)
            check_root
            setup_build_dirs
            build_busybox
            setup_rootfs
            create_initramfs
            ;;
        disk)
            check_root
            setup_build_dirs
            build_kernel
            build_busybox
            build_grub
            setup_rootfs
            create_initramfs
            create_disk_image
            ;;
        test)
            test_image
            ;;
        download)
            setup_build_dirs
            download_sources
            ;;
        clean)
            clean_build
            ;;
        help|--help|-h)
            show_help
            ;;
        *)
            log_error "Unknown command: $cmd"
            show_help
            exit 1
            ;;
    esac
}

main "$@"
