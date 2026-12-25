/* ROS desktop, window manager, boot menu and installer UI. */
#include "os.h"

extern u8 _bootimg_start[], _bootimg_end[];
extern u8 _kernel_start[], _image_end[];

struct ScriptApp *g_apps[8];
int g_app_count;

static const u32 W_BG1 = 0x0B1530, W_BG2 = 0x16294F;
static const u32 C_ACC = 0x7C5CFF, C_ACC2 = 0x4F8CFF;
static const u32 C_PANEL = 0x0F1B33, C_BORDER = 0x263A63;
static const u32 C_TEXT = 0xE8EEF9, C_DIM = 0x93A4C4, C_GREEN = 0x4ADE80;
static const u32 TASKBAR_H = 46;

/* ---------------- windows ---------------- */
enum { W_SCRIPT = 0, W_TERM = 1, W_MSG = 2, W_VIDEO = 3 };
struct Win {
    int used, kind;
    struct ScriptApp *app;
    char title[56];
    int x, y, w, h;
    char msg[1024];
    struct Video *vid;
    u32 vt0;
};
static struct Win wins[8];
static int order[8], norder;
static int active_slot = -1;
static int dragging = -1, drag_dx, drag_dy;
static int menu_open = 0;
static u32 last_frame;
static int desktop_ready = 0;

struct MenuItem { const char *label; const char *app; const char *arg; u32 color; const char *glyph; };
static const struct MenuItem menu_items[] = {
    {"Terminal", "terminal", "", 0x10B981, ">_"},
    {"Files", "files", "/home/user", 0x3B82F6, "F"},
    {"Text Editor", "editor", "", 0xF59E0B, "E"},
    {"Web Browser", "browser", "/system/web/home.html", 0x8B5CF6, "W"},
    {"Settings", "settings", "", 0x64748B, "S"},
    {"Chess", "chess", "", 0xEAB308, "C"},
    {"Pong", "pong", "", 0xEF4444, "P"},
    {"Snake", "snake", "", 0x22C55E, "S"},
    {"Tic-Tac-Toe", "tictactoe", "", 0xEC4899, "X"},
    {"Calculator", "calc", "", 0x06B6D4, "="},
    {"Guide", "browser", "/docs/guide.html", 0x14B8A6, "G"},
    {"Install ROS", "!install", "", 0xF97316, "I"},
};
#define NMENU ((int)(sizeof(menu_items) / sizeof(menu_items[0])))

static int taskbar_y(void) { return gfx_h - (int)TASKBAR_H; }
static void raise_slot(int slot) {
    int i, j = -1;
    for (i = 0; i < norder; i++) if (order[i] == slot) { j = i; break; }
    if (j < 0) return;
    for (i = j; i < norder - 1; i++) order[i] = order[i + 1];
    order[norder - 1] = slot;
}
static void add_order(int slot) {
    if (norder < 8) order[norder++] = slot;
    raise_slot(slot);
}
static void remove_order(int slot) {
    int i, j;
    for (i = 0; i < norder; i++) if (order[i] == slot) {
        for (j = i; j < norder - 1; j++) order[j] = order[j + 1];
        norder--;
        if (active_slot == slot) active_slot = norder > 0 ? order[norder - 1] : -1;
        return;
    }
}
static void close_slot(int slot) {
    if (slot < 0 || slot >= 8 || !wins[slot].used) return;
    if (wins[slot].kind == W_SCRIPT && wins[slot].app) { script_close(wins[slot].app); g_apps[slot] = NULL; }
    if (wins[slot].kind == W_VIDEO && wins[slot].vid) { video_close(wins[slot].vid); kfree(wins[slot].vid); }
    wins[slot].used = 0; wins[slot].app = NULL; wins[slot].vid = NULL;
    remove_order(slot);
}
void app_close_all(void) {
    int i;
    for (i = 0; i < 8; i++) if (wins[i].used) close_slot(i);
    active_slot = -1; norder = 0;
}
static int alloc_slot(void) {
    int i;
    for (i = 0; i < 8; i++) if (!wins[i].used) { memset(&wins[i], 0, sizeof(wins[i])); wins[i].used = 1; return i; }
    return -1;
}

static int open_msg_window(const char *title, const char *msg) {
    int slot = alloc_slot();
    if (slot < 0) return 0;
    wins[slot].kind = W_MSG;
    strncpy(wins[slot].title, title, 55);
    ksnprintf(wins[slot].msg, sizeof(wins[slot].msg), "%s", msg);
    wins[slot].w = 560; wins[slot].h = 240;
    wins[slot].x = (gfx_w - wins[slot].w) / 2 + 20 * (norder % 4);
    wins[slot].y = 90 + 24 * (norder % 4);
    add_order(slot);
    active_slot = slot;
    return slot;
}

