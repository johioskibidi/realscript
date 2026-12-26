/* RealOS graphics: 32-bit framebuffer drawing. */
#include "os.h"

int gfx_w, gfx_h;
static u32 *fb;
static u32 pitch;
static u32 *target;
static u32 *backbuf;
static int clip_x0, clip_y0, clip_x1, clip_y1;
static u32 pixfmt(u32 c);

void gfx_init(void) {
    if (bootinfo->font_addr) {
        memcpy((void *)0x200000, (const void *)bootinfo->font_addr, 4096);
        bootinfo->font_addr = 0x200000;
    }
    fb = (u32 *)bootinfo->fb_addr;
    gfx_w = (int)bootinfo->fb_w;
    gfx_h = (int)bootinfo->fb_h;
    pitch = bootinfo->fb_pitch / 4;
    target = fb;
    clip_x0 = 0; clip_y0 = 0; clip_x1 = gfx_w; clip_y1 = gfx_h;
}
void gfx_backbuffer(void) {
    if (!backbuf) backbuf = (u32 *)kmalloc((u32)gfx_w * (u32)gfx_h * 4);
    if (backbuf) target = backbuf;
}
void gfx_present(void) {
    u32 *src = target;
    if (src == fb) return;
    if (src == backbuf) {
        int y;
        for (y = 0; y < gfx_h; y++) memcpy(fb + (u32)y * pitch, src + (u32)y * gfx_w, (u32)gfx_w * 4);
    }
}
void gfx_target_screen(void) { target = fb; }
/* Raw scanline of the current drawing target (backbuffer or screen). */
u32 *gfx_target_row(int y) {
    if (!target || y < 0 || y >= gfx_h) return NULL;
    return target + (u32)y * gfx_w;
}
u32 gfx_pack_rgb(u32 c) { return pixfmt(c); }
u32 gfx_unpack_rgb(u32 p) {
    if (!(bootinfo->flags & BI_FLAG_RGB)) return p;
    return ((p & 0xFFu) << 16) | (p & 0xFF00u) | ((p >> 16) & 0xFFu);
}
void gfx_setclip(int x, int y, int w, int h) {
    clip_x0 = x < 0 ? 0 : x; clip_y0 = y < 0 ? 0 : y;
    clip_x1 = x + w > gfx_w ? gfx_w : x + w; clip_y1 = y + h > gfx_h ? gfx_h : y + h;
    if (clip_x1 < clip_x0) clip_x1 = clip_x0;
    if (clip_y1 < clip_y0) clip_y1 = clip_y0;
}
void gfx_noclip(void) { clip_x0 = 0; clip_y0 = 0; clip_x1 = gfx_w; clip_y1 = gfx_h; }
/* Draw a BGR/BGRA image scaled to dw x dh at dx,dy (nearest neighbour). */
void gfx_blit_bgr(int dx, int dy, int dw, int dh, const u8 *src, int sw, int sh, int stride, int bpp, int topdown) {
    int yy, xx;
    if (!src || dw <= 0 || dh <= 0 || sw <= 0 || sh <= 0) return;
    for (yy = 0; yy < dh; yy++) {
        int py = dy + yy;
        const u8 *srow;
        u32 *row;
        int sy;
        if (py < clip_y0 || py >= clip_y1) continue;
        sy = yy * sh / dh;
        srow = src + (u32)(topdown ? sy : (sh - 1 - sy)) * (u32)stride;
        row = target + (u32)py * gfx_w;
        for (xx = 0; xx < dw; xx++) {
            int px = dx + xx;
            const u8 *p;
            if (px < clip_x0 || px >= clip_x1) continue;
            p = srow + (xx * sw / dw) * bpp;
            row[px] = pixfmt(((u32)p[2] << 16) | ((u32)p[1] << 8) | p[0]);
        }
    }
}

u32 rgb(u8 r, u8 g, u8 b) { return ((u32)r << 16) | ((u32)g << 8) | b; }
/* Framebuffers can be BGR (default) or RGB (UEFI GOP) byte order. */
static u32 pixfmt(u32 c) {
    if (!(bootinfo->flags & BI_FLAG_RGB)) return c;
    return ((c & 0xFFu) << 16) | (c & 0xFF00u) | ((c >> 16) & 0xFFu);
}
static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
u32 gfx_hex(const char *s, u32 def) {
    u32 v = 0; int n = 0, d;
    if (!s) return def;
    if (*s == '#') s++;
    while ((d = hexval(*s)) >= 0 && n < 6) { v = (v << 4) | (u32)d; n++; s++; }
    if (n == 0) return def;
    return v & 0xFFFFFF;
}

