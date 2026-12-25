/* ROS (RealOS) DOS runner: loads DOS .COM and MZ .EXE programs and runs them on a
   16-bit 8086 interpreter with DOS/BIOS services (INT 21h, INT 10h text, INT 16h).
   Text-mode apps work. VGA graphics modes (mode 13h games) are not emulated. */
#include "os.h"
typedef signed char i8;

static u8 *mem;
static u16 r[8];                 /* AX CX DX BX SP BP SI DI */
static u16 sreg[4];              /* ES CS SS DS */
static u16 ip;
static int f_cf, f_zf, f_sf, f_of, f_af, f_pf;
static int dos_exit, dos_steps;
static u16 dta_seg = 0x1000, dta_off = 0x80;
static char dos_cwd[120] = "/";

#define AX r[0]
#define CX r[1]
#define DX r[2]
#define BX r[3]
#define SP r[4]
#define BP r[5]
#define SI r[6]
#define DI r[7]

static u8 rd8(u16 seg, u16 off) { return mem[(((u32)seg << 4) + off) & 0xFFFFF]; }
static void wr8(u16 seg, u16 off, u8 v) { mem[(((u32)seg << 4) + off) & 0xFFFFF] = v; }
static u16 rd16(u16 seg, u16 off) { u32 a = (((u32)seg << 4) + off) & 0xFFFFF; return (u16)(mem[a] | (mem[(a + 1) & 0xFFFFF] << 8)); }
static void wr16(u16 seg, u16 off, u16 v) {
    u32 a = (((u32)seg << 4) + off) & 0xFFFFF;
    mem[a] = (u8)v; mem[(a + 1) & 0xFFFFF] = (u8)(v >> 8);
}
static u16 fetch16(void) { u16 v = rd16(sreg[1], ip); ip = (u16)(ip + 2); return v; }
static u8 fetch8(void) { u8 v = rd8(sreg[1], ip); ip++; return v; }
static void push16(u16 v) { SP = (u16)(SP - 2); wr16(sreg[2], SP, v); }
static u16 pop16(void) { u16 v = rd16(sreg[2], SP); SP = (u16)(SP + 2); return v; }
static int parity8(u8 v) { int i, p = 0; for (i = 0; i < 8; i++) p ^= (v >> i) & 1; return !p; }
static void set_flag(int *f, int cond) { *f = cond ? 1 : 0; }

/* ---------------- DOS screen (80x25 text) ---------------- */
static u16 scr[2000];
static int cur_x, cur_y;
static u8 cur_attr = 0x07;
static u32 palette16[8] = { 0x000000, 0x0000AA, 0x00AA00, 0x00AAAA, 0xAA0000, 0xAA00AA, 0xAA5500, 0xAAAAAA };
static void dos_draw(void);
static void scr_clear(void) {
    int i, x, y;
    for (i = 0; i < 2000; i++) scr[i] = (u16)((cur_attr << 8) | ' ');
    cur_x = 0; cur_y = 0;
    gfx_backbuffer(); gfx_noclip();
    gfx_fill(0, 0, gfx_w, gfx_h, 0);
    (void)x; (void)y;
}
static void scr_scroll(void) {
    int i, j;
    for (i = 1; i < 25; i++) for (j = 0; j < 80; j++) scr[(i - 1) * 80 + j] = scr[i * 80 + j];
    for (j = 0; j < 80; j++) scr[24 * 80 + j] = (u16)((cur_attr << 8) | ' ');
    cur_y = 24;
    dos_draw();
}
static void vga_putc(u8 ch) {
    if (ch == '\r') { cur_x = 0; return; }
    if (ch == '\n') { cur_y++; if (cur_y >= 25) scr_scroll(); cur_x = 0; return; }
    if (ch == '\b') { if (cur_x > 0) cur_x--; scr[cur_y * 80 + cur_x] = (u16)((cur_attr << 8) | ' '); return; }
    if (ch == '\t') { int n = 8 - (cur_x & 7); while (n-- > 0) vga_putc(' '); return; }
    if (ch == 7) return;
    scr[cur_y * 80 + cur_x] = (u16)((cur_attr << 8) | ch);
    cur_x++;
    if (cur_x >= 80) { cur_x = 0; cur_y++; if (cur_y >= 25) scr_scroll(); }
}
static void dos_draw(void) {
    int i, x, y;
    gfx_backbuffer(); gfx_noclip();
    gfx_fill(0, 0, gfx_w, gfx_h, 0x000000);
    for (i = 0; i < 2000; i++) {
        u8 ch = (u8)(scr[i] & 0xFF), attr = (u8)(scr[i] >> 8);
        u32 fg = palette16[attr & 7], bg = palette16[(attr >> 4) & 7];
        if (ch <= 32 && bg == 0) continue;
        x = 192 + (i % 80) * 8; y = 184 + (i / 80) * 16;
        if (bg) gfx_fill(x, y, 8, 16, bg);
        if (ch > 32) gfx_text_clip(x, y, (const char *)&ch, 1, fg, 1);
    }
    gfx_fill(192 + cur_x * 8, 184 + cur_y * 16 + 13, 8, 3, 0xAAAAAA);
    ui_hotkey_poll();
    ui_cursor_draw();
    gfx_present();
    gfx_target_screen();
}
static int dos_getkey(int wait) {
    u16 mapped = 0;
    int ev, got = 0;
    while ((ev = key_pop_event())) {
        if (ev == '\n') { mapped = 0x1C0D; got = 1; }
        else if (ev == '\b') { mapped = 0x0E08; got = 1; }
        else if (ev == 27) { mapped = 0x011B; got = 1; }
        else if (ev == '\t') { mapped = 0x0F09; got = 1; }
        else if (ev == KM_UP) { mapped = 0x4800; got = 1; }
        else if (ev == KM_DOWN) { mapped = 0x5000; got = 1; }
        else if (ev == KM_LEFT) { mapped = 0x4B00; got = 1; }
        else if (ev == KM_RIGHT) { mapped = 0x4D00; got = 1; }
        else if (ev == KM_ENTER) { mapped = 0x1C0D; got = 1; }
        else if (ev == KM_SPACE) { mapped = 0x3920; got = 1; }
        else if (ev == KM_F12) { dos_exit = 1; return 0; }
        else if (ev >= 32 && ev < 127) { u8 ch = (u8)ev; mapped = ch; got = 1; }
        if (got) break;
    }
    if (got) { dos_draw(); return mapped; }
    if (!wait) return -1;
    dos_draw();
    input_frame_end();
    hlt();
    return -2;      /* nothing yet, caller loops */
}

