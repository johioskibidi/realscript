/* ROS (RealOS) full-screen text editor. */
#include "os.h"

#define ED_MAX 32768
static char ebuf[ED_MAX + 1];
static int elen, epos, escroll;
static char epath[120];

static void ed_save(void) {
    ebuf[elen] = 0;
    fs_write(epath, ebuf, (u32)elen, 0);
}
static int ed_line_len(int start, int cols) {
    int n = 0;
    while (start + n < elen && ebuf[start + n] != '\n' && n < cols) n++;
    return n;
}
static void ed_draw(void) {
    int cols = (gfx_w - 32) / 8;
    int rows = (gfx_h - 96) / 20;
    int i, row = 0, line_start, cur_line = 0, first;
    char head[200], foot[200];
    gfx_backbuffer(); gfx_noclip();
    gfx_fill(0, 0, gfx_w, gfx_h, 0x07131A);
    gfx_fill(0, 0, gfx_w, 30, 0x0A1A22);
    gfx_fill(0, 30, gfx_w, 1, 0x1B3A44);
    ksnprintf(head, sizeof(head), "ROS (RealOS) // TEXT EDITOR   %s", epath);
    gfx_text(12, 7, head, 1, 0x7FE6EA);
    ksnprintf(foot, sizeof(foot), "%d bytes", elen);
    gfx_text(gfx_w - 12 - gfx_text_w(foot, 1), 7, foot, 1, 0x7FA3AD);
    /* find cursor line */
    line_start = 0; row = 0;
    for (i = 0; i < epos && i < elen; ) {
        int l = ed_line_len(i, cols);
        if (i + l >= epos && (i + l == epos || ebuf[i + l] == '\n')) { line_start = i; cur_line = row; }
        if (i + l < elen && ebuf[i + l] == '\n') i += l + 1; else i += l;
        if (l == 0 && i <= epos) { line_start = i; cur_line = row; }
        row++;
        if (i > epos) break;
    }
    if (escroll <= cur_line - rows + 1) escroll = cur_line - rows + 1;
    if (escroll < 0) escroll = 0;
    if (escroll > cur_line) escroll = cur_line;
    first = escroll;
    row = 0;
    for (i = 0; i < elen; ) {
        int l = ed_line_len(i, cols);
        if (row >= first && row < first + rows) {
            int y = 42 + (row - first) * 20;
            int x = 16;
            int k;
            if (row == cur_line) gfx_fill(6, y - 2, gfx_w - 12, 20, 0x0E2A33);
            for (k = 0; k < l; k++) gfx_text_clip(x + k * 8, y, ebuf + i + k, 1, 0xDDEFF2, 1);
            if (row == cur_line) {
                int cx = x + (epos - i) * 8;
                gfx_fill(cx + 1, y + 1, 7, 15, 0x7FE6EA);
            }
        }
        if (i + l < elen && ebuf[i + l] == '\n') i += l + 1; else i += l;
        row++;
        if (row > 2000) break;
    }
    gfx_fill(0, gfx_h - 34, gfx_w, 34, 0x0A1A22);
    gfx_fill(0, gfx_h - 34, gfx_w, 1, 0x1B3A44);
    gfx_text(12, gfx_h - 26, "Ctrl+S: save    Esc: save and close    arrows: move    Enter: new line    Backspace: delete    Ctrl+Alt+G: cursor", 1, 0x9FC2C8);
    if (toast_active()) toast_draw();
    ui_hotkey_poll();
    ui_cursor_draw();
    gfx_present();
    gfx_target_screen();
}
void editor_open(const char *path) {
    u8 *data = NULL; u32 len = 0;
    int done = 0, drawn = 0;
    ksnprintf(epath, sizeof(epath), "%s", path ? path : "untitled.txt");
    elen = 0; epos = 0; escroll = 0;
    if (fs_read(epath, &data, &len)) {
        if (len > (u32)ED_MAX) len = (u32)ED_MAX;
        memcpy(ebuf, data, len); elen = (int)len;
        kfree(data);
    }
    ebuf[elen] = 0;
    gfx_target_screen(); gfx_noclip();
    while (!done) {
        int ev, changed = 0;
        while ((ev = key_pop_event())) {
            changed = 1;
            if (ev == 27) { ed_save(); done = 1; break; }
            if (ev == KM_LEFT) { if (epos > 0) epos--; }
            else if (ev == KM_RIGHT) { if (epos < elen) epos++; }
            else if (ev == KM_UP) {
                int ls = epos; while (ls > 0 && ebuf[ls - 1] != '\n') ls--;
                if (ls > 0) { int pe = ls - 1, ps = pe; while (ps > 0 && ebuf[ps - 1] != '\n') ps--; epos = ps + (epos - ls); if (epos > pe) epos = pe; }
            } else if (ev == KM_DOWN) {
                int ls = epos; while (ls > 0 && ebuf[ls - 1] != '\n') ls--;
                int le = epos; while (le < elen && ebuf[le] != '\n') le++;
                if (le < elen) { int ns = le + 1, ne = ns; while (ne < elen && ebuf[ne] != '\n') ne++; epos = ns + (epos - ls); if (epos > ne) epos = ne; }
            } else if (ev == KM_HOME) { while (epos > 0 && ebuf[epos - 1] != '\n') epos--; }
            else if (ev == KM_END) { while (epos < elen && ebuf[epos] != '\n') epos++; }
            else if (ev == KM_BACKSPACE) {
                if (epos > 0) { memmove(ebuf + epos - 1, ebuf + epos, (unsigned int)(elen - epos)); epos--; elen--; }
            } else if (ev == KM_DELETE) {
                if (epos < elen) { memmove(ebuf + epos, ebuf + epos + 1, (unsigned int)(elen - epos - 1)); elen--; }
            } else if (ev == KM_ENTER || ev == '\n' || ev == '\r') {
                if (elen < ED_MAX) { memmove(ebuf + epos + 1, ebuf + epos, (unsigned int)(elen - epos)); ebuf[epos] = '\n'; epos++; elen++; }
            } else if (ev == 19) { /* Ctrl+S */
                ed_save();
            } else if (ev >= 32 && ev < 127) {
                if (elen < ED_MAX) { memmove(ebuf + epos + 1, ebuf + epos, (unsigned int)(elen - epos)); ebuf[epos] = (char)ev; epos++; elen++; }
            }
        }
        if (key_ctrl() && key_pressed("s")) ed_save();
        ui_hotkey_poll();
        { int moved = ui_mouse_moved(); if (moved) changed = 1; }
        if (changed || !drawn) { ebuf[elen] = 0; ed_draw(); drawn = 1; }
        input_frame_end();
        if (!done) hlt();
    }
}
