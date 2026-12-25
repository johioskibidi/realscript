/* RealOS installer, disk selection and MBR partition manager. */
#include "os.h"

extern u8 _bootimg_start[], _bootimg_end[];
extern u8 _kernel_start[], _image_end[];

#define IC_BORDER 0x263A63
#define IC_ACCENT 0xF97316
#define INST_MIN_SECTORS 4096u   /* 2 MB: boot code + kernel + RealFS area */
#define INST_PART_TYPE 0x52u      /* RealOS partition type */
#define MAX_DISKS_INST 16

struct MbrPart { u8 boot; u8 type; u32 start; u32 sectors; };

static u32 rd32(const u8 *p) { return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24); }
static void wr32(u8 *p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24); }
static void set_chs(u8 *p, u32 lba) {
    if (lba >= 1024u * 255u * 63u) { p[0] = 0xFE; p[1] = 0xFF; p[2] = 0xFF; return; }
    p[0] = (u8)((lba / 63u) % 255u);
    p[1] = (u8)((lba % 63u) + 1u + ((lba / (63u * 255u)) & 0xC0u));
    p[2] = (u8)((lba / (63u * 255u)) & 0xFFu);
}

static void ic_flush(void) { key_flush_chars(); input_frame_end(); }

/* ---------------- drawing helpers ---------------- */
static void ic_bg(const char *title, const char *sub) {
    int x = 82, y = 70, w = gfx_w - 164, h = gfx_h - 140;
    gfx_backbuffer(); gfx_noclip();
    gfx_grad_v(0, 0, gfx_w, gfx_h, 0x081226, 0x162A52);
    gfx_circle_fill(gfx_w - 120, 100, 170, 0x11254A);
    gfx_round(x, y, w, h, 16, 0x101D38);
    gfx_round_line(x, y, w, h, 16, IC_BORDER);
    gfx_circle_fill(x + 42, y + 38, 17, IC_ACCENT);
    gfx_text(x + 36, y + 30, "I", 1, 0xFFFFFF);
    gfx_text(x + 74, y + 22, title, 2, 0xF4F7FF);
    if (sub) gfx_text(x + 40, y + 78, sub, 1, 0x9FB4DE);
}
static void ic_end(void) { gfx_present(); gfx_target_screen(); }

static void inst_screen(const char *title, const char *line1, const char *line2, int pct, const char *bar, const char *hint1, const char *hint2) {
    int x = (gfx_w - 720) / 2, y = 150;
    gfx_backbuffer(); gfx_noclip();
    gfx_grad_v(0, 0, gfx_w, gfx_h, 0x081226, 0x162A52);
    gfx_circle_fill(gfx_w - 150, 110, 190, 0x11254A);
    gfx_round(x, y, 720, 440, 16, 0x101D38);
    gfx_round_line(x, y, 720, 440, 16, IC_BORDER);
    gfx_circle_fill(x + 44, y + 44, 18, IC_ACCENT);
    gfx_text(x + 38, y + 36, "I", 1, 0xFFFFFF);
    gfx_text(x + 76, y + 30, title, 2, 0xF4F7FF);
    gfx_text(x + 40, y + 90, line1, 1, 0xC9D6EE);
    gfx_text(x + 40, y + 114, line2, 1, 0x9FB4DE);
    if (pct >= 0) {
        gfx_round(x + 40, y + 160, 640, 20, 10, 0x1B2B4A);
        if (pct > 0) gfx_round(x + 40, y + 160, 640 * pct / 100 > 20 ? 640 * pct / 100 : 20, 20, 10, 0x7C5CFF);
        if (bar) gfx_text(x + 40, y + 190, bar, 1, 0x93A4C4);
    }
    if (hint1) gfx_text(x + 40, y + 370, hint1, 1, 0x67E8F9);
    if (hint2) gfx_text(x + 40, y + 394, hint2, 1, 0x8AA0C8);
    ic_end();
}

