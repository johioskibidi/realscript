/* ROS (RealOS) hardware event notification box (bottom right). */
#include "os.h"

static int t_active;
static char t_drive[8] = "D:";
static char t_name[40];
static char t_label[40];
static u32 t_mb;
static int t_ftype;
static int t_files;
static u32 t_until;
static int box_x, box_y, box_w, box_h;

void toast_dismiss(void) { t_active = 0; }
int toast_active(void) { return t_active; }

void toast_usb(const char *drive, const char *name, const char *label, u32 mb, int ftype, int files) {
    ksnprintf(t_drive, sizeof(t_drive), "%s", drive ? drive : "D:");
    ksnprintf(t_name, sizeof(t_name), "%s", name && name[0] ? name : "USB STORAGE");
    ksnprintf(t_label, sizeof(t_label), "%s", label && label[0] ? label : "NO NAME");
    t_mb = mb; t_ftype = ftype; t_files = files;
    t_until = g_ticks_100 + 2500;        /* 25 seconds */
    t_active = 1;
}
void toast_tick(void) {
    if (t_active && (i32)(g_ticks_100 - t_until) > 0) t_active = 0;
}

/* Little USB plug icon. */
static void draw_usb_icon(int x, int y) {
    u32 c = 0x7FE6EA;
    gfx_fill(x + 12, y, 8, 7, c);          /* connector */
    gfx_fill(x + 15, y - 4, 2, 4, c); gfx_fill(x + 18, y - 4, 2, 4, c);
    gfx_round(x + 7, y + 7, 18, 22, 4, c);
    gfx_fill(x + 15, y + 12, 2, 12, 0x07131A);
    gfx_fill(x + 11, y + 21, 10, 2, 0x07131A);
}
static void draw_box(void) {
    int x, y, w = 680, h = 372;
    u32 cyan = 0x7FE6EA, green = 0x5BE38A, white = 0xE6F4F6, dim = 0x9FC2C8, amber = 0xF2CF6B, red = 0xFF7B72;
    char buf[160];
    int ty, i;
    if (w > gfx_w - 20) w = gfx_w - 20;
    if (h > gfx_h - 20) h = gfx_h - 20;
    x = gfx_w - w - 22;
    y = gfx_h - h - 22;
    box_x = x; box_y = y; box_w = w; box_h = h;
    gfx_noclip();
    /* shadow and panel */
    gfx_fill(x + 6, y + 8, w, h, 0x03090D);
    gfx_fill(x, y, w, h, 0x081820);
    /* outer frame with bright corner accents */
    gfx_fill(x, y, w, 2, cyan); gfx_fill(x, y + h - 2, w, 2, cyan);
    gfx_fill(x, y, 2, h, cyan); gfx_fill(x + w - 2, y, 2, h, cyan);
    gfx_fill(x, y, 42, 6, green); gfx_fill(x + w - 42, y + h - 6, 42, 6, green);
    gfx_fill(x, y, 6, 42, green); gfx_fill(x + w - 6, y + h - 42, 6, 42, green);
    gfx_fill(x + 8, y + 8, w - 16, h - 16, 0x061219);
    gfx_fill(x + 8, y + 50, w - 16, 1, 0x1E4A52);
    gfx_fill(x + 8, y + h - 62, w - 16, 1, 0x1E4A52);
    /* header */
    ksnprintf(buf, sizeof(buf), "[ %s // SYSTEM HARDWARE EVENT ]", ROS_NAME);
    gfx_text(x + 26, y + 20, buf, 1, cyan);
    gfx_text(x + w - 62, y + 20, "[X]", 1, red);
    /* usb icon and headline */
    draw_usb_icon(x + 30, y + 74);
    ksnprintf(buf, sizeof(buf), "[!] USB DRIVE DETECTED");
    gfx_text(x + 76, y + 78, buf, 1, amber);
    {
        int ly = y + 112, lx = x + 70, vx = x + 220;
        struct { const char *k; char v[120]; } rows[6];
        ksnprintf(rows[0].v, 120, "%s [ /dev/sdb1 // node_usb_d: ]", t_drive);
        ksnprintf(rows[1].v, 120, "\"%s\"", t_name);
        ksnprintf(rows[2].v, 120, "%s (%s)", t_label, t_drive);
        if (t_mb >= 1024) ksnprintf(rows[3].v, 120, "%u.%u GB // Quantum-Encrypted FAT%d", t_mb / 1024, (t_mb % 1024) * 10 / 1024, t_ftype);
        else ksnprintf(rows[3].v, 120, "%u MB // Quantum-Encrypted FAT%d", t_mb, t_ftype);
        strcpy(rows[4].v, "CONNECTED & MOUNTED SUCCESSFULLY");
        strcpy(rows[5].v, "12.0 Mb/s [USB Full-Speed Link]");
        rows[0].k = "Device ID:"; rows[1].k = "Drive Name:"; rows[2].k = "Volume Label:";
        rows[3].k = "Storage:"; rows[4].k = "Status:"; rows[5].k = "Throughput:";
        for (i = 0; i < 6; i++) {
            gfx_text(lx, ly + i * 22, rows[i].k, 1, dim);
            gfx_text(vx, ly + i * 22, rows[i].v, 1, white);
        }
        /* auto-index line */
        ksnprintf(buf, sizeof(buf), "[!] Node auto-indexed: %d files ready to access", t_files);
        gfx_text(lx, ly + 6 * 22 + 8, buf, 1, amber);
    }
    /* buttons */
    ty = y + h - 44;
    {
        int bx = x + 24;
        const char *labels[4] = { "[ OPEN SHELL ]", "[ BROWSE ]", "[ DIAGNOSTICS ]", "[ DISMISS ]" };
        int widths[4] = { 158, 116, 160, 110 };
        for (i = 0; i < 4; i++) {
            if (i == 0) {
                gfx_fill(bx, ty - 4, widths[i], 24, 0x12433A);
                gfx_fill(bx, ty - 4, widths[i], 1, green);
                gfx_fill(bx, ty + 19, widths[i], 1, green);
                gfx_fill(bx, ty - 4, 1, 24, green);
                gfx_fill(bx + widths[i] - 1, ty - 4, 1, 24, green);
                gfx_text(bx + 8, ty, labels[i], 1, green);
            } else gfx_text(bx + 6, ty, labels[i], 1, dim);
            bx += widths[i] + 8;
        }
    }
}
void toast_draw(void) {
    if (!t_active) return;
    draw_box();
}
int toast_click(int mx, int my) {
    int ty, bx = 0, i;
    int widths[4] = { 158, 116, 160, 110 };
    if (!t_active) return 0;
    if (mx >= box_x + box_w - 62 && mx < box_x + box_w - 26 && my >= box_y + 12 && my < box_y + 44) { t_active = 0; return 4; }
    ty = box_y + box_h - 44;
    if (my < ty - 4 || my >= ty + 20) return 0;
    bx = box_x + 24;
    for (i = 0; i < 4; i++) {
        if (mx >= bx && mx < bx + widths[i]) {
            if (i == 0) { t_active = 0; return 1; }
            if (i == 1) { t_active = 0; return 2; }
            if (i == 2) { t_active = 0; return 3; }
            t_active = 0; return 4;
        }
        bx += widths[i] + 8;
    }
    return 0;
}
