/* RealOS platform layer for the Doom port: small C library shim.
   Files use the RealOS RAM file system. Numbers and math use the kernel functions. */
#include "os.h"
#include "inc/doom_libc.h"

int errno;

/* ---------------- memory ---------------- */
void *malloc(size_t n) { return kmalloc((u32)n); }
void *calloc(size_t n, size_t sz) { return kcalloc((u32)(n * sz)); }
void *realloc(void *p, size_t n) { return krealloc(p, (u32)n); }
void free(void *p) { kfree(p); }

/* ---------------- strings and ctype ---------------- */
int strcasecmp(const char *a, const char *b) {
    while (*a && *b) {
        int ca = toupper((unsigned char)*a), cb = toupper((unsigned char)*b);
        if (ca != cb) return ca - cb;
        a++; b++;
    }
    return toupper((unsigned char)*a) - toupper((unsigned char)*b);
}
int strncasecmp(const char *a, const char *b, size_t n) {
    while (n && *a && *b) {
        int ca = toupper((unsigned char)*a), cb = toupper((unsigned char)*b);
        if (ca != cb) return ca - cb;
        a++; b++; n--;
    }
    if (n == 0) return 0;
    return toupper((unsigned char)*a) - toupper((unsigned char)*b);
}
char *strlwr(char *s) { char *p = s; while (*p) { *p = (char)tolower((unsigned char)*p); p++; } return s; }
char *strrchr(const char *s, int c) {
    const char *last = NULL;
    for (; *s; s++) if ((unsigned char)*s == (unsigned char)c) last = s;
    return (char *)last;
}
char *strncat(char *d, const char *s, size_t n) {
    char *p = d + strlen(d);
    while (n && *s) { *p++ = *s++; n--; }
    *p = 0;
    return d;
}
char *strdup(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = (char *)malloc((u32)n);
    if (p) memcpy(p, s, n);
    return p;
}
int toupper(int c) { return (c >= 'a' && c <= 'z') ? c - 32 : c; }
int tolower(int c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }
int isspace(int c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; }
int isdigit(int c) { return c >= '0' && c <= '9'; }
int isalpha(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
int isalnum(int c) { return isalpha(c) || isdigit(c); }
int isupper(int c) { return c >= 'A' && c <= 'Z'; }
int islower(int c) { return c >= 'a' && c <= 'z'; }
int isprint(int c) { return c >= 32 && c < 127; }
int ispunct(int c) { return isprint(c) && !isalnum(c) && c != ' '; }
int isxdigit(int c) { return isdigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }
int iscntrl(int c) { return c < 32 || c == 127; }

int abs(int v) { return v < 0 ? -v : v; }
int atoi(const char *s) {
    int sign = 1, v = 0;
    while (isspace((unsigned char)*s)) s++;
    if (*s == '-') { sign = -1; s++; } else if (*s == '+') s++;
    while (isdigit((unsigned char)*s)) { v = v * 10 + (*s - '0'); s++; }
    return v * sign;
}
char *getenv(const char *name) {
    if (streq(name, "HOME")) return (char *)fs_home();
    if (streq(name, "DOOMWADDIR")) return ".";
    return NULL;
}
int system(const char *cmd) { (void)cmd; return -1; }
unsigned int sleep(unsigned int sec) { sleep_ms(sec * 1000u); return 0; }
int usleep(unsigned int usec) {
    u32 ms = (usec + 999u) / 1000u;
    if (ms == 0) ms = 1;
    sleep_ms(ms);
    return 0;
}
time_t time(time_t *t) {
    time_t v = (time_t)(ticks_ms() / 1000u);
    if (t) *t = v;
    return v;
}
int gettimeofday(struct timeval *tv, struct timezone *tz) {
    u32 ms = ticks_ms();
    if (tv) { tv->tv_sec = (long)(ms / 1000u); tv->tv_usec = (long)((ms % 1000u) * 1000u); }
    if (tz) { tz->tz_minuteswest = 0; tz->tz_dsttime = 0; }
    return 0;
}
char *getcwd(char *buf, size_t cap) {
    u32 n = strlen(fs_cwd);
    if (!buf || cap <= n) return NULL;
    memcpy(buf, fs_cwd, n + 1);
    return buf;
}

/* ---------------- math ---------------- */
double sin(double x) { return ksin(x); }
double cos(double x) { return kcos(x); }
double tan(double x) { return ksin(x) / kcos(x); }
double atan(double x) {
    double r;
    if (x > 1.0 || x < -1.0) return (x > 0 ? 1.5707963267948966 : -1.5707963267948966) - atan(1.0 / x);
    __asm__ volatile("fldl %1\n\tfld1\n\tfpatan\n\tfstpl %0" : "=m"(r) : "m"(x) : "st");
    return r;
}
double atan2(double y, double x) { return atan(y / x); }
double sqrt(double x) { return ksqrt(x); }
double pow(double a, double b) { return kpow(a, b); }
double fabs(double x) { return kfabs(x); }
double floor(double x) { return kfloor(x); }
double ceil(double x) { double f = kfloor(x); return f == x ? f : f + 1.0; }
double fmod(double a, double b) {
    double q;
    if (b == 0) return 0;
    q = a / b;
    q = q >= 0 ? kfloor(q) : -kfloor(-q);
    return a - q * b;
}

/* ---------------- files ---------------- */
#define MAXOFD 24
struct Ofd {
    int used, write;
    char path[160];
    u8 *data;
    u32 size, cap, pos;
    int cached;
};
static struct Ofd ofds[MAXOFD];
struct BigCache { char path[160]; u8 *data; u32 size; int used; };
static struct BigCache bigcache[2];
static int bigcache_next;

static const char *norm_path(const char *name, char *out, int cap) {
    const char *p = name;
    int i = 0;
    while (p[0] == '.' && p[1] == '/') p += 2;
    while (*p == '/' && p[1]) p++;
    while (*p && i < cap - 1) out[i++] = *p++;
    out[i] = 0;
    return out;
}

int open(const char *name, int flags, ...) {
    char norm[160];
    int i, fd = -1;
    if (!name) return -1;
    norm_path(name, norm, sizeof(norm));
    for (i = 0; i < MAXOFD; i++) if (!ofds[i].used) { fd = i; break; }
    if (fd < 0) return -1;
    memset(&ofds[fd], 0, sizeof(ofds[fd]));
    ofds[fd].used = 1;
    if (flags & (O_WRONLY | O_RDWR | O_CREAT | O_TRUNC)) {
        ofds[fd].write = 1;
        ofds[fd].cap = 1024;
        ofds[fd].data = (u8 *)malloc(ofds[fd].cap);
        if (!ofds[fd].data) { ofds[fd].used = 0; return -1; }
        return fd;
    }
    /* read only: use the big file cache for large files (the WAD) */
    for (i = 0; i < 2; i++) {
        if (bigcache[i].used && streq(bigcache[i].path, norm)) {
            ofds[fd].data = bigcache[i].data;
            ofds[fd].size = bigcache[i].size;
            ofds[fd].cached = 1;
            return fd;
        }
    }
    {
        u8 *d = NULL;
        u32 n = 0;
        if (!fs_read(norm, &d, &n)) { ofds[fd].used = 0; return -1; }
        if (n > 65536) {
            struct BigCache *c = &bigcache[bigcache_next];
            if (c->used) free(c->data);
            bigcache_next ^= 1;
            strncpy(c->path, norm, sizeof(c->path) - 1);
            c->path[sizeof(c->path) - 1] = 0;
            c->data = d; c->size = n; c->used = 1;
            ofds[fd].cached = 1;
        }
        ofds[fd].data = d;
        ofds[fd].size = n;
    }
    return fd;
}

int close(int fd) {
    struct Ofd *f;
    if (fd < 0 || fd >= MAXOFD || !ofds[fd].used) return -1;
    f = &ofds[fd];
    if (f->write) {
        fs_write(f->path, f->data, f->size, 0);
        free(f->data);
    } else if (!f->cached) {
        free(f->data);
    }
    f->used = 0;
    f->data = NULL;
    return 0;
}

ssize_t read(int fd, void *buf, size_t n) {
    struct Ofd *f;
    u32 take;
    if (fd < 0 || fd >= MAXOFD || !ofds[fd].used) return -1;
    f = &ofds[fd];
    if (f->pos >= f->size) return 0;
    take = f->size - f->pos;
    if (take > n) take = (u32)n;
    memcpy(buf, f->data + f->pos, take);
    f->pos += take;
    return (ssize_t)take;
}

ssize_t write(int fd, const void *buf, size_t n) {
    struct Ofd *f;
    if (fd == 1 || fd == 2) { char *s = (char *)malloc((u32)n + 1); if (s) { memcpy(s, buf, n); s[n] = 0; kputs(s); free(s); } return (ssize_t)n; }
    if (fd < 0 || fd >= MAXOFD || !ofds[fd].used) return -1;
    f = &ofds[fd];
    if (!f->write) return -1;
    if (f->pos + n > f->cap) {
        u32 want = f->cap;
        u8 *nd;
        while (want < f->pos + n) want *= 2;
        nd = (u8 *)realloc(f->data, want);
        if (!nd) return -1;
        f->data = nd;
        f->cap = want;
    }
    memcpy(f->data + f->pos, buf, n);
    f->pos += (u32)n;
    if (f->pos > f->size) f->size = f->pos;
    return (ssize_t)n;
}

off_t lseek(int fd, off_t off, int whence) {
    struct Ofd *f;
    i32 np;
    if (fd < 0 || fd >= MAXOFD || !ofds[fd].used) return -1;
    f = &ofds[fd];
    if (whence == 0) np = (i32)off;
    else if (whence == 1) np = (i32)f->pos + (i32)off;
    else np = (i32)f->size + (i32)off;
    if (np < 0) return -1;
    f->pos = (u32)np;
    return (off_t)np;
}

int access(const char *name, int mode) {
    char norm[160];
    (void)mode;
    if (!name) return -1;
    norm_path(name, norm, sizeof(norm));
    return fs_exists(norm) ? 0 : -1;
}
int unlink(const char *name) {
    char norm[160];
    if (!name) return -1;
    norm_path(name, norm, sizeof(norm));
    return fs_remove(norm) ? 0 : -1;
}
int remove(const char *name) { return unlink(name); }
int rename(const char *oldn, const char *newn) { (void)oldn; (void)newn; return -1; }
int mkdir(const char *name, mode_t mode) {
    char norm[160];
    (void)mode;
    if (!name) return -1;
    norm_path(name, norm, sizeof(norm));
    return fs_mkdir(norm) ? 0 : -1;
}
int stat(const char *name, struct stat *st) {
    char norm[160];
    int sz;
    if (!name || !st) return -1;
    norm_path(name, norm, sizeof(norm));
    sz = fs_size(norm);
    if (sz < 0) {
        if (fs_isdir(norm)) { st->st_mode = 0040000; st->st_size = 0; return 0; }
        return -1;
    }
    st->st_mode = 0100000;
    st->st_size = sz;
    return 0;
}
int fstat(int fd, struct stat *st) {
    if (fd < 0 || fd >= MAXOFD || !ofds[fd].used || !st) return -1;
    st->st_mode = 0100000;
    st->st_size = (off_t)ofds[fd].size;
    return 0;
}

/* ---------------- stdio ---------------- */
struct DoomFILE { int used; int fd; int eof; int ungot; };
static struct DoomFILE filepool[8];
static struct DoomFILE fin = {1, -3, 0, -1}, fout = {1, -1, 0, -1}, ferr = {1, -2, 0, -1};
FILE *stdin = &fin;
FILE *stdout = &fout;
FILE *stderr = &ferr;

static FILE *file_alloc(void) {
    int i;
    for (i = 0; i < 8; i++) if (!filepool[i].used) {
        filepool[i].used = 1;
        filepool[i].fd = -1;
        filepool[i].eof = 0;
        filepool[i].ungot = -1;
        return &filepool[i];
    }
    return NULL;
}

FILE *fopen(const char *name, const char *mode) {
    FILE *f;
    int fd;
    if (!mode) return NULL;
    if (mode[0] == 'w' || mode[0] == 'a') fd = open(name, O_WRONLY | O_CREAT | O_TRUNC);
    else fd = open(name, O_RDONLY);
    if (fd < 0) return NULL;
    f = file_alloc();
    if (!f) { close(fd); return NULL; }
    f->fd = fd;
    return f;
}
int fclose(FILE *f) {
    if (!f) return EOF;
    if (f->fd >= 0) close(f->fd);
    if (f == stdin || f == stdout || f == stderr) return 0;
    f->used = 0;
    f->fd = -1;
    return 0;
}
size_t fread(void *p, size_t size, size_t n, FILE *f) {
    u32 total, got;
    if (!f || f->fd < 0 || size == 0 || n == 0) return 0;
    total = (u32)(size * n);
    got = (u32)read(f->fd, p, total);
    if (got == 0 || got < total) f->eof = 1;
    return got / (u32)size;
}
size_t fwrite(const void *p, size_t size, size_t n, FILE *f) {
    u32 total, put;
    if (!f || size == 0 || n == 0) return 0;
    total = (u32)(size * n);
    if (f == stdout) { write(1, p, total); return n; }
    if (f == stderr) { write(2, p, total); return n; }
    if (f->fd < 0) return 0;
    put = (u32)write(f->fd, p, total);
    return put / (u32)size;
}
int fseek(FILE *f, long off, int whence) {
    if (!f || f->fd < 0) return -1;
    f->eof = 0;
    f->ungot = -1;
    return lseek(f->fd, (off_t)off, whence) < 0 ? -1 : 0;
}
long ftell(FILE *f) {
    if (!f || f->fd < 0) return -1;
    return (long)lseek(f->fd, 0, 1);
}
int feof(FILE *f) { return f ? f->eof : 1; }
int fflush(FILE *f) { (void)f; return 0; }
void setbuf(FILE *f, char *buf) { (void)f; (void)buf; }
int fgetc(FILE *f) {
    unsigned char c;
    if (!f) return EOF;
    if (f->ungot >= 0) { int v = f->ungot; f->ungot = -1; return v; }
    if (f->fd < 0) return EOF;
    if (read(f->fd, &c, 1) != 1) { f->eof = 1; return EOF; }
    return (int)c;
}
int getc(FILE *f) { return fgetc(f); }
int ungetc(int c, FILE *f) { if (!f || c == EOF) return EOF; f->ungot = c; f->eof = 0; return c; }
int getchar(void) { return fgetc(stdin); }
char *fgets(char *s, int n, FILE *f) {
    int i = 0;
    if (!s || n <= 0) return NULL;
    while (i < n - 1) {
        int c = fgetc(f);
        if (c == EOF) break;
        s[i++] = (char)c;
        if (c == '\n') break;
    }
    if (i == 0) return NULL;
    s[i] = 0;
    return s;
}
int fputs(const char *s, FILE *f) { return fwrite(s, 1, strlen(s), f) == strlen(s) ? 0 : EOF; }
int puts(const char *s) { kputs(s); kputs("\n"); return 0; }
int putchar(int c) { char ch = (char)c; write(1, &ch, 1); return c; }
void perror(const char *s) { if (s && *s) kprintf("%s: ", s); kprintf("file error\n"); }

/* ---------------- printf ---------------- */
int vsprintf(char *out, const char *fmt, __builtin_va_list ap) {
    int n = kvsnprintf(out, 1 << 20, fmt, ap);
    return n;
}
int sprintf(char *out, const char *fmt, ...) {
    __builtin_va_list ap;
    int n;
    __builtin_va_start(ap, fmt);
    n = kvsnprintf(out, 1 << 20, fmt, ap);
    __builtin_va_end(ap);
    return n;
}
int snprintf(char *out, size_t cap, const char *fmt, ...) {
    __builtin_va_list ap;
    int n;
    __builtin_va_start(ap, fmt);
    n = kvsnprintf(out, (int)cap, fmt, ap);
    __builtin_va_end(ap);
    return n;
}
int vfprintf(FILE *f, const char *fmt, __builtin_va_list ap) {
    char buf[1024];
    int n = kvsnprintf(buf, sizeof(buf), fmt, ap);
    if (f == stderr || f == stdout || !f) kputs(buf);
    else if (f->fd >= 0) write(f->fd, buf, strlen(buf));
    return n;
}
int fprintf(FILE *f, const char *fmt, ...) {
    __builtin_va_list ap;
    int n;
    __builtin_va_start(ap, fmt);
    n = vfprintf(f, fmt, ap);
    __builtin_va_end(ap);
    return n;
}
int printf(const char *fmt, ...) {
    __builtin_va_list ap;
    int n;
    __builtin_va_start(ap, fmt);
    n = vfprintf(stdout, fmt, ap);
    __builtin_va_end(ap);
    return n;
}

/* ---------------- scanf ---------------- */
static const char *scan_int(const char *s, int base, int *out) {
    int sign = 1, any = 0;
    unsigned int v = 0;
    while (isspace((unsigned char)*s)) s++;
    if (*s == '-') { sign = -1; s++; } else if (*s == '+') s++;
    if (base == 16 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) s += 2;
    if (base == 0) {
        base = 10;
        if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) { base = 16; s += 2; }
        else if (s[0] == '0') { base = 8; }
    }
    while (*s) {
        int d;
        if (*s >= '0' && *s <= '9') d = *s - '0';
        else if (*s >= 'a' && *s <= 'f') d = *s - 'a' + 10;
        else if (*s >= 'A' && *s <= 'F') d = *s - 'A' + 10;
        else break;
        if (d >= base) break;
        v = v * (unsigned int)base + (unsigned int)d;
        any = 1;
        s++;
    }
    if (!any) return NULL;
    *out = (int)(v * (unsigned int)(sign < 0 ? -1 : 1));
    return s;
}