/* ---------------- DOS file handles ---------------- */
struct DosFile { int used; char path[120]; u8 *data; u32 size, pos; int writable; };
static struct DosFile files[8];
static char dos_dta_pattern[40];
static u8 dos_find_list[64][28];
static int dos_find_n, dos_find_i;
static u8 dos_find_isdir[64];
static u32 dos_find_size[64];

static void dos_path(const char *in, char *out, int cap) {
    char tmp[200]; int i = 0, n = 0;
    if (in[0] && in[1] == ':') in += 2;
    if (*in == '\\' || *in == '/') tmp[0] = 0;
    else if (g_drive == 1) ksnprintf(tmp, sizeof(tmp), "%s", fat_cwd);
    else ksnprintf(tmp, sizeof(tmp), "%s", fs_cwd);
    n = (int)strlen(tmp);
    if (n > 0 && tmp[n - 1] != '/') tmp[n++] = '/';
    while (*in && i < 180) {
        char c = *in++;
        if (c == '\\') c = '/';
        if (c == '/' && n > 0 && tmp[n - 1] == '/') continue;
        tmp[n++] = c;
    }
    tmp[n] = 0;
    if (tmp[0] != '/') { memmove(tmp + 1, tmp, (u32)n + 1); tmp[0] = '/'; n++; }
    ksnprintf(out, cap, "%s", tmp);
    (void)i;
}
static int dos_open(const char *path, int create, int writable) {
    int i, h = -1;
    u8 *data = NULL; u32 len = 0;
    char full[200];
    for (i = 0; i < 8; i++) if (!files[i].used) { h = i; break; }
    if (h < 0) return -1;
    dos_path(path, full, sizeof(full));
    if (create) {
        if (g_drive == 1) return -1;
        fs_write(full, "", 0, 0);
        files[h].data = (u8 *)kmalloc(1);
        files[h].size = 0; files[h].pos = 0; files[h].writable = 1;
    } else {
        if (g_drive == 1) {
            if (!fat_read(full, &data, &len)) return -1;
            writable = 0;
        } else {
            if (!fs_read(full, &data, &len)) return -1;
        }
        files[h].data = data; files[h].size = len; files[h].pos = 0; files[h].writable = g_drive ? 0 : writable;
    }
    files[h].used = 1;
    strncpy(files[h].path, full, 119); files[h].path[119] = 0;
    return h;
}
static void dos_close(int h) {
    if (h < 0 || h >= 8 || !files[h].used) return;
    if (files[h].writable && g_drive == 0) fs_write(files[h].path, files[h].data, files[h].size, 0);
    if (files[h].data) kfree(files[h].data);
    files[h].used = 0;
}

