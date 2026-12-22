/* RealUSB - a Rufus-style bootable USB and disk image maker for Windows.
   Works offline. Runs without admin to build images and to copy files to an
   existing drive. Raw USB disk writes need admin, because Windows blocks
   raw disk access without admin.
   Build: clang -O2 -s -o RealUSB.exe src/realusb.c -lcomdlg32 -lshell32 -ladvapi32 -lcomctl32 */
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <winioctl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <io.h>
#include <time.h>
#include <ctype.h>

#define USB_VER "1.0"

/* ============================ small helpers ============================ */
typedef struct { char *s; size_t n, cap; } SB;
static void sb_init(SB *b) { b->s = (char *)malloc(1); b->s[0] = 0; b->n = 0; b->cap = 1; }
static void sb_need(SB *b, size_t extra) {
    if (b->n + extra + 1 > b->cap) {
        size_t nc = b->cap * 2 + extra + 128;
        b->s = (char *)realloc(b->s, nc);
        b->cap = nc;
    }
}
static void sb_addn(SB *b, const void *p, size_t n) { sb_need(b, n); if (n) memcpy(b->s + b->n, p, n); b->n += n; b->s[b->n] = 0; }
static void sb_add(SB *b, const char *s) { sb_addn(b, s, strlen(s)); }
static void sb_ch(SB *b, char c) { sb_addn(b, &c, 1); }
static char *xstrdup(const char *s) { size_t n = strlen(s) + 1; char *p = (char *)malloc(n); memcpy(p, s, n); return p; }

static void upper_label(const char *in, char out[12]) {
    int i = 0, o = 0;
    memset(out, ' ', 11); out[11] = 0;
    if (!in) return;
    while (in[i] && o < 11) {
        unsigned char c = (unsigned char)in[i++];
        if (c >= 'a' && c <= 'z') c = (unsigned char)(c - 32);
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '_' || c == '.')) c = '_';
        out[o++] = (char)c;
    }
    for (; o < 11; o++) out[o] = ' ';
}
static int is_dir_path(const char *path) {
    DWORD a = GetFileAttributesA(path);
    return (a != INVALID_FILE_ATTRIBUTES) && (a & FILE_ATTRIBUTE_DIRECTORY);
}
static int is_admin(void) {
    HANDLE tok = 0;
    TOKEN_ELEVATION elev;
    DWORD sz = 0;
    int r = 0;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok)) {
        if (GetTokenInformation(tok, TokenElevation, &elev, sizeof(elev), &sz)) r = elev.TokenIsElevated != 0;
        CloseHandle(tok);
    }
    return r;
}

/* ============================ logging / progress ============================ */
static FILE *g_logf = 0;
static HWND g_hwnd = 0, g_logctl = 0, g_prog = 0, g_status = 0;
static volatile int g_busy = 0;
typedef void (*ProgressFn)(uint64_t done, uint64_t total, const char *msg);
static ProgressFn g_progress = 0;

static void logmsg(const char *fmt, ...) {
    char buf[4096];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if (g_logf) { fprintf(g_logf, "%s\n", buf); fflush(g_logf); }
    if (g_logctl) {
        int n = GetWindowTextLengthA(g_logctl);
        SendMessageA(g_logctl, EM_SETSEL, (WPARAM)n, (LPARAM)n);
        SendMessageA(g_logctl, EM_REPLACESEL, 0, (LPARAM)buf);
        SendMessageA(g_logctl, EM_REPLACESEL, 0, (LPARAM)"\r\n");
        SendMessageA(g_logctl, EM_SCROLLCARET, 0, 0);
    } else {
        printf("%s\n", buf);
        fflush(stdout);
    }
}
static void report_msg(const char *msg) {
    if (g_status) SetWindowTextA(g_status, msg);
    if (g_progress) g_progress(0, 0, msg);
}
static void report(uint64_t done, uint64_t total, const char *msg) {
    if (g_progress) g_progress(done, total, msg);
}

