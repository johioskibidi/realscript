/* RealScript app compiler (included by realscript.c, native builds only).

   'realscript compile file.rs' makes, offline and with no extra tools:
     <base>.exe            Windows app  (GUI stub + page)
     <base>_Setup.exe      Windows installer for that app
     <base>-linux.tar.gz   Linux app (engine + page) with install.sh
     <base>.apk            Android app (small WebView app with the page)
   All parts (stub, Linux engine, APK template, signing key) are shipped in
   the 'compiler' folder next to the RealScript program. */

#include "apkkey.h"

/* ---------------- small helpers ---------------- */
static void put32(unsigned char *p, unsigned v) {
    p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24);
}
static unsigned get32(const unsigned char *p) {
    return (unsigned)p[0] | ((unsigned)p[1] << 8) | ((unsigned)p[2] << 16) | ((unsigned)p[3] << 24);
}
static unsigned get16(const unsigned char *p) {
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}
static unsigned char *read_bin(const char *path, size_t *out_n) {
    FILE *f = fopen(path, "rb");
    long n;
    unsigned char *b;
    if (!f) return 0;
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return 0; }
    b = (unsigned char *)malloc((size_t)n + 1);
    if (!b) { fclose(f); return 0; }
    if (n && fread(b, 1, (size_t)n, f) != (size_t)n) { free(b); fclose(f); return 0; }
    fclose(f);
    *out_n = (size_t)n;
    return b;
}
static int write_bin(const char *path, const unsigned char *d, size_t n) {
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    if (n && fwrite(d, 1, n, f) != n) { fclose(f); return 0; }
    fclose(f);
    return 1;
}

/* ---------------- "RSAPP1" payload (stub reads this) ----------------
   [8 "RSAPP1\0\0"][kind 1][namelen 1][htmllen 4][w 2][h 2][name][html]
   then [paylen 4][paylen 4]["RSAPP1\0\0" 8] at the very end. */
static const char RS_MAGIC[8] = { 'R', 'S', 'A', 'P', 'P', '1', 0, 0 };

static unsigned char *make_payload(char kind, const char *name, const char *html, int w, int h, size_t *out_n) {
    size_t nl = slen(name), hl = slen(html), paylen = 18 + nl + hl, o;
    unsigned char *b = (unsigned char *)malloc(paylen + 16);
    memcpy(b, RS_MAGIC, 8);
    b[8] = (unsigned char)kind; b[9] = (unsigned char)nl;
    put32(b + 10, (unsigned)hl);
    b[14] = (unsigned char)(w & 255); b[15] = (unsigned char)((w >> 8) & 255);
    b[16] = (unsigned char)(h & 255); b[17] = (unsigned char)((h >> 8) & 255);
    for (o = 0; o < nl; o++) b[18 + o] = (unsigned char)name[o];
    for (o = 0; o < hl; o++) b[18 + nl + o] = (unsigned char)html[o];
    put32(b + paylen, (unsigned)paylen); put32(b + paylen + 4, (unsigned)paylen);
    memcpy(b + paylen + 8, RS_MAGIC, 8);
    *out_n = paylen + 16;
    return b;
}

/* Run the page inside an app window on Linux (the payload-carrying program). */
static int self_payload(const char *argv0) {
    size_t n = 0;
    unsigned char *buf = read_bin(argv0, &n);
    unsigned paylen, nl, hl, o;
    unsigned char *start;
    char name[64];
    if (!buf) return 0;
    if (n < 64 || memcmp(buf + n - 8, RS_MAGIC, 8) != 0) { free(buf); return 0; }
    paylen = get32(buf + n - 16);
    if (paylen != get32(buf + n - 12) || (size_t)paylen + 16 > n) { free(buf); return 0; }
    start = buf + n - 16 - paylen;
    if (memcmp(start, RS_MAGIC, 8) != 0) { free(buf); return 0; }
    if (start[8] != 'A') { free(buf); return 0; }
    nl = start[9]; hl = get32(start + 10); o = 18;
    if (nl >= sizeof(name) || o + nl + hl > paylen) { free(buf); return 0; }
    memcpy(name, start + o, nl); name[nl] = 0;
    {
#ifdef _WIN32
        char dir[MAX_PATH], file[MAX_PATH], url[MAX_PATH * 3], args[MAX_PATH * 4];
        const char *tmp = getenv("TEMP");
        SB cmd; HINSTANCE r;
        if (!tmp) tmp = ".";
        sb_init(&cmd); sb_add(&cmd, tmp); sb_add(&cmd, "\\RealScriptApps"); CreateDirectoryA(cmd.s, 0);
        sb_add(&cmd, "\\"); sb_add(&cmd, name); CreateDirectoryA(cmd.s, 0);
        sb_add(&cmd, "\\index.html");
        if (!write_bin(cmd.s, start + o + nl, hl)) { emit("I could not save the page.\n"); free(buf); return 1; }
        strncpy(file, cmd.s, sizeof(file) - 1); file[sizeof(file) - 1] = 0;
        { size_t i, k = 0; const char *pre = "file:///";
          for (i = 0; pre[i]; i++) url[k++] = pre[i];
          for (i = 0; file[i] && k + 4 < sizeof(url); i++) { unsigned char c = (unsigned char)file[i]; if (c == '\\') url[k++] = '/'; else if (c == ' ') { url[k++] = '%'; url[k++] = '2'; url[k++] = '0'; } else url[k++] = (char)c; }
          url[k] = 0; }
        { char a[512]; num_to_buf((double)(start[14] | (start[15] << 8)), a);
          sb_init(&cmd); sb_add(&cmd, "--app=\""); sb_add(&cmd, url); sb_add(&cmd, "\" --window-size="); sb_add(&cmd, a);
          num_to_buf((double)(start[16] | (start[17] << 8)), a); sb_add(&cmd, ","); sb_add(&cmd, a); }
        r = ShellExecuteA(0, "open", "msedge.exe", cmd.s, 0, SW_SHOWNORMAL);
        if ((INT_PTR)r <= 32) r = ShellExecuteA(0, "open", "chrome.exe", cmd.s, 0, SW_SHOWNORMAL);
        if ((INT_PTR)r <= 32) ShellExecuteA(0, "open", file, 0, 0, SW_SHOWNORMAL);
#else
        char dir[1024], file[1200], url[2400];
        const char *home = getenv("HOME");
        SB cmd, u;
        if (!home) home = "/tmp";
        sb_init(&cmd); sb_add(&cmd, home); sb_add(&cmd, "/.cache/realscript"); make_dirs_for(cmd.s);
        sb_add(&cmd, "/"); sb_add(&cmd, name); make_dirs_for(cmd.s);
        sb_add(&cmd, "/index.html");
        if (!write_bin(cmd.s, start + o + nl, hl)) { emit("I could not save the page.\n"); free(buf); return 1; }
        strncpy(file, cmd.s, sizeof(file) - 1); file[sizeof(file) - 1] = 0;
        sb_init(&u); sb_add(&u, "file://"); sb_add(&u, file);
        {
            char wa[32], ha[32];
            num_to_buf((double)(start[14] | (start[15] << 8)), wa);
            num_to_buf((double)(start[16] | (start[17] << 8)), ha);
            sb_init(&cmd);
            sb_add(&cmd, "{ (chromium --app=\""); sb_add(&cmd, u.s); sb_add(&cmd, "\" --window-size="); sb_add(&cmd, wa); sb_add(&cmd, ","); sb_add(&cmd, ha);
            sb_add(&cmd, " || chromium-browser --app=\""); sb_add(&cmd, u.s); sb_add(&cmd, "\" --window-size="); sb_add(&cmd, wa); sb_add(&cmd, ","); sb_add(&cmd, ha);
            sb_add(&cmd, " || google-chrome --app=\""); sb_add(&cmd, u.s); sb_add(&cmd, "\" --window-size="); sb_add(&cmd, wa); sb_add(&cmd, ","); sb_add(&cmd, ha);
            sb_add(&cmd, " || microsoft-edge --app=\""); sb_add(&cmd, u.s); sb_add(&cmd, "\" --window-size="); sb_add(&cmd, wa); sb_add(&cmd, ","); sb_add(&cmd, ha);
            sb_add(&cmd, " || xdg-open \""); sb_add(&cmd, file); sb_add(&cmd, "\" ) >/dev/null 2>&1 &");
        }
        if (getenv("REALSCRIPT_NO_OPEN") == 0) { if (system(cmd.s) != 0) { } }
#endif
    }
    free(buf);
    return 1;
}