static int open_script_with_arg(const char *app, const char *path, const char *arg) {
    u8 *src; u32 len;
    char err[200];
    struct ScriptApp *a;
    int slot;
    const char *title; int cw, ch, gui;
    (void)app;
    if (!fs_read(path, &src, &len)) {
        char b[256];
        ksnprintf(b, sizeof(b), "I cannot find the file:\n%s", path);
        open_msg_window("ROS", b);
        return 0;
    }
    a = script_open((const char *)src, path, err, sizeof(err));
    kfree(src);
    if (!a) {
        char b[420];
        ksnprintf(b, sizeof(b), "RealScript could not run this app:\n%s\n\nFile: %s", err, path);
        open_msg_window("RealScript error", b);
        return 0;
    }
    script_set_arg(a, arg ? arg : "");
    slot = alloc_slot();
    if (slot < 0) { script_close(a); open_msg_window("ROS", "Too many open windows. Close one first."); return 0; }
    script_info(a, &title, &cw, &ch, &gui);
    { int maxw = gfx_w - 80, maxh = taskbar_y() - 50; if (cw > maxw) cw = maxw; if (ch > maxh) ch = maxh; if (cw < 300) cw = 300; if (ch < 180) ch = 180; }
    wins[slot].kind = W_SCRIPT;
    wins[slot].app = a;
    g_apps[slot] = a;
    strncpy(wins[slot].title, title, 55);
    wins[slot].w = cw;
    wins[slot].h = ch + 30;
    wins[slot].x = (gfx_w - wins[slot].w) / 2 + 22 * (norder % 4) - 30;
    wins[slot].y = 60 + 24 * (norder % 4);
    if (wins[slot].x < 10) wins[slot].x = 10;
    if (wins[slot].y < 10) wins[slot].y = 10;
    if (wins[slot].x + wins[slot].w > gfx_w - 10) wins[slot].x = gfx_w - 10 - wins[slot].w;
    if (wins[slot].y + wins[slot].h > taskbar_y() - 6) wins[slot].y = taskbar_y() - 6 - wins[slot].h;
    add_order(slot);
    active_slot = slot;
    script_set_window(a, wins[slot].x + 1, wins[slot].y + 30, wins[slot].w - 2, wins[slot].h - 31);
    script_start(a);
    return slot;
}
static int open_terminal_window(void) {
    int i, slot;
    for (i = 0; i < 8; i++) if (wins[i].used && wins[i].kind == W_TERM) {
        active_slot = i; raise_slot(i); menu_open = 0; return i;
    }
    slot = alloc_slot();
    if (slot < 0) return -1;
    wins[slot].kind = W_TERM;
    strcpy(wins[slot].title, "Terminal");
    wins[slot].w = 780; wins[slot].h = 490;
    wins[slot].x = (gfx_w - wins[slot].w) / 2 + 24 * (norder % 3);
    wins[slot].y = 70 + 24 * (norder % 3);
    add_order(slot);
    active_slot = slot;
    menu_open = 0;
    key_flush_chars();
    return slot;
}
int app_open(const char *name_or_path) {
    char path[200];
    int r = app_launch(name_or_path, "");
    (void)path; (void)r;
    return 1;
}
int app_launch(const char *app, const char *arg) {
    char path[200];
    if (!g_desktop) desktop_start();
    if (!app || !*app) {
        if (!arg || !*arg) return 0;
        return open_script_with_arg("", arg, "") >= 0;
    }
    if (streq(app, "terminal")) { open_terminal_window(); return 1; }
    if (streq(app, "!install")) {
        if (fs_installed) open_msg_window("ROS", "ROS is already installed on this disk.");
        else run_installer();
        return 1;
    }
    if (streq(app, "editor")) {
        char p[160];
        ksnprintf(p, sizeof(p), "%s", (arg && arg[0]) ? arg : "untitled.txt");
        if (!fs_exists(p)) fs_write_text(p, "");
        editor_open(p);
        term_full_redraw();
        return 1;
    }
    if (streq(app, "browser")) {
        browser_open(arg ? arg : "");
        term_full_redraw();
        return 1;
    }
    if (strchr(app, '/')) ksnprintf(path, sizeof(path), "%s", app);
    else ksnprintf(path, sizeof(path), "/system/apps/%s.rs", app);
    return open_script_with_arg(app, path, arg ? arg : "") >= 0;
}