/* ---------------- interrupts ---------------- */
static void dos_int21(void) {
    u8 ah = (u8)(AX >> 8);
    char path[160];
    int h;
    switch (ah) {
        case 0x00: dos_exit = 1; break;
        case 0x01: { int k; do { k = dos_getkey(1); } while (k == -2); AX = (u16)((AX & 0xFF00) | (u8)k); break; }
        case 0x02: vga_putc((u8)DX); break;
        case 0x06:
            if ((u8)DX == 0xFF) { int k = dos_getkey(0); if (k >= 0) { set_flag(&f_zf, 0); AX = (u16)((AX & 0xFF00) | (u8)k); } else set_flag(&f_zf, 1); }
            else vga_putc((u8)DX);
            break;
        case 0x07: case 0x08: { int k; do { k = dos_getkey(1); } while (k == -2); AX = (u16)((AX & 0xFF00) | (u8)k); break; }
        case 0x09: {
            u16 off = DX, i = 0;
            while (i < 4000) { u8 ch = rd8(sreg[3], (u16)(off + i)); if (ch == '$') break; vga_putc(ch); i++; }
            dos_draw();
            break;
        }
        case 0x0A: {
            u16 seg = sreg[3], off = DX;
            u8 max = rd8(seg, off), n = 0;
            for (;;) {
                int k = dos_getkey(1);
                if (k == -2) continue;
                if (dos_exit) break;
                if (k == 0x1C0D) { vga_putc('\r'); vga_putc('\n'); break; }
                if ((u8)k == 8) { if (n > 0) { n--; vga_putc(8); } continue; }
                if ((u8)k >= 32 && n < (int)max - 1) { rd8(seg, off); wr8(seg, (u16)(off + 2 + n), (u8)k); n++; vga_putc((u8)k); dos_draw(); }
            }
            wr8(seg, (u16)(off + 1), n);
            break;
        }
        case 0x0B: { int k = dos_getkey(0); AX = (u16)((AX & 0xFF00) | (k >= 0 ? 0xFF : 0)); break; }
        case 0x0E: break;
        case 0x19: AX = 2; break;
        case 0x25: case 0x35: break;
        case 0x2A: { int y, mo, d, hh, mm, ss; rtc_parts(&y, &mo, &d, &hh, &mm, &ss); CX = (u16)(y - 1900 + 100); DX = (u16)((mo << 8) | d); break; }
        case 0x2C: { int y, mo, d, hh, mm, ss; rtc_parts(&y, &mo, &d, &hh, &mm, &ss); CX = (u16)((hh << 8) | mm); DX = (u16)(ss << 8); break; }
        case 0x2F: { u32 a = (u32)dta_seg * 16 + dta_off; BX = (u16)(a & 0xFFFF); sreg[0] = (u16)(a >> 4); break; }
        case 0x30: AX = 0x0005; BX = 0; CX = 0; break;
        case 0x3B: { u16 off = DX; int i = 0; while (i < 159) { u8 c = rd8(sreg[3], (u16)(off + i)); if (!c) break; path[i++] = (char)c; } path[i] = 0; dos_path(path, dos_cwd, sizeof(dos_cwd)); AX = 0; break; }
        case 0x3C: case 0x3D: {
            int create = (ah == 0x3C), i = 0;
            u16 seg = sreg[3], off = DX;
            while (i < 159) { u8 c = rd8(seg, (u16)(off + i)); if (!c) break; path[i++] = (char)c; }
            path[i] = 0;
            h = dos_open(path, create, (u8)AX == 0 || (u8)AX == 1 || (u8)AX == 2);
            if (h < 0) { AX = 2; set_flag(&f_cf, 1); }
            else { AX = (u16)h; set_flag(&f_cf, 0); }
            break;
        }
        case 0x3E:
            h = BX; if (h < 8) dos_close(h); AX = 0; break;
        case 0x3F:
            h = BX;
            if (h >= 0 && h < 8 && files[h].used) {
                u32 take = CX;
                if (files[h].pos + take > files[h].size) take = files[h].size - files[h].pos;
                { u32 k; for (k = 0; k < take; k++) wr8(sreg[3], (u16)(DX + k), files[h].data[files[h].pos + k]); }
                files[h].pos += take; AX = (u16)take;
            } else AX = 0;
            break;
        case 0x40:
            h = BX;
            if (h == 1 || h == 2) {
                u16 k;
                for (k = 0; k < CX; k++) vga_putc(rd8(sreg[3], (u16)(DX + k)));
                dos_draw(); AX = CX;
            } else if (h >= 0 && h < 8 && files[h].used) {
                if (!files[h].writable) { AX = 5; break; }
                if (files[h].pos + CX > files[h].size) {
                    u32 ns = files[h].pos + CX;
                    u8 *nd = (u8 *)krealloc(files[h].data, ns + 1);
                    if (!nd) { AX = 0; break; }
                    files[h].data = nd;
                    files[h].size = ns;
                }
                { u16 k; for (k = 0; k < CX; k++) files[h].data[files[h].pos + k] = rd8(sreg[3], (u16)(DX + k)); }
                files[h].pos += CX; AX = CX;
            } else AX = 0;
            break;
        case 0x41: {
            int i = 0;
            while (i < 159) { u8 c = rd8(sreg[3], (u16)(DX + i)); if (!c) break; path[i++] = (char)c; }
            path[i] = 0;
            {
                char full[200]; dos_path(path, full, sizeof(full));
                if (g_drive == 1 || !fs_remove(full)) { AX = 2; set_flag(&f_cf, 1); } else AX = 0;
            }
            break;
        }
        case 0x42:
            h = BX;
            if (h >= 0 && h < 8 && files[h].used) {
                u32 off = ((u32)CX << 16) | DX;
                if ((u8)AX == 0) files[h].pos = off;
                else if ((u8)AX == 1) files[h].pos += off;
                else files[h].pos = files[h].size + off;
                if (files[h].pos > files[h].size) files[h].pos = files[h].size;
                DX = (u16)(files[h].pos >> 16); AX = (u16)files[h].pos;
            } else AX = 0;
            break;
        case 0x44: DX = 0x0080; break;
        case 0x47: {
            int i, l = (int)strlen(dos_cwd);
            for (i = 0; i <= l; i++) wr8(sreg[3], (u16)(SI + i), (u8)dos_cwd[i]);
            AX = 0;
            break;
        }
        case 0x48: BX = 0x1000; AX = 0x8000; set_flag(&f_cf, 0); break;
        case 0x49: AX = 0; break;
        case 0x4A: BX = 0x1000; AX = 0; break;
        case 0x4C: dos_exit = 1; break;
        case 0x4E: {   /* find first */
            struct FsEntry ents[64];
            char full[200]; int i = 0, n, k;
            while (i < 39) { u8 c = rd8(sreg[3], (u16)(DX + i)); if (!c) break; dos_dta_pattern[i] = (char)c; i++; }
            dos_dta_pattern[i] = 0;
            dos_path(dos_dta_pattern, full, sizeof(full));
            {
                int sl = (int)strlen(full), j;
                for (j = sl - 1; j >= 0 && full[j] != '/'; j--) {}
                if (j >= 0) full[j] = 0;
                if (!full[0]) strcpy(full, "/");
            }
            if (g_drive == 1) n = fat_list(full, ents, 64); else n = fs_list(full, ents, 64);
            dos_find_n = 0; dos_find_i = 0;
            for (k = 0; k < n && dos_find_n < 64; k++) {
                strncpy((char *)dos_find_list[dos_find_n], ents[k].name, 27);
                dos_find_list[dos_find_n][27] = 0;
                dos_find_isdir[dos_find_n] = (u8)ents[k].isdir;
                dos_find_size[dos_find_n] = ents[k].size;
                dos_find_n++;
            }
            /* fall through to next */
        }
        /* fallthrough */
        case 0x4F: {
            if (dos_find_i >= dos_find_n) { AX = 2; set_flag(&f_cf, 1); break; }
            {
                u16 seg = dta_seg, off = dta_off;
                int k, nl = 0;
                for (k = 0; k < 11; k++) wr8(seg, (u16)(off + 30 + k), ' ');
                for (k = 0; dos_find_list[dos_find_i][k] && k < 12; k++) {
                    char c = (char)dos_find_list[dos_find_i][k];
                    if (c == '.') continue;
                    if (c >= 'a' && c <= 'z') c = (char)(c - 32);
                    wr8(seg, (u16)(off + 30 + nl), (u8)c); nl++;
                }
                wr8(seg, (u16)(off + 21), dos_find_isdir[dos_find_i] ? 0x10 : 0x20);
                wr16(seg, (u16)(off + 22), 0);
                wr16(seg, (u16)(off + 24), 0x5A21);
                wr16(seg, (u16)(off + 26), 0);
                wr16(seg, (u16)(off + 28), (u16)(dos_find_size[dos_find_i] >> 16));
                wr16(seg, (u16)(off + 18), (u16)dos_find_size[dos_find_i]);
                dos_find_i++;
                AX = 0;
                set_flag(&f_cf, 0);
            }
            break;
        }
        default: AX = 0; break;
    }
    (void)h;
}
static void dos_int10(void) {
    u8 ah = (u8)(AX >> 8);
    switch (ah) {
        case 0x00: scr_clear(); dos_draw(); break;
        case 0x01: break;
        case 0x02: cur_y = (DX >> 8) & 0xFF; cur_x = DX & 0xFF; if (cur_y > 24) cur_y = 24; if (cur_x > 79) cur_x = 79; break;
        case 0x03: DX = (u16)((cur_y << 8) | cur_x); CX = 0x0607; break;
        case 0x06: case 0x07: {   /* scroll */
            u8 n = (u8)(AX >> 8); int i;
            if (n == 0) { scr_clear(); break; }
            while (n-- > 0) { for (i = 1; i < 25; i++) memcpy(&scr[(i - 1) * 80], &scr[i * 80], 160); for (i = 0; i < 80; i++) scr[24 * 80 + i] = 0x0720; }
            break;
        }
        case 0x08: { u16 c = scr[cur_y * 80 + cur_x]; AX = (u16)((AX & 0xFF00) | (c & 0xFF)); BX = (u16)((c >> 8) << 8); break; }
        case 0x09: case 0x0A: {
            u8 ch = (u8)AX;
            int n = CX > 0 ? CX : 1, i;
            for (i = 0; i < n && cur_y < 25; i++) {
                if (cur_x < 80) scr[cur_y * 80 + cur_x] = (u16)(((ah == 0x09 ? (u8)BX : cur_attr) << 8) | ch);
                cur_x++;
                if (cur_x >= 80) { cur_x = 0; cur_y++; }
            }
            break;
        }
        case 0x0E: vga_putc((u8)AX); dos_draw(); break;
        case 0x0F: AX = (u16)((AX & 0xFF00) | 3); BX = 0; break;
        case 0x13: {
            u16 seg = sreg[0], bp = BP;
            int i;
            cur_y = (DX >> 8) & 0xFF; cur_x = DX & 0xFF;
            if (cur_y > 24) cur_y = 24; if (cur_x > 79) cur_x = 79;
            for (i = 0; i < CX; i++) { cur_attr = (u8)(rd8(seg, (u16)(bp + i * 2 + 1))); vga_putc(rd8(seg, (u16)(bp + i * 2))); }
            break;
        }
        default: break;
    }
}
static void dos_int16(void) {
    u8 ah = (u8)(AX >> 8);
    if (ah == 0x00) { int k; do { k = dos_getkey(1); } while (k == -2); AX = (u16)k; }
    else if (ah == 0x01) { int k = dos_getkey(0); if (k >= 0) { set_flag(&f_zf, 0); AX = (u16)k; } else set_flag(&f_zf, 1); }
    else if (ah == 0x02) AX = 0;
}
static void dos_int(u8 n) {
    switch (n) {
        case 0x20: dos_exit = 1; break;
        case 0x21: dos_int21(); break;
        case 0x10: dos_int10(); break;
        case 0x16: dos_int16(); break;
        case 0x11: AX = 0x0021; break;
        case 0x12: AX = 640; break;
        case 0x1A: CX = 0; DX = (u16)(g_ticks_100 * 182 / 100); break;
        case 0x27: dos_exit = 1; break;
        case 0x29: vga_putc((u8)DX); break;
        default: break;
    }
}

