# ============================================================================
# MagixOS Build System
# ============================================================================

This directory contains the MagixOS build system. The OS is built from scratch
using Assembly (bootloader) and C (kernel, libc, userland).

## Prerequisites

```bash
# Ubuntu/Debian
sudo apt-get install build-essential nasm gcc-multilib qemu-system-x86

# Fedora
sudo dnf install gcc nasm qemu-system-x86

# Arch Linux
sudo pacman -S base-devel nasm qemu-system-x86
```

## Building

```bash
# Build everything
make all

# Build just the bootsector
make boot

# Build just the kernel
make kernel

# Clean build artifacts
make clean
```

## Testing

```bash
# Test in QEMU with GUI
make test

# Test in QEMU with serial only
make test-serial
```

## Project Structure

```
MagixOS/
├── boot/
│   ├── stage1/boot.asm       # MBR boot sector (16-bit real mode)
│   └── stage2/stage2.asm     # Stage 2 loader (32-bit protected mode)
├── kernel/
│   ├── entry/
│   │   ├── main.c            # Kernel main entry point
│   │   └── entry.asm         # Assembly entry point
│   ├── cpu/
│   │   ├── gdt.c             # Global Descriptor Table
│   │   ├── gdt_asm.asm       # GDT assembly flush
│   │   ├── idt.c             # Interrupt Descriptor Table
│   │   ├── isr.asm           # ISR/IRQ assembly stubs
│   │   └── irq.c             # IRQ handler
│   ├── drivers/
│   │   ├── vga.c             # VGA text mode driver
│   │   ├── keyboard.c        # PS/2 keyboard driver
│   │   ├── timer.c           # PIT timer driver
│   │   └── serial.c          # Serial port driver
│   ├── mm/
│   │   └── mm.c              # Physical & virtual memory manager
│   ├── sched/
│   │   └── sched.c           # Process scheduler
│   ├── fs/
│   │   └── vfs.c             # Virtual file system
│   └── syscall/
│       └── syscall.c         # System call interface
├── libc/
│   ├── string/string.c       # String library
│   ├── stdio/stdio.c         # Standard I/O
│   ├── stdlib/stdlib.c       # Standard library
│   └── ctype.c               # Character classification
├── userland/
│   ├── bin/
│   │   ├── sh.c              # Shell
│   │   ├── cat.c             # cat command
│   │   ├── ls.c              # ls command
│   │   └── ...               # Other utilities
│   └── sbin/
│       └── init.c            # Init process
├── include/
│   ├── kernel/               # Kernel headers
│   └── libc/                 # Library headers
├── config/
│   └── linker.ld             # Kernel linker script
├── Makefile                  # Build system
└── README.md                 # Documentation
```

## Architecture

```
┌─────────────────────────────────────┐
│          Userland (Ring 3)          │
│  ┌─────────────────────────────┐    │
│  │     Shell (sh)              │    │
│  │  cat, ls, mkdir, rm, ...   │    │
│  └─────────────────────────────┘    │
├─────────────────────────────────────┤
│          Kernel (Ring 0)            │
│  ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐  │
│  │VGA  │ │KBD  │ │Timer│ │Serial│  │
│  └─────┘ └─────┘ └─────┘ └─────┘  │
│  ┌─────────────────────────────┐    │
│  │  Scheduler (Round-Robin)    │    │
│  ├─────────────────────────────┤    │
│  │  Memory Manager (PMM+VMM)   │    │
│  ├─────────────────────────────┤    │
│  │  VFS + Memory FS            │    │
│  ├─────────────────────────────┤    │
│  │  System Calls (INT 0x80)    │    │
│  └─────────────────────────────┘    │
├─────────────────────────────────────┤
│        Hardware Abstraction         │
│  ┌─────────────────────────────┐    │
│  │  GDT | IDT | PIC | TSS     │    │
│  └─────────────────────────────┘    │
├─────────────────────────────────────┤
│          Bootloader                 │
│  Stage 1 (MBR) → Stage 2 → Kernel │
└─────────────────────────────────────┘
```