/* ---------------- video player ---------------- */
static int open_video_window(const char *path) {
    struct Video *v;
    int slot, cw, ch, maxw, maxh, i, n;
    const char *nm;
    v = (struct Video *)kmalloc(sizeof(struct Video));
    if (!v) return 0;
    if (!video_open(v, path)) {
        kfree(v);
        open_msg_window("Video", "I can not play this video.\nROS plays uncompressed AVI video (24-bit or 32-bit colour).\nMP4, WebM and other compressed videos are not supported.");
        return 0;
    }
    slot = alloc_slot();
    if (slot < 0) { video_close(v); kfree(v); open_msg_window("ROS", "Too many open windows. Close one first."); return 0; }
    cw = v->w; ch = v->h;
    maxw = gfx_w - 100; maxh = taskbar_y() - 96;
    if (maxw < 160) maxw = 160;
    if (maxh < 120) maxh = 120;
    if (cw > maxw) { ch = ch * maxw / cw; cw = maxw; }
    if (ch > maxh) { cw = cw * maxh / ch; ch = maxh; }
    nm = path;
    for (i = 0; path[i]; i++) if (path[i] == '/' || path[i] == '\\') nm = path + i + 1;
    wins[slot].kind = W_VIDEO;
    wins[slot].vid = v;
    wins[slot].vt0 = g_ticks_100;
    strncpy(wins[slot].title, nm, 55); wins[slot].title[55] = 0;
    wins[slot].w = cw + 2;
    wins[slot].h = ch + 30 + 22;
    wins[slot].x = (gfx_w - wins[slot].w) / 2 + 22 * (norder % 4) - 30;
    wins[slot].y = 60 + 24 * (norder % 4);
    if (wins[slot].x < 10) wins[slot].x = 10;
    if (wins[slot].y < 10) wins[slot].y = 10;
    if (wins[slot].x + wins[slot].w > gfx_w - 10) wins[slot].x = gfx_w - 10 - wins[slot].w;
    if (wins[slot].y + wins[slot].h > taskbar_y() - 6) wins[slot].y = taskbar_y() - 6 - wins[slot].h;
    add_order(slot);
    active_slot = slot;
    (void)n;
    return 1;
}
int video_play(const char *path) {
    if (!path || !path[0]) return 0;
    if (!g_desktop) desktop_start();
    return open_video_window(path);
}

