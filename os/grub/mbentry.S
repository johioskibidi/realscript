/* RealOS Multiboot entry for GRUB (legacy BIOS).
   GRUB loads this ELF at 0x400000 in 32-bit protected mode and jumps to
   _start with EAX = 0x2BADB002 and EBX = Multiboot info. This stub copies
   the RealOS kernel and font to low memory, fills the BootInfo block at
   0x5000 from the Multiboot framebuffer data and jumps to the kernel. */
    .intel_syntax noprefix

    .section .multiboot, "a"
    .align 4
    .long 0x1BADB002                /* magic */
    .long 0x00000007                /* align modules, mem info, video mode */
    .long -(0x1BADB002 + 0x00000007)
    .long 0, 0, 0, 0, 0             /* header_addr, load_addr, load_end, bss_end, entry */
    .long 0                         /* mode_type: 0 = linear graphics */
    .long 1024
    .long 768
    .long 32

    .section .text
    .global _start
    .code32
_start:
    cli
    cld
    mov esp, 0x90000                /* own stack: Multiboot leaves ESP undefined */
    mov ebp, ebx                    /* Multiboot info pointer */
    /* Copy the Multiboot info before the kernel copy can overwrite it. */
    mov esi, ebp
    mov edi, offset mbi_copy
    mov ecx, 32
    rep movsd

    mov esi, offset msg_start
    call ser_puts

    /* Copy the RealOS kernel image to 0x10000. */
    mov esi, offset kernel_blob
    mov edi, 0x10000
    mov ecx, offset kernel_blob_end
    sub ecx, esi
    shr ecx, 2
    rep movsd

    /* Copy the 8x16 VGA font to 0x1F0000 (the kernel moves it to 0x200000). */
    mov esi, offset font_blob
    mov edi, 0x1F0000
    mov ecx, 1024
    rep movsd

    /* Prefer the Multiboot framebuffer info (flags bit 12). */
    mov ebx, offset mbi_copy
    mov eax, [ebx]
    push eax
    mov esi, offset msg_flags
    call ser_puts
    call ser_hex
    mov esi, offset msg_nl
    call ser_puts
    pop eax
    test eax, 0x1000
    jz vbe_fallback
    mov esi, offset msg_fbinfo
    call ser_puts
    mov eax, [ebx+88]
    call ser_hex
    mov esi, offset msg_mid
    call ser_puts
    mov eax, [ebx+96]
    call ser_hex
    mov esi, offset msg_mid
    call ser_puts
    mov eax, [ebx+100]
    call ser_hex
    mov esi, offset msg_x
    call ser_puts
    mov eax, [ebx+104]
    call ser_hex
    mov esi, offset msg_mid
    call ser_puts
    movzx eax, byte ptr [ebx+108]
    call ser_hex
    mov esi, offset msg_mid
    call ser_puts
    movzx eax, byte ptr [ebx+109]
    call ser_hex
    mov esi, offset msg_nl
    call ser_puts
    cmp byte ptr [ebx+109], 1       /* framebuffer_type: 1 = RGB direct */
    jne vbe_fallback
    cmp dword ptr [ebx+92], 0       /* framebuffer_addr high 32 bits */
    jne fb_fail
    mov eax, [ebx+88]               /* framebuffer_addr low 32 bits */
    test eax, eax
    jz fb_fail
    mov [fb_addr], eax
    mov eax, [ebx+96]               /* pitch */
    mov [fb_pitch], eax
    mov eax, [ebx+100]              /* width */
    mov [fb_w], eax
    mov eax, [ebx+104]              /* height */
    mov [fb_h], eax
    movzx eax, byte ptr [ebx+108]   /* bpp */
    mov [fb_bpp], eax
    /* Red field position 0 means red in the low byte (RGB order). */
    movzx eax, byte ptr [ebx+110]
    xor ecx, ecx
    test eax, eax
    jnz fb_order_done
    mov ecx, 2                      /* BI_FLAG_RGB */
fb_order_done:
    mov [fb_flags], ecx
    jmp have_fb

vbe_fallback:
    test dword ptr [ebx], 0x800     /* VBE mode info valid */
    jz fb_fail
    mov esi, [ebx+76]               /* VBE mode info block */
    test esi, esi
    jz fb_fail
    movzx eax, word ptr [esi+0x12]  /* XResolution */
    mov [fb_w], eax
    movzx eax, word ptr [esi+0x14]  /* YResolution */
    mov [fb_h], eax
    movzx eax, word ptr [esi+0x10]  /* BytesPerScanLine */
    mov [fb_pitch], eax
    movzx eax, byte ptr [esi+0x19]  /* BitsPerPixel */
    mov [fb_bpp], eax
    mov eax, [esi+0x28]             /* PhysBasePtr */
    test eax, eax
    jz fb_fail
    mov [fb_addr], eax
    mov dword ptr [fb_flags], 0     /* VBE 32 bpp is BGR */

