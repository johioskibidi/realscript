/* ROS (RealOS) full-screen app runner for RealScript GUI apps. */
#include "os.h"

int g_appmode;
static struct ScriptApp *g_app;
static char g_app_path[160];
static int g_app_last_draw;
static int g_app_cx, g_app_cy, g_app_cw, g_app_ch;

int desktop_running(void) { return g_desktop; }

/* Run a .rs file from the full-screen terminal. GUI apps close the terminal
   and run full screen. Text apps print to the terminal. */
int ros_run_file(const char *path) {
    u8 *src = NULL; u32 len = 0;
    char err[200];
    struct ScriptApp *a;
    int cw, ch, gui;
    if (!path || !path[0]) return 0;
    if (g_drive == 1) {
        if (!fat_read(path, &src, &len)) { term_printf("I cannot find '%s' on D:.", path); return 0; }
    } else if (!fs_read(path, &src, &len)) { term_printf("I cannot find '%s'.", path); return 0; }
    if (g_desktop) {
        app_launch("", path);
        return 1;
    }
    {
        char tt[48];
        script_title((const char *)src, tt, sizeof(tt), &cw, &ch, &gui);
        a = script_open((const char *)src, path, err, sizeof(err));
        kfree(src);
        if (!a) { term_print_col(err[0] ? err : "RealScript could not run this app.", 0xFF7B72); return 0; }
        { const char *t; int cw2, ch2, gui2; script_info(a, &t, &cw2, &ch2, &gui2); if (!cw) cw = cw2; if (!ch) ch = ch2; if (!gui) gui = gui2; if (tt[0] && streq(t, "RealScript app")) script_set_title(a, tt); }
    }
    if (cw < 200) cw = 640;
    if (ch < 150) ch = 480;
    if (cw > gfx_w) cw = gfx_w;
    if (ch > gfx_h - 24) ch = gfx_h - 24;
    g_app_cx = (gfx_w - cw) / 2; g_app_cy = 24 + (gfx_h - 24 - ch) / 2;
    g_app_cw = cw; g_app_ch = ch;
    if (gui) {
        /* full-screen app: hide the terminal until the app closes */
        g_app = a;
        g_appmode = 1;
        script_set_window(a, g_app_cx, g_app_cy, cw, ch);
        script_set_active(a, 1);
        script_start(a);
        gfx_backbuffer(); gfx_noclip();
        gfx_fill(0, 0, gfx_w, gfx_h, 0x050A12);
        gfx_present(); gfx_target_screen();
        input_frame_end();
        return 1;
    }
    /* text app: run to the end and print its output in the terminal */
    {
        int guard = 0;
        const char *out; int olen;
        script_start(a);
        while (!script_done(a) && guard++ < 200000) { script_frame(a); }
        out = script_out(a, &olen);
        if (out && olen > 0) {
            char *tmp = (char *)kmalloc((u32)olen + 1);
            if (tmp) { memcpy(tmp, out, (u32)olen); tmp[olen] = 0; term_print(tmp); kfree(tmp); }
        }
        script_close(a);
    }
    return 1;
}

static void draw_fullscreen_status(const char *title, const char *hint) {
    gfx_fill(0, 0, gfx_w, 24, 0x0A1A22);
    gfx_text(10, 4, title, 1, 0x7FE6EA);
    gfx_text(gfx_w - 10 - gfx_text_w(hint, 1), 4, hint, 1, 0x7FA3AD);
}

void ros_app_iteration(void) {
    struct ScriptApp *a = g_app;
    const char *title; int cw, ch, gui, olen;
    const char *out;
    if (!a) { g_appmode = 0; return; }
    script_set_window(a, g_app_cx, g_app_cy, g_app_cw, g_app_ch);
    script_set_active(a, 1);
    script_info(a, &title, &cw, &ch, &gui);
    gfx_backbuffer(); gfx_noclip();
    gfx_fill(0, 0, gfx_w, gfx_h, 0x050A12);
    script_frame(a);
    if (key_pressed("escape")) script_wants_exit(a);
    out = script_out(a, &olen);
    if (script_done(a) && olen > 0 && !script_exit_req(a)) {
        /* errors are shown over the app */
        int i, y = 30;
        char line[160];
        for (i = 0; i < olen && y < 200; ) {
            int n = 0;
            while (i < olen && out[i] != '\n' && n < 150) line[n++] = out[i++];
            if (i < olen && out[i] == '\n') i++;
            line[n] = 0;
            gfx_text(14, y, line, 1, 0xFF8A8A); y += 18;
        }
    }
    draw_fullscreen_status(title && title[0] ? title : "RealScript app", "Esc: close app    Ctrl+Alt+G: cursor");
    if (toast_active()) toast_draw();
    ui_hotkey_poll();
    ui_cursor_draw();
    if (key_pressed("escape")) script_wants_exit(a);
    /* Latch input before presenting so keys that arrive while the frame is
       copied to the screen are kept for the next game frame. */
    input_frame_end();
    gfx_present();
    gfx_target_screen();
    if (script_exit_req(a)) {
        script_close(a);
        g_app = NULL;
        g_appmode = 0;
        gfx_target_screen(); gfx_noclip();
        term_full_redraw();
    }
}

int script_close_app_hook(void) { return 0; }
void ros_toast_action(int a) {
    if (a == 1) {
        if (fat_mounted()) { g_drive = 1; term_print("Switched to drive D: (USB storage). Type ls to see the files."); }
        else term_print("Drive D: is not ready.");
    } else if (a == 2) {
        if (fat_mounted()) { g_drive = 1; term_exec("ls"); }
    } else if (a == 3) {
        term_exec("usb");
    }
}
