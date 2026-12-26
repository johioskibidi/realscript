/* ROS (RealOS) input: IDT, PIC, PIT timer, PS/2 keyboard and mouse. */
#include "os.h"

/* ---------- IDT ---------- */
struct IdtEnt { u16 lo; u16 sel; u8 zero; u8 flags; u16 hi; } __attribute__((packed));
static struct IdtEnt idt[256];
struct IdtPtr { u16 limit; u32 base; } __attribute__((packed));

extern void isr_timer(void), isr_kbd(void), isr_mouse(void), isr_default(void);
void timer_irq(void);
void kbd_irq(void);
void mouse_irq(void);
void isr_default_c(void);
void isr_default_c(void) { for (;;) hlt(); }

static void idt_set(int n, void (*fn)(void)) {
    u32 a = (u32)fn;
    idt[n].lo = (u16)(a & 0xFFFF);
    idt[n].sel = 0x08;
    idt[n].zero = 0;
    idt[n].flags = 0x8E;
    idt[n].hi = (u16)(a >> 16);
}
void idt_init(void) {
    struct IdtPtr p;
    int i;
    for (i = 0; i < 256; i++) idt_set(i, isr_default);
    idt_set(0x20, isr_timer);
    idt_set(0x21, isr_kbd);
    idt_set(0x2C, isr_mouse);
    p.limit = sizeof(idt) - 1;
    p.base = (u32)&idt;
    __asm__ volatile("lidt %0" : : "m"(p));
}

/* ---------- timer ---------- */
volatile u32 g_ticks_100 = 0;
u32 ticks_ms(void) { return g_ticks_100 * 10; }
void sleep_ms(u32 ms) {
    u32 end = g_ticks_100 + (ms + 9) / 10;
    while ((i32)(g_ticks_100 - end) < 0) hlt();
}
void timer_irq(void) {
    static u32 last_loops;
    u32 d = g_loop_count - last_loops;
    last_loops = g_loop_count;
    if (d > 1000) d = 1000;
    g_cpu_pct = (int)(d / 10);
    if (g_cpu_pct > 99) g_cpu_pct = 99;
    g_ticks_100++;
    outb(0x20, 0x20);
}

/* ---------- keyboard ---------- */
static u8 kdown[512], kpress[512];
static u8 shift_down, ctrl_down, alt_down, caps_lock;
static int kbuf[64];
static int kbuf_head, kbuf_tail;
static int ext_prefix;
static int e0_arg = 0;

static void kbuf_push(int code) {
    int next = (kbuf_head + 1) & 63;
    if (next != kbuf_tail) { kbuf[kbuf_head] = code; kbuf_head = next; }
}
int key_has_char(void) { return kbuf_head != kbuf_tail; }
int key_pop_event(void) {
    int v;
    if (kbuf_head == kbuf_tail) return 0;
    v = kbuf[kbuf_tail];
    kbuf_tail = (kbuf_tail + 1) & 63;
    return v;
}
int key_pop_char(void) {
    int v;
    if (kbuf_head == kbuf_tail) return 0;
    v = kbuf[kbuf_tail];
    if (v < 0 || v > 255) return 0;
    kbuf_tail = (kbuf_tail + 1) & 63;
    return v;
}
void key_flush_chars(void) { kbuf_tail = kbuf_head; }

