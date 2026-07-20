; ============================================================================
; MagixOS Boot Sector - Stage 1 Bootloader
; Loads Stage 2 from disk, switches to protected mode, jumps to C kernel
; Assembled with: nasm -f bin boot.bin -o boot.bin
; ============================================================================

[bits 16]
[org 0x7C00]

KERNEL_OFFSET equ 0x10000      ; Where kernel is loaded in memory
BOOTLOADER_SEG equ 0x07C0      ; Boot sector segment
STAGE2_OFFSET equ 0x7E00       ; Stage 2 loaded here (right after boot sector)
STAGE2_SECTORS equ 32          ; Number of sectors for stage 2

start:
    ; Set up segments and stack
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00              ; Stack grows down from 0x7C00

    ; Save boot drive number
    mov [boot_drive], dl

    ; Clear screen
    mov ah, 0x00
    mov al, 0x03
    int 0x10

    ; Print boot message
    mov si, msg_boot
    call print_string_16

    ; Enable A20 line
    call enable_a20

    ; Load stage 2 from disk
    mov si, msg_loading
    call print_string_16

    mov bx, STAGE2_OFFSET      ; ES:BX = destination
    mov al, STAGE2_SECTORS     ; Number of sectors to read
    mov ch, 0                  ; Cylinder 0
    mov cl, 2                  ; Start from sector 2 (sector 1 is boot sector)
    mov dh, 0                  ; Head 0
    mov dl, [boot_drive]       ; Drive number
    call disk_read_16

    ; Verify stage 2 loaded
    cmp word [STAGE2_OFFSET], 0xBEEF
    jne .stage2_error

    mov si, msg_ok
    call print_string_16

    ; Load kernel from disk
    mov si, msg_kernel
    call print_string_16

    mov bx, KERNEL_OFFSET      ; ES:BX = destination for kernel
    mov al, 128                ; Read 128 sectors (64KB) for kernel
    mov ch, 0                  ; Cylinder 0
    mov cl, 2                  ; Start after stage 2
    mov dh, 1                  ; Head 1
    mov dl, [boot_drive]
    call disk_read_16

    mov si, msg_ok
    call print_string_16

    ; Disable interrupts
    cli

    ; Load GDT
    lgdt [gdt_descriptor]

    ; Switch to 32-bit protected mode
    mov eax, cr0
    or eax, 1
    mov cr0, eax

    ; Far jump to 32-bit code
    jmp 0x08:protected_mode_entry

; ============================================================================
; 16-bit Functions
; ============================================================================

print_string_16:
    pusha
.loop:
    lodsb
    or al, al
    jz .done
    mov ah, 0x0E
    mov bh, 0
    int 0x10
    jmp .loop
.done:
    popa
    ret

disk_read_16:
    pusha
    push dx
    mov ah, 0x02                ; BIOS read sectors function
    mov al, al                  ; Number of sectors
    mov ch, ch                  ; Cylinder
    mov cl, cl                  ; Sector
    mov dh, dh                  ; Head
    mov dl, [boot_drive]        ; Drive
    int 0x13
    jc .disk_error
    pop dx
    cmp al, dh                  ; Verify sector count
    jne .disk_error
    popa
    ret
.disk_error:
    mov si, msg_disk_err
    call print_string_16
    jmp $

enable_a20:
    ; Fast A20 gate
    in al, 0x92
    or al, 2
    out 0x92, al
    ret

.stage2_error:
    mov si, msg_stage2_err
    call print_string_16
    jmp $

; ============================================================================
; Global Descriptor Table (GDT)
; ============================================================================

gdt_start:
    ; Null descriptor
    dd 0x0
    dd 0x0

gdt_code:                       ; Code segment descriptor
    dw 0xFFFF                   ; Limit (bits 0-15)
    dw 0x0000                   ; Base (bits 0-15)
    db 0x00                     ; Base (bits 16-23)
    db 10011010b                ; Access byte: present, ring 0, code, readable
    db 11001111b                ; Flags: 4KB granularity, 32-bit + limit (bits 16-19)
    db 0x00                     ; Base (bits 24-31)

gdt_data:                       ; Data segment descriptor
    dw 0xFFFF
    dw 0x0000
    db 0x00
    db 10010010b                ; Access byte: present, ring 0, data, writable
    db 11001111b
    db 0x00

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1  ; Size of GDT
    dd gdt_start                 ; Address of GDT

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start

; ============================================================================
; Data
; ============================================================================

boot_drive:     db 0
msg_boot:       db "[MagixOS] Stage 1 Bootloader", 13, 10, 0
msg_loading:    db "[MagixOS] Loading Stage 2...", 0
msg_kernel:     db "[MagixOS] Loading Kernel...", 0
msg_ok:         db " OK", 13, 10, 0
msg_disk_err:   db 13, 10, "[MagixOS] DISK ERROR!", 0
msg_stage2_err: db 13, 10, "[MagixOS] Stage 2 load failed!", 0

; ============================================================================
; 32-bit Protected Mode Entry (Stage 2 starts here)
; ============================================================================

[bits 32]

protected_mode_entry:
    ; Set up segment registers for protected mode
    mov ax, DATA_SEG
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x90000            ; Set up stack at 0x90000

    ; Jump to Stage 2
    jmp STAGE2_OFFSET

; ============================================================================
; Boot Sector Padding and Magic Number
; ============================================================================

times 510 - ($ - $$) db 0
dw 0xAA55                       ; Boot signature
