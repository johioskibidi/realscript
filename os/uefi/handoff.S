/* RealOS UEFI handoff: long mode -> 32-bit protected mode -> kernel entry. */
    .intel_syntax noprefix

    .section .rdata, "dr"
    .balign 16
    .global ros_kernel_blob_start
ros_kernel_blob_start:
    .incbin "build/os/kernel.bin"
    .global ros_kernel_blob_end
ros_kernel_blob_end:
    .balign 16
    .global ros_font_blob
ros_font_blob:
    .incbin "os/uefi/font8x16.bin"

    .text
    .global ros_handoff
/* void ros_handoff(u64 entry (rcx), void *gdtr (rdx)) */
ros_handoff:
    cli
    lgdt [rdx]
    mov edi, ecx
    lea rax, [rip + ros_compat]
    push 8
    push rax
    .byte 0x48, 0xcb      /* lretq: far return to 32-bit compatibility code */

    .code32
ros_compat:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    /* clear CR4.PCIDE before turning paging off */
    mov eax, cr4
    and eax, 0xFFFDFFFF
    mov cr4, eax
    /* paging off */
    mov eax, cr0
    and eax, 0x7FFFFFFF
    mov cr0, eax
    /* clear EFER.LME */
    mov ecx, 0xC0000080
    rdmsr
    and eax, 0xFFFFFEFF
    wrmsr
    /* clear CR4.PAE */
    mov eax, cr4
    and eax, 0xFFFFFFDF
    mov cr4, eax
    /* A20 gate on */
    in al, 0x92
    or al, 0x02
    and al, 0xFE
    out 0x92, al
    /* jump to the 32-bit kernel entry */
    jmp edi