struct KeyMap { u8 sc; u16 code; char ch; char ch_shift; };
static const struct KeyMap kmap[] = {
    {0x01, KM_ESCAPE, 0, 0}, {0x02, '1', '1', '!'}, {0x03, '2', '2', '@'}, {0x04, '3', '3', '#'},
    {0x05, '4', '4', '$'}, {0x06, '5', '5', '%'}, {0x07, '6', '6', '^'}, {0x08, '7', '7', '&'},
    {0x09, '8', '8', '*'}, {0x0A, '9', '9', '('}, {0x0B, '0', '0', ')'}, {0x0C, '-', '-', '_'},
    {0x0D, '=', '=', '+'}, {0x0E, KM_BACKSPACE, 8, 8}, {0x0F, KM_TAB, 9, 9},
    {0x10, 'q', 'q', 'Q'}, {0x11, 'w', 'w', 'W'}, {0x12, 'e', 'e', 'E'}, {0x13, 'r', 'r', 'R'},
    {0x14, 't', 't', 'T'}, {0x15, 'y', 'y', 'Y'}, {0x16, 'u', 'u', 'U'}, {0x17, 'i', 'i', 'I'},
    {0x18, 'o', 'o', 'O'}, {0x19, 'p', 'p', 'P'}, {0x1A, '[', '[', '{'}, {0x1B, ']', ']', '}'},
    {0x1C, KM_ENTER, 10, 10}, {0x1D, KM_CTRL, 0, 0},
    {0x1E, 'a', 'a', 'A'}, {0x1F, 's', 's', 'S'}, {0x20, 'd', 'd', 'D'}, {0x21, 'f', 'f', 'F'},
    {0x22, 'g', 'g', 'G'}, {0x23, 'h', 'h', 'H'}, {0x24, 'j', 'j', 'J'}, {0x25, 'k', 'k', 'K'},
    {0x26, 'l', 'l', 'L'}, {0x27, ';', ';', ':'}, {0x28, '\'', '\'', '"'}, {0x29, '`', '`', '~'},
    {0x2A, KM_LSHIFT, 0, 0}, {0x2B, '\\', '\\', '|'},
    {0x2C, 'z', 'z', 'Z'}, {0x2D, 'x', 'x', 'X'}, {0x2E, 'c', 'c', 'C'}, {0x2F, 'v', 'v', 'V'},
    {0x30, 'b', 'b', 'B'}, {0x31, 'n', 'n', 'N'}, {0x32, 'm', 'm', 'M'}, {0x33, ',', ',', '<'},
    {0x34, '.', '.', '>'}, {0x35, '/', '/', '?'}, {0x36, KM_RSHIFT, 0, 0},
    {0x37, '*', '*', '*'}, {0x38, KM_ALT, 0, 0}, {0x39, KM_SPACE, ' ', ' '}, {0x3A, 0x200 + 1, 0, 0},
    {0x3B, KM_F1, 0, 0}, {0x3C, KM_F2, 0, 0}, {0x3D, KM_F3, 0, 0}, {0x3E, KM_F4, 0, 0},
    {0x3F, KM_F5, 0, 0}, {0x40, KM_F6, 0, 0}, {0x41, KM_F7, 0, 0}, {0x42, KM_F8, 0, 0},
    {0x43, KM_F9, 0, 0}, {0x44, KM_F10, 0, 0}, {0x45, 0x200 + 2, 0, 0}, {0x46, 0x200 + 3, 0, 0},
    {0x47, KM_HOME, 0, 0}, {0x48, KM_UP, 0, 0}, {0x49, KM_PAGEUP, 0, 0}, {0x4A, '-', '-', '-'},
    {0x4B, KM_LEFT, 0, 0}, {0x4C, '5', '5', '5'}, {0x4D, KM_RIGHT, 0, 0}, {0x4E, '+', '+', '+'},
    {0x4F, KM_END, 0, 0}, {0x50, KM_DOWN, 0, 0}, {0x51, KM_PAGEDOWN, 0, 0}, {0x52, KM_INSERT, 0, 0},
    {0x53, KM_DELETE, 0, 0}, {0x57, KM_F11, 0, 0}, {0x58, KM_F12, 0, 0},
};
static const struct KeyMap emap[] = {
    {0x1C, KM_ENTER, 10, 10}, {0x1D, KM_CTRL, 0, 0}, {0x35, '/', '/', '?'}, {0x38, KM_ALT, 0, 0},
    {0x47, KM_HOME, 0, 0}, {0x48, KM_UP, 0, 0}, {0x49, KM_PAGEUP, 0, 0}, {0x4B, KM_LEFT, 0, 0},
    {0x4D, KM_RIGHT, 0, 0}, {0x4F, KM_END, 0, 0}, {0x50, KM_DOWN, 0, 0}, {0x51, KM_PAGEDOWN, 0, 0},
    {0x52, KM_INSERT, 0, 0}, {0x53, KM_DELETE, 0, 0},
};
static const struct KeyMap *find_key(u8 sc) {
    unsigned int i;
    if (ext_prefix) {
        for (i = 0; i < sizeof(emap) / sizeof(emap[0]); i++) if (emap[i].sc == sc) return &emap[i];
        return NULL;
    }
    for (i = 0; i < sizeof(kmap) / sizeof(kmap[0]); i++) if (kmap[i].sc == sc) return &kmap[i];
    return NULL;
}
void kbd_irq(void) {
    u8 sc = inb(0x60);
    if (sc == 0xE0) { ext_prefix = 1; outb(0x20, 0x20); return; }
    if (sc == 0xE1) { ext_prefix = 0; outb(0x20, 0x20); return; }
    {
        int make = !(sc & 0x80);
        const struct KeyMap *k = find_key((u8)(sc & 0x7F));
        ext_prefix = 0;
        if (k) {
            u16 code = k->code;
            if (code == KM_LSHIFT || code == KM_RSHIFT) { shift_down = make ? 1 : 0; kdown[code] = make; }
            else if (code == KM_CTRL) { ctrl_down = make ? 1 : 0; kdown[code] = make; }
            else if (code == KM_ALT) { alt_down = make ? 1 : 0; kdown[code] = make; }
            else if (code >= 0x200 && code < 0x204) { if (make) { if (code == 0x201) caps_lock = !caps_lock; } }
            else if (code < 256) {
                if (make) {
                    if (!kdown[code]) kpress[code] = 1;
                    kdown[code] = 1;
                    if ((k->ch >= 'a' && k->ch <= 'z')) {
                        int up = (shift_down ^ caps_lock) ? 1 : 0;
                        kbuf_push(up ? (k->ch - 32) : k->ch);
                    } else if (k->ch) {
                        kbuf_push(shift_down ? k->ch_shift : k->ch);
                    }
                } else kdown[code] = 0;
            } else {
                if (make) {
                    if (!kdown[code]) kpress[code] = 1;
                    kdown[code] = 1;
                    if (code == KM_SPACE) kbuf_push(' ');
                    else if (code == KM_ENTER) kbuf_push('\n');
                    else if (code == KM_TAB) kbuf_push('\t');
                    else if (code == KM_BACKSPACE) kbuf_push('\b');
                    else if (code == KM_ESCAPE) kbuf_push(27);
                    else if (code == KM_LEFT || code == KM_RIGHT || code == KM_UP || code == KM_DOWN || code == KM_HOME || code == KM_END || code == KM_PAGEUP || code == KM_PAGEDOWN || code == KM_DELETE || code == KM_INSERT) kbuf_push(code);
                } else kdown[code] = 0;
            }
        }
    }
    outb(0x20, 0x20);
}
static int key_code(const char *name) {
    char b[24];
    unsigned int i, n = 0;
    if (!name) return -1;
    while (*name && n < sizeof(b) - 1) b[n++] = (char)((*name >= 'A' && *name <= 'Z') ? *name + 32 : *name), name++;
    b[n] = 0;
    if (n == 1) return (unsigned char)b[0];
    if (streq(b, "space")) return KM_SPACE;
    if (streq(b, "enter") || streq(b, "return")) return KM_ENTER;
    if (streq(b, "backspace")) return KM_BACKSPACE;
    if (streq(b, "delete")) return KM_DELETE;
    if (streq(b, "escape") || streq(b, "esc")) return KM_ESCAPE;
    if (streq(b, "tab")) return KM_TAB;
    if (streq(b, "left") || streq(b, "arrowleft")) return KM_LEFT;
    if (streq(b, "right") || streq(b, "arrowright")) return KM_RIGHT;
    if (streq(b, "up") || streq(b, "arrowup")) return KM_UP;
    if (streq(b, "down") || streq(b, "arrowdown")) return KM_DOWN;
    if (streq(b, "home")) return KM_HOME;
    if (streq(b, "end")) return KM_END;
    if (streq(b, "pageup")) return KM_PAGEUP;
    if (streq(b, "pagedown")) return KM_PAGEDOWN;
    if (streq(b, "insert")) return KM_INSERT;
    if (streq(b, "shift")) return KM_LSHIFT;
    if (streq(b, "ctrl") || streq(b, "control")) return KM_CTRL;
    if (streq(b, "alt")) return KM_ALT;
    if (streq(b, "capslock")) return 0x201;
    if (streq(b, "f1")) return KM_F1;
    if (streq(b, "f2")) return KM_F2;
    if (streq(b, "f3")) return KM_F3;
    if (streq(b, "f4")) return KM_F4;
    if (streq(b, "f5")) return KM_F5;
    if (streq(b, "f6")) return KM_F6;
    if (streq(b, "f7")) return KM_F7;
    if (streq(b, "f8")) return KM_F8;
    if (streq(b, "f9")) return KM_F9;
    if (streq(b, "f10")) return KM_F10;
    if (streq(b, "f11")) return KM_F11;
    if (streq(b, "f12")) return KM_F12;
    (void)i;
    return -1;
}
int key_down(const char *name) { int c = key_code(name); return c >= 0 && c < 512 ? kdown[c] : 0; }
int key_pressed(const char *name) { int c = key_code(name); return c >= 0 && c < 512 ? kpress[c] : 0; }
int key_ctrl(void) { return ctrl_down; }
int key_shift(void) { return shift_down; }

