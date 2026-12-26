/* RealOS kernel library: memory, strings, heap, formatting, math, time. */
#include "os.h"

/* ---------- serial debug output ---------- */
static void serial_init(void) {
    static int done = 0;
    if (done) return;
    done = 1;
    outb(0x3F9, 0x00);
    outb(0x3FB, 0x80);
    outb(0x3F8, 0x01);
    outb(0x3F9, 0x00);
    outb(0x3FB, 0x03);
    outb(0x3FA, 0xC7);
    outb(0x3FC, 0x0B);
}
static void serial_putc(char c) {
    int i;
    for (i = 0; i < 100000; i++) if (inb(0x3FD) & 0x20) break;
    outb(0x3F8, (u8)c);
    outb(0xE9, (u8)c);
}
void kputs(const char *s) {
    serial_init();
    while (s && *s) serial_putc(*s++);
}

/* ---------- memory and strings ---------- */
void *memcpy(void *d, const void *s, unsigned int n) {
    u8 *dd = (u8 *)d; const u8 *ss = (const u8 *)s;
    while (n--) *dd++ = *ss++;
    return d;
}
void *memset(void *d, int c, unsigned int n) {
    u8 *dd = (u8 *)d;
    while (n--) *dd++ = (u8)c;
    return d;
}
void *memmove(void *d, const void *s, unsigned int n) {
    u8 *dd = (u8 *)d; const u8 *ss = (const u8 *)s;
    if (dd < ss) { while (n--) *dd++ = *ss++; }
    else { dd += n; ss += n; while (n--) *--dd = *--ss; }
    return d;
}
int memcmp(const void *a, const void *b, unsigned int n) {
    const u8 *x = (const u8 *)a, *y = (const u8 *)b;
    while (n--) { if (*x != *y) return (int)*x - (int)*y; x++; y++; }
    return 0;
}
unsigned int strlen(const char *s) { unsigned int n = 0; if (!s) return 0; while (s[n]) n++; return n; }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return (int)(unsigned char)*a - (int)(unsigned char)*b; }
int streq(const char *a, const char *b) { if (!a || !b) return 0; return strcmp(a, b) == 0; }
int strncmp(const char *a, const char *b, unsigned int n) {
    while (n && *a && *a == *b) { a++; b++; n--; }
    if (n == 0) return 0;
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}
char *strcpy(char *d, const char *s) { char *r = d; while ((*d++ = *s++)) {} return r; }
char *strncpy(char *d, const char *s, unsigned int n) {
    unsigned int i = 0; for (; i < n && s[i]; i++) d[i] = s[i];
    for (; i < n; i++) d[i] = 0;
    return d;
}
char *strcat(char *d, const char *s) { char *r = d; while (*d) d++; while ((*d++ = *s++)) {} return r; }
char *strchr(const char *s, int c) { for (; *s; s++) if (*s == (char)c) return (char *)s; return c == 0 ? (char *)s : NULL; }
char *strstr(const char *h, const char *n) {
    unsigned int nl = strlen(n);
    if (!nl) return (char *)h;
    for (; *h; h++) if (strncmp(h, n, nl) == 0) return (char *)h;
    return NULL;
}
int starts_with(const char *s, const char *p) { while (*p) { if (*s != *p) return 0; s++; p++; } return 1; }
int ends_with(const char *s, const char *p) {
    unsigned int a = strlen(s), b = strlen(p);
    if (b > a) return 0;
    return strcmp(s + a - b, p) == 0;
}
int atoi_simple(const char *s) {
    int neg = 0, v = 0;
    while (*s == ' ') s++;
    if (*s == '-') { neg = 1; s++; } else if (*s == '+') s++;
    while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); s++; }
    return neg ? -v : v;
}
u32 str_hash(const char *s) {
    u32 h = 2166136261u;
    while (*s) { h ^= (u8)*s++; h *= 16777619u; }
    return h;
}