/* ---------------- desktop drawing helpers ---------------- */
static const u16 cursor_bits[16] = {
    0x8000, 0xC000, 0xE000, 0xF000, 0xF800, 0xFC00, 0xFE00, 0xFF00,
    0xFF80, 0xFFC0, 0xFE00, 0xEC00, 0x8E00, 0x0700, 0x0300, 0x0100
};
static void draw_cursor_big(void) {
    int x = mouse_x(), y = mouse_y(), r, c;
    gfx_noclip();
    for (r = 0; r < 16; r++) for (c = 0; c < 16; c++) if (cursor_bits[r] & (0x8000 >> c)) {
        gfx_fill(x + c - 1, y + r, 3, 1, 0x000000);
        gfx_fill(x + c, y + r - 1, 1, 3, 0x000000);
    }
    for (r = 0; r < 16; r++) for (c = 0; c < 16; c++) if (cursor_bits[r] & (0x8000 >> c)) gfx_px(x + c, y + r, 0xFFFFFF);
}
static void draw_wallpaper(void) {
    gfx_noclip();
    gfx_grad_v(0, 0, gfx_w, gfx_h, W_BG1, W_BG2);
    gfx_circle_fill(gfx_w - 170, 130, 210, 0x12254A);
    gfx_circle_fill(110, gfx_h - 240, 150, 0x10203F);
    gfx_circle_fill(gfx_w - 40, gfx_h - 300, 90, 0x162B55);
    gfx_text(gfx_w - 470, gfx_h - 220, "ROS (RealOS)", 4, 0x1B335F);
    gfx_text(36, 30, "ROS (RealOS) 1.0.0", 2, 0x9FB4DE);
    gfx_text(36, 72, "Type help in Terminal.  Open apps from the ROS menu.", 1, 0x6F86B4);
}
static void draw_console_text(const char *text, int x, int y, int w, int h, u32 col) {
    int cy = y + 12, cols = (w - 28) / 8, i = 0;
    gfx_setclip(x + 2, y + 2, w - 4, h - 4);
    while (text && *text && cy < y + h - 18) {
        char line[240];
        int n = 0, last_sp = -1;
        while (*text && *text != '\n' && n < cols && n < 230) {
            line[n++] = *text;
            if (*text == ' ') last_sp = n;
            text++;
        }
        if (*text && *text != '\n' && n >= cols && last_sp > cols / 2) { text -= (n - last_sp); n = last_sp; }
        line[n] = 0;
        if (*text == '\n') text++;
        gfx_text_clip(x + 14, cy, line, 1, col, cols);
        cy += 19;
        i++;
    }
}
static void draw_window_frame(struct Win *w, int active) {
    u32 tb = active ? 0x1D315A : 0x152445;
    gfx_shadow(w->x, w->y, w->w, w->h);
    /* title bar with rounded top */
    gfx_round(w->x, w->y, w->w, 30, 9, tb);
    gfx_rect(w->x, w->y + 15, w->w, 16, tb);
    /* body */
    gfx_fill(w->x, w->y + 30, w->w, w->h - 30, 0x0B1120);
    /* icon dot */
    gfx_circle_fill(w->x + 16, w->y + 15, 5, active ? 0x67E8F9 : 0x4A5F88);
    gfx_text_clip(w->x + 30, w->y + 7, w->title, 1, active ? C_TEXT : 0xAFC0E0, (w->w - 80) / 8);
    /* close button */
    {
        int bx = w->x + w->w - 26, by = w->y + 7;
        gfx_round(bx, by, 18, 16, 5, active ? 0xE05260 : 0x39496B);
        gfx_text(bx + 5, by, "x", 1, 0xFFFFFF);
    }
    gfx_rect(w->x, w->y, 1, w->h, C_BORDER);
    gfx_rect(w->x + w->w - 1, w->y, 1, w->h, C_BORDER);
    gfx_rect(w->x, w->y + w->h - 1, w->w, 1, C_BORDER);
    if (active) {
        gfx_hline(w->x + 20, w->y, w->w - 40, 0x67E8F9);
    }
}
static void draw_progress(int x, int y, int w, int pct, const char *label) {
    gfx_round(x, y, w, 20, 10, 0x1B2B4A);
    if (pct > 0) gfx_round(x, y, w * pct / 100 > 20 ? w * pct / 100 : 20, 20, 10, C_ACC);
    gfx_text(x, y + 30, label, 1, C_DIM);
}
static void menu_rect(int i, int *rx, int *ry, int *rw, int *rh) {
    int mx = 10, my = taskbar_y() - 14 - 424;
    *rx = mx + 14 + (i % 2) * 218;
    *ry = my + 76 + (i / 2) * 54;
    *rw = 208; *rh = 46;
}
static void draw_start_menu(void) {
    int mx = 10, my = taskbar_y() - 14 - 424, mw = 450, mh = 424, i;
    if (!menu_open) return;
    gfx_shadow(mx, my, mw, mh);
    gfx_round(mx, my, mw, mh, 14, C_PANEL);
    gfx_round_line(mx, my, mw, mh, 14, C_BORDER);
    gfx_circle_fill(mx + 34, my + 36, 16, C_ACC);
    gfx_text(mx + 29, my + 28, "R", 1, 0xFFFFFF);
    gfx_text(mx + 60, my + 20, "ROS", 2, C_TEXT);
    gfx_text(mx + 60, my + 54, "Apps, games and settings", 1, C_DIM);
    for (i = 0; i < NMENU; i++) {
        int rx, ry, rw, rh, hov;
        menu_rect(i, &rx, &ry, &rw, &rh);
        if (streq(menu_items[i].app, "!install") && fs_installed) continue;
        hov = mouse_x() >= rx && mouse_x() < rx + rw && mouse_y() >= ry && mouse_y() < ry + rh;
        gfx_round(rx, ry, rw, rh, 9, hov ? 0x1E3157 : 0x162543);
        gfx_round(rx + 8, ry + 8, 30, 30, 8, menu_items[i].color);
        gfx_text(rx + 15, ry + 15, menu_items[i].glyph, 1, 0xFFFFFF);
        gfx_text(rx + 48, ry + 15, menu_items[i].label, 1, hov ? 0xFFFFFF : C_TEXT);
    }
}
static void draw_taskbar(void) {
    int ty = taskbar_y(), i;
    char buf[80];
    int y, mo, d, hh, mm, ss;
    gfx_fill(0, ty, gfx_w, (int)TASKBAR_H, 0x0D1830);
    gfx_hline(0, ty, gfx_w, C_BORDER);
    /* start button */
    gfx_round(10, ty + 7, 104, 32, 9, C_ACC);
    gfx_circle_fill(28, ty + 23, 8, 0xFFFFFF);
    gfx_circle_fill(28, ty + 23, 4, C_ACC);
    gfx_text(44, ty + 15, "ROS", 1, 0xFFFFFF);
    /* window buttons */
    {
        int bx = 126;
        for (i = 0; i < norder; i++) {
            struct Win *w = &wins[order[i]];
            int bw = 150;
            if (bx + bw > gfx_w - 250) break;
            gfx_round(bx, ty + 8, bw, 30, 8, order[i] == active_slot ? 0x24385F : 0x152340);
            gfx_text_clip(bx + 10, ty + 15, w->title, 1, order[i] == active_slot ? 0xFFFFFF : 0xB8C7E6, 16);
            bx += bw + 6;
        }
    }
    /* right status */
    rtc_parts(&y, &mo, &d, &hh, &mm, &ss);
    ksnprintf(buf, sizeof(buf), "%02d:%02d", hh, mm);
    gfx_text(gfx_w - 58, ty + 15, buf, 1, C_TEXT);
    {
        char sb[80];
        int cur = wifi_current_idx();
        ksnprintf(sb, sizeof(sb), "Wi-Fi: %s", wifi_enabled() ? (cur >= 0 ? wifi_ssid_at(cur) : "on") : "off");
        gfx_text(gfx_w - 290, ty + 15, sb, 1, wifi_enabled() ? C_GREEN : C_DIM);
        ksnprintf(sb, sizeof(sb), "BT: %s", bt_enabled() ? "on" : "off");
        gfx_text(gfx_w - 118, ty + 15, sb, 1, bt_enabled() ? 0x67E8F9 : C_DIM);
    }
}
static void draw_empty_start_button_hint(void) { (void)0; }

