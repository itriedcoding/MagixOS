# ============================================================================
# MagixOS - Main Makefile
# ============================================================================

# Toolchain
CC = gcc
AS = nasm
LD = ld
OBJCOPY = objcopy

# Compiler flags
CFLAGS = -m32 -ffreestanding -fno-builtin -fno-stack-protector \
         -nostdinc -nostdlib -nodefaultlibs -Wall -Wextra -Werror \
         -I./include -c
ASFLAGS = -f elf32
LDFLAGS = -m elf_i386 -T config/linker.ld -nostdlib

# Directories
BOOT_DIR = boot
KERNEL_DIR = kernel
LIBC_DIR = libc
USERLAND_DIR = userland
BUILD_DIR = build
OUTPUT_DIR = output

# Source files
BOOT_ASM = $(BOOT_DIR)/stage1/boot.asm
STAGE2_ASM = $(BOOT_DIR)/stage2/stage2.asm
KERNEL_ASM = $(KERNEL_DIR)/entry/entry.asm \
             $(KERNEL_DIR)/cpu/gdt_asm.asm \
             $(KERNEL_DIR)/cpu/isr.asm
KERNEL_C = $(KERNEL_DIR)/entry/main.c \
           $(KERNEL_DIR)/cpu/gdt.c \
           $(KERNEL_DIR)/cpu/idt.c \
           $(KERNEL_DIR)/cpu/irq.c \
           $(KERNEL_DIR)/drivers/vga.c \
           $(KERNEL_DIR)/drivers/keyboard.c \
           $(KERNEL_DIR)/drivers/timer.c \
           $(KERNEL_DIR)/drivers/serial.c \
           $(KERNEL_DIR)/mm/mm.c \
           $(KERNEL_DIR)/sched/sched.c \
           $(KERNEL_DIR)/fs/vfs.c \
           $(KERNEL_DIR)/syscall/syscall.c

LIBC_C = $(LIBC_DIR)/string/string.c \
         $(LIBC_DIR)/stdio/stdio.c \
         $(LIBC_DIR)/stdlib/stdlib.c \
         $(LIBC_DIR)/ctype.c

USERLAND_C = $(USERLAND_DIR)/sbin/init.c \
             $(USERLAND_DIR)/bin/sh.c \
             $(USERLAND_DIR)/bin/cat.c \
             $(USERLAND_DIR)/bin/ls.c \
             $(USERLAND_DIR)/bin/mkdir.c \
             $(USERLAND_DIR)/bin/rm.c \
             $(USERLAND_DIR)/bin/touch.c \
             $(USERLAND_DIR)/bin/clear.c \
             $(USERLAND_DIR)/bin/reboot.c \
             $(USERLAND_DIR)/bin/shutdown.c \
             $(USERLAND_DIR)/bin/hostname.c

# Object files
BOOT_OBJ = $(BUILD_DIR)/boot.bin
STAGE2_OBJ = $(BUILD_DIR)/stage2.bin
KERNEL_ASM_OBJ = $(patsubst %.asm,$(BUILD_DIR)/%.o,$(KERNEL_ASM))
KERNEL_C_OBJ = $(patsubst %.c,$(BUILD_DIR)/%.o,$(KERNEL_C))
LIBC_OBJ = $(patsubst %.c,$(BUILD_DIR)/%.o,$(LIBC_C))
USERLAND_OBJ = $(patsubst %.c,$(BUILD_DIR)/%.o,$(USERLAND_C))
ALL_OBJ = $(KERNEL_ASM_OBJ) $(KERNEL_C_OBJ) $(LIBC_OBJ) $(USERLAND_OBJ)

# Disk image
IMAGE = $(OUTPUT_DIR)/magixos.img

.PHONY: all clean boot kernel libc userland image test

all: image

# ============================================================================
# Bootloader
# ============================================================================

$(BUILD_DIR)/boot.bin: $(BOOT_ASM)
	@echo "  ASSEMBLE  $<"
	@mkdir -p $(dir $@)
	$(AS) -f bin $< -o $@

$(BUILD_DIR)/stage2.bin: $(STAGE2_ASM)
	@echo "  ASSEMBLE  $<"
	@mkdir -p $(dir $@)
	$(AS) -f bin $< -o $@

boot: $(BUILD_DIR)/boot.bin $(BUILD_DIR)/stage2.bin

# ============================================================================
# Kernel Assembly
# ============================================================================

$(BUILD_DIR)/%.o: %.asm
	@echo "  ASSEMBLE  $<"
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@

# ============================================================================
# Kernel C
# ============================================================================

$(BUILD_DIR)/%.o: %.c
	@echo "  CC        $<"
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< -o $@

# ============================================================================
# Build targets
# ============================================================================

kernel: $(ALL_OBJ)
	@echo "  LD        kernel.bin"
	@mkdir -p $(BUILD_DIR) $(OUTPUT_DIR)
	$(LD) $(LDFLAGS) $^ -o $(BUILD_DIR)/kernel.bin
	@echo "  OBJCOPY   kernel.elf"
	$(OBJCOPY) -O elf32-i386 $(BUILD_DIR)/kernel.bin $(BUILD_DIR)/kernel.elf
	@echo "  OBJCOPY   kernel.raw"
	$(OBJCOPY) -O binary $(BUILD_DIR)/kernel.bin $(BUILD_DIR)/kernel.raw

# ============================================================================
# Disk Image
# ============================================================================

image: boot kernel
	@echo ""
	@echo "=== Building MagixOS Disk Image ==="
	@echo ""
	@mkdir -p $(OUTPUT_DIR)
	@# Create empty disk image (1.44MB floppy)
	dd if=/dev/zero of=$(IMAGE) bs=512 count=2880 2>/dev/null
	@# Write boot sector
	dd if=$(BUILD_DIR)/boot.bin of=$(IMAGE) bs=512 count=1 conv=notrunc 2>/dev/null
	@# Write stage 2 (sectors 2-33)
	dd if=$(BUILD_DIR)/stage2.bin of=$(IMAGE) bs=512 seek=1 conv=notrunc 2>/dev/null
	@# Write kernel (sector 34+)
	dd if=$(BUILD_DIR)/kernel.raw of=$(IMAGE) bs=512 seek=34 conv=notrunc 2>/dev/null
	@echo ""
	@echo "=== Disk Image Created ==="
	@echo "  Image: $(IMAGE)"
	@echo "  Size:  $$(du -h $(IMAGE) | cut -f1)"
	@echo ""
	@echo "=== To Test ==="
	@echo "  make test"
	@echo ""

# ============================================================================
# Test in QEMU
# ============================================================================

test: image
	@echo "Starting MagixOS in QEMU..."
	qemu-system-i386 \
		-drive format=raw,file=$(IMAGE) \
		-m 128M \
		-serial stdio \
		-display sdl \
		-vga std

test-serial: image
	@echo "Starting MagixOS in QEMU (serial only)..."
	qemu-system-i386 \
		-drive format=raw,file=$(IMAGE) \
		-m 128M \
		-nographic

# ============================================================================
# Clean
# ============================================================================

clean:
	@echo "Cleaning build artifacts..."
	rm -rf $(BUILD_DIR) $(OUTPUT_DIR)
	@echo "Done."