/* ---------- number to text ---------- */
void fmt_num(double v, char *out) {
    char tmp[32];
    int t = 0, i, k;
    long long ip, fr;
    double frac;
    if (v != v) { strcpy(out, "nan"); return; }
    if (v > 9.0e15 || v < -9.0e15) { strcpy(out, "big"); return; }
    if (v < 0) { *out++ = '-'; v = -v; }
    ip = (long long)v;
    frac = v - (double)ip;
    fr = (long long)(frac * 1000000.0 + 0.5);
    if (fr >= 1000000) { ip++; fr -= 1000000; }
    if (ip == 0) tmp[t++] = '0';
    while (ip > 0) { tmp[t++] = (char)('0' + (int)(ip % 10)); ip /= 10; }
    for (i = t - 1; i >= 0; i--) *out++ = tmp[i];
    if (fr > 0) {
        int d[6];
        for (k = 5; k >= 0; k--) { d[k] = (int)(fr % 10); fr /= 10; }
        k = 5;
        while (k >= 0 && d[k] == 0) k--;
        if (k >= 0) { *out++ = '.'; for (i = 0; i <= k; i++) *out++ = (char)('0' + d[i]); }
    }
    *out = 0;
}

/* ---------- heap allocator ---------- */
struct Block { u32 size, used; struct Block *next; u32 pad; };
static struct Block *heap_head;
static struct Block *heap_rover;
static u32 heap_total, heap_used;
void heap_init(u32 base, u32 size) {
    base = (base + 15) & ~15u;
    heap_head = (struct Block *)base;
    heap_head->size = size - 16;
    heap_head->used = 0;
    heap_head->next = NULL;
    heap_rover = heap_head;
    heap_total = size;
    heap_used = 0;
}
void heap_stats(u32 *used, u32 *total) { if (used) *used = heap_used; if (total) *total = heap_total; }
void *kmalloc(u32 n) {
    struct Block *b, *nb;
    u32 need;
    if (n == 0) n = 1;
    need = (n + 15u) & ~15u;
    if (!heap_rover) heap_rover = heap_head;
    {
    struct Block *start = heap_rover;
    b = start;
    do {
        if (b->used || b->size < need + sizeof(struct Block)) { b = b->next ? b->next : heap_head; continue; }
        heap_rover = b;
        if (b->size >= need + sizeof(struct Block) + 64) {
            nb = (struct Block *)((u8 *)b + sizeof(struct Block) + need);
            nb->size = b->size - sizeof(struct Block) - need;
            nb->used = 0;
            nb->next = b->next;
            b->size = need + sizeof(struct Block);
            b->next = nb;
        }
        b->used = 1;
        heap_used += b->size;
        return (u8 *)b + sizeof(struct Block);
    } while (b != start);
    }
    kputs("[os] out of memory\n");
    return NULL;
}
void *kcalloc(u32 n) { void *p = kmalloc(n); if (p) memset(p, 0, n); return p; }
void kfree(void *p) {
    struct Block *b, *prev = NULL;
    if (!p) return;
    b = (struct Block *)((u8 *)p - sizeof(struct Block));
    if (!b->used) return;
    b->used = 0;
    heap_used -= b->size;
    for (b = heap_head; b && b->next; b = b->next) {
        if (!b->used && !b->next->used) { b->size += b->next->size; b->next = b->next->next; }
    }
    (void)prev;
}
void *krealloc(void *p, u32 n) {
    struct Block *b;
    void *np;
    if (!p) return kmalloc(n);
    b = (struct Block *)((u8 *)p - sizeof(struct Block));
    if (b->size >= ((n + 15u) & ~15u) + sizeof(struct Block)) return p;
    np = kmalloc(n);
    if (!np) return p;
    memcpy(np, p, b->size - sizeof(struct Block));
    kfree(p);
    return np;
}

/* 64-bit divide helper for the freestanding -Os build (no libgcc). */
u64 __udivdi3(u64 n, u64 d) {
    u64 q = 0, r = 0;
    int i;
    if (!d) return 0;
    for (i = 63; i >= 0; i--) {
        r = (r << 1) | ((n >> i) & 1ULL);
        if (r >= d) { r -= d; q |= 1ULL << i; }
    }
    return q;
}

