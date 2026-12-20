/* Tiny memory shim so the RealScript engine can run inside a WebAssembly
   sandbox (the Android app). The heap is a simple bump allocator. */
typedef __SIZE_TYPE__ size_t;

static unsigned char rs_heap[16u * 1024u * 1024u];
static size_t rs_hp = 0;
typedef struct { size_t n; } Hdr;

void *malloc(size_t n) {
    size_t total;
    Hdr *h;
    if (n > 0x3ffffff0u) return 0;
    total = (n + sizeof(Hdr) + 15u) & ~(size_t)15u;
    if (rs_hp + total > sizeof(rs_heap)) return 0;
    h = (Hdr *)(rs_heap + rs_hp);
    h->n = n;
    rs_hp += total;
    return (void *)(h + 1);
}
void free(void *p) { (void)p; }
void *realloc(void *p, size_t n) {
    void *q = malloc(n);
    if (p && q) {
        size_t old = ((Hdr *)p - 1)->n, m = old < n ? old : n, i;
        unsigned char *a = (unsigned char *)p, *b = (unsigned char *)q;
        for (i = 0; i < m; i++) b[i] = a[i];
    }
    return q;
}
void *memcpy(void *d, const void *s, size_t n) {
    unsigned char *a = (unsigned char *)d;
    const unsigned char *b = (const unsigned char *)s;
    size_t i;
    for (i = 0; i < n; i++) a[i] = b[i];
    return d;
}
void *memset(void *d, int c, size_t n) {
    unsigned char *a = (unsigned char *)d;
    size_t i;
    for (i = 0; i < n; i++) a[i] = (unsigned char)c;
    return d;
}
int memcmp(const void *x, const void *y, size_t n) {
    const unsigned char *a = (const unsigned char *)x, *b = (const unsigned char *)y;
    size_t i;
    for (i = 0; i < n; i++) if (a[i] != b[i]) return (int)a[i] - (int)b[i];
    return 0;
}
