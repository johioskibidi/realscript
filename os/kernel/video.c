/* RealOS video: playback of uncompressed AVI files (24-bit or 32-bit colour).
   Compressed video (H.264, VP9, MPEG ...) is not decoded here. */
#include "os.h"

static u16 le16(const u8 *p) { return (u16)(p[0] | (p[1] << 8)); }
static u32 le32(const u8 *p) { return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24); }

static void scan_list(struct Video *v, u32 s, u32 e) {
    while (s + 8 <= e) {
        const u8 *d = v->data + s;
        u32 sz = le32(d + 4);
        if (sz > e - s - 8) sz = e - s - 8;
        if (!memcmp(d, "LIST", 4) && sz >= 4) {
            const u8 *t = v->data + s + 8;
            u32 sub = s + 12, sube = s + 8 + sz;
            if (!memcmp(t, "movi", 4)) {
                u32 c = sub;
                while (c + 8 <= sube && v->nframes < 1024) {
                    const u8 *cd = v->data + c;
                    u32 csz = le32(cd + 4);
                    if (csz > sube - c - 8) csz = sube - c - 8;
                    if (!memcmp(cd + 2, "db", 2) || !memcmp(cd + 2, "dc", 2)) {
                        v->fr[v->nframes].off = c + 8;
                        v->fr[v->nframes].len = csz;
                        v->nframes++;
                    }
                    c += 8 + csz + (csz & 1);
                }
            } else {
                scan_list(v, sub, sube);
            }
        } else if (!memcmp(d, "avih", 4) && sz >= 40) {
            const u8 *a = d + 8;
            v->us_per_frame = le32(a);
            if (v->w <= 0) { v->w = (int)le32(a + 32); v->h = (int)le32(a + 36); }
        } else if (!memcmp(d, "strf", 4) && sz >= 40 && !v->has_strf) {
            const u8 *f = d + 8;
            v->bits = (int)le16(f + 14);
            v->comp = le32(f + 16);
            if (le32(f + 4) > 0) {
                v->w = (int)le32(f + 4);
                v->h = (int)le32(f + 8);
            }
            v->has_strf = 1;
        }
        s += 8 + sz + (sz & 1);
    }
}

int video_open(struct Video *v, const char *path) {
    memset(v, 0, sizeof(*v));
    if (!path || !path[0]) return 0;
    if (!fs_read(path, &v->data, &v->len)) return 0;
    if (v->len < 64 || memcmp(v->data, "RIFF", 4) || memcmp(v->data + 8, "AVI ", 4)) {
        kfree(v->data); v->data = NULL;
        return 0;
    }
    scan_list(v, 12, v->len);
    if (!v->has_strf || v->nframes <= 0 || v->w <= 0 || v->w > 2048 || v->h == 0 || v->h < -2048 || v->h > 2048) {
        kfree(v->data); v->data = NULL;
        return 0;
    }
    /* only uncompressed colour: BI_RGB (0) or 'DIB ' */
    if (!(v->comp == 0 || v->comp == 0x20424944u) || (v->bits != 24 && v->bits != 32)) {
        kfree(v->data); v->data = NULL;
        return 0;
    }
    v->topdown = v->h < 0;
    if (v->h < 0) v->h = -v->h;
    v->stride = ((v->w * v->bits / 8) + 3) & ~3;
    if (v->us_per_frame < 1000 || v->us_per_frame > 1000000u) v->us_per_frame = 40000u;
    if ((u32)v->stride * (u32)v->h > v->len) { kfree(v->data); v->data = NULL; return 0; }
    /* check that every frame lies in the file and is big enough */
    {
        int i;
        for (i = 0; i < v->nframes; i++) {
            if (v->fr[i].off > v->len || v->fr[i].len < (u32)v->stride * (u32)v->h) {
                v->nframes = i;
            }
        }
    }
    if (v->nframes <= 0) { kfree(v->data); v->data = NULL; return 0; }
    v->valid = 1;
    kprintf("[vid] %dx%d %d bit, %d frames, stride %d, topdown %d, %u us/frame\n",
            v->w, v->h, v->bits, v->nframes, v->stride, v->topdown, v->us_per_frame);
    return 1;
}

void video_close(struct Video *v) {
    if (!v) return;
    if (v->data) { kfree(v->data); v->data = NULL; }
    v->valid = 0;
}
