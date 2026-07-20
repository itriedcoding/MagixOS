#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$(dirname "$SCRIPT_DIR")/build"
CONFIG_DIR="$(dirname "$SCRIPT_DIR")/config"
OVERLAY_DIR="$(dirname "$SCRIPT_DIR")/overlay"

ROOTFS_DIR="${BUILD_DIR}/rootfs"

MAGIXOS_VERSION="1.0.0"

log_info() { echo -e "\033[0;32m[ROOTFS]\033[0m $1"; }

log_info "Creating root filesystem structure..."
mkdir -p "${ROOTFS_DIR}"/{bin,sbin,usr/bin,usr/sbin,lib,lib64}
mkdir -p "${ROOTFS_DIR}"/{etc,proc,sys,dev,tmp,var,root,home,mnt,media}
mkdir -p "${ROOTFS_DIR}"/etc/{init.d,sysconfig,default}
mkdir -p "${ROOTFS_DIR}"/dev/{pts,shm}
mkdir -p "${ROOTFS_DIR}"/run

log_info "Copying overlay files..."
if [[ -d "$OVERLAY_DIR" ]]; then
    cp -a "${OVERLAY_DIR}/." "${ROOTFS_DIR}/" 2>/dev/null || true
fi

log_info "Creating /etc/fstab..."
cat > "${ROOTFS_DIR}/etc/fstab" << 'EOF'
# <file system>  <mount point>  <type>  <options>        <dump>  <pass>
/dev/sda1        /boot          ext4    defaults,noatime  0       2
/dev/sda2        /              ext4    defaults,noatime  0       1
proc             /proc          proc    defaults          0       0
sysfs            /sys           sysfs   defaults          0       0
tmpfs            /tmp           tmpfs   defaults          0       0
devpts           /dev/pts       devpts  defaults          0       0
tmpfs            /run           tmpfs   defaults          0       0
EOF

log_info "Creating /etc/passwd..."
cat > "${ROOTFS_DIR}/etc/passwd" << 'EOF'
root:x:0:0:root:/root:/bin/sh
daemon:x:1:1:daemon:/usr/sbin:/usr/sbin/nologin
nobody:x:65534:65534:nobody:/nonexistent:/usr/sbin/nologin
EOF

log_info "Creating /etc/group..."
cat > "${ROOTFS_DIR}/etc/group" << 'EOF'
root:x:0:
daemon:x:1:
tty:x:5:
disk:x:6:
audio:x:29:
video:x:44:
nobody:x:65534:
EOF

log_info "Creating /etc/shadow..."
cat > "${ROOTFS_DIR}/etc/shadow" << 'EOF'
root::0:0:99999:7:::
daemon:*:0:0:99999:7:::
nobody:*:0:0:99999:7:::
EOF
chmod 640 "${ROOTFS_DIR}/etc/shadow"

log_info "Creating /etc/hostname..."
echo "magixos" > "${ROOTFS_DIR}/etc/hostname"

log_info "Creating /etc/hosts..."
cat > "${ROOTFS_DIR}/etc/hosts" << 'EOF'
127.0.0.1   localhost
127.0.1.1   magixos
::1         localhost ip6-localhost ip6-loopback
EOF

log_info "Creating /etc/resolv.conf..."
cat > "${ROOTFS_DIR}/etc/resolv.conf" << 'EOF'
nameserver 8.8.8.8
nameserver 8.8.4.4
EOF

log_info "Creating /etc/issue..."
cat > "${ROOTFS_DIR}/etc/issue" << EOF
${MAGIXOS_NAME:-MagixOS} v${MAGIXOS_VERSION}
\\nKernel: \\r
\\n
EOF

log_info "Creating /etc/motd..."
cat > "${ROOTFS_DIR}/etc/motd" << 'EOF'
  __  __ _    _ __  __ _____ __  __  ____
 |  \/  | |  | \ \/ /|_   _|  \/  |/ ___|
 | |\/| | |  | |\  /   | | | |\/| | |
 | |  | | |__| |/  \   | | | |  | | |___
 |_|  |_|\____/_/\_\  |_| |_|  |_|\____|

 Welcome to MagixOS - Your Custom Linux Distribution
 Built from source with care.
EOF

log_info "Creating /etc/inittab..."
cat > "${ROOTFS_DIR}/etc/inittab" << 'EOF'
::sysinit:/etc/init.d/rcS
::respawn:-/bin/sh
::ctrlaltdel:/sbin/reboot
::shutdown:/bin/umount -a -r
EOF

log_info "Creating /etc/init.d/rcS..."
cat > "${ROOTFS_DIR}/etc/init.d/rcS" << 'RCSEOF'
#!/bin/sh
PATH=/sbin:/bin:/usr/sbin:/usr/bin
export PATH

mount -t proc proc /proc
mount -t sysfs sysfs /sys
mount -t devtmpfs devtmpfs /dev
mount -t tmpfs tmpfs /tmp
mount -t tmpfs tmpfs /run
mount -t devpts devpts /dev/pts

echo "MagixOS is booting..."
hostname magixos

if [ -f /etc/sysconfig/network ]; then
    . /etc/sysconfig/network
fi

if [ -x /etc/init.d/network ]; then
    /etc/init.d/network start
fi

echo "Welcome to MagixOS!"
RCSEOF
chmod +x "${ROOTFS_DIR}/etc/init.d/rcS"

log_info "Creating /etc/init.d/network..."
cat > "${ROOTFS_DIR}/etc/init.d/network" << 'NETEOF'
#!/bin/sh

start() {
    echo "Starting network..."
    ifconfig lo 127.0.0.1 netmask 255.0.0.0 up
    ifconfig eth0 10.0.2.15 netmask 255.255.255.0 up
    route add default gw 10.0.2.2
    echo "Network started."
}

stop() {
    echo "Stopping network..."
    ifconfig eth0 down
}

case "$1" in
    start) start ;;
    stop) stop ;;
    restart) stop; start ;;
    *) echo "Usage: $0 {start|stop|restart}" ;;
esac
NETEOF
chmod +x "${ROOTFS_DIR}/etc/init.d/network"

log_info "Creating device nodes..."
mknod -m 622 "${ROOTFS_DIR}/dev/console" c 5 1 2>/dev/null || true
mknod -m 666 "${ROOTFS_DIR}/dev/null"    c 1 3 2>/dev/null || true
mknod -m 666 "${ROOTFS_DIR}/dev/zero"    c 1 5 2>/dev/null || true
mknod -m 666 "${ROOTFS_DIR}/dev/urandom" c 1 9 2>/dev/null || true
mknod -m 666 "${ROOTFS_DIR}/dev/tty"     c 5 0 2>/dev/null || true
mknod -m 666 "${ROOTFS_DIR}/dev/tty0"    c 4 0 2>/dev/null || true
mknod -m 666 "${ROOTFS_DIR}/dev/ptmx"    c 5 2 2>/dev/null || true
mknod -m 644 "${ROOTFS_DIR}/dev/sda"     b 8 0 2>/dev/null || true
mknod -m 644 "${ROOTFS_DIR}/dev/sda1"    b 8 1 2>/dev/null || true
mknod -m 644 "${ROOTFS_DIR}/dev/sda2"    b 8 2 2>/dev/null || true

log_info "Root filesystem setup complete!"
log_info "  Rootfs: ${ROOTFS_DIR}"