static void ic_menu_draw(const char *title, const char *sub, const char *items[], int n, int sel, const char *h1, const char *h2) {
    int i, x = 82, y = 70, w = gfx_w - 164, h = gfx_h - 140;
    ic_bg(title, sub);
    for (i = 0; i < n; i++) {
        int iy = y + 126 + i * 58;
        int on = (sel == i);
        gfx_round(x + 30, iy, w - 60, 48, 9, on ? 0x1E3157 : 0x152543);
        if (on) {
            gfx_fill(x + 30, iy, w - 60, 2, 0x67E8F9);
            gfx_fill(x + 30, iy + 46, w - 60, 2, 0x67E8F9);
            gfx_text(x + 42, iy + 16, ">", 1, 0x67E8F9);
        }
        gfx_text_limit(x + 62, iy + 16, items[i], 1, on ? 0xFFFFFF : 0xC9DDE0, w - 110);
    }
    if (h1) gfx_text(x + 40, y + h - 96, h1, 1, 0xE6F4F6);
    if (h2) gfx_text(x + 40, y + h - 66, h2, 1, 0x9FC2C8);
    ic_end();
}

static int ic_wait_enter_esc(void) {
    int ev;
    for (;;) {
        hlt();
        while ((ev = key_pop_event())) {
            if (ev == '\n' || ev == KM_ENTER) { ic_flush(); return 1; }
            if (ev == 27) { ic_flush(); return 0; }
        }
        input_frame_end();
    }
}

/* ---------------- MBR helpers ---------------- */
static void part_from_sector(const u8 *sec, struct MbrPart *p) {
    int i;
    memset(p, 0, 4 * sizeof(*p));
    if (sec[510] != 0x55 || sec[511] != 0xAA) return;
    for (i = 0; i < 4; i++) {
        const u8 *e = sec + 446 + i * 16;
        p[i].boot = e[0];
        p[i].type = e[4];
        p[i].start = rd32(e + 8);
        p[i].sectors = rd32(e + 12);
    }
}
static void part_into_sector(const struct MbrPart *p, u8 *sec) {
    int i;
    memset(sec + 446, 0, 64);
    sec[510] = 0x55; sec[511] = 0xAA;
    for (i = 0; i < 4; i++) {
        u8 *e = sec + 446 + i * 16;
        if (!p[i].type || !p[i].sectors) continue;
        e[0] = p[i].boot ? 0x80 : 0x00;
        set_chs(e + 1, p[i].start);
        e[4] = p[i].type;
        set_chs(e + 5, p[i].start + p[i].sectors - 1);
        wr32(e + 8, p[i].start);
        wr32(e + 12, p[i].sectors);
    }
}
static const char *part_type_name(u8 t) {
    if (t == INST_PART_TYPE) return "ROS";
    if (t == 0x83) return "Linux";
    if (t == 0x0C) return "FAT32";
    if (t == 0x07) return "NTFS";
    if (t == 0xEE) return "GPT";
    return "other";
}

/* ---------------- install core ---------------- */
static int inst_do_install(u32 base, const struct MbrPart *parts) {
    u32 bootlen = (u32)(_bootimg_end - _bootimg_start);
    u32 klen = (u32)(_image_end - _kernel_start);
    u32 ks = (klen + 511) / 512;
    u8 sec[512];
    int ok = 1;
    char bar[100];
    if (bootlen < 512 || (bootlen % 512) != 0) return 0;
    memcpy(sec, _bootimg_start, 512);
    part_into_sector(parts, sec);
    inst_screen("Installing ROS", "Writing the boot loader and partition table ...", "Do not turn off the computer.", 15, "Boot loader -> disk sectors 0 to 16", "", "");
    if (!ata_write(0, sec, 1)) ok = 0;
    if (ok && !ata_write(1, _bootimg_start + 512, (bootlen - 512) / 512)) ok = 0;
    ksnprintf(bar, sizeof(bar), "Kernel -> partition LBA %u", base + 32);
    inst_screen("Installing ROS", "Writing the ROS kernel ...", "Do not turn off the computer.", 45, bar, "", "");
    if (ok && !ata_write(base + 32, _kernel_start, ks)) ok = 0;
    ksnprintf(bar, sizeof(bar), "RealFS -> partition LBA %u", base + 1536);
    inst_screen("Installing ROS", "Writing the file system, apps and settings ...", "Do not turn off the computer.", 75, bar, "", "");
    if (ok && !fs_write_disk_at(base)) ok = 0;
    inst_screen("Installing ROS", "Checking the installed system ...", "Almost done.", 92, "Reading back the boot sector and kernel", "", "");
    if (ok) {
        u8 check[512];
        if (!ata_read(0, check, 1) || memcmp(check, sec, 512) != 0) ok = 0;
        if (ok && (!ata_read(base + 32, check, 1) || memcmp(check, _kernel_start, 512) != 0)) ok = 0;
        if (ok && (!ata_read(base + 1536, check, 1) || rd32(check) != 0x53465352u)) ok = 0;
    }
    ata_flush();
    return ok;
}