/* ---------- mouse ---------- */
static int g_mx, g_my, g_mb, g_click;
static volatile int g_click_next;
static volatile int g_wheel, g_dx, g_dy;
static int g_mx_max, g_my_max;
void mouse_set_pos(int x, int y) { g_mx = x; g_my = y; }
int mouse_x(void) { return g_mx; }
int mouse_y(void) { return g_my; }
int mouse_down(int b) { return (g_mb & (1 << b)) != 0; }
int mouse_clicked(int b) { return (g_click & (1 << b)) != 0; }
int mouse_consumed(void) { return 0; }
int mouse_wheel(void) { return g_wheel; }
int mouse_dx(void) { return g_dx; }
int mouse_dy(void) { return g_dy; }
static u8 mouse_pkt[4];
static int mouse_idx, mouse_wheel_mode;
static void ps2_wait_write(void) { int i; for (i = 0; i < 100000; i++) if (!(inb(0x64) & 2)) return; }
static int ps2_wait_read(void) { int i; for (i = 0; i < 100000; i++) if (inb(0x64) & 1) return 1; return 0; }
static void ps2_flush(void) { int i; for (i = 0; i < 64; i++) { if (!(inb(0x64) & 1)) break; (void)inb(0x60); } }
static void mouse_cmd(u8 c) {
    ps2_flush();
    ps2_wait_write(); outb(0x64, 0xD4);
    ps2_wait_write(); outb(0x60, c);
    ps2_wait_read(); (void)inb(0x60);
}
void mouse_irq(void) {
    u8 st = inb(0x64);
    if ((st & 1) && (st & 0x20)) {
        u8 b = inb(0x60);
        if (!(mouse_idx == 0 && !(b & 0x08))) {
            mouse_pkt[mouse_idx++] = b;
            if (mouse_idx == (mouse_wheel_mode ? 4 : 3)) {
                int dx, dy, nb;
                int wh = 0;
                mouse_idx = 0;
                dx = (int)mouse_pkt[1] - ((mouse_pkt[0] & 0x10) ? 256 : 0);
                dy = (int)mouse_pkt[2] - ((mouse_pkt[0] & 0x20) ? 256 : 0);
                nb = mouse_pkt[0] & 7;
                if (mouse_wheel_mode) {
                    wh = (int)(mouse_pkt[3] & 15);
                    if (wh >= 8) wh -= 16;
                }
                g_mx += dx; g_my -= dy;
                if (g_mx < 0) g_mx = 0;
                if (g_my < 0) g_my = 0;
                if (g_mx > g_mx_max) g_mx = g_mx_max;
                if (g_my > g_my_max) g_my = g_my_max;
                g_dx += dx; g_dy -= dy; g_wheel += wh;
                g_click_next |= nb & ~g_mb;
                g_mb = nb;
            }
        }
    } else if (st & 1) {
        (void)inb(0x60);
    }
    outb(0xA0, 0x20);
    outb(0x20, 0x20);
}
void input_frame_end(void) {
    int i;
    u32 fl;
    __asm__ volatile("pushfl; popl %0; cli" : "=r"(fl));
    g_click = g_click_next;
    g_click_next = 0;
    g_dx = 0; g_dy = 0; g_wheel = 0;
    for (i = 0; i < 512; i++) kpress[i] = 0;
    __asm__ volatile("pushl %0; popfl" : : "r"(fl));
}