/* ---------------- frame ---------------- */
static void handle_click(void) {
    int mx = mouse_x(), my = mouse_y();
    int ty = taskbar_y(), i;
    if (my >= ty) {
        if (mx >= 10 && mx < 114 && my >= ty + 7 && my < ty + 39) { menu_open = !menu_open; return; }
        {
            int bx = 126;
            for (i = 0; i < norder; i++) {
                int bw = 150;
                if (bx + bw > gfx_w - 250) break;
                if (mx >= bx && mx < bx + bw && my >= ty + 8 && my < ty + 38) {
                    active_slot = order[i]; raise_slot(order[i]); menu_open = 0;
                    key_flush_chars();
                    return;
                }
                bx += bw + 6;
            }
        }
        return;
    }
    if (menu_open) {
        int my0 = ty - 14 - 424;
        if (mx >= 10 && mx < 460 && my >= my0 && my < my0 + 424) {
            for (i = 0; i < NMENU; i++) {
                int rx, ry, rw, rh;
                menu_rect(i, &rx, &ry, &rw, &rh);
                if (mx >= rx && mx < rx + rw && my >= ry && my < ry + rh) {
                    menu_open = 0;
                    if (streq(menu_items[i].app, "!install") && fs_installed) return;
                    {
                        const char *app = menu_items[i].app;
                        char argbuf[64];
                        strncpy(argbuf, menu_items[i].arg, 63); argbuf[63] = 0;
                        if (streq(app, "!install")) run_installer();
                        else app_launch(app, argbuf);
                    }
                    return;
                }
            }
            return;
        }
        menu_open = 0;
    }
    for (i = norder - 1; i >= 0; i--) {
        int s = order[i];
        struct Win *w = &wins[s];
        if (mx < w->x || mx >= w->x + w->w || my < w->y || my >= w->y + w->h) continue;
        active_slot = s;
        raise_slot(s);
        key_flush_chars();
        if (mx >= w->x + w->w - 26 && mx < w->x + w->w - 8 && my >= w->y + 7 && my < w->y + 23) {
            close_slot(s);
            return;
        }
        if (my < w->y + 30) {
            dragging = s; drag_dx = mx - w->x; drag_dy = my - w->y;
        }
        return;
    }
    active_slot = -1;
}

void desktop_iteration(void) {
    u32 now;
    if (!g_desktop) return;
    now = g_ticks_100;
    if (desktop_ready && now - last_frame < 3) return;
    last_frame = now;
    desktop_ready = 1;
    gfx_backbuffer();
    draw_wallpaper();
    /* drag */
    if (dragging >= 0) {
        struct Win *w = &wins[dragging];
        if (!w->used) dragging = -1;
        else if (!mouse_down(0)) dragging = -1;
        else {
            w->x = mouse_x() - drag_dx; w->y = mouse_y() - drag_dy;
            if (w->x < 0) w->x = 0;
            if (w->y < 0) w->y = 0;
            if (w->x + w->w > gfx_w) w->x = gfx_w - w->w;
            if (w->y + w->h > taskbar_y()) w->y = taskbar_y() - w->h;
        }
    }
    if (mouse_clicked(0)) {
        if (toast_active() && toast_click(mouse_x(), mouse_y()) != 0) { /* handled */ }
        else handle_click();
    }
    toast_tick();
    if (key_pressed("escape") && menu_open) menu_open = 0;
    /* keyboard events for the active terminal */
    if (active_slot >= 0 && wins[active_slot].used && wins[active_slot].kind == W_TERM) {
        int ev;
        while ((ev = key_pop_event())) term_key(ev);
    } else if (active_slot < 0 || wins[active_slot].kind != W_SCRIPT) {
        key_flush_chars();
    }
    /* draw windows bottom to top */
    {
        int i;
        for (i = 0; i < norder; i++) {
            int s = order[i], isact = (s == active_slot);
            struct Win *w = &wins[s];
            if (!w->used) continue;
            draw_window_frame(w, isact);
            if (w->kind == W_TERM) {
                gfx_setclip(w->x + 1, w->y + 30, w->w - 2, w->h - 31);
                term_draw(TERM_WINDOW, w->x + 1, w->y + 30, w->w - 2, w->h - 31, isact);
                gfx_noclip();
            } else if (w->kind == W_MSG) {
                int oy = w->y + 30;
                gfx_circle_fill(w->x + 34, oy + 34, 12, 0x7C5CFF);
                gfx_text(w->x + 30, oy + 27, "i", 1, 0xFFFFFF);
                gfx_text(w->x + 56, oy + 26, "ROS", 1, C_DIM);
                draw_console_text(w->msg, w->x, oy + 44, w->w, w->h - 74, C_TEXT);
                gfx_setclip(w->x + 8, w->y + w->h - 38, w->w - 16, 28);
                gfx_round(w->x + w->w - 108, w->y + w->h - 38, 92, 26, 8, 0x27395F);
                gfx_text(w->x + w->w - 92, w->y + w->h - 31, "Close  (x)", 1, C_TEXT);
                gfx_noclip();
            } else if (w->kind == W_VIDEO && w->vid) {
                struct Video *v = w->vid;
                int cw = w->w - 2, ch = w->h - 30 - 22, idx;
                u32 el = (now - w->vt0) * 10u;
                u32 fi = v->us_per_frame ? (el * 1000u) / v->us_per_frame : 0;
                idx = fi >= (u32)v->nframes ? v->nframes - 1 : (int)fi;
                gfx_fill(w->x + 1, w->y + 30, cw, ch, 0x000000);
                gfx_setclip(w->x + 1, w->y + 30, cw, ch);
                gfx_blit_bgr(w->x + 1, w->y + 30, cw, ch, v->data + v->fr[idx].off, v->w, v->h, v->stride, v->bits / 8, v->topdown);
                gfx_noclip();
                {
                    char sb[120];
                    int fps10 = v->us_per_frame ? (int)(10000000u / v->us_per_frame) : 250;
                    ksnprintf(sb, sizeof(sb), "Frame %d / %d   %d.%d fps", idx + 1, v->nframes, fps10 / 10, fps10 % 10);
                    gfx_text(w->x + 10, w->y + w->h - 19, sb, 1, C_DIM);
                }
            } else if (w->kind == W_SCRIPT && w->app) {
                struct ScriptApp *a = w->app;
                const char *title; int cw, ch, gui, olen;
                const char *out;
                script_info(a, &title, &cw, &ch, &gui);
                script_set_window(a, w->x + 1, w->y + 30, w->w - 2, w->h - 31);
                script_set_active(a, isact);
                if (gui) script_frame(a);
                out = script_out(a, &olen);
                if (!gui) {
                    gfx_fill(w->x + 1, w->y + 30, w->w - 2, w->h - 31, 0x0B1120);
                    draw_console_text(olen ? out : "This script printed nothing. Add: say \"Hello!\"", w->x, w->y + 30, w->w, w->h - 60, C_TEXT);
                    gfx_setclip(w->x + 8, w->y + w->h - 38, w->w - 16, 28);
                    gfx_text(w->x + 16, w->y + w->h - 28, "Script finished. Close this window with x.", 1, C_DIM);
                    gfx_noclip();
                } else if (script_done(a) && olen > 0 && !script_exit_req(a)) {
                    /* errors (or last messages) are shown over the app */
                    draw_console_text(out, w->x, w->y + 34, w->w, w->h - 70, 0xFF8A8A);
                }
                if (script_done(a) && script_exit_req(a)) close_slot(s);
            }
        }
    }
    draw_taskbar();
    draw_start_menu();
    if (toast_active()) toast_draw();
    draw_cursor_big();
    gfx_noclip();
    gfx_present();
    gfx_target_screen();
    input_frame_end();
    /* apps that closed themselves are removed above; if all closed, desktop stays */
}

