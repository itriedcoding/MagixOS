# MagixOS

A custom Linux distribution built entirely from source. MagixOS is a minimal, educational Linux distribution that compiles the kernel, BusyBox utilities, and GRUB bootloader from source code.

## Features

- **Custom Kernel** - Linux kernel compiled from source with optimized configuration
- **BusyBox Userland** - Lightweight POSIX utilities compiled as a single static binary
- **GRUB Bootloader** - Full GRUB2 bootloader for BIOS/MBR boot
- **Initramfs** - Initial ramdisk with device detection and root mounting
- **System Services** - Network configuration, logging, console setup
- **QEMU Testing** - Pre-configured test scripts for virtual machine testing

## Quick Start

### Prerequisites

```bash
# Debian/Ubuntu
sudo apt-get update
sudo apt-get install -y build-essential flex bison bc libelf-dev libssl-dev \
    genext2fs dosfstools syslinux xorriso qemu-system-x86 cpio gzip tar \
    wget curl mtools parted grub-pc-bin grub2-common

# Fedora/RHEL
sudo dnf groupinstall -y "Development Tools"
sudo dnf install -y flex bison bc elfutils-libelf-devel openssl-devel \
    genext2fs dosfstools syslinux xorriso qemu-system-x86 cpio gzip tar \
    wget curl mtools parted grub2-pc

# Arch Linux
sudo pacman -S base-devel flex bison bc libelf openssl \
    dosfstools syslinux xorriso qemu-system-x86 cpio gzip wget curl mtools parted grub
```

### Build Everything

```bash
# Clone the repository
git clone https://github.com/itriedcoding/MagixOS.git
cd MagixOS

# Make build script executable
chmod +x build.sh

# Build the entire OS (requires root)
sudo ./build.sh all
```

### Individual Build Steps

```bash
# Download sources only
sudo ./build.sh download

# Build kernel only
sudo ./build.sh kernel

# Build BusyBox only
sudo ./build.sh busybox

# Set up root filesystem
sudo ./build.sh rootfs

# Create initramfs
sudo ./build.sh initramfs

# Create bootable disk image
sudo ./build.sh disk

# Test in QEMU
./build.sh test
```

## Project Structure

```
MagixOS/
├── build.sh                    # Main build script
├── config/
│   ├── kernel.version          # Linux kernel version
│   ├── busybox.version         # BusyBox version
│   ├── grub.version            # GRUB version
│   ├── kernel.config           # Kernel configuration
│   ├── busybox.config          # BusyBox configuration
│   └── disk.cfg                # Disk image settings
├── scripts/
│   ├── build-kernel.sh         # Kernel compilation
│   ├── build-busybox.sh        # BusyBox compilation
│   ├── build-grub.sh           # GRUB compilation
│   ├── setup-rootfs.sh         # Root filesystem setup
│   ├── create-initramfs.sh     # Initramfs creation
│   ├── create-disk-image.sh    # Disk image creation
│   └── test-qemu.sh            # QEMU testing
├── overlay/                    # Files copied to rootfs
│   └── etc/
│       ├── init.d/             # Init scripts
│       ├── sysconfig/          # System configuration
│       ├── passwd              # User database
│       ├── group               # Group database
│       └── fstab               # Filesystem table
├── packages/                   # Additional packages
└── output/                     # Built images
    └── magixos-1.0.0.img       # Bootable disk image
```

## Booting

### Test in QEMU (Recommended)

```bash
./build.sh test
```

This will present a menu with various boot options:
- Boot from disk image (recommended)
- Boot kernel + initramfs directly
- Boot with serial console (for debugging)
- Boot with 2GB RAM
- Boot with UEFI (OVMF)

### Write to USB Drive

```bash
# Identify your USB device (BE CAREFUL!)
lsblk

# Write the image (REPLACE /dev/sdX with your actual device!)
sudo dd if=output/magixos-1.0.0.img of=/dev/sdX bs=4M status=progress && sync
```

### Boot from USB

1. Insert USB drive
2. Boot computer from USB (may need to change boot order in BIOS/UEFI)
3. Select MagixOS from GRUB menu

## Customization

### Kernel Configuration

Edit `config/kernel.config` to customize kernel options:

```bash
# Interactive kernel configuration
cd build/linux-6.6.74
make menuconfig
cp .config ../../config/kernel.config
```

### BusyBox Configuration

Edit `config/busybox.config` to add/remove utilities:

```bash
# Interactive BusyBox configuration
cd build/busybox-1.36.1
make menuconfig
cp .config ../../config/busybox.config
```

### Adding Packages

Place additional source packages in `packages/` and create build scripts in `scripts/`.

### Root Filesystem Overlay

Files in `overlay/` are copied directly to the root filesystem. Add configuration files, scripts, or other files here.

## Disk Image Details

- **Image Format**: MBR partition table
- **Partition 1**: Boot partition (ext4, 256MB)
- **Partition 2**: Root partition (ext4, remaining space)
- **Bootloader**: GRUB2 (BIOS/MBR)
- **Default Size**: 2GB (configurable in `config/disk.cfg`)

## Network Configuration

Edit `overlay/etc/sysconfig/network`:

```bash
# Static IP
USE_DHCP="no"
IPADDR="192.168.1.100"
NETMASK="255.255.255.0"
GATEWAY="192.168.1.1"

# Or DHCP
USE_DHCP="yes"
```

## Troubleshooting

### Build Fails

- Ensure you're running as root: `sudo ./build.sh all`
- Check all dependencies are installed
- Verify you have enough disk space (5GB+ recommended)

### Boot Fails

- Test with serial console: `./build.sh test` then option 3
- Check QEMU output for error messages
- Verify kernel and initramfs were built correctly

### No Network

- Check `ifconfig` output
- Verify `USE_DHCP` setting in `/etc/sysconfig/network`
- Try manual configuration: `ifconfig eth0 10.0.2.15 netmask 255.255.255.0 up`

## Version History

- **v1.0.0** - Initial release
  - Linux kernel 6.6.74
  - BusyBox 1.36.1
  - GRUB 2.12
  - Full QEMU test suite

## License

This project is open source. See [LICENSE](LICENSE) for details.

## Author

Built with care by [itriedcoding](https://github.com/itriedcoding)
