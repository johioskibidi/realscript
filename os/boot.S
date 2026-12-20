/* RealOS boot sector. Loads stage 2 from LBA 1 and jumps to it. */
    .code16
    .intel_syntax noprefix
    .section .text
    .global _start
_start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7c00
    sti
    mov [0x5f00], dl          /* remember boot drive */
    cmp dl, 0x80
    jb floppy

    /* Hard disk: LBA read of stage 2. */
    mov si, offset dap
    mov ah, 0x42
    mov dl, [0x5f00]
    int 0x13
    jc fail
    .byte 0xea
    .word 0x7e00, 0x0000

floppy:
    /* Floppy (live CD): CHS read. LBA 1 = C0 H0 S2. */
    mov ax, 0x0200 | @STAGE2_SECTORS@
    mov bx, 0x7e00
    mov cx, 0x0002
    xor dx, dx
    mov dl, [0x5f00]
    int 0x13
    jc fail
    .byte 0xea
    .word 0x7e00, 0x0000

fail:
    mov si, offset msg
1:  lodsb
    test al, al
    jz 2f
    mov ah, 0x0e
    mov bx, 0x0007
    int 0x10
    jmp 1b
2:  hlt
    jmp 2b

dap:
    .byte 0x10, 0
    .word @STAGE2_SECTORS@
    .word 0x7e00, 0x0000
    .long 1, 0
msg: .asciz "RealOS boot error"

    .org 510
    .word 0xaa55