static void inst_done_screen(int ok) {
    int ev;
    ic_flush();
    if (!ok) {
        inst_screen("Install ROS (RealOS)", "The install did not finish.", "The disk could not be written. The live system still works.", -1, "", "[Enter] Back", "");
        ic_wait_enter_esc();
        return;
    }
    inst_screen("ROS (RealOS) is installed", "ROS is now on the hard disk with its boot loader.",
                "Remove the USB stick or CD and restart the computer.", -1, "",
                "[R] Restart now        [Enter] Continue with the live system", "");
    for (;;) {
        hlt();
        while ((ev = key_pop_event())) {
            if (ev == 'r' || ev == 'R') { ic_flush(); reboot_machine(); return; }
            if (ev == '\n' || ev == KM_ENTER || ev == 27) { ic_flush(); return; }
        }
        input_frame_end();
    }
}

/* ---------------- disk selection ---------------- */
static int select_disk(void) {
    int n = disk_count(), sel = disk_active(), ev, i, dirty = 1;
    char items[MAX_DISKS_INST][96];
    const char *ptrs[MAX_DISKS_INST];
    if (sel < 0) sel = 0;
    if (sel >= n) sel = n - 1;
    ic_flush();
    for (;;) {
        if (dirty) {
            for (i = 0; i < n; i++) {
                ksnprintf(items[i], sizeof(items[i]), "%d: %s - %u MB (%s)", i,
                          disk_model_at(i), disk_sectors_at(i) / 2048,
                          disk_is_ahci(i) ? "AHCI SATA" : "IDE");
                ptrs[i] = items[i];
            }
            ic_menu_draw("Select hard disk",
                         "Real disks found on the IDE and AHCI controllers.",
                         ptrs, n, sel,
                         "Up/Down: select disk    Enter: choose disk    Esc: back to boot menu",
                         "If your disk is missing, check the SATA mode in BIOS (AHCI or IDE).");
            dirty = 0;
        }
        hlt();
        while ((ev = key_pop_event())) {
            if (ev == KM_UP) { sel = sel ? sel - 1 : n - 1; dirty = 1; }
            else if (ev == KM_DOWN) { sel = sel < n - 1 ? sel + 1 : 0; dirty = 1; }
            else if (ev == '\n' || ev == KM_ENTER) { ic_flush(); return sel; }
            else if (ev == 27) { ic_flush(); return -1; }
        }
                    if (mouse_clicked(0)) {
            int x = 112, y = 196 + sel * 58;
            if (mouse_x() >= x && mouse_x() < x + (gfx_w - 224) && mouse_y() >= y && mouse_y() < y + 48) { ic_flush(); return sel; }
        }
        input_frame_end();
    }
}

/* ---------------- partition manager ---------------- */
static struct MbrPart pm_parts[4];
static u32 pm_total;
static int pm_gpt;

static void pm_load(void) {
    u8 sec[512];
    int i;
    memset(pm_parts, 0, sizeof(pm_parts));
    pm_gpt = 0;
    if (ata_read(0, sec, 1)) {
        part_from_sector(sec, pm_parts);
        for (i = 0; i < 4; i++) if (pm_parts[i].type == 0xEE) pm_gpt = 1;
    }
}
static u32 pm_used_mb(void) {
    u32 used = 0; int i;
    for (i = 0; i < 4; i++) if (pm_parts[i].type && pm_parts[i].sectors) used += pm_parts[i].sectors / 2048u;
    return used;
}
static int pm_free_gap(u32 *gs, u32 *gl) {
    u32 s[4], e[4], pos = 2048, limit;
    int n = 0, i, j;
    if (pm_total <= 2048 + INST_MIN_SECTORS) return 0;
    limit = pm_total - 2048;
    for (i = 0; i < 4; i++) {
        if (pm_parts[i].type && pm_parts[i].sectors && pm_parts[i].start > 0) {
            s[n] = pm_parts[i].start;
            e[n] = pm_parts[i].start + pm_parts[i].sectors;
            n++;
        }
    }
    for (i = 0; i < n; i++) for (j = i + 1; j < n; j++) {
        if (s[j] < s[i]) { u32 a = s[i]; s[i] = s[j]; s[j] = a; a = e[i]; e[i] = e[j]; e[j] = a; }
    }
    pos = 2048;
    for (i = 0; i < n; i++) {
        u32 gend = s[i] < limit ? s[i] : limit;
        if (gend > pos && gend - pos >= INST_MIN_SECTORS) { *gs = pos; *gl = gend - pos; return 1; }
        if (e[i] > pos) pos = e[i];
        pos = (pos + 2047u) & ~2047u;
        if (pos >= limit) return 0;
    }
    if (limit > pos && limit - pos >= INST_MIN_SECTORS) { *gs = pos; *gl = limit - pos; return 1; }
    return 0;
}
static int pm_first_empty(void) {
    int i;
    for (i = 0; i < 4; i++) if (!pm_parts[i].type || !pm_parts[i].sectors) return i;
    return -1;
}