int sscanf(const char *s, const char *fmt, ...) {
    __builtin_va_list ap;
    int count = 0;
    __builtin_va_start(ap, fmt);
    while (*fmt) {
        if (isspace((unsigned char)*fmt)) { while (isspace((unsigned char)*s)) s++; fmt++; continue; }
        if (*fmt != '%') break;
        fmt++;
        while (isdigit((unsigned char)*fmt)) fmt++;
        if (*fmt == '%') { fmt++; continue; }
        if (*fmt == 'x') { int *p = __builtin_va_arg(ap, int *); const char *r = scan_int(s, 16, p); if (!r) break; s = r; count++; }
        else if (*fmt == 'i') { int *p = __builtin_va_arg(ap, int *); const char *r = scan_int(s, 0, p); if (!r) break; s = r; count++; }
        else if (*fmt == 'd') { int *p = __builtin_va_arg(ap, int *); const char *r = scan_int(s, 10, p); if (!r) break; s = r; count++; }
        else if (*fmt == 's') {
            char *p = __builtin_va_arg(ap, char *);
            while (isspace((unsigned char)*s)) s++;
            while (*s && !isspace((unsigned char)*s)) *p++ = *s++;
            *p = 0;
            count++;
        } else break;
        fmt++;
    }
    __builtin_va_end(ap);
    return count;
}

