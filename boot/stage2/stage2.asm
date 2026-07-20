; ============================================================================
; MagixOS Stage 2 Bootloader
; Detects memory, sets up environment, loads kernel, jumps to kernel_main()
; ============================================================================

[bits 32]
[org 0x7E00]

STAGE2_BASE equ 0x7E00
KERNEL_OFFSET equ 0x10000
KERNEL_STACK equ 0x90000

stage2_start:
    ; Verify we loaded correctly
    cmp word [0x7E00], 0xBEEF
    jne .fail

    ; Print message via VGA text mode
    mov esi, msg_stage2
    call vga_print_32

    ; Detect memory via BIOS (E820)
    mov esi, msg_memory
    call vga_print_32
    call detect_memory
    mov esi, msg_ok
    call vga_print_32

    ; Set up VGA in text mode 80x25
    mov ax, 0x0003
    int 0x10

    ; Print kernel loading message
    mov esi, msg_jump_kernel
    call vga_print_32

    ; Jump to kernel
    jmp KERNEL_OFFSET

.fail:
    mov esi, msg_fail
    call vga_print_32
    jmp $

; ============================================================================
; VGA Text Mode Print (32-bit)
; ============================================================================

vga_print_32:
    pusha
    mov edi, 0xB8000            ; VGA text buffer
    mov ah, 0x07                ; Light gray on black
.loop:
    lodsb
    test al, al
    jz .done
    cmp al, 10
    je .newline
    stosw
    jmp .loop
.newline:
    ; Move to next line
    push eax
    mov eax, edi
    sub eax, 0xB8000
    mov ecx, 160
    xor edx, edx
    div ecx
    inc eax
    mul ecx
    mov edi, 0xB8000
    add edi, eax
    pop eax
    jmp .loop
.done:
    popa
    ret

; ============================================================================
; E820 Memory Detection
; ============================================================================

detect_memory:
    mov edi, 0x8000             ; Store memory map at 0x8000
    xor ebx, ebx                ; Continuation value
    mov edx, 0x534D4150         ; 'SMAP' signature

.e820_loop:
    mov eax, 0xE820
    mov ecx, 24                 ; Entry size
    int 0x15

    jc .e820_done               ; Carry = error or end

    cmp eax, 0x534D4150         ; Verify SMAP
    jne .e820_done

    ; Move to next entry
    add edi, 24

    test ebx, ebx               ; ebx=0 means last entry
    jz .e820_done

    jmp .e820_loop

.e820_done:
    ; Store entry count
    mov [mem_map_count], edi
    sub dword [mem_map_count], 0x8000
    shr dword [mem_map_count], 3
    ret

; ============================================================================
; Data
; ============================================================================

msg_stage2:     db "[MagixOS] Stage 2 loaded", 10, 0
msg_memory:     db "[MagixOS] Detecting memory...", 0
msg_ok:         db " OK", 10, 0
msg_jump_kernel db "[MagixOS] Jumping to kernel...", 10, 0
msg_fail:       db "[MagixOS] Stage 2 FAILED!", 0

mem_map_count:  dd 0

times 16384 - ($ - $$) db 0    ; Pad to 32 sectors (16KB)