/* ---------------- ALU ---------------- */
static u16 alu(int op, u16 a, u16 b, int bits) {
    u32 mask = bits ? 0xFFFFu : 0xFFu;
    u32 res, u32a = a & mask, u32b = b & mask;
    int carry = f_cf;
    switch (op) {
        case 0: res = u32a + u32b; set_flag(&f_cf, res > mask); set_flag(&f_of, ((~(u32a ^ u32b) & (u32a ^ res)) & (bits ? 0x8000u : 0x80u)) != 0); break;
        case 2: res = u32a + u32b + (u32)carry; set_flag(&f_cf, res > mask); set_flag(&f_of, ((~(u32a ^ u32b) & (u32a ^ res)) & (bits ? 0x8000u : 0x80u)) != 0); break;
        case 1: res = u32a | u32b; f_cf = f_of = 0; break;
        case 4: res = u32a & u32b; f_cf = f_of = 0; break;
        case 6: res = u32a ^ u32b; f_cf = f_of = 0; break;
        case 5: res = u32a - u32b; set_flag(&f_cf, u32a < u32b); set_flag(&f_of, (((u32a ^ u32b) & (u32a ^ res)) & (bits ? 0x8000u : 0x80u)) != 0); break;
        case 3: res = u32a - u32b - (u32)carry; set_flag(&f_cf, u32a < u32b + (u32)carry); set_flag(&f_of, (((u32a ^ u32b) & (u32a ^ res)) & (bits ? 0x8000u : 0x80u)) != 0); break;
        default: res = u32a - u32b; set_flag(&f_cf, u32a < u32b); set_flag(&f_of, (((u32a ^ u32b) & (u32a ^ res)) & (bits ? 0x8000u : 0x80u)) != 0); break;
    }
    res &= mask;
    if (op != 7) {
        set_flag(&f_zf, res == 0);
        set_flag(&f_sf, bits ? ((res & 0x8000) != 0) : ((res & 0x80) != 0));
        set_flag(&f_pf, parity8((u8)res));
    } else {
        u32 rr = (bits ? u32a - u32b : u32a - u32b) & mask;
        set_flag(&f_zf, rr == 0);
        set_flag(&f_sf, bits ? ((rr & 0x8000) != 0) : ((rr & 0x80) != 0));
        set_flag(&f_pf, parity8((u8)rr));
    }
    (void)res;
    return (u16)(op == 7 ? a : (bits ? res : ((a & 0xFF00) | (res & 0xFF))));
}

/* ---------------- ModRM ---------------- */
struct Mrm { int mod, reg, rm; u16 off; u16 seg; int isreg; };
static u8 seg_ovr;   /* 0 = none, else 0xFF | seg index */
static void decode_mrm(struct Mrm *m) {
    u8 b = fetch8();
    int use_ss = 0;
    m->mod = b >> 6; m->reg = (b >> 3) & 7; m->rm = b & 7;
    if (m->mod == 3) { m->isreg = 1; m->off = 0; m->seg = 0; return; }
    m->isreg = 0;
    switch (m->rm) {
        case 0: m->off = (u16)(BX + SI); break;
        case 1: m->off = (u16)(BX + DI); break;
        case 2: m->off = (u16)(BP + SI); use_ss = 1; break;
        case 3: m->off = (u16)(BP + DI); use_ss = 1; break;
        case 4: m->off = SI; break;
        case 5: m->off = DI; break;
        case 6: if (m->mod == 0) m->off = fetch16(); else { m->off = BP; use_ss = 1; } break;
        case 7: m->off = BX; break;
    }
    if (m->mod == 1) { u8 d = fetch8(); m->off = (u16)(m->off + (i16)(signed char)d); }
    else if (m->mod == 2) m->off = (u16)(m->off + fetch16());
    m->seg = seg_ovr ? sreg[seg_ovr & 3] : sreg[use_ss ? 2 : 3];
}
static u16 reg8_get(int i) { return i < 4 ? (u16)(r[i] & 0xFF) : (u16)(r[i - 4] >> 8); }
static void reg8_set(int i, u16 v) {
    if (i < 4) r[i] = (u16)((r[i] & 0xFF00) | (v & 0xFF));
    else r[i - 4] = (u16)((r[i - 4] & 0x00FF) | ((v & 0xFF) << 8));
}
static u16 mread(struct Mrm *m, int bits) {
    if (m->isreg) {
        if (!bits) return reg8_get(m->rm);
        return r[m->rm];
    }
    return bits ? rd16(m->seg, m->off) : rd8(m->seg, m->off);
}
static void mwrite(struct Mrm *m, int bits, u16 v) {
    if (m->isreg) {
        if (!bits) reg8_set(m->rm, v); else r[m->rm] = v;
        return;
    }
    if (bits) wr16(m->seg, m->off, v); else wr8(m->seg, m->off, (u8)v);
}
static int cond_jcc(int cc) {
    switch (cc) {
        case 0: return f_of; case 1: return !f_of; case 2: return f_cf; case 3: return !f_cf;
        case 4: return f_zf; case 5: return !f_zf; case 6: return f_cf || f_zf; case 7: return !(f_cf || f_zf);
        case 8: return f_sf; case 9: return !f_sf; case 10: return f_pf; case 11: return !f_pf;
        case 12: return f_sf != f_of; case 13: return f_sf == f_of; case 14: return f_zf || (f_sf != f_of); default: return !f_zf && (f_sf == f_of);
    }
}