/* ============================ SHA-256 ============================ */
typedef struct { uint32_t h[8]; uint64_t len; unsigned char buf[64]; size_t n; } Sha256;
static uint32_t rotr32(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
static const uint32_t SHA_K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};
static void sha_init(Sha256 *s) {
    s->h[0]=0x6a09e667; s->h[1]=0xbb67ae85; s->h[2]=0x3c6ef372; s->h[3]=0xa54ff53a;
    s->h[4]=0x510e527f; s->h[5]=0x9b05688c; s->h[6]=0x1f83d9ab; s->h[7]=0x5be0cd19;
    s->len = 0; s->n = 0;
}
static void sha_block(Sha256 *s, const unsigned char *p) {
    uint32_t w[64], a, b, c, d, e, f, g, h, t1, t2;
    int i;
    for (i = 0; i < 16; i++) w[i] = ((uint32_t)p[i*4] << 24) | ((uint32_t)p[i*4+1] << 16) | ((uint32_t)p[i*4+2] << 8) | p[i*4+3];
    for (i = 16; i < 64; i++) {
        uint32_t s0 = rotr32(w[i-15], 7) ^ rotr32(w[i-15], 18) ^ (w[i-15] >> 3);
        uint32_t s1 = rotr32(w[i-2], 17) ^ rotr32(w[i-2], 19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    a=s->h[0]; b=s->h[1]; c=s->h[2]; d=s->h[3]; e=s->h[4]; f=s->h[5]; g=s->h[6]; h=s->h[7];
    for (i = 0; i < 64; i++) {
        uint32_t S1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
        uint32_t ch = (e & f) ^ ((~e) & g);
        uint32_t S0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        t1 = h + S1 + ch + SHA_K[i] + w[i];
        t2 = S0 + maj;
        h=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
    }
    s->h[0]+=a; s->h[1]+=b; s->h[2]+=c; s->h[3]+=d; s->h[4]+=e; s->h[5]+=f; s->h[6]+=g; s->h[7]+=h;
}
static void sha_update(Sha256 *s, const void *data, size_t len) {
    const unsigned char *p = (const unsigned char *)data;
    s->len += (uint64_t)len * 8;
    if (s->n) {
        size_t take = 64 - s->n;
        if (take > len) take = len;
        memcpy(s->buf + s->n, p, take);
        s->n += take; p += take; len -= take;
        if (s->n == 64) { sha_block(s, s->buf); s->n = 0; }
    }
    while (len >= 64) { sha_block(s, p); p += 64; len -= 64; }
    if (len) { memcpy(s->buf, p, len); s->n = len; }
}
static void sha_final(Sha256 *s, char hex[65]) {
    uint64_t bits = s->len;
    unsigned char pad[128];
    unsigned char be[8];
    size_t padlen;
    int i;
    memset(pad, 0, sizeof(pad));
    pad[0] = 0x80;
    padlen = (s->n < 56) ? (56 - s->n) : (120 - s->n);
    sha_update(s, pad, padlen);
    for (i = 0; i < 8; i++) be[i] = (unsigned char)(bits >> (56 - i * 8));
    sha_update(s, be, 8);
    for (i = 0; i < 8; i++) sprintf(hex + i * 8, "%08x", s->h[i]);
    hex[64] = 0;
}
static int sha_file(const char *path, char hex[65], uint64_t *size_out) {
    FILE *f = fopen(path, "rb");
    unsigned char buf[262144];
    size_t n;
    Sha256 s;
    if (!f) return 0;
    sha_init(&s);
    *size_out = 0;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) { sha_update(&s, buf, n); (*size_out) += n; }
    fclose(f);
    sha_final(&s, hex);
    return 1;
}

/* ============================ CRC32 ============================ */
static uint32_t crc32_buf(const void *data, size_t n) {
    const unsigned char *p = (const unsigned char *)data;
    uint32_t c = 0xFFFFFFFFu;
    size_t i;
    int k;
    for (i = 0; i < n; i++) {
        c ^= p[i];
        for (k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}

/* ============================ endian helpers ============================ */
static uint16_t rd16(const unsigned char *p) { return (uint16_t)(p[0] | ((uint16_t)p[1] << 8)); }
static uint32_t rd32(const unsigned char *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
static void wr16(unsigned char *p, uint16_t v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); }
static void wr32(unsigned char *p, uint32_t v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }
static void wr64(unsigned char *p, uint64_t v) { int i; for (i = 0; i < 8; i++) p[i] = (unsigned char)(v >> (i * 8)); }

/* ============================ target (file or physical disk) ============================ */
typedef struct { FILE *f; HANDLE h; int is_dev; uint64_t size; } Target;

static int tgt_open_file(Target *t, const char *path, uint64_t size) {
    memset(t, 0, sizeof(*t));
    t->f = fopen(path, "w+b");
    if (!t->f) return 0;
    t->size = size;
    if (_chsize_s(_fileno(t->f), (long long)size) != 0) { fclose(t->f); t->f = 0; return 0; }
    return 1;
}
static int tgt_open_file_read(Target *t, const char *path) {
    memset(t, 0, sizeof(*t));
    t->f = fopen(path, "rb");
    if (!t->f) return 0;
    _fseeki64(t->f, 0, SEEK_END);
    t->size = (uint64_t)_ftelli64(t->f);
    _fseeki64(t->f, 0, SEEK_SET);
    return 1;
}
static int tgt_open_disk(Target *t, int disk, uint64_t *sectors_out) {
    char p[64];
    DISK_GEOMETRY_EX geo;
    DWORD got = 0;
    memset(t, 0, sizeof(*t));
    snprintf(p, sizeof(p), "\\\\.\\PhysicalDrive%d", disk);
    t->h = CreateFileA(p, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0);
    if (t->h == INVALID_HANDLE_VALUE) { t->h = 0; return 0; }
    if (!DeviceIoControl(t->h, IOCTL_DISK_GET_DRIVE_GEOMETRY_EX, 0, 0, &geo, sizeof(geo), &got, 0)) {
        CloseHandle(t->h); t->h = 0; return 0;
    }
    t->is_dev = 1;
    t->size = (uint64_t)geo.DiskSize.QuadPart;
    *sectors_out = t->size / 512;
    return 1;
}
static void tgt_close(Target *t) {
    if (t->f) { fflush(t->f); fclose(t->f); t->f = 0; }
    if (t->h) { FlushFileBuffers(t->h); CloseHandle(t->h); t->h = 0; }
}
static int tgt_write(Target *t, uint64_t off, const void *buf, size_t len) {
    if (t->is_dev) {
        LARGE_INTEGER li;
        const unsigned char *p = (const unsigned char *)buf;
        size_t done = 0;
        li.QuadPart = (LONGLONG)off;
        if (!SetFilePointerEx(t->h, li, 0, FILE_BEGIN)) return 0;
        while (done < len) {
            DWORD w = 0;
            if (!WriteFile(t->h, p + done, (DWORD)(len - done), &w, 0) || w == 0) return 0;
            done += w;
        }
        return 1;
    }
    if (_fseeki64(t->f, (long long)off, SEEK_SET) != 0) return 0;
    return fwrite(buf, 1, len, t->f) == len;
}
static int tgt_read(Target *t, uint64_t off, void *buf, size_t len) {
    if (t->is_dev) {
        LARGE_INTEGER li;
        unsigned char *p = (unsigned char *)buf;
        size_t done = 0;
        li.QuadPart = (LONGLONG)off;
        if (!SetFilePointerEx(t->h, li, 0, FILE_BEGIN)) return 0;
        while (done < len) {
            DWORD g = 0;
            if (!ReadFile(t->h, p + done, (DWORD)(len - done), &g, 0) || g == 0) return 0;
            done += g;
        }
        return 1;
    }
    if (_fseeki64(t->f, (long long)off, SEEK_SET) != 0) return 0;
    return fread(buf, 1, len, t->f) == len;
}
static int tgt_zero(Target *t, uint64_t off, uint64_t len) {
    unsigned char z[65536];
    memset(z, 0, sizeof(z));
    while (len > 0) {
        size_t n = len > sizeof(z) ? sizeof(z) : (size_t)len;
        if (!tgt_write(t, off, z, n)) return 0;
        off += n; len -= n;
    }
    return 1;
}

/* ============================ source tree (folder or ISO) ============================ */
typedef struct Entry {
    char *name;
    int is_dir;
    char *path;
    uint32_t iso_lba;
    unsigned char *mem;
    size_t mem_size;
    uint64_t size;
    struct Entry **kids;
    int nkids, cap;
} Entry;

static Entry *entry_new(const char *name, int is_dir) {
    Entry *e = (Entry *)calloc(1, sizeof(Entry));
    e->name = xstrdup(name);
    e->is_dir = is_dir;
    return e;
}
static void entry_add(Entry *dir, Entry *kid) {
    if (dir->nkids >= dir->cap) {
        dir->cap = dir->cap ? dir->cap * 2 : 8;
        dir->kids = (Entry **)realloc(dir->kids, (size_t)dir->cap * sizeof(Entry *));
    }
    dir->kids[dir->nkids++] = kid;
}
static void entry_free(Entry *e) {
    int i;
    if (!e) return;
    for (i = 0; i < e->nkids; i++) entry_free(e->kids[i]);
    free(e->kids);
    free(e->name);
    if (e->path) free(e->path);
    if (e->mem) free(e->mem);
    free(e);
}
static int name_cmp(const void *a, const void *b) {
    Entry *x = *(Entry **)a, *y = *(Entry **)b;
    return _stricmp(x->name, y->name);
}
static void sort_tree(Entry *dir) {
    int i;
    if (dir->nkids > 1) qsort(dir->kids, (size_t)dir->nkids, sizeof(Entry *), name_cmp);
    for (i = 0; i < dir->nkids; i++) if (dir->kids[i]->is_dir) sort_tree(dir->kids[i]);
}
static char *path_join2(const char *a, const char *b) {
    size_t la = strlen(a), lb = strlen(b);
    char *p = (char *)malloc(la + lb + 2);
    memcpy(p, a, la);
    if (la && a[la - 1] != '\\' && a[la - 1] != '/') p[la++] = '\\';
    memcpy(p + la, b, lb + 1);
    return p;
}
static Entry *scan_folder(const char *path, const char *name) {
    Entry *dir = entry_new(name, 1);
    char *pat = path_join2(path, "*");
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pat, &fd);
    free(pat);
    if (h == INVALID_HANDLE_VALUE) return dir;
    do {
        if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue;
        {
            char *full = path_join2(path, fd.cFileName);
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                entry_add(dir, scan_folder(full, fd.cFileName));
                free(full);
            } else {
                Entry *f = entry_new(fd.cFileName, 0);
                f->path = full;
                f->size = ((uint64_t)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
                entry_add(dir, f);
            }
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    sort_tree(dir);
    return dir;
}

/* ---- ISO 9660 / Joliet ---- */
static FILE *g_iso = 0;
static int g_use_iso = 0;

static void utf8_put(SB *b, unsigned int cp) {
    if (cp < 0x80) sb_ch(b, (char)cp);
    else if (cp < 0x800) { sb_ch(b, (char)(0xC0 | (cp >> 6))); sb_ch(b, (char)(0x80 | (cp & 63))); }
    else if (cp < 0x10000) { sb_ch(b, (char)(0xE0 | (cp >> 12))); sb_ch(b, (char)(0x80 | ((cp >> 6) & 63))); sb_ch(b, (char)(0x80 | (cp & 63))); }
    else { sb_ch(b, (char)(0xF0 | (cp >> 18))); sb_ch(b, (char)(0x80 | ((cp >> 12) & 63))); sb_ch(b, (char)(0x80 | ((cp >> 6) & 63))); sb_ch(b, (char)(0x80 | (cp & 63))); }
}
static unsigned int utf8_decode(const char **pp) {
    const unsigned char *p = (const unsigned char *)*pp;
    unsigned int c = *p++;
    if (c < 0x80) { *pp = (const char *)p; return c; }
    if ((c & 0xE0) == 0xC0 && (p[0] & 0xC0) == 0x80) { c = ((c & 31) << 6) | (p[0] & 63); p += 1; }
    else if ((c & 0xF0) == 0xE0 && (p[0] & 0xC0) == 0x80 && (p[1] & 0xC0) == 0x80) { c = ((c & 15) << 12) | ((p[0] & 63) << 6) | (p[1] & 63); p += 2; }
    else if ((c & 0xF8) == 0xF0 && (p[0] & 0xC0) == 0x80 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) { c = ((c & 7) << 18) | ((p[0] & 63) << 12) | ((p[1] & 63) << 6) | (p[2] & 63); p += 3; }
    else { c = '?'; }
    *pp = (const char *)p;
    return c;
}
static char *iso_name(const unsigned char *raw, int len, int joliet) {
    SB b;
    int i;
    sb_init(&b);
    if (joliet) {
        for (i = 0; i + 1 < len; i += 2) {
            unsigned int cp = ((unsigned int)raw[i] << 8) | raw[i + 1];
            if (cp == 0) break;
            utf8_put(&b, cp);
        }
    } else {
        for (i = 0; i < len; i++) sb_ch(&b, (char)raw[i]);
    }
    for (i = (int)b.n - 1; i >= 0; i--) {
        if (b.s[i] == ';') { b.n = (size_t)i; b.s[i] = 0; break; }
    }
    while (b.n > 0 && (b.s[b.n - 1] == '.' || b.s[b.n - 1] == ' ')) b.s[--b.n] = 0;
    for (i = 0; i < (int)b.n; i++) {
        unsigned char c = (unsigned char)b.s[i];
        if (c < 32 || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|' || c == '\\' || c == '/') b.s[i] = '_';
    }
    return b.s;
}
static int iso_parse_dir(FILE *iso, uint32_t lba, uint32_t size, int joliet, Entry *dir, int depth) {
    unsigned char *buf;
    uint32_t off = 0;
    if (depth > 20 || size == 0 || size > 32u * 1024u * 1024u) return 0;
    buf = (unsigned char *)malloc(size);
    if (!buf) return 0;
    if (_fseeki64(iso, (long long)lba * 2048, SEEK_SET) != 0 || fread(buf, 1, size, iso) != size) { free(buf); return 0; }
    while (off < size) {
        unsigned len = buf[off];
        if (len == 0) {
            uint32_t next = (off / 2048 + 1) * 2048;
            if (next <= off) break;
            off = next;
            continue;
        }
        if (len < 34 || off + len > size) break;
        {
            uint32_t elba = rd32(buf + off + 2);
            uint32_t esize = rd32(buf + off + 10);
            int flags = buf[off + 25];
            int nl = buf[off + 32];
            if (nl > 0 && (uint32_t)(33 + nl) <= len && !(nl == 1 && (buf[off + 33] == 0 || buf[off + 33] == 1))) {
                char *nm = iso_name(buf + off + 33, nl, joliet);
                if (nm[0]) {
                    Entry *e = entry_new(nm, (flags & 2) ? 1 : 0);
                    e->iso_lba = elba;
                    if (flags & 2) {
                        if (!iso_parse_dir(iso, elba, esize, joliet, e, depth + 1)) { /* empty dir */ }
                    } else {
                        e->size = esize;
                    }
                    entry_add(dir, e);
                }
                free(nm);
            }
        }
        off += len;
    }
    free(buf);
    return 1;
}
static Entry *scan_iso(const char *path) {
    unsigned char sec[2048];
    Entry *root = entry_new("", 1);
    int joliet = 0, have_pvd = 0, i;
    unsigned char rootrec[34];
    memset(rootrec, 0, sizeof(rootrec));
    g_use_iso = 0;
    g_iso = fopen(path, "rb");
    if (!g_iso) { entry_free(root); return 0; }
    if (_fseeki64(g_iso, (long long)16 * 2048, SEEK_SET) != 0) { fclose(g_iso); g_iso = 0; entry_free(root); return 0; }
    for (i = 0; i < 64; i++) {
        if (fread(sec, 1, 2048, g_iso) != 2048) break;
        if (sec[0] == 255) break;
        if (sec[1] != 'C' || sec[2] != 'D' || sec[3] != '0' || sec[4] != '0' || sec[5] != '1') continue;
        if (sec[0] == 1 && !have_pvd) {
            memcpy(rootrec, sec + 156, 34);
            have_pvd = 1;
        } else if (sec[0] == 2 && sec[88] == 0x25 && sec[89] == 0x2F &&
                   (sec[90] == 0x45 || sec[90] == 0x40 || sec[90] == 0x43)) {
            memcpy(rootrec, sec + 156, 34);
            joliet = 1;
        }
    }
    if (!have_pvd) { fclose(g_iso); g_iso = 0; entry_free(root); return 0; }
    g_use_iso = 1;
    iso_parse_dir(g_iso, rd32(rootrec + 2), rd32(rootrec + 10), joliet, root, 0);
    sort_tree(root);
    return root;
}

/* ============================ FAT32 ============================ */
typedef struct {
    Target *t;
    uint32_t part_start;
    uint32_t total_sectors;
    uint32_t spc;
    uint32_t reserved;
    uint32_t numfats;
    uint32_t fatsz;
    uint32_t clusters;
    uint32_t data_start;
    uint32_t root_cluster;
    uint32_t *fat;
    uint32_t next_free;
    uint32_t free_count;
    uint32_t serial;
    char label[12];
    uint32_t cluster_bytes;
} Fat;

static int fat_geometry(uint32_t total_sectors, uint32_t spc, uint32_t *fatsz_out, uint32_t *clusters_out) {
    uint64_t fatsz = 1, clusters = 0;
    int it;
    if (total_sectors <= 64 || spc == 0) return 0;
    for (it = 0; it < 20; it++) {
        uint64_t data = (uint64_t)total_sectors - 32 - 2 * fatsz;
        if ((int64_t)data <= 0) return 0;
        clusters = data / spc;
        {
            uint64_t nf = ((clusters + 2) * 4 + 511) / 512;
            if (nf < 1) nf = 1;
            if (nf == fatsz) break;
            fatsz = nf;
        }
    }
    if (clusters < 2 || clusters > 0x0FFFFFF0u) return 0;
    *fatsz_out = (uint32_t)fatsz;
    *clusters_out = (uint32_t)clusters;
    return 1;
}
static int is_sfn_char(unsigned char c) {
    if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) return 1;
    return strchr("$%'-_@~`!(){}^#&", c) != 0;
}
static void make_dos_dt(uint16_t *d, uint16_t *t) {
    SYSTEMTIME st;
    GetLocalTime(&st);
    *d = (uint16_t)(((st.wYear - 1980) << 9) | (st.wMonth << 5) | st.wDay);
    *t = (uint16_t)((st.wHour << 11) | (st.wMinute << 5) | (st.wSecond / 2));
}
static void format_sfn(const unsigned char base[8], const unsigned char ext[3], unsigned char out[11]) {
    memcpy(out, base, 8);
    memcpy(out + 8, ext, 3);
}
static unsigned char sfn_checksum(const unsigned char n[11]) {
    unsigned char s = 0;
    int i;
    for (i = 0; i < 11; i++) s = (unsigned char)(((s & 1) << 7) + (s >> 1) + n[i]);
    return s;
}
static void make_base_ext(const char *name, unsigned char *base_out, int *fit_out, unsigned char *ext_out) {
    const char *dot = strrchr(name, '.');
    const char *bend = (dot && dot != name) ? dot : name + strlen(name);
    int i, nb = 0, ne = 0, ok = 1;
    unsigned char base[8], ext[3];
    memset(base, ' ', 8);
    memset(ext, ' ', 3);
    if (*name == '.' || *name == ' ') ok = 0;
    for (i = 0; name + i < bend; i++) {
        unsigned char c = (unsigned char)name[i];
        if (c >= 'a' && c <= 'z') c = (unsigned char)(c - 32);
        if (c == ' ' || c == '.') { ok = 0; continue; }
        if (!is_sfn_char(c)) { c = '_'; ok = 0; }
        if (nb < 8) base[nb++] = c; else ok = 0;
    }
    if (nb == 0) ok = 0;
    if (dot && dot != name) {
        for (i = 1; dot[i]; i++) {
            unsigned char c = (unsigned char)dot[i];
            if (c >= 'a' && c <= 'z') c = (unsigned char)(c - 32);
            if (c == ' ' || c == '.') { ok = 0; continue; }
            if (!is_sfn_char(c)) { c = '_'; ok = 0; }
            if (ne < 3) ext[ne++] = c; else ok = 0;
        }
    }
    memcpy(base_out, base, 8);
    memcpy(ext_out, ext, 3);
    *fit_out = ok;
}
static void make_short_name(const char *name, int tail, unsigned char out[11]) {
    unsigned char base[8], ext[3];
    int fit, i, b = 0, nl, room;
    char num[12];
    make_base_ext(name, base, &fit, ext);
    if (tail > 0) {
        snprintf(num, sizeof(num), "~%d", tail);
        nl = (int)strlen(num);
        room = 8 - nl;
        if (room < 1) room = 1;
        memset(base, ' ', 8);
        for (i = 0; name[i] && name[i] != '.' && b < room; i++) {
            unsigned char c = (unsigned char)name[i];
            if (c == ' ' || c == '.') continue;
            if (c >= 'a' && c <= 'z') c = (unsigned char)(c - 32);
            if (!is_sfn_char(c)) c = '_';
            base[b++] = c;
        }
        if (b == 0) base[b++] = '_';
        for (i = 0; i < nl && room + i < 8; i++) base[room + i] = (unsigned char)num[i];
    }
    format_sfn(base, ext, out);
    (void)fit;
}
static int sfn_used(unsigned char (*used)[11], int n, const unsigned char out[11]) {
    int i;
    for (i = 0; i < n; i++) if (memcmp(used[i], out, 11) == 0) return 1;
    return 0;
}
static int utf16_len(const char *s) {
    int n = 0;
    const char *p = s;
    while (*p) { unsigned int c = utf8_decode(&p); n += c >= 0x10000 ? 2 : 1; }
    return n;
}
static int to_utf16(const char *s, uint16_t *out, int cap) {
    const char *p = s;
    int n = 0;
    while (*p && n < cap) {
        unsigned int c = utf8_decode(&p);
        if (c >= 0x10000) {
            c -= 0x10000;
            if (n < cap) out[n++] = (uint16_t)(0xD800 + (c >> 10));
            if (n < cap) out[n++] = (uint16_t)(0xDC00 + (c & 0x3FF));
        } else out[n++] = (uint16_t)c;
    }
    return n;
}
static uint64_t tree_clusters(Entry *dir, uint32_t cluster_bytes) {
    uint64_t total = 1;
    uint64_t entry_bytes = 128;
    int i;
    for (i = 0; i < dir->nkids; i++) {
        Entry *k = dir->kids[i];
        if (k->is_dir) total += tree_clusters(k, cluster_bytes);
        else if (k->size > 0) total += (k->size + cluster_bytes - 1) / cluster_bytes;
        entry_bytes += (uint64_t)(1 + (utf16_len(k->name) + 12) / 13) * 32;
    }
    {
        uint64_t dc = (entry_bytes + cluster_bytes - 1) / cluster_bytes;
        if (dc < 1) dc = 1;
        total += dc - 1;
    }
    return total;
}
static uint64_t tree_bytes(Entry *dir) {
    uint64_t total = 0;
    int i;
    for (i = 0; i < dir->nkids; i++) {
        Entry *k = dir->kids[i];
        total += k->is_dir ? tree_bytes(k) : k->size;
    }
    return total;
}
static uint32_t fat_alloc(Fat *fs, uint32_t n) {
    uint32_t first, i;
    if (n == 0) return 0;
    if ((uint64_t)fs->next_free + n > (uint64_t)fs->clusters + 2) return 0;
    first = fs->next_free;
    for (i = 0; i < n; i++) {
        uint32_t c = first + i;
        fs->fat[c] = (i + 1 < n) ? (c + 1) : 0x0FFFFFFF;
    }
    fs->next_free += n;
    fs->free_count -= n;
    return first;
}
static uint64_t cluster_off(Fat *fs, uint32_t c) {
    return ((uint64_t)fs->part_start + fs->data_start + (uint64_t)(c - 2) * fs->spc) * 512;
}
static int write_at_cluster(Fat *fs, uint32_t c, const void *data, size_t len) {
    unsigned char *tmp;
    size_t put = len > fs->cluster_bytes ? fs->cluster_bytes : len;
    tmp = (unsigned char *)calloc(1, fs->cluster_bytes);
    if (!tmp) return 0;
    if (put) memcpy(tmp, data, put);
    { int ok = tgt_write(fs->t, cluster_off(fs, c), tmp, fs->cluster_bytes); free(tmp); return ok; }
}
static int write_dir_data(Fat *fs, uint32_t first, const char *data, size_t len) {
    uint32_t c = first;
    size_t pos = 0;
    while (c >= 2 && c < 0x0FFFFFF8u) {
        size_t chunk = len - pos;
        if (chunk > fs->cluster_bytes) chunk = fs->cluster_bytes;
        if (!write_at_cluster(fs, c, data + pos, chunk)) return 0;
        pos += chunk;
        if (pos >= len) break;
        c = fs->fat[c];
    }
    return pos >= len;
}
static void add_lfn(SB *b, const char *name, const unsigned char shortname[11]) {
    uint16_t u16[300];
    int n = to_utf16(name, u16, 300);
    int chunks = (n + 12) / 13;
    unsigned char cks = sfn_checksum(shortname);
    int ci, k;
    if (chunks < 1) chunks = 1;
    for (ci = chunks; ci >= 1; ci--) {
        unsigned char e[32];
        memset(e, 0, 32);
        e[0] = (unsigned char)(ci | (ci == chunks ? 0x40 : 0));
        e[11] = 0x0F;
        e[13] = cks;
        for (k = 0; k < 13; k++) {
            int idx = (ci - 1) * 13 + k;
            uint16_t ch = idx < n ? u16[idx] : (idx == n ? 0 : 0xFFFF);
            int o;
            if (k < 5) o = 1 + k * 2;
            else if (k < 11) o = 14 + (k - 5) * 2;
            else o = 28 + (k - 11) * 2;
            e[o] = (unsigned char)(ch & 255);
            e[o + 1] = (unsigned char)(ch >> 8);
        }
        sb_addn(b, e, 32);
    }
}
static void add_sfn(SB *b, const unsigned char n[11], int attr, uint32_t cluster, uint32_t size) {
    unsigned char e[32];
    uint16_t d, t;
    memset(e, 0, 32);
    memcpy(e, n, 11);
    e[11] = (unsigned char)attr;
    make_dos_dt(&d, &t);
    wr16(e + 14, t); wr16(e + 16, d); wr16(e + 18, d); wr16(e + 22, t); wr16(e + 24, d);
    wr16(e + 20, (uint16_t)(cluster >> 16));
    wr16(e + 26, (uint16_t)(cluster & 0xFFFF));
    wr32(e + 28, size);
    sb_addn(b, e, 32);
}
static int write_file_data(Fat *fs, Entry *e, uint32_t *first_out) {
    uint32_t nclus = 0, first = 0, c;
    unsigned char *cbuf;
    uint64_t left = e->size, done = 0;
    FILE *src = 0;
    *first_out = 0;
    if (e->size > 0xFFFFFFFFu) { logmsg("File too big for FAT32: %s", e->name); return 0; }
    if (e->size > 0) {
        nclus = (uint32_t)((e->size + fs->cluster_bytes - 1) / fs->cluster_bytes);
        first = fat_alloc(fs, nclus);
        if (!first) { logmsg("No free space for: %s", e->name); return 0; }
        *first_out = first;
    }
    if (e->size == 0) return 1;
    cbuf = (unsigned char *)malloc(fs->cluster_bytes);
    if (!cbuf) return 0;
    if (!e->mem) {
        if (g_use_iso) {
            if (_fseeki64(g_iso, (long long)e->iso_lba * 2048, SEEK_SET) != 0) { free(cbuf); return 0; }
        } else {
            src = fopen(e->path, "rb");
            if (!src) { logmsg("I can not read: %s", e->path ? e->path : e->name); free(cbuf); return 0; }
        }
    }
    c = first;
    while (left > 0) {
        size_t chunk = left > fs->cluster_bytes ? fs->cluster_bytes : (size_t)left;
        size_t got = 0;
        memset(cbuf, 0, fs->cluster_bytes);
        if (e->mem) { memcpy(cbuf, e->mem + done, chunk); got = chunk; }
        else if (g_use_iso) got = fread(cbuf, 1, chunk, g_iso);
        else got = fread(cbuf, 1, chunk, src);
        if (got != chunk) {
            logmsg("I could not read all of: %s", e->name);
            if (src) fclose(src);
            free(cbuf);
            return 0;
        }
        if (!tgt_write(fs->t, cluster_off(fs, c), cbuf, fs->cluster_bytes)) {
            if (src) fclose(src);
            free(cbuf);
            return 0;
        }
        done += chunk;
        left -= chunk;
        if (left > 0) c = fs->fat[c];
    }
    if (src) fclose(src);
    free(cbuf);
    return 1;
}

static int write_dir_rec(Fat *fs, Entry *dir, uint32_t parent_cluster, int is_root);

static int write_dir_rec(Fat *fs, Entry *dir, uint32_t parent_cluster, int is_root) {
    int i, n = dir->nkids, nused = 0, used_cap = 0;
    uint32_t *firsts = n ? (uint32_t *)calloc((size_t)n, sizeof(uint32_t)) : 0;
    uint64_t *sizes = n ? (uint64_t *)calloc((size_t)n, sizeof(uint64_t)) : 0;
    unsigned char (*used)[11] = 0;
    uint32_t self;
    SB buf;
    if (n && (!firsts || !sizes)) { free(firsts); free(sizes); return 0; }
    self = fat_alloc(fs, 1);
    if (!self) { logmsg("The disk is full."); free(firsts); free(sizes); return 0; }
    for (i = 0; i < n; i++) {
        Entry *k = dir->kids[i];
        if (k->is_dir) {
            uint32_t cf = (uint32_t)write_dir_rec(fs, k, self, 0);
            if (!cf) { free(firsts); free(sizes); free(used); return 0; }
            firsts[i] = cf;
            sizes[i] = 0;
        } else {
            uint32_t cf = 0;
            if (!write_file_data(fs, k, &cf)) { free(firsts); free(sizes); free(used); return 0; }
            firsts[i] = cf;
            sizes[i] = k->size;
        }
    }
    sb_init(&buf);
    {
        unsigned char dn[11];
        memset(dn, ' ', 11); dn[0] = '.'; add_sfn(&buf, dn, 0x10, self, 0);
        memset(dn, ' ', 11); dn[0] = '.'; dn[1] = '.'; add_sfn(&buf, dn, 0x10, is_root ? 0 : parent_cluster, 0);
        if (is_root) {
            unsigned char ln[11];
            memcpy(ln, fs->label, 11);
            add_sfn(&buf, ln, 0x08, 0, 0);
        }
        for (i = 0; i < n; i++) {
            Entry *k = dir->kids[i];
            unsigned char sn[11], base[8], ext[3];
            int tail = 0, fit = 0;
            make_base_ext(k->name, base, &fit, ext);
            make_short_name(k->name, 0, sn);
            if (!fit || sfn_used(used, nused, sn)) {
                for (tail = 1; tail < 100000; tail++) {
                    make_short_name(k->name, tail, sn);
                    if (!sfn_used(used, nused, sn)) break;
                }
            }
            if (nused >= used_cap) {
                used_cap = used_cap ? used_cap * 2 : 16;
                used = (unsigned char (*)[11])realloc(used, (size_t)used_cap * 11);
            }
            if (!used) { free(buf.s); free(firsts); free(sizes); return 0; }
            memcpy(used[nused++], sn, 11);
            add_lfn(&buf, k->name, sn);
            add_sfn(&buf, sn, k->is_dir ? 0x10 : 0x20, firsts[i], (uint32_t)sizes[i]);
        }
    }
    {
        uint32_t needed = (uint32_t)((buf.n + fs->cluster_bytes - 1) / fs->cluster_bytes);
        if (needed < 1) needed = 1;
        if (needed > 1) {
            uint32_t extra = fat_alloc(fs, needed - 1);
            if (!extra) { logmsg("The disk is full."); free(buf.s); free(firsts); free(sizes); free(used); return 0; }
            fs->fat[self] = extra;
        }
        if (!write_dir_data(fs, self, buf.s, buf.n)) { free(buf.s); free(firsts); free(sizes); free(used); return 0; }
    }
    free(buf.s);
    free(firsts);
    free(sizes);
    free(used);
    return (int)self;
}

static uint32_t make_serial(void) {
    LARGE_INTEGER q;
    QueryPerformanceCounter(&q);
    return (uint32_t)(time(0) ^ GetTickCount() ^ (uint32_t)q.QuadPart ^ ((uint32_t)GetCurrentProcessId() << 16));
}
static int write_boot_sector(Fat *fs) {
    unsigned char bs[512], fsi[512];
    uint64_t base = (uint64_t)fs->part_start * 512;
    memset(bs, 0, sizeof(bs));
    bs[0] = 0xEB; bs[1] = 0x58; bs[2] = 0x90;
    memcpy(bs + 3, "MSDOS5.0", 8);
    wr16(bs + 11, 512);
    bs[13] = (unsigned char)fs->spc;
    wr16(bs + 14, (uint16_t)fs->reserved);
    bs[16] = (unsigned char)fs->numfats;
    bs[21] = 0xF8;
    wr16(bs + 24, 63);
    wr16(bs + 26, 255);
    wr32(bs + 28, fs->part_start);
    wr32(bs + 32, fs->total_sectors);
    wr32(bs + 36, fs->fatsz);
    wr32(bs + 44, fs->root_cluster);
    wr16(bs + 48, 1);
    wr16(bs + 50, 6);
    bs[64] = 0x80;
    bs[66] = 0x29;
    wr32(bs + 67, fs->serial);
    memcpy(bs + 71, fs->label, 11);
    memcpy(bs + 82, "FAT32   ", 8);
    bs[510] = 0x55; bs[511] = 0xAA;
    memset(fsi, 0, sizeof(fsi));
    wr32(fsi + 0, 0x41615252);
    wr32(fsi + 484, 0x61417272);
    wr32(fsi + 488, fs->free_count);
    wr32(fsi + 492, fs->next_free < fs->clusters + 2 ? fs->next_free : 0xFFFFFFFFu);
    wr32(fsi + 508, 0xAA550000);
    if (!tgt_write(fs->t, base, bs, 512)) return 0;
    if (!tgt_write(fs->t, base + 6 * 512, bs, 512)) return 0;
    if (!tgt_write(fs->t, base + 1 * 512, fsi, 512)) return 0;
    if (!tgt_write(fs->t, base + 7 * 512, fsi, 512)) return 0;
    return 1;
}
static int write_fats(Fat *fs) {
    uint64_t base = ((uint64_t)fs->part_start + fs->reserved) * 512;
    uint32_t i;
    for (i = 0; i < fs->numfats; i++) {
        if (!tgt_write(fs->t, base + (uint64_t)i * fs->fatsz * 512, fs->fat, (size_t)fs->fatsz * 512)) return 0;
    }
    return 1;
}
static int build_fat_volume(Target *t, uint32_t part_start, uint32_t total_sectors, uint32_t spc,
                            const char *label, Entry *root, int quick, int do_zero) {
    Fat fs;
    uint64_t used, cl_bytes;
    memset(&fs, 0, sizeof(fs));
    fs.t = t;
    fs.part_start = part_start;
    fs.total_sectors = total_sectors;
    fs.spc = spc;
    fs.reserved = 32;
    fs.numfats = 2;
    fs.cluster_bytes = spc * 512;
    fs.serial = make_serial();
    upper_label(label, fs.label);
    if (!fat_geometry(total_sectors, spc, &fs.fatsz, &fs.clusters)) {
        logmsg("This size does not work as FAT32. Try another size or cluster size.");
        return 0;
    }
    cl_bytes = fs.cluster_bytes;
    used = tree_clusters(root, (uint32_t)cl_bytes);
    if (used > fs.clusters) {
        logmsg("The files need more space than the volume has. Need %llu clusters, have %u.",
               (unsigned long long)used, fs.clusters);
        return 0;
    }
    fs.data_start = fs.reserved + fs.numfats * fs.fatsz;
    fs.fat = (uint32_t *)calloc((size_t)fs.clusters + 2, sizeof(uint32_t));
    if (!fs.fat) { logmsg("Not enough memory."); return 0; }
    fs.fat[0] = 0x0FFFFFF8;
    fs.fat[1] = 0x0FFFFFFF;
    fs.next_free = 2;
    fs.free_count = fs.clusters;
    if (do_zero) {
        uint64_t bytes = (uint64_t)fs.clusters * fs.cluster_bytes;
        uint64_t off = ((uint64_t)fs.part_start + fs.data_start) * 512;
        uint64_t done = 0;
        report_msg("Zeroing the volume (full format)...");
        while (done < bytes) {
            uint64_t chunk = bytes - done;
            if (chunk > 4u * 1024u * 1024u) chunk = 4u * 1024u * 1024u;
            if (!tgt_zero(t, off + done, chunk)) { logmsg("I could not write to the target."); free(fs.fat); return 0; }
            done += chunk;
            report((uint64_t)((long double)done / (long double)bytes * 1000000.0L), 1000000, "Formatting...");
        }
    }
    {
        int rc = write_dir_rec(&fs, root, 0, 1);
        if (rc <= 0) { free(fs.fat); return 0; }
        fs.root_cluster = (uint32_t)rc;
    }
    if (!write_fats(&fs) || !write_boot_sector(&fs)) {
        logmsg("I could not write the file system.");
        free(fs.fat);
        return 0;
    }
    logmsg("FAT32 volume: %u clusters of %u bytes, label %s, %u free clusters.",
           fs.clusters, fs.cluster_bytes, label && label[0] ? label : "REALUSB", fs.free_count);
    free(fs.fat);
    return 1;
}

static void add_mem_file(Entry *dir, const char *name, unsigned char *data, size_t size) {
    Entry *e = entry_new(name, 0);
    e->mem = data;
    e->mem_size = size;
    e->size = size;
    entry_add(dir, e);
}
static unsigned char *make_autorun_inf(const char *label, size_t *out_n) {
    SB b;
    sb_init(&b);
    sb_add(&b, "[autorun]\r\nlabel=");
    sb_add(&b, label ? label : "RealUSB");
    sb_add(&b, "\r\nicon=autorun.ico\r\n");
    *out_n = b.n;
    return (unsigned char *)b.s;
}
static unsigned char *make_ico(size_t *out_n) {
    const int W = 16, H = 16;
    size_t pix = (size_t)W * H * 4, total = 6 + 16 + 40 + pix;
    unsigned char *b = (unsigned char *)calloc(1, total);
    int x, y;
    b[2] = 1; b[4] = 1;
    b[6] = W; b[7] = H; b[12] = 32;
    wr32(b + 14, (uint32_t)(40 + pix));
    wr32(b + 18, 22);
    wr32(b + 22, 40);
    wr32(b + 26, W);
    wr32(b + 30, H * 2);
    wr16(b + 34, 1);
    wr16(b + 36, 32);
    wr32(b + 42, (uint32_t)pix);
    for (y = 0; y < H; y++) for (x = 0; x < W; x++) {
        unsigned char *p = b + 22 + 40 + ((size_t)(H - 1 - y) * W + x) * 4;
        int in = (x >= 3 && x <= 12 && y >= 5 && y <= 13);
        int metal = (x >= 6 && x <= 9 && y >= 1 && y <= 4);
        int led = (x >= 10 && x <= 11 && y >= 8 && y <= 9);
        if (metal) { p[0] = 200; p[1] = 200; p[2] = 205; p[3] = 255; }
        else if (in) { p[0] = 230; p[1] = 140; p[2] = 30; p[3] = 255; if (led) { p[0] = 80; p[1] = 255; p[2] = 120; } }
    }
    *out_n = total;
    return b;
}

/* ============================ partition tables ============================ */
static void make_guid(unsigned char g[16]) {
    static uint64_t ctr = 0;
    LARGE_INTEGER q;
    uint64_t a, b;
    QueryPerformanceCounter(&q);
    ctr++;
    a = ((uint64_t)time(0) * 0x9E3779B97F4A7C15ULL) ^ (uint64_t)GetTickCount64() ^ (uint64_t)q.QuadPart ^ (ctr * 0xBF58476D1CE4E5B9ULL);
    b = ((uint64_t)GetCurrentProcessId() << 32) ^ (uint64_t)(uintptr_t)&ctr ^ (a >> 29) ^ (a * 0x94D049BB133111EBULL);
    wr64(g, a);
    wr64(g + 8, b);
    g[7] = (unsigned char)((g[7] & 0x0F) | 0x40);
    g[8] = (unsigned char)((g[8] & 0x3F) | 0x80);
}
static void chs_bytes(uint64_t lba, unsigned char out[3]) {
    uint32_t c = (uint32_t)(lba / (255ULL * 63ULL));
    uint32_t h = (uint32_t)((lba / 63ULL) % 255ULL);
    uint32_t s = (uint32_t)(lba % 63ULL) + 1;
    if (c > 1023) { out[0] = 0xFE; out[1] = 0xFF; out[2] = 0xFF; return; }
    out[0] = (unsigned char)h;
    out[1] = (unsigned char)(((c >> 2) & 0xC0) | (s & 0x3F));
    out[2] = (unsigned char)(c & 0xFF);
}
typedef struct {
    int scheme;        /* 0 = MBR, 1 = GPT, 2 = super floppy */
    int target;        /* 0 = BIOS, 1 = UEFI, 2 = both */
    uint32_t disk_sectors;
    uint32_t part_start;
    uint32_t part_sectors;
    int has_extra;
    uint32_t extra_start;
    uint32_t extra_sectors;
    char label[16];
} Layout;
static const unsigned char GUID_ESP[16] = { 0x28,0x73,0x2A,0xC1,0x1F,0xF8,0xD2,0x11,0xBA,0x4B,0x00,0xA0,0xC9,0x3E,0xC9,0x3B };
static const unsigned char GUID_BASIC[16] = { 0xA2,0xA0,0xD0,0xEB,0xE5,0xB9,0x33,0x44,0x87,0xC0,0x68,0xB6,0xB7,0x26,0x99,0xC7 };
static void write_gpt_entry(unsigned char *e, const unsigned char type[16], const unsigned char uniq[16],
                            uint64_t first, uint64_t last, const char *name) {
    int i;
    uint16_t u16[36];
    int n = to_utf16(name, u16, 35);
    memcpy(e, type, 16);
    memcpy(e + 16, uniq, 16);
    wr64(e + 32, first);
    wr64(e + 40, last);
    for (i = 0; i < n; i++) { e[56 + i * 2] = (unsigned char)(u16[i] & 255); e[56 + i * 2 + 1] = (unsigned char)(u16[i] >> 8); }
}
static void gpt_header(unsigned char h[92], uint64_t cur, uint64_t backup, uint64_t first_use, uint64_t last_use,
                       const unsigned char disk_guid[16], uint64_t entries_lba, const unsigned char *entries, size_t entries_len) {
    memset(h, 0, 92);
    memcpy(h, "EFI PART", 8);
    wr32(h + 8, 0x00010000);
    wr32(h + 12, 92);
    wr64(h + 24, cur);
    wr64(h + 32, backup);
    wr64(h + 40, first_use);
    wr64(h + 48, last_use);
    memcpy(h + 56, disk_guid, 16);
    wr64(h + 72, entries_lba);
    wr32(h + 80, 128);
    wr32(h + 84, 128);
    wr32(h + 88, crc32_buf(entries, entries_len));
    wr32(h + 16, crc32_buf(h, 92));
}
static int write_partition_tables(Target *t, const Layout *L) {
    unsigned char mbr[512];
    memset(mbr, 0, sizeof(mbr));
    if (L->scheme == 2) return 1;
    if (L->scheme == 0) {
        unsigned char *pe = mbr + 446;
        wr32(mbr + 440, make_serial());
        pe[0] = (L->target == 1) ? 0x00 : 0x80;
        chs_bytes(L->part_start, pe + 1);
        pe[4] = 0x0C;
        chs_bytes((uint64_t)L->part_start + L->part_sectors - 1, pe + 5);
        wr32(pe + 8, L->part_start);
        wr32(pe + 12, L->part_sectors);
        if (L->has_extra) {
            unsigned char *p2 = mbr + 462;
            chs_bytes(L->extra_start, p2 + 1);
            p2[4] = 0x0C;
            chs_bytes((uint64_t)L->extra_start + L->extra_sectors - 1, p2 + 5);
            wr32(p2 + 8, L->extra_start);
            wr32(p2 + 12, L->extra_sectors);
        }
        mbr[510] = 0x55; mbr[511] = 0xAA;
        return tgt_write(t, 0, mbr, 512);
    }
    {
        unsigned char entries[128 * 128];
        unsigned char disk_guid[16], unique1[16], unique2[16];
        unsigned char hdr[92];
        unsigned char *pe = mbr + 446;
        uint64_t total = L->disk_sectors;
        uint64_t backup_entries_lba = total - 33;
        memset(entries, 0, sizeof(entries));
        make_guid(disk_guid);
        make_guid(unique1);
        write_gpt_entry(entries, (L->target == 0) ? GUID_BASIC : GUID_ESP, unique1,
                        L->part_start, (uint64_t)L->part_start + L->part_sectors - 1,
                        L->target == 0 ? "Basic data partition" : "EFI System Partition");
        if (L->has_extra) {
            make_guid(unique2);
            write_gpt_entry(entries + 128, GUID_BASIC, unique2,
                            L->extra_start, (uint64_t)L->extra_start + L->extra_sectors - 1, "DATA");
        }
        pe[1] = 0x00; pe[2] = 0x02; pe[3] = 0x00;
        pe[4] = 0xEE;
        pe[5] = 0xFF; pe[6] = 0xFF; pe[7] = 0xFF;
        wr32(pe + 8, 1);
        wr32(pe + 12, (total - 1) > 0xFFFFFFFFULL ? 0xFFFFFFFFu : (uint32_t)(total - 1));
        mbr[510] = 0x55; mbr[511] = 0xAA;
        if (!tgt_write(t, 0, mbr, 512)) return 0;
        if (!tgt_write(t, 2 * 512, entries, sizeof(entries))) return 0;
        gpt_header(hdr, 1, total - 1, 34, total - 34, disk_guid, 2, entries, sizeof(entries));
        if (!tgt_write(t, 1 * 512, hdr, 92)) return 0;
        if (!tgt_write(t, backup_entries_lba * 512, entries, sizeof(entries))) return 0;
        gpt_header(hdr, total - 1, 1, 34, total - 34, disk_guid, backup_entries_lba, entries, sizeof(entries));
        if (!tgt_write(t, (total - 1) * 512, hdr, 92)) return 0;
    }
    return 1;
}

/* ============================ builder ============================ */
typedef struct {
    char scheme[16];
    char target[16];
    char label[32];
    int cluster;
    int size_mb;
    int extra_mb;
    int quick, extended, verify, badblocks, sha256, dd;
    int scheme_id, target_id;
} BuildOpt;

static int parse_scheme(const char *s) {
    if (!s || !s[0]) return 0;
    if (_stricmp(s, "gpt") == 0) return 1;
    if (_stricmp(s, "super") == 0 || _stricmp(s, "superfloppy") == 0 || _stricmp(s, "none") == 0) return 2;
    return 0;
}
static int parse_target(const char *s) {
    if (!s || !s[0]) return 2;
    if (_stricmp(s, "bios") == 0 || _stricmp(s, "csm") == 0) return 0;
    if (_stricmp(s, "uefi") == 0) return 1;
    return 2;
}
static int get_cluster_spc(BuildOpt *o, Entry *root) {
    if (o->cluster > 0) {
        if (o->cluster < 512 || o->cluster > 32768 || (o->cluster & (o->cluster - 1)) != 0) {
            logmsg("Cluster size must be 512, 1024, 2048, 4096, 8192, 16384 or 32768 bytes.");
            return 0;
        }
        return o->cluster / 512;
    }
    return tree_bytes(root) >= 200ULL * 1024ULL * 1024ULL ? 8 : 1;
}
static int is_iso_name(const char *path) {
    const char *dot = strrchr(path, '.');
    return dot && _stricmp(dot, ".iso") == 0;
}
static int scan_source(const char *src, int dd, int *raw_out) {
    *raw_out = 0;
    if (!dd && is_iso_name(src)) {
        Entry *root = scan_iso(src);
        if (!root) { logmsg("I can not read that ISO file: %s", src); return 0; }
        return (int)(intptr_t)root;
    }
    if (dd || !is_dir_path(src)) { *raw_out = 1; return 0; }
    {
        Entry *root = scan_folder(src, "");
        if (!root) { logmsg("I can not read the source folder: %s", src); return 0; }
        return (int)(intptr_t)root;
    }
}

/* verify a built FAT32 volume: boot signature, FAT copies equal */
static int verify_fat_volume(Target *t, uint32_t part_start, uint32_t total_sectors, uint32_t spc) {
    unsigned char bs[512];
    uint32_t fatsz, clusters;
    unsigned char *f1, *f2;
    uint64_t base = (uint64_t)part_start * 512;
    if (!fat_geometry(total_sectors, spc, &fatsz, &clusters)) return 0;
    if (!tgt_read(t, base, bs, 512)) return 0;
    if (bs[510] != 0x55 || bs[511] != 0xAA) return 0;
    if (rd16(bs + 11) != 512 || bs[16] != 2) return 0;
    if (rd32(bs + 32) != total_sectors || rd32(bs + 36) != fatsz) return 0;
    f1 = (unsigned char *)malloc((size_t)fatsz * 512);
    f2 = (unsigned char *)malloc((size_t)fatsz * 512);
    if (!f1 || !f2) { free(f1); free(f2); return 0; }
    if (!tgt_read(t, base + (uint64_t)32 * 512, f1, (size_t)fatsz * 512) ||
        !tgt_read(t, base + (uint64_t)(32 + fatsz) * 512, f2, (size_t)fatsz * 512)) {
        free(f1); free(f2); return 0;
    }
    { int ok = memcmp(f1, f2, (size_t)fatsz * 512) == 0; free(f1); free(f2); return ok; }
}

/* Build image to file (is_device=0) or write to PhysicalDriveN (is_device=1).
   Returns 1 on success. */
static int build_image(BuildOpt *o, int disk_no, int is_device, const char *src_path, const char *out_path, uint64_t dev_sectors) {
    Entry *root = 0;
    Target t;
    Layout L;
    int raw_source = 0, spc = 0, rc = 0;
    uint32_t vol_sectors = 0, fatsz = 0, clusters = 0;
    uint64_t disk_sectors = 0;
    uint64_t need_clusters = 0;
    memset(&L, 0, sizeof(L));
    memset(&t, 0, sizeof(t));
    L.scheme = o->scheme_id;
    L.target = o->target_id;
    strncpy(L.label, o->label[0] ? o->label : "REALUSB", sizeof(L.label) - 1);

    if (is_device) {
        if (!tgt_open_disk(&t, disk_no, &dev_sectors)) {
            DWORD e = GetLastError();
            if (e == ERROR_ACCESS_DENIED) logmsg("Windows needs admin to write raw disk sectors. Start RealUSB as admin, or choose a drive letter / image file.");
            else logmsg("I can not open disk %d (Windows error %lu).", disk_no, (unsigned long)e);
            return 0;
        }
        t.size = dev_sectors * 512;
    }
    report_msg("Reading the source...");
    if (!o->dd && is_iso_name(src_path)) {
        root = scan_iso(src_path);
        if (!root) { logmsg("I can not read that ISO file: %s", src_path); goto done; }
        if (root->nkids == 0) logmsg("Note: the ISO has no files I can read. It may use a format other than ISO 9660/Joliet.");
        g_use_iso = 1;
    } else if (o->dd || !is_dir_path(src_path)) {
        raw_source = 1;
    } else {
        root = scan_folder(src_path, "");
        if (!root) { logmsg("I can not read the source folder: %s", src_path); goto done; }
        g_use_iso = 0;
    }

    if (raw_source) {
        FILE *in = fopen(src_path, "rb");
        unsigned char *buf;
        uint64_t total, done = 0;
        if (!in) { logmsg("I can not open the image: %s", src_path); goto done; }
        _fseeki64(in, 0, SEEK_END);
        total = (uint64_t)_ftelli64(in);
        _fseeki64(in, 0, SEEK_SET);
        if (is_device) {
            if (total > t.size) { logmsg("The image is bigger than the disk."); fclose(in); goto done; }
        } else {
            if (!tgt_open_file(&t, out_path, total)) { logmsg("I can not make the output file: %s", out_path); fclose(in); goto done; }
        }
        buf = (unsigned char *)malloc(1024 * 1024);
        if (!buf) { fclose(in); goto done; }
        report_msg("Writing the image (DD mode)...");
        while (done < total) {
            size_t n = total - done > 1024 * 1024 ? 1024 * 1024 : (size_t)(total - done);
            if (fread(buf, 1, n, in) != n || !tgt_write(&t, done, buf, n)) { logmsg("Write failed."); free(buf); fclose(in); goto done; }
            done += n;
            report(total ? (uint64_t)((long double)done / (long double)total * 1000000.0L) : 1000000, 1000000, "Writing the image...");
        }
        free(buf);
        fclose(in);
        logmsg("Raw image written: %llu bytes.", (unsigned long long)total);
        rc = 1;
        goto verify_out;
    }

    spc = get_cluster_spc(o, root);
    if (!spc) goto done;
    L.part_start = (o->scheme_id == 2) ? 0 : 2048;
    if (o->extra_mb > 0 && o->extra_mb < 34) { logmsg("The extra data partition needs at least 34 MB."); goto done; }
    if (!is_device && o->size_mb > 0) {
        uint32_t want = (uint32_t)o->size_mb * 2048u;
        if (!fat_geometry(want, (uint32_t)spc, &fatsz, &clusters)) { logmsg("That volume size is too small for FAT32."); goto done; }
        if (clusters < tree_clusters(root, (uint32_t)spc * 512)) { logmsg("The volume size is too small for these files."); goto done; }
        vol_sectors = want;
    } else if (!is_device) {
        uint64_t used = tree_clusters(root, (uint32_t)spc * 512);
        uint64_t c = used + 16;
        if (c < 65525) c = 65525;
        if (c > 0x0FFFFFF0u) { logmsg("Too big for FAT32."); goto done; }
        fatsz = (uint32_t)(((c + 2) * 4 + 511) / 512);
        if (32 + 2ULL * fatsz + c * (uint64_t)spc > 0xFFFFFFFFull) { logmsg("Too big for FAT32."); goto done; }
        vol_sectors = (uint32_t)(32 + 2 * fatsz + c * (uint32_t)spc);
    } else {
        uint64_t tail = (o->scheme_id == 1) ? 2048 : 0;
        uint64_t extra = (o->extra_mb > 0) ? 2048 + (uint64_t)o->extra_mb * 2048 : 0;
        uint64_t avail;
        if (dev_sectors <= L.part_start + extra + tail + 64) { logmsg("The disk is too small."); goto done; }
        avail = dev_sectors - L.part_start - extra - tail;
        avail = (avail / spc) * spc;
        if (avail > 0xFFFFFFFFull) avail = 0xFFFFFFFFull;
        vol_sectors = (uint32_t)avail;
        if (!fat_geometry(vol_sectors, (uint32_t)spc, &fatsz, &clusters)) { logmsg("The disk size does not work as FAT32."); goto done; }
        if (clusters < tree_clusters(root, (uint32_t)spc * 512)) { logmsg("The files are too big for this disk."); goto done; }
        if (clusters < 65525) { logmsg("The disk is too small for FAT32 (it needs about 34 MB or more)."); goto done; }
    }
    if (!fat_geometry(vol_sectors, (uint32_t)spc, &fatsz, &clusters)) { logmsg("Bad FAT32 geometry."); goto done; }
    L.part_sectors = vol_sectors;
    {
        uint64_t extra_start = ((uint64_t)L.part_start + vol_sectors + 2047) / 2048 * 2048;
        uint64_t end_used, tail, auto_disk;
        if (o->extra_mb > 0) {
            L.has_extra = 1;
            L.extra_start = (uint32_t)extra_start;
            L.extra_sectors = (uint32_t)o->extra_mb * 2048u;
        }
        end_used = L.has_extra ? (uint64_t)L.extra_start + L.extra_sectors : (uint64_t)L.part_start + vol_sectors;
        tail = (o->scheme_id == 1) ? 2048 : 0;
        auto_disk = ((end_used + tail + 2047) / 2048) * 2048;
        if (auto_disk < 4096) auto_disk = 4096;
        disk_sectors = is_device ? dev_sectors : auto_disk;
        if (disk_sectors < end_used + tail) { logmsg("The disk is too small for this layout."); goto done; }
        L.disk_sectors = (uint32_t)(disk_sectors > 0xFFFFFFFFull ? 0xFFFFFFFFull : disk_sectors);
    }
    if (o->extended) {
        size_t n1, n2;
        unsigned char *inf = make_autorun_inf(L.label, &n1);
        unsigned char *ico = make_ico(&n2);
        add_mem_file(root, "autorun.inf", inf, n1);
        add_mem_file(root, "autorun.ico", ico, n2);
    }
    need_clusters = tree_clusters(root, (uint32_t)spc * 512);
    if (need_clusters > clusters) { logmsg("The files need more space than the volume has."); goto done; }
    if (!is_device) {
        if (!tgt_open_file(&t, out_path, disk_sectors * 512)) { logmsg("I can not make the output file: %s", out_path); goto done; }
    } else {
        if (!tgt_zero(&t, 0, (uint64_t)L.part_start * 512)) { logmsg("I could not write to the disk."); goto done; }
    }
    logmsg("Writing %s: %u MB, %s%s, FAT32, cluster %d bytes...",
           is_device ? "disk" : out_path,
           (unsigned)((disk_sectors * 512) / (1024 * 1024)),
           o->scheme_id == 0 ? "MBR" : (o->scheme_id == 1 ? "GPT" : "Super floppy"),
           o->scheme_id != 2 ? (o->target_id == 0 ? " / BIOS" : (o->target_id == 1 ? " / UEFI" : " / BIOS or UEFI")) : "",
           spc * 512);
    report_msg("Formatting and copying files...");
    if (!build_fat_volume(&t, L.part_start, L.part_sectors, (uint32_t)spc, L.label, root, o->quick, !o->quick)) goto done;
    if (L.has_extra) {
        Entry *empty = entry_new("", 1);
        if (!build_fat_volume(&t, L.extra_start, L.extra_sectors, 1, "DATA", empty, 1, 0)) { entry_free(empty); goto done; }
        entry_free(empty);
    }
    if (!write_partition_tables(&t, &L)) { logmsg("I could not write the partition table."); goto done; }
    logmsg("Done: %s.", o->scheme_id == 0 ? "MBR" : (o->scheme_id == 1 ? "GPT" : "Super floppy"));
    rc = 1;
    tgt_close(&t);
    if (o->verify || o->badblocks) {
        int ok_verify = 1;
        if (!is_device) {
            Target v;
            if (tgt_open_file_read(&v, out_path)) {
                ok_verify = verify_fat_volume(&v, L.part_start, L.part_sectors, (uint32_t)spc);
                tgt_close(&v);
            } else ok_verify = 0;
        } else {
            Target v;
            uint64_t secs;
            if (tgt_open_disk(&v, disk_no, &secs)) {
                ok_verify = verify_fat_volume(&v, L.part_start, L.part_sectors, (uint32_t)spc);
                tgt_close(&v);
            } else ok_verify = 0;
        }
        if (ok_verify) logmsg("Verify OK: boot sector and FAT copies match.");
        else { logmsg("Verify found a problem in the file system."); rc = 0; }
        if (o->badblocks) {
            Target v;
            unsigned char *buf = (unsigned char *)malloc(1024 * 1024);
            uint64_t total = disk_sectors * 512, done = 0, errors = 0;
            int opened = 0;
            if (is_device) { uint64_t secs; opened = tgt_open_disk(&v, disk_no, &secs); }
            else opened = tgt_open_file_read(&v, out_path);
            if (opened && buf) {
                report_msg("Checking for bad blocks...");
                while (done < total) {
                    size_t n = total - done > 1024 * 1024 ? 1024 * 1024 : (size_t)(total - done);
                    if (!tgt_read(&v, done, buf, n)) errors++;
                    done += n;
                    report(total ? (uint64_t)((long double)done / (long double)total * 1000000.0L) : 1000000, 1000000, "Checking blocks...");
                }
                tgt_close(&v);
            }
            free(buf);
            if (errors) { logmsg("Bad block check found %llu read errors.", (unsigned long long)errors); rc = 0; }
            else logmsg("Bad block check passed: all blocks can be read.");
        }
    }
    if (rc && o->sha256 && !is_device) {
        char hex[65];
        uint64_t sz = 0;
        if (sha_file(out_path, hex, &sz)) logmsg("SHA-256 of output: %s", hex);
    }
    goto done;

verify_out:
    if (rc && o->verify && !is_device) {
        Target v;
        if (tgt_open_file_read(&v, out_path)) {
            unsigned char a[65536], b[65536];
            FILE *in = fopen(src_path, "rb");
            uint64_t off = 0, total = t.size;
            int same = 1;
            if (!in) same = 0;
            while (same && off < total) {
                size_t n = total - off > sizeof(a) ? sizeof(a) : (size_t)(total - off);
                if (!tgt_read(&v, off, a, n) || fread(b, 1, n, in) != n || memcmp(a, b, n) != 0) same = 0;
                off += n;
            }
            if (in) fclose(in);
            tgt_close(&v);
            if (same) logmsg("Verify OK: output matches the source image.");
            else { logmsg("Verify found a difference."); rc = 0; }
        }
    }
    if (rc && o->sha256) {
        char hex[65];
        uint64_t sz = 0;
        if (!is_device) {
            if (sha_file(out_path, hex, &sz)) logmsg("SHA-256 of output: %s", hex);
        } else {
            logmsg("SHA-256 works on output files. Save to an image file to get a hash.");
        }
    }
    if (rc) logmsg("Raw image done.");
    goto done;

done:
    tgt_close(&t);
    entry_free(root);
    if (g_iso) { fclose(g_iso); g_iso = 0; }
    g_use_iso = 0;
    return rc;
}

/* ============================ devices ============================ */
typedef struct { char root[8]; char label[64]; char fs[16]; unsigned type; uint64_t total, freeb; } VolInfo;
typedef struct { int index; uint64_t size; } DiskInfo;

static int list_volumes(VolInfo *out, int cap, int include_fixed) {
    char buf[512];
    DWORD n = GetLogicalDriveStringsA(sizeof(buf) - 1, buf);
    int count = 0, i;
    if (n == 0 || n >= sizeof(buf)) return 0;
    for (i = 0; i < (int)n; ) {
        const char *root = buf + i;
        size_t l = strlen(root);
        if (!l) break;
        i += (int)l + 1;
        {
            UINT t = GetDriveTypeA(root);
            if (t != DRIVE_REMOVABLE && !(include_fixed && t == DRIVE_FIXED)) continue;
            if (count >= cap) continue;
            memset(&out[count], 0, sizeof(out[count]));
            strncpy(out[count].root, root, 7);
            out[count].type = t;
            GetVolumeInformationA(root, out[count].label, sizeof(out[count].label), 0, 0, 0, out[count].fs, sizeof(out[count].fs));
            {
                ULARGE_INTEGER fr, tot;
                if (GetDiskFreeSpaceExA(root, &fr, &tot, 0)) {
                    out[count].freeb = fr.QuadPart;
                    out[count].total = tot.QuadPart;
                }
            }
            count++;
        }
    }
    return count;
}
static int list_disks(DiskInfo *out, int cap) {
    int count = 0, i;
    for (i = 0; i < 32 && count < cap; i++) {
        char p[64];
        HANDLE h;
        DISK_GEOMETRY_EX geo;
        DWORD got = 0;
        snprintf(p, sizeof(p), "\\\\.\\PhysicalDrive%d", i);
        h = CreateFileA(p, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0);
        if (h == INVALID_HANDLE_VALUE) continue;
        if (DeviceIoControl(h, IOCTL_DISK_GET_DRIVE_GEOMETRY_EX, 0, 0, &geo, sizeof(geo), &got, 0)) {
            out[count].index = i;
            out[count].size = (uint64_t)geo.DiskSize.QuadPart;
            count++;
        }
        CloseHandle(h);
    }
    return count;
}

/* ============================ copy files to a folder / existing drive ============================ */
static int copy_tree_to_dir(Entry *dir, const char *dest) {
    int i;
    for (i = 0; i < dir->nkids; i++) {
        Entry *k = dir->kids[i];
        char *path = (char *)malloc(strlen(dest) + strlen(k->name) + 4);
        sprintf(path, "%s%s%s", dest, (dest[0] && dest[strlen(dest) - 1] == '\\' || dest[strlen(dest) - 1] == '/') ? "" : "\\", k->name);
        if (k->is_dir) {
            if (!CreateDirectoryA(path, 0)) {
                DWORD e = GetLastError();
                if (e != ERROR_ALREADY_EXISTS) { logmsg("I can not make the folder: %s", path); free(path); return 0; }
            }
            if (!copy_tree_to_dir(k, path)) { free(path); return 0; }
        } else {
            FILE *out = fopen(path, "wb");
            if (!out) { logmsg("I can not write: %s", path); free(path); return 0; }
            if (k->mem) {
                if (k->size && fwrite(k->mem, 1, (size_t)k->size, out) != (size_t)k->size) { fclose(out); logmsg("Write failed: %s", path); free(path); return 0; }
            } else {
                unsigned char *buf = (unsigned char *)malloc(262144);
                uint64_t left = k->size;
                FILE *in = 0;
                if (!buf) { fclose(out); free(path); return 0; }
                if (g_use_iso) {
                    if (_fseeki64(g_iso, (long long)k->iso_lba * 2048, SEEK_SET) != 0) { fclose(out); free(buf); free(path); return 0; }
                } else {
                    in = fopen(k->path, "rb");
                    if (!in) { logmsg("I can not read: %s", k->path ? k->path : k->name); fclose(out); free(buf); free(path); return 0; }
                }
                while (left > 0) {
                    size_t n = left > 262144 ? 262144 : (size_t)left;
                    size_t got = k->mem ? 0 : (g_use_iso ? fread(buf, 1, n, g_iso) : fread(buf, 1, n, in));
                    if (got != n || fwrite(buf, 1, n, out) != n) { logmsg("Copy failed: %s", path); if (in) fclose(in); fclose(out); free(buf); free(path); return 0; }
                    left -= n;
                }
                if (in) fclose(in);
                free(buf);
            }
            fclose(out);
            logmsg("Copied: %s", path);
        }
        free(path);
    }
    return 1;
}
static int copy_source_to_dir(const char *src, int dd, const char *dest) {
    Entry *root = 0;
    int rc = 0;
    if (!dd && is_iso_name(src)) {
        root = scan_iso(src);
        if (!root) { logmsg("I can not read that ISO file: %s", src); return 0; }
    } else if (dd || !is_dir_path(src)) {
        logmsg("Copy mode takes a folder or an ISO file. For a raw image, use DD mode and an output file or disk.");
        return 0;
    } else {
        root = scan_folder(src, "");
        g_use_iso = 0;
    }
    if (is_dir_path(dest)) {
        /* existing folder */
    } else if (strlen(dest) == 2 && dest[1] == ':') {
        ULARGE_INTEGER fr, tot;
        char rootpath[4];
        snprintf(rootpath, sizeof(rootpath), "%s\\", dest);
        if (GetDiskFreeSpaceExA(rootpath, &fr, &tot, 0)) {
            uint64_t need = tree_bytes(root);
            if (need > fr.QuadPart) {
                logmsg("Not enough free space on %s. Need %llu MB, free %llu MB.",
                       dest, (unsigned long long)(need / (1024 * 1024)), (unsigned long long)(fr.QuadPart / (1024 * 1024)));
                entry_free(root);
                if (g_iso) { fclose(g_iso); g_iso = 0; }
                return 0;
            }
        }
    } else {
        CreateDirectoryA(dest, 0);
    }
    report_msg("Copying files...");
    rc = copy_tree_to_dir(root, dest);
    if (rc) logmsg("Copy done. Files are in: %s", dest);
    entry_free(root);
    if (g_iso) { fclose(g_iso); g_iso = 0; }
    g_use_iso = 0;
    return rc;
}

/* ============================ raw image to physical disk ============================ */
static int raw_write_disk(const char *img, int disk_no) {
    FILE *in;
    Target t;
    uint64_t total, dev_sectors = 0, done = 0;
    unsigned char *buf;
    in = fopen(img, "rb");
    if (!in) { logmsg("I can not open the image: %s", img); return 0; }
    _fseeki64(in, 0, SEEK_END);
    total = (uint64_t)_ftelli64(in);
    _fseeki64(in, 0, SEEK_SET);
    if (!tgt_open_disk(&t, disk_no, &dev_sectors)) {
        DWORD e = GetLastError();
        if (e == ERROR_ACCESS_DENIED) logmsg("Windows needs admin to write raw disk sectors.");
        else logmsg("I can not open disk %d (Windows error %lu).", disk_no, (unsigned long)e);
        fclose(in);
        return 0;
    }
    if (total > t.size) { logmsg("The image is bigger than the disk."); fclose(in); tgt_close(&t); return 0; }
    buf = (unsigned char *)malloc(1024 * 1024);
    if (!buf) { fclose(in); tgt_close(&t); return 0; }
    while (done < total) {
        size_t n = total - done > 1024 * 1024 ? 1024 * 1024 : (size_t)(total - done);
        if (fread(buf, 1, n, in) != n || !tgt_write(&t, done, buf, n)) { logmsg("Write failed."); free(buf); fclose(in); tgt_close(&t); return 0; }
        done += n;
        report(total ? (uint64_t)((long double)done / (long double)total * 1000000.0L) : 1000000, 1000000, "Writing raw image...");
    }
    free(buf);
    fclose(in);
    tgt_close(&t);
    logmsg("Raw image written to disk %d.", disk_no);
    return 1;
}

/* ============================ command line ============================ */
static void print_usage(void) {
    printf("RealUSB " USB_VER " - bootable USB and disk image maker (works offline)\n\n");
    printf("No arguments opens the window. Command line:\n\n");
    printf("  RealUSB --list [--all]\n");
    printf("      List removable drives (and fixed drives with --all) and disks.\n\n");
    printf("  RealUSB --build --source <folder|file.iso> --output <file.img>\n");
    printf("          [--scheme mbr|gpt|super] [--target bios|uefi|both]\n");
    printf("          [--label NAME] [--cluster auto|512|1024|2048|4096|8192|16384|32768]\n");
    printf("          [--size MB] [--extra MB] [--quick] [--extended]\n");
    printf("          [--verify] [--badblocks] [--sha256] [--dd]\n");
    printf("      Make a FAT32 image with an MBR, GPT or super floppy layout.\n");
    printf("      --source can be a folder or an ISO file. --dd copies the file as-is.\n");
    printf("      Without admin, write an image file. With admin, add --disk N to\n");
    printf("      write it directly to PhysicalDriveN (this WIPES the whole disk).\n\n");
    printf("  RealUSB --raw --source <file.img> --output <file.img>\n");
    printf("  RealUSB --raw --source <file.img> --disk N\n");
    printf("      Write a disk image byte for byte (DD mode).\n\n");
    printf("  RealUSB --copy --source <folder|file.iso> --drive E:\n");
    printf("  RealUSB --copy --source <folder|file.iso> --dest <folder>\n");
    printf("      Copy the files to an existing drive or folder. No format. No admin.\n\n");
    printf("  RealUSB --gui      Open the window\n");
    printf("  RealUSB --help     Show this help\n\n");
    printf("Tip: works without internet. Raw disk writes need admin on Windows;\n");
    printf("image files and drive-letter copy work without admin.\n");
}
static void list_all(int include_fixed) {
    VolInfo vols[64];
    DiskInfo disks[32];
    int nv = list_volumes(vols, 64, include_fixed);
    int nd = list_disks(disks, 32), i;
    printf("Drives you can copy files to:\n");
    if (!nv) printf("  (none found)\n");
    for (i = 0; i < nv; i++) {
        printf("  %-3s %s  %s  free %.1f GB of %.1f GB  [%s]\n", vols[i].root,
               vols[i].label[0] ? vols[i].label : "(no label)",
               vols[i].fs[0] ? vols[i].fs : "(no file system)",
               (double)vols[i].freeb / 1073741824.0, (double)vols[i].total / 1073741824.0,
               vols[i].type == DRIVE_REMOVABLE ? "removable" : "fixed");
    }
    printf("\nPhysical disks (raw writes need admin and WIPE the disk):\n");
    if (!nd) printf("  (none found)\n");
    for (i = 0; i < nd; i++) {
        printf("  Disk %d  %.1f GB\n", disks[i].index, (double)disks[i].size / 1073741824.0);
    }
}

int main(int argc, char **argv) {
    int i;
    if (argc >= 2 && (_stricmp(argv[1], "--help") == 0 || _stricmp(argv[1], "-h") == 0 || _stricmp(argv[1], "/?") == 0)) {
        print_usage();
        return 0;
    }
    if (argc < 2 || _stricmp(argv[1], "--gui") == 0) {
        extern int gui_main(void);
        return gui_main();
    }
    /* CLI */
    {
        const char *source = 0, *output = 0, *disk = 0, *drive = 0, *dest = 0, *logfile = 0;
        int do_list = 0, include_all = 0, do_build = 0, do_raw = 0, do_copy = 0, ok = 1;
        BuildOpt o;
        memset(&o, 0, sizeof(o));
        strcpy(o.scheme, "mbr");
        strcpy(o.target, "both");
        o.quick = 1;
        for (i = 1; i < argc; i++) {
            const char *a = argv[i];
            if (_stricmp(a, "--list") == 0) do_list = 1;
            else if (_stricmp(a, "--all") == 0) include_all = 1;
            else if (_stricmp(a, "--build") == 0) do_build = 1;
            else if (_stricmp(a, "--raw") == 0) { do_raw = 1; o.dd = 1; }
            else if (_stricmp(a, "--copy") == 0) do_copy = 1;
            else if (_stricmp(a, "--source") == 0 && i + 1 < argc) source = argv[++i];
            else if (_stricmp(a, "--output") == 0 && i + 1 < argc) output = argv[++i];
            else if (_stricmp(a, "--disk") == 0 && i + 1 < argc) disk = argv[++i];
            else if (_stricmp(a, "--drive") == 0 && i + 1 < argc) drive = argv[++i];
            else if (_stricmp(a, "--dest") == 0 && i + 1 < argc) dest = argv[++i];
            else if (_stricmp(a, "--log") == 0 && i + 1 < argc) logfile = argv[++i];
            else if (_stricmp(a, "--scheme") == 0 && i + 1 < argc) strncpy(o.scheme, argv[++i], sizeof(o.scheme) - 1);
            else if (_stricmp(a, "--target") == 0 && i + 1 < argc) strncpy(o.target, argv[++i], sizeof(o.target) - 1);
            else if (_stricmp(a, "--label") == 0 && i + 1 < argc) strncpy(o.label, argv[++i], sizeof(o.label) - 1);
            else if (_stricmp(a, "--cluster") == 0 && i + 1 < argc) {
                const char *v = argv[++i];
                o.cluster = _stricmp(v, "auto") == 0 ? 0 : atoi(v);
            }
            else if (_stricmp(a, "--size") == 0 && i + 1 < argc) o.size_mb = atoi(argv[++i]);
            else if (_stricmp(a, "--extra") == 0 && i + 1 < argc) o.extra_mb = atoi(argv[++i]);
            else if (_stricmp(a, "--quick") == 0) o.quick = 1;
            else if (_stricmp(a, "--full") == 0) o.quick = 0;
            else if (_stricmp(a, "--extended") == 0) o.extended = 1;
            else if (_stricmp(a, "--verify") == 0) o.verify = 1;
            else if (_stricmp(a, "--badblocks") == 0) o.badblocks = 1;
            else if (_stricmp(a, "--sha256") == 0) o.sha256 = 1;
            else if (_stricmp(a, "--dd") == 0) o.dd = 1;
            else { printf("I do not know this option: %s\nUse --help.\n", a); return 1; }
        }
        if (logfile) g_logf = fopen(logfile, "a");
        o.scheme_id = parse_scheme(o.scheme);
        o.target_id = parse_target(o.target);
        if (do_list) { list_all(include_all); if (g_logf) fclose(g_logf); return 0; }
        if (do_copy) {
            const char *d = drive ? drive : dest;
            if (!source || !d) { printf("Use --copy --source <folder|iso> --drive E: (or --dest folder)\n"); return 1; }
            ok = copy_source_to_dir(source, o.dd, d);
            if (g_logf) fclose(g_logf);
            return ok ? 0 : 1;
        }
        if (do_build || do_raw) {
            if (!source) { printf("Which source? Use --source <file or folder>\n"); return 1; }
            if (!output && !disk) { printf("Where should it go? Use --output <file.img> (no admin) or --disk N (admin).\n"); return 1; }
            if (disk && !output) {
                int dn = atoi(disk);
                if (do_raw) {
                    ok = raw_write_disk(source, dn);
                } else {
                    if (!is_admin()) {
                        logmsg("Windows blocks raw disk writes without admin. Run RealUSB as admin, or use --output <file.img>.");
                        ok = 0;
                    } else ok = build_image(&o, dn, 1, source, 0, 0);
                }
            } else {
                int rawdummy = 0;
                (void)rawdummy;
                ok = build_image(&o, -1, 0, source, output, 0);
                if (ok && o.sha256 && !o.dd) {
                    /* build_image already logged the output hash */
                }
            }
            if (g_logf) fclose(g_logf);
            return ok ? 0 : 1;
        }
        printf("Nothing to do. Use --help.\n");
    }
    return 1;
}

/* ============================ window ============================ */
enum {
    ID_DEVICE = 100, ID_REFRESH, ID_HARDDRIVES, ID_SOURCE, ID_BROWSE_SRC, ID_DD,
    ID_SCHEME, ID_TARGET, ID_FS, ID_CLUSTER, ID_LABEL, ID_EXTRA,
    ID_QUICK, ID_EXTENDED, ID_BADBLOCKS, ID_VERIFY, ID_OUTPUT, ID_BROWSE_OUT,
    ID_START, ID_EXIT, ID_SAVELOG, ID_PROGRESS, ID_STATUS, ID_LOG, ID_NOTE
};
static HWND g_ctl[256];
static VolInfo g_gui_vols[64];
static DiskInfo g_gui_disks[32];
static int g_gui_nvols = 0, g_gui_ndisks = 0;

static void set_font(HWND h) {
    SendMessageA(h, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
}
static HWND mk(const char *cls, const char *text, DWORD style, int x, int y, int w, int h, int id, HWND parent) {
    HWND c = CreateWindowA(cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h, parent, (HMENU)(INT_PTR)id, GetModuleHandleA(0), 0);
    set_font(c);
    return c;
}
static void gui_refresh_devices(void) {
    int include_fixed = (int)SendMessageA(g_ctl[ID_HARDDRIVES], BM_GETCHECK, 0, 0) == BST_CHECKED;
    SB b;
    int i, sel = 0;
    g_gui_nvols = list_volumes(g_gui_vols, 64, include_fixed);
    g_gui_ndisks = list_disks(g_gui_disks, 32);
    SendMessageA(g_ctl[ID_DEVICE], CB_RESETCONTENT, 0, 0);
    SendMessageA(g_ctl[ID_DEVICE], CB_ADDSTRING, 0, (LPARAM)"(Image file - use Output below)");
    SendMessageA(g_ctl[ID_DEVICE], CB_SETITEMDATA, 0, 0);
    for (i = 0; i < g_gui_nvols; i++) {
        sb_init(&b);
        sb_add(&b, g_gui_vols[i].root);
        sb_add(&b, "  ");
        if (g_gui_vols[i].label[0]) sb_add(&b, g_gui_vols[i].label);
        sb_add(&b, "  [");
        sb_add(&b, g_gui_vols[i].fs[0] ? g_gui_vols[i].fs : "no FS");
        sb_add(&b, "]  ");
        {
            char num[64];
            snprintf(num, sizeof(num), "%.1f GB free of %.1f GB  [%s]", (double)g_gui_vols[i].freeb / 1073741824.0,
                     (double)g_gui_vols[i].total / 1073741824.0,
                     g_gui_vols[i].type == DRIVE_REMOVABLE ? "removable" : "fixed");
            sb_add(&b, num);
        }
        {
            int idx = (int)SendMessageA(g_ctl[ID_DEVICE], CB_ADDSTRING, 0, (LPARAM)b.s);
            SendMessageA(g_ctl[ID_DEVICE], CB_SETITEMDATA, idx, 1 + i);
        }
        free(b.s);
        sel++;
    }
    for (i = 0; i < g_gui_ndisks; i++) {
        char line[160];
        snprintf(line, sizeof(line), "Disk %d  %.1f GB  (raw write%s)", g_gui_disks[i].index,
                 (double)g_gui_disks[i].size / 1073741824.0, is_admin() ? " - WIPES DISK" : " needs admin");
        {
            int idx = (int)SendMessageA(g_ctl[ID_DEVICE], CB_ADDSTRING, 0, (LPARAM)line);
            SendMessageA(g_ctl[ID_DEVICE], CB_SETITEMDATA, idx, 1000 + i);
        }
    }
    SendMessageA(g_ctl[ID_DEVICE], CB_SETCURSEL, 0, 0);
    (void)sel;
}
static void gui_device_changed(void) {
    int sel = (int)SendMessageA(g_ctl[ID_DEVICE], CB_GETCURSEL, 0, 0);
    int data = sel >= 0 ? (int)SendMessageA(g_ctl[ID_DEVICE], CB_GETITEMDATA, sel, 0) : 0;
    if (data == 0) SetWindowTextA(g_ctl[ID_NOTE], "Image file mode: no admin needed. Makes a .img with MBR or GPT.");
    else if (data >= 1000) {
        if (is_admin()) SetWindowTextA(g_ctl[ID_NOTE], "Raw disk write: WIPES the whole disk. Press START and confirm.");
        else SetWindowTextA(g_ctl[ID_NOTE], "Raw disk write needs admin. Pick a drive letter to copy files (no format), or Image file.");
    } else {
        SetWindowTextA(g_ctl[ID_NOTE], "Drive copy mode: copies files to the drive. No format, no admin. Existing files stay.");
    }
}
static const char *combo_text(HWND h) {
    int sel = (int)SendMessageA(h, CB_GETCURSEL, 0, 0);
    static char buf[64];
    if (sel < 0) { buf[0] = 0; return buf; }
    SendMessageA(h, CB_GETLBTEXT, sel, (LPARAM)buf);
    return buf;
}
static void gui_get_text(HWND h, char *out, int cap) {
    GetWindowTextA(h, out, cap);
}
static void browse_file(HWND owner, int save, char *path, int cap) {
    OPENFILENAMEA ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = "Disk images (*.iso;*.img;*.bin)\0*.iso;*.img;*.img;*.bin\0All files (*.*)\0*.*\0\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = cap;
    ofn.Flags = OFN_HIDEREADONLY | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    if (save) { if (!GetSaveFileNameA(&ofn)) path[0] = 0; }
    else { if (!GetOpenFileNameA(&ofn)) path[0] = 0; }
}
static void gui_progress(uint64_t done, uint64_t total, const char *msg) {
    if (msg && g_status) SetWindowTextA(g_status, msg);
    if (g_prog) {
        if (total > 0) SendMessageA(g_prog, PBM_SETPOS, (WPARAM)(done * 1000 / total), 0);
        else SendMessageA(g_prog, PBM_SETPOS, 0, 0);
    }
    UpdateWindow(g_hwnd);
}
static void gui_start(void) {
    char src[1024], out[1024], label[64], num[64];
    BuildOpt o;
    int sel, data, ok = 0;
    if (g_busy) return;
    memset(&o, 0, sizeof(o));
    src[0] = 0; out[0] = 0; label[0] = 0;
    gui_get_text(g_ctl[ID_SOURCE], src, sizeof(src));
    gui_get_text(g_ctl[ID_OUTPUT], out, sizeof(out));
    gui_get_text(g_ctl[ID_LABEL], label, sizeof(label));
    gui_get_text(g_ctl[ID_EXTRA], num, sizeof(num));
    o.extra_mb = atoi(num);
    o.label[0] = 0;
    strncpy(o.label, label, sizeof(o.label) - 1);
    strncpy(o.scheme, combo_text(g_ctl[ID_SCHEME]), sizeof(o.scheme) - 1);
    strncpy(o.target, combo_text(g_ctl[ID_TARGET]), sizeof(o.target) - 1);
    o.scheme_id = parse_scheme(o.scheme);
    o.target_id = parse_target(o.target);
    {
        const char *c = combo_text(g_ctl[ID_CLUSTER]);
        o.cluster = _stricmp(c, "Auto") == 0 ? 0 : atoi(c);
    }
    o.quick = (int)SendMessageA(g_ctl[ID_QUICK], BM_GETCHECK, 0, 0) == BST_CHECKED;
    o.extended = (int)SendMessageA(g_ctl[ID_EXTENDED], BM_GETCHECK, 0, 0) == BST_CHECKED;
    o.badblocks = (int)SendMessageA(g_ctl[ID_BADBLOCKS], BM_GETCHECK, 0, 0) == BST_CHECKED;
    o.verify = (int)SendMessageA(g_ctl[ID_VERIFY], BM_GETCHECK, 0, 0) == BST_CHECKED;
    o.dd = (int)SendMessageA(g_ctl[ID_DD], BM_GETCHECK, 0, 0) == BST_CHECKED;
    o.sha256 = 0;
    if (!src[0] || GetFileAttributesA(src) == INVALID_FILE_ATTRIBUTES) {
        MessageBoxA(g_hwnd, "Pick a source folder or file first.", "RealUSB", MB_ICONINFORMATION);
        return;
    }
    sel = (int)SendMessageA(g_ctl[ID_DEVICE], CB_GETCURSEL, 0, 0);
    data = sel >= 0 ? (int)SendMessageA(g_ctl[ID_DEVICE], CB_GETITEMDATA, sel, 0) : 0;
    if (data != 0 && data < 1000) {
        /* copy files to a drive letter (no admin, no format) */
        char root[8];
        if (o.dd) { MessageBoxA(g_hwnd, "DD mode writes a raw image. Pick an image file or disk, not a drive letter.", "RealUSB", MB_ICONINFORMATION); return; }
        strncpy(root, g_gui_vols[data - 1].root, 7);
        if (MessageBoxA(g_hwnd, "Copy the files to this drive now?\n\nFiles with the same name will be replaced. The drive is not formatted; other files stay.", "RealUSB", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
        g_busy = 1; EnableWindow(g_ctl[ID_START], FALSE);
        g_progress = gui_progress;
        SetWindowTextA(g_ctl[ID_LOG], "");
        logmsg("RealUSB " USB_VER " - copying to %s", root);
        ok = copy_source_to_dir(src, 0, root);
        g_progress = 0;
        g_busy = 0; EnableWindow(g_ctl[ID_START], TRUE);
        SendMessageA(g_prog, PBM_SETPOS, ok ? 1000 : 0, 0);
        SetWindowTextA(g_ctl[ID_STATUS], ok ? "Copy done." : "Copy failed. Read the log.");
        return;
    }
    if (data >= 1000) {
        int di = data - 1000;
        int dn;
        if (!is_admin()) {
            MessageBoxA(g_hwnd, "Windows blocks raw disk writes without admin.\n\nNo admin needed options:\n- Pick a drive letter to copy the files (no format).\n- Pick Image file and write a .img file.\n\nTo wipe and format a USB disk, start RealUSB as admin.", "RealUSB", MB_ICONINFORMATION);
            return;
        }
        if (MessageBoxA(g_hwnd, "WARNING: this will erase ALL data on the selected disk.\n\nContinue?", "RealUSB", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
        dn = g_gui_disks[di].index;
        g_busy = 1; EnableWindow(g_ctl[ID_START], FALSE);
        g_progress = gui_progress;
        SetWindowTextA(g_ctl[ID_LOG], "");
        logmsg("RealUSB " USB_VER " - writing to disk %d", dn);
        ok = build_image(&o, dn, 1, src, 0, 0);
        g_progress = 0;
        g_busy = 0; EnableWindow(g_ctl[ID_START], TRUE);
        SendMessageA(g_prog, PBM_SETPOS, ok ? 1000 : 0, 0);
        SetWindowTextA(g_ctl[ID_STATUS], ok ? "Done." : "Failed. Read the log.");
        return;
    }
    /* image file */
    if (!out[0]) {
        MessageBoxA(g_hwnd, "Type or pick an output image file name (for example myusb.img).", "RealUSB", MB_ICONINFORMATION);
        return;
    }
    g_busy = 1; EnableWindow(g_ctl[ID_START], FALSE);
    g_progress = gui_progress;
    SetWindowTextA(g_ctl[ID_LOG], "");
    logmsg("RealUSB " USB_VER " - making image: %s", out);
    logmsg("Source: %s", src);
    ok = build_image(&o, -1, 0, src, out, 0);
    if (ok) {
        char hex[65];
        uint64_t sz = 0;
        if (sha_file(out, hex, &sz)) logmsg("SHA-256: %s", hex);
    }
    g_progress = 0;
    g_busy = 0; EnableWindow(g_ctl[ID_START], TRUE);
    SendMessageA(g_prog, PBM_SETPOS, ok ? 1000 : 0, 0);
    SetWindowTextA(g_ctl[ID_STATUS], ok ? "Image ready." : "Failed. Read the log.");
    if (!ok) MessageBoxA(g_hwnd, "The image was not made. Read the log for the reason.", "RealUSB", MB_ICONWARNING);
}
static LRESULT CALLBACK gui_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CLOSE:
        if (g_busy) return 0;
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_COMMAND: {
        int id = LOWORD(w), code = HIWORD(w);
        if (id == ID_DEVICE && code == CBN_SELCHANGE) { gui_device_changed(); return 0; }
        if (id == ID_REFRESH || id == ID_HARDDRIVES) { gui_refresh_devices(); gui_device_changed(); return 0; }
        if (id == ID_BROWSE_SRC) {
            char path[MAX_PATH] = "";
            browse_file(h, 0, path, MAX_PATH);
            if (path[0]) SetWindowTextA(g_ctl[ID_SOURCE], path);
            return 0;
        }
        if (id == ID_BROWSE_OUT) {
            char path[MAX_PATH] = "myusb.img";
            browse_file(h, 1, path, MAX_PATH);
            if (path[0]) {
                if (!strstr(path, ".")) strncat(path, ".img", MAX_PATH - strlen(path) - 1);
                SetWindowTextA(g_ctl[ID_OUTPUT], path);
            }
            return 0;
        }
        if (id == ID_START) { gui_start(); return 0; }
        if (id == ID_EXIT) { if (!g_busy) DestroyWindow(h); return 0; }
        if (id == ID_SAVELOG) {
            char path[MAX_PATH] = "realusb-log.txt";
            OPENFILENAMEA ofn;
            ZeroMemory(&ofn, sizeof(ofn));
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = h;
            ofn.lpstrFilter = "Text files\0*.txt\0All files\0*.*\0\0";
            ofn.lpstrFile = path;
            ofn.nMaxFile = MAX_PATH;
            ofn.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;
            if (GetSaveFileNameA(&ofn)) {
                int n = GetWindowTextLengthA(g_ctl[ID_LOG]);
                char *buf = (char *)malloc((size_t)n + 1);
                if (buf) {
                    FILE *f;
                    GetWindowTextA(g_ctl[ID_LOG], buf, n + 1);
                    f = fopen(path, "wb");
                    if (f) { fwrite(buf, 1, strlen(buf), f); fclose(f); }
                    free(buf);
                }
            }
            return 0;
        }
        return 0;
    }
    }
    return DefWindowProcA(h, m, w, l);
}
int gui_main(void) {
    WNDCLASSA wc;
    MSG msg;
    HWND h;
    int y;
    INITCOMMONCONTROLSEX icc;
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_PROGRESS_CLASS | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);
    ZeroMemory(&wc, sizeof(wc));
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = gui_proc;
    wc.hInstance = GetModuleHandleA(0);
    wc.hCursor = LoadCursorA(0, (LPCSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "RealUSBWindow";
    if (!RegisterClassA(&wc)) return 1;
    h = CreateWindowA("RealUSBWindow", "RealUSB " USB_VER " - bootable USB and disk image maker (offline)", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                      CW_USEDEFAULT, CW_USEDEFAULT, 860, 740, 0, 0, GetModuleHandleA(0), 0);
    if (!h) return 1;
    g_hwnd = h;
    g_ctl[ID_STATUS] = mk("STATIC", "", 0, 380, 422, 450, 20, ID_STATUS, h);
    g_status = g_ctl[ID_STATUS];
    g_ctl[ID_LOG] = mk("EDIT", "", WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_TABSTOP, 12, 450, 820, 240, ID_LOG, h);
    g_logctl = g_ctl[ID_LOG];
    mk("STATIC", "Device (target):", 0, 12, 10, 200, 18, 0, h);
    g_ctl[ID_DEVICE] = mk("COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 12, 30, 740, 220, ID_DEVICE, h);
    g_ctl[ID_REFRESH] = mk("BUTTON", "Refresh", BS_PUSHBUTTON | WS_TABSTOP, 760, 30, 72, 24, ID_REFRESH, h);
    g_ctl[ID_HARDDRIVES] = mk("BUTTON", "Show fixed drives", BS_AUTOCHECKBOX | WS_TABSTOP, 660, 58, 170, 22, ID_HARDDRIVES, h);
    mk("STATIC", "Boot selection (folder, .iso file, or raw image):", 0, 12, 62, 360, 18, 0, h);
    g_ctl[ID_SOURCE] = mk("EDIT", "", WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, 12, 82, 740, 24, ID_SOURCE, h);
    g_ctl[ID_BROWSE_SRC] = mk("BUTTON", "Browse...", BS_PUSHBUTTON | WS_TABSTOP, 760, 82, 72, 24, ID_BROWSE_SRC, h);
    g_ctl[ID_DD] = mk("BUTTON", "DD raw image copy (write the image as-is)", BS_AUTOCHECKBOX | WS_TABSTOP, 12, 112, 360, 22, ID_DD, h);
    g_ctl[ID_NOTE] = mk("STATIC", "", 0, 380, 112, 452, 20, ID_NOTE, h);
    /* group box */
    mk("BUTTON", "Format options", BS_GROUPBOX, 8, 140, 828, 174, 0, h);
    mk("STATIC", "Partition scheme", 0, 22, 162, 150, 18, 0, h);
    g_ctl[ID_SCHEME] = mk("COMBOBOX", "", CBS_DROPDOWNLIST | WS_TABSTOP, 22, 182, 170, 120, ID_SCHEME, h);
    SendMessageA(g_ctl[ID_SCHEME], CB_ADDSTRING, 0, (LPARAM)"MBR");
    SendMessageA(g_ctl[ID_SCHEME], CB_ADDSTRING, 0, (LPARAM)"GPT");
    SendMessageA(g_ctl[ID_SCHEME], CB_ADDSTRING, 0, (LPARAM)"Super floppy");
    SendMessageA(g_ctl[ID_SCHEME], CB_SETCURSEL, 0, 0);
    mk("STATIC", "Target system", 0, 212, 162, 170, 18, 0, h);
    g_ctl[ID_TARGET] = mk("COMBOBOX", "", CBS_DROPDOWNLIST | WS_TABSTOP, 212, 182, 180, 120, ID_TARGET, h);
    SendMessageA(g_ctl[ID_TARGET], CB_ADDSTRING, 0, (LPARAM)"BIOS (or UEFI-CSM)");
    SendMessageA(g_ctl[ID_TARGET], CB_ADDSTRING, 0, (LPARAM)"UEFI (non-CSM)");
    SendMessageA(g_ctl[ID_TARGET], CB_ADDSTRING, 0, (LPARAM)"BIOS or UEFI");
    SendMessageA(g_ctl[ID_TARGET], CB_SETCURSEL, 2, 0);
    mk("STATIC", "File system", 0, 412, 162, 100, 18, 0, h);
    g_ctl[ID_FS] = mk("COMBOBOX", "", CBS_DROPDOWNLIST | WS_TABSTOP, 412, 182, 130, 80, ID_FS, h);
    SendMessageA(g_ctl[ID_FS], CB_ADDSTRING, 0, (LPARAM)"FAT32");
    SendMessageA(g_ctl[ID_FS], CB_SETCURSEL, 0, 0);
    mk("STATIC", "Cluster size", 0, 562, 162, 100, 18, 0, h);
    g_ctl[ID_CLUSTER] = mk("COMBOBOX", "", CBS_DROPDOWNLIST | WS_TABSTOP, 562, 182, 110, 200, ID_CLUSTER, h);
    {
        const char *cs[] = { "Auto", "512", "1024", "2048", "4096", "8192", "16384", "32768" };
        int i;
        for (i = 0; i < 8; i++) SendMessageA(g_ctl[ID_CLUSTER], CB_ADDSTRING, 0, (LPARAM)cs[i]);
        SendMessageA(g_ctl[ID_CLUSTER], CB_SETCURSEL, 0, 0);
    }
    mk("STATIC", "Volume label", 0, 692, 162, 130, 18, 0, h);
    g_ctl[ID_LABEL] = mk("EDIT", "REALUSB", WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, 692, 182, 130, 24, ID_LABEL, h);
    mk("STATIC", "Extra data partition (MB)", 0, 22, 216, 190, 18, 0, h);
    g_ctl[ID_EXTRA] = mk("EDIT", "0", WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, 22, 236, 100, 24, ID_EXTRA, h);
    mk("STATIC", "0 = none. Makes a second FAT32 drive called DATA.", 0, 130, 240, 310, 18, 0, h);
    g_ctl[ID_QUICK] = mk("BUTTON", "Quick format", BS_AUTOCHECKBOX | WS_TABSTOP, 460, 230, 130, 22, ID_QUICK, h);
    SendMessageA(g_ctl[ID_QUICK], BM_SETCHECK, BST_CHECKED, 0);
    g_ctl[ID_EXTENDED] = mk("BUTTON", "Extended label and icon files", BS_AUTOCHECKBOX | WS_TABSTOP, 600, 230, 220, 22, ID_EXTENDED, h);
    g_ctl[ID_BADBLOCKS] = mk("BUTTON", "Check for bad blocks", BS_AUTOCHECKBOX | WS_TABSTOP, 460, 258, 160, 22, ID_BADBLOCKS, h);
    g_ctl[ID_VERIFY] = mk("BUTTON", "Verify after write", BS_AUTOCHECKBOX | WS_TABSTOP, 630, 258, 170, 22, ID_VERIFY, h);
    mk("STATIC", "Output image file (when Device is Image file):", 0, 12, 326, 400, 18, 0, h);
    g_ctl[ID_OUTPUT] = mk("EDIT", "myusb.img", WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, 12, 346, 740, 24, ID_OUTPUT, h);
    g_ctl[ID_BROWSE_OUT] = mk("BUTTON", "Browse...", BS_PUSHBUTTON | WS_TABSTOP, 760, 346, 72, 24, ID_BROWSE_OUT, h);
    g_ctl[ID_START] = mk("BUTTON", "START", BS_DEFPUSHBUTTON | WS_TABSTOP, 12, 386, 130, 36, ID_START, h);
    g_ctl[ID_SAVELOG] = mk("BUTTON", "Save log", BS_PUSHBUTTON | WS_TABSTOP, 154, 390, 90, 28, ID_SAVELOG, h);
    g_ctl[ID_EXIT] = mk("BUTTON", "Exit", BS_PUSHBUTTON | WS_TABSTOP, 254, 390, 70, 28, ID_EXIT, h);
    g_ctl[ID_PROGRESS] = mk("msctls_progress32", "", WS_BORDER, 360, 392, 470, 22, ID_PROGRESS, h);
    SendMessageA(g_ctl[ID_PROGRESS], PBM_SETRANGE, 0, MAKELPARAM(0, 1000));
    gui_refresh_devices();
    gui_device_changed();
    SetWindowTextA(g_ctl[ID_LOG], "RealUSB " USB_VER " - offline bootable USB and image maker.\r\n"
        "No admin needed: choose '(Image file...)' to make an MBR/GPT image, or choose a drive letter to copy files.\r\n"
        "Raw disk writes need admin. Existing files on a drive letter are kept (no format).\r\n\r\n");
    y = 0; (void)y;
    ShowWindow(h, SW_SHOW);
    UpdateWindow(h);
    while (GetMessageA(&msg, 0, 0, 0)) {
        if (!IsDialogMessageA(h, &msg)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
    }
    return 0;
}