void desktop_start(void) {
    if (g_desktop) return;
    g_desktop = 1;
    desktop_ready = 0;
    menu_open = 0; active_slot = -1; dragging = -1; norder = 0;
    memset(wins, 0, sizeof(wins));
    memset(g_apps, 0, sizeof(g_apps));
    gfx_backbuffer();
    desktop_iteration();
    desktop_ready = 1;
}

/* ---------------- boot splash ---------------- */
void boot_splash(void) {
    u32 end = g_ticks_100 + 60;
    gfx_target_screen(); gfx_noclip();
    gfx_grad_v(0, 0, gfx_w, gfx_h, 0x06121A, 0x0A2028);
    gfx_text(gfx_w / 2 - 180, gfx_h / 2 - 40, "ROS (RealOS) v" ROS_VERSION, 3, 0x7FE6EA);
    gfx_text(gfx_w / 2 - 150, gfx_h / 2 + 30, "Starting ROS (RealOS) ...", 1, 0x9FC2C8);
    while ((i32)(g_ticks_100 - end) < 0) hlt();
}

/* ---------------- boot menu (ROS boot manager) ---------------- */
static const u8 logo_R[7] = { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 };
static const u8 logo_O[7] = { 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E };
static const u8 logo_S[7] = { 0x1E, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E };
static void draw_ros_logo(int x0, int y0) {
    const u8 *letters[3]; int l, r, c, cell = 14, gap = 4;
    letters[0] = logo_R; letters[1] = logo_O; letters[2] = logo_S;
    for (l = 0; l < 3; l++) for (r = 0; r < 7; r++) for (c = 0; c < 5; c++) {
        if (letters[l][r] & (0x10 >> c)) {
            int x = x0 + (l * 5 + c) * (cell + gap), y = y0 + r * (cell + gap);
            gfx_fill(x, y, cell, cell, 0x8FEDF0);
            gfx_fill(x + 2, y + 2, cell - 4, cell - 4, 0xB9F6F8);
        }
    }
}
static void draw_boot_menu(int sel, int secs) {
    int i, x, y, bx = 120, bw;
    u32 cyan = 0x8FEDF0, white = 0xE6F4F6, dim = 0x9FC2C8, amber = 0xF2CF6B, panel = 0x081820;
    static const char *names[2] = {
        "ROS (RealOS) v" ROS_VERSION " LiveCD (Quantum-Neural Runtime Environment)",
        "ROS (RealOS) v" ROS_VERSION " Installer (Deploy Core OS to Local Storage)"
    };
    static const char *subs[2] = {
        "[ Run full Live environment directly from media with RealScript & network telemetry ]",
        "[ Launch guided installation utility to install ROS (RealOS) onto your local storage node ]"
    };
    char line[220];
    gfx_target_screen(); gfx_noclip();
    gfx_fill(0, 0, gfx_w, gfx_h, 0x06121A);
    for (x = 0; x < gfx_w; x += 24) gfx_fill(x, 0, 1, gfx_h, (x % 96 == 0) ? 0x123239 : 0x0C242A);
    for (y = 0; y < gfx_h; y += 24) gfx_fill(0, y, gfx_w, 1, (y % 96 == 0) ? 0x123239 : 0x0C242A);
    draw_ros_logo(56, 36);
    ksnprintf(line, sizeof(line), "ROS (RealOS) // BOOT MANAGER v%s", ROS_VERSION);
    gfx_text(350, 26, line, 2, cyan);
    gfx_text(350, 64, "REALITY OPERATING SYSTEM // x86 BOOT MANAGER", 1, white);
    gfx_text(350, 86, "LIVE ENVIRONMENT & INSTALLATION MANAGER", 1, white);
    gfx_text(350, 108, "BUILD: " ROS_BUILD " // ARCH: X86-32 BIOS", 1, white);
    gfx_text(350, 130, "MEDIA: ROS_LIVECD_USB // UUID: ROS-1.0.0-2026-12-25-LIVE", 1, white);
    gfx_text(350, 152, "[ SECURE BOOT: ACTIVE ] [ NEURAL KERNEL: COMPATIBLE ]", 1, amber);
    gfx_fill(18, 196, gfx_w - 36, 2, 0x2A6A72);
    {
        u32 used = 0, total = 0; char hw[220];
        heap_stats(&used, &total);
        ksnprintf(hw, sizeof(hw), "[ DETECTED HARDWARE: X86-32 CPU | %u MB RAM | E1000 NETWORK CARD | ATA: %s ]",
                  total / (1024 * 1024), ata_present() ? ata_model() : "NONE");
        gfx_text_limit(28, 212, hw, 1, white, gfx_w - 28);
    }
    gfx_text(28, 236, "[ BOOT SOURCE: ROS (RealOS) LiveCD / Installer Medium - ISO-9660 v" ROS_VERSION " ]", 1, white);
    gfx_fill(18, 264, gfx_w - 36, 1, 0x1E4A52);
    bw = gfx_w - 240;
    if (bw > 800) bw = 800;
    gfx_fill(bx, 292, bw, 282, panel);
    gfx_fill(bx, 292, bw, 2, cyan); gfx_fill(bx, 292 + 280, bw, 2, cyan);
    gfx_fill(bx, 292, 2, 282, cyan); gfx_fill(bx + bw - 2, 292, 2, 282, cyan);
    gfx_fill(bx + 2, 294, bw - 4, 42, 0x0E2E36);
    ksnprintf(line, sizeof(line), "  ROS (RealOS) v%s - BOOT MENU SELECTION", ROS_VERSION);
    gfx_text(bx + 22, 307, line, 1, cyan);
    gfx_fill(bx + 16, 338, bw - 32, 1, 0x1E4A52);
    for (i = 0; i < 2; i++) {
        int iy = 356 + i * 100;
        int on = (sel == i);
        if (on) {
            gfx_fill(bx + 10, iy - 6, bw - 20, 88, 0x0E343C);
            gfx_fill(bx + 10, iy - 6, bw - 20, 2, cyan);
            gfx_fill(bx + 10, iy + 80, bw - 20, 2, cyan);
            gfx_fill(bx + 10, iy - 6, 2, 88, cyan);
            gfx_fill(bx + bw - 12, iy - 6, 2, 88, cyan);
            gfx_text(bx + 22, iy + 12, ">", 1, cyan);
        }
        gfx_text_limit(bx + 44, iy + 12, names[i], 1, on ? white : 0xC9DDE0, bx + bw - 24);
        gfx_text_limit(bx + 44, iy + 44, subs[i], 1, on ? 0xB9D6DB : dim, bx + bw - 24);
    }
    gfx_text(44, 606, "Use UP and DOWN arrow keys to select between LiveCD and Installer. Press ENTER to boot.", 1, white);
    gfx_text(44, 632, "Press 'e' to edit kernel boot parameters before booting, 'c' for command line.", 1, 0xB9D6DB);
    ksnprintf(line, sizeof(line), "[ Booting selected option automatically in %02d seconds... ]", secs);
    gfx_text(44, 684, line, 1, white);
    gfx_text(44, 716, "[ Kernel parameters: boot=livecd quiet splash ros_core=1.0.0 node_mode=interactive net_auto=dhcp ]", 1, 0xB9D6DB);
    if (toast_active()) toast_draw();
}
int boot_menu(void) {
    int sel = 0, i, last_draw = -1, last_secs = -1;
    u32 start = g_ticks_100;
    for (;;) {
        int secs = 5 - (int)((g_ticks_100 - start) / 100);
        int bx = 120, bw = gfx_w - 240;
        if (bw > 800) bw = 800;
        if (secs < 0) secs = 0;
        if (key_pressed("up") || key_pressed("down")) {
            if (key_pressed("up")) sel = sel ? sel - 1 : 1;
            if (key_pressed("down")) sel = sel ? 0 : 1;
            start = g_ticks_100;
        }
        if (mouse_clicked(0)) {
            for (i = 0; i < 2; i++) {
                int y = 350 + i * 100;
                if (mouse_x() >= bx + 10 && mouse_x() < bx + bw - 10 && mouse_y() >= y && mouse_y() < y + 88) {
                    input_frame_end();
                    return i;
                }
            }
        }
        if (key_pressed("enter")) { input_frame_end(); return sel; }
        if (sel != last_draw || secs != last_secs) {
            draw_boot_menu(sel, secs);
            last_draw = sel; last_secs = secs;
        }
        if (secs == 0) { input_frame_end(); return sel; }
        input_frame_end();
        hlt();
    }
}

