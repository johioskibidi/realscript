/* Doom video and input for RealOS: 320x200 8-bit screen scaled to the VBE framebuffer. */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "doomdef.h"
#include "doomstat.h"
#include "i_video.h"
#include "i_system.h"
#include "d_event.h"
#include "v_video.h"
#include "m_argv.h"
#include "d_main.h"
#include "os.h"

static u32 pal[256];
static int pal_ready;
static int scale;
static int offx, offy;
static u32 *fb;
static u32 pitch;

void doom_input_init(void);

static void set_palette(byte *palette) {
    int i, j;
    for (i = 0; i < 256; i++) {
        u32 r, g, b;
        int c;
        c = gammatable[usegamma][palette[i * 3 + 0]]; r = (u32)c;
        c = gammatable[usegamma][palette[i * 3 + 1]]; g = (u32)c;
        c = gammatable[usegamma][palette[i * 3 + 2]]; b = (u32)c;
        pal[i] = (r << 16) | (g << 8) | b;
    }
    pal_ready = 1;
}

void I_SetPalette(byte *palette) {
    set_palette(palette);
}

static void fill_screen(u32 color) {
    int y;
    if (!fb) return;
    for (y = 0; y < (int)bootinfo->fb_h; y++) {
        u32 *row = fb + (u32)y * pitch;
        int x;
        for (x = 0; x < (int)bootinfo->fb_w; x++) row[x] = color;
    }
}

void I_InitGraphics(void) {
    int w = (int)bootinfo->fb_w, h = (int)bootinfo->fb_h;
    fb = (u32 *)bootinfo->fb_addr;
    pitch = bootinfo->fb_pitch / 4;
    scale = w / SCREENWIDTH;
    if (h / SCREENHEIGHT < scale) scale = h / SCREENHEIGHT;
    if (scale < 1) scale = 1;
    if (scale > 4) scale = 4;
    offx = (w - SCREENWIDTH * scale) / 2;
    offy = (h - SCREENHEIGHT * scale) / 2;
    gfx_target_screen();
    fill_screen(0);
    doom_input_init();
    kprintf("[doom] video %dx%d scaled x%d\n", w, h, scale);
}

void I_ShutdownGraphics(void) {
    fill_screen(0);
}

void I_UpdateNoBlit(void) {
}

void I_FinishUpdate(void) {
    static u32 rowbuf[SCREENWIDTH * 4];
    int x, y, k;
    byte *src = screens[0];
    if (!fb) return;
    if (!pal_ready) return;
    for (y = 0; y < SCREENHEIGHT; y++) {
        const byte *s = src + y * SCREENWIDTH;
        for (x = 0; x < SCREENWIDTH; x++) {
            u32 c = pal[s[x]];
            u32 *d = rowbuf + x * scale;
            for (k = 0; k < scale; k++) d[k] = c;
        }
        for (k = 0; k < scale; k++) {
            int py = offy + y * scale + k;
            if (py < 0 || py >= (int)bootinfo->fb_h) continue;
            memcpy(fb + (u32)py * pitch + offx, rowbuf, (u32)(SCREENWIDTH * scale * 4));
        }
    }
}

void I_ReadScreen(byte *scr) {
    memcpy(scr, screens[0], SCREENWIDTH * SCREENHEIGHT);
}

/* ---------------- input ---------------- */
struct KeyBind { const char *name; int doomkey; };
static const struct KeyBind keybinds[] = {
    {"up", KEY_UPARROW}, {"down", KEY_DOWNARROW}, {"left", KEY_LEFTARROW}, {"right", KEY_RIGHTARROW},
    {"escape", KEY_ESCAPE}, {"enter", KEY_ENTER}, {"tab", KEY_TAB},
    {"backspace", KEY_BACKSPACE}, {"delete", KEY_BACKSPACE},
    {"f1", KEY_F1}, {"f2", KEY_F2}, {"f3", KEY_F3}, {"f4", KEY_F4}, {"f5", KEY_F5}, {"f6", KEY_F6},
    {"f7", KEY_F7}, {"f8", KEY_F8}, {"f9", KEY_F9}, {"f10", KEY_F10}, {"f11", KEY_F11}, {"f12", KEY_F12},
    {"shift", KEY_RSHIFT}, {"ctrl", KEY_RCTRL}, {"alt", KEY_RALT},
    {"space", ' '}, {"=", KEY_EQUALS}, {"-", KEY_MINUS}, {"*", '*'},
    {",", ','}, {".", '.'}, {"/", '/'}, {";", ';'}, {"'", '\''}, {"[", '['}, {"]", ']'},
    {"\\", '\\'}, {"`", '`'},
    {"a", 'a'}, {"b", 'b'}, {"c", 'c'}, {"d", 'd'}, {"e", 'e'}, {"f", 'f'}, {"g", 'g'}, {"h", 'h'},
    {"i", 'i'}, {"j", 'j'}, {"k", 'k'}, {"l", 'l'}, {"m", 'm'}, {"n", 'n'}, {"o", 'o'}, {"p", 'p'},
    {"q", 'q'}, {"r", 'r'}, {"s", 's'}, {"t", 't'}, {"u", 'u'}, {"v", 'v'}, {"w", 'w'}, {"x", 'x'},
    {"y", 'y'}, {"z", 'z'},
    {"0", '0'}, {"1", '1'}, {"2", '2'}, {"3", '3'}, {"4", '4'},
    {"5", '5'}, {"6", '6'}, {"7", '7'}, {"8", '8'}, {"9", '9'},
};
#define NKEYS ((int)(sizeof(keybinds) / sizeof(keybinds[0])))
static byte keyprev[NKEYS];
static int mxcenter, mycenter;
static int lastmb;

static void post_key(int down, int key) {
    event_t ev;
    ev.type = down ? ev_keydown : ev_keyup;
    ev.data1 = key;
    ev.data2 = 0;
    ev.data3 = 0;
    D_PostEvent(&ev);
}

void I_StartFrame(void) {
}

void I_StartTic(void) {
    int i;
    for (i = 0; i < NKEYS; i++) {
        int cur = key_down(keybinds[i].name) ? 1 : 0;
        if (cur != keyprev[i]) {
            keyprev[i] = (byte)cur;
            post_key(cur, keybinds[i].doomkey);
        }
    }
    {
        int mx = mouse_x(), my = mouse_y();
        int dx = mx - mxcenter, dy = my - mycenter;
        int mb = (mouse_down(0) ? 1 : 0) | (mouse_down(1) ? 2 : 0) | (mouse_down(2) ? 4 : 0);
        if (dx || dy || mb != lastmb) {
            event_t ev;
            ev.type = ev_mouse;
            ev.data1 = mb;
            ev.data2 = dx * 4;
            ev.data3 = dy * 4;
            D_PostEvent(&ev);
            lastmb = mb;
        }
        mouse_set_pos(mxcenter, mycenter);
    }
}

void doom_input_init(void) {
    int i;
    for (i = 0; i < NKEYS; i++) keyprev[i] = 0;
    mxcenter = (int)bootinfo->fb_w / 2;
    mycenter = (int)bootinfo->fb_h / 2;
    mouse_set_pos(mxcenter, mycenter);
    lastmb = 0;
}