/* ---------- formatting ---------- */
static void fmt_out(char *out, int cap, int *pos, const char *s, int len) {
    int i;
    for (i = 0; i < len; i++) {
        if (*pos < cap - 1) out[*pos] = s[i];
        (*pos)++;
    }
}
static void fmt_ch(char *out, int cap, int *pos, char c) { fmt_out(out, cap, pos, &c, 1); }
static void fmt_str(char *out, int cap, int *pos, const char *s) { if (!s) s = "(null)"; fmt_out(out, cap, pos, s, (int)strlen(s)); }
static void fmt_uint(char *out, int cap, int *pos, u32 v, int base, int upper) {
    char t[32]; int n = 0;
    const char *dig = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    if (v == 0) t[n++] = '0';
    while (v) { t[n++] = dig[v % base]; v /= base; }
    while (n--) fmt_ch(out, cap, pos, t[n]);
}
int kvsnprintf(char *out, int cap, const char *fmt, __builtin_va_list ap) {
    int pos = 0;
    if (cap <= 0) return 0;
    while (*fmt) {
        if (*fmt != '%') { fmt_ch(out, cap, &pos, *fmt++); continue; }
        fmt++;
        if (*fmt == '%') { fmt_ch(out, cap, &pos, '%'); fmt++; continue; }
        if (*fmt == 'f') { char nb[48]; fmt_num(__builtin_va_arg(ap, double), nb); fmt_str(out, cap, &pos, nb); fmt++; continue; }
        if (*fmt == 's') { fmt_str(out, cap, &pos, __builtin_va_arg(ap, const char *)); fmt++; continue; }
        if (*fmt == 'c') { fmt_ch(out, cap, &pos, (char)__builtin_va_arg(ap, int)); fmt++; continue; }
        if (*fmt == 'd' || *fmt == 'i') {
            int v = __builtin_va_arg(ap, int);
            if (v < 0) { fmt_ch(out, cap, &pos, '-'); fmt_uint(out, cap, &pos, (u32)(-v), 10, 0); }
            else fmt_uint(out, cap, &pos, (u32)v, 10, 0);
            fmt++; continue;
        }
        if (*fmt == 'u') { fmt_uint(out, cap, &pos, __builtin_va_arg(ap, u32), 10, 0); fmt++; continue; }
        if (*fmt == 'x') { fmt_uint(out, cap, &pos, __builtin_va_arg(ap, u32), 16, 0); fmt++; continue; }
        if (*fmt == 'X') { fmt_uint(out, cap, &pos, __builtin_va_arg(ap, u32), 16, 1); fmt++; continue; }
        if (*fmt == '0' && fmt[1] >= '1' && fmt[1] <= '9') {
            /* zero padding for integers, e.g. %02d */
            int width = 0;
            fmt++;
            while (*fmt >= '0' && *fmt <= '9') { width = width * 10 + (*fmt - '0'); fmt++; }
            if (*fmt == 'd' || *fmt == 'u') {
                int v = __builtin_va_arg(ap, int);
                char tmp[24]; int n = 0, k;
                fmt_num((double)v, tmp);
                n = (int)strlen(tmp);
                for (k = n; k < width; k++) fmt_ch(out, cap, &pos, '0');
                fmt_str(out, cap, &pos, tmp);
                fmt++;
                continue;
            }
        }
        fmt_ch(out, cap, &pos, '%');
        if (*fmt) fmt_ch(out, cap, &pos, *fmt++);
    }
    out[pos < cap ? pos : cap - 1] = 0;
    return pos;
}
int ksnprintf(char *out, int cap, const char *fmt, ...) {
    __builtin_va_list ap; int r;
    __builtin_va_start(ap, fmt);
    r = kvsnprintf(out, cap, fmt, ap);
    __builtin_va_end(ap);
    return r;
}
void kprintf(const char *fmt, ...) {
    char buf[512];
    __builtin_va_list ap;
    __builtin_va_start(ap, fmt);
    kvsnprintf(buf, sizeof(buf), fmt, ap);
    __builtin_va_end(ap);
    kputs(buf);
}