/* ---------------- base64 ---------------- */
static void b64_add(SB *b, const unsigned char *d, size_t n) {
    static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t i;
    for (i = 0; i + 2 < n; i += 3) {
        unsigned v = ((unsigned)d[i] << 16) | ((unsigned)d[i + 1] << 8) | d[i + 2];
        sb_ch(b, T[(v >> 18) & 63]); sb_ch(b, T[(v >> 12) & 63]); sb_ch(b, T[(v >> 6) & 63]); sb_ch(b, T[v & 63]);
    }
    if (i < n) {
        unsigned v = (unsigned)d[i] << 16;
        sb_ch(b, T[(v >> 18) & 63]);
        if (i + 1 < n) { v |= (unsigned)d[i + 1] << 8; sb_ch(b, T[(v >> 12) & 63]); sb_ch(b, T[(v >> 6) & 63]); }
        else { sb_ch(b, T[(v >> 12) & 63]); sb_ch(b, '='); }
        sb_ch(b, '=');
    }
}

/* ---------------- SHA-256 ---------------- */
typedef struct { unsigned int h[8]; unsigned char buf[64]; size_t n; unsigned long long len; } Sha;
static unsigned int rr(unsigned int x, int n) { return (x >> n) | (x << (32 - n)); }
static void sha_block(Sha *s, const unsigned char *p) {
    static const unsigned int K[64] = {
        0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
        0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
        0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
        0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
        0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
        0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
        0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
        0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u };
    unsigned int w[64], a, b, c, d, e, f, g, h, t1, t2;
    int i;
    for (i = 0; i < 16; i++) w[i] = ((unsigned)p[i * 4] << 24) | ((unsigned)p[i * 4 + 1] << 16) | ((unsigned)p[i * 4 + 2] << 8) | p[i * 4 + 3];
    for (i = 16; i < 64; i++) w[i] = w[i - 16] + (rr(w[i - 15], 7) ^ rr(w[i - 15], 18) ^ (w[i - 15] >> 3)) + w[i - 7] + (rr(w[i - 2], 17) ^ rr(w[i - 2], 19) ^ (w[i - 2] >> 10));
    a = s->h[0]; b = s->h[1]; c = s->h[2]; d = s->h[3]; e = s->h[4]; f = s->h[5]; g = s->h[6]; h = s->h[7];
    for (i = 0; i < 64; i++) {
        t1 = h + (rr(e, 6) ^ rr(e, 11) ^ rr(e, 25)) + ((e & f) ^ ((~e) & g)) + K[i] + w[i];
        t2 = (rr(a, 2) ^ rr(a, 13) ^ rr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
        h = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    s->h[0] += a; s->h[1] += b; s->h[2] += c; s->h[3] += d; s->h[4] += e; s->h[5] += f; s->h[6] += g; s->h[7] += h;
}
static void sha256(const void *data, size_t n, unsigned char out[32]) {
    Sha s; const unsigned char *p = (const unsigned char *)data; size_t i; unsigned long long bits = (unsigned long long)n * 8;
    s.h[0] = 0x6a09e667u; s.h[1] = 0xbb67ae85u; s.h[2] = 0x3c6ef372u; s.h[3] = 0xa54ff53au;
    s.h[4] = 0x510e527fu; s.h[5] = 0x9b05688cu; s.h[6] = 0x1f83d9abu; s.h[7] = 0x5be0cd19u;
    while (n >= 64) { sha_block(&s, p); p += 64; n -= 64; }
    s.n = n; for (i = 0; i < n; i++) s.buf[i] = p[i];
    s.buf[n] = 0x80; n++;
    if (n > 56) { while (n < 64) s.buf[n++] = 0; sha_block(&s, s.buf); n = 0; }
    while (n < 56) s.buf[n++] = 0;
    for (i = 0; i < 8; i++) s.buf[56 + i] = (unsigned char)(bits >> (56 - i * 8));
    sha_block(&s, s.buf);
    for (i = 0; i < 8; i++) { out[i * 4] = (unsigned char)(s.h[i] >> 24); out[i * 4 + 1] = (unsigned char)(s.h[i] >> 16); out[i * 4 + 2] = (unsigned char)(s.h[i] >> 8); out[i * 4 + 3] = (unsigned char)s.h[i]; }
}

/* ---------------- CRC32 ---------------- */
static unsigned int crc32_of(const unsigned char *d, size_t n) {
    unsigned int c = 0xFFFFFFFFu; size_t i; int k;
    for (i = 0; i < n; i++) { c ^= d[i]; for (k = 0; k < 8; k++) c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1); }
    return c ^ 0xFFFFFFFFu;
}

/* ---------------- RSA (2048 bit) for APK signing ---------------- */
typedef struct { unsigned int a[64]; } BI;
static BI MODN;
static unsigned int N0INV;
static BI R2M;
static int bi_cmp(const BI *x, const BI *y) { int i; for (i = 63; i >= 0; i--) { if (x->a[i] != y->a[i]) return x->a[i] > y->a[i] ? 1 : -1; } return 0; }
static void bi_sub(BI *r, const BI *x, const BI *y) { unsigned long long b = 0; int i; for (i = 0; i < 64; i++) { unsigned long long v = (unsigned long long)x->a[i] - y->a[i] - b; r->a[i] = (unsigned int)v; b = (v >> 63) & 1; } }
static void bi_dbl_mod(BI *x) {
    unsigned int c = 0, i;
    for (i = 0; i < 64; i++) { unsigned int v = (x->a[i] << 1) | c; c = x->a[i] >> 31; x->a[i] = v; }
    if (c || bi_cmp(x, &MODN) >= 0) bi_sub(x, x, &MODN);
}
static void mont_mul(BI *r, const BI *x, const BI *y) {
    unsigned int t[66]; int i, j;
    for (j = 0; j < 66; j++) t[j] = 0;
    for (i = 0; i < 64; i++) {
        unsigned long long c = 0, s; unsigned int m;
        for (j = 0; j < 64; j++) { s = (unsigned long long)t[j] + (unsigned long long)x->a[i] * y->a[j] + c; t[j] = (unsigned int)s; c = s >> 32; }
        s = (unsigned long long)t[64] + c; t[64] = (unsigned int)s; t[65] = (unsigned int)(s >> 32);
        m = t[0] * N0INV; c = 0;
        for (j = 0; j < 64; j++) { s = (unsigned long long)t[j] + (unsigned long long)m * MODN.a[j] + c; t[j] = (unsigned int)s; c = s >> 32; }
        s = (unsigned long long)t[64] + c; t[64] = (unsigned int)s; t[65] += (unsigned int)(s >> 32);
        for (j = 0; j < 64; j++) t[j] = t[j + 1];
        t[64] = t[65]; t[65] = 0;
    }
    { unsigned int top = t[64]; for (j = 0; j < 64; j++) r->a[j] = t[j]; if (top || bi_cmp(r, &MODN) >= 0) bi_sub(r, r, &MODN); }
}
static void bi_load(BI *x, const unsigned char *be) { int i, k; for (i = 0; i < 64; i++) { unsigned v = 0; for (k = 0; k < 4; k++) v |= ((unsigned)be[255 - i * 4 - k]) << (k * 8); x->a[i] = v; } }
static void bi_store(const BI *x, unsigned char *be) { int i, k; for (i = 0; i < 64; i++) for (k = 0; k < 4; k++) be[255 - i * 4 - k] = (unsigned char)(x->a[i] >> (k * 8)); }
static void rsa_init(void) {
    unsigned int inv = 1; int k, i; BI r;
    bi_load(&MODN, APK_N);
    for (k = 0; k < 5; k++) inv *= 2u - MODN.a[0] * inv;
    N0INV = (unsigned int)(0u - inv);
    for (i = 0; i < 64; i++) r.a[i] = 0;
    r.a[0] = 1;
    for (i = 0; i < 4096; i++) bi_dbl_mod(&r);
    R2M = r;
}
static void rsa_sign(const unsigned char *msg, size_t n, unsigned char sig[256]) {
    static const unsigned char DI[19] = { 0x30,0x31,0x30,0x0d,0x06,0x09,0x60,0x86,0x48,0x01,0x65,0x03,0x04,0x02,0x01,0x05,0x00,0x04,0x20 };
    unsigned char h[32], em[256], *p = em; BI base, acc, one; int i, b;
    sha256(msg, n, h);
    *p++ = 0; *p++ = 1;
    for (i = 0; i < 202; i++) *p++ = 0xFF;
    *p++ = 0;
    for (i = 0; i < 19; i++) *p++ = DI[i];
    for (i = 0; i < 32; i++) *p++ = h[i];
    bi_load(&base, em);
    mont_mul(&base, &base, &R2M);
    for (i = 0; i < 64; i++) one.a[i] = 0;
    one.a[0] = 1;
    mont_mul(&acc, &one, &R2M);
    for (i = 0; i < 256; i++) {
        for (b = 7; b >= 0; b--) {
            mont_mul(&acc, &acc, &acc);
            if ((APK_D[i] >> b) & 1) mont_mul(&acc, &acc, &base);
        }
    }
    mont_mul(&acc, &acc, &one);
    bi_store(&acc, sig);
}

/* ---------------- DER for the PKCS#7 signature ---------------- */
static void der_len(SB *b, size_t len) {
    if (len < 128) sb_ch(b, (char)len);
    else { unsigned char t[4]; int k = 0; while (len) { t[k++] = (unsigned char)(len & 255); len >>= 8; } sb_ch(b, (char)(0x80 | k)); while (k--) sb_ch(b, (char)t[k]); }
}
static void der_tlv(SB *out, unsigned char tag, const void *d, size_t n) { sb_ch(out, (char)tag); der_len(out, n); sb_addn(out, (const char *)d, n); }
static void der_wrap(SB *out, unsigned char tag, SB *inner) { der_tlv(out, tag, inner->s, inner->n); }
static void der_oid(SB *out, const unsigned char *oid, size_t n) { der_tlv(out, 0x06, oid, n); }

static void der_alg_sha256(SB *out) {
    static const unsigned char OID_SHA256[9] = { 0x60,0x86,0x48,0x01,0x65,0x03,0x04,0x02,0x01 };
    SB s; sb_init(&s); der_oid(&s, OID_SHA256, 9); sb_ch(&s, 0x05); sb_ch(&s, 0x00);
    der_wrap(out, 0x30, &s);
}
static void der_int(SB *out, unsigned v) { unsigned char t[1]; t[0] = (unsigned char)v; der_tlv(out, 0x02, t, 1); }
static void der_wrap2(SB *out, unsigned char tag, const void *a, size_t an, const void *b, size_t bn) {
    SB t; sb_init(&t); sb_addn(&t, (const char *)a, an); sb_addn(&t, (const char *)b, bn); der_wrap(out, tag, &t);
}

static void pkcs7_build(const unsigned char *sf, size_t sfn, SB *out) {
    static const unsigned char OID_SIGNEDDATA[9] = { 0x2A,0x86,0x48,0x86,0xF7,0x0D,0x01,0x07,0x02 };
    static const unsigned char OID_DATA[9] = { 0x2A,0x86,0x48,0x86,0xF7,0x0D,0x01,0x07,0x01 };
    static const unsigned char OID_CT[9] = { 0x2A,0x86,0x48,0x86,0xF7,0x0D,0x01,0x09,0x03 };
    static const unsigned char OID_MD[9] = { 0x2A,0x86,0x48,0x86,0xF7,0x0D,0x01,0x09,0x04 };
    static const unsigned char OID_RSA[9] = { 0x2A,0x86,0x48,0x86,0xF7,0x0D,0x01,0x01,0x01 };
    static const unsigned char OID_SHA256[9] = { 0x60,0x86,0x48,0x01,0x65,0x03,0x04,0x02,0x01 };
    unsigned char md[32], sig[256];
    SB oid, inner2, a1, a2, ac, seta, si, ias, t1, t2, signer, signerSet, sdb, sd, ci, algseq;

    sha256(sf, sfn, md);

    /* a1: contentType = data */
    sb_init(&oid); der_oid(&oid, OID_CT, 9);
    sb_init(&inner2); { SB d; sb_init(&d); der_oid(&d, OID_DATA, 9); der_wrap(&inner2, 0x31, &d); }
    sb_init(&a1); der_wrap2(&a1, 0x30, oid.s, oid.n, inner2.s, inner2.n);

    /* a2: messageDigest = SHA256(CERT.SF) */
    sb_init(&oid); der_oid(&oid, OID_MD, 9);
    sb_init(&inner2); { SB d; sb_init(&d); der_tlv(&d, 0x04, md, 32); der_wrap(&inner2, 0x31, &d); }
    sb_init(&a2); der_wrap2(&a2, 0x30, oid.s, oid.n, inner2.s, inner2.n);

    /* attributes content (the two SEQUENCEs), signed as a SET */
    sb_init(&ac); sb_addn(&ac, a1.s, a1.n); sb_addn(&ac, a2.s, a2.n);
    sb_init(&seta); der_wrap(&seta, 0x31, &ac);
    rsa_sign((const unsigned char *)seta.s, seta.n, sig);

    /* SignerInfo */
    sb_init(&si); der_int(&si, 1);
    sb_init(&ias); der_wrap2(&ias, 0x30, APK_ISSUER, (size_t)sizeof(APK_ISSUER), APK_SERIAL, (size_t)sizeof(APK_SERIAL));
    sb_addn(&si, ias.s, ias.n);
    sb_init(&t1); der_oid(&t1, OID_SHA256, 9); sb_ch(&t1, 5); sb_ch(&t1, 0);
    sb_init(&algseq); der_wrap(&algseq, 0x30, &t1);
    sb_addn(&si, algseq.s, algseq.n);
    der_tlv(&si, 0xA0, ac.s, ac.n);
    sb_init(&t1); der_oid(&t1, OID_RSA, 9); sb_ch(&t1, 5); sb_ch(&t1, 0);
    sb_init(&t2); der_wrap(&t2, 0x30, &t1);
    sb_addn(&si, t2.s, t2.n);
    der_tlv(&si, 0x04, sig, 256);
    sb_init(&signer); der_wrap(&signer, 0x30, &si);
    sb_init(&signerSet); der_wrap(&signerSet, 0x31, &signer);

    /* SignedData body */
    sb_init(&sdb);
    der_int(&sdb, 1);
    sb_init(&t1); der_alg_sha256(&t1);
    sb_init(&t2); der_wrap(&t2, 0x31, &t1);
    sb_addn(&sdb, t2.s, t2.n);
    sb_init(&t1); der_oid(&t1, OID_DATA, 9);
    sb_init(&t2); der_wrap(&t2, 0x30, &t1);
    sb_addn(&sdb, t2.s, t2.n);
    der_tlv(&sdb, 0xA0, APK_CERT, (size_t)sizeof(APK_CERT));
    sb_addn(&sdb, signerSet.s, signerSet.n);
    sb_init(&sd); der_wrap(&sd, 0x30, &sdb);

    /* ContentInfo */
    sb_init(&t1); der_oid(&t1, OID_SIGNEDDATA, 9);
    sb_init(&ci); sb_addn(&ci, t1.s, t1.n); der_tlv(&ci, 0xA0, sd.s, sd.n);
    sb_init(out); der_wrap(out, 0x30, &ci);
}

/* ---------------- ZIP writer (all entries stored, 4-byte aligned) ---------------- */
typedef struct { const char *name; const unsigned char *data; size_t len; } ZEnt;
static void zip_build(SB *out, ZEnt *e, int n) {
    unsigned *off = (unsigned *)malloc(sizeof(unsigned) * (size_t)n);
    unsigned *crc = (unsigned *)malloc(sizeof(unsigned) * (size_t)n);
    SB cd; int i;
    sb_init(&cd); sb_init(out);
    for (i = 0; i < n; i++) {
        unsigned nl = (unsigned)slen(e[i].name);
        unsigned pad = (4 - ((unsigned)(out->n + 30 + nl) % 4)) % 4;
        unsigned extra = pad ? pad + 4 : 0;
        unsigned char h[30], c[46];
        unsigned k;
        crc[i] = crc32_of(e[i].data, e[i].len);
        off[i] = (unsigned)out->n;
        memcpy(h, "PK\003\004", 4);
        h[4] = 20; h[5] = 0; h[6] = 0; h[7] = 0; h[8] = 0; h[9] = 0; h[10] = 0; h[11] = 0; h[12] = 0x21; h[13] = 0;
        put32(h + 14, crc[i]); put32(h + 18, (unsigned)e[i].len); put32(h + 22, (unsigned)e[i].len);
        h[26] = (unsigned char)(nl & 255); h[27] = (unsigned char)(nl >> 8);
        h[28] = (unsigned char)(extra & 255); h[29] = (unsigned char)(extra >> 8);
        sb_addn(out, (const char *)h, 30);
        sb_addn(out, e[i].name, nl);
        if (extra) { unsigned char q[4]; q[0] = 0x35; q[1] = 0xD9; q[2] = (unsigned char)(pad & 255); q[3] = (unsigned char)(pad >> 8); sb_addn(out, (const char *)q, 4); for (k = 0; k < pad; k++) sb_ch(out, 0); }
        sb_addn(out, (const char *)e[i].data, e[i].len);

        memcpy(c, "PK\001\002", 4);
        c[4] = 20; c[5] = 0; c[6] = 20; c[7] = 0; c[8] = 0; c[9] = 0; c[10] = 0; c[11] = 0; c[12] = 0; c[13] = 0; c[14] = 0; c[15] = 0x21;
        put32(c + 16, crc[i]); put32(c + 20, (unsigned)e[i].len); put32(c + 24, (unsigned)e[i].len);
        c[28] = (unsigned char)(nl & 255); c[29] = (unsigned char)(nl >> 8);
        c[30] = (unsigned char)(extra & 255); c[31] = (unsigned char)(extra >> 8);
        c[32] = 0; c[33] = 0; c[34] = 0; c[35] = 0; c[36] = 0; c[37] = 0; c[38] = 0; c[39] = 0; c[40] = 0; c[41] = 0;
        put32(c + 42, off[i]);
        sb_addn(&cd, (const char *)c, 46);
        sb_addn(&cd, e[i].name, nl);
        if (extra) { unsigned char q[4]; q[0] = 0x35; q[1] = 0xD9; q[2] = (unsigned char)(pad & 255); q[3] = (unsigned char)(pad >> 8); sb_addn(&cd, (const char *)q, 4); for (k = 0; k < pad; k++) sb_ch(&cd, 0); }
    }
    {
        unsigned cdoff = (unsigned)out->n;
        unsigned char eo[22];
        sb_addn(out, cd.s, cd.n);
        memcpy(eo, "PK\005\006", 4);
        eo[4] = 0; eo[5] = 0; eo[6] = 0; eo[7] = 0;
        eo[8] = (unsigned char)(n & 255); eo[9] = (unsigned char)(n >> 8); eo[10] = eo[8]; eo[11] = eo[9];
        put32(eo + 12, (unsigned)cd.n); put32(eo + 16, cdoff); eo[20] = 0; eo[21] = 0;
        sb_addn(out, (const char *)eo, 22);
    }
    free(off); free(crc);
}

/* ---------------- tar.gz writer (gzip with stored blocks) ---------------- */
typedef struct { char name[256]; unsigned mode; const unsigned char *data; size_t len; } TEnt;
static void tar_octal(char *dst, size_t width, size_t v) { char t[32]; int k = 0; t[k++] = 0; while (v) { t[k++] = (char)('0' + (v & 7)); v >>= 3; } while (k < (int)width - 1) t[k++] = '0'; while (k > 0) *dst++ = t[--k]; }
static void gz_stored(SB *out, const unsigned char *d, size_t n) {
    static const unsigned char H[10] = { 0x1f, 0x8b, 0x08, 0x00, 0, 0, 0, 0, 0x00, 0x03 };
    size_t o = 0; unsigned char t[8];
    sb_addn(out, (const char *)H, 10);
    while (o < n) {
        size_t c = n - o > 65535 ? 65535 : n - o;
        unsigned char bh[5]; bh[0] = 0; bh[1] = (unsigned char)(c & 255); bh[2] = (unsigned char)(c >> 8); bh[3] = (unsigned char)(~c & 255); bh[4] = (unsigned char)((~c >> 8) & 255);
        sb_addn(out, (const char *)bh, 5); sb_addn(out, (const char *)d + o, c); o += c;
    }
    sb_addn(out, "\001\000\000\xff\xff", 5);
    put32(t, crc32_of(d, n)); sb_addn(out, (const char *)t, 4);
    put32(t, (unsigned)n); sb_addn(out, (const char *)t, 4);
}
static void tar_gz_build(SB *out, TEnt *e, int n) {
    SB tar; int i; size_t pad;
    sb_init(&tar);
    for (i = 0; i < n; i++) {
        char h[512]; size_t nl = slen(e[i].name);
        int k; unsigned sum = 0;
        for (k = 0; k < 512; k++) h[k] = 0;
        for (k = 0; k < (int)nl && k < 99; k++) h[k] = e[i].name[k];
        tar_octal(h + 100, 8, e[i].mode);
        tar_octal(h + 108, 8, 0);
        tar_octal(h + 116, 8, 0);
        tar_octal(h + 124, 12, e[i].len);
        tar_octal(h + 136, 12, 1700000000u);
        for (k = 148; k < 156; k++) h[k] = ' ';
        h[156] = '0';
        for (k = 257; k < 263; k++) h[k] = "ustar "[k - 257];
        h[263] = '0'; h[264] = '0';
        for (k = 0; k < 512; k++) sum += (unsigned char)h[k];
        { char cs[8]; int j = 7; cs[7] = 0; cs[6] = ' '; for (j = 5; j >= 0; j--) { cs[j] = (char)('0' + (sum & 7)); sum >>= 3; } for (j = 0; j < 7; j++) h[148 + j] = cs[j]; }
        sb_addn(&tar, h, 512);
        if (e[i].len) sb_addn(&tar, (const char *)e[i].data, e[i].len);
        pad = (512 - (e[i].len % 512)) % 512;
        while (pad--) sb_ch(&tar, 0);
    }
    { char z[1024]; int k; for (k = 0; k < 1024; k++) z[k] = 0; sb_addn(&tar, z, 1024); }
    sb_init(out);
    gz_stored(out, (const unsigned char *)tar.s, tar.n);
}

/* ---------------- APK: manifest + signature + zip ---------------- */
static char *manifest_section(const char *name, const unsigned char *data, size_t len, size_t *out_n) {
    SB b; unsigned char h[32];
    sb_init(&b);
    sb_add(&b, "Name: "); sb_add(&b, name); sb_add(&b, "\r\nSHA-256-Digest: ");
    sha256(data, len, h);
    b64_add(&b, h, 32);
    sb_add(&b, "\r\n\r\n");
    *out_n = b.n;
    return sb_take(&b);
}
static int apk_needs_tools(void) { return 1; }

/* Put the app name and package name into the binary AndroidManifest.xml.
   The manifest is Android binary XML. Only the string pool is rebuilt; all
   other chunks keep their order and string indexes. */
static unsigned char *axml_patch(const unsigned char *in, size_t n,
                                 const char *pkg, const char *label, size_t *out_n) {
    unsigned poff = 8, psz, cnt, sty, flags, sstart, i;
    unsigned *offs = 0;
    char **strs = 0;
    unsigned char *data = 0, *out = 0;
    size_t data_n = 0, data_cap = 0, pool_data_start, pool_size, rest, total;
    *out_n = 0;
    if (n < 16 || in[0] != 3 || in[1] != 0) return 0;
    if (in[poff] != 1 || in[poff + 1] != 0 || get16(in + poff + 2) != 28) return 0;
    psz = get32(in + poff + 4);
    cnt = get32(in + poff + 8);
    sty = get32(in + poff + 12);
    flags = get32(in + poff + 16);
    sstart = get32(in + poff + 20);
    if (sty != 0 || poff + psz > n || cnt == 0 || cnt > 4000) return 0;
    strs = (char **)calloc(cnt, sizeof(char *));
    offs = (unsigned *)calloc(cnt, sizeof(unsigned));
    if (!strs || !offs) goto fail;
    /* read the old strings (ASCII only; anything else leaves the manifest unchanged) */
    for (i = 0; i < cnt; i++) {
        size_t p = (size_t)poff + sstart + get32(in + poff + 28 + i * 4);
        size_t len, k2;
        char *s;
        if (p + 2 > n) goto fail;
        len = get16(in + p); p += 2;
        if (len & 0x8000) {
            if (p + 2 > n) goto fail;
            len = ((len & 0x7fff) << 16) | get16(in + p); p += 2;
        }
        if (flags & 0x100) {
            unsigned b = in[p++];
            if (b & 0x80) { if (p >= n) goto fail; b = ((b & 0x7f) << 8) | in[p++]; }
            if (p + b > n) goto fail;
            s = (char *)malloc(b + 1);
            for (k2 = 0; k2 < b; k2++) { if (in[p + k2] >= 128) { free(s); goto fail; } s[k2] = (char)in[p + k2]; }
            s[b] = 0;
        } else {
            if (p + len * 2 + 2 > n) goto fail;
            s = (char *)malloc(len + 1);
            for (k2 = 0; k2 < len; k2++) { if (in[p + k2 * 2 + 1] != 0) { free(s); goto fail; } s[k2] = (char)in[p + k2 * 2]; }
            s[len] = 0;
        }
        strs[i] = s;
    }
    for (i = 0; i < cnt; i++) {
        const char *rep = 0;
        if (seq(strs[i], "com.realscript.app") == 0) rep = pkg;
        else if (seq(strs[i], "RealScript App") == 0) rep = label;
        if (rep) { char *ns = scat((char *)rep, ""); free(strs[i]); strs[i] = ns; }
    }
    /* write all strings as a UTF-16 pool */
    for (i = 0; i < cnt; i++) {
        size_t l = (size_t)slen(strs[i]), k2, need;
        unsigned char *np;
        int big = l >= 0x8000;
        need = data_n + (big ? 4 : 2) + l * 2 + 2;
        if (need > data_cap) {
            data_cap = need + 512;
            np = (unsigned char *)realloc(data, data_cap);
            if (!np) goto fail;
            data = np;
        }
        offs[i] = (unsigned)data_n;
        if (big) {
            unsigned hi = 0x8000u | (unsigned)((l >> 16) & 0x7fff);
            data[data_n++] = (unsigned char)(hi & 255); data[data_n++] = (unsigned char)(hi >> 8);
            data[data_n++] = (unsigned char)(l & 255); data[data_n++] = (unsigned char)((l >> 8) & 255);
        } else {
            data[data_n++] = (unsigned char)(l & 255); data[data_n++] = (unsigned char)((l >> 8) & 255);
        }
        for (k2 = 0; k2 < l; k2++) { data[data_n++] = (unsigned char)strs[i][k2]; data[data_n++] = 0; }
        data[data_n++] = 0; data[data_n++] = 0;
    }
    pool_data_start = 28 + (size_t)cnt * 4;
    while ((pool_data_start + data_n) % 4 != 0) {
        if (data_n + 1 > data_cap) {
            unsigned char *np = (unsigned char *)realloc(data, data_cap + 4);
            if (!np) goto fail;
            data = np; data_cap += 4;
        }
        data[data_n++] = 0;
    }
    pool_size = pool_data_start + data_n;
    rest = n - ((size_t)poff + psz);
    total = 8 + pool_size + rest;
    out = (unsigned char *)calloc(1, total);
    if (!out) goto fail;
    memcpy(out, in, 8);
    put32(out + 4, (unsigned)total);
    out[8] = 1; out[9] = 0; out[10] = 28; out[11] = 0;
    put32(out + 12, (unsigned)pool_size);
    put32(out + 16, cnt);
    put32(out + 20, 0);
    put32(out + 24, flags & ~0x101u);
    put32(out + 28, (unsigned)pool_data_start);
    put32(out + 32, 0);
    for (i = 0; i < cnt; i++) put32(out + 36 + i * 4, offs[i]);
    memcpy(out + 8 + pool_data_start, data, data_n);
    memcpy(out + 8 + pool_size, in + poff + psz, rest);
    for (i = 0; i < cnt; i++) free(strs[i]);
    free(strs); free(offs); free(data);
    *out_n = total;
    return out;
fail:
    if (strs) { for (i = 0; i < cnt; i++) free(strs[i]); free(strs); }
    free(offs); free(data);
    return 0;
}

static int build_apk(const char *out_path, const char *compiler_dir, const char *html, const char *app_name, const char *pkg_name) {
    char *mp = path_join(compiler_dir, "apk/AndroidManifest.xml");
    char *dp = path_join(compiler_dir, "apk/classes.dex");
    size_t mn = 0, dn = 0;
    unsigned char *mf = read_bin(mp, &mn);
    unsigned char *dex = read_bin(dp, &dn);
    ZEnt ents[6];
    SB mfb, sfb, rsa;
    char *man, *sf, *rsa_s;
    size_t man_n, sf_n, mf_n, sf_n2;
    unsigned char h[32];
    char *sec[3]; size_t sec_n[3];
    const char *names[3]; const unsigned char *datas[3]; size_t lens[3];
    int i;
    if (!mf || !dex) {
        emit("The APK template is missing. Look for: "); emit(compiler_dir); emit("/apk/AndroidManifest.xml and classes.dex\n");
        if (mf) free(mf); if (dex) free(dex);
        return 0;
    }
    {
        size_t mn2 = 0;
        unsigned char *mf2 = axml_patch(mf, mn, pkg_name, app_name, &mn2);
        if (mf2) { free(mf); mf = mf2; mn = mn2; }
    }
    names[0] = "AndroidManifest.xml"; datas[0] = mf; lens[0] = mn;
    names[1] = "classes.dex"; datas[1] = dex; lens[1] = dn;
    names[2] = "assets/app.html"; datas[2] = (const unsigned char *)html; lens[2] = slen(html);

    sb_init(&mfb);
    sb_add(&mfb, "Manifest-Version: 1.0\r\nCreated-By: RealScript\r\n\r\n");
    for (i = 0; i < 3; i++) { sec[i] = manifest_section(names[i], datas[i], lens[i], &sec_n[i]); sb_addn(&mfb, sec[i], sec_n[i]); }
    man = sb_take(&mfb); man_n = mfb.n;

    sb_init(&sfb);
    sb_add(&sfb, "Signature-Version: 1.0\r\nCreated-By: RealScript\r\nSHA-256-Digest-Manifest: ");
    sha256(man, man_n, h); b64_add(&sfb, h, 32); sb_add(&sfb, "\r\n\r\n");
    for (i = 0; i < 3; i++) {
        SB one; sb_init(&one);
        sb_add(&one, "Name: "); sb_add(&one, names[i]); sb_add(&one, "\r\nSHA-256-Digest: ");
        sha256(sec[i], sec_n[i], h); b64_add(&one, h, 32); sb_add(&one, "\r\n\r\n");
        sb_addn(&sfb, one.s, one.n);
    }
    sf = sb_take(&sfb); sf_n = sfb.n;
    (void)sf_n2;
    rsa_init();
    pkcs7_build((const unsigned char *)sf, sf_n, &rsa);
    rsa_s = rsa.s; (void)rsa_s;

    ents[0].name = "META-INF/MANIFEST.MF"; ents[0].data = (const unsigned char *)man; ents[0].len = man_n;
    ents[1].name = "META-INF/CERT.SF"; ents[1].data = (const unsigned char *)sf; ents[1].len = sf_n;
    ents[2].name = "META-INF/CERT.RSA"; ents[2].data = (const unsigned char *)rsa.s; ents[2].len = rsa.n;
    for (i = 0; i < 3; i++) { ents[3 + i].name = names[i]; ents[3 + i].data = datas[i]; ents[3 + i].len = lens[i]; }
    {
        SB z; int ok;
        zip_build(&z, ents, 6);
        ok = write_bin(out_path, (const unsigned char *)z.s, z.n);
        if (!ok) { emit("I could not write: "); emit(out_path); emit("\n"); }
        free(z.s);
        free(mf); free(dex);
        return ok;
    }
}

/* ---------------- find the compiler folder ---------------- */
static char *find_in_compiler(const char *argv0, const char *rel) {
    char dir[1024];
    char *cand;
    path_dir(argv0, dir, sizeof(dir));
    if (seq(dir, ".") != 0) {
        cand = path_join(path_join(dir, "compiler"), rel);
        if (file_exists(cand)) return cand;
        cand = path_join(path_join(path_join(dir, ".."), "compiler"), rel);
        if (file_exists(cand)) return cand;
    }
    cand = path_join("compiler", rel);
    if (file_exists(cand)) return cand;
    return 0;
}

static char *compiler_dir_of(const char *argv0) {
    char dir[1024];
    char *c;
    path_dir(argv0, dir, sizeof(dir));
    if (seq(dir, ".") != 0) {
        c = path_join(dir, "compiler");
        if (file_exists(path_join(c, "apk/AndroidManifest.xml"))) return c;
        c = path_join(path_join(dir, ".."), "compiler");
        if (file_exists(path_join(c, "apk/AndroidManifest.xml"))) return c;
    }
    if (file_exists("compiler/apk/AndroidManifest.xml")) return "compiler";
    return path_join(dir, "compiler");
}

static void script_base(const char *path, char *out, size_t cap) {
    const char *b = path, *p;
    size_t n;
    for (p = path; *p; p++) if (*p == '/' || *p == '\\') b = p + 1;
    n = slen(b);
    if (n > 4 && s_endswith(b, ".rsp")) n -= 4;
    else if (n > 3 && s_endswith(b, ".rs")) n -= 3;
    if (n >= cap) n = cap - 1;
    { size_t i; for (i = 0; i < n; i++) out[i] = b[i]; out[n] = 0; }
}

static void ask_line(const char *prompt, const char *def, char *out, size_t cap) {
    char line[256];
    size_t n;
    printf("%s", prompt); fflush(stdout);
    if (!fgets(line, sizeof(line), stdin)) { line[0] = 0; }
    n = (size_t)slen(line);
    while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r' || line[n - 1] == ' ' || line[n - 1] == '\t')) line[--n] = 0;
    { size_t i = 0; while (line[i] == ' ' || line[i] == '\t') i++; if (i) memmove(line, line + i, n - i + 1); }
    n = (size_t)slen(line);
    if (n == 0) { n = (size_t)slen(def); if (n >= cap) n = cap - 1; memcpy(line, def, n); line[n] = 0; }
    if (n >= cap) n = cap - 1;
    memcpy(out, line, n); out[n] = 0;
}
static int valid_package(const char *s) {
    int dots = 0, start = 1;
    if (!s || !s[0]) return 0;
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '.') {
            if (start) return 0;
            dots++; start = 1; continue;
        }
        if (start) { if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))) return 0; }
        else if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_')) return 0;
        start = 0;
    }
    return dots >= 1 && !start;
}
static int cmd_compile(const char *path, const char *argv0) {
    char *text;
    Node *prog;
    char base[128], dir[1024], outdir[1200], *html;
    char appname[80], pkgname[128], defpkg[160], slug[80];
    char *f_app, *f_setup, *f_tar, *f_apk, *f_html;
    char *stub_path, *linux_path, *compiler_dir, *rawtext;
    unsigned char *stub = 0, *lnx = 0;
    size_t stub_n = 0, lnx_n = 0, pay_n = 0, pay_n2 = 0, payw_n = 0, payi_n = 0;
    unsigned char *pay, *pay2, *payw = 0, *payi = 0;
    int native_game = 0;
    int ok = 1;
    if (!file_exists(path)) { printf("I can not find the file: %s\n", path); return 1; }
    reset_run();
    load_all_extensions(argv0);
    reset_run();
    rawtext = read_file_text(path);
    text = source_for_file(path);
    if (!text) { printf("I can not find the file: %s\n", path); return 1; }
    if (!rawtext) rawtext = text;
    prog = compile_text(text);
    if (had_error) return 1;
    run_program(prog);
    if (had_error) return 1;
    if (!g_gui && !(g_game && (g_nmovie > 0 || g_live))) {
        printf("This file has no page and no game. Add 'gui = enabled' or 'game = enabled' to compile an app.\n");
        return 1;
    }
    html = build_page();
    script_base(path, base, sizeof(base));
    if (!base[0]) { printf("The file name is not good for an app.\n"); return 1; }
    /* Ask for the app name and the Android package name. */
    {
        size_t k, sn = 0;
        for (k = 0; base[k] && sn + 1 < sizeof(slug); k++) {
            char c = base[k];
            if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
            if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) c = '_';
            slug[sn++] = c;
        }
        slug[sn] = 0;
        if (!slug[0] || !((slug[0] >= 'a' && slug[0] <= 'z'))) {
            memmove(slug + 4, slug, sn + 1); memcpy(slug, "app_", 4); sn += 4;
        }
        snprintf(defpkg, sizeof(defpkg), "com.example.%s", slug);
    }
    printf("\n");
    {
        char prompt[200];
        size_t k2;
        snprintf(prompt, sizeof(prompt), "App name [%s]: ", base);
        ask_line(prompt, base, appname, sizeof(appname));
        for (k2 = 0; appname[k2]; k2++) if (appname[k2] == '"' || appname[k2] == '\\') appname[k2] = ' ';
    }
    for (;;) {
        char prompt[200];
        snprintf(prompt, sizeof(prompt), "Android package name [%s]: ", defpkg);
        ask_line(prompt, defpkg, pkgname, sizeof(pkgname));
        if (valid_package(pkgname)) break;
        printf("Use a package name with letters, digits and dots, like com.example.test\n");
    }
    printf("App name: %s\nAndroid package: %s\n\n", appname, pkgname);
    path_dir(path, dir, sizeof(dir));

    path_dir(argv0, dir, sizeof(dir));
    compiler_dir = compiler_dir_of(argv0);
    stub_path = find_in_compiler(argv0, "stub-win.exe");
    linux_path = find_in_compiler(argv0, "realscript-linux");
    if (!stub_path) {
        printf("I can not find the compiler part: stub-win.exe\nLook in the 'compiler' folder next to realscript.\n");
        return 1;
    }
    stub = read_bin(stub_path, &stub_n);
    if (!stub) { printf("I can not read: %s\n", stub_path); return 1; }

    path_dir(path, dir, sizeof(dir));
    { char *sub = scat(base, "_app"); snprintf(outdir, sizeof(outdir), "%s", path_join(dir, sub)); }
    make_dirs_for(outdir);

    pay = make_payload('A', base, html, g_width, g_height, &pay_n);
    native_game = (g_game && (g_live || g_nmovie > 0));
    if (native_game) {
        /* Windows apps carry the RealScript source and run in their own window. */
        payw = make_payload('N', base, rawtext, g_width, g_height, &payw_n);
        payi = make_payload('I', base, rawtext, g_width, g_height, &payi_n);
    } else {
        payw = pay; payw_n = pay_n;
        payi = make_payload('I', base, html, g_width, g_height, &payi_n);
    }
    pay2 = payi; pay_n2 = payi_n;

    f_html = path_join(outdir, scat(base, ".html"));
    f_app = path_join(outdir, scat(base, ".exe"));
    f_setup = path_join(outdir, scat(base, "_Setup.exe"));
    f_tar = path_join(outdir, scat(base, "-linux.tar.gz"));
    f_apk = path_join(outdir, scat(base, ".apk"));

    printf("Compiling %s ...\n\n", path);

    /* Windows app */
    {
        unsigned char *all = (unsigned char *)malloc(stub_n + payw_n);
        int w;
        for (size_t i = 0; i < stub_n; i++) all[i] = stub[i];
        for (size_t i = 0; i < payw_n; i++) all[stub_n + i] = payw[i];
        w = write_bin(f_app, all, stub_n + payw_n);
        free(all);
        printf(w ? "  OK   Windows app:        %s\n" : "  FAIL Windows app:        %s\n", f_app);
        if (!w) ok = 0;
    }
    /* Windows installer */
    {
        unsigned char *all = (unsigned char *)malloc(stub_n + pay_n2);
        int w;
        for (size_t i = 0; i < stub_n; i++) all[i] = stub[i];
        for (size_t i = 0; i < pay_n2; i++) all[stub_n + i] = pay2[i];
        w = write_bin(f_setup, all, stub_n + pay_n2);
        free(all);
        printf(w ? "  OK   Windows installer:  %s\n" : "  FAIL Windows installer:  %s\n", f_setup);
        if (!w) ok = 0;
    }
    /* Page file */
    printf(write_file_text(f_html, html) ? "  OK   Page:               %s\n" : "  FAIL Page:               %s\n", f_html);

    /* Linux tar.gz */
    {
        TEnt te[3];
        SB tb, tg;
        char *inst;
        size_t inst_n;
        int w;
        if (!linux_path) {
            printf("  SKIP Linux package:      compiler/realscript-linux was not found\n");
        } else {
            lnx = read_bin(linux_path, &lnx_n);
            if (lnx) {
                unsigned char *all = (unsigned char *)malloc(lnx_n + pay_n);
                for (size_t i = 0; i < lnx_n; i++) all[i] = lnx[i];
                for (size_t i = 0; i < pay_n; i++) all[lnx_n + i] = pay[i];
                sb_init(&tb);
                sb_add(&tb, "#!/bin/sh\n# Installs "); sb_add(&tb, base); sb_add(&tb, " for the current user.\n");
                sb_add(&tb, "DIR=\"$(cd \"$(dirname \"$0\")\" && pwd)\"\n");
                sb_add(&tb, "mkdir -p \"$HOME/.local/bin\" \"$HOME/.local/share/applications\"\n");
                sb_add(&tb, "cp \"$DIR/"); sb_add(&tb, base); sb_add(&tb, "\" \"$HOME/.local/bin/"); sb_add(&tb, base); sb_add(&tb, "\"\n");
                sb_add(&tb, "chmod +x \"$HOME/.local/bin/"); sb_add(&tb, base); sb_add(&tb, "\"\n");
                sb_add(&tb, "printf '[Desktop Entry]\\nType=Application\\nName="); sb_add(&tb, base); sb_add(&tb, "\\nExec=%s/.local/bin/"); sb_add(&tb, base); sb_add(&tb, "\\nTerminal=false\\nCategories=Utility;\\n' \"$HOME\" > \"$HOME/.local/share/applications/"); sb_add(&tb, base); sb_add(&tb, ".desktop\"\n");
                sb_add(&tb, "echo \"Installed "); sb_add(&tb, base); sb_add(&tb, ". Start it from your app menu, or run: "); sb_add(&tb, base); sb_add(&tb, "\"\n");
                inst = sb_take(&tb); inst_n = tb.n;
                strncpy(te[0].name, base, sizeof(te[0].name) - 1); te[0].name[sizeof(te[0].name) - 1] = 0; te[0].mode = 0755; te[0].data = all; te[0].len = lnx_n + pay_n;
                strcpy(te[1].name, "install.sh"); te[1].mode = 0755; te[1].data = (const unsigned char *)inst; te[1].len = inst_n;
                strcpy(te[2].name, "README.txt"); te[2].mode = 0644;
                { SB rd; sb_init(&rd);
                  sb_add(&rd, "RealScript Linux app: "); sb_add(&rd, base); sb_add(&rd, "\n\n1. Unpack:  tar xzf "); sb_add(&rd, base); sb_add(&rd, "-linux.tar.gz\n2. Install: sh install.sh\n3. Start:   "); sb_add(&rd, base); sb_add(&rd, "   (or use your app menu)\n\nThe app opens in a Chromium/Chrome/Edge app window. If none is found, it opens the page in your normal browser.\n");
                  te[2].data = (const unsigned char *)rd.s; te[2].len = rd.n; tar_gz_build(&tg, te, 3); }
                w = write_bin(f_tar, (const unsigned char *)tg.s, tg.n);
                printf(w ? "  OK   Linux package:      %s\n" : "  FAIL Linux package:      %s\n", f_tar);
                if (!w) ok = 0;
                free(all);
            }
        }
    }
    (void)compiler_dir;

    /* APK */
    if (build_apk(f_apk, compiler_dir, html, appname, pkgname)) printf("  OK   Android APK:        %s\n", f_apk);
    else ok = 0;

    printf("\n%s\n", ok ? "Done. The app files are in:" : "Done, with some problems. Look above. Folder:");
    printf("  %s\n", outdir);
    if (native_game) printf("\nWindows: open the .exe. It runs on its own in its own window. No browser is needed.\n");
    else printf("\nWindows: open the .exe, or run the _Setup.exe to install it with shortcuts.\n");
    printf("Linux:   tar xzf the tar.gz file, then run: sh install.sh\n");
    printf("Android: copy the .apk file to your phone and open it.\n");
    return ok ? 0 : 1;
}
