/* RealOS stage 2: VBE mode, font copy, kernel load, protected mode. */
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
    mov sp, 0x5c00
    sti
    mov dl, [0x5f00]
    mov [0x5f04], dl
    mov byte ptr [0x5f40], 0x10     /* DAP size = 16 bytes */
    mov byte ptr [0x5f41], 0

    /* ---- partition base: first MBR partition with type 0x52 (ROS), or 0 ---- */
    mov dword ptr [0x5f50], 0
    cmp byte ptr [0x5f04], 0x80
    jb part_base_done
    mov si, 0x7c00 + 446
    mov cx, 4
part_base_scan:
    cmp byte ptr [si+4], 0x52
    jne part_base_next
    mov eax, [si+8]
    test eax, eax
    jz part_base_next
    mov [0x5f50], eax
    jmp part_base_done
part_base_next:
    add si, 16
    loop part_base_scan
part_base_done:
    mov ax, 0x1130
    mov bh, 0x06
    int 0x10
    xor eax, eax
    mov ax, es
    shl eax, 4
    xor ebx, ebx
    mov bx, bp
    add eax, ebx
    test bp, bp
    jnz fontok
    xor eax, eax
fontok:
    mov [0x5f08], eax

    /* ---- 2. Find and set a 32 bpp linear VBE mode ---- */
    xor ax, ax
    mov es, ax
    mov di, 0x6000
    mov ax, 0x4f00
    int 0x10
    cmp ax, 0x004f
    jne vbe_fail
    cmp dword ptr [0x6000], 0x41534556    /* "VESA" */
    jne vbe_fail
    mov word ptr [0x5f10], 0              /* best score */
    mov word ptr [0x5f12], 0xffff         /* best mode */
    mov ax, [0x6000+16]
    mov fs, ax
    mov si, [0x6000+14]
m_loop:
    push fs
    mov cx, fs:[si]
    pop fs
    add si, 2
    cmp cx, 0xffff
    je m_done
    push si
    push fs
    mov ax, 0x4f01
    mov di, 0x6200
    xor bx, bx
    int 0x10
    pop fs
    cmp ax, 0x004f
    jne m_next
    mov ax, [0x6200]
    and ax, 0x0099
    cmp ax, 0x0099
    jne m_next
    cmp byte ptr [0x6200+25], 32
    jne m_next
    cmp byte ptr [0x6200+27], 6
    jne m_next
    mov ax, [0x6200+18]
    mov bx, [0x6200+20]
    xor dx, dx
    cmp ax, 1024
    jne s1
    cmp bx, 768
    jne s1
    mov dx, 3
    jmp s_chk
s1: cmp ax, 800
    jne s2
    cmp bx, 600
    jne s2
    mov dx, 2
    jmp s_chk
s2: cmp ax, 640
    jne s_chk
    cmp bx, 480
    jne s_chk
    mov dx, 1
s_chk:
    cmp dx, [0x5f10]
    jbe m_next
    mov [0x5f10], dx
    mov [0x5f12], cx
    push cx
    push si
    push fs
    push ds
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov si, 0x6200
    mov di, 0x6400
    mov cx, 128
    cld
    rep movsw
    pop ds
    pop fs
    pop si
    pop cx
m_next:
    pop si
    jmp m_loop
m_done:
    mov ax, [0x5f10]
    test ax, ax
    jz vbe_fail
    mov bx, [0x5f12]
    or bx, 0x4000
    mov ax, 0x4f02
    int 0x10
    cmp ax, 0x004f
    jne vbe_fail

    /* ---- 3. Fill boot information at 0x5000 ---- */
    xor ax, ax
    mov ds, ax
    mov dword ptr [0x5000], 0x4f4f4252    /* "RBOO" */
    movzx eax, byte ptr [0x5f04]
    mov [0x5004], eax
    mov eax, [0x6400+40]
    mov [0x5008], eax
    movzx eax, word ptr [0x6400+18]
    mov [0x500c], eax
    movzx eax, word ptr [0x6400+20]
    mov [0x5010], eax
    movzx eax, word ptr [0x6400+16]
    mov [0x5014], eax
    movzx eax, byte ptr [0x6400+25]
    mov [0x5018], eax
    mov eax, [0x5f08]
    mov [0x501c], eax
    mov dword ptr [0x5020], 0
    /* Red field position 0 means RGB order (red in the low byte). */
    cmp byte ptr [0x6400+0x20], 0
    jne vbe_order_done
    mov dword ptr [0x5020], 2