static void pm_draw(const char *diskline, int sel, int mode, const char *num, const char *msg) {
    int i, x = 82, y = 70, w = gfx_w - 164, h = gfx_h - 140;
    char b[200];
    u32 total_mb, used_mb, free_mb;
    ic_bg("Partition manager", diskline);
    gfx_text(x + 40, y + 106, "Partitions on this disk (MBR, 4 primary entries):", 1, 0xE6F4F6);
    gfx_fill(x + 36, y + 130, w - 72, 1, IC_BORDER);
    gfx_text(x + 66, y + 140, "#   Boot   Type   Start LBA    Size MB    File system", 1, 0x9FC2C8);
    for (i = 0; i < 4; i++) {
        int iy = y + 166 + i * 44;
        int on = (sel == i);
        if (on) {
            gfx_fill(x + 36, iy - 4, w - 72, 40, 0x1E3157);
            gfx_text(x + 44, iy + 8, ">", 1, 0x67E8F9);
        }
        if (pm_parts[i].type && pm_parts[i].sectors) {
            ksnprintf(b, sizeof(b), "%d   %s    0x%x   %u   %u MB   %s", i + 1,
                      pm_parts[i].boot ? "*" : " ", (u32)pm_parts[i].type, pm_parts[i].start,
                      pm_parts[i].sectors / 2048, part_type_name(pm_parts[i].type));
        } else {
            ksnprintf(b, sizeof(b), "%d   -     --     (empty)", i + 1);
        }
        gfx_text(x + 66, iy + 8, b, 1, on ? 0xFFFFFF : 0xC9DDE0);
    }
    gfx_fill(x + 36, y + 350, w - 72, 1, IC_BORDER);
    total_mb = pm_total / 2048u;
    used_mb = pm_used_mb();
    free_mb = total_mb > used_mb + 1u ? total_mb - used_mb - 1u : 0;
    ksnprintf(b, sizeof(b), "Disk size: %u MB   Used: %u MB   Free: %u MB   %s",
              total_mb, used_mb, free_mb,
              pm_gpt ? "[GPT detected: creating a partition replaces it with MBR]" : "");
    gfx_text(x + 40, y + 362, b, 1, pm_gpt ? 0xF2CF6B : 0x9FC2C8);
    if (mode == 1) {
        gfx_text(x + 40, y + 404, "Create partition in the first free space.", 1, 0xF2CF6B);
        gfx_text(x + 40, y + 430, "Size in MB (Enter = all free space, 0 = all):", 1, 0xE6F4F6);
        ksnprintf(b, sizeof(b), "> %s_", num);
        gfx_text(x + 40, y + 462, b, 1, 0xFFFFFF);
        gfx_text(x + 40, y + h - 126, "Type digits, Enter: create, Esc: cancel", 1, 0xE6F4F6);
    } else {
        if (msg && msg[0]) gfx_text(x + 40, y + 404, msg, 1, 0x67E8F9);
        gfx_text(x + 40, y + h - 126, "Up/Down: select partition    C: create partition", 1, 0xE6F4F6);
        gfx_text(x + 40, y + h - 100, "D: delete selected partition    I: install ROS to selected partition", 1, 0xE6F4F6);
        gfx_text(x + 40, y + h - 74, "Esc: back (partition changes are saved only when you install ROS)", 1, 0x9FC2C8);
        gfx_text(x + 40, y + h - 48, "ROS needs a partition of at least 2 MB. A partition is written as type 0x52 (ROS).", 1, 0x8AA0C8);
    }
    ic_end();
}