void gfx_px(int x, int y, u32 c) {
    if (x < clip_x0 || y < clip_y0 || x >= clip_x1 || y >= clip_y1) return;
    target[(u32)y * gfx_w + (u32)x] = pixfmt(c);
}
void gfx_hline(int x, int y, int w, u32 c) { gfx_fill(x, y, w, 1, c); }
void gfx_vline(int x, int y, int h, u32 c) { gfx_fill(x, y, 1, h, c); }
void gfx_fill(int x, int y, int w, int h, u32 c) {
    int yy, xx, x2, y2;
    if (w <= 0 || h <= 0) return;
    x2 = x + w; y2 = y + h;
    if (x < clip_x0) x = clip_x0;
    if (y < clip_y0) y = clip_y0;
    if (x2 > clip_x1) x2 = clip_x1;
    if (y2 > clip_y1) y2 = clip_y1;
    if (x >= x2 || y >= y2) return;
    for (yy = y; yy < y2; yy++) {
        u32 *row = target + (u32)yy * gfx_w;
        for (xx = x; xx < x2; xx++) row[xx] = pixfmt(c);
    }
}
void gfx_rect(int x, int y, int w, int h, u32 c) {
    gfx_fill(x, y, w, 1, c);
    gfx_fill(x, y + h - 1, w, 1, c);
    gfx_fill(x, y, 1, h, c);
    gfx_fill(x + w - 1, y, 1, h, c);
}
void gfx_line(int x1, int y1, int x2, int y2, u32 c) { gfx_line_t(x1, y1, x2, y2, c, 1); }
void gfx_line_t(int x1, int y1, int x2, int y2, u32 c, int t) {
    int dx = x2 - x1, dy = y2 - y1, sx, sy, err, e2, i;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    sx = x1 < x2 ? 1 : -1;
    sy = y1 < y2 ? 1 : -1;
    err = dx - dy;
    for (i = 0; i < 4000; i++) {
        if (t <= 1) gfx_px(x1, y1, c); else gfx_fill(x1 - t / 2, y1 - t / 2, t, t, c);
        if (x1 == x2 && y1 == y2) break;
        e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x1 += sx; }
        if (e2 < dx) { err += dx; y1 += sy; }
    }
}
static int isqrt_i(int n) { int x, y; if (n <= 0) return 0; x = n; y = (x + 1) / 2; while (y < x) { x = y; y = (x + n / x) / 2; } return x; }
void gfx_circle_fill(int cx, int cy, int r, u32 c) {
    int dy, dx;
    if (r < 0) return;
    if (r > 600) r = 600;
    for (dy = -r; dy <= r; dy++) {
        dx = isqrt_i(r * r - dy * dy);
        gfx_fill(cx - dx, cy + dy, dx * 2 + 1, 1, c);
    }
}
void gfx_circle(int cx, int cy, int r, u32 c) {
    int x = r, y = 0, err = 1 - r;
    if (r < 0) return;
    while (x >= y) {
        gfx_px(cx + x, cy + y, c); gfx_px(cx - x, cy + y, c);
        gfx_px(cx + x, cy - y, c); gfx_px(cx - x, cy - y, c);
        gfx_px(cx + y, cy + x, c); gfx_px(cx - y, cy + x, c);
        gfx_px(cx + y, cy - x, c); gfx_px(cx - y, cy - x, c);
        y++;
        if (err < 0) err += 2 * y + 1;
        else { x--; err += 2 * (y - x) + 1; }
    }
}
void gfx_round(int x, int y, int w, int h, int r, u32 c) {
    int dy, inset;
    if (w <= 0 || h <= 0) return;
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    if (r <= 0) { gfx_fill(x, y, w, h, c); return; }
    gfx_fill(x, y + r, w, h - 2 * r, c);
    for (dy = 0; dy < r; dy++) {
        inset = r - isqrt_i(r * r - (r - 1 - dy) * (r - 1 - dy));
        gfx_fill(x + inset, y + dy, w - 2 * inset, 1, c);
        gfx_fill(x + inset, y + h - 1 - dy, w - 2 * inset, 1, c);
    }
}
void gfx_round_line(int x, int y, int w, int h, int r, u32 c) {
    int dy, inset, prev = 0;
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    if (r <= 0) { gfx_rect(x, y, w, h, c); return; }
    gfx_hline(x + r, y, w - 2 * r, c);
    gfx_hline(x + r, y + h - 1, w - 2 * r, c);
    gfx_vline(x, y + r, h - 2 * r, c);
    gfx_vline(x + w - 1, y + r, h - 2 * r, c);
    for (dy = 0; dy < r; dy++) {
        inset = r - isqrt_i(r * r - (r - 1 - dy) * (r - 1 - dy));
        if (dy > 0) {
            gfx_fill(x + prev, y + dy, 1, 1, c); gfx_fill(x + inset, y + dy, 1, 1, c);
            gfx_fill(x + w - 1 - prev, y + dy, 1, 1, c); gfx_fill(x + w - 1 - inset, y + dy, 1, 1, c);
            gfx_fill(x + prev, y + h - 1 - dy, 1, 1, c); gfx_fill(x + inset, y + h - 1 - dy, 1, 1, c);
            gfx_fill(x + w - 1 - prev, y + h - 1 - dy, 1, 1, c); gfx_fill(x + w - 1 - inset, y + h - 1 - dy, 1, 1, c);
            if (inset - prev > 1) {
                gfx_hline(x + prev + 1, y + dy, inset - prev - 1, c);
                gfx_hline(x + w - 1 - inset + 1, y + dy, inset - prev - 1, c);
                gfx_hline(x + prev + 1, y + h - 1 - dy, inset - prev - 1, c);
                gfx_hline(x + w - 1 - inset + 1, y + h - 1 - dy, inset - prev - 1, c);
            }
        } else {
            gfx_px(x + inset, y, c); gfx_px(x + w - 1 - inset, y, c);
            gfx_px(x + inset, y + h - 1, c); gfx_px(x + w - 1 - inset, y + h - 1, c);
        }
        prev = inset;
    }
}
static u32 lerp_col(u32 a, u32 b, int i, int n) {
    int ar = (a >> 16) & 255, ag = (a >> 8) & 255, ab = a & 255;
    int br = (b >> 16) & 255, bg = (b >> 8) & 255, bb = b & 255;
    int r, g, bl;
    if (n <= 1) return a;
    r = ar + (br - ar) * i / (n - 1);
    g = ag + (bg - ag) * i / (n - 1);
    bl = ab + (bb - ab) * i / (n - 1);
    return ((u32)r << 16) | ((u32)g << 8) | (u32)bl;
}
void gfx_grad_v(int x, int y, int w, int h, u32 top, u32 bot) {
    int i;
    for (i = 0; i < h; i++) gfx_fill(x, y + i, w, 1, lerp_col(top, bot, i, h));
}
void gfx_grad_h(int x, int y, int w, int h, u32 left, u32 right) {
    int i, j;
    for (i = 0; i < w; i++) {
        u32 c = lerp_col(left, right, i, w);
        for (j = 0; j < h; j++) gfx_px(x + i, y + j, c);
    }
}

