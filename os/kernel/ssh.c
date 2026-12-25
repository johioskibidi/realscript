/* ROS (RealOS) SSH-2.0 server: diffie-hellman-group14-sha256, rsa-sha2-256 host key,
   aes128-ctr + hmac-sha2-256, "none"/"password" login, session shell on the ROS terminal. */
#include "os.h"
#include "sshkey.h"

/* ---------------- SHA-256 ---------------- */
struct Sha256 { u32 h[8]; u32 len_lo, len_hi; u8 buf[64]; int n; };
static const u32 sha_k[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};
static u32 rotr(u32 x, int n) { return (x >> n) | (x << (32 - n)); }
static void sha256_block(struct Sha256 *s, const u8 *p) {
    u32 w[64], a, b, c, d, e, f, g, h, t1, t2;
    int i;
    for (i = 0; i < 16; i++) w[i] = ((u32)p[i * 4] << 24) | ((u32)p[i * 4 + 1] << 16) | ((u32)p[i * 4 + 2] << 8) | p[i * 4 + 3];
    for (i = 16; i < 64; i++) {
        u32 s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
        u32 s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    a = s->h[0]; b = s->h[1]; c = s->h[2]; d = s->h[3]; e = s->h[4]; f = s->h[5]; g = s->h[6]; h = s->h[7];
    for (i = 0; i < 64; i++) {
        u32 S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
        u32 ch = (e & f) ^ ((~e) & g);
        u32 S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
        u32 maj = (a & b) ^ (a & c) ^ (b & c);
        t1 = h + S1 + ch + sha_k[i] + w[i];
        t2 = S0 + maj;
        h = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    s->h[0] += a; s->h[1] += b; s->h[2] += c; s->h[3] += d; s->h[4] += e; s->h[5] += f; s->h[6] += g; s->h[7] += h;
}
static void sha256_init(struct Sha256 *s) {
    s->h[0] = 0x6a09e667; s->h[1] = 0xbb67ae85; s->h[2] = 0x3c6ef372; s->h[3] = 0xa54ff53a;
    s->h[4] = 0x510e527f; s->h[5] = 0x9b05688c; s->h[6] = 0x1f83d9ab; s->h[7] = 0x5be0cd19;
    s->len_lo = s->len_hi = 0; s->n = 0;
}
static void sha256_update(struct Sha256 *s, const void *data, int len) {
    const u8 *p = (const u8 *)data;
    u32 add = (u32)len;
    s->len_hi += (s->len_lo + add < s->len_lo) ? 1 : 0;
    s->len_lo += add;
    while (len > 0) {
        int take = 64 - s->n;
        if (take > len) take = len;
        memcpy(s->buf + s->n, p, (u32)take);
        s->n += take; p += take; len -= take;
        if (s->n == 64) { sha256_block(s, s->buf); s->n = 0; }
    }
}
static void sha256_final(struct Sha256 *s, u8 out[32]) {
    u64 bits = ((u64)s->len_hi << 32) | s->len_lo;
    u8 pad[8];
    int i;
    bits <<= 3;
    for (i = 0; i < 8; i++) pad[i] = (u8)(bits >> (56 - i * 8));
    sha256_update(s, "\x80", 1);
    while (s->n != 56) sha256_update(s, "\x00", 1);
    { u32 lo = s->len_lo, hi = s->len_hi; sha256_update(s, pad, 8); s->len_lo = lo; s->len_hi = hi; }
    for (i = 0; i < 8; i++) {
        out[i * 4] = (u8)(s->h[i] >> 24); out[i * 4 + 1] = (u8)(s->h[i] >> 16);
        out[i * 4 + 2] = (u8)(s->h[i] >> 8); out[i * 4 + 3] = (u8)s->h[i];
    }
}
static void hmac_sha256(const u8 *key, int klen, const u8 *data, int dlen, u8 out[32]) {
    u8 k[64], tmp[32], pad[64];
    struct Sha256 s;
    int i;
    memset(k, 0, 64);
    if (klen > 64) { sha256_init(&s); sha256_update(&s, key, klen); sha256_final(&s, tmp); memcpy(k, tmp, 32); }
    else memcpy(k, key, (u32)klen);
    for (i = 0; i < 64; i++) pad[i] = (u8)(k[i] ^ 0x36);
    sha256_init(&s); sha256_update(&s, pad, 64); sha256_update(&s, data, dlen); sha256_final(&s, tmp);
    for (i = 0; i < 64; i++) pad[i] = (u8)(k[i] ^ 0x5c);
    sha256_init(&s); sha256_update(&s, pad, 64); sha256_update(&s, tmp, 32); sha256_final(&s, out);
}

/* ---------------- AES-128 (encrypt block, used in CTR mode) ---------------- */
static const u8 aes_sbox[256] = {
    0x63,0x7c,0x77,0x7b,0xf2,0x6b,0x6f,0xc5,0x30,0x01,0x67,0x2b,0xfe,0xd7,0xab,0x76,
    0xca,0x82,0xc9,0x7d,0xfa,0x59,0x47,0xf0,0xad,0xd4,0xa2,0xaf,0x9c,0xa4,0x72,0xc0,
    0xb7,0xfd,0x93,0x26,0x36,0x3f,0xf7,0xcc,0x34,0xa5,0xe5,0xf1,0x71,0xd8,0x31,0x15,
    0x04,0xc7,0x23,0xc3,0x18,0x96,0x05,0x9a,0x07,0x12,0x80,0xe2,0xeb,0x27,0xb2,0x75,
    0x09,0x83,0x2c,0x1a,0x1b,0x6e,0x5a,0xa0,0x52,0x3b,0xd6,0xb3,0x29,0xe3,0x2f,0x84,
    0x53,0xd1,0x00,0xed,0x20,0xfc,0xb1,0x5b,0x6a,0xcb,0xbe,0x39,0x4a,0x4c,0x58,0xcf,
    0xd0,0xef,0xaa,0xfb,0x43,0x4d,0x33,0x85,0x45,0xf9,0x02,0x7f,0x50,0x3c,0x9f,0xa8,
    0x51,0xa3,0x40,0x8f,0x92,0x9d,0x38,0xf5,0xbc,0xb6,0xda,0x21,0x10,0xff,0xf3,0xd2,
    0xcd,0x0c,0x13,0xec,0x5f,0x97,0x44,0x17,0xc4,0xa7,0x7e,0x3d,0x64,0x5d,0x19,0x73,
    0x60,0x81,0x4f,0xdc,0x22,0x2a,0x90,0x88,0x46,0xee,0xb8,0x14,0xde,0x5e,0x0b,0xdb,
    0xe0,0x32,0x3a,0x0a,0x49,0x06,0x24,0x5c,0xc2,0xd3,0xac,0x62,0x91,0x95,0xe4,0x79,
    0xe7,0xc8,0x37,0x6d,0x8d,0xd5,0x4e,0xa9,0x6c,0x56,0xf4,0xea,0x65,0x7a,0xae,0x08,
    0xba,0x78,0x25,0x2e,0x1c,0xa6,0xb4,0xc6,0xe8,0xdd,0x74,0x1f,0x4b,0xbd,0x8b,0x8a,
    0x70,0x3e,0xb5,0x66,0x48,0x03,0xf6,0x0e,0x61,0x35,0x57,0xb9,0x86,0xc1,0x1d,0x9e,
    0xe1,0xf8,0x98,0x11,0x69,0xd9,0x8e,0x94,0x9b,0x1e,0x87,0xe9,0xce,0x55,0x28,0xdf,
    0x8c,0xa1,0x89,0x0d,0xbf,0xe6,0x42,0x68,0x41,0x99,0x2d,0x0f,0xb0,0x54,0xbb,0x16
};
static u8 xtime(u8 x) { return (u8)((x << 1) ^ ((x & 0x80) ? 0x1b : 0)); }
struct Aes { u8 rk[176]; };
static void aes_init(struct Aes *a, const u8 key[16]) {
    static const u8 rcon[10] = { 1,2,4,8,16,32,64,128,27,54 };
    int i, r;
    u8 t[4];
    memcpy(a->rk, key, 16);
    for (i = 4; i < 44; i++) {
        t[0] = a->rk[(i - 1) * 4]; t[1] = a->rk[(i - 1) * 4 + 1]; t[2] = a->rk[(i - 1) * 4 + 2]; t[3] = a->rk[(i - 1) * 4 + 3];
        if (i % 4 == 0) {
            u8 x = t[0]; t[0] = aes_sbox[t[1]] ^ rcon[i / 4 - 1]; t[1] = aes_sbox[t[2]]; t[2] = aes_sbox[t[3]]; t[3] = aes_sbox[x];
        }
        for (r = 0; r < 4; r++) a->rk[i * 4 + r] = (u8)(a->rk[(i - 4) * 4 + r] ^ t[r]);
    }
}
static void aes_encrypt(const struct Aes *a, const u8 in[16], u8 out[16]) {
    u8 s[16], t[16];
    int r, i, c;
    memcpy(s, in, 16);
    for (i = 0; i < 16; i++) s[i] ^= a->rk[i];
    for (r = 1; r <= 10; r++) {
        for (i = 0; i < 16; i++) s[i] = aes_sbox[s[i]];
        /* ShiftRows: state is column-major */
        t[0] = s[0]; t[1] = s[5]; t[2] = s[10]; t[3] = s[15];
        t[4] = s[4]; t[5] = s[9]; t[6] = s[14]; t[7] = s[3];
        t[8] = s[8]; t[9] = s[13]; t[10] = s[2]; t[11] = s[7];
        t[12] = s[12]; t[13] = s[1]; t[14] = s[6]; t[15] = s[11];
        if (r < 10) {
            for (c = 0; c < 4; c++) {
                u8 x0 = t[c * 4], x1 = t[c * 4 + 1], x2 = t[c * 4 + 2], x3 = t[c * 4 + 3];
                u8 all = (u8)(x0 ^ x1 ^ x2 ^ x3);
                s[c * 4] = (u8)(x0 ^ all ^ xtime((u8)(x0 ^ x1)));
                s[c * 4 + 1] = (u8)(x1 ^ all ^ xtime((u8)(x1 ^ x2)));
                s[c * 4 + 2] = (u8)(x2 ^ all ^ xtime((u8)(x2 ^ x3)));
                s[c * 4 + 3] = (u8)(x3 ^ all ^ xtime((u8)(x3 ^ x0)));
            }
        } else memcpy(s, t, 16);
        for (i = 0; i < 16; i++) s[i] ^= a->rk[r * 16 + i];
    }
    memcpy(out, s, 16);
}
struct Ctr { struct Aes aes; u8 iv[16]; };
static void ctr_init(struct Ctr *c, const u8 key[16], const u8 iv[16]) { aes_init(&c->aes, key); memcpy(c->iv, iv, 16); }
static void ctr_xor(struct Ctr *c, u8 *data, int len) {
    u8 ks[16];
    int pos = 0, i;
    while (pos < len) {
        int take = len - pos;
        if (take > 16) take = 16;
        aes_encrypt(&c->aes, c->iv, ks);
        for (i = 0; i < take; i++) data[pos + i] ^= ks[i];
        pos += take;
        for (i = 15; i >= 0; i--) { c->iv[i]++; if (c->iv[i]) break; }
    }
}

/* ---------------- big integer (Montgomery modexp, max 2112 bits) ---------------- */
#define BL 66
struct Mont { u32 n[BL]; int L; u32 n0inv; u32 r2[BL]; u32 one[BL]; };
static int bn_hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
static void bn_from_hex(const char *hex, u32 *out) {
    int len = (int)strlen(hex), i;
    memset(out, 0, BL * 4);
    for (i = 0; i < len; i++) {
        int nib = bn_hexval(hex[len - 1 - i]);
        if (nib < 0) break;
        out[i / 8] |= (u32)nib << ((i % 8) * 4);
    }
}
static void bn_from_be(const u8 *b, int len, u32 *out) {
    int i;
    memset(out, 0, BL * 4);
    for (i = 0; i < len && i < BL * 4; i++) {
        int bitpos = i * 8;
        out[bitpos / 32] |= (u32)b[len - 1 - i] << (bitpos % 32);
    }
}
static void bn_to_be(const u32 *a, u8 *out, int len) {
    int i;
    for (i = 0; i < len; i++) {
        int bitpos = i * 8;
        out[len - 1 - i] = (u8)(a[bitpos / 32] >> (bitpos % 32));
    }
}
static int bn_cmp(const u32 *a, const u32 *b, int L) {
    int i;
    for (i = L - 1; i >= 0; i--) { if (a[i] != b[i]) return a[i] > b[i] ? 1 : -1; }
    return 0;
}
static void bn_sub(u32 *a, const u32 *b, int L) {
    u64 borrow = 0;
    int i;
    for (i = 0; i < L; i++) {
        u64 d = (u64)a[i] - b[i] - borrow;
        a[i] = (u32)d; borrow = (d >> 63) & 1;
    }
}
static void bn_double_mod(u32 *x, const u32 *n, int L) {
    u32 carry = 0;
    int i;
    for (i = 0; i < L; i++) { u32 nc = x[i] >> 31; x[i] = (x[i] << 1) | carry; carry = nc; }
    if (carry || bn_cmp(x, n, L) >= 0) bn_sub(x, n, L);
}
static void mont_init(struct Mont *m, const u32 *n, int L) {
    u32 inv = 1;
    int i, k;
    memset(m, 0, sizeof(*m));
    m->L = L;
    memcpy(m->n, n, (u32)L * 4);
    for (i = 0; i < 5; i++) inv *= 2u - n[0] * inv;
    m->n0inv = (u32)(0u - inv);
    /* R = 2^(32L) mod n, R2 = R^2 mod n, 1Mont = R mod n */
    memset(m->one, 0, BL * 4);
    m->one[0] = 1;
    memset(m->r2, 0, BL * 4);
    m->r2[0] = 1;
    for (k = 0; k < 32 * L; k++) bn_double_mod(m->r2, n, L);       /* R mod n */
    memcpy(m->one, m->r2, (u32)L * 4);
    for (k = 0; k < 32 * L; k++) bn_double_mod(m->r2, n, L);       /* R^2 mod n */
}
static void mont_mul(const struct Mont *m, const u32 *a, const u32 *b, u32 *out) {
    u32 t[BL + 2];
    int i, j, L = m->L;
    memset(t, 0, sizeof(t));
    for (i = 0; i < L; i++) {
        u64 c = 0, s;
        u32 mm;
        for (j = 0; j < L; j++) {
            s = (u64)t[j] + (u64)a[j] * b[i] + c;
            t[j] = (u32)s; c = s >> 32;
        }
        s = (u64)t[L] + c; t[L] = (u32)s; t[L + 1] = (u32)(s >> 32);
        mm = t[0] * m->n0inv;
        c = 0;
        for (j = 0; j < L; j++) {
            s = (u64)t[j] + (u64)mm * m->n[j] + c;
            if (j > 0) t[j - 1] = (u32)s;
            c = s >> 32;
        }
        s = (u64)t[L] + c;
        t[L - 1] = (u32)s;
        t[L] = t[L + 1] + (u32)(s >> 32);
        t[L + 1] = 0;
    }
    if (t[L] || bn_cmp(t, m->n, L) >= 0) bn_sub(t, m->n, L);
    memcpy(out, t, (u32)L * 4);
    memset(out + L, 0, (u32)(BL - L) * 4);
}
/* out = base^exp mod n. exp has elen bytes (big endian), base is L limbs (< n). */
static void bn_modexp(const u32 *base, const u8 *exp, int elen, const struct Mont *m, u32 *out) {
    u32 res[BL], bm[BL];
    int i, bit;
    mont_mul(m, base, m->r2, bm);
    memcpy(res, m->one, (u32)BL * 4);
    for (i = 0; i < elen; i++) {
        for (bit = 7; bit >= 0; bit--) {
            mont_mul(m, res, res, res);
            if ((exp[i] >> bit) & 1) mont_mul(m, res, bm, res);
        }
    }
    memset(bm, 0, sizeof(bm));
    bm[0] = 1;
    mont_mul(m, res, bm, out);
}

/* ---------------- SSH helpers ---------------- */
#define SSH_MAXBUF 4096
struct Wbuf { u8 *p; int n, cap; };
static void wb_u8(struct Wbuf *w, u8 v) { if (w->n < w->cap) w->p[w->n++] = v; }
static void wb_u32(struct Wbuf *w, u32 v) { wb_u8(w, (u8)(v >> 24)); wb_u8(w, (u8)(v >> 16)); wb_u8(w, (u8)(v >> 8)); wb_u8(w, (u8)v); }
static void wb_raw(struct Wbuf *w, const void *d, int n) {
    const u8 *p = (const u8 *)d; int i;
    for (i = 0; i < n; i++) wb_u8(w, p[i]);
}
static void wb_str(struct Wbuf *w, const void *d, int n) { wb_u32(w, (u32)n); wb_raw(w, d, n); }
static void wb_cstr(struct Wbuf *w, const char *s) { wb_str(w, s, (int)strlen(s)); }
/* mpint from big-endian fixed bytes */
static void wb_mpint(struct Wbuf *w, const u8 *be, int len) {
    int i = 0;
    while (i < len && be[i] == 0) i++;
    if (i == len) { wb_u32(w, 0); return; }
    if (be[i] & 0x80) { wb_u32(w, (u32)(len - i + 1)); wb_u8(w, 0); wb_raw(w, be + i, len - i); }
    else { wb_u32(w, (u32)(len - i)); wb_raw(w, be + i, len - i); }
}
static u32 rd_u32(const u8 *p) { return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3]; }
static void rng_bytes(u8 *out, int n) {
    int i;
    for (i = 0; i < n; i++) out[i] = (u8)(random_u32() >> ((i % 4) * 8));
}

struct SshSess {
    int used, conn, state, tx_enc, rx_enc, rx_key_pending;
    u32 seq_c2s, seq_s2c;
    struct Ctr c_tx, c_rx;
    u8 mac_c2s[32], mac_s2c[32];
    u8 session_id[32];
    u8 rxraw[SSH_MAXBUF], rxplain[SSH_MAXBUF];
    int rxraw_n, rxplain_n;
    u8 banner_done;
    u8 ic[2200]; int ic_len;
    u8 is[600]; int is_len;
    int sid_set, last_cr;
    u8 k_mpint[300]; int k_len;
    u8 h[32];
    u32 chan_remote;
    char line[220]; int linelen;
    int shell;
    int last_sent_prompt;
};
static struct SshSess S;
static int ssh_on;

int ssh_enabled(void) { return ssh_on; }
static void ssh_session_close(void) {
    if (S.used && S.conn >= 0) tcp_close(S.conn);
    memset(&S, 0, sizeof(S));
    S.conn = -1;
}
void ssh_stop(void) {
    if (S.used) ssh_session_close();
    tcp_unlisten(22);
    ssh_on = 0;
}
int ssh_start(void) {
    if (!net_init()) return 0;
    if (!net_dhcp()) { /* keep the built-in address */ }
    tcp_listen(22);
    if (!S.used) memset(&S, 0, sizeof(S)), S.conn = -1;
    ssh_on = 1;
    return 1;
}

static void ssh_send_raw(const u8 *data, int len) {
    if (S.conn >= 0) tcp_write(S.conn, data, len);
}
static void ssh_send_packet(const u8 *payload, int plen) {
    u8 pkt[1600], out[1700], mac[32], seqb[4];
    int padlen = 16 - ((5 + plen) % 16);
    int total, i;
    if (padlen < 4) padlen += 16;
    total = 4 + 1 + plen + padlen;
    pkt[0] = (u8)((1 + plen + padlen) >> 24); pkt[1] = (u8)((1 + plen + padlen) >> 16);
    pkt[2] = (u8)((1 + plen + padlen) >> 8); pkt[3] = (u8)(1 + plen + padlen);
    pkt[4] = (u8)padlen;
    memcpy(pkt + 5, payload, (u32)plen);
    rng_bytes(pkt + 5 + plen, padlen);
    if (S.tx_enc) {
        seqb[0] = (u8)(S.seq_s2c >> 24); seqb[1] = (u8)(S.seq_s2c >> 16); seqb[2] = (u8)(S.seq_s2c >> 8); seqb[3] = (u8)S.seq_s2c;
        {
            u8 *tmp = (u8 *)kmalloc((u32)total + 4);
            memcpy(tmp, seqb, 4); memcpy(tmp + 4, pkt, (u32)total);
            hmac_sha256(S.mac_s2c, 32, tmp, total + 4, mac);
            kfree(tmp);
        }
        memcpy(out, pkt, (u32)total);
        ctr_xor(&S.c_tx, out, total);
        memcpy(out + total, mac, 32);
        ssh_send_raw(out, total + 32);
    } else {
        ssh_send_raw(pkt, total);
    }
    S.seq_s2c++;
    (void)i;
}
static void ssh_send_simple(int msg) { u8 b[1]; b[0] = (u8)msg; ssh_send_packet(b, 1); }
static void ssh_send_channel_data(const char *text, int len) {
    u8 p[1200]; struct Wbuf w = { p, 0, (int)sizeof(p) };
    if (!S.shell || S.chan_remote == 0xFFFFFFFFu) return;
    wb_u32(&w, S.chan_remote);
    wb_str(&w, text, len);
    { u8 q[1250]; q[0] = 94; memcpy(q + 1, p, (u32)w.n); ssh_send_packet(q, w.n + 1); }
}
static void ssh_send_text(const char *s) {
    int len = (int)strlen(s), off = 0;
    while (off < len) {
        int chunk = len - off;
        if (chunk > 800) chunk = 800;
        ssh_send_channel_data(s + off, chunk);
        off += chunk;
    }
}
static void ssh_send_text_crlf(const char *s) {
    char out[1000]; int i, n = 0;
    for (i = 0; s[i]; i++) {
        if (s[i] == '\n') { if (n < 990) out[n++] = '\r'; if (n < 990) out[n++] = '\n'; }
        else if (s[i] != '\r' && n < 990) out[n++] = s[i];
        if (n > 900) { out[n] = 0; ssh_send_text(out); n = 0; }
    }
    out[n] = 0;
    if (n) ssh_send_text(out);
}
static void ssh_prompt(void) {
    char p[80];
    if (g_drive == 1) ksnprintf(p, sizeof(p), "ros@%s:D:\\> ", ROS_HOST);
    else ksnprintf(p, sizeof(p), "ros@%s:~$ ", ROS_HOST);
    ssh_send_text(p);
}

/* Pull one 16-byte ciphertext block from rxraw into rxplain and decrypt it. */
static int ssh_dec_block(void) {
    if (S.rxraw_n < 16 || S.rxplain_n + 16 > SSH_MAXBUF) return 0;
    memcpy(S.rxplain + S.rxplain_n, S.rxraw, 16);
    ctr_xor(&S.c_rx, S.rxplain + S.rxplain_n, 16);
    S.rxplain_n += 16;
    memmove(S.rxraw, S.rxraw + 16, (u32)(S.rxraw_n - 16));
    S.rxraw_n -= 16;
    return 1;
}
/* Receive bytes from TCP into rxraw / rxplain. */
static void ssh_feed(void) {
    u8 tmp[512];
    int n = tcp_read(S.conn, tmp, sizeof(tmp)), i;
    if (n <= 0) return;
    if (S.rx_enc) {
        for (i = 0; i < n; i++) if (S.rxraw_n < SSH_MAXBUF) S.rxraw[S.rxraw_n++] = tmp[i];
    } else {
        for (i = 0; i < n; i++) if (S.rxplain_n < SSH_MAXBUF) S.rxplain[S.rxplain_n++] = tmp[i];
    }
}
static void ssh_consume(int n) {
    if (n <= 0) return;
    if (n > S.rxplain_n) n = S.rxplain_n;
    memmove(S.rxplain, S.rxplain + n, (u32)(S.rxplain_n - n));
    S.rxplain_n -= n;
}
static int ssh_next_packet(u8 *payload, int *plen) {
    u32 pktlen;
    int total, padlen;
    if (S.rx_enc) {
        if (S.rxplain_n < 4) { if (!ssh_dec_block()) return 0; }
        pktlen = rd_u32(S.rxplain);
        if (pktlen < 2 || pktlen > 3000) { return -1; }
        total = 4 + (int)pktlen;
        if ((total & 15) != 0) { return -1; }
        while (S.rxplain_n < total) { if (!ssh_dec_block()) return 0; }
        if (S.rxraw_n < 32) return 0;
        {
            u8 mac[32], seqb[4], *tmp;
            seqb[0] = (u8)(S.seq_c2s >> 24); seqb[1] = (u8)(S.seq_c2s >> 16); seqb[2] = (u8)(S.seq_c2s >> 8); seqb[3] = (u8)S.seq_c2s;
            tmp = (u8 *)kmalloc((u32)total + 4);
            memcpy(tmp, seqb, 4); memcpy(tmp + 4, S.rxplain, (u32)total);
            hmac_sha256(S.mac_c2s, 32, tmp, total + 4, mac);
            kfree(tmp);
            if (memcmp(mac, S.rxraw, 32) != 0) { return -1; }
        }
    } else {
        if (S.rxplain_n < 4) return 0;
        pktlen = rd_u32(S.rxplain);
        if (pktlen < 2 || pktlen > 3000) { return -1; }
        total = 4 + (int)pktlen;
        if (S.rxplain_n < total) return 0;
    }
    padlen = S.rxplain[4];
    if (padlen < 0 || 1 + padlen > (int)pktlen) { return -1; }
    *plen = (int)pktlen - 1 - padlen;
    if (*plen > 2000) { return -1; }
    memcpy(payload, S.rxplain + 5, (u32)*plen);
    ssh_consume(total);
    if (S.rx_enc) {
        if (S.rxraw_n >= 32) { memmove(S.rxraw, S.rxraw + 32, (u32)(S.rxraw_n - 32)); S.rxraw_n -= 32; }
    }
    S.seq_c2s++;
    return 1;
}

/* Build the RSA-sha2-256 signature over H. */
static int ssh_rsa_sign(const u8 h[32], u8 sig[256]) {
    static const u8 di[19] = { 0x30,0x31,0x30,0x0d,0x06,0x09,0x60,0x86,0x48,0x01,0x65,0x03,0x04,0x02,0x01,0x05,0x00,0x04,0x20 };
    u8 em[256], dbe[256];
    u32 n[BL], d[BL], b[BL], out[BL];
    struct Mont m;
    int i;
    bn_from_hex(SSH_RSA_N, n);
    bn_from_hex(SSH_RSA_D, d);
    bn_to_be(d, dbe, 256);
    em[0] = 0; em[1] = 1;
    for (i = 2; i < 204; i++) em[i] = 0xFF;
    em[204] = 0;
    memcpy(em + 205, di, 19);
    { struct Sha256 sh; u8 hh[32]; sha256_init(&sh); sha256_update(&sh, h, 32); sha256_final(&sh, hh); memcpy(em + 224, hh, 32); }
    mont_init(&m, n, 64);
    bn_from_be(em, 256, b);
    bn_modexp(b, dbe, 256, &m, out);
    bn_to_be(out, sig, 256);
    return 1;
}

/* Handle KEXDH_INIT: compute f, K, H, signature and send the reply. */
static void ssh_do_kex(const u8 *e_mpint, int e_mp_len) {
    u8 x[32], f_be[256], k_be[256];
    u32 p[BL], e_bn[BL], f_bn[BL], k_bn[BL], g_bn[BL], out[BL];
    struct Mont m;
    static const char *vs = "SSH-2.0-ROS_1.0.0";
    u8 ks[400];
    struct Wbuf kw;
    u8 sig[256];
    u8 hb[32];
    struct Sha256 sh;
    u8 kexp[300]; int kexp_n = 0;
    int i;
    bn_from_hex(SSH_DH_P, p);
    mont_init(&m, p, 64);
    rng_bytes(x, 32);
    x[0] &= 0x7F; if (x[0] == 0) x[0] = 1;
    memset(g_bn, 0, sizeof(g_bn)); g_bn[0] = 2;
    bn_modexp(g_bn, x, 32, &m, f_bn);
    bn_to_be(f_bn, f_be, 256);
    bn_from_be(e_mpint, e_mp_len, e_bn);
    bn_modexp(e_bn, x, 32, &m, k_bn);
    bn_to_be(k_bn, k_be, 256);
    i = 0; while (i < 256 && k_be[i] == 0) i++;
    if (i == 256) kexp[kexp_n++] = 0;
    else if (k_be[i] & 0x80) { kexp[kexp_n++] = 0; for (; i < 256; i++) kexp[kexp_n++] = k_be[i]; }
    else for (; i < 256; i++) kexp[kexp_n++] = k_be[i];
    S.k_len = kexp_n; memcpy(S.k_mpint, kexp, (u32)kexp_n);
    /* host key blob: ssh-rsa, e = 65537, n */
    kw.p = ks; kw.n = 0; kw.cap = (int)sizeof(ks);
    wb_cstr(&kw, "ssh-rsa");
    { u8 e65537[3] = { 1, 0, 1 }; wb_mpint(&kw, e65537, 3); }
    {
        u8 nbe[256]; u32 nbn[BL];
        bn_from_hex(SSH_RSA_N, nbn);
        bn_to_be(nbn, nbe, 256);
        wb_mpint(&kw, nbe, 256);
    }
    /* exchange hash H = SHA256(V_C, V_S, I_C, I_S, K_S, e, f, K) */
    sha256_init(&sh);
    {
        u8 tmp[4096]; struct Wbuf w;
        w.p = tmp; w.n = 0; w.cap = (int)sizeof(tmp);
        wb_str(&w, S.line, (int)strlen(S.line));
        wb_str(&w, vs, (int)strlen(vs));
        wb_str(&w, S.ic, S.ic_len);
        wb_str(&w, S.is, S.is_len);
        wb_str(&w, ks, kw.n);
        wb_mpint(&w, e_mpint, e_mp_len);
        wb_mpint(&w, f_be, 256);
        wb_str(&w, kexp, kexp_n);
        sha256_update(&sh, tmp, w.n);
    }
    sha256_final(&sh, hb);
    memcpy(S.h, hb, 32);
    if (!S.sid_set) { memcpy(S.session_id, hb, 32); S.sid_set = 1; }
    ssh_rsa_sign(hb, sig);
    {
        u8 kexreply[1200]; struct Wbuf w;
        u8 sigblob[300]; struct Wbuf sw;
        sw.p = sigblob; sw.n = 0; sw.cap = (int)sizeof(sigblob);
        w.p = kexreply; w.n = 0; w.cap = (int)sizeof(kexreply);
        wb_cstr(&sw, "rsa-sha2-256");
        wb_str(&sw, sig, 256);
        wb_u8(&w, 31);
        wb_str(&w, ks, kw.n);
        wb_mpint(&w, f_be, 256);
        wb_str(&w, sigblob, sw.n);
        ssh_send_packet(kexreply, w.n);
    }
}

static void ssh_derive(const char *letter, u8 out[32]) {
    struct Sha256 sh;
    u8 one = 0;
    u8 kl[4];
    kl[0] = (u8)(S.k_len >> 24); kl[1] = (u8)(S.k_len >> 16); kl[2] = (u8)(S.k_len >> 8); kl[3] = (u8)S.k_len;
    sha256_init(&sh);
    sha256_update(&sh, kl, 4);
    sha256_update(&sh, S.k_mpint, S.k_len);
    sha256_update(&sh, S.h, 32);
    sha256_update(&sh, letter, 1);
    sha256_update(&sh, S.session_id, 32);
    sha256_final(&sh, out);
    (void)one;
}
static void ssh_enable_keys(void) {
    u8 a[32], c[32], e[32], b[32], d[32], f[32];
    u8 kc[16], ks[16], m1[32], m2[32];
    u8 ivc[16], ivs[16];
    ssh_derive("A", a); ssh_derive("C", c); ssh_derive("E", e);
    ssh_derive("B", b); ssh_derive("D", d); ssh_derive("F", f);
    memcpy(ivc, a, 16); memcpy(kc, c, 16); memcpy(m1, e, 32);
    memcpy(ivs, b, 16); memcpy(ks, d, 16); memcpy(m2, f, 32);
    ctr_init(&S.c_rx, kc, ivc); ctr_init(&S.c_tx, ks, ivs);
    memcpy(S.mac_c2s, m1, 32); memcpy(S.mac_s2c, m2, 32);
}
/* client protocol list has our algorithms? */
static int contains_ci(const u8 *hay, int hlen, const char *needle) {
    int nl = (int)strlen(needle), i;
    for (i = 0; i + nl <= hlen; i++) if (memcmp(hay + i, needle, (u32)nl) == 0) return 1;
    return 0;
}
static int ssh_kexinit_ok(const u8 *p, int n) {
    int pos = 17, k;   /* msg + 16 cookie */
    for (k = 0; k < 10; k++) {
        u32 l;
        if (pos + 4 > n) return 0;
        l = rd_u32(p + pos); pos += 4;
        if (pos + (int)l > n) return 0;
        if (k == 0 && !contains_ci(p + pos, (int)l, "diffie-hellman-group14-sha256")) return 0;
        if (k == 1 && !contains_ci(p + pos, (int)l, "rsa-sha2-256")) return 0;
        if (k == 2 && !contains_ci(p + pos, (int)l, "aes128-ctr")) return 0;
        if (k == 3 && !contains_ci(p + pos, (int)l, "aes128-ctr")) return 0;
        if (k == 4 && !contains_ci(p + pos, (int)l, "hmac-sha2-256")) return 0;
        if (k == 5 && !contains_ci(p + pos, (int)l, "hmac-sha2-256")) return 0;
        pos += (int)l;
    }
    return 1;
}
static void ssh_build_kexinit(u8 *out, int *outlen) {
    struct Wbuf w;
    u8 ck[16];
    out[0] = 20;
    w.p = out; w.n = 1; w.cap = 600;
    rng_bytes(ck, 16); wb_raw(&w, ck, 16);
    wb_cstr(&w, "diffie-hellman-group14-sha256");
    wb_cstr(&w, "rsa-sha2-256");
    wb_cstr(&w, "aes128-ctr"); wb_cstr(&w, "aes128-ctr");
    wb_cstr(&w, "hmac-sha2-256"); wb_cstr(&w, "hmac-sha2-256");
    wb_cstr(&w, "none"); wb_cstr(&w, "none");
    wb_cstr(&w, ""); wb_cstr(&w, "");
    wb_u8(&w, 0); wb_u32(&w, 0);
    *outlen = w.n;
}

static void ssh_run_cmd(const char *cmd) {
    char out[3000];
    int n, i;
    char *p;
    if (!cmd || !cmd[0]) return;
    if (streq(cmd, "exit") || streq(cmd, "logout")) {
        u8 b[32]; struct Wbuf w = { b, 0, (int)sizeof(b) };
        wb_u8(&w, 96); wb_u32(&w, S.chan_remote); ssh_send_packet(b, w.n);
        w.n = 0; wb_u8(&w, 98); wb_u32(&w, S.chan_remote); wb_cstr(&w, "exit-status"); wb_u8(&w, 0); wb_u32(&w, 0); ssh_send_packet(b, w.n);
        w.n = 0; wb_u8(&w, 97); wb_u32(&w, S.chan_remote); ssh_send_packet(b, w.n);
        ssh_session_close();
        return;
    }
    term_exec_capture(cmd, out, sizeof(out));
    n = (int)strlen(out);
    /* drop the extra newline term_out adds after each line if doubled */
    for (i = 0; i < n; i++) if (out[i] == '\n' && i + 1 < n && out[i + 1] == '\n') { memmove(out + i + 1, out + i + 2, (u32)(n - i - 2)); n--; out[n] = 0; }
    if (n > 0) ssh_send_text_crlf(out);
    (void)p;
    ssh_send_text("\r\n"); ssh_prompt();
}
static void ssh_channel_input(const u8 *d, int n) {
    int i;
    for (i = 0; i < n; i++) {
        u8 ch = d[i];
        if (ch == '\r' || ch == '\n') {
            if (ch == '\n' && S.last_cr) { S.last_cr = 0; continue; }
            S.last_cr = (ch == '\r') ? 1 : 0;
            ssh_send_text("\r\n");
            S.line[S.linelen] = 0;
            S.linelen = 0;
            if (S.line[0]) ssh_run_cmd(S.line);
            else ssh_prompt();
            if (!S.used) return;
        } else if (ch == 3) {
            ssh_send_text("^C\r\n"); S.linelen = 0; ssh_prompt();
        } else if (ch == 127 || ch == 8) {
            S.last_cr = 0;
            if (S.linelen > 0) { S.linelen--; S.line[S.linelen] = 0; ssh_send_text("\b \b"); }
        } else if (ch >= 32 && ch < 127) {
            S.last_cr = 0;
            if (S.linelen < 200) { S.line[S.linelen++] = (char)ch; ssh_send_channel_data((const char *)&ch, 1); }
        }
    }
}

static void ssh_handle_packet(u8 *p, int n) {
    u8 msg;
    if (!S.used || n < 1) return;
    msg = p[0];
    if (msg == 1 || msg == 2 || msg == 4) return;
    if (S.state == 1) {
        if (msg != 20) return;
        if (!ssh_kexinit_ok(p, n)) { ssh_send_simple(3); ssh_session_close(); return; }
        S.ic_len = n; memcpy(S.ic, p, (u32)n);
        {
            int kl = 0;
            ssh_build_kexinit(S.is, &kl);
            S.is_len = kl;
            ssh_send_packet(S.is, kl);
        }
        S.state = 2;
        return;
    }
    if (S.state == 2) {
        if (msg == 30 && n > 5) {
            u32 elen = rd_u32(p + 1);
            if (5 + (int)elen > n) return;
            ssh_do_kex(p + 5, (int)elen);
            ssh_send_simple(21);        /* NEWKEYS (plaintext) */
            ssh_enable_keys();
            S.tx_enc = 1;
            S.state = 3;
        }
        return;
    }
    if (S.state == 3) {
        if (msg == 21) {
            if (S.rxplain_n > 0) {
                memcpy(S.rxraw, S.rxplain, (u32)S.rxplain_n);
                S.rxraw_n = S.rxplain_n;
                S.rxplain_n = 0;
            }
            S.rx_enc = 1;
            S.state = 4;
        }
        return;
    }
    if (S.state == 4) {
        if (msg == 5) {             /* SERVICE_REQUEST */
            if (n >= 5 && rd_u32(p + 1) == 12 && memcmp(p + 5, "ssh-userauth", 12) == 0) {
                u8 b[32]; struct Wbuf w = { b, 0, 32 };
                wb_u8(&w, 6); wb_cstr(&w, "ssh-userauth");
                ssh_send_packet(b, w.n);
            }
            return;
        }
        if (msg == 50) {            /* USERAUTH_REQUEST: accept any login */
            u8 b[2];
            b[0] = 52; b[1] = 0;
            /* partial success not needed; none/password both accepted */
            if (n > 4) {
                u32 ul = rd_u32(p + 1);
                if (1 + 4 + (int)ul + 4 <= n) {
                    u32 sl = rd_u32(p + 5 + ul);
                    int mpos = 5 + (int)ul + 4 + (int)sl;
                    if (mpos + 4 <= n) {
                        u32 ml = rd_u32(p + mpos);
                        if (ml == 4 && mpos + 8 <= n && memcmp(p + mpos + 4, "none", 4) == 0) {
                            ssh_send_packet(b, 2); S.state = 5; return;
                        }
                        if (ml == 8 && mpos + 12 <= n && memcmp(p + mpos + 4, "password", 8) == 0) {
                            ssh_send_packet(b, 2); S.state = 5; return;
                        }
                        /* other methods: ask for password */
                        {
                            u8 f[90]; struct Wbuf w = { f, 0, 90 };
                            wb_u8(&w, 51); wb_u8(&w, 0); wb_cstr(&w, "password"); wb_u8(&w, 0);
                            ssh_send_packet(f, w.n);
                        }
                    }
                }
            }
            return;
        }
        return;
    }
    if (S.state == 5) {
        if (msg == 90) {            /* CHANNEL_OPEN */
            u32 sender;
            if (n < 21) return;
            sender = rd_u32(p + 12);
            u8 b[40]; struct Wbuf w = { b, 0, 40 };
            S.chan_remote = sender;
            wb_u8(&w, 91); wb_u32(&w, sender); wb_u32(&w, 0); wb_u32(&w, 65536); wb_u32(&w, 1000);
            ssh_send_packet(b, w.n);
            S.state = 6;
        }
        return;
    }
    if (S.state == 6) {
        if (msg == 98) {            /* CHANNEL_REQUEST */
            u32 recip = rd_u32(p + 1);
            u32 rl;
            const char *req;
            if (n < 9) return;
            rl = rd_u32(p + 5);
            if (9 + (int)rl > n) return;
            req = (const char *)(p + 9);
            if ((rl == 7 && memcmp(req, "pty-req", 7) == 0) || (rl == 5 && memcmp(req, "shell", 5) == 0) ||
                (rl == 3 && memcmp(req, "env", 3) == 0)) {
                u8 b[16]; struct Wbuf w = { b, 0, 16 };
                wb_u8(&w, 99); wb_u32(&w, recip);
                ssh_send_packet(b, w.n);
                if (rl == 5) {
                    S.shell = 1;
                    ssh_send_text("\r\nROS (RealOS) " ROS_VERSION " SSH terminal. Type help for commands.\r\n");
                    ssh_prompt();
                }
            }
            return;
        }
        if (msg == 94) {            /* CHANNEL_DATA */
            u32 dl;
            if (n < 9) return;
            dl = rd_u32(p + 5);
            if (9 + (int)dl > n) dl = (u32)(n - 9);
            ssh_channel_input(p + 9, (int)dl);
            return;
        }
        if (msg == 97) {            /* CHANNEL_CLOSE */
            u8 b[8]; struct Wbuf w = { b, 0, 8 };
            wb_u8(&w, 97); wb_u32(&w, S.chan_remote); ssh_send_packet(b, w.n);
            ssh_session_close();
            return;
        }
        return;
    }
}

void ssh_poll(void) {
    int accepted = 0;
    if (!ssh_on) return;
    if (!S.used || S.conn < 0) {
        int c = tcp_accept(22);
        if (c < 0) return;
        if (S.used) { tcp_close(c); return; }
        memset(&S, 0, sizeof(S));
        S.used = 1; S.conn = c; S.state = 0;
        S.rx_enc = S.tx_enc = 0;
        S.chan_remote = 0xFFFFFFFFu;
        S.banner_done = 0;
        accepted = 1;
        ssh_send_raw((const u8 *)"SSH-2.0-ROS_1.0.0\r\n", 19);
    }
    if (!S.used) return;
    if (tcp_conn_state(S.conn) == 0) { ssh_session_close(); return; }
    ssh_feed();
    if (S.state == 0) {
        /* read the client identification line (ends with LF) */
        int i, nl = -1;
        for (i = 0; i < S.rxplain_n; i++) if (S.rxplain[i] == '\n') { nl = i; break; }
        if (nl < 0) {
            if (S.rxplain_n > 200) { ssh_session_close(); }
            return;
        }
        if (nl > 0 && S.rxplain[nl - 1] == '\r') nl--;
        if (nl > 150) nl = 150;
        memcpy(S.line, S.rxplain, (u32)nl);
        S.line[nl] = 0;
        ssh_consume(nl + (S.rxplain[nl] == '\r' ? 2 : 1));
        if (strncmp(S.line, "SSH-2.0-", 8) != 0) { ssh_session_close(); return; }
        S.state = 1;
        S.session_id[0] = 0;
    }
    if (tcp_conn_state(S.conn) == 4 && tcp_avail(S.conn) == 0) { ssh_session_close(); return; }
    for (;;) {
        u8 pkt[2100];
        int plen = 0, r;
        if (!S.used) break;
        r = ssh_next_packet(pkt, &plen);
        if (r < 0) { ssh_session_close(); break; }
        if (r == 0) break;
        ssh_handle_packet(pkt, plen);
    }
    (void)accepted;
}
