    .intel_syntax noprefix
    .section .text.entry
    .global _start
    .extern kmain
    .extern _bss_start
    .extern _bss_end
_start:
    cli
    mov esp, 0x700000
    cld
    mov edi, offset _bss_start
    mov ecx, offset _bss_end
    sub ecx, edi
    xor eax, eax
    rep stosb
    call kmain
1:  cli
    hlt
    jmp 1b

    .section .text
    .global isr_timer, isr_kbd, isr_mouse, isr_default
    .extern timer_irq, kbd_irq, mouse_irq, isr_default_c
isr_timer:
    pusha
    call timer_irq
    popa
    .byte 0xcf
isr_kbd:
    pusha
    call kbd_irq
    popa
    .byte 0xcf
isr_mouse:
    pusha
    call mouse_irq
    popa
    .byte 0xcf
isr_default:
    pusha
    call isr_default_c
    popa
    .byte 0xcf