/* ---------- text using the VGA 8x16 ROM font ---------- */
static const u8 *font(void) { return (const u8 *)bootinfo->font_addr; }
static void glyph(int x, int y, int ch, int scale, u32 c) {
    const u8 *g;
    int row, col, sx, sy;
    if (ch < 32 || ch > 255) ch = '?';
    g = font() + ch * 16;
    for (row = 0; row < 16; row++) {
        u8 bits = g[row];
        if (!bits) continue;
        for (col = 0; col < 8; col++) {
            if (bits & (0x80 >> col)) {
                if (scale == 1) gfx_px(x + col, y + row, c);
                else for (sy = 0; sy < scale; sy++) for (sx = 0; sx < scale; sx++) gfx_px(x + col * scale + sx, y + row * scale + sy, c);
            }
        }
    }
}
int gfx_text_w(const char *s, int scale) { return (int)strlen(s) * 8 * scale; }
void gfx_text(int x, int y, const char *s, int scale, u32 c) {
    if (scale < 1) scale = 1;
    if (scale > 6) scale = 6;
    for (; s && *s; s++) {
        if (*s == '\n') { y += 16 * scale; x = x; continue; }
        glyph(x, y, (u8)*s, scale, c);
        x += 8 * scale;
    }
}
void gfx_text_bg(int x, int y, const char *s, int scale, u32 fg, u32 bg) {
    if (scale < 1) scale = 1;
    gfx_fill(x, y, gfx_text_w(s, scale), 16 * scale, bg);
    gfx_text(x, y, s, scale, fg);
}
void gfx_text_limit(int x, int y, const char *s, int scale, u32 c, int maxw) {
    int cw; if (scale < 1) scale = 1;
    cw = 8 * scale;
    for (; s && *s; s++) {
        if (x + cw > maxw) break;
        if (*s == '\n') break;
        glyph(x, y, (u8)*s, scale, c);
        x += cw;
    }
}
void gfx_text_clip(int x, int y, const char *s, int scale, u32 c, int maxch) {
    int i = 0; if (scale < 1) scale = 1;
    for (; s && *s && i < maxch; s++, i++) { glyph(x, y, (u8)*s, scale, c); x += 8 * scale; }
}
void gfx_shadow(int x, int y, int w, int h) {
    gfx_round(x + 6, y + 8, w, h, 10, rgb(6, 10, 22));
}