vbe_order_done:
    mov eax, [0x5f50]
    mov [0x5024], eax

    /* ---- 4. Load the kernel to 0x10000 ---- */
    mov word ptr [0x5f22], 0              /* sector index i */
    cmp byte ptr [0x5f04], 0x80
    jae khdd
kfloppy:
    mov ax, [0x5f22]
    cmp ax, @KERNEL_SECTORS@
    jae kdone
    add ax, @KERNEL_LBA@                  /* lba */
    mov [0x5f24], ax
    xor dx, dx
    mov bx, 18
    div bx                                /* ax = lba/18, dx = lba%18 */
    mov bl, dl
    inc bl                                /* sector */
    mov [0x5f26], bx
    xor dx, dx
    mov bx, 2
    div bx                                /* ax = cyl, dx = head */
    mov ch, al
    mov [0x5f28], dl
    mov ax, [0x5f22]
    mov bx, ax
    shl bx, 5
    add bx, 0x1000
    mov es, bx
    xor bx, bx
    mov ax, 0x0201
    mov cl, [0x5f26]
    mov dh, [0x5f28]
    mov dl, [0x5f04]
    int 0x13
    jc kfail
    inc word ptr [0x5f22]
    jmp kfloppy

khdd:
    /* Read up to 16 sectors per call: i is a multiple of 16 here. */
    mov ax, [0x5f22]
    cmp ax, @KERNEL_SECTORS@
    jae kdone
    mov cx, @KERNEL_SECTORS@
    sub cx, ax
    cmp cx, 16
    jbe kh_cnt
    mov cx, 16
kh_cnt:
    push cx
    movzx eax, ax
    add eax, @KERNEL_LBA@
    add eax, [0x5f50]
    mov [0x5f40+8], eax
    mov dword ptr [0x5f40+12], 0
    mov ax, [0x5f22]
    mov bx, ax
    shl bx, 5
    add bx, 0x1000
    mov [0x5f40+6], bx                    /* segment */
    mov word ptr [0x5f40+4], 0            /* offset */
    mov [0x5f40+2], cx                    /* count */
    push ax
    mov al, 75
    mov dx, 0x3f8
    out dx, al
    pop ax
    mov si, 0x5f40
    xor ax, ax
    mov ah, 0x42
    mov dl, [0x5f04]
    int 0x13
    pop cx
    jc khfail
    jmp khok
khfail:
    push ax
    mov al, 33
    mov dx, 0x3f8
    out dx, al
    pop ax
    push ax
    push cx
    mov cx, 4
hf1:
    rol ax, 4
    push ax
    mov al, ah
    and al, 15
    mov ah, 0
    add al, 48
    cmp al, 57
    jbe hf2
    add al, 7
hf2:
    mov dx, 0x3f8
    out dx, al
    pop ax
    loop hf1
    pop cx
    pop ax
    jmp kfail
khok:
    mov al, 46
    mov dx, 0x3f8
    out dx, al
    add [0x5f22], cx
    jmp khdd

kdone:
    xor ax, ax
    mov ds, ax

    /* ---- 5. Enable A20 ---- */
    in al, 0x92
    or al, 2
    and al, 0xfe
    out 0x92, al
    call empty_8042
    mov al, 0xd1
    out 0x64, al
    call empty_8042
    mov al, 0xdf
    out 0x60, al
    call empty_8042

    /* ---- 6. Enter protected mode ---- */
    cli
    lgdt [gdtr]
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    .byte 0x66, 0xea
    .long pm32
    .word 0x08

    .code32
pm32:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x90000
    mov eax, 0x00010000
    jmp eax

    .code16
empty_8042:
    mov cx, 0x10000
1:  in al, 0x64
    test al, 2
    jz 2f
    loop 1b
2:  ret

vbe_fail:
    mov si, offset vmsg
3:  lodsb
    test al, al
    jz 4f
    mov ah, 0x0e
    mov bx, 0x0007
    int 0x10
    jmp 3b
4:  hlt
    jmp 4b
kfail:
    mov si, offset kmsg
5:  lodsb
    test al, al
    jz 4b
    mov ah, 0x0e
    mov bx, 0x0007
    int 0x10
    jmp 5b

vmsg: .asciz "RealOS: no 32-bit VGA mode"
kmsg: .asciz "RealOS: disk read error"

    .align 8
gdt:
    .quad 0
    .quad 0x00cf9a000000ffff
    .quad 0x00cf92000000ffff
gdt_end:
gdtr:
    .word gdt_end - gdt - 1
    .long gdt