int fscanf(FILE *f, const char *fmt, ...) {
    /* Enough for the Doom config reader: "%79s %[^\n]\n" */
    __builtin_va_list ap;
    int count = 0, c;
    char *word, *rest;
    int maxw = 79;
    if (!f || !fmt) return EOF;
    __builtin_va_start(ap, fmt);
    if (strstr(fmt, "%79s") && strstr(fmt, "%[^\\n]")) {
        word = __builtin_va_arg(ap, char *);
        rest = __builtin_va_arg(ap, char *);
        for (;;) { c = fgetc(f); if (c == EOF) { __builtin_va_end(ap); return EOF; } if (!isspace(c)) break; }
        {
            int i = 0;
            while (c != EOF && !isspace(c) && i < maxw) { word[i++] = (char)c; c = fgetc(f); }
            word[i] = 0;
            while (c != EOF && c != '\n' && isspace(c) && c != ' ') c = fgetc(f);
            i = 0;
            while (c != EOF && c != '\n') {
                if (i < 99) rest[i++] = (char)c;
                c = fgetc(f);
            }
            rest[i] = 0;
            count = 2;
            if (c == EOF) f->eof = 1;
        }
        goto out;
    }
    __builtin_va_end(ap);
    return EOF;
out:
    __builtin_va_end(ap);
    return count;
}

/* ---------------- exit / long jump ---------------- */
extern void doom_exit_now(int code);
void exit(int code) {
    doom_exit_now(code);
    for (;;) hlt();
}
void abort(void) { exit(134); }
