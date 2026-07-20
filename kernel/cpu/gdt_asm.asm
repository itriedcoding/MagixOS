; ============================================================================
; MagixOS - GDT Flush (Assembly)
; ============================================================================

[bits 32]
[extern gdt_ptr]

global gdt_flush

gdt_flush:
    mov eax, [esp + 4]      ; Get pointer to GDT
    lgdt [eax]               ; Load GDT

    mov ax, 0x10             ; Data segment selector
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    jmp 0x08:.flush          ; Far jump to reload CS
.flush:
    ret
