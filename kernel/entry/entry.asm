/* ============================================================================
 * MagixOS - Kernel Entry (Assembly)
 * Multiboot header and entry point that calls kernel_main()
 * ============================================================================ */

/* Multiboot constants */
.set ALIGN,    1 << 0
.set MEMINFO,  1 << 1
.set FLAGS,    ALIGN | MEMINFO
.set MAGIC,    0x1BADB002
.set CHECKSUM, -(MAGIC + FLAGS)

/* Multiboot header */
.section .multiboot
.align 4
.long MAGIC
.long FLAGS
.long CHECKSUM

/* Kernel stack */
.section .bss
.align 16
stack_bottom:
    .skip 16384  /* 16KB kernel stack */
stack_top:

/* Entry point */
.section .text
.global _start
.extern kernel_main

_start:
    /* Set up kernel stack */
    movl $stack_top, %esp

    /* Push multiboot info (magic, mboot_addr) */
    pushl %ebx    /* multiboot_info_t* */
    pushl %eax    /* multiboot magic */

    /* Call kernel main */
    call kernel_main

    /* If kernel_main returns, halt */
    cli
.hang:
    hlt
    jmp .hang
