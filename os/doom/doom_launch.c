/* Doom entry point for RealOS: runs D_DoomMain inside a saved stack frame so
   exit()/I_Error can return control to the terminal. */
#include "os.h"
#include "inc/doom_libc.h"

extern void D_DoomMain(void);
extern int myargc;
extern char **myargv;

int doom_abort_code;
static int doom_running;
static u32 doom_jmpbuf[6];

__attribute__((naked)) static int doom_save(u32 *buf) {
    __asm__ volatile(
        "mov 4(%esp), %eax\n\t"
        "mov %ebx, 0(%eax)\n\t"
        "mov %esi, 4(%eax)\n\t"
        "mov %edi, 8(%eax)\n\t"
        "mov %ebp, 12(%eax)\n\t"
        "lea 4(%esp), %ecx\n\t"
        "mov %ecx, 16(%eax)\n\t"
        "mov (%esp), %ecx\n\t"
        "mov %ecx, 20(%eax)\n\t"
        "xor %eax, %eax\n\t"
        "ret\n\t");
}
__attribute__((naked)) static void doom_restore(u32 *buf, int val) {
    __asm__ volatile(
        "mov 4(%esp), %eax\n\t"
        "mov 8(%esp), %edx\n\t"
        "mov 0(%eax), %ebx\n\t"
        "mov 4(%eax), %esi\n\t"
        "mov 8(%eax), %edi\n\t"
        "mov 12(%eax), %ebp\n\t"
        "mov 16(%eax), %esp\n\t"
        "mov 20(%eax), %ecx\n\t"
        "mov %edx, %eax\n\t"
        "test %eax, %eax\n\t"
        "jnz 1f\n\t"
        "mov $1, %eax\n\t"
        "1:\n\t"
        "jmp *%ecx\n\t");
}

void doom_exit_now(int code) {
    doom_abort_code = code;
    if (doom_running) {
        doom_running = 0;
        doom_restore(doom_jmpbuf, 1);
    }
    for (;;) hlt();
}

static char arg0[] = "doom";
static char *doom_argv[2] = { arg0, NULL };

int doom_run(void) {
    kprintf("[doom] starting\n");
    myargc = 1;
    myargv = doom_argv;
    doom_abort_code = 0;
    doom_running = 1;
    if (doom_save(doom_jmpbuf) == 0) {
        D_DoomMain();
        doom_abort_code = 0;
    }
    doom_running = 0;
    gfx_target_screen();
    gfx_noclip();
    gfx_fill(0, 0, gfx_w, gfx_h, 0);
    key_flush_chars();
    kprintf("[doom] stopped (code %d)\n", doom_abort_code);
    return doom_abort_code;
}