/* ---------------- the 8086 interpreter ---------------- */
static void dos_step(void) {
    u8 op, rep = 0;
    struct Mrm m;
    seg_ovr = 0;
    for (;;) {
        op = fetch8();
        if (op == 0x26) { seg_ovr = 0xFF | 0; continue; }
        if (op == 0x2E) { seg_ovr = 0xFF | 1; continue; }
        if (op == 0x36) { seg_ovr = 0xFF | 2; continue; }
        if (op == 0x3E) { seg_ovr = 0xFF | 3; continue; }
        if (op == 0xF0) continue;
        if (op == 0xF2 || op == 0xF3) { rep = op; continue; }
        break;
    }
    dos_steps++;
    if (op >= 0x40 && op <= 0x47) { int i = op - 0x40; u16 old = r[i]; r[i] = (u16)(old + 1); set_flag(&f_zf, r[i] == 0); set_flag(&f_sf, (r[i] & 0x8000) != 0); set_flag(&f_of, old == 0x7FFF); return; }
    if (op >= 0x48 && op <= 0x4F) { int i = op - 0x48; u16 old = r[i]; r[i] = (u16)(old - 1); set_flag(&f_zf, r[i] == 0); set_flag(&f_sf, (r[i] & 0x8000) != 0); set_flag(&f_of, old == 0x8000); return; }
    if (op >= 0x50 && op <= 0x57) { push16(r[op - 0x50]); return; }
    if (op >= 0x58 && op <= 0x5F) { r[op - 0x58] = pop16(); return; }
    if (op >= 0x70 && op <= 0x7F) { i16 d = (i16)(signed char)fetch8(); if (cond_jcc(op & 15)) ip = (u16)(ip + d); return; }
    if (op >= 0x91 && op <= 0x97) { int i = op - 0x90; u16 t = AX; AX = r[i]; r[i] = t; return; }
    if (op >= 0xB0 && op <= 0xB7) { u8 v = fetch8(); int i = op - 0xB0; if (i < 4) r[i] = (u16)((r[i] & 0xFF00) | v); else r[i - 4] = (u16)((r[i - 4] & 0x00FF) | ((u16)v << 8)); return; }
    if (op >= 0xB8 && op <= 0xBF) { r[op - 0xB8] = fetch16(); return; }
    if (op >= 0x06 && op <= 0x1F && (op == 0x06 || op == 0x07 || op == 0x0E || op == 0x16 || op == 0x17 || op == 0x1E || op == 0x1F)) {
        switch (op) {
            case 0x06: push16(sreg[0]); return;
            case 0x07: sreg[0] = pop16(); return;
            case 0x0E: sreg[1] = pop16(); return;
            case 0x16: sreg[2] = pop16(); return;
            case 0x17: sreg[3] = pop16(); return;
            case 0x1E: push16(sreg[3]); return;
            case 0x1F: sreg[3] = pop16(); return;
        }
    }
    switch (op) {
        case 0x00: case 0x01: case 0x02: case 0x03: case 0x04: case 0x05: case 0x08: case 0x09:
        case 0x0A: case 0x0B: case 0x0C: case 0x0D: case 0x10: case 0x11: case 0x12: case 0x13:
        case 0x18: case 0x19: case 0x1A: case 0x1B: case 0x1C: case 0x1D: case 0x20: case 0x21:
        case 0x22: case 0x23: case 0x24: case 0x25: case 0x28: case 0x29: case 0x2A: case 0x2B:
        case 0x2C: case 0x2D: case 0x30: case 0x31: case 0x32: case 0x33: case 0x34: case 0x35:
        case 0x38: case 0x39: case 0x3A: case 0x3B: case 0x3C: case 0x3D: {
            int aluop = op >> 3;
            if (aluop == 7) aluop = 7;   /* CMP */
            /* op>>3 gives: 0 ADD,1 OR,2 ADC,3 SBB,4 AND,5 SUB,6 XOR,7 CMP */
            if ((op & 7) < 4) {
                int bits = op & 1;
                decode_mrm(&m);
                if ((op & 2) == 0) {
                    u16 a = mread(&m, bits), b = bits ? r[m.reg] : reg8_get(m.reg);
                    mwrite(&m, bits, alu(aluop, a, b, bits));
                } else {
                    u16 a = bits ? r[m.reg] : reg8_get(m.reg), b = mread(&m, bits), res = alu(aluop, a, b, bits);
                    if (aluop != 7) { if (bits) r[m.reg] = res; else reg8_set(m.reg, res); }
                }
            } else {
                int bits = op & 1;
                u16 b = fetch16();
                if (!bits) b &= 0xFF;
                AX = alu(aluop, AX, b, bits);
            }
            return;
        }
        case 0x80: case 0x81: case 0x82: case 0x83: {
            int bits = (op != 0x80 && op != 0x82);
            u16 b;
            decode_mrm(&m);
            if (op == 0x81) b = fetch16();
            else { b = fetch8(); if (op == 0x83) b = (u16)(i16)(signed char)b; }
            mwrite(&m, bits, alu(m.reg, mread(&m, bits), b, bits));
            return;
        }
        case 0x84: case 0x85: {
            int bits = op & 1; u16 a, b;
            decode_mrm(&m);
            a = mread(&m, bits); b = bits ? r[m.reg] : reg8_get(m.reg);
            a &= b;
            set_flag(&f_zf, a == 0); set_flag(&f_sf, bits ? ((a & 0x8000) != 0) : ((a & 0x80) != 0)); set_flag(&f_pf, parity8((u8)a));
            f_cf = f_of = 0;
            return;
        }
        case 0x86: case 0x87: {
            int bits = op & 1; u16 a, b;
            decode_mrm(&m);
            a = mread(&m, bits); b = bits ? r[m.reg] : reg8_get(m.reg);
            mwrite(&m, bits, b);
            if (bits) r[m.reg] = a; else reg8_set(m.reg, a);
            return;
        }
        case 0x88: case 0x89: decode_mrm(&m); mwrite(&m, op & 1, (op & 1) ? r[m.reg] : reg8_get(m.reg)); return;
        case 0x8A: case 0x8B: {
            int bits = op & 1; u16 v;
            decode_mrm(&m);
            v = mread(&m, bits);
            if (bits) r[m.reg] = v; else reg8_set(m.reg, v);
            return;
        }
        case 0x8C: decode_mrm(&m); mwrite(&m, 1, sreg[m.reg & 3]); return;
        case 0x8D: decode_mrm(&m); r[m.reg] = m.off; return;
        case 0x8E: decode_mrm(&m); sreg[m.reg & 3] = mread(&m, 1); return;
        case 0x8F: decode_mrm(&m); mwrite(&m, 1, pop16()); return;
        case 0x68: push16(fetch16()); return;
        case 0x6A: push16((u16)(i16)(signed char)fetch8()); return;
        case 0x60: { u16 t = SP; push16(AX); push16(CX); push16(DX); push16(BX); push16(t); push16(BP); push16(SI); push16(DI); return; }
        case 0x61: { DI = pop16(); SI = pop16(); BP = pop16(); pop16(); BX = pop16(); DX = pop16(); CX = pop16(); AX = pop16(); return; }
        case 0x6C: case 0x6D: case 0x6E: case 0x6F: return;
        case 0x90: return;
        case 0x98: AX = (u16)(i16)(signed char)(AX & 0xFF); return;
        case 0x99: DX = (AX & 0x8000) ? 0xFFFF : 0; return;
        case 0x9A: { u16 nip = fetch16(), ncs = fetch16(); push16(sreg[1]); push16(ip); sreg[1] = ncs; ip = nip; return; }
        case 0x9C: push16((u16)((f_cf ? 1 : 0) | 2 | (f_pf ? 4 : 0) | (f_af ? 0x10 : 0) | (f_zf ? 0x40 : 0) | (f_sf ? 0x80 : 0) | (f_of ? 0x800 : 0) | 0xF002)); return;
        case 0x9D: { u16 v = pop16(); f_cf = v & 1; f_pf = (v >> 2) & 1; f_af = (v >> 4) & 1; f_zf = (v >> 6) & 1; f_sf = (v >> 7) & 1; f_of = (v >> 11) & 1; return; }
        case 0x9E: { u8 a = (u8)(AX >> 8); f_sf = a & 0x80; f_zf = a & 0x40; f_af = a & 0x10; f_pf = a & 4; f_cf = a & 1; return; }
        case 0x9F: { AX = (u16)((AX & 0x00FF) | (((f_sf ? 0x80 : 0) | (f_zf ? 0x40 : 0) | (f_af ? 0x10 : 0) | (f_pf ? 4 : 0) | 2 | (f_cf ? 1 : 0)) << 8)); return; }
        case 0xA0: case 0xA1: case 0xA2: case 0xA3: {
            int bits = op & 1; u16 off = fetch16();
            u16 seg = seg_ovr ? sreg[seg_ovr & 3] : sreg[3];
            if (op == 0xA0 || op == 0xA1) { u16 v = bits ? rd16(seg, off) : rd8(seg, off); if (bits) AX = v; else AX = (u16)((AX & 0xFF00) | v); }
            else { if (bits) wr16(seg, off, AX); else wr8(seg, off, (u8)AX); }
            return;
        }
        case 0xA4: case 0xA5: case 0xAA: case 0xAB: case 0xAC: case 0xAD: case 0xA6: case 0xA7: case 0xAE: case 0xAF: {
            int bits = op & 1;
            u16 sseg = seg_ovr ? sreg[seg_ovr & 3] : sreg[3];
            int count = CX;
            if (rep && CX == 0) return;
            do {
                if (op == 0xA4 || op == 0xA5) { if (bits) wr16(sreg[0], DI, rd16(sseg, SI)); else wr8(sreg[0], DI, rd8(sseg, SI)); SI = (u16)(SI + (f_sf ? -bits - 1 : bits + 1)); DI = (u16)(DI + (f_sf ? -bits - 1 : bits + 1)); }
                else if (op == 0xAA || op == 0xAB) { if (bits) wr16(sreg[0], DI, AX); else wr8(sreg[0], DI, (u8)AX); DI = (u16)(DI + (f_sf ? -bits - 1 : bits + 1)); }
                else if (op == 0xAC || op == 0xAD) { if (bits) AX = rd16(sseg, SI); else AX = (u16)((AX & 0xFF00) | rd8(sseg, SI)); SI = (u16)(SI + (f_sf ? -bits - 1 : bits + 1)); }
                else if (op == 0xA6 || op == 0xA7) { u16 a = bits ? rd16(sseg, SI) : rd8(sseg, SI), b = bits ? rd16(sreg[0], DI) : rd8(sreg[0], DI); u16 rv = alu(7, a, b, bits); (void)rv; SI = (u16)(SI + (f_sf ? -bits - 1 : bits + 1)); DI = (u16)(DI + (f_sf ? -bits - 1 : bits + 1)); }
                else { u16 a = bits ? AX : (AX & 0xFF), b = bits ? rd16(sreg[0], DI) : rd8(sreg[0], DI); alu(7, a, b, bits); DI = (u16)(DI + (f_sf ? -bits - 1 : bits + 1)); }
                if (!rep) break;
                CX--;
            } while (CX > 0 && !(rep == 0xF3 ? f_zf : !f_zf) && !(op == 0xA4 || op == 0xA5 || op == 0xAA || op == 0xAB || op == 0xAC || op == 0xAD));
            if (rep) CX = 0;
            (void)count;
            return;
        }
        case 0xA8: case 0xA9: {
            int bits = op & 1; u16 b = fetch16();
            u16 a = bits ? AX : (AX & 0xFF);
            if (!bits) b &= 0xFF;
            a &= b;
            set_flag(&f_zf, a == 0); set_flag(&f_sf, bits ? ((a & 0x8000) != 0) : ((a & 0x80) != 0)); f_cf = f_of = 0;
            return;
        }
        case 0xC2: { u16 n = fetch16(); ip = pop16(); SP = (u16)(SP + n); return; }
        case 0xC3: ip = pop16(); return;
        case 0xC4: case 0xC5: {
            decode_mrm(&m);
            r[m.reg] = rd16(m.seg, m.off);
            sreg[op == 0xC4 ? 0 : 3] = rd16(m.seg, (u16)(m.off + 2));
            return;
        }
        case 0xC6: case 0xC7: decode_mrm(&m); mwrite(&m, op & 1, op & 1 ? fetch16() : fetch8()); return;
        case 0xCA: { u16 n = fetch16(); ip = pop16(); sreg[1] = pop16(); SP = (u16)(SP + n); return; }
        case 0xCB: ip = pop16(); sreg[1] = pop16(); return;
        case 0xCC: dos_int(3); return;
        case 0xCD: { u8 n = fetch8(); dos_int(n); return; }
        case 0xCF: { ip = pop16(); sreg[1] = pop16(); { u16 v = pop16(); f_cf = v & 1; f_pf = (v >> 2) & 1; f_af = (v >> 4) & 1; f_zf = (v >> 6) & 1; f_sf = (v >> 7) & 1; f_of = (v >> 11) & 1; } return; }
        case 0xD0: case 0xD1: case 0xD2: case 0xD3: case 0xC0: case 0xC1: {
            int bits = op & 1; int cnt;
            decode_mrm(&m);
            if (op == 0xC0 || op == 0xC1) cnt = fetch8(); else cnt = (op & 2) ? (CX & 0xFF) : 1;
            cnt &= 31;
            {
                u16 v = mread(&m, bits); int i;
                for (i = 0; i < cnt; i++) {
                    if (m.reg == 0) { u16 top = bits ? (u16)(v >> 15) : (u16)((v >> 7) & 1); v = (u16)((v << 1) | top); f_cf = top; }
                    else if (m.reg == 1) { u16 low = bits ? (v & 1) : (v & 1); v = bits ? (u16)((v >> 1) | (low << 15)) : (u16)(((v >> 1) & 0xFF) | (low << 7)); f_cf = low; }
                    else if (m.reg == 4 || m.reg == 6) { f_cf = bits ? (v >> 15) & 1 : (v >> 7) & 1; v = (u16)(v << 1); if (bits) { set_flag(&f_zf, v == 0); set_flag(&f_sf, (v & 0x8000) != 0); } }
                    else if (m.reg == 5) { f_cf = v & 1; v = bits ? (u16)(v >> 1) : (u16)((v >> 1) & 0xFF); if (bits) { set_flag(&f_zf, v == 0); set_flag(&f_sf, 0); } }
                    else if (m.reg == 7) { f_cf = v & 1; v = bits ? (u16)((v >> 1) | (v & 0x8000)) : (u16)(((v >> 1) & 0xFF) | (v & 0x80)); set_flag(&f_zf, (v & (bits ? 0xFFFF : 0xFF)) == 0); }
                }
                mwrite(&m, bits, v);
            }
            return;
        }
        case 0xD7: AX = (u16)((AX & 0xFF00) | rd8(sreg[3], (u16)(BX + (AX & 0xFF)))); return;
        case 0xE0: case 0xE1: case 0xE2: case 0xE3: {
            i16 d = (i16)(signed char)fetch8();
            if (op == 0xE3) { if (CX == 0) ip = (u16)(ip + d); return; }
            CX--;
            if ((op == 0xE2) || ((op == 0xE1 && f_zf) || (op == 0xE0 && !f_zf))) ip = (u16)(ip + d);
            return;
        }
        case 0xE4: case 0xE5: (void)fetch8(); AX = 0xFFFF; return;
        case 0xE8: { i16 d = (i16)fetch16(); push16(ip); ip = (u16)(ip + d); return; }
        case 0xE9: { i16 d = (i16)fetch16(); ip = (u16)(ip + d); return; }
        case 0xEA: { u16 nip = fetch16(), ncs = fetch16(); sreg[1] = ncs; ip = nip; return; }
        case 0xEB: { i16 d = (i16)(signed char)fetch8(); ip = (u16)(ip + d); return; }
        case 0xF4: dos_exit = 1; return;
        case 0xF5: f_cf = !f_cf; return;
        case 0xF6: case 0xF7: {
            int bits = op & 1;
            decode_mrm(&m);
            if (m.reg == 0 || m.reg == 1) { u16 b = bits ? fetch16() : fetch8(); u16 a = mread(&m, bits) & b; set_flag(&f_zf, a == 0); set_flag(&f_sf, bits ? ((a & 0x8000) != 0) : ((a & 0x80) != 0)); f_cf = f_of = 0; }
            else if (m.reg == 2) mwrite(&m, bits, (u16)~mread(&m, bits));
            else if (m.reg == 3) { u16 v = mread(&m, bits); mwrite(&m, bits, (u16)(0 - v)); f_cf = v != 0; }
            else if (m.reg == 4) { u32 x = bits ? (u32)AX * mread(&m, 1) : (u32)(AX & 0xFF) * mread(&m, 0); if (bits) { AX = (u16)x; DX = (u16)(x >> 16); } else AX = (u16)x; f_cf = DX != 0; }
            else if (m.reg == 5) { i32 x = bits ? (i32)(i16)AX * (i32)(i16)mread(&m, 1) : (i32)(i8)(AX & 0xFF) * (i32)(i8)mread(&m, 0); if (bits) { AX = (u16)x; DX = (u16)(x >> 16); } else AX = (u16)x; }
            else if (m.reg == 6) {
                u32 dv = bits ? (((u32)DX << 16) | AX) : AX, b = mread(&m, bits);
                if (b == 0) { dos_exit = 1; return; }
                if (bits) { AX = (u16)(dv / b); DX = (u16)(dv % b); } else { AX = (u16)((u16)(dv / b) & 0xFF) | (u16)((u16)(dv % b) << 8); }
            } else if (m.reg == 7) {
                i32 dv = bits ? (i32)(((u32)DX << 16) | AX) : (i32)(i16)AX, b = (i16)mread(&m, bits);
                if (b == 0) { dos_exit = 1; return; }
                if (bits) { AX = (u16)(dv / b); DX = (u16)(dv % b); } else AX = (u16)((u16)(dv / b) & 0xFF) | (u16)((dv % b) << 8);
            }
            return;
        }
        case 0xF8: f_cf = 0; return;
        case 0xF9: f_cf = 1; return;
        case 0xFA: case 0xFB: return;
        case 0xFC: f_sf = 0; return;
        case 0xFD: f_sf = 1; return;
        case 0xFE: case 0xFF: {
            int bits = op & 1;
            decode_mrm(&m);
            if (m.reg == 0) { u16 v = (u16)(mread(&m, bits) + 1); mwrite(&m, bits, v); set_flag(&f_zf, (v & (bits ? 0xFFFF : 0xFF)) == 0); set_flag(&f_sf, bits ? ((v & 0x8000) != 0) : ((v & 0x80) != 0)); }
            else if (m.reg == 1) { u16 v = (u16)(mread(&m, bits) - 1); mwrite(&m, bits, v); set_flag(&f_zf, (v & (bits ? 0xFFFF : 0xFF)) == 0); set_flag(&f_sf, bits ? ((v & 0x8000) != 0) : ((v & 0x80) != 0)); }
            else if (m.reg == 2) { u16 t = mread(&m, 1); push16(ip); ip = t; }
            else if (m.reg == 4) { ip = mread(&m, 1); }
            else if (m.reg == 6) push16(mread(&m, 1));
            else if (m.reg == 3 || m.reg == 5) {
                u16 off = rd16(m.seg, m.off), seg = rd16(m.seg, (u16)(m.off + 2));
                if (m.reg == 3) { push16(sreg[1]); push16(ip); }
                sreg[1] = seg; ip = off;
            }
            return;
        }
        default: dos_exit = 1; return;
    }
}