static int pm_run(const char *diskline) {
    int sel = 0, mode = 0, ev, dirty = 1, numlen = 0;
    char num[12]; char msg[160];
    num[0] = 0; msg[0] = 0;
    pm_total = ata_sectors();
    pm_load();
    ic_flush();
    for (;;) {
        if (dirty) { pm_draw(diskline, sel, mode, num, msg); dirty = 0; }
        hlt();
        while ((ev = key_pop_event())) {
            dirty = 1;
            if (mode == 1) {
                if (ev == 27) { mode = 0; numlen = 0; num[0] = 0; }
                else if (ev == '\n' || ev == KM_ENTER) {
                    u32 want = 0, gs = 0, gl = 0;
                    int i = 0, slot;
                    while (num[i]) { want = want * 10u + (u32)(num[i] - '0'); i++; }
                    mode = 0; numlen = 0; num[0] = 0;
                    if (!pm_free_gap(&gs, &gl)) { ksnprintf(msg, sizeof(msg), "No free space of 2 MB or more was found on the disk."); }
                    else {
                        slot = pm_first_empty();
                        if (slot < 0) ksnprintf(msg, sizeof(msg), "All 4 MBR partition entries are in use. Delete one first.");
                        else {
                            u32 sect = want ? want * 2048u : gl;
                            if (sect > gl) sect = gl;
                            if (sect < INST_MIN_SECTORS) ksnprintf(msg, sizeof(msg), "Partition too small. Minimum is 2 MB.");
                            else {
                                pm_parts[slot].boot = 0;
                                pm_parts[slot].type = INST_PART_TYPE;
                                pm_parts[slot].start = gs;
                                pm_parts[slot].sectors = sect;
                                sel = slot;
                                ksnprintf(msg, sizeof(msg), "Created partition %d: start LBA %u, %u MB. Press I to install ROS here.",
                                          slot + 1, gs, sect / 2048);
                            }
                        }
                    }
                } else if ((ev == '\b' || ev == KM_BACKSPACE) && numlen > 0) { num[--numlen] = 0; }
                else if (ev >= '0' && ev <= '9' && numlen < 8) { num[numlen++] = (char)ev; num[numlen] = 0; }
            } else {
                if (ev == 27) { ic_flush(); return 0; }
                else if (ev == KM_UP) sel = sel ? sel - 1 : 3;
                else if (ev == KM_DOWN) sel = sel < 3 ? sel + 1 : 0;
                else if (ev == 'c' || ev == 'C') {
                    if (pm_gpt) {
                        memset(pm_parts, 0, sizeof(pm_parts));
                        pm_gpt = 0;
                        ksnprintf(msg, sizeof(msg), "GPT partition table replaced by MBR in memory. Press C again to create the partition.");
                    } else if (pm_first_empty() < 0) {
                        ksnprintf(msg, sizeof(msg), "All 4 MBR partition entries are in use. Delete one first.");
                    } else {
                        mode = 1; numlen = 0; num[0] = 0; msg[0] = 0;
                    }
                }
                else if (ev == 'd' || ev == 'D') {
                    if (!pm_parts[sel].type || !pm_parts[sel].sectors) ksnprintf(msg, sizeof(msg), "Partition %d is empty.", sel + 1);
                    else {
                        memset(&pm_parts[sel], 0, sizeof(pm_parts[sel]));
                        ksnprintf(msg, sizeof(msg), "Deleted partition %d (in memory). Press I on another partition to install.", sel + 1);
                    }
                }
                else if (ev == 'i' || ev == 'I') {
                    u32 base;
                    if (!pm_parts[sel].type || !pm_parts[sel].sectors) { ksnprintf(msg, sizeof(msg), "Select a partition first. Press C to create one."); }
                    else if (pm_parts[sel].sectors < INST_MIN_SECTORS) { ksnprintf(msg, sizeof(msg), "Partition %d is too small. ROS needs at least 2 MB.", sel + 1); }
                    else {
                        int i;
                        pm_parts[sel].type = INST_PART_TYPE;
                        for (i = 0; i < 4; i++) pm_parts[i].boot = (i == sel) ? 0x80 : 0x00;
                        base = pm_parts[sel].start;
                        ic_flush();
                        inst_done_screen(inst_do_install(base, pm_parts));
                        ic_flush();
                        return 1;
                    }
                }
            }
        }
        input_frame_end();
    }
}