/* ---------- ROS UI software cursor and Ctrl+Alt+G hotkey ---------- */
static const u16 ui_cursor_bits[16] = {
    0x8000, 0xC000, 0xE000, 0xF000, 0xF800, 0xFC00, 0xFE00, 0xFF00,
    0xFF80, 0xFFC0, 0xFE00, 0xEC00, 0x8E00, 0x0700, 0x0300, 0x0100
};
static int ui_cursor_on = 1;
static int ui_last_mx = -1, ui_last_my = -1;
int ui_cursor_enabled(void) { return ui_cursor_on; }
void ui_cursor_enable(void) { ui_cursor_on = 1; }
void ui_hotkey_poll(void) {
    if (key_pressed("g") && key_down("ctrl") && key_down("alt")) ui_cursor_on = 1;
}
int ui_mouse_moved(void) {
    int x = mouse_x(), y = mouse_y();
    if (x != ui_last_mx || y != ui_last_my) { ui_last_mx = x; ui_last_my = y; return 1; }
    return 0;
}
void ui_cursor_draw(void) {
    int x = mouse_x(), y = mouse_y(), r, c;
    if (!ui_cursor_on) return;
    gfx_noclip();
    for (r = 0; r < 16; r++) for (c = 0; c < 16; c++) if (ui_cursor_bits[r] & (0x8000 >> c)) {
        gfx_fill(x + c - 1, y + r, 3, 1, 0x000000);
        gfx_fill(x + c, y + r - 1, 1, 3, 0x000000);
    }
    for (r = 0; r < 16; r++) for (c = 0; c < 16; c++) if (ui_cursor_bits[r] & (0x8000 >> c)) gfx_px(x + c, y + r, 0xFFFFFF);
}