/* ---------------- load and run ---------------- */
int dos_run(const char *path_in) {
    char full[200];
    u8 *src = NULL; u32 len = 0;
    char p[160];
    int i;
    if (!path_in || !path_in[0]) return 0;
    dos_path(path_in, full, sizeof(full));
    if (g_drive == 1) { if (!fat_read(full, &src, &len)) { term_printf("I cannot find '%s' on D:.", path_in); return 0; } }
    else if (!fs_read(full, &src, &len)) { term_printf("I cannot find '%s'.", path_in); return 0; }
    mem = (u8 *)kmalloc(1024 * 1024);
    if (!mem) { kfree(src); term_print("Not enough memory for the DOS program."); return 0; }
    memset(mem, 0, 1024 * 1024);
    memset(r, 0, sizeof(r));
    memset(files, 0, sizeof(files));
    dos_exit = 0; dos_steps = 0; dos_find_n = 0; dos_find_i = 0;
    f_cf = f_zf = f_sf = f_of = f_af = f_pf = 0;
    /* PSP at 0x1000 */
    {
        u16 psp = 0x1000;
        wr16(psp, 0, 0x20CD);            /* INT 20h */
        wr16(psp, 2, 0xA000);
        wr8(psp, 5, 0x9A); wr16(psp, 6, 0xFEF0); wr16(psp, 8, 0xF01D);
        wr16(psp, 0x2C, 0);
        wr8(psp, 0x80, 0); wr8(psp, 0x81, 0x0D);
        sreg[0] = sreg[1] = sreg[2] = sreg[3] = psp;
        dta_seg = psp; dta_off = 0x80;
    }
    if (len >= 2 && src[0] == 'M' && src[1] == 'Z') {
        /* MZ EXE */
        u16 cblp = (u16)(src[2] | (src[3] << 8));
        u16 cp = (u16)(src[4] | (src[5] << 8));
        u16 crlc = (u16)(src[6] | (src[7] << 8));
        u16 cparhdr = (u16)(src[8] | (src[9] << 8));
        u16 e_ss = (u16)(src[0x0E] | (src[0x0F] << 8));
        u16 e_sp = (u16)(src[0x10] | (src[0x11] << 8));
        u16 e_ip = (u16)(src[0x14] | (src[0x15] << 8));
        u16 e_cs = (u16)(src[0x16] | (src[0x17] << 8));
        u16 lfarlc = (u16)(src[0x18] | (src[0x19] << 8));
        u32 img = (u32)cparhdr * 16;
        u32 size = (u32)cp * 512;
        u16 load_seg = 0x1010;
        if (cblp) size = size - 512 + cblp;
        if (size > len) size = len;
        if (img >= len || size <= img) { kfree(mem); kfree(src); term_print("This DOS .exe file is not valid."); return 0; }
        size -= img;
        if (size > 600 * 1024) size = 600 * 1024;
        memcpy(mem + ((u32)load_seg << 4), src + img, size);
        for (i = 0; i < crlc && lfarlc + i * 4 + 4 <= (int)len; i++) {
            u16 off = (u16)(src[lfarlc + i * 4] | (src[lfarlc + i * 4 + 1] << 8));
            u16 seg = (u16)(src[lfarlc + i * 4 + 2] | (src[lfarlc + i * 4 + 3] << 8));
            u32 a = (((u32)load_seg + seg) << 4) + off;
            if ((a & 0xFFFFF) + 2 <= 1024 * 1024) {
                u16 v = (u16)(mem[a & 0xFFFFF] | (mem[(a + 1) & 0xFFFFF] << 8));
                v = (u16)(v + load_seg);
                mem[a & 0xFFFFF] = (u8)v; mem[(a + 1) & 0xFFFFF] = (u8)(v >> 8);
            }
        }
        sreg[1] = (u16)(load_seg + e_cs); ip = e_ip;
        sreg[2] = (u16)(load_seg + e_ss); SP = e_sp;
        sreg[3] = 0x1000; sreg[0] = 0x1000;
    } else {
        if (len > 600 * 1024) len = 600 * 1024;
        memcpy(mem + ((u32)0x1000 << 4) + 0x100, src, len);
        sreg[1] = 0x1000; ip = 0x100;
        sreg[2] = 0x1000; SP = 0xFFFE;
        sreg[3] = 0x1000; sreg[0] = 0x1000;
    }
    kfree(src);
    cur_attr = 0x07;
    scr_clear();
    AX = 0; BX = 0; CX = 0; DX = 0; SI = 0; DI = 0; BP = 0;
    gfx_target_screen(); gfx_noclip();
    while (!dos_exit && dos_steps < 60000000) {
        dos_step();
        if ((dos_steps & 1023) == 0 || ui_mouse_moved()) { dos_draw(); input_frame_end(); }
    }
    for (i = 0; i < 8; i++) if (files[i].used) dos_close(i);
    kfree(mem);
    mem = NULL;
    return 1;
}