/* ---------------- installer ---------------- */
static void inst_screen(const char *title, const char *line1, const char *line2, int pct, const char *bar, const char *hint1, const char *hint2) {
    gfx_target_screen(); gfx_noclip();
    gfx_grad_v(0, 0, gfx_w, gfx_h, 0x081226, 0x162A52);
    gfx_circle_fill(gfx_w - 150, 110, 190, 0x11254A);
    gfx_round((gfx_w - 720) / 2, 150, 720, 440, 16, 0x101D38);
    gfx_round_line((gfx_w - 720) / 2, 150, 720, 440, 16, C_BORDER);
    gfx_circle_fill((gfx_w - 720) / 2 + 44, 194, 18, 0xF97316);
    gfx_text((gfx_w - 720) / 2 + 38, 186, "I", 1, 0xFFFFFF);
    gfx_text((gfx_w - 720) / 2 + 76, 180, title, 2, 0xF4F7FF);
    gfx_text((gfx_w - 720) / 2 + 40, 240, line1, 1, 0xC9D6EE);
    gfx_text((gfx_w - 720) / 2 + 40, 264, line2, 1, 0x9FB4DE);
    if (pct >= 0) draw_progress((gfx_w - 720) / 2 + 40, 310, 640, pct, bar ? bar : "");
    if (hint1) gfx_text((gfx_w - 720) / 2 + 40, 520, hint1, 1, 0x67E8F9);
    if (hint2) gfx_text((gfx_w - 720) / 2 + 40, 544, hint2, 1, 0x8AA0C8);
}
void run_installer(void) {
    int have = ata_present();
    char l1[160], l2[160];
    if (!have) {
        inst_screen("Install ROS (RealOS)", "No hard disk was found on the primary IDE channel.", "Add a hard disk to the virtual machine or computer, then try again.", -1, "", "[Esc] Back", "The live CD still works without a hard disk.");
        for (;;) { if (key_pressed("escape") || key_pressed("enter")) break; input_frame_end(); hlt(); }
        input_frame_end();
        return;
    }
    ksnprintf(l1, sizeof(l1), "Disk: %s  (%u MB)", ata_model(), ata_sectors() / 2048);
    ksnprintf(l2, sizeof(l2), "ROS writes its own boot loader and kernel. This erases all data on the disk.");
    inst_screen("Install ROS (RealOS)", l1, l2, 0, "Ready to install", "[Enter] Install ROS (RealOS) now", "[Esc] Cancel and go back");
    for (;;) {
        if (key_pressed("escape")) { input_frame_end(); return; }
        if (key_pressed("enter")) break;
        input_frame_end(); hlt();
    }
    input_frame_end();
    {
        u32 klen = (u32)(_image_end - _kernel_start);
        u32 ks = (klen + 511) / 512;
        int ok = 1;
        inst_screen("Installing ROS", "Writing the boot loader ...", "Do not turn off the computer.", 15, "Boot loader -> disk sector 0", "", "");
        if (!ata_write(0, _bootimg_start, 17)) ok = 0;
        inst_screen("Installing ROS", "Writing the ROS kernel ...", "Do not turn off the computer.", 45, "Kernel -> disk sector 32", "", "");
        if (ok && !ata_write(32, _kernel_start, ks)) ok = 0;
        inst_screen("Installing ROS", "Writing RealScript apps and settings ...", "Do not turn off the computer.", 75, "RealFS -> disk sector 1024", "", "");
        if (ok && !fs_write_disk()) ok = 0;
        inst_screen("Installing ROS", "Checking the installed system ...", "Almost done.", 92, "Reading back the boot loader", "", "");
        if (ok) {
            u8 check[512];
            if (!ata_read(0, check, 1) || memcmp(check, _bootimg_start, 512) != 0) ok = 0;
        }
        ata_flush();
        if (!ok) {
            inst_screen("Install ROS (RealOS)", "The install did not finish.", "The disk could not be written. The live CD still works.", -1, "", "[Enter] Back", "");
            for (;;) { if (key_pressed("enter") || key_pressed("escape")) break; input_frame_end(); hlt(); }
            input_frame_end();
            return;
        }
        inst_screen("ROS (RealOS) is installed", "ROS (RealOS) is now on the hard disk together with its boot loader.", "Restart the computer and remove the CD to start ROS from the disk.", -1, "", "[R] Restart now        [Enter] Continue with the live CD", "Startdesktopauto in the terminal makes the desktop start on boot.");
        for (;;) {
            if (key_pressed("r")) { input_frame_end(); reboot_machine(); return; }
            if (key_pressed("enter") || key_pressed("escape")) break;
            input_frame_end(); hlt();
        }
        input_frame_end();
    }
}