int input_pending(void) { return kbuf_head != kbuf_tail; }

void input_init(void) {
    int i;
    for (i = 0; i < 512; i++) { kdown[i] = 0; kpress[i] = 0; }
    kbuf_head = kbuf_tail = 0;
    g_mx_max = gfx_w - 1; g_my_max = gfx_h - 1;
    g_mx = gfx_w / 2; g_my = gfx_h / 2;
    idt_init();
    /* PIC remap */
    outb(0x20, 0x11); io_wait(); outb(0xA0, 0x11); io_wait();
    outb(0x21, 0x20); io_wait(); outb(0xA1, 0x28); io_wait();
    outb(0x21, 0x04); io_wait(); outb(0xA1, 0x02); io_wait();
    outb(0x21, 0x01); io_wait(); outb(0xA1, 0x01); io_wait();
    outb(0x21, 0xF8);        /* timer, keyboard, cascade */
    outb(0xA1, 0xEF);        /* mouse (IRQ12) */
    /* PIT 100 Hz */
    outb(0x43, 0x36);
    outb(0x40, 11932 & 255);
    outb(0x40, (11932 >> 8) & 255);
    /* PS/2 mouse, with IRQ12 masked while we set it up */
    outb(0xA1, 0xFF);
    ps2_flush();
    ps2_wait_write(); outb(0x64, 0xA8);
    ps2_wait_write(); outb(0x64, 0x20);
    if (ps2_wait_read()) {
        u8 cmd = inb(0x60);
        cmd |= 0x02; cmd &= (u8)~0x20;
        ps2_wait_write(); outb(0x64, 0x60);
        ps2_wait_write(); outb(0x60, cmd);
    }
    ps2_flush();
    /* Try to turn on IntelliMouse wheel reporting (4-byte packets). */
    mouse_wheel_mode = 0;
    mouse_cmd(0xF3); mouse_cmd(200);
    mouse_cmd(0xF3); mouse_cmd(100);
    mouse_cmd(0xF3); mouse_cmd(80);
    mouse_cmd(0xF2);
    { u8 id = 0; if (ps2_wait_read()) id = inb(0x60); if (id == 3 || id == 4) mouse_wheel_mode = 1; }
    mouse_cmd(0xF6);
    mouse_cmd(0xF4);
    ps2_flush();
    outb(0xA1, 0xEF);
    sti();
}
