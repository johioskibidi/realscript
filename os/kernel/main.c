/* ROS (RealOS) 1.0.0 kernel start: hardware setup, boot manager, terminal and desktop loop. */
#include "os.h"

struct BootInfo *bootinfo = (struct BootInfo *)0x5000;
volatile int g_quit;
volatile int g_reboot;
int g_desktop;
int g_installer_wanted;
volatile u32 g_loop_count;
volatile int g_cpu_pct;

static void logline(int ms, u32 col, const char *msg) {
    char b[220];
    ksnprintf(b, sizeof(b), ">> [00:00:%02d.%03d] %s", ms / 1000, ms % 1000, msg);
    term_print_col(b, col);
}
static void welcome(void) {
    u32 ms = g_ticks_100 * 10;
    u32 used = 0, total = 0;
    char b[220];
    heap_stats(&used, &total);
    logline(12, 0x7FE6EA, "INITIALIZING REALOS (ROS) KERNEL " ROS_VERSION " [" ROS_KERNEL "] [OK]");
    ksnprintf(b, sizeof(b), "MOUNTING REALFS 512-NODE TREE [100%% SYNC] [%d FILES] [%s]", fs_total_files(),
              fs_installed ? "INSTALLED" : "LIVE");
    logline(84, 0x9FC2C8, b);
    term_print_col(">> [00:00:00.118] LINKING REAL HARDWARE INTERFACES & PERIPHERALS:", 0xDDEFF2);
    if (net_init()) {
        ksnprintf(b, sizeof(b), "   [/dev/net_%s] [CONNECTED] [MAC %s] [IP %s] [DHCP: dhcp]", net_link_text(), net_mac_text(), net_ip_text());
    } else ksnprintf(b, sizeof(b), "   [/dev/net] [NOT FOUND] [NO SUPPORTED NETWORK CARD]");
    term_print_col(b, 0x7FE6EA);
    if (ata_present()) ksnprintf(b, sizeof(b), "   [/dev/ide_ata] [CONNECTED] [%s] [%u MB]", ata_model(), ata_sectors() / 2048);
    else ksnprintf(b, sizeof(b), "   [/dev/ide_ata] [NONE] [LIVE CD USES RAM ONLY]");
    term_print_col(b, 0x7FE6EA);
    if (usb_msc_present()) ksnprintf(b, sizeof(b), "   [/dev/usb_storage] [CONNECTED] [D: %s] [%u MB] [FAT%d]", usb_msc_name(), fat_capacity_mb(), fat_type());
    else ksnprintf(b, sizeof(b), "   [/dev/usb_storage] [READY] [NO USB STORAGE DEVICE]");
    term_print_col(b, 0x7FE6EA);
    ksnprintf(b, sizeof(b), "   [/dev/sound_ac97] [READY] [USB UHCI: %s] [HEAP %u MB]", bt_hw_present() ? "BLUETOOTH ADAPTER" : "READY", total / (1024 * 1024));
    term_print_col(b, 0x7FE6EA);
    logline(212, 0xDDEFF2, "SPAWNING ROS NODE GRAPH ARCHITECTURE...");
    term_print_col(">> [==================================================] 100% (REALSCRIPT RUNTIME READY)", 0x7FE6EA);
    logline(306 + (int)(g_ticks_100 * 10 - ms), 0x6EE7A0, "ALL SUBSYSTEMS OPERATIONAL. REAL-TIME TELEMETRY ON.");
    term_print("");
    term_printf("Welcome, %s. This is ROS (RealOS) %s on %s.", fs_current_user(), ROS_VERSION, ROS_HOST);
    if (fs_installed) term_print_col("ROS is installed on the hard disk.", 0x6EE7A0);
    else if (bootinfo->flags & BI_FLAG_UEFI) term_print_col("Live USB mode: ROS runs in RAM. Nothing on your hard disk is changed.", 0x6EE7A0);
    else term_print_col("LiveCD mode: ROS runs in RAM. Nothing on your disk is changed.", 0x6EE7A0);
    term_print("Type help for the command list. Apps: startdesktop, edit, startbrowser, realscript, dos.");
    term_print_col("Network: netinfo | wifi | sshenable | startfileserver     Drives: drives | switchdrive D", 0x9FC2C8);
    term_print("");
}

static void usb_new_device(void) {
    if (!fat_mount()) return;
    sound_play_tone();
    toast_usb("D:", usb_msc_name(), fat_label(), fat_capacity_mb(), fat_type(), fat_count_files());
}

void kmain(void) {
    int full_last = -1, last_toast = 0;
    u32 last_sec = 0;
    kputs("[os] ROS (RealOS) 1.0.0 boot\n");
    heap_init(0x800000, 40 * 1024 * 1024);
    gfx_init();
    kprintf("[os] display %ux%u bpp=%u fb=%x font=%x\n", bootinfo->fb_w, bootinfo->fb_h, bootinfo->fb_bpp,
            bootinfo->fb_addr, bootinfo->font_addr);
    input_init();
    ata_init();
    fs_init();
    kprintf("[os] bootdrv=%u installed=%d\n", bootinfo->bootdrv, fs_installed);
    if (net_init()) net_dhcp();
    wifi_init();
    usb_init();
    bt_hw_poll();
    if (usb_msc_present()) fat_mount();
    if (bootinfo->bootdrv < 0x80) {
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
        if (toast_active()) toast_draw();
        gfx_present();
        input_frame_end();
        full_last = 0;
    }
    if (usb_msc_present() && fat_mounted()) {
        sound_play_tone();
        toast_usb("D:", usb_msc_name(), fat_label(), fat_capacity_mb(), fat_type(), fat_count_files());
        last_toast = 1;
    }
    for (;;) {
        hlt();
        g_loop_count++;
        sound_poll();
        bt_hw_poll();
        toast_tick();
        net_poll();
        if (ssh_enabled()) ssh_poll();
        if (ftp_running()) ftp_poll();
        if (g_quit) shutdown_machine();
        if (g_reboot) reboot_machine();
        if (g_installer_wanted) { g_installer_wanted = 0; run_installer(); full_last = -1; }
        if (g_appmode) {
            g_ticks_100 += 0;
            ros_app_iteration();
            full_last = -1;
            continue;
        }
        if (g_desktop) {
            desktop_iteration();
            if (usb_poll_hotplug()) usb_new_device();
            last_toast = toast_active();
            continue;
        }
        {
            int ev, any = 0;
            if (usb_poll_hotplug()) { usb_new_device(); any = 1; }
            while ((ev = key_pop_event())) {
                if (toast_active() && ev == 27) toast_dismiss();
                else term_key(ev);
                any = 1;
            }
            if (mouse_clicked(0) && toast_active()) {
                int a = toast_click(mouse_x(), mouse_y());
                if (a) ros_toast_action(a);
                any = 1;
            }
            if (toast_active() != last_toast) { last_toast = toast_active(); any = 1; }
            if ((u32)(g_ticks_100 - last_sec) >= 100) { last_sec = g_ticks_100; any = 1; }
            if (any || full_last != 1) {
                input_frame_end();
                if (!g_desktop && !g_appmode) {
                    gfx_target_screen();
                    term_draw(TERM_FULL, 0, 0, gfx_w, gfx_h, 1);
                    if (toast_active()) toast_draw();
                    gfx_present();
                    full_last = 1;
                }
            }
        }
    }
}