have_fb:
    cmp dword ptr [fb_bpp], 32
    jne fb_fail
    cmp dword ptr [fb_w], 640
    jb fb_fail
    cmp dword ptr [fb_h], 480
    jb fb_fail
    mov eax, [fb_w]
    shl eax, 2
    cmp [fb_pitch], eax
    jb fb_fail

    /* Fill struct BootInfo at 0x5000. */
    mov edi, 0x5000
    mov dword ptr [edi], 0x4f4f4252     /* "RBOO" */
    mov dword ptr [edi+4], 0            /* boot drive < 0x80: live mode */
    mov eax, [fb_addr]
    mov [edi+8], eax
    mov eax, [fb_w]
    mov [edi+12], eax
    mov eax, [fb_h]
    mov [edi+16], eax
    mov eax, [fb_pitch]
    mov [edi+20], eax
    mov eax, [fb_bpp]
    mov [edi+24], eax
    mov dword ptr [edi+28], 0x1F0000    /* font */
    mov eax, [fb_flags]
    mov [edi+32], eax
    mov dword ptr [edi+36], 0            /* part_lba: 0 (booted from media) */

    mov esi, offset msg_ok
    call ser_puts
    mov eax, [fb_addr]
    call ser_hex
    mov esi, offset msg_mid
    call ser_puts
    mov eax, [fb_w]
    call ser_hex
    mov esi, offset msg_x
    call ser_puts
    mov eax, [fb_h]
    call ser_hex
    mov esi, offset msg_nl
    call ser_puts

    /* Install a flat 32-bit GDT (same layout as the UEFI loader). */
    mov dword ptr [0x6800], 0
    mov dword ptr [0x6804], 0
    mov dword ptr [0x6808], 0x0000FFFF
    mov dword ptr [0x680c], 0x00CF9A00
    mov dword ptr [0x6810], 0x0000FFFF
    mov dword ptr [0x6814], 0x00CF9200
    mov word ptr [0x6700], 23
    mov dword ptr [0x6702], 0x6800
    lgdt [0x6700]
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x90000
    .byte 0xea
    .long 0x10000
    .word 0x08

fb_fail:
    mov esi, offset msg_fail
    call ser_puts
2:  cli
    hlt
    jmp 2b

/* Write AL to COM1. Preserves EBX, EBP, ESI, EDI. */
ser_putc:
    push ecx
    mov ah, al
    mov dx, 0x3FD
    mov ecx, 0x10000
1:  in al, dx
    test al, 0x20
    jnz 3f
    loop 1b
3:  mov al, ah
    mov dx, 0x3F8
    out dx, al
    pop ecx
    ret

/* Print the string at ESI up to NUL. */
ser_puts:
    push eax
    push ecx
    push edx
1:  lodsb
    test al, al
    jz 2f
    call ser_putc
    jmp 1b
2:  pop edx
    pop ecx
    pop eax
    ret

/* Print EAX as 8 hex digits. */
ser_hex:
    push eax
    push ecx
    push edx
    mov edx, eax
    mov ecx, 8
1:  rol edx, 4
    mov al, dl
    and al, 15
    add al, '0'
    cmp al, '9'
    jbe 2f
    add al, 7
2:  call ser_putc
    loop 1b
    pop edx
    pop ecx
    pop eax
    ret

    .section .rodata
msg_start: .asciz "ROS-GRUB: boot loader start\n"
msg_fail:  .asciz "ROS-GRUB: no usable 32-bit linear framebuffer\n"
msg_flags: .asciz "ROS-GRUB: mb flags "
msg_fbinfo: .asciz "ROS-GRUB: fbinfo "
msg_ok:    .asciz "ROS-GRUB: fb "
msg_mid:   .asciz " "
msg_x:     .asciz "x"
msg_nl:    .asciz "\n"
    .align 16
kernel_blob:
    .incbin "build/os/kernel.bin"
kernel_blob_end:
    .align 16
font_blob:
    .incbin "os/uefi/font8x16.bin"

    .section .bss
    .align 4
mbi_copy: .space 128
fb_addr:  .space 4
fb_w:     .space 4
fb_h:     .space 4
fb_pitch: .space 4
fb_bpp:   .space 4
fb_flags: .space 4
