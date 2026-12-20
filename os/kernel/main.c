/* RealOS kernel start: hardware setup, boot menu, terminal and desktop loop. */
#include "os.h"

struct BootInfo *bootinfo = (struct BootInfo *)0x5000;
volatile int g_quit;
volatile int g_reboot;
int g_desktop;
int g_installer_wanted;

static void welcome(void) {
    term_print_col("+----------------------------------------------+", 0x8B5CF6);
    term_print_col("|            R e a l O S   1 . 0               |", 0x8B5CF6);
    term_print_col("+----------------------------------------------+", 0x60A5FA);
    term_print_col(" A fast operating system with RealScript inside", 0x67E8F9);
    term_print("");
    term_printf("Welcome, %s. This is the RealOS terminal.", fs_current_user());
    if (fs_installed) {
        term_print_col("RealOS is installed on the hard disk.", 0x4ADE80);
        term_print("Type help for commands. Type startdesktop for the desktop, or startdesktopauto to start it on boot.");
    } else {
        term_print_col("Live CD mode: RealOS runs in RAM. Nothing on your disk is changed.", 0x4ADE80);
        term_print("Type help for commands. Type startdesktop for the desktop. Type install to put RealOS on the hard disk.");
    }
    term_print_col("Apps: files, editor, browser, settings (Wi-Fi, Bluetooth, users), chess, pong, snake, tictactoe, calc.", 0x93A4C4);
    term_print("");
}

void kmain(void) {
    int full_last = -1;
    kputs("[os] RealOS 1.0 boot\n");
    heap_init(0x800000, 40 * 1024 * 1024);
    gfx_init();
    kprintf("[os] display %ux%u bpp=%u fb=%x font=%x\n", bootinfo->fb_w, bootinfo->fb_h, bootinfo->fb_bpp,
            bootinfo->fb_addr, bootinfo->font_addr);
    input_init();
    ata_init();
    fs_init();
    kprintf("[os] bootdrv=%u installed=%d\n", bootinfo->bootdrv, fs_installed);
    usb_init();
    bt_hw_poll();
    if (bootinfo->bootdrv < 0x80) {
        /* Live CD: show the boot menu with Live and Install choices. */
        for (;;) {
            int choice;
            gfx_target_screen();
            choice = boot_menu();
            if (choice == 0) break;
            run_installer();
        }
    } else {
        boot_splash();
    }
    term_reset();
    welcome();
    if (fs_installed && setting_get_int("autostart", 0)) {
        desktop_start();
    } else {
        gfx_target_screen();
        term_draw(TERM_FULL, 0, 0, gfx_w, gfx_h, 1);
        full_last = 0;
    }
    for (;;) {
        hlt();
        sound_poll();
        bt_hw_poll();
        if (g_quit) shutdown_machine();
        if (g_reboot) reboot_machine();
        if (g_installer_wanted) { g_installer_wanted = 0; run_installer(); full_last = -1; }
        if (g_desktop) {
            desktop_iteration();
        } else {
            int ev, any = 0;
            while ((ev = key_pop_event())) { term_key(ev); any = 1; }
            if (any || full_last != 1) {
                input_frame_end();
                if (!g_desktop) {
                    gfx_target_screen();
                    term_draw(TERM_FULL, 0, 0, gfx_w, gfx_h, 1);
                    full_last = 1;
                }
            }
        }
    }
}