/* ---------- math ---------- */
double kfabs(double x) { union { double d; u64 u; } v; v.d = x; v.u &= ~(1ULL << 63); return v.d; }
double ksin(double x) { double r; __asm__ volatile("fsin" : "=t"(r) : "0"(x)); return r; }
double kcos(double x) { double r; __asm__ volatile("fcos" : "=t"(r) : "0"(x)); return r; }
double ksqrt(double x) {
    double r;
    if (x <= 0) return 0;
    __asm__ volatile("fsqrt" : "=t"(r) : "0"(x));
    return r;
}
double kfloor(double x) { long long v; if (x > 9.0e15 || x < -9.0e15) return x; v = (long long)x; if ((double)v > x) v--; return (double)v; }
double kpow(double a, double b) {
    long long n = (long long)b, i;
    double r = 1.0;
    if (b == (double)n) {
        if (n < 0) { a = 1.0 / a; n = -n; }
        for (i = 0; i < n; i++) r *= a;
        return r;
    }
    if (a <= 0) return 0;
    {
        /* e^(b*ln a) using x87 fyl2x and f2xm1 */
        extern double klog(double), kexp(double);
        return kexp(b * klog(a));
    }
}
double klog(double a) {
    double r;
    __asm__ volatile("fldln2\n\tfldl %1\n\tfyl2x\n\tfstpl %0" : "=m"(r) : "m"(a) : "st");
    return r;
}
double kexp(double x) {
    double r;
    __asm__ volatile("fldl2e\n\tfmulp %%st, %%st(1)\n\tfld %%st(0)\n\tfrndint\n\tfsub %%st(1), %%st\n\tfxch %%st(1)\n\tf2xm1\n\tfld1\n\tfaddp\n\tfscale\n\tfstp %%st(1)\n\tfstpl %0" : "=m"(r) : "0"(x) : "st");
    return r;
}

/* ---------- RTC, random, power ---------- */
static u8 cmos_read(u8 reg) { outb(0x70, reg); io_wait(); return inb(0x71); }
static u8 bcd_bin(u8 v) { return (u8)((v & 0x0F) + ((v >> 4) & 0x0F) * 10); }
static void rtc_now(int *year, int *month, int *day, int *hour, int *min, int *sec) {
    u8 s, m, h, d, mo, y, b;
    int guard = 0;
    while ((cmos_read(0x0A) & 0x80) && guard++ < 1000000) {}
    s = cmos_read(0x00); m = cmos_read(0x02); h = cmos_read(0x04);
    d = cmos_read(0x07); mo = cmos_read(0x08); y = cmos_read(0x09);
    b = cmos_read(0x0B);
    if (!(b & 0x04)) {
        u8 pm = h & 0x80;
        s = bcd_bin(s); m = bcd_bin(m);
        h = bcd_bin(h & 0x7F);
        if ((b & 0x02) && pm) h = (u8)((h % 12) + 12);
        d = bcd_bin(d); mo = bcd_bin(mo); y = bcd_bin(y);
    } else {
        if ((b & 0x02) && (h & 0x80)) h = (u8)(((h & 0x7F) % 12) + 12);
        h &= 0x7F;
    }
    if (year) *year = 2000 + y;
    if (month) *month = mo;
    if (day) *day = d;
    if (hour) *hour = h;
    if (min) *min = m;
    if (sec) *sec = s;
}
u32 rtc_read(void) {
    int y, mo, d, h, mi, s;
    rtc_now(&y, &mo, &d, &h, &mi, &s);
    return (u32)h * 3600u + (u32)mi * 60u + (u32)s;
}
void rtc_parts(int *year, int *month, int *day, int *hour, int *min, int *sec) {
    rtc_now(year, month, day, hour, min, sec);
}
static u32 rng_state = 0x1234567u;
u32 random_u32(void) {
    u32 x = rng_state;
    if (x == 0) x = 0x9e3779b9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    rng_state = x;
    return x;
}
double script_random(double lo, double hi) {
    if (hi < lo) { double t = lo; lo = hi; hi = t; }
    return lo + ((double)(random_u32() & 0xFFFFFF) / 16777216.0) * (hi - lo);
}
void shutdown_machine(void) {
    kputs("[os] shutdown\n");
    outw(0x604, 0x2000);
    outw(0xB004, 0x2000);
    outw(0x4004, 0x3400);
    cli();
    for (;;) hlt();
}
void reboot_machine(void) {
    kputs("[os] reboot\n");
    cli();
    while (inb(0x64) & 0x02) {}
    outb(0x64, 0xFE);
    for (;;) hlt();
}