/* ---------------- installer entry ---------------- */
void run_installer(void) {
    int n = disk_count(), dsel, ev, dirty = 1, sel = 0, action = -1;
    char line[200], line2[200], items[4][96];
    const char *ptrs[4];
    ic_flush();
    if (n <= 0) {
        inst_screen("Install ROS (RealOS)", "No hard disk was found.",
                    "ROS looked on the IDE controller and on AHCI SATA controllers.", -1, "",
                    "[Enter] Back to boot menu", "Check BIOS: SATA mode must be AHCI or IDE, and the disk must be connected.");
        ic_wait_enter_esc();
        return;
    }
    dsel = select_disk();
    if (dsel < 0) return;
    disk_select(dsel);
    ksnprintf(line, sizeof(line), "Disk %d: %s (%u MB, %s)", dsel, ata_model(), ata_sectors() / 2048,
              disk_is_ahci(dsel) ? "AHCI SATA" : "IDE PIO");
    for (;;) {
        if (action < 0) {
            if (dirty) {
                ksnprintf(items[0], sizeof(items[0]), "Install ROS (RealOS) to this whole disk (one ROS partition, erases the disk)");
                ksnprintf(items[1], sizeof(items[1]), "Partition manager (manual: create/delete MBR partitions, install ROS to one)");
                ksnprintf(items[2], sizeof(items[2]), "Back to the disk list");
                ptrs[0] = items[0]; ptrs[1] = items[1]; ptrs[2] = items[2];
                ic_menu_draw("Disk actions", line, ptrs, 3, sel,
                             "Up/Down: select    Enter: choose    Esc: back to disk list",
                             "The installer writes a real MBR boot sector, stage 2, the ROS kernel and RealFS to the disk.");
                dirty = 0;
            }
            hlt();
            while ((ev = key_pop_event())) {
                if (ev == KM_UP) { sel = sel ? sel - 1 : 2; dirty = 1; }
                else if (ev == KM_DOWN) { sel = sel < 2 ? sel + 1 : 0; dirty = 1; }
                else if (ev == 27) { input_frame_end(); return; }
                else if (ev == '\n' || ev == KM_ENTER) { action = sel; dirty = 1; ic_flush(); }
            }
            input_frame_end();
            if (action == 2) return;
            if (action == 0) {
                struct MbrPart parts[4];
                memset(parts, 0, sizeof(parts));
                if (ata_sectors() < 2048u + INST_MIN_SECTORS) {
                    inst_screen("Install ROS (RealOS)", "This disk is too small.", "ROS needs at least 3 MB of disk space.", -1, "", "[Enter] Back", "");
                    ic_wait_enter_esc();
                    action = -1; sel = 0; dirty = 1;
                    continue;
                }
                parts[0].boot = 0x80;
                parts[0].type = INST_PART_TYPE;
                parts[0].start = 2048;
                parts[0].sectors = ata_sectors() - 2048;
                ksnprintf(line2, sizeof(line2), "Disk: %s  (%u MB, %s)", ata_model(), ata_sectors() / 2048,
                          disk_is_ahci(dsel) ? "AHCI SATA" : "IDE PIO");
                inst_screen("Install ROS (RealOS)", line2, "This erases all data on the disk. ROS creates one MBR partition (type 0x52) and installs its boot loader.",
                            0, "Ready to install", "[Enter] Install ROS (RealOS) now", "[Esc] Cancel and go back");
                if (!ic_wait_enter_esc()) { action = -1; sel = 0; dirty = 1; continue; }
                ic_flush();
                inst_done_screen(inst_do_install(parts[0].start, parts));
                action = -1; sel = 0; dirty = 1;
                continue;
            }
            if (action == 1) {
                ksnprintf(line2, sizeof(line2), "%s  (%u MB, %s)", ata_model(), ata_sectors() / 2048,
                          disk_is_ahci(dsel) ? "AHCI SATA" : "IDE PIO");
                action = -1; sel = 0; dirty = 1;
                ic_flush();
                pm_run(line2);
                ic_flush();
                continue;
            }
        }
        input_frame_end();
    }
}
